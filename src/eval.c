#include "../include/eval.h"
#include <stdlib.h>
#include <stdio.h>

const int pawn_pst[64] = {
      0,  0,  0,  0,  0,  0,  0,  0,
     50, 50, 50, 50, 50, 50, 50, 50,
     10, 10, 20, 30, 30, 20, 10, 10,
      5,  5, 10, 25, 25, 10,  5,  5,
      0,  0,  0, 20, 20,  0,  0,  0,
      5, -5,-10,  0,  0,-10, -5,  5,
      5, 10, 10,-20,-20, 10, 10,  5,
      0,  0,  0,  0,  0,  0,  0,  0
};

const int knight_pst[64] = {
    -50,-40,-30,-30,-30,-30,-40,-50,
    -40,-20,  0,  0,  0,  0,-20,-40,
    -30,  0, 10, 15, 15, 10,  0,-30,
    -30,  5, 15, 20, 20, 15,  5,-30,
    -30,  0, 15, 20, 20, 15,  0,-30,
    -30,  5, 10, 15, 15, 10,  5,-30,
    -40,-20,  0,  5,  5,  0,-20,-40,
    -50,-40,-30,-30,-30,-30,-40,-50
};

int get_piece_value(PieceType pt) {
    switch(pt) {
        case PAWN:   return 100;
        case KNIGHT: return 320;
        case BISHOP: return 330;
        case ROOK:   return 500;
        case QUEEN:  return 900;
        case KING:   return 20000;
        default:     return 0;
    }
}

const int bishop_pst[64] = {
    -20,-10,-10,-10,-10,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5, 10, 10,  5,  0,-10,
    -10,  5,  5, 10, 10,  5,  5,-10,
    -10,  0, 10, 10, 10, 10,  0,-10,
    -10, 10, 10, 10, 10, 10, 10,-10,
    -10,  5,  0,  0,  0,  0,  5,-10,
    -20,-10,-10,-10,-10,-10,-10,-20,
};

const int rook_pst[64] = {
      0,  0,  0,  0,  0,  0,  0,  0,
      5, 10, 10, 10, 10, 10, 10,  5,
     -5,  0,  0,  0,  0,  0,  0, -5,
     -5,  0,  0,  0,  0,  0,  0, -5,
     -5,  0,  0,  0,  0,  0,  0, -5,
     -5,  0,  0,  0,  0,  0,  0, -5,
     -5,  0,  0,  0,  0,  0,  0, -5,
      0,  0,  0,  5,  5,  0,  0,  0
};

const int queen_pst[64] = {
    -20,-10,-10, -5, -5,-10,-10,-20,
    -10,  0,  0,  0,  0,  0,  0,-10,
    -10,  0,  5,  5,  5,  5,  0,-10,
     -5,  0,  5,  5,  5,  5,  0, -5,
      0,  0,  5,  5,  5,  5,  0, -5,
    -10,  5,  5,  5,  5,  5,  0,-10,
    -10,  0,  5,  0,  0,  0,  0,-10,
    -20,-10,-10, -5, -5,-10,-10,-20
};

const int king_pst[64] = {
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -30,-40,-40,-50,-50,-40,-40,-30,
    -20,-30,-30,-40,-40,-30,-30,-20,
    -10,-20,-20,-20,-20,-20,-20,-10,
     20, 20,  0,  0,  0,  0, 20, 20,
     20, 30, 10,  0,  0, 10, 30, 20
};

const int king_endgame_pst[64] = {
    -50,-40,-30,-20,-20,-30,-40,-50,
    -30,-20,-10,  0,  0,-10,-20,-30,
    -30,-10, 20, 30, 30, 20,-10,-30,
    -30,-10, 30, 40, 40, 30,-10,-30,
    -30,-10, 30, 40, 40, 30,-10,-30,
    -30,-10, 20, 30, 30, 20,-10,-30,
    -30,-30,  0,  0,  0,  0,-30,-30,
    -50,-30,-30,-30,-30,-30,-30,-50
};

int evaluate(Position *pos) {
    int score = 0;
    int non_pawn_material = 0;
    
    // Pour mémoriser où sont les rois et calculer leur score à la fin
    int w_king_sq = -1;
    int b_king_sq = -1;

    // UNE SEULE BOUCLE de 64 cases
    for (int i = 0; i < 64; i++) {
        Piece p = pos->board[i];
        if (p.type == EMPTY) continue;

        int value = get_piece_value(p.type);
        int pst_index = (p.color == WHITE) ? i : (i ^ 56);
        int pst_bonus = 0;

        // Si c'est un roi, on sauvegarde sa position pour plus tard
        if (p.type == KING) {
            if (p.color == WHITE) w_king_sq = pst_index;
            else b_king_sq = pst_index;
            continue; 
        }

        // Si ce n'est pas un pion (et pas un roi, déjà filtré), c'est du matériel lourd
        if (p.type != PAWN) {
            non_pawn_material += value;
        }

        // Bonus PST pour les autres pièces
        switch (p.type) {
            case PAWN:   pst_bonus = pawn_pst[pst_index];   break;
            case KNIGHT: pst_bonus = knight_pst[pst_index]; break;
            case BISHOP: pst_bonus = bishop_pst[pst_index]; break;
            case ROOK:   pst_bonus = rook_pst[pst_index];   break;
            case QUEEN:  pst_bonus = queen_pst[pst_index];  break;
            default: break;
        }

        if (p.color == WHITE) score += (value + pst_bonus);
        else score -= (value + pst_bonus);
    }

    // --- FIN DE LA BOUCLE ---
    // On sait maintenant si on est en finale !
    int is_endgame = (non_pawn_material < 1500);

    // On ajoute le score du Roi Blanc
    if (w_king_sq != -1) {
        int king_bonus = is_endgame ? king_endgame_pst[w_king_sq] : king_pst[w_king_sq];
        score += (get_piece_value(KING) + king_bonus);
    }
    // On ajoute le score du Roi Noir
    if (b_king_sq != -1) {
        int king_bonus = is_endgame ? king_endgame_pst[b_king_sq] : king_pst[b_king_sq];
        score -= (get_piece_value(KING) + king_bonus);
    }

    return (pos->side_to_move == WHITE) ? score : -score;
}