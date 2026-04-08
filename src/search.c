#include "../include/search.h"
#include "../include/movegen.h"
#include "../include/eval.h"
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
    if (depth <= 0) {
        return quiescence(pos, alpha, beta,0);
    }

    MoveList move_list;
    move_list.count = 0;
    generate_moves(pos, &move_list);
    sort_moves(&move_list);
    int legal_moves=0;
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
            return beta; 
        }
        if (score > alpha) {
            alpha = score;
        }
    }

    if (legal_moves == 0) {
        if (is_in_check(pos, pos->side_to_move)) {
            return -MATE_SCORE - depth; 
        } else {
            return 0; 
        }
    }

    return alpha;
}


Move get_best_move(Position *pos, int depth) {
    MoveList move_list;
    move_list.count = 0;
    generate_moves(pos, &move_list);

    int best_score = -INFINITY;
    Move best_move; 

    int alpha = -INFINITY;
    int beta = INFINITY;
    int legal_moves=0;
    for (int i = 0; i < move_list.count; i++) {
        Move move = move_list.moves[i];
        
        make_move(pos, &move);
        if (is_in_check(pos, 1 - pos->side_to_move)) {
            unmake_move(pos, &move);
            continue;
        }
        int score = -alpha_beta(pos, depth - 1, -beta, -alpha);
        unmake_move(pos, &move);

        if (time_is_up) {
            break;
        }

        if (legal_moves==1 || score > best_score) {
            best_score = score;
            best_move = move;
        }
        
        if (score > alpha) {
            alpha = score;
        }
    }

    printf("Meilleur score trouve : %d centipions\n", best_score);
    return best_move;
}