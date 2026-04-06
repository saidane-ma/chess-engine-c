#ifndef SEARCH_H
#define SEARCH_H
#include "board.h"
#include "movegen.h"


int alpha_beta(Position *pos, int depth, int alpha, int beta);
Move get_best_move(Position *pos, int depth);
#endif