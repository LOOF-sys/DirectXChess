#pragma once

// Names the ideas behind a puzzle, to show once it has been solved.

#include "puzzles/PuzzlePosition.h"

namespace puzzles
{
    // Tactical ideas in a solution ("Fork", "Back-rank mate"), most specific
    // first. `before` is the position ahead of the opponent's move that set up
    // the puzzle; `solution` alternates solver moves and replies, in UCI.
    std::vector<std::string> FindThemes(const Position& before, const Move& setup, const std::vector<std::string>& solution);

    // What the solver's position gained between two positions other than
    // material, as short sentences ("Leaves Black with doubled c-pawns.").
    std::vector<std::string> FindPositionalGains(const Position& before, const Position& after, PieceColor solver);
}
