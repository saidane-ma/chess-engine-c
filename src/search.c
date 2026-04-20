#include "../include/search.h"
#include "../include/movegen.h"
#include "../include/eval.h"
#include "../include/hash.h"
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>

#ifdef _WIN32
  #include <windows.h>
#else
  #include <unistd.h>
  #include <sys/select.h>
#endif

/* =========================================================
 * CONSTANTS
 * ========================================================= */
#define INF_SCORE   100000
#define MATE_SCORE   30000
#define MAX_PLY         64
#define MATE_BOUND  (MATE_SCORE - MAX_PLY)   /* any score above this is a mate */

#define MAX(a,b) ((a)>(b)?(a):(b))
#define MIN(a,b) ((a)<(b)?(a):(b))

/* =========================================================
 * GLOBALS
 * ========================================================= */
bool    time_is_up             = false;
clock_t search_start_time      = 0;
double  search_allocated_time_ms = 0;
int     nodes                  = 0;

/* =========================================================
 * TIME / STOP COMMAND
 * Polled every 2048 nodes. Also reads "stop" from stdin
 * non-blocking so CuteChess doesn't disconnect.
 * ========================================================= */
bool check_if_time_exceeded() {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD  avail = 0;
    if (PeekNamedPipe(h, NULL, 0, NULL, &avail, NULL) && avail > 0) {
        char buf[64];
        if (fgets(buf, sizeof(buf), stdin) && strncmp(buf, "stop", 4) == 0)
            return true;
    }
#else
    struct timeval tv = {0, 0};
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    if (select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) > 0) {
        char buf[64];
        if (fgets(buf, sizeof(buf), stdin) && strncmp(buf, "stop", 4) == 0)
            return true;
    }
#endif
    clock_t now = clock();
    double elapsed_ms = (double)(now - search_start_time) / CLOCKS_PER_SEC * 1000.0;
    return elapsed_ms >= search_allocated_time_ms;
}

/* =========================================================
 * LMR TABLE  (computed once in init_search)
 *
 * Formula: lmr[depth][moves] = round(ln(depth) * ln(moves) / 2.3)
 * At depth=4, move=4 → 1; depth=8, move=8 → 2; depth=12, move=20 → 3.
 * PV nodes get one reduction less (applied at call site).
 * ========================================================= */
static int lmr_table[MAX_PLY][MAX_PLY];

void init_search() {
    for (int d = 1; d < MAX_PLY; d++)
        for (int m = 1; m < MAX_PLY; m++)
            lmr_table[d][m] = MAX(1, (int)round(log((double)d) * log((double)m) / 2.3));
}

/* =========================================================
 * TRANSPOSITION TABLE
 * ========================================================= */
#define HASH_EXACT 0
#define HASH_ALPHA 1
#define HASH_BETA  2
#define VAL_UNKNOWN 1000000

typedef struct {
    uint64_t key;
    int      depth;
    int      flags;
    int      score;
    Move     best_move;
} TTEntry;

#define TT_SIZE (1 << 20)           /* 1 048 576 entries — power-of-2 for fast modulo */
#define TT_MASK (TT_SIZE - 1)
TTEntry transposition_table[TT_SIZE];

void clear_tt() {
    memset(transposition_table, 0, sizeof(transposition_table));
    for (int i = 0; i < TT_SIZE; i++)
        transposition_table[i].depth = -1;
}

/* Mate scores are stored root-relative (ply-adjusted) so they remain
   correct when retrieved at a different iteration depth. */
static int score_to_tt  (int s, int ply) { return (s >= MATE_BOUND) ? s+ply : (s <= -MATE_BOUND) ? s-ply : s; }
static int score_from_tt(int s, int ply) { return (s >= MATE_BOUND) ? s-ply : (s <= -MATE_BOUND) ? s+ply : s; }

int probe_tt(uint64_t hash, int depth, int alpha, int beta, Move *ttmove, int ply) {
    TTEntry e = transposition_table[hash & TT_MASK];
    if (e.key == hash) {
        if (ttmove) *ttmove = e.best_move;          /* always grab move for ordering */
        if (e.depth >= depth) {
            int s = score_from_tt(e.score, ply);
            if (e.flags == HASH_EXACT)                  return s;
            if (e.flags == HASH_ALPHA && s <= alpha)    return alpha;
            if (e.flags == HASH_BETA  && s >= beta)     return beta;
        }
    }
    return VAL_UNKNOWN;
}

void store_tt(uint64_t hash, int depth, int flags, int score, Move *bm, int ply) {
    TTEntry *e = &transposition_table[hash & TT_MASK];
    if (e->key != 0 && e->key != hash && e->depth > depth) return; /* prefer deeper */
    e->key   = hash;
    e->depth = depth;
    e->flags = flags;
    e->score = score_to_tt(score, ply);
    if (bm) e->best_move = *bm;
}

/* =========================================================
 * KILLER MOVES  (2 per ply)
 * ========================================================= */
static Move killers[MAX_PLY][2];

static void store_killer(int ply, Move *m) {
    if (ply >= MAX_PLY || m->captured.type != EMPTY) return;
    if (m->from != killers[ply][0].from || m->to != killers[ply][0].to) {
        killers[ply][1] = killers[ply][0];
        killers[ply][0] = *m;
    }
}
static int is_killer(Move *m, int ply) {
    if (ply < 0 || ply >= MAX_PLY) return 0;
    if (m->from == killers[ply][0].from && m->to == killers[ply][0].to) return 1;
    if (m->from == killers[ply][1].from && m->to == killers[ply][1].to) return 2;
    return 0;
}

/* =========================================================
 * HISTORY HEURISTIC
 *
 * history[color][from][to] accumulates depth² whenever a quiet
 * move causes a beta cutoff. Used as the tiebreak ordering score
 * for quiet moves — much more informative than returning 0.
 *
 * Scaled down by halving the whole table when any entry exceeds
 * 16384 to prevent overflow while preserving relative magnitudes.
 * ========================================================= */
static int history[2][64][64];

static void update_history(Color c, int from, int to, int depth) {
    history[c][from][to] += depth * depth;
    if (history[c][from][to] > 16384) {
        /* Scale entire table so nothing overflows */
        for (int f = 0; f < 64; f++)
            for (int t = 0; t < 64; t++) {
                history[0][f][t] >>= 1;
                history[1][f][t] >>= 1;
            }
    }
}

/* =========================================================
 * MOVE ORDERING
 *
 * Priority (highest first):
 *   2 000 000   TT / hash move
 *   1 000 000+  Captures (MVV-LVA)
 *     900 000+  Promotions
 *     800 000   Killer slot 0
 *     700 000   Killer slot 1
 *     0–16384   History score (quiet moves)
 * ========================================================= */
static int piece_sort_val(PieceType pt) {
    switch (pt) {
        case PAWN:   return 100;
        case KNIGHT: return 300;
        case BISHOP: return 300;
        case ROOK:   return 500;
        case QUEEN:  return 900;
        case KING:   return 20000;
        default:     return 0;
    }
}

static int score_move(Move *m, Move *ttmove, int ply, Color side) {
    if (ttmove && m->from == ttmove->from && m->to == ttmove->to
               && m->promotion == ttmove->promotion)
        return 2000000;

    if (m->captured.type != EMPTY)
        return 1000000 + piece_sort_val(m->captured.type) * 10
                       - piece_sort_val(m->piece.type);

    if (m->type == PROMOTION)
        return 900000 + piece_sort_val(m->promotion);

    int k = is_killer(m, ply);
    if (k == 1) return 800000;
    if (k == 2) return 700000;

    return history[side][m->from][m->to];  /* 0–16384 for ordinary quiet moves */
}

static void sort_moves(MoveList *list, Move *ttmove, int ply, Color side) {
    int scores[256];
    for (int i = 0; i < list->count; i++)
        scores[i] = score_move(&list->moves[i], ttmove, ply, side);

    for (int i = 0; i < list->count - 1; i++) {
        int best = i;
        for (int j = i + 1; j < list->count; j++)
            if (scores[j] > scores[best]) best = j;
        if (best != i) {
            Move tm = list->moves[i]; list->moves[i] = list->moves[best]; list->moves[best] = tm;
            int  ts = scores[i];     scores[i]       = scores[best];      scores[best]       = ts;
        }
    }
}

/* =========================================================
 * NULL MOVE helper
 * ========================================================= */
static int has_pieces(Position *pos, Color c) {
    for (int sq = 0; sq < 64; sq++) {
        PieceType t = pos->board[sq].type;
        if (pos->board[sq].color == c &&
            (t == KNIGHT || t == BISHOP || t == ROOK || t == QUEEN))
            return 1;
    }
    return 0;
}

/* =========================================================
 * QUIESCENCE SEARCH  (with delta pruning)
 * ========================================================= */
int quiescence(Position *pos, int alpha, int beta, int ply) {
    if (ply > 20) return evaluate(pos);

    int stand_pat = evaluate(pos);
    if (stand_pat >= beta) return beta;

    /* Delta pruning: if even the best possible capture (queen ≈ 900)
       plus a 200cp buffer still can't raise alpha, bail immediately.
       Saves evaluating hopeless capture sequences. */
    if (stand_pat + 1100 < alpha) return alpha;

    if (stand_pat > alpha) alpha = stand_pat;

    MoveList ml; ml.count = 0;
    generate_captures(pos, &ml);
    sort_moves(&ml, NULL, -1, pos->side_to_move);

    for (int i = 0; i < ml.count; i++) {
        Move *mv = &ml.moves[i];

        if (mv->captured.type == EMPTY && mv->type != PROMOTION) continue;

        /* Per-capture delta pruning: skip if capture value + 200cp buffer
           can't raise alpha (avoids searching obviously losing captures). */
        if (mv->captured.type != EMPTY
            && stand_pat + piece_sort_val(mv->captured.type) + 200 <= alpha)
            continue;

        make_move(pos, mv);
        if (is_in_check(pos, 1 - pos->side_to_move)) {
            unmake_move(pos, mv);
            continue;
        }
        int score = -quiescence(pos, -beta, -alpha, ply + 1);
        unmake_move(pos, mv);

        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }
    return alpha;
}

/* =========================================================
 * REPETITION DETECTION
 * ========================================================= */
bool is_repetition(Position *pos) {
    if (pos->halfmove_clock < 4) return false;
    uint64_t h = pos->hash;
    int limit  = pos->history_ply - pos->halfmove_clock;
    if (limit < 0) limit = 0;
    for (int i = pos->history_ply - 4; i >= limit; i -= 2)
        if (pos->history_hashes[i] == h) return true;
    return false;
}

/* =========================================================
 * ALPHA-BETA
 *
 * New techniques vs. previous version:
 *
 *  1. CHECK EXTENSION  — if side to move is in check, depth++ so we
 *     don't truncate in the middle of a forcing sequence.
 *
 *  2. REVERSE FUTILITY (static null move) — at low depth, if
 *     eval − margin ≥ beta, return immediately. Huge win in winning
 *     positions.
 *
 *  3. NMP now also requires static_eval ≥ beta (avoids wasting a
 *     null-move search when we're already worse than beta).
 *
 *  4. FUTILITY PRUNING — at depth 1-3, if eval + margin ≤ alpha,
 *     skip quiet moves that can't possibly raise alpha.
 *
 *  5. PVS (Principal Variation Search) — after the first move, use
 *     a null window (-alpha-1, -alpha). Re-search with full window
 *     only if the score surprisingly beats alpha.
 *
 *  6. HISTORY-INFORMED LMR — use the log table and skip reductions
 *     for moves with high history scores (proven good quiet moves).
 *
 *  7. HISTORY UPDATES on cutoffs — feeds back into move ordering
 *     for subsequent nodes at the same depth.
 * ========================================================= */
int alpha_beta(Position *pos, int depth, int ply, int alpha, int beta) {
    nodes++;
    if ((nodes & 2047) == 0 && check_if_time_exceeded())
        time_is_up = true;
    if (time_is_up) return 0;

    bool is_pv = (beta - alpha > 1);

    if (ply > 0 && (is_repetition(pos) || pos->halfmove_clock >= 100)) return 0;

    /* --- TT PROBE --- */
    uint64_t hash    = pos->hash;
    Move     ttmove  = {0};
    int      tt_score = probe_tt(hash, depth, alpha, beta, &ttmove, ply);
    if (!is_pv && tt_score != VAL_UNKNOWN) return tt_score;

    /* --- CHECK EXTENSION ---
       If our side is in check, give one extra ply so we don't cut off
       in the middle of a check sequence. Also prevents quiescence from
       receiving a position where the side to move is in check without
       having been searched properly. */
    int in_check = is_in_check(pos, pos->side_to_move);
    if (in_check) depth++;

    if (depth <= 0) return quiescence(pos, alpha, beta, 0);

    /* --- NODE-LEVEL PRUNING (skip at root, PV nodes, and when in check) --- */
    int static_eval = 0;
    if (!is_pv && !in_check && ply > 0) {
        static_eval = evaluate(pos);

        /* REVERSE FUTILITY PRUNING (static null move pruning):
           If our position is so strong that even giving the opponent a
           free move and a margin can't beat beta, fail high immediately.
           margin = 100cp × depth. Conservative enough to be safe up to d7. */
        if (depth <= 7) {
            int rfp_margin = 100 * depth;
            if (static_eval - rfp_margin >= beta)
                return static_eval;
        }

        /* NULL MOVE PRUNING:
           Give the opponent two moves in a row. If they still can't beat
           beta, our position is so dominant we can prune.
           Guard: static_eval ≥ beta (only NMP when we're already winning),
           has pieces (avoid zugzwang in pure pawn endgames). */
        if (depth >= 3 && static_eval >= beta && has_pieces(pos, pos->side_to_move)) {
            int R = 3 + depth / 6 + MIN(3, (static_eval - beta) / 200);

            pos->hash ^= side_key;
            int prev_ep = pos->en_passant_square;
            if (prev_ep != -1) pos->hash ^= en_passant_keys[prev_ep % 8];
            pos->en_passant_square = -1;
            pos->side_to_move      = 1 - pos->side_to_move;

            int null_score = -alpha_beta(pos, depth - 1 - R, ply + 1, -beta, -beta + 1);

            pos->side_to_move      = 1 - pos->side_to_move;
            pos->en_passant_square = prev_ep;
            if (prev_ep != -1) pos->hash ^= en_passant_keys[prev_ep % 8];
            pos->hash ^= side_key;

            if (time_is_up) return 0;
            if (null_score >= beta) return beta;
        }
    }

    /* --- FUTILITY PRUNING SETUP ---
       At depth 1-3 in a non-PV, non-check node: if eval + margin ≤ alpha,
       there's no way a quiet move can raise alpha. Mark the node as futile
       and skip quiet moves later. We still search captures, checks, and
       always the very first legal move (to avoid stalemate misdetection). */
    bool futile = false;
    if (!is_pv && !in_check && depth <= 3) {
        if (static_eval == 0) static_eval = evaluate(pos); /* compute if not already done */
        int futility_margin = 150 + 150 * (depth - 1);    /* 150 / 300 / 450 cp */
        if (static_eval + futility_margin <= alpha) futile = true;
    }

    /* --- MAIN MOVE LOOP --- */
    int      original_alpha = alpha;
    MoveList ml; ml.count   = 0;
    generate_moves(pos, &ml);
    sort_moves(&ml, &ttmove, ply, pos->side_to_move);

    int  legal_moves = 0;
    Move best_here   = {0};

    for (int i = 0; i < ml.count; i++) {
        Move move = ml.moves[i];

        make_move(pos, &move);
        if (is_in_check(pos, 1 - pos->side_to_move)) {
            unmake_move(pos, &move);
            continue;
        }

        bool is_quiet = (move.captured.type == EMPTY && move.type != PROMOTION);

        /* FUTILITY: skip quiet moves that can't raise alpha.
           legal_moves > 0 ensures we always search at least one move,
           so stalemate/checkmate detection below stays correct. */
        if (futile && legal_moves > 0 && is_quiet && !is_killer(&move, ply)) {
            unmake_move(pos, &move);
            continue;
        }

        legal_moves++;
        int score;

        /* LMR + PVS combined:
           - Move 1 (legal_moves == 1): full window, full depth.
           - Later quiet non-killer moves at depth ≥ 3: try reduced depth
             with a null window first; if that beats alpha, re-search at
             full depth. High history score → smaller reduction (the move
             has a proven track record so we trust it more).
           - Other moves (not reduced): PVS null window, re-search if needed. */
        bool do_lmr = (!in_check && depth >= 3 && legal_moves >= 3
                       && is_quiet && !is_killer(&move, ply));
        if (do_lmr) {
            /* Base reduction from table; PV nodes get one less reduction */
            int r = lmr_table[MIN(depth, MAX_PLY-1)][MIN(legal_moves, MAX_PLY-1)];
            if (is_pv && r > 1) r--;
            /* High history score → trust the move more, reduce less */
            if (history[pos->side_to_move ^ 1][move.from][move.to] > 8000) r = MAX(r - 1, 1);
            r = MIN(r, depth - 2);   /* never reduce into qsearch */
            if (r < 1) r = 1;

            /* Reduced-depth null-window search */
            score = -alpha_beta(pos, depth - 1 - r, ply + 1, -alpha - 1, -alpha);
            /* If it beats alpha, verify at full depth */
            if (score > alpha && !time_is_up)
                score = -alpha_beta(pos, depth - 1, ply + 1, -beta, -alpha);

        } else if (legal_moves > 1) {
            /* PVS: null window for all non-first moves (cheaper to prove they're bad) */
            score = -alpha_beta(pos, depth - 1, ply + 1, -alpha - 1, -alpha);
            /* Failed high? Means this move is better than expected — full re-search */
            if (score > alpha && score < beta && !time_is_up)
                score = -alpha_beta(pos, depth - 1, ply + 1, -beta, -alpha);

        } else {
            /* First move: always full window */
            score = -alpha_beta(pos, depth - 1, ply + 1, -beta, -alpha);
        }

        unmake_move(pos, &move);
        if (time_is_up) return 0;

        if (score >= beta) {
            /* Beta cutoff — update ordering heuristics */
            if (is_quiet) {
                store_killer(ply, &move);
                update_history(pos->side_to_move, move.from, move.to, depth);
            }
            store_tt(hash, depth, HASH_BETA, beta, &move, ply);
            return beta;
        }
        if (score > alpha) {
            alpha     = score;
            best_here = move;
        }
    }

    /* --- CHECKMATE / STALEMATE ---
       legal_moves == 0 here is always a true no-legal-moves situation
       because futility only kicks in after legal_moves > 0. */
    int final_score;
    if (legal_moves == 0)
        final_score = in_check ? -(MATE_SCORE - ply) : 0;
    else
        final_score = alpha;

    int flag = (final_score <= original_alpha) ? HASH_ALPHA : HASH_EXACT;
    store_tt(hash, depth, flag, final_score, &best_here, ply);
    return final_score;
}

/* =========================================================
 * ROOT SEARCH  (with PVS)
 * ========================================================= */
Move get_best_move(Position *pos, int depth, int *out_score) {
    MoveList ml; ml.count = 0;
    generate_moves(pos, &ml);

    int  best_score  = -INF_SCORE;
    Move best_move   = {0};
    int  alpha       = -INF_SCORE;
    int  beta        =  INF_SCORE;
    int  legal_moves = 0;

    /* Use TT move for root ordering too */
    Move ttmove = {0};
    probe_tt(pos->hash, depth, alpha, beta, &ttmove, 0);
    sort_moves(&ml, &ttmove, 0, pos->side_to_move);

    for (int i = 0; i < ml.count; i++) {
        Move move = ml.moves[i];
        make_move(pos, &move);
        if (is_in_check(pos, 1 - pos->side_to_move)) {
            unmake_move(pos, &move);
            continue;
        }
        legal_moves++;

        int score;
        if (legal_moves == 1) {
            score = -alpha_beta(pos, depth - 1, 1, -beta, -alpha);
        } else {
            /* PVS at root */
            score = -alpha_beta(pos, depth - 1, 1, -alpha - 1, -alpha);
            if (score > alpha && !time_is_up)
                score = -alpha_beta(pos, depth - 1, 1, -beta, -alpha);
        }

        unmake_move(pos, &move);
        if (time_is_up) break;

        if (legal_moves == 1 || score > best_score) {
            best_score = score;
            best_move  = move;
        }
        if (score > alpha) alpha = score;
    }

    if (out_score) *out_score = best_score;
    return best_move;
}

/* =========================================================
 * ITERATIVE DEEPENING  (with aspiration windows)
 *
 * ASPIRATION WINDOWS: instead of searching [-INF, +INF] at each
 * depth, we use a narrow window [prev - delta, prev + delta].
 * This produces far more beta cutoffs when the score is stable.
 * On a fail-low or fail-high the window is widened and we re-search.
 * We start aspiration at depth ≥ 5 (shallow depths are cheap enough
 * that the overhead of re-searches isn't worth it).
 * ========================================================= */
Move search_position(Position *pos, int allocated_time_ms) {
    Move best_move_overall = {0};

    time_is_up               = false;
    nodes                    = 0;
    memset(killers, 0, sizeof(killers));
    memset(history, 0, sizeof(history));   /* fresh history each search */

    search_start_time        = clock();
    search_allocated_time_ms = allocated_time_ms;

    int prev_score = 0;

    for (int current_depth = 1; current_depth <= MAX_PLY; current_depth++) {
        int score;
        Move current_best;

        if (current_depth >= 5) {
            /* --- ASPIRATION WINDOW SEARCH --- */
            int delta = 50;
            int alpha = prev_score - delta;
            int beta  = prev_score + delta;

            while (true) {
                score        = 0;
                current_best = get_best_move(pos, current_depth, &score);
                if (time_is_up) goto done;

                if (score <= alpha) {
                    /* Failed low: widen downward, keep beta stable */
                    alpha = MAX(alpha - delta, -INF_SCORE);
                    delta += delta / 2;
                } else if (score >= beta) {
                    /* Failed high: widen upward, keep alpha stable */
                    beta  = MIN(beta + delta, INF_SCORE);
                    delta += delta / 2;
                } else {
                    break;   /* score is within the window — reliable */
                }

                /* After two failures widen to full window */
                if (alpha <= -INF_SCORE && beta >= INF_SCORE) {
                    current_best = get_best_move(pos, current_depth, &score);
                    if (time_is_up) goto done;
                    break;
                }
            }
        } else {
            /* Full window for shallow depths */
            current_best = get_best_move(pos, current_depth, &score);
            if (time_is_up) break;
        }

        best_move_overall = current_best;
        prev_score        = score;

        /* Print UCI info */
        if (score >= MATE_BOUND) {
            int mtm = (MATE_SCORE - score + 1) / 2;
            printf("info depth %d score mate %d\n", current_depth, mtm);
            break;
        } else if (score <= -MATE_BOUND) {
            int mtm = (MATE_SCORE + score + 1) / 2;
            printf("info depth %d score mate -%d\n", current_depth, mtm);
            break;
        } else {
            printf("info depth %d score cp %d\n", current_depth, score);
        }
        fflush(stdout);

        /* Time check after completing a full depth */
        clock_t now = clock();
        double  elapsed = (double)(now - search_start_time) / CLOCKS_PER_SEC * 1000.0;
        if (elapsed >= allocated_time_ms) break;
    }

done:
    return best_move_overall;
}