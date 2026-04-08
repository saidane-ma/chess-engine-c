#ifndef HASH_H
#define HASH_H
#include "board.h"
#include "movegen.h"
#include "search.h"
#include <stdbool.h>


void init_zobrist();
uint64_t generate_hash(Position *pos);
#endif