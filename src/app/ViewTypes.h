#pragma once

// Plain data snapshots that ChessApp produces for the user interface. The GUI
// paints from these instead of reaching into the game state directly.

#include "Common.h"

struct EvalBarView
{
    bool valid = false;
    double whiteFraction = 0.5;   // 0 = black winning, 1 = white winning
    std::wstring label;           // "0.4", "M3", ...
    std::wstring longLabel;       // "+0.42", "-M3", ...
    bool whiteAhead = true;
    int depth = 0;
};

struct EvalGraphPoint
{
    double whiteShare = 0.5;      // 0 = Black is winning, 1 = White
    int qualityKind = 0;          // MoveQualityKind of the move that led here
};

struct AnalysisLineView
{
    std::wstring evalText;        // "+0.35", "-1.20", "M4", "-M2"
    bool whiteBetter = true;
    bool pending = false;         // the line is still being calculated
    std::string pv;               // raw UCI principal variation
    std::vector<std::string> uciMoves;
    std::vector<std::string> sanMoves; // may be shorter than uciMoves
};

struct AnalysisLinesView
{
    bool visible = false;
    bool clickable = false;       // moves can be clicked to walk a variation
    std::wstring title;
    std::wstring detail;          // engine name / depth
    std::wstring emptyText;       // shown when there are no lines
    std::string baseFen;          // position the lines start from
    int firstMoveNumber = 1;
    bool blackToMove = false;
    std::vector<AnalysisLineView> lines;
};

// One line about the move that led to the shown position.
struct MoveVerdictView
{
    bool visible = false;
    bool pending = false;         // still being analyzed
    int qualityKind = 0;          // MoveQualityKind
    bool topMove = false;
    std::wstring text;            // "29... g5 is okay. Best was Be6+."
};

struct ReviewProgressView
{
    bool active = false;          // moves are still waiting for their first search
    int done = 0;
    int total = 0;
    int depth = 0;
};

struct WhyTextToken
{
    std::wstring text;
    std::string pv;               // non-empty when the token is a clickable move
    int moveCount = 0;
};

struct WhyBoxView
{
    bool visible = false;
    bool blunder = false;         // otherwise brilliant
    std::string baseFen;
    std::vector<WhyTextToken> tokens;
};

struct PuzzlePanelView
{
    bool visible = false;
    bool waiting = false;         // a puzzle is being generated
    bool hasPuzzle = false;
    bool finished = false;
    bool canHelp = false;         // hint and solution are available
    bool whiteToMove = true;
    std::wstring headline;        // "Checkmate in 3"
    std::wstring task;
    int movesFound = 0;
    int movesTotal = 0;
    int rating = 0;               // estimated
    std::wstring message;         // feedback on the last move
    bool messageIsGood = true;
    std::vector<std::wstring> themes;   // filled in once the puzzle is over
    std::vector<std::wstring> notes;
    std::wstring score;
};

struct PlayerHeaderView
{
    bool white = true;
    std::wstring name;
    bool hasClock = false;
    std::wstring clockText;
    bool clockActive = false;
    bool clockLow = false;
    std::wstring note;            // shown on the right, left of the clock
    std::array<int, 5> captured{};   // pawns, knights, bishops, rooks, queens taken
    int materialAdvantage = 0;
};
