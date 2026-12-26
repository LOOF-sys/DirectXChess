#include "analysis/AccuracyModel.h"

#include <algorithm>
#include <cmath>

namespace accuracy
{
    namespace
    {
        // Fitted to chess.com's numbers, see the header.
        constexpr double kWinSlope = 0.00266;      // per centipawn
        constexpr double kLossScale = 0.05978;
        constexpr double kLossExponent = 1.393;
        constexpr double kMeanExponent = 0.4363;   // below 1: bad moves weigh more
        constexpr double kFactor = 1.00842;
        constexpr double kWorstMove = 0.005;

        double WinChance(const Score& score)
        {
            if (score.mate)
                return score.cp > 0 ? 100.0 : 0.0;
            const double cp = std::max(-1000, std::min(1000, score.cp));
            return 100.0 / (1.0 + std::exp(-kWinSlope * cp));
        }
    }

    double Loss(const Score& before, const Score& after)
    {
        return std::max(0.0, WinChance(before) - WinChance(after));
    }

    double OfGame(const std::vector<double>& losses)
    {
        if (losses.empty())
            return 0.0;
        double sum = 0.0;
        for (const double loss : losses)
        {
            const double move = std::exp(-kLossScale * std::pow(std::max(0.0, loss), kLossExponent));
            sum += std::pow(std::max(kWorstMove, move), kMeanExponent);
        }
        const double mean = std::pow(sum / static_cast<double>(losses.size()), 1.0 / kMeanExponent);
        return std::min(100.0, 100.0 * kFactor * mean);
    }

    int EstimatedElo(double accuracy, int moves)
    {
        constexpr int kFewestMoves = 8;
        if (moves < kFewestMoves)
            return 0;
        // A curve through two of chess.com's own game ratings, 68.5% = 700 and
        // 78.4% = 1200, that reaches 2350 at 95%. It is given in steps of 50,
        // as one game does not tell more than that.
        const double elo = 700.0 + 50.505 * (accuracy - 68.5) + 0.7083 * (accuracy - 68.5) * (accuracy - 78.4);
        return accuracy < 45.0 ? 100 : std::max(100, static_cast<int>(std::lround(elo / 50.0)) * 50);
    }
}
