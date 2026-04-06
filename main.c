#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "include/movegen.h"

void clear_board(Position *pos) {
    for (int i = 0; i < 64; i++) {
        pos->board[i] = (Piece){EMPTY, WHITE}; // EMPTY doit valoir 0 ou un équivalent dans votre enum
    }
}

void init_start_position(Position *pos) {
    clear_board(pos);

    // Placement des Pions
    for (int i = 8; i <= 15; i++) pos->board[i] = (Piece){PAWN, WHITE};
    for (int i = 48; i <= 55; i++) pos->board[i] = (Piece){PAWN, BLACK};

    // Placement des pièces Blanches (Rangée 0)
    pos->board[0] = (Piece){ROOK, WHITE};
    pos->board[1] = (Piece){KNIGHT, WHITE};
    pos->board[2] = (Piece){BISHOP, WHITE};
    pos->board[3] = (Piece){QUEEN, WHITE};
    pos->board[4] = (Piece){KING, WHITE};
    pos->board[5] = (Piece){BISHOP, WHITE};
    pos->board[6] = (Piece){KNIGHT, WHITE};
    pos->board[7] = (Piece){ROOK, WHITE};

    // Placement des pièces Noires (Rangée 7)
    pos->board[56] = (Piece){ROOK, BLACK};
    pos->board[57] = (Piece){KNIGHT, BLACK};
    pos->board[58] = (Piece){BISHOP, BLACK};
    pos->board[59] = (Piece){QUEEN, BLACK};
    pos->board[60] = (Piece){KING, BLACK};
    pos->board[61] = (Piece){BISHOP, BLACK};
    pos->board[62] = (Piece){KNIGHT, BLACK};
    pos->board[63] = (Piece){ROOK, BLACK};

    // Initialisation des propriétés de la position
    pos->side_to_move = WHITE;
    
    // Assurez-vous que ces flags correspondent à vos macros (ex: 1, 2, 4, 8)
    pos->castling_rights = FLAG_WK | FLAG_WQ | FLAG_BK | FLAG_BQ; 
    
    pos->en_passant_square = -1; // -1 signifie aucune case en passant disponible
    pos->halfmove_clock = 0;
    pos->fullmove_number = 1;
}

int main() {
    Position pos;
    init_position(&pos);

    int max_depth = 5;

    printf("=== TEST GLOBAL PERFT ===\n");
    for (int depth = 1; depth <= max_depth; depth++) {
        clock_t start_time = clock();
        
        long long nodes = perft(&pos, depth);
        
        clock_t end_time = clock();
        double time_spent = (double)(end_time - start_time) / CLOCKS_PER_SEC;

        printf("Profondeur %d : %lld noeuds trouves en %.3f secondes", depth, nodes, time_spent);
        
        if (time_spent > 0.0) {
            long long nps = (long long)(nodes / time_spent);
            printf(" (%lld NPS)\n", nps);
        } else {
            printf("\n");
        }
    }
    
     //printf("\n=== TEST DIVIDE (Profondeur %d) ===\n", max_depth);
     //perft_divide(&pos, max_depth);

    printf("\nTest termine.\n");
    return 0;
}