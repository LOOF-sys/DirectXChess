#pragma once

// Plays human-like games for the puzzle generator: a real opening line, then
// moves picked the way players of a given rating pick them.

#include "puzzles/HumanModel.h"

namespace puzzles
{
    struct OpeningLine
    {
        std::string name;
        std::vector<Move> moves;
    };

    // Opening lines weighted by how often real players reach them.
    class OpeningLines
    {
    public:
        // Reads assets/puzzles/openings.tsv.
        bool Load(const std::wstring& path);
        const OpeningLine& Pick(std::mt19937& random) const;
        size_t Count() const { return lines_.size(); }

    private:
        std::vector<OpeningLine> lines_;
        std::vector<double> cumulativeGames_;
    };

    class SimulatedGame
    {
    public:
        SimulatedGame(const OpeningLine& opening, double whiteRating, double blackRating);

        const std::string& Opening() const { return opening_; }
        const Position& Current() const { return position_; }
        const RecentMoves& Recent() const { return recent_; }
        const std::vector<Move>& Moves() const { return moves_; }
        double Rating(PieceColor side) const { return side == PieceColor::White ? whiteRating_ : blackRating_; }

        void Play(const Move& move);

        // Mate, stalemate, bare kings, threefold repetition or fifty moves.
        bool IsOver() const;

    private:
        std::string opening_;
        double whiteRating_;
        double blackRating_;
        Position position_;
        RecentMoves recent_;
        std::vector<Move> moves_;
        std::unordered_map<std::string, int> seen_;
    };

    // The recent-move context after `move` is played from `position`.
    RecentMoves NextRecent(const Position& position, const RecentMoves& recent, const Move& move);
}
