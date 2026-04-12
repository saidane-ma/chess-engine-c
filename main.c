#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <stdint.h>
#include "include/eval.h"
#include "include/search.h"
#include "include/movegen.h"
#include "include/hash.h"


void clear_board(Position *pos) {
    for (int i = 0; i < 64; i++) {
        pos->board[i] = (Piece){EMPTY, WHITE};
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
        char prom = 'q'; 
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
            
            if (move_str[4] != '\0' && move_str[4] != '\n' && move_str[4] != ' ') {
                
                int target_promotion = 0;
                if (move_str[4] == 'q') target_promotion = QUEEN;
                else if (move_str[4] == 'r') target_promotion = ROOK;
                else if (move_str[4] == 'b') target_promotion = BISHOP;
                else if (move_str[4] == 'n') target_promotion = KNIGHT;

                if (move.promotion == target_promotion) {
                    return move;
                }
            } 
            else {
                if (move.type != PROMOTION) {
                    return move;
                }
            }
        }
    }
    Move invalid_move;
    invalid_move.from = 0;
    invalid_move.to = 0;
    return invalid_move;
}


/*Move search_position(Position *pos, int allocated_time_ms) {
    Move best_move_overall = {0};
    
    time_is_up = false;
    nodes =0;
    
    search_start_time = clock();
    search_allocated_time_ms = allocated_time_ms; 
    
    for (int current_depth = 1; current_depth <= 64; current_depth++) {

        int current_score = 0; 
        
        Move current_best = get_best_move(pos, current_depth, &current_score);

        if (time_is_up) {
            break; 
        }

        best_move_overall = current_best;

        if (current_score > 30000) {
            int moves_to_mate = (100000 - current_score + 1) / 2;
            if (moves_to_mate < 1) moves_to_mate = 1; 
            
            printf("info depth %d score mate %d\n", current_depth, moves_to_mate);
        } 
        else if (current_score < -30000) {
            int moves_to_mate = (-100000 - current_score) / 2;
            if (moves_to_mate > -1) moves_to_mate = -1;
            
            printf("info depth %d score mate %d\n", current_depth, moves_to_mate);
        }
        else {
            printf("info depth %d score cp %d\n", current_depth, current_score);
        }
        
        clock_t current_time = clock();
        double elapsed_ms = (current_time - search_start_time) * 1000.0 / CLOCKS_PER_SEC;
        
        if (elapsed_ms >= allocated_time_ms) {
            break;
        }
    }
    
    return best_move_overall;
}
*/

int main() {
    char line[65536];
    Position pos;
    memset(&pos, 0, sizeof(pos));
    
    setbuf(stdout, NULL);

    init_zobrist();

    parse_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", &pos);
    init_hash_for_position(&pos);

    while (fgets(line, sizeof(line), stdin)) {
        
        line[strcspn(line, "\r\n")] = 0;

        if (strncmp(line, "uci", 3) == 0) {
            printf("id name MyEngine 1.0\n");
            printf("id author YourName\n");
            printf("uciok\n");
            fflush(stdout);
            
        } else if (strncmp(line, "isready", 7) == 0) {
            printf("readyok\n");
            fflush(stdout);
            
        } else if (strncmp(line, "ucinewgame", 10) == 0) {
            clear_tt();
            parse_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", &pos);
            init_hash_for_position(&pos);

        } else if (strncmp(line, "stop", 4) == 0) {
            time_is_up = true;
            
        } else if (strncmp(line, "position", 8) == 0) {
            if (strstr(line, "startpos")) {
                parse_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", &pos);
            } else if (strstr(line, "fen")) {
                char *fen_ptr = strstr(line, "fen ") + 4;
                parse_fen(fen_ptr, &pos);
            }
            init_hash_for_position(&pos);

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
            int allocated_time_ms = 5000;

            char *movetime_ptr = strstr(line, "movetime ");
            if (movetime_ptr != NULL) {
                allocated_time_ms = atoi(movetime_ptr + 9);
            } else {
                int wtime = 0, btime = 0, winc = 0, binc = 0, movestogo = 0;
                char *p;

                if ((p = strstr(line, "wtime ")))     wtime     = atoi(p + 6);
                if ((p = strstr(line, "btime ")))     btime     = atoi(p + 6);
                if ((p = strstr(line, "winc ")))      winc      = atoi(p + 5);
                if ((p = strstr(line, "binc ")))      binc      = atoi(p + 5);
                if ((p = strstr(line, "movestogo "))) movestogo = atoi(p + 10);

                int my_time = (pos.side_to_move == WHITE) ? wtime : btime;
                int my_inc  = (pos.side_to_move == WHITE) ? winc  : binc;

                if (my_time > 0) {
                    int moves_left = (movestogo > 0) ? movestogo : 30;
                    allocated_time_ms = my_time / moves_left + (my_inc * 3 / 4);
                    if (allocated_time_ms > my_time / 2)
                        allocated_time_ms = my_time / 2;
                }

                if (strstr(line, "infinite")) allocated_time_ms = 1 << 30;
            }

            if (allocated_time_ms < 50) allocated_time_ms = 50;

            Move best_move = search_position(&pos, allocated_time_ms);
            
            printf("bestmove ");
            print_move(best_move); 
            printf("\n");
            fflush(stdout);
            
        } else if (strncmp(line, "quit", 4) == 0) {
            break;
        }
    }

    return 0;
}


/*
int main() {
    char input[2048];
    Position pos;

    // Disable output buffering for clean terminal prints
    setbuf(stdout, NULL);

    // 1. Initialize Engine Systems Once
    init_zobrist();
    clear_tt();

    printf("========================================\n");
    printf("   CHESS ENGINE FEN TESTING TERMINAL\n");
    printf("========================================\n");
    printf("Type 'quit' or 'exit' to close.\n\n");

    // 2. The Infinite Loop
    while (1) {
        clear_tt();
        printf("Enter FEN > ");
        if (fgets(input, sizeof(input), stdin) == NULL) break;

        // Strip the newline character from fgets (\r and \n)
        input[strcspn(input, "\r\n")] = 0;

        if (strcmp(input, "quit") == 0 || strcmp(input, "exit") == 0) {
            printf("Exiting tester...\n");
            break;
        }
        
        // Skip empty lines or accidental enters
        if (strlen(input) < 5) continue; 

        // 3. Load the FEN and initialize the hash
        // Using the exact signature from your UCI main: parse_fen(string, &pos)
        parse_fen(input, &pos); 
        init_hash_for_position(&pos);

        // 4. Set search time limits
        // You can change this to 10000 (10s) or 1000 (1s) depending on your testing needs
        int allocated_time_ms = 22000; 
        
        printf("Searching for %d seconds...\n", allocated_time_ms / 1000);

        // 5. Execute the Search and measure the actual time it took
        clock_t start_clock = clock();
        
        // Using your search_position wrapper which handles iterative deepening
        Move best_move = search_position(&pos, allocated_time_ms);
        
        clock_t end_clock = clock();

        // 6. Calculate real CPU time taken
        double time_taken_ms = ((double)(end_clock - start_clock) / CLOCKS_PER_SEC) * 1000.0;

        // 7. Output Results
        printf("\n------------- RESULTS -------------\n");
        printf("Time Taken    : %.2f ms (%.3f seconds)\n", time_taken_ms, time_taken_ms / 1000.0);
        printf("Best Move     : ");
        print_move(best_move);
        printf("\n-----------------------------------\n\n");
    }

    return 0;
}
*/