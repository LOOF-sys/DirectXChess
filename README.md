# DirectXChess

A Windows chess analysis and engine-play application. It drives UCI engines
such as Stockfish, analyzes positions and whole games, and exports games as
GIF or MP4. The user interface is built with Qt 5; the board is styled after
[Chesskit](https://chesskit.org).

## Features

- **Modes:** play against an engine, analysis, engine vs engine, puzzles, free
  play, board editor and Remote play (browser extension bridge on
  `localhost:3000`). The mode is chosen at the top of the *Setup* panel or with
  Ctrl+1 to Ctrl+7.
- **Puzzles:** choose an Elo from 600 to 2600 and get a puzzle of that
  difficulty: checkmate in N, a tactic that wins material, a positional
  advantage, or a position where only one move at a time holds the balance. See
  [Puzzles](#puzzles).
- **Board:** SVG piece sets (Maestro by default; every Chesskit set is under
  *View → Piece set*), several board colour themes, legal-move hints, drag or
  click to move, premoves, animated moves, Chesskit-style move-classification
  badges and highlights, check glow, evaluation bar and player headers with
  captured material and clocks.
- **Analysis panel:** the verdict on the shown move, engine lines in chess
  notation (click a move to explore the line), "why" notes for brilliant moves
  and blunders, a move list with classification icons, a game review with
  accuracy and estimated Elo per side, and an evaluation graph. Click anywhere in
  the graph or move list to jump. See [Analysis](#analysis).
- **Rules:** full chess rules, including castling, en passant and promotion.
  Threefold repetition, the 50-move rule and insufficient material each have
  their own checkbox (*Setup → Game → Draw rules*). A clock with a percentage
  increment is available (a timeout against a bare king is a draw).
- **Fog of war:** you only see your own pieces and the squares they reach. The
  engine plays by the same rule. The fog lifts when the game is over.
- **Engines:** primary and secondary engine selection, Elo limiting, depth,
  threads, move time limit, MultiPV, every extra UCI option the engine
  advertises (*Engine options* tab), human-like move choice and thinking time.
- **Files:** open, paste, copy and save PGN (pasting a FEN also works), save
  positions with their analysis, import a game from a GIF, export GIF and MP4.
  See [GIF and MP4 export](#gif-and-mp4-export).
- UCI traffic is shown in *View → Engine console* and written to
  `DirectXChess_stockfish_uci.log` (recreated each run).

## Building

Requirements: Windows 10+, Visual Studio 2022 (C++20), CMake 3.20+ and Qt 5.14
or newer with the **Widgets** and **Svg** modules (tested with Qt 5.15 from
vcpkg).

Install Qt with vcpkg:

```bat
vcpkg install qt5-base:x64-windows qt5-svg:x64-windows
```

Then configure and build:

```bat
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

CMake finds Qt automatically in `%VCPKG_ROOT%` or `C:\vcpkg`. Otherwise pass
`-DDXCHESS_QT_PREFIX=<qt prefix>` or use the vcpkg toolchain file. Visual
Studio can open the folder directly through `CMakeSettings.json`.

After every build, the Qt DLLs, the Qt plugins, a `qt.conf` file and the
`assets` folder are copied next to `DirectXChess.exe`, so it runs straight from
the build directory.

## Engines

Put UCI engine executables (for example `stockfish-windows-x86-64-avx2.exe`)
next to `DirectXChess.exe`. Engines are discovered at start-up and appear in
the *Engines* tab. Checkers engines (`4checkers*`) are not offered; checkers
support remains in the code but has no user interface.

## Analysis

In Analysis mode the engine evaluates the position on the board and keeps going
deeper. The checkboxes are on the *Analysis* page of the Setup panel:

- **Analyze** (Ctrl+R) classifies moves: Brilliant, Perfect, Best, Excellent,
  Okay, Opening, Inaccuracy, Mistake, Blunder. It also works while you play.
- **Game history** does that for the whole game instead of only the shown move,
  which gives the accuracy, the estimated Elo and the graph.
- **Hints** (H) shows an arrow for the best move in the shown position, unless
  that is the move that was played next. During a game it only helps on your turn.
- **Fixed depth** searches every position once to the depth on the *Engines* page
  instead of going deeper and deeper.

Results belong to positions and are kept, so moving through the game never throws
anything away. Moves you make on an earlier position, or after a finished game,
start a **what-if line** on a gray board. They are classified like all others but
never change the game, its graph or its accuracy. Esc returns to the game.

**Accuracy** is modeled on chess.com's game review. chess.com does not publish its
formula, so the one here was fitted to 720 reviewed chess.com games of players
rated 300 to 2700, evaluated again with Stockfish. For games it was not fitted
to, half the results are within 3 points. The **estimated Elo** is a rougher
guide: it follows from the accuracy alone, while chess.com also seems to look at
the players' ratings.

## GIF and MP4 export

Exports look like the app: they use the current piece set, board colours and
orientation, and the same painting code. What they show comes from the analysis
that is there at that moment, so run **Analyze** with **Game history** first.

- **GIF** shows the board, players, evaluation bar and the verdict on each move,
  optionally with accuracy, engine lines and explanations.
- **MP4** (H.264, optional AAC move sounds) adds the review, the graph, the move
  list and engine lines next to the board, or below it in the 9:16 format for
  YouTube Shorts. An intro, a "find the best move" countdown and a result screen
  can be switched on.
- Brilliant moves can be followed by their best line on a gray board.

The panels only show the game up to the current move, so a video never gives away
what comes next. The PGN is stored in the file unless you switch that off;
*File → Import game from GIF* reads it back. GIFs without it are read from their
pictures if they start from the normal position.

## Puzzles

*Puzzles* mode (Ctrl+4). Set the Elo and the kind in the panel on the right
and press **New puzzle**, or just type an Elo and press Enter. The higher the
Elo, the harder the moves are to find and the longer the solution. **Hint** shows
the piece to move, a second press the move itself. Afterwards the panel names the
tactic or explains what the position gained, and **Analyze** opens the whole game
in Analysis mode.

Puzzles are generated on your computer:

1. **A game is simulated** from a real opening line. Both sides pick moves the
   way players of a given rating do, including their typical mistakes, so every
   position arises from normal play. The game is in the move list.
2. **Tempting mistakes are examined** in tense positions. A mistake becomes a
   puzzle if it leaves the opponent exactly one good move, again and again until
   the point is made. A position where all but one move loses becomes a
   "hold the balance" puzzle.
3. **The engine proves the solution** with a much deeper search. Every solver
   move must be the only one that does the job, and the replies are as good as
   the best defence.
4. **The difficulty is estimated** from how likely players are to find the moves,
   how tempting the wrong ones look, sacrifices, quiet moves and length. On
   rated Lichess puzzles the estimate is typically off by about 250 points.

A starter set makes the first puzzles instant. New ones are added in the
background while you solve, at low priority, and at full speed while you wait.
If nothing that fits turns up within half a minute, you get the closest puzzle
in stock instead; its real rating is always shown.

The generator needs an engine that supports MultiPV. It prefers Stockfish, which
its models were fitted with. No puzzle is shown twice: `puzzles_generated.tsv`
and `puzzles_seen.txt` next to the executable keep track. Delete them to start
over.

## Keyboard shortcuts

| Key | Action |
| --- | --- |
| Left / Right, mouse wheel over the board | Previous / next move |
| Home / End | First / last move |
| F | Flip the board |
| Esc | Leave a what-if line, cancel a selection or premove |
| Right-click | Cancel a selection or premove (board editor: place or remove pieces) |
| Ctrl+N | New game, or the next puzzle |
| Ctrl+O / Ctrl+S | Open / save PGN |
| Ctrl+Shift+V / Ctrl+Shift+C | Paste PGN or FEN / copy PGN |
| Ctrl+1 to Ctrl+7 | Play vs engine, Analysis, Engine vs engine, Puzzles, Free play, Board editor, Remote play |
| Ctrl+R | Analyze on/off (classify moves) |
| H | Hints on/off, or a hint for the puzzle |
| Ctrl+. | Stop / resume the engines |
| Ctrl+M | Sound on/off |

Window layout, piece set, board colours, draw rules, hints and puzzle settings are saved to
`DirectXChess_ui.ini` next to the executable. *View → Reset layout* restores the
default docks.

## Source layout

| Folder | Contents |
| --- | --- |
| `Common.h` | Shared Windows, STL and Qt includes (also the precompiled header) |
| `main.cpp` | Qt start-up |
| `gui/` | Qt user interface: `MainWindow` (menus, toolbar, docks, status bar), `BoardView` (board, eval bar, player headers), `AnalysisPanel` (engine lines, moves, review, graph, console), `PuzzlePanel`, `Paint` (painting shared by the window and the export), `Theme`, `PieceSet`, `UiControls` (control helpers) |
| `app/` | `ChessApp.h` (game, engine and controller state), `AppView.h` (the window interface ChessApp talks to), `ViewTypes.h` / `ViewModel.cpp` (snapshots the GUI paints from), lifecycle, worker-thread messages and control commands, mode switching, IDs |
| `ui/` | Setup panel pages, the engine options editor, option dialogs |
| `chess/` | Core chess data types |
| `game/` | Rules: move generation, making moves, game status and draws, SAN/FEN/UCI notation, history, clock, opening book |
| `variants/` | Fog of war, plus checkers (internal only) |
| `engine/` | UCI engine process wrapper, discovery, settings, start-up, lifecycle, engine moves, human-like play |
| `analysis/` | `AnalysisPlanner` (decides what to search next and stores results per position), `AnalysisRunner` (the background thread), `GameReview` (classifying moves, accuracy), `AccuracyModel`, move classification and explanations, what-if lines, PV-to-SAN |
| `puzzles/` | Puzzle generator: `GameSimulator` and `HumanModel` (human-like games), `PuzzleFinder` (finds and proves puzzles), `PuzzleRating` (difficulty), `PuzzleThemes` (names and explanations), `PuzzleStore` (files), `PuzzleGenerator` (worker threads), `PuzzleMode` (solving), `PuzzlePosition` and `PuzzleEngine` (rules and UCI client for worker threads). The `.inc` files hold fitted model weights |
| `pgn/` | PGN reading and writing, player names, embedded analysis payloads |
| `input/` | Mouse input logic, promotion picker, premoves, board editor |
| `render/` | Piece and evaluation animations |
| `export/` | GIF and MP4 export: `ExportFrames` (what each picture shows), `FramePainter` (layouts), `FramePipeline` (paints on several threads), `GifWriter`, `Mp4Writer`, `BrilliantPathway` (best lines), and GIF import |
| `settings/` | Settings files |
| `remote/` | Remote play HTTP bridge for the browser extension |
| `util/`, `audio/` | String/file helpers, debug log, DirectSound playback |

Engine and remote-play worker threads post their results to a hidden
message-only window; the Qt event loop dispatches them on the UI thread. Qt
widgets report user actions through `ChessApp::OnControlCommand`. The board
view forwards input to the `ChessApp::OnBoard*` handlers.

## Credits

The puzzle generator's human-move and difficulty models were fitted to games and
rated puzzles from the [Lichess open database](https://database.lichess.org), and
its opening lines come from
[lichess-org/chess-openings](https://github.com/lichess-org/chess-openings). All
of these are in the public domain (CC0).

Piece sets and move-classification icons come from the Chesskit project. Each
piece set keeps its own licence (several are CC BY-NC-SA, i.e. non-commercial);
see `assets/pieces/LICENSES.md`.
