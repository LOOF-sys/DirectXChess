#pragma once

// Predicts how likely a human of a given rating is to play each legal move.
//
// A quick engine look at every move ("glance") says how good each move seems
// after one, two, three... plies of thought. Weaker players trust the shallow
// impressions, and everybody prefers natural-looking moves, so games played by
// this model contain the kind of mistakes people really make. The weights were
// fitted to rated games from the Lichess open database (CC0).

#include "puzzles/PuzzleEngine.h"

namespace puzzles
{
    inline constexpr int kGlanceNodes = 6000;

    // The moves just before a position, when known.
    struct RecentMoves
    {
        std::optional<Move> opponentLast;
        bool opponentCaptured = false;
        std::optional<Move> ownLast;
    };

    // Searches every legal move briefly, keeping the scores of each depth.
    bool Glance(EngineProcess& engine, const Position& position, SearchResult& glance);

    inline constexpr int kHumanFeatureCount = 42;
    using HumanFeatures = std::array<float, kHumanFeatureCount>;

    // One row per move in `legal`.
    std::vector<HumanFeatures> DescribeMoves(const Position& position, const RecentMoves& recent,
        const std::vector<Move>& legal, const SearchResult& glance);

    // Probability of each described move for a player of this rating (Lichess
    // blitz/rapid scale). The probabilities add up to 1.
    std::vector<double> HumanMoveProbabilities(const std::vector<HumanFeatures>& moves, double rating);
}
