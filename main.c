#include "include/board.h"
#include "include/movegen.h"
#include <stdio.h>

int main() {
  Position pos;
  init_position(&pos);
  print_board(&pos);
  for (int depth = 1; depth <= 6; depth++) {
    printf("Depth %d: %d\n", depth, perft(&pos, depth));
  }
  return 0;
}