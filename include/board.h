
#ifndef BOARD_H
#define BOARD_H
#include <stdint.h>

typedef enum { WHITE, BLACK, NO_COLOR } Color;

typedef enum {
  EMPTY,
  INVALID,
  PAWN,
  KNIGHT,
  BISHOP,
  ROOK,
  QUEEN,
  KING,
} PieceType;

typedef struct {
  PieceType type;
  Color color;
} Piece;

extern const Piece EMPTY_PIECE;
extern const Piece INVALID_PIECE;
extern const Piece WHITE_PAWN;
extern const Piece WHITE_KNIGHT;
extern const Piece WHITE_BISHOP;
extern const Piece WHITE_ROOK;
extern const Piece WHITE_QUEEN;
extern const Piece WHITE_KING;
extern const Piece BLACK_PAWN;
extern const Piece BLACK_KNIGHT;
extern const Piece BLACK_BISHOP;
extern const Piece BLACK_ROOK;
extern const Piece BLACK_QUEEN;
extern const Piece BLACK_KING;

enum { FLAG_WK = 1 << 0, FLAG_WQ = 1 << 1, FLAG_BK = 1 << 2, FLAG_BQ = 1 << 3 };

typedef struct {
  Piece board[64];
  Color side_to_move;
  int castling_rights;
  int en_passant_square;
  int halfmove_clock;
  int fullmove_number;
  uint64_t history_hashes[1024];
  int history_ply;
  uint64_t hash;
  int king_sq[2];
} Position;

void init_position(Position *pos);
Piece get_piece(Position *pos, int square);
void set_piece(Position *pos, int square, Piece piece);
void print_board(Position *pos);
int parse_fen(char *fen,Position *pos);

#endif