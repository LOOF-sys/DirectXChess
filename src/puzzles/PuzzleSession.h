#pragma once

// The puzzle on the board and how far the solver has got with it.

#include "puzzles/PuzzleGenerator.h"

struct PuzzleSession
{
    enum class Stage
    {
        None,       // nothing to solve yet
        Waiting,    // a puzzle is being generated
        Setup,      // the opponent's move that sets up the puzzle is about to be played
        Solving,    // the solver is to move
        Reply,      // the opponent is about to answer
        TakeBack,   // a wrong move is on the board and about to be taken back
        Showing,    // the solution is being played out
        Finished
    };

    Stage stage = Stage::None;
    std::optional<puzzles::Puzzle> puzzle;
    PieceColor solver = PieceColor::White;
    size_t step = 0;            // moves of the solution already on the board
    int hintLevel = 0;          // 1 shows the piece to move, 2 the whole move
    bool helped = false;        // a wrong move, a hint or the solution was needed
    bool counted = false;       // already part of the score
    DWORD actAtTick = 0;        // when the next automatic move is due
    std::wstring message;       // feedback on the last move
    bool messageIsGood = true;

    // Filled in when the puzzle is over.
    std::vector<std::wstring> themes;
    std::vector<std::wstring> notes;

    int solved = 0;
    int missed = 0;

    // The position before a wrong move, to go back to.
    struct Snapshot
    {
        std::array<std::array<Piece, 8>, 8> board{};
        PieceColor turn = PieceColor::White;
        CastlingRights castling{};
        Square enPassant{};
        int halfmoveClock = 0;
        int fullmoveNumber = 1;
        Square lastFrom{};
        Square lastTo{};
        size_t historySize = 0;
    };
    Snapshot beforeWrongMove;

    bool Has() const { return puzzle.has_value(); }
};
