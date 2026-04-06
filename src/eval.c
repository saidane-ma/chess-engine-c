#include "../include/eval.h"
#include <stdlib.h>
#include <stdio.h>

// Valeurs matérielles standard (en centipions)
#define PAWN_VALUE   100
#define KNIGHT_VALUE 300
#define BISHOP_VALUE 300
#define ROOK_VALUE   500
#define QUEEN_VALUE  900

int evaluate(Position *pos) {
    int score = 0;

    // On parcourt les 64 cases de l'échiquier
    for (int i = 0; i < 64; i++) {
        Piece p = pos->board[i];

        // Si la case est vide, on passe à la suivante
        if (p.type == EMPTY) {
            continue;
        }

        int piece_value = 0;

        // On assigne la valeur en fonction du type de la pièce
        switch (p.type) {
            case PAWN:   
                piece_value = PAWN_VALUE; 
                break;
            case KNIGHT: 
                piece_value = KNIGHT_VALUE; 
                break;
            case BISHOP: 
                piece_value = BISHOP_VALUE; 
                break;
            case ROOK:   
                piece_value = ROOK_VALUE; 
                break;
            case QUEEN:  
                piece_value = QUEEN_VALUE; 
                break;
            case KING:
                // Le Roi ne peut pas être capturé, sa valeur matérielle pure 
                // n'a pas besoin d'être comptée dans une évaluation de base.
                piece_value = 0; 
                break;
        }

        // On ajoute pour les Blancs, on soustrait pour les Noirs
        if (p.color == WHITE) {
            score += piece_value;
        } else if (p.color == BLACK) {
            score -= piece_value;
        }
    }

    return score;
}