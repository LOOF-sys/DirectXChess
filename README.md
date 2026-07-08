# DirectXChess - Stockfish + analysis build

This is a small Windows C++ chess app using Direct2D/DirectWrite for rendering and Stockfish through the UCI protocol.

## Features

- Direct2D chessboard rendering
- Unicode chess-piece icons through DirectWrite
- Legal chess movement rules
- Check, checkmate, stalemate
- Castling
- En passant
- Pawn promotion, auto-queen for human moves
- Stockfish opponent through UCI
- Play as White or Black
- Board orientation follows the side you choose
- Elo mode, clamped to 1320-3160
- Maximum strength mode
- Think-depth textbox clamped to a minimum of 10 half-moves
- Eval bar using Stockfish analysis at the think-depth value
- Move grading after your moves: Brilliant, Best, Excellent, Great, Good, Inaccuracy, Mistake, Blunder
- Live Stockfish UCI debug panel inside the app
- UCI log file: `DirectXChess_stockfish_uci.log`
- Load PGN from a `.pgn` file
- Copy PGN to clipboard
- Save PGN to a `.pgn` file

## Build

Open a Developer PowerShell / Command Prompt with CMake and Visual Studio available:

```bat
cd DirectXChess
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

## Stockfish setup

Put your Stockfish 18 executable beside the built program:

```text
DirectXChess\build\Release\stockfish.exe
```

The app also searches for names like:

```text
stockfish-windows-x86-64-avx2.exe
stockfish*.exe
```

## Run

```bat
build\Release\DirectXChess.exe
```

## Controls

- Left click: select/move
- R: reset board
- Esc: quit
- Play White / Play Black: changes your side and flips the board to your perspective
- Load PGN: opens a `.pgn` file and replays it
- Copy PGN: copies the current game PGN to clipboard
- Save PGN: saves the current game PGN to a file

## Stockfish settings

### Elo mode

If **Maximum strength** is unchecked:

```text
setoption name UCI_LimitStrength value true
setoption name UCI_Elo value <elo>
go movetime 750
```

The Elo box is clamped to 1320-3160.

### Maximum strength mode

If **Maximum strength** is checked:

```text
setoption name UCI_LimitStrength value false
go depth <think-depth>
```

The think-depth box is clamped to 10-64.

### Eval bar and move grading

The eval bar and move-quality labels always use the think-depth textbox, even when Stockfish is playing in Elo mode. The app sends analysis commands like:

```text
setoption name UCI_LimitStrength value false
position fen <position>
go depth <think-depth>
```

The debug panel and `DirectXChess_stockfish_uci.log` show every UCI command and response.

## Move grading note

The grading system is a lightweight Stockfish-based approximation inspired by chess analysis tools. It compares the evaluation before your move against the evaluation after your move at the selected analysis depth. A "Brilliant" move is treated as a strong sacrifice that stays very close to Stockfish's preferred evaluation. It is not intended to exactly clone Chesskit or Chess.com classifications.

## PGN loader note

The PGN loader supports normal SAN moves, captures, castling, promotions, check/checkmate suffixes, comments, tags, NAGs, and simple variation skipping. It does not currently load games that start from custom FEN headers.

- Eval bar text now renders on a dark background with white text so it stays readable over both white and black bar sections.

## Latest UI changes

- The live move-quality badge is cleared after Stockfish replies, so the board does not keep showing your previous move badge during the opponent position.
- Use the bottom ← / → buttons to browse backward and forward through the move list.
- While browsing past moves, the board is read-only and cannot accept moves.
- Move-quality markers are saved into the move history; when you return to a move, its marker is shown on that move's destination square.
- The best/top-engine marker uses `*` instead of the Unicode star to avoid broken/gibberish glyphs on some Windows font setups.
- The eval bar was shifted slightly farther left.

- Replaced the green Good-move badge marker with ASCII `+1` so it renders reliably on systems where emoji glyphs show as boxes/gibberish.

- Badge markers are now ASCII-only to avoid broken glyphs: Best/top engine `*`, Brilliant `!!`, Excellent `++`, Great `!`, Good `+1`, Inaccuracy `?!`, Mistake `??`, Blunder `???`.
- Top engine / best moves are green, great moves are blue, and brilliant moves are bright blue.

## New in this build

- Added a mode switch:
  - **Play Stockfish**: the engine automatically plays the opposite side.
  - **Evaluate position**: Stockfish does not auto-play; you can manually move either side.
- In Evaluate position mode, the eval/search respects the current settings:
  - Elo mode uses `UCI_LimitStrength` + `UCI_Elo`.
  - Maximum strength uses the selected depth/half-moves.
- Added **Show top 3 lines** for Evaluate position mode using Stockfish MultiPV.
- Added a blue board arrow for the current top Stockfish move in Evaluate position mode.
- Past-move navigation remains read-only and keeps each move's saved marker.

- Evaluate position mode now calculates best-move arrows for both sides:
  - White's best move is shown in green.
  - Black's best move is shown in purple.
- The arrowhead geometry was adjusted so the triangular tip sits farther forward from the shaft and is easier to see.

- Fixed analysis arrows not refreshing after manual moves; Evaluate position mode now launches fresh arrow/top-line analysis after every move.

- In Evaluate position mode with Maximum strength enabled, analysis now starts at the selected half-move depth and progressively re-analyzes the unchanged position one ply deeper at a time up to depth 30.
- Each deeper result replaces the eval, arrows, and top-line display. Moving a piece invalidates the old progressive run and restarts analysis for the new position.

- The top 3 analysis lines are now displayed in a separate panel above the UCI console instead of inside the console log.
- Progressive maximum-strength analysis now continues to depth 36 instead of depth 30.
