#pragma once

// Estimates how hard a puzzle is, on the Lichess puzzle-rating scale.

#include "puzzles/HumanModel.h"

namespace puzzles
{
    // One move the solver has to find.
    struct SolverStep
    {
        Position position;      // solver to move
        RecentMoves recent;
        Move solution;
        SearchResult glance;    // from Glance()
    };

    inline constexpr int kRatingFeatureCount = 48;
    using RatingFeatures = std::array<float, kRatingFeatureCount>;

    // Describes a whole solution; `steps` holds every solver move in order.
    RatingFeatures DescribePuzzle(const std::vector<SolverStep>& steps);

    // Estimated rating of the described puzzle.
    double EstimateRating(const RatingFeatures& features);
}
