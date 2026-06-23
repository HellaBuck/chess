# Chess — C++17 + SFML

A fully-featured desktop chess game built with C++17 and SFML 2.6.

## Features

- **Two game modes**: Player vs Player and Player vs Computer
- **Computer opponent with three difficulty levels**: Easy (depth 2), Medium (depth 4), Hard (depth 6)
- **Chess engine**: Minimax with alpha-beta pruning, piece-square tables, MVV-LVA move ordering
- **Full FIDE rules**: castling, en passant, pawn promotion, 50-move rule, stalemate, insufficient material
- **Visual highlights**: selected square, legal move dots, last move, king in check
- **Move history** in algebraic notation (SAN) displayed in the side panel
- **Undo** support (undoes both computer and human move in vs Computer mode)

## Build Instructions

### Requirements

- CMake 3.16+
- MSVC 2022 / GCC 12+ / Clang 14+
- SFML 2.5+ (download from [sfml-dev.org](https://www.sfml-dev.org))

### Build

```bash
git clone https://github.com/HellaBuck/chess.git
cd chess

# Point CMake to your SFML installation
cmake -B build -S . -DSFML_DIR="path/to/SFML/lib/cmake/SFML"
cmake --build build --config Release
```

The executable `Chess.exe` will be in `build/Release/`.  
Copy the `assets/` folder next to the executable before running.

### Windows (pre-built SFML)

```powershell
# Download SFML 2.6.1 for MSVC VC17
Invoke-WebRequest -Uri "https://github.com/SFML/SFML/releases/download/2.6.1/SFML-2.6.1-windows-vc17-64-bit.zip" -OutFile SFML.zip
Expand-Archive SFML.zip -DestinationPath SFML

cmake -B build -S . -DSFML_DIR="SFML\SFML-2.6.1\lib\cmake\SFML"
cmake --build build --config Release

# Copy SFML DLLs
Copy-Item SFML\SFML-2.6.1\bin\*.dll build\Release\
```

## Running

```bash
cd build/Release
./Chess
```

> **Note**: `assets/pieces/` (PNG sprites) must be present in the same directory as the executable.

## Controls

| Input | Action |
|-------|--------|
| **Left click** | Select piece / make move |
| **Ctrl+Z** | Undo last move |
| **F** | Flip board |
| **Esc / R** | Return to main menu |

## Game Modes

### Player vs Player
Both players take turns on the same machine.

### Player vs Computer
Choose a difficulty level before the game starts:

| Level | Search depth | Approx. think time |
|-------|-------------|-------------------|
| Easy   | 2 ply | < 0.1 s |
| Medium | 4 ply | 0.1 – 0.5 s |
| Hard   | 6 ply | 0.5 – 3 s |

The engine uses:
- **Minimax** with **alpha-beta pruning**
- **Piece-square tables** for positional evaluation
- **MVV-LVA move ordering** (Most Valuable Victim / Least Valuable Attacker)
- Random shuffling of equal moves for variety

## Implemented Rules

- All standard piece movements
- Kingside and queenside castling (with correct preconditions)
- En passant capture
- Pawn promotion (choose Queen / Rook / Bishop / Knight)
- Check and checkmate detection
- Stalemate
- 50-move draw rule
- Draw by insufficient material
- Draw by agreement (Draw button)

## Tech Stack

| Component | Details |
|-----------|---------|
| Language  | C++17 |
| Graphics  | SFML 2.6 |
| Build     | CMake 3.16+ |
| Compiler  | MSVC 2022 (Windows) |
| Engine    | Minimax + alpha-beta |

## Project Structure

```
chess/
├── include/
│   ├── AI.h              # Chess engine (Minimax)
│   ├── Board.h           # Board state + FEN
│   ├── Game.h            # Game logic & state machine
│   ├── Move.h            # Move representation
│   ├── MoveGenerator.h   # Legal move generation
│   ├── Piece.h           # Piece types and colors
│   └── UI.h              # SFML rendering & input
├── src/
│   ├── AI.cpp
│   ├── Board.cpp
│   ├── Game.cpp
│   ├── MoveGenerator.cpp
│   ├── UI.cpp
│   └── main.cpp
├── assets/
│   └── pieces/           # PNG piece sprites (cburnett set)
└── CMakeLists.txt
```

## License

MIT
