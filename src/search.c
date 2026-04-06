#include "../include/search.h"
#include "../include/movegen.h"
#include "../include/eval.h"
#include <stdlib.h>
#include <stdio.h>
#define INFINITY 100000

int quiescence(Position *pos, int alpha, int beta) {
    int stand_pat = evaluate(pos);
    int score = (pos->side_to_move == WHITE) ? stand_pat : -stand_pat;

    if (score >= beta) return beta;
    if (score > alpha) alpha = score;

    MoveList move_list;
    move_list.count = 0;
    generate_captures(pos, &move_list); 

    for (int i = 0; i < move_list.count; i++) {
        make_move(pos, &move_list.moves[i]);
        int score = -quiescence(pos, -beta, -alpha);
        unmake_move(pos, &move_list.moves[i]);

        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }

    return alpha;
}

int alpha_beta(Position *pos, int depth, int alpha, int beta) {
    if (depth <= 0) {
        return quiescence(pos, alpha, beta);
    }

    MoveList move_list;
    move_list.count = 0;
    generate_moves(pos, &move_list);

    for (int i = 0; i < move_list.count; i++) {
        Move move = move_list.moves[i];
        
        make_move(pos, &move);
        int score = -alpha_beta(pos, depth - 1, -beta, -alpha);
        unmake_move(pos, &move);

        if (score >= beta) {
            return beta; 
        }
        if (score > alpha) {
            alpha = score;
        }
    }

    return alpha;
}


Move get_best_move(Position *pos, int depth) {
    MoveList move_list;
    move_list.count = 0;
    generate_moves(pos, &move_list);

    int best_score = -INFINITY;
    Move best_move = move_list.moves[0]; 

    int alpha = -INFINITY;
    int beta = INFINITY;

    for (int i = 0; i < move_list.count; i++) {
        Move move = move_list.moves[i];
        
        make_move(pos, &move);
        int score = -alpha_beta(pos, depth - 1, -beta, -alpha);
        unmake_move(pos, &move);

        if (score > best_score) {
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