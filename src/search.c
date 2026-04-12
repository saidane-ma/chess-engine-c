#include "../include/search.h"
#include "../include/movegen.h"
#include "../include/eval.h"
#include "../include/hash.h"
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <stdbool.h>
#include <string.h>

/* Portable non-blocking stdin check for "stop" command */
#ifdef _WIN32
  #include <windows.h>
#else
  #include <unistd.h>
  #include <sys/select.h>
#endif

#define INFINITY   100000
#define MATE_SCORE  30000
#define MAX_PLY        64

bool   time_is_up             = false;
clock_t search_start_time     = 0;
double  search_allocated_time_ms = 0;
int     nodes                 = 0;

/* ---------------------------------------------------------------
 * BUG FIX: stop command polling.
 * The engine was blocking inside search_position and never reading
 * stdin, so CuteChess would send "stop", get no reply, and
 * disconnect. Now we poll stdin every 2048 nodes inside this
 * function (which is already called on that cadence).
 * --------------------------------------------------------------- */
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
    double  elapsed_ms = (double)(now - search_start_time) / CLOCKS_PER_SEC * 1000.0;
    return elapsed_ms >= search_allocated_time_ms;
}

/* =========================================================
 * TRANSPOSITION TABLE
 * ========================================================= */
#define HASH_EXACT 0
#define HASH_ALPHA 1
#define HASH_BETA  2
#define VAL_UNKNOWN 1000000
/* Threshold for recognising a mate score (leaves room for MAX_PLY) */
#define MATE_BOUND (MATE_SCORE - MAX_PLY)

typedef struct {
    uint64_t key;
    int      depth;
    int      flags;
    int      score;   /* stored mate scores are root-relative (see below) */
    Move     best_move;
} TTEntry;

#define TT_SIZE 1000000
TTEntry transposition_table[TT_SIZE];

void clear_tt() {
    memset(transposition_table, 0, sizeof(transposition_table));
    for (int i = 0; i < TT_SIZE; i++)
        transposition_table[i].depth = -1;
}

/*
 * BUG FIX: TT mate score adjustment.
 *
 * Mate scores encode distance-to-mate from the CURRENT node.
 * If we store "+mate in 3 from ply 5" and later retrieve it at
 * ply 2, we'd incorrectly report "+mate in 3 from ply 2" (one
 * move closer than reality).
 *
 * Fix: before storing, convert to root-relative by adding ply
 * (so the value means "distance from root"). On retrieval,
 * convert back to node-relative by subtracting ply.
 */
static int score_to_tt(int score, int ply) {
    if (score >=  MATE_BOUND) return score + ply;
    if (score <= -MATE_BOUND) return score - ply;
    return score;
}
static int score_from_tt(int score, int ply) {
    if (score >=  MATE_BOUND) return score - ply;
    if (score <= -MATE_BOUND) return score + ply;
    return score;
}

int probe_tt(uint64_t hash, int depth, int alpha, int beta, Move *ttmove, int ply) {
    TTEntry entry = transposition_table[hash % TT_SIZE];
    if (entry.key == hash) {
        if (ttmove) *ttmove = entry.best_move;   /* always grab move for ordering */
        if (entry.depth >= depth) {
            int score = score_from_tt(entry.score, ply);
            if (entry.flags == HASH_EXACT)                         return score;
            if (entry.flags == HASH_ALPHA && score <= alpha)       return alpha;
            if (entry.flags == HASH_BETA  && score >= beta)        return beta;
        }
    }
    return VAL_UNKNOWN;
}

/* BUG FIX: prefer deeper entries — don't evict a depth-10 result with depth-2 */
void store_tt(uint64_t hash, int depth, int flags, int score, Move *best_move, int ply) {
    TTEntry *e = &transposition_table[hash % TT_SIZE];
    /* Replace if: empty slot, same position, or new search is deeper */
    if (e->key != 0 && e->key != hash && e->depth > depth) return;
    e->key        = hash;
    e->depth      = depth;
    e->flags      = flags;
    e->score      = score_to_tt(score, ply);
    if (best_move) e->best_move = *best_move;
}

/* =========================================================
 * KILLER MOVES
 * ========================================================= */
static Move killers[MAX_PLY][2];

static void store_killer(int ply, Move *move) {
    if (ply >= MAX_PLY || move->captured.type != EMPTY) return;
    if (move->from != killers[ply][0].from || move->to != killers[ply][0].to) {
        killers[ply][1] = killers[ply][0];
        killers[ply][0] = *move;
    }
}
static int is_killer(Move *move, int ply) {
    if (ply >= MAX_PLY) return 0;
    if (move->from == killers[ply][0].from && move->to == killers[ply][0].to) return 1;
    if (move->from == killers[ply][1].from && move->to == killers[ply][1].to) return 2;
    return 0;
}

/* =========================================================
 * MOVE ORDERING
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

static int score_move(Move *move, Move *ttmove, int ply) {
    if (ttmove &&
        move->from      == ttmove->from &&
        move->to        == ttmove->to   &&
        move->promotion == ttmove->promotion)
        return 200000;

    if (move->captured.type != EMPTY)
        return 10000 + piece_sort_val(move->captured.type) * 10
                     - piece_sort_val(move->piece.type);

    if (move->type == PROMOTION)
        return 9000 + piece_sort_val(move->promotion);

    int k = is_killer(move, ply);
    if (k == 1) return 8000;
    if (k == 2) return 7000;
    return 0;
}

static void sort_moves(MoveList *list, Move *ttmove, int ply) {
    int scores[256];
    for (int i = 0; i < list->count; i++)
        scores[i] = score_move(&list->moves[i], ttmove, ply);
    for (int i = 0; i < list->count - 1; i++) {
        int best = i;
        for (int j = i + 1; j < list->count; j++)
            if (scores[j] > scores[best]) best = j;
        if (best != i) {
            Move tm = list->moves[i]; list->moves[i] = list->moves[best]; list->moves[best] = tm;
            int  ts = scores[i];     scores[i]       = scores[best];     scores[best]       = ts;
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
 * QUIESCENCE
 * ========================================================= */
int quiescence(Position *pos, int alpha, int beta, int ply) {
    if (ply > 20) return evaluate(pos);

    int stand_pat = evaluate(pos);
    if (stand_pat >= beta) return beta;
    if (stand_pat > alpha) alpha = stand_pat;

    MoveList ml; ml.count = 0;
    generate_captures(pos, &ml);
    sort_moves(&ml, NULL, -1);

    for (int i = 0; i < ml.count; i++) {
        if (ml.moves[i].captured.type == EMPTY && ml.moves[i].type != PROMOTION)
            continue;
        make_move(pos, &ml.moves[i]);
        if (is_in_check(pos, 1 - pos->side_to_move)) {
            unmake_move(pos, &ml.moves[i]);
            continue;
        }
        int score = -quiescence(pos, -beta, -alpha, ply + 1);
        unmake_move(pos, &ml.moves[i]);
        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }
    return alpha;
}

/* =========================================================
 * REPETITION
 * ========================================================= */
bool is_repetition(Position *pos) {
    if (pos->halfmove_clock < 4) return false;
    uint64_t h = pos->hash;
    int limit = pos->history_ply - pos->halfmove_clock;
    if (limit < 0) limit = 0;
    for (int i = pos->history_ply - 4; i >= limit; i -= 2)
        if (pos->history_hashes[i] == h) return true;
    return false;
}

/* =========================================================
 * ALPHA-BETA
 * ========================================================= */
int alpha_beta(Position *pos, int depth, int ply, int alpha, int beta) {
    nodes++;
    if ((nodes & 2047) == 0 && check_if_time_exceeded())
        time_is_up = true;
    if (time_is_up) return 0;

    if (is_repetition(pos) || pos->halfmove_clock >= 100) return 0;

    uint64_t hash    = pos->hash;
    Move     ttmove  = {0};
    /* BUG FIX: pass ply to probe so mate scores are adjusted correctly */
    int      tt_score = probe_tt(hash, depth, alpha, beta, &ttmove, ply);
    if (tt_score != VAL_UNKNOWN) return tt_score;

    if (depth <= 0) return quiescence(pos, alpha, beta, 0);

    int in_check = is_in_check(pos, pos->side_to_move);

    /* Null Move Pruning */
    if (!in_check && depth >= 3 && has_pieces(pos, pos->side_to_move)) {
        int R = (depth >= 6) ? 3 : 2;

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

    int      original_alpha = alpha;
    MoveList ml; ml.count   = 0;
    generate_moves(pos, &ml);
    sort_moves(&ml, &ttmove, ply);

    int  legal_moves = 0;
    Move best_here   = {0};

    for (int i = 0; i < ml.count; i++) {
        Move move = ml.moves[i];
        make_move(pos, &move);
        if (is_in_check(pos, 1 - pos->side_to_move)) {
            unmake_move(pos, &move);
            continue;
        }
        legal_moves++;

        int score;
        int is_quiet = (move.captured.type == EMPTY && move.type != PROMOTION);
        int reduce   = (!in_check && depth >= 3 && legal_moves >= 4 && is_quiet
                        && !is_killer(&move, ply));
        if (reduce) {
            int r = (legal_moves >= 6 && depth >= 5) ? 2 : 1;
            score = -alpha_beta(pos, depth - 1 - r, ply + 1, -alpha - 1, -alpha);
            if (score > alpha && !time_is_up)
                score = -alpha_beta(pos, depth - 1, ply + 1, -beta, -alpha);
        } else {
            score = -alpha_beta(pos, depth - 1, ply + 1, -beta, -alpha);
        }

        unmake_move(pos, &move);
        if (time_is_up) return 0;

        if (score >= beta) {
            store_killer(ply, &move);
            store_tt(hash, depth, HASH_BETA, beta, &move, ply);
            return beta;
        }
        if (score > alpha) {
            alpha     = score;
            best_here = move;
        }
    }

    /* ---------------------------------------------------------------
     * BUG FIX: mate score encoding.
     *
     * OLD: final_score = -MATE_SCORE - depth
     *   The score depends on remaining depth, so the same forced mate
     *   produces different scores at different search depths. The
     *   printing formula then always gives moves_to_mate ≤ 0, clamped
     *   to 1. Hence "always M1".
     *
     * NEW: final_score = -(MATE_SCORE - ply)
     *   ply is the distance from root. Mate-in-N always scores
     *   MATE_SCORE - (2N-1) regardless of search depth.
     *   Printing formula: (MATE_SCORE - score + 1) / 2  →  N. Correct.
     * --------------------------------------------------------------- */
    int final_score;
    if (legal_moves == 0) {
        final_score = in_check ? -(MATE_SCORE - ply) : 0;
    } else {
        final_score = alpha;
    }

    int flag = (final_score <= original_alpha) ? HASH_ALPHA : HASH_EXACT;
    store_tt(hash, depth, flag, final_score, &best_here, ply);
    return final_score;
}

/* =========================================================
 * ROOT SEARCH
 * ========================================================= */
Move get_best_move(Position *pos, int depth, int *out_score) {
    MoveList ml; ml.count = 0;
    generate_moves(pos, &ml);

    int  best_score  = -INFINITY;
    Move best_move   = {0};
    int  alpha       = -INFINITY;
    int  beta        =  INFINITY;
    int  legal_moves = 0;

    Move ttmove = {0};
    probe_tt(pos->hash, depth, alpha, beta, &ttmove, 0);
    sort_moves(&ml, &ttmove, 0);

    for (int i = 0; i < ml.count; i++) {
        Move move = ml.moves[i];
        make_move(pos, &move);
        if (is_in_check(pos, 1 - pos->side_to_move)) {
            unmake_move(pos, &move);
            continue;
        }
        legal_moves++;

        int score = -alpha_beta(pos, depth - 1, 1, -beta, -alpha);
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
 * ITERATIVE DEEPENING
 * ========================================================= */
Move search_position(Position *pos, int allocated_time_ms) {
    Move best_move_overall = {0};

    time_is_up               = false;
    nodes                    = 0;
    memset(killers, 0, sizeof(killers));

    search_start_time        = clock();
    search_allocated_time_ms = allocated_time_ms;

    for (int current_depth = 1; current_depth <= MAX_PLY; current_depth++) {
        int  current_score = 0;
        Move current_best  = get_best_move(pos, current_depth, &current_score);
        if (time_is_up) break;

        best_move_overall = current_best;

        /* BUG FIX: mate score printing.
         *
         * With the new encoding (MATE_SCORE - ply), scores near MATE_SCORE
         * indicate a forced mate. The correct conversion is:
         *   moves_to_mate = (MATE_SCORE - abs(score) + 1) / 2
         *
         * The threshold is MATE_BOUND (= MATE_SCORE - MAX_PLY = 29936)
         * so we don't mistake a large material score for a mate.
         *
         * We do NOT break on finding a mate — we let iterative deepening
         * continue so it can find SHORTER mates at deeper iterations.
         */
        if (current_score >= MATE_BOUND) {
            int moves_to_mate = (MATE_SCORE - current_score + 1) / 2;
            printf("info depth %d score mate %d\n", current_depth, moves_to_mate);
        } else if (current_score <= -MATE_BOUND) {
            int moves_to_mate = (MATE_SCORE + current_score + 1) / 2;
            printf("info depth %d score mate -%d\n", current_depth, moves_to_mate);
        } else {
            printf("info depth %d score cp %d\n", current_depth, current_score);
        }
        fflush(stdout);

        clock_t now = clock();
        double  elapsed_ms = (double)(now - search_start_time) / CLOCKS_PER_SEC * 1000.0;
        if (elapsed_ms >= allocated_time_ms) break;
    }

    return best_move_overall;
}