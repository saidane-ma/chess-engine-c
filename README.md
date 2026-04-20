# <div align="center">

# 

# \# ♟ Moteur d'Échecs en C

# 

# \*\*Un moteur d'échecs complet, compatible UCI, développé from scratch en C.\*\*  

# Conçu comme plateforme d'expérimentation pour les algorithmes de recherche et d'élagage.

# 

# !\[Language](https://img.shields.io/badge/Langage-C11-blue?style=flat-square\&logo=c)

# !\[Protocol](https://img.shields.io/badge/Protocole-UCI-green?style=flat-square)

# !\[Depth](https://img.shields.io/badge/Profondeur-12--15%20en%2020s-orange?style=flat-square)

# !\[License](https://img.shields.io/badge/Licence-MIT-lightgrey?style=flat-square)

# 

# </div>

# 

# \---

# 

# \## À propos

# 

# Ce projet est un moteur d'échecs entièrement écrit en C, sans bibliothèque externe, capable de jouer des parties complètes contre un humain ou un autre moteur via le protocole \*\*UCI\*\* (Universal Chess Interface). Il a été développé de façon itérative, chaque étape ajoutant une technique d'optimisation mesurable, dans un objectif double :

# 

# \- \*\*Assistant de jeu\*\* : jouer des coups légaux, gérer le temps, s'interfacer avec des logiciels comme CuteChess ou Arena.

# \- \*\*Banc d'essai algorithmique\*\* : comparer l'impact réel de chaque technique (NMP, LMR, aspiration windows, PVS, etc.) sur la profondeur de recherche.

# 

# \---

# 

# \## Fonctionnalités

# 

# \### Moteur de jeu

# \- Génération complète de tous les coups légaux (pions, cavaliers, fous, tours, dames, roi)

# \- Gestion du roque (petit et grand), prise en passant, promotion

# \- Parsing FEN complet

# \- Détection de mat, pat, répétition de position (règle des 50 coups)

# 

# \### Algorithme de recherche

# | Technique | Description |

# |---|---|

# | \*\*Alpha-Bêta\*\* | Élagage de base, remplace le minmax naïf |

# | \*\*Approfondissement itératif\*\* | Recherche incrémentale de profondeur 1 à N |

# | \*\*Table de transposition\*\* | 1M d'entrées, hachage Zobrist incrémental |

# | \*\*Quiescence\*\* | Continue les captures jusqu'à position calme |

# | \*\*NMP\*\* (Null Move Pruning) | Réduction adaptative R = 3 + d/6 + bonus |

# | \*\*LMR\*\* (Late Move Reductions) | Table log : `ln(d) × ln(m) / 2.3` |

# | \*\*PVS\*\* (Principal Variation Search) | Fenêtre nulle pour les coups non-PV |

# | \*\*Fenêtres d'aspiration\*\* | ±50 cp autour du score précédent, active dès prof. 5 |

# | \*\*Coups tueurs\*\* | 2 coups calmes par ply causant des coupures bêta |

# | \*\*Heuristique historique\*\* | Score `depth²` pour les coups calmes efficaces |

# | \*\*Futilité\*\* | Élagage des coups calmes à faible profondeur (≤3) |

# | \*\*Futilité inverse (RFP)\*\* | Fail-high statique si eval − 100d ≥ β |

# | \*\*Extension en échec\*\* | depth++ si le camp au trait est en échec |

# | \*\*Delta pruning\*\* | Élagage dans la quiescence des captures inutiles |

# 

# \### Évaluation

# \- \*\*PeSTO Tapered Eval\*\* : interpolation entre middlegame et endgame

# \- Tables positionnelles 64 cases pour chaque type de pièce

# \- Phase de jeu calculée depuis le matériel résiduel

# 

# \### Compatibilité UCI

# \- `uci`, `isready`, `ucinewgame`, `position`, `go`, `stop`, `quit`

# \- Gestion de `movetime`, `wtime`/`btime`, `winc`/`binc`, `movestogo`, `infinite`

# \- Sondage non-bloquant de `stop` toutes les 2048 nœuds (compatible CuteChess)

# 

# \---

# 

# \## Structure du projet

# 

# ```

# chess-engine/

# ├── include/

# │   ├── board.h       # Types : Piece, Position, enums

# │   ├── movegen.h     # Move, MoveList, prototypes

# │   ├── eval.h        # Prototype evaluate()

# │   ├── hash.h        # Clés Zobrist, prototypes

# │   └── search.h      # Prototypes de recherche

# ├── src/

# │   ├── board.c       # Init, parsing FEN, affichage

# │   ├── movegen.c     # Génération des coups, make/unmake

# │   ├── eval.c        # Évaluation PeSTO tapered

# │   ├── hash.c        # Hachage Zobrist incrémental

# │   └── search.c      # Alpha-bêta + toutes les optimisations

# └── main.c            # Boucle UCI

# ```

# 

# \---

# 

# \## Compilation

# 

# ```bash

# \# Linux / macOS

# gcc -O2 -Iinclude main.c src/board.c src/movegen.c \\

# &#x20;   src/eval.c src/hash.c src/search.c -o engine -lm

# 

# \# Avec débogage (AddressSanitizer)

# gcc -O0 -g -fsanitize=address,undefined -Iinclude \\

# &#x20;   main.c src/board.c src/movegen.c src/eval.c \\

# &#x20;   src/hash.c src/search.c -o engine\_debug -lm

# ```

# 

# \*\*Prérequis\*\* : GCC ≥ 7 ou Clang ≥ 6, libc standard. Aucune dépendance externe.

# 

# \---

# 

# \## Utilisation

# 

# \### Avec un logiciel UCI (recommandé)

# Connectez l'exécutable à \*\*CuteChess\*\*, \*\*Arena\*\*, \*\*Banksia\*\* ou tout autre interface UCI.

# 

# \### En ligne de commande (protocole UCI)

# ```

# $ ./engine

# uci

# id name MyEngine 1.0

# id author YourName

# uciok

# isready

# readyok

# position startpos moves e2e4 e7e5

# go movetime 5000

# info depth 1 score cp 25

# info depth 2 score cp 15

# ...

# info depth 12 score cp 18

# bestmove g1f3

# ```

# 

# \### Commandes UCI supportées

# 

# | Commande | Exemple | Description |

# |---|---|---|

# | `uci` | `uci` | Identification du moteur |

# | `isready` | `isready` | Vérification disponibilité |

# | `ucinewgame` | `ucinewgame` | Réinitialisation entre parties |

# | `position` | `position startpos moves e2e4` | Charger une position |

# | `go` | `go wtime 60000 btime 60000` | Lancer la recherche |

# | `stop` | `stop` | Arrêter et retourner le meilleur coup |

# | `quit` | `quit` | Quitter le processus |

# 

# \---

# 

# \## Performances

# 

# Profondeur atteinte depuis la position initiale selon le temps alloué :

# 

# | Temps | Profondeur typique |

# |---|---|

# | 1 s | 10–11 |

# | 5 s | 12–13 |

# | 10 s | 13–14 |

# | 20 s | 14–15 |

# 

# \*Mesuré sur CPU moderne (x86-64), position de milieu de partie complexe.\*

# 

# \### Progression par version

# 

# | Version | Profondeur / 20 s | Ajouts |

# |---|---|---|

# | Initiale | 3–4 | Alpha-bêta, évaluation simple |

# | + TT Zobrist | 6–9 | Hash incrémental, ordonnancement |

# | + NMP + killers + LMR | 9–12 | Élagage agressif |

# | + History + aspiration + PVS | 12–15 | Tous les élagages avancés |

# 

# \---

# 

# \## Points techniques notables

# 

# \### Hachage Zobrist incrémental

# Le hash Zobrist est mis à jour en $O(1)$ dans `make\_move()` et restauré depuis l'historique dans `unmake\_move()`, sans recalcul depuis le plateau (gain ×3–5 en vitesse).

# 

# \### Encodage des scores de mat

# Les scores de mat sont encodés `±(MATE\_SCORE - ply)` — la distance depuis la racine, indépendante de la profondeur de recherche. Conversion correcte en `score mate N` pour l'affichage UCI et ajustement ply lors du stockage/lecture en TT.

# 

# \### Attention à l'énumération PieceType

# ```c

# typedef enum { EMPTY=0, INVALID=1, PAWN=2, KNIGHT=3,

# &#x20;              BISHOP=4, ROOK=5, QUEEN=6, KING=7 } PieceType;

# ```

# Toutes les tables indexées par `PieceType` (valeurs PeSTO, clés Zobrist) sont de \*\*taille 8\*\*, avec des zéros aux indices 0 et 1.

# 

# \---

# 

# \## Pistes d'amélioration

# 

# \- \[ ] \*\*Bitboards\*\* : remplacer la mailbox 8×8 par des entiers 64 bits pour exploiter les instructions SIMD

# \- \[ ] \*\*Évaluation enrichie\*\* : pions passés, mobilité, sécurité du roi, colonnes ouvertes

# \- \[ ] \*\*NNUE\*\* : réseau de neurones efficacement mis à jour pour l'évaluation

# \- \[ ] \*\*Recherche en quiescence avec échecs\*\* : ajouter les coups donnant échec en quiescence

# \- \[ ] \*\*Gestion du temps adaptative\*\* : ajuster selon la complexité de la position et la stabilité du score

# 

# \---

# 

# \## Licence

# 

# MIT — voir \[LICENSE](LICENSE) pour les détails.

