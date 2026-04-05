
#include "../include/movegen.h"
#include <stdlib.h>

void make_move(Position *pos, Move *move) {
  if (pos == NULL || move == NULL)
    return;

  // Storing previous position properties
  move->prev_castling_rights = pos->castling_rights;
  move->prev_en_passant_square = pos->en_passant_square;
  move->prev_halfmove_clock = pos->halfmove_clock;

  // Adjusting halfmove clock
  if (!(move->piece.type == PAWN) && (move->captured.type == EMPTY))
    pos->halfmove_clock++;
  else
    pos->halfmove_clock = 0;

  // Actually making the move
  pos->board[move->from] = EMPTY_PIECE;
  if (move->type == PROMOTION)
    pos->board[move->to] = (Piece){move->promotion, move->piece.color};
  else
    pos->board[move->to] = move->piece;

  // En passant
  int coeff = (move->piece.color == WHITE) ? 1 : -1;
  if (move->type == EN_PASSANT) {
    int taken_pawn_index = pos->en_passant_square - coeff * 8;
    pos->board[taken_pawn_index] = EMPTY_PIECE;
  }

  // Double push
  if (move->type == DOUBLE_PUSH) {
    pos->en_passant_square = move->to - coeff * 8;
  } else {
    pos->en_passant_square = -1; // Resetting en passant square
  }

  // Castling
  Piece CASTLE_ROOK = (move->piece.color == WHITE) ? WHITE_ROOK : BLACK_ROOK;
  if (move->type == CASTLE_KING) {
    pos->board[move->to + 1] = EMPTY_PIECE;
    pos->board[move->to - 1] = CASTLE_ROOK;
  } else if (move->type == CASTLE_QUEEN) {
    pos->board[move->to - 2] = EMPTY_PIECE;
    pos->board[move->to + 1] = CASTLE_ROOK;
  }

  // Adjusting castling rights
  if (move->piece.type == KING) {
    if (move->piece.color == WHITE)
      pos->castling_rights &= (~FLAG_WK & ~FLAG_WQ);
    if (move->piece.color == BLACK)
      pos->castling_rights &= (~FLAG_BK & ~FLAG_BQ);
  }
  if (move->piece.type == ROOK) {
    if (move->from == 0)
      pos->castling_rights &= ~FLAG_WQ;
    else if (move->from == 7)
      pos->castling_rights &= ~FLAG_WK;
    else if (move->from == 56)
      pos->castling_rights &= ~FLAG_BQ;
    else if (move->from == 63)
      pos->castling_rights &= ~FLAG_BK;
  }

  // Adjusting fullmove number
  if (pos->side_to_move == BLACK)
    pos->fullmove_number++;

  // Switching side to move
  pos->side_to_move = 1 - pos->side_to_move;
}

void unmake_move(Position *pos, Move *move) {
  if (pos == NULL || move == NULL)
    return;

  // Restoring position properties
  pos->castling_rights = move->prev_castling_rights;
  pos->en_passant_square = move->prev_en_passant_square;
  pos->halfmove_clock = move->prev_halfmove_clock;

  // Unmaking the move
  pos->board[move->to] = move->captured;
  pos->board[move->from] = move->piece;

  // En passant
  int coeff = (move->piece.color == WHITE) ? 1 : -1;
  if (move->type == EN_PASSANT) {
    int taken_pawn_index = move->to - coeff * 8;
    pos->board[taken_pawn_index] = (Piece){PAWN, 1 - move->piece.color};
  }

  // Castling
  Piece CASTLE_ROOK = (move->piece.color == WHITE) ? WHITE_ROOK : BLACK_ROOK;
  if (move->type == CASTLE_KING) {
    pos->board[move->to + 1] = CASTLE_ROOK;
    pos->board[move->to - 1] = EMPTY_PIECE;
  } else if (move->type == CASTLE_QUEEN) {
    pos->board[move->to - 2] = CASTLE_ROOK;
    pos->board[move->to + 1] = EMPTY_PIECE;
  }

  // Adjusting fullmove number
  if (pos->side_to_move == WHITE)
    pos->fullmove_number--;

  // Switching side to move
  pos->side_to_move = 1 - pos->side_to_move;
}

void add_move(Move move, MoveList *list) {
  if (list == NULL)
    return;
  list->moves[list->count++] = move;
}

void generate_pawn_moves(Position *pos, MoveList *list, int index) {
  Move move;
  move.from = index;
  move.piece = (Piece){PAWN, pos->side_to_move};
  move.captured = EMPTY_PIECE;
  move.promotion = EMPTY;

  // Moving up one tile
  int is_white = pos->side_to_move == WHITE;
  int rank = index / 8;
  int coeff = (is_white) ? 1 : -1;
  int last_rank = (is_white) ? 7 : 0;
  int second_last_rank = (is_white) ? 6 : 1;

  if (rank != last_rank && pos->board[index + coeff * 8].type == EMPTY) {
    move.to = index + coeff * 8;
    if (rank != second_last_rank) {
      move.type = NORMAL;
      add_move(move, list);
    } else {
      move.type = PROMOTION;
      for (PieceType pt = KNIGHT; pt <= QUEEN; pt++) {
        move.promotion = pt;
        add_move(move, list);
      }
    }
  }

  // Moving up two tiles
  int first_rank = (is_white) ? 1 : 6;
  if (rank == first_rank && pos->board[index + 8 * coeff].type == EMPTY &&
      pos->board[index + 16 * coeff].type == EMPTY) {
    move.to = index + coeff * 16;
    move.type = DOUBLE_PUSH;
    add_move(move, list);
  }

  // En passant
  int right_offset = (is_white) ? 9 : -7;
  int left_offset = (is_white) ? 7 : -9;
  int eps = pos->en_passant_square;

  if (eps != -1 && ((eps == index + right_offset && index % 8 != 7) ||
                    (eps == index + left_offset && index % 8 != 0))) {
    move.to = eps;
    move.type = EN_PASSANT;
    move.captured = (Piece){PAWN, 1 - pos->side_to_move};
    add_move(move, list);
  }

  // Diagonal push
  int file = index % 8;

  if (file != 7 && rank != last_rank) { // Out of bound handling
    Piece right_piece = pos->board[index + right_offset];
    if (right_piece.type != EMPTY &&
        right_piece.color == 1 - pos->side_to_move) { // Right diagonal
      move.to = index + right_offset;
      move.captured = pos->board[index + right_offset];
      if (rank != second_last_rank) {
        move.type = NORMAL; // A CAPTURE type wasn't implemented as it would
                            // only serve as a label
        add_move(move, list);
      } else {
        move.type = PROMOTION;
        for (PieceType pt = KNIGHT; pt <= QUEEN; pt++) {
          move.promotion = pt;
          add_move(move, list);
        }
      }
    }
  }

  if (file != 0 && rank != last_rank) { // Out of bound handling
    Piece left_piece = pos->board[index + left_offset];
    if (left_piece.type != EMPTY &&
        left_piece.color == 1 - pos->side_to_move) { // Left diagonal
      move.to = index + left_offset;
      move.captured = pos->board[index + left_offset];
      if (rank != second_last_rank) {
        move.type = NORMAL;
        add_move(move, list);
      } else {
        move.type = PROMOTION;
        for (PieceType pt = KNIGHT; pt <= QUEEN; pt++) {
          move.promotion = pt;
          add_move(move, list);
        }
      }
    }
  }
}

int knight_in_bound(
    int index,
    int offset) { // Checks whether the knight move is withing board bounds

  int rank = index / 8;
  int file = index % 8;
  switch (offset) {
  case 17:
    return rank <= 5 && file < 7;
    break;
  case 10:
    return rank <= 6 && file < 6;
    break;
  case -6:
    return rank >= 1 && file < 6;
    break;
  case -15:
    return rank >= 2 && file < 7;
    break;
  case -17:
    return rank >= 2 && file > 0;
    break;
  case -10:
    return rank >= 1 && file > 1;
    break;
  case 6:
    return rank <= 6 && file > 1;
    break;
  case 15:
    return rank <= 5 && file > 0;
    break;
  }
}

void generate_knight_moves(Position *pos, MoveList *list, int index) {
  Move move;
  move.from = index;
  move.piece = (Piece){KNIGHT, pos->side_to_move};
  move.promotion = EMPTY;
  move.type = NORMAL;

  int offsets[8] = {17, 10, -6, -15, -17, -10, 6, 15};
  for (int i = 0; i < 8; i++) {
    int offset = offsets[i];
    if (knight_in_bound(index, offset) &&
        pos->board[index + offset].color != pos->side_to_move) {
      move.to = index + offset;
      move.captured = pos->board[move.to];
      add_move(move, list);
    }
  }
}

void generate_sliding_moves(
    Position *pos, MoveList *list, int index, Piece piece,
    int direction_multiplier,
    int bound) { // Helper function for generating bishop, rook and queen moves
  // Generates moves in one direction until blocked or out of bounds
  Move move;
  move.from = index;
  move.piece = piece;
  move.promotion = EMPTY;
  move.type = NORMAL;

  int j = 1;
  while (j <= bound && pos->board[index + j * direction_multiplier].type ==
                           EMPTY) { // Sliding until blocked
    move.to = index + j * direction_multiplier;
    move.captured = EMPTY_PIECE;
    add_move(move, list);
    j++;
  }
  if (j <= bound &&
      pos->board[index + j * direction_multiplier].color ==
          1 - pos->side_to_move) { // Capturing if blocked by enemy
    move.to = index + j * direction_multiplier;
    move.captured = pos->board[index + j * direction_multiplier];
    add_move(move, list);
  }
}

void generate_bishop_moves(Position *pos, MoveList *list, int index) {

  Piece piece = (Piece){BISHOP, pos->side_to_move};

  int rank = index / 8;
  int file = index % 8;
  int upper_right = ((7 - rank) <= (7 - file))
                        ? 7 - rank
                        : 7 - file; // Maximum number of diagonal moves
                                    // in the upper right direction
  int upper_left = ((7 - rank) <= (file)) ? 7 - rank : file;
  int lower_right = ((rank) <= (7 - file)) ? rank : 7 - file;
  int lower_left = ((rank) <= (file)) ? rank : file;

  generate_sliding_moves(pos, list, index, piece, 9,
                         upper_right); // Upper right moves
  generate_sliding_moves(pos, list, index, piece, 7, upper_left);
  generate_sliding_moves(pos, list, index, piece, -7, lower_right);
  generate_sliding_moves(pos, list, index, piece, -9, lower_left);
}

void generate_rook_moves(Position *pos, MoveList *list, int index) {

  Piece piece = (Piece){ROOK, pos->side_to_move};

  int rank = index / 8;
  int file = index % 8;
  int right = 7 - file; // Maximum number of straight moves
  // in the right direction
  int left = file;
  int upper = 7 - rank;
  int lower = rank;

  generate_sliding_moves(pos, list, index, piece, 1,
                         right); // Right moves
  generate_sliding_moves(pos, list, index, piece, -1, left);
  generate_sliding_moves(pos, list, index, piece, 8, upper);
  generate_sliding_moves(pos, list, index, piece, -8, lower);
}

void generate_queen_moves(Position *pos, MoveList *list, int index) {

  Piece piece = (Piece){QUEEN, pos->side_to_move};

  int rank = index / 8;
  int file = index % 8;

  int upper_right = ((7 - rank) <= (7 - file)) ? 7 - rank : 7 - file;
  int upper_left = ((7 - rank) <= (file)) ? 7 - rank : file;
  int lower_right = ((rank) <= (7 - file)) ? rank : 7 - file;
  int lower_left = ((rank) <= (file)) ? rank : file;
  int right = 7 - file;
  int left = file;
  int upper = 7 - rank;
  int lower = rank;

  generate_sliding_moves(pos, list, index, piece, 9, upper_right);
  generate_sliding_moves(pos, list, index, piece, 7, upper_left);
  generate_sliding_moves(pos, list, index, piece, -7, lower_right);
  generate_sliding_moves(pos, list, index, piece, -9, lower_left);
  generate_sliding_moves(pos, list, index, piece, 1, right);
  generate_sliding_moves(pos, list, index, piece, -1, left);
  generate_sliding_moves(pos, list, index, piece, 8, upper);
  generate_sliding_moves(pos, list, index, piece, -8, lower);
}

int king_in_bound(int index, int offset) {

  int rank = index / 8;
  int file = index % 8;
  switch (offset) {
  case 1:
    return file < 7;
    break;
  case -7:
    return rank >= 1 && file < 7;
    break;
  case -8:
    return rank >= 1;
    break;
  case -9:
    return rank >= 1 && file > 0;
    break;
  case -1:
    return file > 0;
    break;
  case 7:
    return rank <= 6 && file > 0;
    break;
  case 8:
    return rank <= 6;
    break;
  case 9:
    return rank <= 6 && file < 7;
    break;
  }
}

void generate_king_moves(Position *pos, MoveList *list, int index) {
  Move move;
  move.from = index;
  move.piece = (Piece){KING, pos->side_to_move};
  move.promotion = EMPTY;
  move.type = NORMAL;

  int offsets[8] = {1, -7, -8, -9, -1, 7, 8, 9};
  for (int i = 0; i < 8; i++) { // Standard moves
    int offset = offsets[i];
    if (king_in_bound(index, offset) &&
        pos->board[index + offset].color != pos->side_to_move) {
      move.to = index + offset;
      move.captured = pos->board[move.to];
      add_move(move, list);
    }
  }

  move.captured = EMPTY_PIECE;
  int FLAG_K = (pos->side_to_move == WHITE) ? FLAG_WK : FLAG_BK;
  int FLAG_Q = (pos->side_to_move == WHITE) ? FLAG_WQ : FLAG_BQ;

  if (pos->castling_rights & FLAG_K && pos->board[index + 1].type == EMPTY &&
      pos->board[index + 2].type == EMPTY) { // Kingside
    move.type = CASTLE_KING;
    move.to = index + 2;
    add_move(move, list);
  }

  if (pos->castling_rights & FLAG_Q && pos->board[index - 1].type == EMPTY &&
      pos->board[index - 2].type == EMPTY &&
      pos->board[index - 3].type == EMPTY) { // Queenside
    move.type = CASTLE_QUEEN;
    move.to = index - 2;
    add_move(move, list);
  }
}

void generate_moves(Position *pos, MoveList *list) {
  if (pos == NULL || list == NULL)
    return;

  for (int index = 0; index < 64; index++) {
    Piece current = pos->board[index];

    if (current.color == pos->side_to_move) {
      switch (current.type) {
      case PAWN:
        generate_pawn_moves(pos, list, index);
        break;
      case KNIGHT:
        generate_knight_moves(pos, list, index);
        break;
      case BISHOP:
        generate_bishop_moves(pos, list, index);
        break;
      case ROOK:
        generate_rook_moves(pos, list, index);
        break;
      case QUEEN:
        generate_queen_moves(pos, list, index);
        break;
      case KING:
        generate_king_moves(pos, list, index);
        break;
      }
    }
  }
}

int is_in_check(Position *pos, Color side) {
  if (pos == NULL)
    return 0;

  // Finding the king's square
  int king_index = 0;
  while (king_index < 64 && !(pos->board[king_index].type == KING &&
                              pos->board[king_index].color == side)) {
    king_index++;
  }

  if (king_index == 64)
    return -1;

  // Generating all pseudo-legal moves of the opponent
  int bck = pos->side_to_move;
  pos->side_to_move = 1 - side;
  MoveList list;
  list.count = 0;
  generate_moves(pos, &list);
  pos->side_to_move = bck;

  // Checking if any land on the king's square
  for (int i = 0; i < list.count; i++) {
    Move move = list.moves[i];
    if (move.to == king_index)
      return 1;
  }

  return 0;
}

int perft(Position *pos, int depth) {
  if (pos == NULL)
    return 0;

  if (depth == 0)
    return 1;

  else {
    int count = 0;

    MoveList list;
    list.count = 0;
    generate_moves(pos, &list);
    for (int i = 0; i < list.count; i++) {
      Move move = list.moves[i];
      make_move(pos, &move);
      if (!is_in_check(pos, 1 - pos->side_to_move))
        count += perft(pos, depth - 1);
      unmake_move(pos, &move);
    }
    return count;
  }
}