## <p align="center"><img src=Quanticade.png alt="Quanticade Chess Engine" width="25%"/></p>

## Overview

Quanticade is a strong uci command-line chess engine written in C in development since late 2023 with NNUE trained on selfplay data.
Quanticade usually ranks around the 15th place in the world.

## Playing Strength

| Version | CCRL Blitz    | COPE Bullet   | COPE Blitz    |
|---------|---------------|---------------|---------------|
| Phoenix | 3761 (Top 9)  | 3754 (Top 7)  | 3743 (Top 10) |
| Cronus  | 3731 (Top 11) | —             | —             |
| Orion   | 3685 (Top 15) | —             | —             |
| Fenrir  | 3669 (Top 18) | —             | —             |
| Chimera | 3619          | —             | —             |
| Electra | 3552          | —             | —             |
| Aurora  | 3465          | —             | —             |
| 0.7     | Untested      | —             | —             |

## History

Quanticade is based on BitBoard Chess engine by Maksim Korzh
While some of the code still remains, nearly all parts of original engine have been touched or rewritten completely

### Supported UCI Commands

* **Hash** (int) Sets the size of hash table in MB
* **Threads** (int) Sets the number of threads to search with
* **MoveOverhead** (int) Milliseconds to account for UCI->GUI->UCI communication overhead
* **EvalFile** (string) Path to the NNUE network
* **ClearHash** (button) Clears the hash table

## Credits

- Maksim Korzh for his BitBoard Chess youtube series
- BlueFeverSoft for his VICE chess series
- TerjeKir for Weiss
- Stockfish for creating a clearly and easily readable codebase with many great ideas
- JW for bullet NNUE trainer
- All of the people on fury bench for putting up with me
- SF Discord for helping me and giving me good ideas
- NotBaltic for creating the Quanticade logo
