#include "puzzles/PuzzleFinder.h"
#include "puzzles/PuzzleThemes.h"

namespace puzzles
{
    namespace
    {
        // Search effort, in nodes.
        // Small probes already spot most of the mistakes behind real puzzles;
        // spending four times as much finds only a few more.
        constexpr int kProbeNodesPerMove = 1800;    // plausible moves of the player to move
        constexpr int kScreenNodes = 12000;         // first look at a candidate
        constexpr int kSolverNodes = 24000;         // each solver move while building the line
        constexpr int kReplyNodes = 15000;          // each defending move
        constexpr int kProofNodes = 600000;         // final check of every solver move

        // A move belongs to a player's repertoire of plausible moves when it would
        // be chosen at least this often in the position.
        constexpr double kPlausible = 0.03;
        constexpr size_t kMostPlausibleMoves = 7;

        // Beyond this the game is decided and only mates are left to find.
        constexpr double kDecided = 0.85;

        constexpr int kBeginner = 800;
        constexpr int kLongestMate = 7;
        constexpr int kLongestSolution = 8;

        // Winning chances run from -1 to 1: 0.14 is about +0.75 pawns, 0.3 about
        // +1.7 and 0.6 about +3.8. A gap is the distance to the second-best move.
        constexpr double kWinning = 0.3;
        constexpr double kWinGap = 0.4;
        constexpr double kMistake = 0.3;
        constexpr double kEdge = 0.14;
        constexpr double kEdgeGap = 0.14;
        constexpr double kLevel = 0.17;         // within about 0.9 pawns of equal
        constexpr double kLost = -0.45;         // about -2.6 pawns

        // How much a position resembles the ones where real players made the
        // mistakes behind Lichess puzzles. A logistic fit on puzzle positions
        // against ordinary game positions; the quarter of positions with the
        // highest scores holds more than three quarters of the puzzles.
        struct Tension
        {
            double tactics = 0.0;
            double mates = 0.0;
        };
        constexpr double kTenseForTactics = -0.6;
        constexpr double kTenseForMates = -1.8;

        Tension MeasureTension(const Position& position, const std::vector<HumanFeatures>& moves,
            const std::vector<double>& chances, double bestChance)
        {
            const PieceColor me = position.Turn();
            const PieceColor them = Other(me);
            double heavyMaterial = 0.0;
            double queens = 0.0;
            double myAttacked = 0.0;
            double theirAttacked = 0.0;
            for (int row = 0; row < 8; ++row)
            {
                for (int col = 0; col < 8; ++col)
                {
                    const Square square{ row, col };
                    const Piece& piece = position.At(square);
                    if (piece.type == PieceType::None || piece.type == PieceType::Pawn || piece.type == PieceType::King)
                        continue;
                    heavyMaterial += PieceValue(piece.type);
                    queens += piece.type == PieceType::Queen ? 1.0 : 0.0;
                    if (position.IsAttacked(square, Other(piece.color)))
                        ++(piece.color == me ? myAttacked : theirAttacked);
                }
            }
            double kingRing = 0.0;
            const Square king = position.King(me);
            for (int row = king.row - 1; row <= king.row + 1; ++row)
            {
                for (int col = king.col - 1; col <= king.col + 1; ++col)
                {
                    const Square square{ row, col };
                    if (square.valid() && square != king && position.IsAttacked(square, them))
                        ++kingRing;
                }
            }
            double expectedLoss = 0.0;      // what the player is about to lose, by the glance
            double wobble = 0.0;            // how much impressions change with depth
            double worstSurprise = 0.0;     // a plausible move that turns bad after a second look
            double plausible = 0.0;
            for (size_t i = 0; i < moves.size(); ++i)
            {
                const double first = moves[i][0];
                const double settled = moves[i][3];
                expectedLoss += chances[i] * settled;
                wobble += chances[i] * std::abs(settled - first);
                if (chances[i] >= kPlausible)
                {
                    ++plausible;
                    worstSurprise = std::max(worstSurprise, settled - first);
                }
            }
            const double legal = static_cast<double>(moves.size());
            const double check = position.InCheck() ? 1.0 : 0.0;
            const double lead = std::abs(bestChance);

            Tension tension;
            tension.tactics = 0.493 - 0.1148 * heavyMaterial + 1.0247 * queens - 3.5427 * lead + 7.2208 * expectedLoss -
                0.4468 * wobble + 2.244 * worstSurprise + 0.0621 * legal - 0.0637 * plausible + 1.3303 * check +
                0.2747 * myAttacked + 0.3552 * theirAttacked + 0.2364 * kingRing;
            tension.mates = -2.4183 - 0.1033 * heavyMaterial + 0.9209 * queens - 0.8502 * lead + 5.5224 * expectedLoss +
                4.0046 * wobble + 2.1616 * worstSurprise + 0.0731 * legal - 0.1541 * plausible + 1.6665 * check +
                0.2699 * myAttacked + 0.4604 * theirAttacked + 0.3009 * kingRing;
            return tension;
        }

        double RunnerUp(const SearchResult& search)
        {
            return search.lines.size() > 1 ? search.lines[1].score.WinChance() : -1.0;
        }

        std::vector<Move> ReadLine(Position position, const std::string& pv)
        {
            std::vector<Move> moves;
            std::istringstream words(pv);
            for (std::string uci; words >> uci;)
            {
                const std::optional<Move> move = position.FromUci(uci);
                if (!move)
                    break;
                moves.push_back(*move);
                position.Play(*move);
            }
            return moves;
        }

        bool TakesBack(const SolverStep& step)
        {
            return step.recent.opponentCaptured && step.recent.opponentLast && step.recent.opponentLast->to == step.solution.to;
        }

        int BalanceFor(const Position& position, PieceColor side)
        {
            return position.Material(side) - position.Material(Other(side));
        }

        // Side to move's material balance once neither side has a profitable
        // capture left (a captures-only search on material alone).
        int QuietBalance(const Position& position, int alpha, int beta)
        {
            const int standing = position.MaterialBalance();
            alpha = std::max(alpha, standing);
            if (alpha >= beta)
                return alpha;
            std::vector<std::pair<int, Move>> captures;
            for (const Move& move : position.LegalMoves())
            {
                const int gain = position.IsCapture(move) || move.promotion == PieceType::Queen ? position.ExchangeGain(move) : 0;
                if (gain > 0)
                    captures.emplace_back(gain, move);
            }
            std::stable_sort(captures.begin(), captures.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
            for (const auto& [gain, move] : captures)
            {
                alpha = std::max(alpha, -QuietBalance(position.After(move), -beta, -alpha));
                if (alpha >= beta)
                    break;
            }
            return alpha;
        }
    }

    std::optional<Position> Puzzle::Start() const
    {
        Position position;
        for (const std::string& uci : game)
        {
            const std::optional<Move> move = position.FromUci(uci);
            if (!move)
                return std::nullopt;
            position.Play(*move);
        }
        return position;
    }

    bool PuzzleWish::Matches(const Puzzle& puzzle) const
    {
        return Allows(puzzle.kind) && puzzle.rating >= minRating && puzzle.rating <= maxRating &&
            puzzle.SolverMoves() >= MovesFor(puzzle.kind).least && puzzle.SolverMoves() <= MovesFor(puzzle.kind).most;
    }

    PuzzleWish PuzzleWish::ForRating(int rating, int tolerance)
    {
        // Follows the lengths of rated Lichess puzzles, which average 1.3 moves
        // at 700 and 3.9 at 2500. Positional ideas are shorter by nature.
        struct Level
        {
            int upTo;
            Moves mate;
            Moves win;
            Moves positional;
            Moves hold;
        };
        constexpr Level kLevels[] = {
            {  800, { 1, 2 }, { 1, 2 }, { 1, 1 }, { 1, 2 } },
            { 1200, { 1, 3 }, { 1, 3 }, { 1, 2 }, { 1, 3 } },
            { 1600, { 2, 3 }, { 2, 4 }, { 1, 3 }, { 2, 4 } },
            { 2000, { 2, 4 }, { 2, 5 }, { 2, 4 }, { 2, 5 } },
            { 2300, { 3, 6 }, { 3, 6 }, { 2, 6 }, { 3, 8 } },
            { 9999, { 3, 8 }, { 4, 8 }, { 3, 8 }, { 4, 8 } },
        };
        const Level& level = *std::find_if(std::begin(kLevels), std::end(kLevels),
            [rating](const Level& entry) { return rating < entry.upTo; });

        PuzzleWish wish;
        wish.minRating = rating - tolerance;
        wish.maxRating = rating + tolerance;
        wish.moves = { level.mate, level.win, level.positional, level.hold };
        return wish;
    }

    bool PuzzleFinder::Look(const Position& position, int nodes, int lines, SearchResult& result)
    {
        SearchLimits limits;
        limits.nodes = nodes;
        limits.lines = lines;
        return brain_.Search(position, limits, result);
    }

    std::optional<PuzzleFinder::Outcome> PuzzleFinder::PlayOut(const Position& position, const std::string& pv, PieceColor solver)
    {
        constexpr size_t kHorizon = 7;
        Outcome outcome;
        outcome.end = position;
        std::vector<Move> line = ReadLine(position, pv);
        while (outcome.moves.size() < kHorizon && outcome.end.HasLegalMove())
        {
            // The engine's line can be cut short; ask for more when it is.
            if (line.empty())
            {
                SearchResult more;
                if (!Look(outcome.end, kReplyNodes / 2, 1, more))
                    return std::nullopt;
                line = ReadLine(outcome.end, more.lines.front().pv);
                if (line.empty())
                    return std::nullopt;
            }
            outcome.end.Play(line.front());
            outcome.moves.push_back(line.front());
            line.erase(line.begin());
        }
        // Whatever still hangs at the horizon is counted as taken.
        const int quiet = QuietBalance(outcome.end, -1000, 1000);
        outcome.balance = outcome.end.Turn() == solver ? quiet : -quiet;
        return outcome;
    }

    // -----------------------------------------------------------------------
    // Playing a game and spotting candidates
    // -----------------------------------------------------------------------

    bool PuzzleFinder::Advance(SimulatedGame& game, const PuzzleWish& wish, std::mt19937& random, const Sink& found)
    {
        if (game.IsOver())
            return false;
        const Position& position = game.Current();
        const std::vector<Move> legal = position.LegalMoves();
        SearchResult glance;
        if (!Glance(eyes_, position, glance))
            return false;
        ++positionsSeen_;
        const std::vector<HumanFeatures> described = DescribeMoves(position, game.Recent(), legal, glance);
        const std::vector<double> chances = HumanMoveProbabilities(described, game.Rating(position.Turn()));
        const double bestChance = glance.lines.front().score.WinChance();
        const bool wantsMates = wish.Allows(PuzzleKind::Mate);
        const bool wantsOthers = wish.Allows(PuzzleKind::WinMaterial) || wish.Allows(PuzzleKind::Positional) ||
            wish.Allows(PuzzleKind::Hold);
        if (!wantsMates && std::abs(bestChance) > kDecided)
            return false;

        // The moves this player might really choose here, likeliest first.
        std::vector<size_t> order(legal.size());
        for (size_t i = 0; i < order.size(); ++i)
            order[i] = i;
        std::sort(order.begin(), order.end(), [&chances](size_t a, size_t b) { return chances[a] > chances[b]; });
        std::vector<Move> plausible;
        std::vector<double> playChances;
        for (size_t i : order)
        {
            if (plausible.size() >= kMostPlausibleMoves || (!plausible.empty() && chances[i] < kPlausible))
                break;
            // Explore big mistakes, but seldom play on after one: a lopsided game
            // has less to offer. Mates are the exception; they end such games.
            const bool blunder = described[i][3] > kMistake;
            plausible.push_back(legal[i]);
            playChances.push_back(blunder && !wantsMates ? chances[i] * 0.1 : chances[i]);
        }

        const Tension tension = MeasureTension(position, described, chances, bestChance);
        if (((wantsMates && tension.mates >= kTenseForMates) || (wantsOthers && tension.tactics >= kTenseForTactics)) &&
            !Probe(game, wish, plausible, glance.lines.front().move, playChances, found))
            return false;

        std::discrete_distribution<size_t> pick(playChances.begin(), playChances.end());
        game.Play(plausible[pick(random)]);
        return !game.IsOver();
    }

    bool PuzzleFinder::Probe(const SimulatedGame& game, const PuzzleWish& wish, const std::vector<Move>& plausible,
        const std::string& seemsBest, std::vector<double>& playChances, const Sink& found)
    {
        const Position& position = game.Current();
        SearchLimits limits;
        for (const Move& move : plausible)
            limits.onlyMoves.push_back(MoveToUci(move));
        if (std::find(limits.onlyMoves.begin(), limits.onlyMoves.end(), seemsBest) == limits.onlyMoves.end())
            limits.onlyMoves.push_back(seemsBest);
        limits.lines = static_cast<int>(limits.onlyMoves.size());
        limits.nodes = kProbeNodesPerMove * limits.lines;
        SearchResult probe;
        if (!brain_.Search(position, limits, probe))
            return false;
        const double bestChance = probe.lines.front().score.WinChance();

        // Everything that seems playable but one move loses: a defensive puzzle.
        if (wish.Allows(PuzzleKind::Hold) && plausible.size() > 1 && probe.lines.size() > 1 &&
            std::abs(bestChance) <= kLevel && RunnerUp(probe) <= kLost + 0.1)
        {
            Candidate candidate{ position, game.Recent(), std::nullopt, bestChance, probe.lines.front().move };
            if (WorthBuilding(candidate, wish))
            {
                if (std::optional<Puzzle> puzzle = Build(game, candidate, wish))
                    found(std::move(*puzzle));
            }
        }

        // Plausible mistakes the opponent could punish.
        for (size_t i = 0; i < plausible.size(); ++i)
        {
            const EngineLine* line = probe.Find(MoveToUci(plausible[i]));
            if (!line)
                continue;
            const double loss = bestChance - line->score.WinChance();
            const bool walksIntoMate = line->score.mate < 0 && line->score.mate >= -kLongestMate &&
                probe.lines.front().score.mate >= 0;
            const bool blunder = loss >= kMistake - 0.05;
            if (loss > kMistake && !wish.Allows(PuzzleKind::Mate))
                playChances[i] = std::min(playChances[i], 0.01);
            const bool useful = (walksIntoMate && wish.Allows(PuzzleKind::Mate)) ||
                (blunder && !walksIntoMate && wish.Allows(PuzzleKind::WinMaterial)) ||
                (loss >= kEdgeGap && !walksIntoMate && wish.Allows(PuzzleKind::Positional));
            if (!useful)
                continue;
            const std::vector<Move> punishment = ReadLine(position, line->pv);
            if (punishment.size() < 2)
                continue;
            Candidate candidate{ position.After(plausible[i]), NextRecent(position, game.Recent(), plausible[i]),
                plausible[i], -bestChance, MoveToUci(punishment[1]) };
            if (!WorthBuilding(candidate, wish))
                continue;
            if (std::optional<Puzzle> puzzle = Build(game, candidate, wish))
                found(std::move(*puzzle));
        }
        return brain_.Running() && eyes_.Running();
    }

    bool PuzzleFinder::WorthBuilding(const Candidate& candidate, const PuzzleWish& wish)
    {
        const std::optional<Move> answer = candidate.position.FromUci(candidate.answer);
        if (!answer)
            return false;
        // Taking something for free ends the story after one move.
        if (wish.MovesFor(PuzzleKind::WinMaterial).least > 1 && candidate.mistake &&
            candidate.position.ExchangeGain(*answer) >= 2 && !candidate.position.GivesCheck(*answer))
            return false;

        // The first move alone already says a lot about the difficulty. The whole
        // puzzle is hardly ever easier, and only so much harder.
        if (wish.minRating > 0 || wish.maxRating < 3000)
        {
            SolverStep first{ candidate.position, candidate.recent, *answer, {} };
            first.recent.ownLast.reset();
            if (!Glance(eyes_, first.position, first.glance))
                return false;
            const double rating = EstimateRating(DescribePuzzle({ first }));
            if (rating > wish.maxRating || rating < wish.minRating - 700)
                return false;
        }
        return true;
    }

    // -----------------------------------------------------------------------
    // Building one puzzle
    // -----------------------------------------------------------------------

    std::optional<PuzzleKind> PuzzleFinder::Classify(const Candidate& candidate, const SearchResult& search) const
    {
        const Score best = search.lines.front().score;
        const double chance = best.WinChance();
        const double gained = chance - candidate.chanceBefore;
        if (best.mate > 0 && best.mate <= kLongestMate)
            return PuzzleKind::Mate;
        if (best.IsMate())
            return std::nullopt;
        if (chance >= kWinning && gained >= kMistake && candidate.chanceBefore <= 0.5)
            return PuzzleKind::WinMaterial;
        if (candidate.mistake && chance >= kEdge && gained >= kEdgeGap && candidate.chanceBefore <= 0.3)
            return PuzzleKind::Positional;
        if (!candidate.mistake && std::abs(chance) <= kLevel)
            return PuzzleKind::Hold;
        return std::nullopt;
    }

    bool PuzzleFinder::IsOnlyMove(PuzzleKind kind, const SearchResult& search, double slack)
    {
        const Score best = search.lines.front().score;
        const double chance = best.WinChance();
        const double second = RunnerUp(search);
        switch (kind)
        {
        case PuzzleKind::Mate:
            // The task is to mate, so only a second mate would spoil it.
            return best.mate == 1 || (best.mate > 1 && (search.lines.size() < 2 || search.lines[1].score.mate <= 0));
        case PuzzleKind::WinMaterial:
            return chance >= kWinning - slack && chance - second >= kWinGap - slack;
        case PuzzleKind::Positional:
            return !best.IsMate() && chance >= kEdge - slack / 2 && chance - second >= kEdgeGap - slack / 2;
        case PuzzleKind::Hold:
            return std::abs(chance) <= kLevel + slack && second <= kLost + slack;
        }
        return false;
    }

    std::optional<Puzzle> PuzzleFinder::Build(const SimulatedGame& game, const Candidate& candidate, const PuzzleWish& wish)
    {
        SearchResult search;
        if (!Look(candidate.position, kScreenNodes, 2, search))
            return std::nullopt;
        const std::optional<PuzzleKind> kind = Classify(candidate, search);
        // A winning line may turn out to win no material, which makes it positional.
        if (!kind || !(wish.Allows(*kind) || (*kind == PuzzleKind::WinMaterial && wish.Allows(PuzzleKind::Positional))) ||
            !IsOnlyMove(*kind, search, 0.1))
            return std::nullopt;
        std::optional<Line> line = FollowLine(*kind, candidate);
        if (!line)
            return std::nullopt;

        Puzzle puzzle;
        puzzle.kind = *kind;
        puzzle.opening = game.Opening();
        puzzle.players = static_cast<int>(std::lround((game.Rating(PieceColor::White) + game.Rating(PieceColor::Black)) / 2.0));
        const auto append = [&puzzle](const std::vector<Move>& moves) {
            for (const Move& move : moves)
                puzzle.game.push_back(MoveToUci(move));
        };
        append(game.Moves());
        append(line->lead);
        for (size_t i = 0; i < line->steps.size(); ++i)
        {
            puzzle.solution.push_back(MoveToUci(line->steps[i].solution));
            if (i < line->replies.size())
                puzzle.solution.push_back(MoveToUci(line->replies[i]));
        }
        if (puzzle.kind != PuzzleKind::Mate && !Judge(*line, puzzle))
            return std::nullopt;
        const PuzzleWish::Moves& length = wish.MovesFor(puzzle.kind);
        if (!wish.Allows(puzzle.kind) || puzzle.SolverMoves() < length.least || puzzle.SolverMoves() > length.most)
            return std::nullopt;

        for (SolverStep& step : line->steps)
        {
            if (!Glance(eyes_, step.position, step.glance))
                return std::nullopt;
        }
        puzzle.rating = static_cast<int>(std::lround(EstimateRating(DescribePuzzle(line->steps))));
        // Just taking a piece back is a puzzle for beginners at best.
        const bool onlyTakesBack = line->steps.size() == 1 && TakesBack(line->steps.front());
        if (!wish.Matches(puzzle) || (onlyTakesBack && puzzle.rating >= kBeginner))
            return std::nullopt;
        return puzzle;
    }

    std::optional<PuzzleFinder::Line> PuzzleFinder::FollowLine(PuzzleKind kind, const Candidate& candidate)
    {
        Line line;
        if (candidate.mistake)
            line.lead.push_back(*candidate.mistake);
        Position position = candidate.position;
        RecentMoves recent = candidate.recent;
        std::set<std::string> visited{ position.Key() };
        bool goesOn = true;
        while (goesOn && static_cast<int>(line.steps.size()) < kLongestSolution)
        {
            SearchResult search;
            if (!Look(position, kSolverNodes, 2, search))
                return std::nullopt;
            const std::optional<Move> move = position.FromUci(search.lines.front().move);
            // Once a line starts to repeat itself, the point has been made.
            if (!move || !IsOnlyMove(kind, search, 0.0) || !visited.insert(position.After(*move).Key()).second)
                break;
            line.steps.push_back(SolverStep{ position, recent, *move, {} });
            recent = NextRecent(position, recent, *move);
            position.Play(*move);
            if (!position.HasLegalMove())
                break;

            const std::optional<Move> reply = ChooseReply(kind, position);
            if (!reply)
                return std::nullopt;
            line.replies.push_back(*reply);
            recent = NextRecent(position, recent, *reply);
            position.Play(*reply);
            goesOn = position.HasLegalMove() && !position.IsInsufficientMaterial() && visited.insert(position.Key()).second;
        }

        // Mates must be forced to the very end. Other lines finish on a move
        // that was a real choice.
        const auto hasChoice = [](const SolverStep& step) { return step.position.LegalMoves().size() > 1; };
        const bool mates = !line.steps.empty() && line.steps.back().position.After(line.steps.back().solution).IsCheckmate();
        if (mates != (kind == PuzzleKind::Mate))
            return std::nullopt;
        while (!mates && !line.steps.empty() && !hasChoice(line.steps.back()))
            line.steps.pop_back();
        // Taking back is automatic, so the puzzle begins after it.
        while (line.steps.size() > 1 && TakesBack(line.steps.front()))
        {
            line.lead.push_back(line.steps.front().solution);
            line.lead.push_back(line.replies.front());
            line.steps.erase(line.steps.begin());
            line.replies.erase(line.replies.begin());
        }
        if (line.steps.empty() || !hasChoice(line.steps.front()))
            return std::nullopt;
        line.replies.resize(line.steps.size() - 1);
        // The rating model never sees the solver's previous move.
        line.steps.front().recent.ownLast.reset();
        return line;
    }

    bool PuzzleFinder::Judge(const Line& line, Puzzle& puzzle)
    {
        const SolverStep& first = line.steps.front();
        const SolverStep& last = line.steps.back();
        const PieceColor solver = first.position.Turn();
        SearchLimits limits;
        limits.nodes = kSolverNodes;
        limits.onlyMoves = { MoveToUci(last.solution) };
        SearchResult search;
        if (!brain_.Search(last.position, limits, search))
            return false;
        const EngineLine& best = search.lines.front();
        const std::optional<Outcome> outcome = PlayOut(last.position, best.pv, solver);
        if (!outcome)
            return false;
        puzzle.evaluation = best.score.IsMate() ? 10000 : best.score.centipawns;
        for (size_t i = 1; i < outcome->moves.size(); ++i)
            puzzle.aftermath.push_back(MoveToUci(outcome->moves[i]));
        puzzle.materialGain = outcome->balance - BalanceFor(first.position, solver);

        if (puzzle.kind == PuzzleKind::WinMaterial && puzzle.materialGain >= 1)
            return true;
        if (TakesBack(first))
            return false;
        if (puzzle.kind == PuzzleKind::Hold)
            return true;

        // Positional play starts with a quiet move or an even trade, gives up a
        // pawn at most, wins no material and leaves something to point at.
        puzzle.kind = PuzzleKind::Positional;
        const bool unevenTrade = first.position.IsCapture(first.solution) &&
            PieceValue(first.position.CapturedType(first.solution)) != PieceValue(first.position.At(first.solution.from).type);
        const bool sacrifices = std::any_of(line.steps.begin(), line.steps.end(), [](const SolverStep& step) {
            return step.position.ExchangeGain(step.solution) < -1;
        });
        return !unevenTrade && !sacrifices && !first.position.InCheck() && !first.position.GivesCheck(first.solution) &&
            puzzle.materialGain <= 0 && puzzle.materialGain >= -1 &&
            !FindPositionalGains(first.position, outcome->end, solver).empty();
    }

    std::optional<Move> PuzzleFinder::ChooseReply(PuzzleKind kind, const Position& position)
    {
        const std::vector<Move> replies = position.LegalMoves();
        if (replies.size() == 1)
            return replies.front();
        SearchResult defence;
        if (!Look(position, kReplyNodes, 3, defence))
            return std::nullopt;
        const Score best = defence.lines.front().score;
        const std::optional<Move> strongest = position.FromUci(defence.lines.front().move);

        // Among equally stubborn replies, prefer one that sets another problem.
        for (const EngineLine& line : defence.lines)
        {
            const bool equal = kind == PuzzleKind::Mate ? line.score.mate == best.mate
                : best.WinChance() - line.score.WinChance() <= 0.03;
            const std::optional<Move> reply = position.FromUci(line.move);
            if (!equal || !reply)
                break;
            const Position next = position.After(*reply);
            SearchResult answer;
            if (!next.HasLegalMove() || !Look(next, kScreenNodes, 2, answer))
                continue;
            if (answer.lines.size() > 1 && IsOnlyMove(kind, answer, 0.05))
                return reply;
        }
        return strongest;
    }

    // -----------------------------------------------------------------------
    // Proof
    // -----------------------------------------------------------------------

    bool PuzzleFinder::Prove(const Puzzle& puzzle)
    {
        std::optional<Position> position = puzzle.Start();
        if (!position || puzzle.solution.empty())
            return false;
        // Positional margins are small, so they get a closer look and no leeway.
        const bool subtle = puzzle.kind == PuzzleKind::Positional;
        const int nodes = subtle ? kProofNodes * 2 : kProofNodes;
        const double slack = subtle ? 0.0 : 0.05;
        SearchResult search;
        for (size_t i = 0; i < puzzle.solution.size(); ++i)
        {
            const std::optional<Move> move = position->FromUci(puzzle.solution[i]);
            if (!move)
                return false;
            const int solverMovesLeft = static_cast<int>(puzzle.solution.size() - i + 1) / 2;
            if (i % 2 == 0)
            {
                if (!Look(*position, nodes, 2, search) || !IsOnlyMove(puzzle.kind, search, slack))
                    return false;
                const EngineLine& best = search.lines.front();
                const bool finalMate = puzzle.kind == PuzzleKind::Mate && best.score.mate == 1 && solverMovesLeft == 1;
                if (!finalMate && best.move != puzzle.solution[i])
                    return false;
                if (puzzle.kind == PuzzleKind::Mate && best.score.mate != solverMovesLeft)
                    return false;
            }
            else if (position->LegalMoves().size() > 1)
            {
                // The reply shown must be about as good as the best defence.
                if (!Look(*position, kProofNodes / 3, 1, search))
                    return false;
                const EngineLine best = search.lines.front();
                if (best.move != puzzle.solution[i])
                {
                    SearchLimits limits;
                    limits.nodes = kProofNodes / 3;
                    limits.onlyMoves = { puzzle.solution[i] };
                    SearchResult shown;
                    if (!brain_.Search(*position, limits, shown))
                        return false;
                    const Score reply = shown.lines.front().score;
                    if (puzzle.kind == PuzzleKind::Mate ? reply.mate != -solverMovesLeft
                        : best.score.WinChance() - reply.WinChance() > 0.12)
                        return false;
                }
            }
            position->Play(*move);
        }
        return true;
    }
}
