#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "include/eval.h"
#include "include/search.h"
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

void print_move(Move best_move) {
    // Les colonnes vont de 'a' à 'h'
    char files[] = "abcdefgh";
    // Les rangées vont de '1' à '8'
    char ranks[] = "12345678";

    // Calcul des coordonnées de la case de départ
    int from_file = best_move.from % 8;
    int from_rank = best_move.from / 8;

    // Calcul des coordonnées de la case d'arrivée
    int to_file = best_move.to % 8;
    int to_rank = best_move.to / 8;

    // Affichage des 4 caractères (ex: e2e4)
    printf("%c%c%c%c", files[from_file], ranks[from_rank], files[to_file], ranks[to_rank]);

    // Affichage de la pièce de promotion si nécessaire (ex: e7e8q)
    // Adapte les noms des constantes PROMOTION, KNIGHT, etc., selon ton code
    if (best_move.type == PROMOTION) {
        char prom = 'q'; // Dame par défaut
        if (best_move.promotion == KNIGHT) prom = 'n';
        else if (best_move.promotion == BISHOP) prom = 'b';
        else if (best_move.promotion == ROOK) prom = 'r';
        else if (best_move.promotion == QUEEN) prom = 'q';
        
        printf("%c", prom);
    }
}

Move parse_move_string(Position *pos, char *move_str) {
    MoveList move_list;
    move_list.count = 0;
    generate_moves(pos, &move_list);

    int from_file = move_str[0] - 'a';
    int from_rank = move_str[1] - '1';
    int to_file   = move_str[2] - 'a';
    int to_rank   = move_str[3] - '1';

    int from_sq = from_rank * 8 + from_file;
    int to_sq   = to_rank * 8 + to_file;

    for (int i = 0; i < move_list.count; i++) {
        Move move = move_list.moves[i];
        if (move.from == from_sq && move.to == to_sq) {
            
            if (move_str[4] != '\0') {
                char promoted_char = move_str[4];
            }

            return move; 
        }
    }
    Move invalid_move;
    invalid_move.from = 0;
    invalid_move.to = 0;
    return invalid_move;
}

int main() {
    char line[2048];
    Position pos;
    
    setbuf(stdout, NULL);

    parse_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", &pos);

    while (fgets(line, sizeof(line), stdin)) {
        
        line[strcspn(line, "\n")] = 0;

        if (strncmp(line, "uci", 3) == 0) {
            printf("id name MyEngine 1.0\n");
            printf("id author YourName\n");
            printf("uciok\n");
            
        } else if (strncmp(line, "isready", 7) == 0) {
            printf("readyok\n");
            
        } else if (strncmp(line, "ucinewgame", 10) == 0) {
            
        } else if (strncmp(line, "position", 8) == 0) {
            if (strstr(line, "startpos")) {
                parse_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", &pos);
            } else if (strstr(line, "fen")) {
                char *fen_ptr = strstr(line, "fen ") + 4;
                parse_fen(fen_ptr, &pos);
            }

            char *moves_ptr = strstr(line, "moves ");
            if (moves_ptr != NULL) {
                moves_ptr += 6; 
                char *token = strtok(moves_ptr, " ");
                while (token != NULL) {
                    
                    Move m = parse_move_string(&pos, token);
                    
                    make_move(&pos, &m);
                    
                    token = strtok(NULL, " ");
                }
            }
            
        } else if (strncmp(line, "go", 2) == 0) {
            int depth = 5; 
            
            Move best_move = get_best_move(&pos, depth);
            
            printf("bestmove ");
            print_move(best_move); 
            printf("\n");
            
        } else if (strncmp(line, "quit", 4) == 0) {
            break;
        }
    }

    return 0;
}