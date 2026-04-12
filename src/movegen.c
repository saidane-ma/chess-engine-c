
#include "../include/movegen.h"
#include <stdlib.h>
#include <stdio.h>
#include <hash.h>

void make_move(Position *pos, Move *move) {
  if (pos == NULL || move == NULL)
    return;

  pos->history_hashes[pos->history_ply] = pos->hash;
  pos->history_ply++;
    // Storing previous position properties
  move->prev_castling_rights = pos->castling_rights;
  move->prev_en_passant_square = pos->en_passant_square;
  move->prev_halfmove_clock = pos->halfmove_clock;

  if (pos->en_passant_square != -1)
    pos->hash ^= en_passant_keys[pos->en_passant_square % 8];
  pos->hash ^= castle_keys[pos->castling_rights];

  // Adjusting halfmove clock
  if (!(move->piece.type == PAWN) && (move->captured.type == EMPTY))
    pos->halfmove_clock++;
  else
    pos->halfmove_clock = 0;
  
  pos->hash ^= piece_keys[move->piece.color][move->piece.type][move->from];

  // Actually making the move
  pos->board[move->from] = EMPTY_PIECE;
  if (move->type == PROMOTION){
    pos->board[move->to] = (Piece){move->promotion, move->piece.color};
    pos->hash ^= piece_keys[move->piece.color][move->promotion][move->to];}
  else{
    pos->board[move->to] = move->piece;
    pos->hash ^= piece_keys[move->piece.color][move->piece.type][move->to];}

  if (move->piece.type == KING) {
      pos->king_sq[move->piece.color] = move->to;
  }

  if (move->captured.type != EMPTY)
    pos->hash ^= piece_keys[move->captured.color][move->captured.type][move->to];
  
  // En passant
  int coeff = (move->piece.color == WHITE) ? 1 : -1;
  if (move->type == EN_PASSANT) {
    int taken_pawn_index = pos->en_passant_square - coeff * 8;
    pos->board[taken_pawn_index] = EMPTY_PIECE;
    pos->hash ^= piece_keys[1 - move->piece.color][PAWN][taken_pawn_index];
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
    pos->hash ^= piece_keys[move->piece.color][ROOK][move->to + 1];
    pos->hash ^= piece_keys[move->piece.color][ROOK][move->to - 1];
    pos->board[move->to + 1] = EMPTY_PIECE;
    pos->board[move->to - 1] = CASTLE_ROOK;
  } else if (move->type == CASTLE_QUEEN) {
    pos->hash ^= piece_keys[move->piece.color][ROOK][move->to - 2];
    pos->hash ^= piece_keys[move->piece.color][ROOK][move->to + 1];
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
  if (move->to == 0)
    pos->castling_rights &= ~FLAG_WQ;
  else if (move->to == 7)
    pos->castling_rights &= ~FLAG_WK;
  else if (move->to == 56)
    pos->castling_rights &= ~FLAG_BQ;
  else if (move->to == 63)
    pos->castling_rights &= ~FLAG_BK;

  if (pos->en_passant_square != -1)
    pos->hash ^= en_passant_keys[pos->en_passant_square % 8];
  pos->hash ^= castle_keys[pos->castling_rights];

  // Adjusting fullmove number
  if (pos->side_to_move == BLACK)
    pos->fullmove_number++;

  pos->hash ^= side_key;

  // Switching side to move
  pos->side_to_move = 1 - pos->side_to_move;
}

void unmake_move(Position *pos, Move *move) {
  if (pos == NULL || move == NULL)
    return;
  pos->history_ply--;
  pos->hash = pos->history_hashes[pos->history_ply];
  // Restoring position properties
  pos->castling_rights = move->prev_castling_rights;
  pos->en_passant_square = move->prev_en_passant_square;
  pos->halfmove_clock = move->prev_halfmove_clock;

  // Unmaking the move
  pos->board[move->to] = move->captured;
  pos->board[move->from] = move->piece;

  if (move->piece.type == KING) {
      pos->king_sq[move->piece.color] = move->from;
  }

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
    move.captured = EMPTY_PIECE; 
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
    if (knight_in_bound(index, offset)) {
    Piece target = pos->board[index + offset];
    // Valide si la case est vide OU si c'est une pièce ennemie
      if (target.type == EMPTY || target.color != pos->side_to_move) {
          move.to = index + offset;
          move.captured = target;
          add_move(move, list);
      }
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

// Renvoie 1 si la case 'square' est attaquée par le camp 'attacker_side', 0 sinon
int is_square_attacked(Position *pos, int square, Color attacker_side) {
    if (pos == NULL) return 0;

    int file = square % 8;

    // 1. Attaques de Pions
    // Si l'attaquant est Blanc (ses pions montent, +8), il attaque vers le haut de son point de vue, 
    // donc en regardant DEPUIS la cible, on cherche vers le bas (-8).
    int pawn_dir = (attacker_side == WHITE) ? -1 : 1; 
    
    // Diagonale gauche (du point de vue de la cible)
    if (file > 0) {
        int left_diag = square + pawn_dir * 8 - 1;
        if (left_diag >= 0 && left_diag < 64 && 
            pos->board[left_diag].type == PAWN && 
            pos->board[left_diag].color == attacker_side) {
            return 1;
        }
    }
    // Diagonale droite (du point de vue de la cible)
    if (file < 7) {
        int right_diag = square + pawn_dir * 8 + 1;
        if (right_diag >= 0 && right_diag < 64 && 
            pos->board[right_diag].type == PAWN && 
            pos->board[right_diag].color == attacker_side) {
            return 1;
        }
    }

    // 2. Attaques de Cavaliers
    int knight_offsets[8] = {17, 10, -6, -15, -17, -10, 6, 15};
    for (int i = 0; i < 8; i++) {
        if (knight_in_bound(square, knight_offsets[i])) {
            int target = square + knight_offsets[i];
            if (pos->board[target].type == KNIGHT && pos->board[target].color == attacker_side) return 1;
        }
    }

    // 3. Attaques de Rois (utile pour empêcher les deux rois de se coller)
    int king_offsets[8] = {1, -7, -8, -9, -1, 7, 8, 9};
    for (int i = 0; i < 8; i++) {
        if (king_in_bound(square, king_offsets[i])) {
            int target = square + king_offsets[i];
            if (pos->board[target].type == KING && pos->board[target].color == attacker_side) return 1;
        }
    }

    // 4. Attaques Coulissantes (Fous, Tours, Reines)
    // Astuce : On utilise votre fonction 'king_in_bound' car elle valide exactement 
    // un pas de 1 case dans les 8 directions possibles sans sortir du plateau !
    
    // 4a. Lignes et Colonnes (Tours et Reines)
    int straight_offsets[4] = {8, -8, 1, -1};
    for (int i = 0; i < 4; i++) {
        int offset = straight_offsets[i];
        int current_sq = square;
        while (king_in_bound(current_sq, offset)) { 
            current_sq += offset;
            Piece p = pos->board[current_sq];
            if (p.type != EMPTY) {
                if (p.color == attacker_side && (p.type == ROOK || p.type == QUEEN)) return 1;
                break; // Rayon bloqué par une pièce (amie, ou ennemie incapable d'aller tout droit)
            }
        }
    }

    // 4b. Diagonales (Fous et Reines)
    int diag_offsets[4] = {9, -9, 7, -7};
    for (int i = 0; i < 4; i++) {
        int offset = diag_offsets[i];
        int current_sq = square;
        while (king_in_bound(current_sq, offset)) {
            current_sq += offset;
            Piece p = pos->board[current_sq];
            if (p.type != EMPTY) {
                if (p.color == attacker_side && (p.type == BISHOP || p.type == QUEEN)) return 1;
                break;
            }
        }
    }

    return 0;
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
    if (king_in_bound(index, offset)){
      Piece target = pos->board[index + offset];
    // Valide si la case est vide OU si c'est une pièce ennemie
    if (target.type == EMPTY || target.color != pos->side_to_move) {
        move.to = index + offset;
        move.captured = target;
        add_move(move, list);}

    }
  }

  move.captured = EMPTY_PIECE;
  int FLAG_K = (pos->side_to_move == WHITE) ? FLAG_WK : FLAG_BK;
  int FLAG_Q = (pos->side_to_move == WHITE) ? FLAG_WQ : FLAG_BQ;
  Color enemy = 1 - pos->side_to_move;

  if (pos->castling_rights & FLAG_K && 
      pos->board[index + 1].type == EMPTY && pos->board[index + 2].type == EMPTY) { 
      
      // VÉRIFICATION : Le roi n'est pas en échec, et ne traverse pas une case attaquée
      if (!is_square_attacked(pos, index, enemy) && 
          !is_square_attacked(pos, index + 1, enemy)) {
          move.type = CASTLE_KING;
          move.to = index + 2;
          add_move(move, list);
      }
  }

  // ROQUE CÔTÉ REINE (Grand Roque)
  if (pos->castling_rights & FLAG_Q && 
      pos->board[index - 1].type == EMPTY && pos->board[index - 2].type == EMPTY && pos->board[index - 3].type == EMPTY) { 
      
      // VÉRIFICATION : Le roi n'est pas en échec, et ne traverse pas une case attaquée
      if (!is_square_attacked(pos, index, enemy) && 
          !is_square_attacked(pos, index - 1, enemy)) {
          move.type = CASTLE_QUEEN;
          move.to = index - 2;
          add_move(move, list);
      }
  }
}

void generate_moves(Position *pos, MoveList *list) {
  list->count = 0;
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
    if (pos == NULL) return 0;

    return is_square_attacked(pos, pos->king_sq[side], 1 - side);
}

static void generate_pawn_captures(Position *pos, MoveList *list, int index) {
    Move move;
    move.from      = index;
    move.piece     = (Piece){PAWN, pos->side_to_move};
    move.promotion = EMPTY;

    int is_white       = (pos->side_to_move == WHITE);
    int coeff          = is_white ? 1 : -1;
    int rank           = index / 8;
    int file           = index % 8;
    int last_rank      = is_white ? 7 : 0;
    int second_last    = is_white ? 6 : 1;
    int right_offset   = is_white ? 9 : -7;
    int left_offset    = is_white ? 7 : -9;

    if (file != 7 && rank != last_rank) {
        Piece rp = pos->board[index + right_offset];
        if (rp.type != EMPTY && rp.color != pos->side_to_move) {
            move.to       = index + right_offset;
            move.captured = rp;
            if (rank != second_last) {
                move.type = NORMAL;
                add_move(move, list);
            } else {
                move.type = PROMOTION;
                for (PieceType pt = KNIGHT; pt <= QUEEN; pt++) {
                    move.promotion = pt;
                    add_move(move, list);
                }
                move.promotion = EMPTY;
            }
        }
    }

    if (file != 0 && rank != last_rank) {
        Piece lp = pos->board[index + left_offset];
        if (lp.type != EMPTY && lp.color != pos->side_to_move) {
            move.to       = index + left_offset;
            move.captured = lp;
            if (rank != second_last) {
                move.type = NORMAL;
                add_move(move, list);
            } else {
                move.type = PROMOTION;
                for (PieceType pt = KNIGHT; pt <= QUEEN; pt++) {
                    move.promotion = pt;
                    add_move(move, list);
                }
                move.promotion = EMPTY;
            }
        }
    }

    int eps = pos->en_passant_square;
    if (eps != -1) {
        if ((file != 7 && eps == index + right_offset) ||
            (file != 0 && eps == index + left_offset)) {
            move.to       = eps;
            move.type     = EN_PASSANT;
            move.captured = EMPTY_PIECE;
            add_move(move, list);
        }
    }

    if (rank == second_last && pos->board[index + coeff * 8].type == EMPTY) {
        move.to       = index + coeff * 8;
        move.captured = EMPTY_PIECE;
        move.type     = PROMOTION;
        move.promotion = QUEEN;
        add_move(move, list);
        move.promotion = EMPTY;
    }
}

static void generate_knight_captures(Position *pos, MoveList *list, int index) {
    Move move;
    move.from      = index;
    move.piece     = (Piece){KNIGHT, pos->side_to_move};
    move.promotion = EMPTY;
    move.type      = NORMAL;

    int offsets[8] = {17, 10, -6, -15, -17, -10, 6, 15};
    for (int i = 0; i < 8; i++) {
        int offset = offsets[i];
        if (!knight_in_bound(index, offset)) continue;
        Piece target = pos->board[index + offset];
        if (target.type != EMPTY && target.color != pos->side_to_move) {
            move.to       = index + offset;
            move.captured = target;
            add_move(move, list);
        }
    }
}

static void generate_sliding_captures(Position *pos, MoveList *list, int index,
                                      Piece piece, int dir, int bound) {
    Move move;
    move.from      = index;
    move.piece     = piece;
    move.promotion = EMPTY;
    move.type      = NORMAL;

    int j = 1;
    while (j <= bound &&
           pos->board[index + j * dir].type == EMPTY) {
        j++;
    }
    if (j <= bound &&
        pos->board[index + j * dir].color == 1 - pos->side_to_move) {
        move.to       = index + j * dir;
        move.captured = pos->board[index + j * dir];
        add_move(move, list);
    }
}

static void generate_bishop_captures(Position *pos, MoveList *list, int index) {
    Piece piece   = (Piece){BISHOP, pos->side_to_move};
    int rank      = index / 8;
    int file      = index % 8;
    int ur        = ((7 - rank) <= (7 - file)) ? 7 - rank : 7 - file;
    int ul        = ((7 - rank) <= file)       ? 7 - rank : file;
    int lr        = (rank <= (7 - file))       ? rank     : 7 - file;
    int ll        = (rank <= file)             ? rank     : file;

    generate_sliding_captures(pos, list, index, piece,  9, ur);
    generate_sliding_captures(pos, list, index, piece,  7, ul);
    generate_sliding_captures(pos, list, index, piece, -7, lr);
    generate_sliding_captures(pos, list, index, piece, -9, ll);
}

static void generate_rook_captures(Position *pos, MoveList *list, int index) {
    Piece piece = (Piece){ROOK, pos->side_to_move};
    int rank    = index / 8;
    int file    = index % 8;

    generate_sliding_captures(pos, list, index, piece,  1, 7 - file);
    generate_sliding_captures(pos, list, index, piece, -1, file);
    generate_sliding_captures(pos, list, index, piece,  8, 7 - rank);
    generate_sliding_captures(pos, list, index, piece, -8, rank);
}

static void generate_queen_captures(Position *pos, MoveList *list, int index) {
    Piece piece = (Piece){QUEEN, pos->side_to_move};
    int rank    = index / 8;
    int file    = index % 8;
    int ur      = ((7 - rank) <= (7 - file)) ? 7 - rank : 7 - file;
    int ul      = ((7 - rank) <= file)       ? 7 - rank : file;
    int lr      = (rank <= (7 - file))       ? rank     : 7 - file;
    int ll      = (rank <= file)             ? rank     : file;

    generate_sliding_captures(pos, list, index, piece,  9, ur);
    generate_sliding_captures(pos, list, index, piece,  7, ul);
    generate_sliding_captures(pos, list, index, piece, -7, lr);
    generate_sliding_captures(pos, list, index, piece, -9, ll);
    generate_sliding_captures(pos, list, index, piece,  1, 7 - file);
    generate_sliding_captures(pos, list, index, piece, -1, file);
    generate_sliding_captures(pos, list, index, piece,  8, 7 - rank);
    generate_sliding_captures(pos, list, index, piece, -8, rank);
}

static void generate_king_captures(Position *pos, MoveList *list, int index) {
    Move move;
    move.from      = index;
    move.piece     = (Piece){KING, pos->side_to_move};
    move.promotion = EMPTY;
    move.type      = NORMAL;

    int offsets[8] = {1, -7, -8, -9, -1, 7, 8, 9};
    for (int i = 0; i < 8; i++) {
        int offset = offsets[i];
        if (!king_in_bound(index, offset)) continue;
        Piece target = pos->board[index + offset];
        if (target.type != EMPTY && target.color != pos->side_to_move) {
            move.to       = index + offset;
            move.captured = target;
            add_move(move, list);
        }
    }
}

void generate_captures(Position *pos, MoveList *list) {
    list->count = 0;
    if (pos == NULL || list == NULL)
        return;

    for (int index = 0; index < 64; index++) {
        Piece current = pos->board[index];
        if (current.color != pos->side_to_move) continue;

        switch (current.type) {
        case PAWN:
            generate_pawn_captures(pos, list, index);
            break;
        case KNIGHT:
            generate_knight_captures(pos, list, index);
            break;
        case BISHOP:
            generate_bishop_captures(pos, list, index);
            break;
        case ROOK:
            generate_rook_captures(pos, list, index);
            break;
        case QUEEN:
            generate_queen_captures(pos, list, index);
            break;
        case KING:
            generate_king_captures(pos, list, index);
            break;
        default:
            break;
        }
    }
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

void perft_divide(Position *pos, int depth) {
  if (pos == NULL || depth == 0)
    return;

  MoveList list;
  list.count = 0;
  generate_moves(pos, &list);
  
  // On utilise unsigned long long pour éviter les dépassements (overflow)
  unsigned long long total_nodes = 0; 
  int legal_moves = 0;

  printf("\n--- Perft Divide (Profondeur %d) ---\n", depth);

  for (int i = 0; i < list.count; i++) {
    Move move = list.moves[i];
    
    make_move(pos, &move);
    
    // Si le coup est légal (ne laisse pas le roi en échec)
    if (!is_in_check(pos, 1 - pos->side_to_move)) {
      legal_moves++;
      
      // On compte les nœuds de cette branche spécifique
      unsigned long long nodes = perft(pos, depth - 1);
      total_nodes += nodes;
      
      // --- AFFICHAGE ---
      // Idéalement, remplace la ligne en dessous par une fonction qui affiche
      // ton coup au format algébrique (ex: "e2e4").
      // print_move(move); 
      printf("Coup index %d : %llu\n", i, nodes); 
    }
    
    unmake_move(pos, &move);
  }

  printf("\n--------------------------\n");
  printf("Coups legaux : %d\n", legal_moves);
  printf("Noeuds totaux: %llu\n", total_nodes);
  printf("--------------------------\n");
}