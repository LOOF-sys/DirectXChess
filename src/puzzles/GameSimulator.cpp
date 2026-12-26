#include "puzzles/GameSimulator.h"

namespace puzzles
{
    bool OpeningLines::Load(const std::wstring& path)
    {
        lines_.clear();
        cumulativeGames_.clear();
        std::ifstream file(path.c_str());
        std::string text;
        while (std::getline(file, text))
        {
            if (text.empty() || text[0] == '#')
                continue;
            std::istringstream fields(text);
            std::string games;
            std::string moves;
            OpeningLine line;
            if (!std::getline(fields, games, '\t') || !std::getline(fields, line.name, '\t') || !std::getline(fields, moves))
                continue;

            Position position;
            std::istringstream words(moves);
            bool valid = true;
            for (std::string san; valid && words >> san;)
            {
                const std::optional<Move> move = position.FromSan(san);
                valid = move.has_value();
                if (valid)
                {
                    line.moves.push_back(*move);
                    position.Play(*move);
                }
            }
            const int weight = std::atoi(games.c_str());
            if (!valid || line.moves.empty() || weight <= 0)
                continue;
            lines_.push_back(std::move(line));
            cumulativeGames_.push_back((cumulativeGames_.empty() ? 0.0 : cumulativeGames_.back()) + weight);
        }
        return !lines_.empty();
    }

    const OpeningLine& OpeningLines::Pick(std::mt19937& random) const
    {
        static const OpeningLine none;
        if (lines_.empty())
            return none;
        const double at = std::uniform_real_distribution<double>(0.0, cumulativeGames_.back())(random);
        const auto found = std::upper_bound(cumulativeGames_.begin(), cumulativeGames_.end(), at);
        return lines_[std::min(lines_.size() - 1, static_cast<size_t>(found - cumulativeGames_.begin()))];
    }

    RecentMoves NextRecent(const Position& position, const RecentMoves& recent, const Move& move)
    {
        // Seen from the other side, today's opponent move is their own last move.
        RecentMoves next;
        next.opponentLast = move;
        next.opponentCaptured = position.IsCapture(move);
        next.ownLast = recent.opponentLast;
        return next;
    }

    SimulatedGame::SimulatedGame(const OpeningLine& opening, double whiteRating, double blackRating)
        : opening_(opening.name), whiteRating_(whiteRating), blackRating_(blackRating)
    {
        ++seen_[position_.Key()];
        for (const Move& move : opening.moves)
            Play(move);
    }

    void SimulatedGame::Play(const Move& move)
    {
        recent_ = NextRecent(position_, recent_, move);
        position_.Play(move);
        moves_.push_back(move);
        ++seen_[position_.Key()];
    }

    bool SimulatedGame::IsOver() const
    {
        const auto repeated = seen_.find(position_.Key());
        return !position_.HasLegalMove() || position_.IsInsufficientMaterial() ||
            position_.HalfmoveClock() >= 100 || (repeated != seen_.end() && repeated->second >= 3);
    }
}
