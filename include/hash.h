#ifndef HASH_H
#define HASH_H
#include "board.h"
#include "movegen.h"
#include "search.h"
#include <stdbool.h>

extern uint64_t piece_keys[2][8][64]; 
extern  uint64_t en_passant_keys[8];   
extern uint64_t castle_keys[16];      
extern uint64_t side_key;

void init_zobrist();
void init_hash_for_position(Position *pos);

#endif