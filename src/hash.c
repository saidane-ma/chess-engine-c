#include <stdint.h>
#include <stdlib.h>
#include "../include/search.h"
#include "../include/movegen.h"
#include "../include/hash.h"
#include "../include/board.h"

uint64_t piece_keys[2][8][64]; 
uint64_t en_passant_keys[8];   
uint64_t castle_keys[16];      
uint64_t side_key;           

uint64_t random_uint64() {
    uint64_t u1, u2, u3, u4;
    u1 = (uint64_t)(rand()) & 0xFFFF;
    u2 = (uint64_t)(rand()) & 0xFFFF;
    u3 = (uint64_t)(rand()) & 0xFFFF;
    u4 = (uint64_t)(rand()) & 0xFFFF;
    return u1 | (u2 << 16) | (u3 << 32) | (u4 << 48);
}

void init_zobrist() {
    for (int c = 0; c < 2; c++) {
        for (int p = 0; p < 8; p++) {
            for (int s = 0; s < 64; s++) {
                piece_keys[c][p][s] = random_uint64();
            }
        }
    }
    for (int i = 0; i < 8; i++) en_passant_keys[i] = random_uint64();
    for (int i = 0; i < 16; i++) castle_keys[i] = random_uint64();
    side_key = random_uint64();
}

void init_hash_for_position(Position *pos) {
    uint64_t h = 0;
 
    for (int sq = 0; sq < 64; sq++) {
        Piece p = pos->board[sq];
        if (p.type != EMPTY)
            h ^= piece_keys[p.color][p.type][sq];
    }
 
    if (pos->side_to_move == BLACK)
        h ^= side_key;
 
    if (pos->en_passant_square != -1)
        h ^= en_passant_keys[pos->en_passant_square % 8];
 
    h ^= castle_keys[pos->castling_rights];
 
    pos->hash = h;
}