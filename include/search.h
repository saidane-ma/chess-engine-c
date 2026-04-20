#ifndef SEARCH_H
#define SEARCH_H
#include "board.h"
#include "movegen.h"
#include <stdbool.h>
#include <time.h>

extern bool    time_is_up;
extern clock_t search_start_time;
extern double  search_allocated_time_ms;
extern int     nodes;

void init_search();   /* call once at startup to precompute LMR table */
void clear_tt();
bool is_repetition(Position *pos);
bool check_if_time_exceeded();
int  quiescence(Position *pos, int alpha, int beta, int ply);
int  alpha_beta(Position *pos, int depth, int ply, int alpha, int beta);
Move get_best_move(Position *pos, int depth, int *out_score);
Move search_position(Position *pos, int allocated_time_ms);
#endif