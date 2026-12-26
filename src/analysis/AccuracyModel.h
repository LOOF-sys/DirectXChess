#pragma once

// Accuracy percentages in the style of chess.com's game review, with a rating
// estimate to go with them.
//
// chess.com does not publish its formula. The one in AccuracyModel.cpp was
// fitted to the accuracies of 1,440 players in 720 reviewed chess.com games
// (ratings 300 to 2700) after analyzing those games again with Stockfish. For
// games it was not fitted to, half the results are within 2.8 points.

#include <vector>

namespace accuracy
{
    // An engine score from the mover's side. For a forced mate only the sign of
    // cp counts: positive when the mover is the one mating.
    struct Score
    {
        int cp = 0;
        bool mate = false;
    };

    // Winning chances a move gave away, 0 to 100.
    double Loss(const Score& before, const Score& after);

    // Accuracy in percent, from the losses of all moves of one player.
    double OfGame(const std::vector<double>& losses);

    // The rating such play looks like, or 0 when there are too few moves to say.
    int EstimatedElo(double accuracy, int moves);
}
