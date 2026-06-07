# Chess Engine

A "UCI-compatible chess engine written in C from scratch — and a playground for testing optimizations and measuring their real impact on performance.

---

## Highlight Result — Draw vs. the Hikaru Nakamura Bot (Chess.com)

<table>
  <tr>
    <td><img src="assets/hikaru/accuracy_breakdown.jpg" width="400"/></td>
    <td><img src="assets/hikaru/brilliant_move.png" width="400"/></td>
    <td><img src="assets/hikaru/draw.png" width="400"/></td>
  </tr>
</table>

Time control: 15 min / 40 moves + 15 min added after move 40

Setup note:  
The match was played through a manual relay setup: the engine ran locally through Cute Chess, while a human operator transferred moves between the engine and the Chess.com bot in real time.

Who is Hikaru Nakamura?  
Elo rating measures chess strength on a logarithmic scale — hitting 1600 already puts you in the top 10% of all players, and 2200 in the top 1%. Hikaru Nakamura sits at around 2800, making him the current world #2 behind Magnus Carlsen.

Why this result matters:  
The engine held a draw with an accuracy difference of less than 0.5% (88.2% vs. 88.7%).  
- No blunders  
- No missed wins  
- 3 brilliant moves according to Chess.com analysis, versus 0 for the bot  

By the endgame, the search depth was reaching 35 plies. At that point, the engine was no longer just evaluating positions heuristically. In many lines, it was effectively calculating the game to resolution.

---

## Project Structure

```text
chess-engine/
├── include/
│   ├── board.h
│   ├── movegen.h
│   ├── eval.h
│   ├── hash.h
│   └── search.h
├── src/
│   ├── board.c       # Board representation and FEN parsing
│   ├── movegen.c     # Move generation and move making/unmaking
│   ├── eval.c        # Tapered PeSTO evaluation
│   ├── hash.c        # Zobrist hashing
│   └── search.c      # Minimax, alpha-beta pruning, and search optimizations
└── main.c            # UCI loop
```

---

## Compilation — Windows (MinGW) · Linux · macOS

```bash
gcc -O2 src/*.c main.c -o chess-engine.exe -lm
```

## How It Works

**Board representation** — The game state is a `Position` struct holding a 64-element `Piece` array (mailbox 8×8), along with side to move, castling rights, en passant square, half-move clock, and the positions of both kings. The king squares are cached directly to avoid scanning the board on every check detection.

**Move representation** — Each `Move` stores not just the origin and destination squares, but everything needed to fully undo it — the captured piece, previous castling rights, previous en passant square, and half-move clock. This makes `unmake_move` a simple restore operation with no separate undo stack.

**Evaluation** — Each position is scored by summing, for every piece, a base material value plus a positional bonus depending on which square it occupies. These bonuses are defined separately for middlegame and endgame, then blended together based on how much material is still on the board — so the engine naturally shifts strategy as pieces come off. The score is always returned from white's perspective.

**Search** — The engine searches the game tree depth-first using minimax: white always picks the move that maximizes the score, black always picks the move that minimizes it. Alpha-beta pruning runs on top — it tracks the best score white is guaranteed (α) and the best score black is guaranteed (β), and prunes any branch where α ≥ β, since a rational opponent would never allow that line.

[![Demo](assets/minimax-alpha-beta-thumbnail.jpg)](https://github.com/Sxwsh1/chess-engine/releases/download/v1.0/minimax-alpha-beta.mp4)

## Optimizations

These optimizations are layered on top of the core alpha-beta search:

| Technique | Description |
|---|---|
| **Transposition Table** | Hash table storing previously evaluated positions (score, depth, best move). Prevents re-evaluating transpositions and improves move ordering across iterations. |
| **Iterative Deepening** | Repeatedly searches increasing depths (1, 2, 3, …). Each iteration improves move ordering via the transposition table, and ensures a usable best move if time runs out. |
| **Quiescence Search** | Extends leaf-node search in tactical positions by continuing until the position becomes "quiet", reducing the horizon effect. |
| **Move Ordering** | Improves alpha-beta efficiency by searching stronger moves first: **(1)** transposition table move from previous iteration **(2)** captures ordered by MVV-LVA (Most Valuable Victim – Least Valuable Attacker) **(3)** promotions **(4)** killer moves (quiet moves that previously caused a beta cutoff at the same depth) **(5)** remaining quiet moves ordered by history heuristic scores |
| **Late Move Reductions (LMR)** | Reduces search depth for late-order moves. If a reduced search unexpectedly improves alpha, the move is re-searched at full depth for verification. |

Additional techniques include Null Move Pruning (NMP) and Principal Variation Search (PVS), implemented in `search.c`.

## Performance

### Depth reached in 20 seconds

| Version | Depth | Improvement |
| :--- | :--- | :--- |
| Naive minimax | 3–4 | – |
| + Alpha-beta + Zobrist hashing + TT | 6–9 | x2 |
| + Move ordering + NMP + LMR | 9–12 | +3 |
| + History heuristic + aspiration windows + PVS | 12–15 | +3 |

### Depth vs allocated time

| Time | Depth |
| :--- | :--- |
| 1s | 10–11 |
| 5s | 10–13 |
| 10s | 10–14 |
| 20s | 12–15 |

## UCI Protocol

The engine communicates using the Universal Chess Interface (UCI) protocol, allowing it to integrate with standard chess GUIs such as Cute Chess and Arena.

## Takeaways

The most important aspect of the project is how much of the engine’s strength comes from heuristics and practical filtering rather than raw algorithmic complexity. Pruning decisions and move ordering often have a larger impact on performance than adding more advanced search logic.

However, a part that can go overlooked is how getting the foundation right early on — game rules and state representation, and the design choices that come with them — shapes how cleanly the rest of the engine is written.

## Room for Improvement

- **Bitboards** — introducing a bitboard-based representation for more efficient move generation and overall board handling  
- **Position evaluation** — refining how positions are evaluated during search (pawn structure, king safety, etc.)
- **Time management** — improving how the engine allocates thinking time across moves and search depth

## Contributors

- [@Sxwsh1](https://github.com/Sxwsh1)
- [@saidane-ma](https://github.com/saidane-ma)