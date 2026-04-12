
#include "../include/board.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

const Piece EMPTY_PIECE = {EMPTY, NO_COLOR};
const Piece INVALID_PIECE = {INVALID, NO_COLOR};
const Piece WHITE_PAWN = {PAWN, WHITE};
const Piece WHITE_KNIGHT = {KNIGHT, WHITE};
const Piece WHITE_BISHOP = {BISHOP, WHITE};
const Piece WHITE_ROOK = {ROOK, WHITE};
const Piece WHITE_QUEEN = {QUEEN, WHITE};
const Piece WHITE_KING = {KING, WHITE};
const Piece BLACK_PAWN = {PAWN, BLACK};
const Piece BLACK_KNIGHT = {KNIGHT, BLACK};
const Piece BLACK_BISHOP = {BISHOP, BLACK};
const Piece BLACK_ROOK = {ROOK, BLACK};
const Piece BLACK_QUEEN = {QUEEN, BLACK};
const Piece BLACK_KING = {KING, BLACK};

void init_position(Position *pos) {
  if (pos == NULL)
    return;

  pos->board[0] = WHITE_ROOK;
  pos->board[1] = WHITE_KNIGHT;
  pos->board[2] = WHITE_BISHOP;
  pos->board[3] = WHITE_QUEEN;
  pos->board[4] = WHITE_KING;
  pos->board[5] = WHITE_BISHOP;
  pos->board[6] = WHITE_KNIGHT;
  pos->board[7] = WHITE_ROOK;

  for (int col = 0; col < 8; col++)
    pos->board[8 + col] = WHITE_PAWN;

  for (int row = 2; row < 6; row++) {
    for (int col = 0; col < 8; col++)
      pos->board[row * 8 + col] = EMPTY_PIECE;
  }

  for (int col = 0; col < 8; col++)
    pos->board[48 + col] = BLACK_PAWN;

  pos->board[56] = BLACK_ROOK;
  pos->board[57] = BLACK_KNIGHT;
  pos->board[58] = BLACK_BISHOP;
  pos->board[59] = BLACK_QUEEN;
  pos->board[60] = BLACK_KING;
  pos->board[61] = BLACK_BISHOP;
  pos->board[62] = BLACK_KNIGHT;
  pos->board[63] = BLACK_ROOK;

  pos->side_to_move = WHITE;
  pos->castling_rights = FLAG_WK | FLAG_WQ | FLAG_BK | FLAG_BQ;
  pos->en_passant_square = -1;
  pos->halfmove_clock = 0;
  pos->fullmove_number = 1;
};

Piece get_piece(Position *pos, int square) {
  if (pos == NULL || square < 0 || square > 63)
    return INVALID_PIECE;
  return pos->board[square];
}

void set_piece(Position *pos, int square, Piece piece) {
  if (pos == NULL || square < 0 || square > 63)
    return;
  pos->board[square] = piece;
}

void print_board(Position *pos) {
  Piece current_piece;
  char current_char;

  for (int row = 7; row >= 0; row--) {
    for (int col = 0; col < 8; col++) {
      current_piece = get_piece(pos, row * 8 + col);

      switch (current_piece.type) {
      case EMPTY:
        current_char = '.';
        break;
      case INVALID:
        current_char = '?';
        break;
      case PAWN:
        current_char = 'P';
        break;
      case KNIGHT:
        current_char = 'N';
        break;
      case BISHOP:
        current_char = 'B';
        break;
      case ROOK:
        current_char = 'R';
        break;
      case QUEEN:
        current_char = 'Q';
        break;
      case KING:
        current_char = 'K';
        break;
      }

      if (current_piece.color == BLACK)
        current_char = tolower(current_char);
      printf("%c", current_char);
    }
    printf("\n");
  }
}

int to_en_passant(char *en_passant) { // Helper function for parsing FEN
  if (en_passant == NULL || *en_passant == '-')
    return -1;

  int col = -1;
  switch (*en_passant) {
  case 'a':
    col = 0;
    break;
  case 'b':
    col = 1;
    break;
  case 'c':
    col = 2;
    break;
  case 'd':
    col = 3;
    break;
  case 'e':
    col = 4;
    break;
  case 'f':
    col = 5;
    break;
  case 'g':
    col = 6;
    break;
  case 'h':
    col = 7;
    break;
  }

  int row = *(en_passant + 1) - '1';

  return row * 8 + col;
}

int parse_fen(char* fen,Position *pos) {

  pos->castling_rights = 0; // Resetting the board

  char *current = fen; // Actual parsing
  int space_count = 0;
  int index = 56;
  char en_passant[2] = {'-', '-'};
  int en_passant_index = 0;
  int hmc = 0; // Checks whether halfmove_clock has been assigned or not
  int fmc = 0;

  while (*current != '\0') {
    if (*current == ' ')
      space_count++;

    else {
      switch (space_count) {

      case 0:                                     // Piece placement
        if ('1' <= *current && *current <= '8') { // Empty pieces
          for (int i = 0; i < *current - '0'; i++) {
            set_piece(pos, index, EMPTY_PIECE);
            index++;
          }
        } else if (*current == '/')
          index -= 16;
        else { // Non empty-pieces
          switch (*current) {
          case 'P':
            set_piece(pos, index, WHITE_PAWN);
            break;
          case 'N':
            set_piece(pos, index, WHITE_KNIGHT);
            break;
          case 'B':
            set_piece(pos, index, WHITE_BISHOP);
            break;
          case 'R':
            set_piece(pos, index, WHITE_ROOK);
            break;
          case 'Q':
            set_piece(pos, index, WHITE_QUEEN);
            break;
          case 'K':
            set_piece(pos, index, WHITE_KING);
            break;
          case 'p':
            set_piece(pos, index, BLACK_PAWN);
            break;
          case 'n':
            set_piece(pos, index, BLACK_KNIGHT);
            break;
          case 'b':
            set_piece(pos, index, BLACK_BISHOP);
            break;
          case 'r':
            set_piece(pos, index, BLACK_ROOK);
            break;
          case 'q':
            set_piece(pos, index, BLACK_QUEEN);
            break;
          case 'k':
            set_piece(pos, index, BLACK_KING);
            break;
          }
          index++;
        }
        break;

      case 1: // Side to move
        switch (*current) {
        case 'w':
          pos->side_to_move = WHITE;
          break;
        case 'b':
          pos->side_to_move = BLACK;
          break;
        }
        break;

      case 2: // Castling rights
        switch (*current) {
        case 'K':
          pos->castling_rights++;
          break;
        case 'Q':
          pos->castling_rights += 2;
          break;
        case 'k':
          pos->castling_rights += 4;
          break;
        case 'q':
          pos->castling_rights += 8;
          break;
        }
        break;

      case 3: // En passant square
        en_passant[en_passant_index] = *current;
        en_passant_index++;
        break;
      case 4: // Halfmove clock
        if (hmc == 0) {
          pos->halfmove_clock = atoi(current);
          hmc = 1;
        }
        break;
      case 5: // Fullmove counter
        if (fmc == 0) {
          pos->fullmove_number = atoi(current);
          fmc = 1;
        }
        break;
      }
    }
    current++;
  }

  pos->en_passant_square = to_en_passant(en_passant);
  pos->king_sq[WHITE] = -1;
  pos->king_sq[BLACK] = -1;

  for (int i = 0; i < 64; i++) {
      if (pos->board[i].type == KING) {
          pos->king_sq[pos->board[i].color] = i;
      }
  }

  pos->history_ply=0;
  
  if (index == 8 &&
      space_count == 5) // Weak checking whether FEN string is valid
    return 0;
  return -1;
}

/* Testing
int main() {
  Position pos;
  char fen_string[256];
  fgets(fen_string, 256, stdin);
  parse_fen(&pos, fen_string);
  print_board(&pos);
  printf("%d\n", pos.side_to_move);
  printf("%d\n", pos.castling_rights);
  printf("%d\n", pos.en_passant_square);
  printf("%d\n", pos.halfmove_clock);
  printf("%d\n", pos.fullmove_number);
}
*/
