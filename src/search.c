#include "../include/search.h"
#include "../include/movegen.h"
#include "../include/eval.h"
#include "../include/hash.h"
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <stdbool.h>
#define INFINITY 100000
#define MATE_SCORE 30000

bool time_is_up = false;
clock_t search_start_time = 0;
double search_allocated_time_ms = 0;
bool check_if_time_exceeded() {
    clock_t current_time = clock();
    double elapsed_seconds = (double)(current_time - search_start_time) / CLOCKS_PER_SEC;
    int elapsed_ms = (int)(elapsed_seconds * 1000.0);
    
    return elapsed_ms >= search_allocated_time_ms;
}

#define HASH_EXACT 0  // We know the exact score
#define HASH_ALPHA 1  // We know the score is AT MOST this (Failed Low)
#define HASH_BETA 2   // We know the score is AT LEAST this (Failed High)
#define VAL_UNKNOWN 1000000 // A fake score to mean "not found"

// The struct that holds the data for a single position
typedef struct {
    uint64_t key;     // The Zobrist hash to ensure we don't have a collision
    int depth;        // How deep we searched this position
    int flags;        // EXACT, ALPHA, or BETA
    int score;        // The evaluation score
} TTEntry;

#define TT_SIZE 1000000
TTEntry transposition_table[TT_SIZE];

void clear_tt() {
    for (int i = 0; i < TT_SIZE; i++) {
        transposition_table[i].key = 0;
        transposition_table[i].depth = -1;
        transposition_table[i].flags = 0;
        transposition_table[i].score = 0;
    }
}

int probe_tt(uint64_t hash, int depth, int alpha, int beta) {
    TTEntry entry = transposition_table[hash % TT_SIZE];

    if (entry.key == hash) {
        
        if (entry.depth >= depth) {
            
            if (entry.flags == HASH_EXACT) {
                return entry.score;
            }
            if (entry.flags == HASH_ALPHA && entry.score <= alpha) {
                return alpha;
            }
            if (entry.flags == HASH_BETA && entry.score >= beta) {
                return beta;
            }
        }
    }
    return VAL_UNKNOWN; 
}

int get_piece_value_for_sorting(PieceType pt) {
    switch(pt) {
        case PAWN:   return 100;
        case KNIGHT: return 300;
        case BISHOP: return 300;
        case ROOK:   return 500;
        case QUEEN:  return 900;
        case KING:   return 20000; // On ne capture jamais le roi, mais par sécurité
        default:     return 0;     // EMPTY
    }
}

int score_move(Move *move) {
    int score = 0;

    if (move->captured.type != EMPTY) {
        int victim_val = get_piece_value_for_sorting(move->captured.type);
        int attacker_val = get_piece_value_for_sorting(move->piece.type);
        
        score = (victim_val * 10) - attacker_val; 
    }
    
    if (move->type == PROMOTION) {
        score += get_piece_value_for_sorting(move->promotion);
    }

    return score;
}

void sort_moves(MoveList *list) {
    int scores[256]; 
    
    for (int i = 0; i < list->count; i++) {
        scores[i] = score_move(&list->moves[i]);
    }

    for (int i = 0; i < list->count - 1; i++) {
        int best_idx = i;
        for (int j = i + 1; j < list->count; j++) {
            if (scores[j] > scores[best_idx]) {
                best_idx = j;
            }
        }
        
        // On échange les coups
        Move temp_m = list->moves[i];
        list->moves[i] = list->moves[best_idx];
        list->moves[best_idx] = temp_m;

        int temp_s = scores[i];
        scores[i] = scores[best_idx];
        scores[best_idx] = temp_s;
    }
}

int quiescence(Position *pos, int alpha, int beta,int ply) {
    if (ply > 20) {
        return evaluate(pos);
    }
    int stand_pat = evaluate(pos);
    int score = stand_pat;

    if (score >= beta) return beta;
    if (score > alpha) alpha = score;

    MoveList move_list;
    move_list.count = 0;
    generate_captures(pos, &move_list); 
    sort_moves(&move_list);

    for (int i = 0; i < move_list.count; i++) {
        if (move_list.moves[i].captured.type == EMPTY && move_list.moves[i].type != PROMOTION) {
            continue; 
        }
        make_move(pos, &move_list.moves[i]);
        int score = -quiescence(pos, -beta, -alpha,ply+1);
        unmake_move(pos, &move_list.moves[i]);

        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }

    return alpha;
}

bool is_repetition(Position *pos) {
    if (pos->halfmove_clock < 4) return false; 

    uint64_t current_hash = generate_hash(pos);

    int limit = pos->history_ply - pos->halfmove_clock;
    if (limit < 0) limit = 0;

    for (int i = pos->history_ply - 4; i >= limit; i -= 2) {
        if (pos->history_hashes[i] == current_hash) {
            return true; // We found a match instantly!
        }
    }

    return false;
}

void store_tt(uint64_t hash, int depth, int flags, int score) {
    TTEntry *entry = &transposition_table[hash % TT_SIZE];
    entry->key = hash;
    entry->depth = depth;
    entry->flags = flags;
    entry->score = score;
}

int alpha_beta(Position *pos, int depth, int alpha, int beta) {
    static int nodes = 0;
    nodes++;
    
    if ((nodes & 2047) == 0) { 
        if (check_if_time_exceeded()) {
            time_is_up = true;
        }
    }
    if (time_is_up) {
        return 0; 
    }
    if (is_repetition(pos) || pos->halfmove_clock >= 100) {
        return 0;
    }
    uint64_t hash = generate_hash(pos);
    int tt_score = probe_tt(hash, depth, alpha, beta);
    if (tt_score != VAL_UNKNOWN) {
        return tt_score;
    }
    if (depth <= 0) {
        return quiescence(pos, alpha, beta,0);
    }
    int original_alpha = alpha;
    MoveList move_list;
    move_list.count = 0;
    generate_moves(pos, &move_list);
    sort_moves(&move_list);
    int legal_moves = 0;
    
    for (int i = 0; i < move_list.count; i++) {
        Move move = move_list.moves[i];
        
        make_move(pos, &move);
        if (is_in_check(pos, 1 - pos->side_to_move)) {
            unmake_move(pos, &move);
            continue; 
        }
        legal_moves++;

        int score = -alpha_beta(pos, depth - 1, -beta, -alpha);
        unmake_move(pos, &move);

        if (score >= beta) {
            store_tt(hash, depth, HASH_BETA, beta); 
            return beta; 
        }
        if (score > alpha) {
            alpha = score;
        }
    }

    int final_score;

    if (legal_moves == 0) {
        if (is_in_check(pos, pos->side_to_move)) {
            final_score = -MATE_SCORE - depth; 
        } else {
            final_score = 0; 
        }
    } else {
        final_score = alpha; // Normal score
    }

    int flag;
    if (final_score <= original_alpha) {
        flag = HASH_ALPHA;
    } else {
        flag = HASH_EXACT;
    }

    store_tt(hash, depth, flag, final_score); 
    
    return final_score;
}


Move get_best_move(Position *pos, int depth, int *out_score) {
    MoveList move_list;
    move_list.count = 0;
    generate_moves(pos, &move_list);

    int best_score = -INFINITY; 
    Move best_move; 

    int alpha = -INFINITY;
    int beta = INFINITY;
    int legal_moves = 0;
    
    for (int i = 0; i < move_list.count; i++) {
        Move move = move_list.moves[i];
        
        make_move(pos, &move);
        if (is_in_check(pos, 1 - pos->side_to_move)) {
            unmake_move(pos, &move);
            continue;
        }
        
        legal_moves++;

        int score = -alpha_beta(pos, depth - 1, -beta, -alpha);
        unmake_move(pos, &move);

        if (time_is_up) {
            break;
        }

        if (legal_moves == 1 || score > best_score) {
            best_score = score;
            best_move = move;
        }
        
        if (score > alpha) {
            alpha = score;
        }
    }

    if (out_score != NULL) {
        *out_score = best_score;
    }
    
    return best_move;
}