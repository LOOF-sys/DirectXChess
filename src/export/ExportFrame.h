#pragma once

// What a GIF or MP4 export shows. Frames are built on the UI thread and painted
// on worker threads, so they own everything they need.

#include "Common.h"
#include "app/AppTypes.h"
#include "app/ViewTypes.h"

// Full-screen moments of an MP4.
enum class ExportMoment
{
    None,
    Intro,        // player versus player
    FindMove,     // "find the best move" with a countdown
    Result        // who won
};

struct ExportFrame
{
    using Board = std::array<std::array<Piece, 8>, 8>;

    // The position and the move that led to it.
    Board board{};
    Board boardBefore{};
    PieceColor turn = PieceColor::White;
    PieceColor mover = PieceColor::None;
    std::string fen;
    std::string beforeFen;
    int historyIndex = -1;            // -1 = start position
    std::string playedUci;            // empty = no move sound
    Square from{};
    Square to{};
    Square checkedKing{};

    // Pieces on their way are painted between two squares.
    struct Traveller
    {
        Piece piece{};
        Square from{};
        Square to{};
    };
    std::vector<Traveller> travellers;
    double travelled = 1.0;           // 0 to 1
    bool tween = false;               // part of an animation, not a resting position

    PieceColor winner = PieceColor::None;   // of the result screen

    // The classification of the move.
    MoveQualityKind qualityKind = MoveQualityKind::None;
    bool engineTopMove = false;

    bool hasEval = false;
    int evalWhiteCp = 0;
    bool evalHasMate = false;
    int evalWhiteMate = 0;
    EvalBarView evalBar;

    // The better move after one that was not the best.
    bool hasArrow = false;
    Square arrowFrom{};
    Square arrowTo{};

    // What the panels say.
    PlayerHeaderView white;
    PlayerHeaderView black;
    std::wstring info;                // opening, or the result at the end
    std::wstring moveLabel;           // "29... g5"
    MoveVerdictView verdict;
    WhyBoxView why;
    AnalysisLinesView lines;
    int lineMove = -1;                // move of the first line that is on the board
    int shownMoves = 0;               // how much of the game the move list shows
    int gradedMoves = 0;              // how much of it the review and graph count

    struct Accuracy
    {
        int moves = 0;
        double percent = 0.0;
        int elo = 0;
    };
    Accuracy whiteAccuracy;
    Accuracy blackAccuracy;

    // The best line after a brilliant move, played out on the gray board.
    bool bestLine = false;
    bool bestLineFinal = false;
    bool backFromBestLine = false;
    std::wstring banner;
    std::wstring brilliantWhyText;
    std::vector<std::string> topLinePvs;

    ExportMoment moment = ExportMoment::None;
    double momentProgress = 0.0;      // 0 to 1
    int secondsLeft = 0;
    std::wstring title;
    std::wstring subtitle;

    // How long the frame stays: a factor on the usual time, a fixed time, or a
    // fixed number of video frames.
    double holdMultiplier = 1.0;
    int holdMs = 0;
    int repeatFrames = 0;
};

// What all frames of an export have in common.
struct ExportScene
{
    bool blackBelow = false;
    QColor lightSquare;
    QColor darkSquare;
    bool coordinates = true;

    struct Move
    {
        QString san;
        QString label;                // "29... g5"
        int number = 1;
        bool white = true;
        MoveQualityKind kind = MoveQualityKind::None;
        bool topMove = false;
    };
    std::vector<Move> moves;
    std::vector<EvalGraphPoint> graphPoints;

    // What to show.
    bool evalBar = true;
    bool graph = false;
    bool moveList = false;
    bool counts = false;
    bool accuracy = false;
    int lineRows = 0;                 // engine lines
    bool explanations = false;        // of brilliant moves and blunders
    double boardScale = 1.0;
};
