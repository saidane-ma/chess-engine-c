
#ifndef MOVEGEN_H
#define MOVEGEN_H

#include "board.h"

typedef enum {
  NORMAL,
  DOUBLE_PUSH,
  EN_PASSANT,
  CASTLE_KING,
  CASTLE_QUEEN,
  PROMOTION
} MoveType;

typedef struct {
  int from;
  int to;
  Piece piece;
  Piece captured;
  PieceType promotion;
  MoveType type;
  int prev_castling_rights;
  int prev_en_passant_square;
  int prev_halfmove_clock;
} Move;

typedef struct {
  Move moves[256]; // Maximum number of legal moves in a reachable chess
                   // position is 218
  int count;
} MoveList;

void generate_moves(Position *pos, MoveList *list);
void make_move(Position *pos, Move *move);
void unmake_move(Position *pos, Move *move);
int is_in_check(Position *pos, Color side);
int is_square_attacked(Position *pos, int square, Color attacker_side);
void generate_captures(Position *pos, MoveList *list);
int perft(Position *pos, int depth);
void perft_divide(Position *pos, int depth);

#endif