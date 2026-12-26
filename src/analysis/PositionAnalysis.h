#pragma once

// Analysis is stored per position: whatever the engine finds out about a
// position stays valid no matter what is shown on the board. Evaluations,
// engine lines, hints and move classifications are all derived from it.

#include "Common.h"
#include "app/AppTypes.h"

struct PositionAnalysis
{
    std::map<int, StockfishAnalysisResult> byDepth;   // one result per completed depth
    int lines = 0;            // MultiPV these results were searched with
    bool finished = false;    // a deeper search cannot add anything
    int failures = 0;         // how often the engine broke down on this position

    int Depth() const { return byDepth.empty() ? 0 : byDepth.rbegin()->first; }

    const StockfishAnalysisResult* Deepest() const
    {
        return byDepth.empty() ? nullptr : &byDepth.rbegin()->second;
    }

    // The deepest result that is not deeper than `depth`. Two positions are
    // only comparable at the same depth.
    const StockfishAnalysisResult* At(int depth) const
    {
        auto it = byDepth.upper_bound(depth);
        return it == byDepth.begin() ? nullptr : &std::prev(it)->second;
    }

    void Store(const StockfishAnalysisResult& result, int keepFromDepth);
};

struct AnalysisRequest
{
    enum class Kind
    {
        Position,     // search a position
        Sacrifice     // find out whether a sacrifice makes a move brilliant
    };

    Kind kind = Kind::Position;
    int priority = 0;             // lower is more urgent
    std::string position;         // exactly what the engine is told
    int depth = 0;
    int lines = 1;

    // Kind::Sacrifice
    std::string beforeFen;
    std::string afterFen;
    std::string uci;
    PieceColor mover = PieceColor::None;
    StockfishAnalysisResult before;
    StockfishAnalysisResult after;
    MoveQualityResult quality;
};

// Posted to the UI thread with WM_ANALYSIS_DONE.
struct AnalysisReply
{
    unsigned int generation = 0;  // which engine the result belongs to
    bool finished = false;        // otherwise one more depth is complete
    AnalysisRequest request;
    StockfishAnalysisResult result;
    bool interrupted = false;     // Kind::Sacrifice: stopped before there was an answer
    std::wstring brilliantWhyText;
};
