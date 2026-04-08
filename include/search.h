#ifndef SEARCH_H
#define SEARCH_H
#include "board.h"
#include "movegen.h"
#include <stdbool.h>
#include <time.h>

extern bool time_is_up;
extern clock_t search_start_time;
extern double search_allocated_time_ms;


int alpha_beta(Position *pos, int depth, int alpha, int beta);
bool check_if_time_exceeded();
Move get_best_move(Position *pos, int depth, int *out_score);
void clear_tt();
#endif