#include "puzzles/PuzzleThemes.h"

namespace puzzles
{
    namespace
    {
        struct SolutionMove
        {
            Position before;
            Move move;
            Position after;
        };

        std::vector<SolutionMove> Replay(Position position, const std::vector<std::string>& moves)
        {
            std::vector<SolutionMove> line;
            for (const std::string& uci : moves)
            {
                const std::optional<Move> move = position.FromUci(uci);
                if (!move)
                    break;
                line.push_back(SolutionMove{ position, *move, position.After(*move) });
                position.Play(*move);
            }
            return line;
        }

        int Worth(PieceType type)
        {
            return type == PieceType::King ? 100 : PieceValue(type);
        }

        bool Attacks(const Position& position, Square from, Square target)
        {
            const std::vector<Square> squares = position.AttackedFrom(from);
            return std::find(squares.begin(), squares.end(), target) != squares.end();
        }

        // True when `between` lies strictly inside the straight line from a to b.
        bool LiesBetween(Square a, Square b, Square between)
        {
            const int rows = b.row - a.row;
            const int cols = b.col - a.col;
            if (rows != 0 && cols != 0 && std::abs(rows) != std::abs(cols))
                return false;
            const int steps = std::max(std::abs(rows), std::abs(cols));
            for (int i = 1; i < steps; ++i)
            {
                if (between == Square{ a.row + rows / steps * i, a.col + cols / steps * i })
                    return true;
            }
            return false;
        }

        bool IsUndefended(const Position& position, Square square)
        {
            return !position.IsAttacked(square, position.At(square).color);
        }

        bool ForksPieces(const SolutionMove& played, PieceColor solver)
        {
            const Position& board = played.after;
            const Square from = played.move.to;
            const PieceType forker = board.At(from).type;
            if (forker == PieceType::King || board.ExchangeThreat(from) > 0)
                return false;
            int targets = 0;
            for (Square square : board.AttackedFrom(from))
            {
                const Piece& piece = board.At(square);
                if (piece.type == PieceType::None || piece.type == PieceType::Pawn || piece.color == solver)
                    continue;
                if (Worth(piece.type) > Worth(forker) || (IsUndefended(board, square) && !Attacks(board, square, from)))
                    ++targets;
            }
            return targets > 1;
        }

        // Finds an opposing piece that is pinned to its king and suffers for it:
        // it cannot take something it attacks, or cannot run from the pinner.
        bool ProfitsFromPin(const Position& position, PieceColor solver)
        {
            const Square king = position.King(Other(solver));
            for (int rowStep = -1; rowStep <= 1; ++rowStep)
            {
                for (int colStep = -1; colStep <= 1; ++colStep)
                {
                    if (rowStep == 0 && colStep == 0)
                        continue;
                    Square pinned{};
                    Square pinner{};
                    for (Square at{ king.row + rowStep, king.col + colStep }; at.valid(); at = Square{ at.row + rowStep, at.col + colStep })
                    {
                        const Piece& piece = position.At(at);
                        if (piece.type == PieceType::None)
                            continue;
                        if (!pinned.valid() && piece.color != solver)
                        {
                            pinned = at;
                            continue;
                        }
                        const bool straight = rowStep == 0 || colStep == 0;
                        if (pinned.valid() && piece.color == solver && (piece.type == PieceType::Queen ||
                            piece.type == (straight ? PieceType::Rook : PieceType::Bishop)))
                            pinner = at;
                        break;
                    }
                    if (!pinner.valid())
                        continue;

                    const auto onLine = [&](Square square) {
                        return square == pinner || LiesBetween(king, pinner, square);
                    };
                    const int worth = PieceValue(position.At(pinned).type);
                    bool canLeave = false;
                    for (Square target : position.AttackedFrom(pinned))
                    {
                        if (onLine(target))
                            continue;
                        const Piece& piece = position.At(target);
                        if (piece.type == PieceType::None)
                            canLeave = canLeave || position.At(pinned).type != PieceType::Pawn;
                        else if (piece.color == solver && (PieceValue(piece.type) > worth || IsUndefended(position, target)))
                            return true;
                    }
                    if (worth > PieceValue(position.At(pinner).type) ||
                        (canLeave && IsUndefended(position, pinned) && !Attacks(position, pinned, pinner)))
                        return true;
                }
            }
            return false;
        }

        std::optional<std::string> MatePattern(const Position& end, PieceColor solver)
        {
            const PieceColor loser = Other(solver);
            const Square king = end.King(loser);
            const std::vector<Square> checkers = end.Attackers(king, solver);
            const auto ownPiece = [&](Square square) {
                return end.At(square).type != PieceType::None && end.At(square).color == loser;
            };

            bool smothered = checkers.size() == 1 && end.At(checkers.front()).type == PieceType::Knight;
            for (int row = king.row - 1; row <= king.row + 1; ++row)
            {
                for (int col = king.col - 1; col <= king.col + 1; ++col)
                {
                    const Square square{ row, col };
                    if (square.valid() && square != king && !ownPiece(square))
                        smothered = false;
                }
            }
            if (smothered)
                return "Smothered mate";

            const int homeRow = loser == PieceColor::White ? 7 : 0;
            const int forward = loser == PieceColor::White ? -1 : 1;
            bool backRank = king.row == homeRow && std::any_of(checkers.begin(), checkers.end(),
                [&](Square square) { return square.row == homeRow; });
            for (int col = king.col - 1; col <= king.col + 1; ++col)
            {
                const Square square{ homeRow + forward, col };
                if (square.valid() && (!ownPiece(square) || end.IsAttacked(square, solver)))
                    backRank = false;
            }
            if (backRank)
                return "Back-rank mate";
            return std::nullopt;
        }

        // Pawn structure of one side.
        struct Pawns
        {
            std::array<int, 8> onFile{};
            std::vector<Square> squares;
        };

        Pawns CollectPawns(const Position& position, PieceColor side)
        {
            Pawns pawns;
            for (int row = 0; row < 8; ++row)
            {
                for (int col = 0; col < 8; ++col)
                {
                    const Piece& piece = position.At(Square{ row, col });
                    if (piece.type == PieceType::Pawn && piece.color == side)
                    {
                        ++pawns.onFile[static_cast<size_t>(col)];
                        pawns.squares.push_back(Square{ row, col });
                    }
                }
            }
            return pawns;
        }

        bool IsIsolated(const Pawns& pawns, int file)
        {
            const auto count = [&pawns](int col) { return col < 0 || col > 7 ? 0 : pawns.onFile[static_cast<size_t>(col)]; };
            return count(file) > 0 && count(file - 1) == 0 && count(file + 1) == 0;
        }

        bool IsPassed(Square pawn, PieceColor side, const Pawns& enemy)
        {
            return std::none_of(enemy.squares.begin(), enemy.squares.end(), [&](Square other) {
                const bool ahead = side == PieceColor::White ? other.row < pawn.row : other.row > pawn.row;
                return ahead && std::abs(other.col - pawn.col) <= 1;
            });
        }

        bool HasPiece(const Position& position, PieceColor side, PieceType type, int atLeast = 1)
        {
            int count = 0;
            for (const auto& row : position.Squares())
            {
                for (const Piece& piece : row)
                    count += piece.type == type && piece.color == side ? 1 : 0;
            }
            return count >= atLeast;
        }

        int Activity(const Position& position, PieceColor side)
        {
            int squares = 0;
            for (int row = 0; row < 8; ++row)
            {
                for (int col = 0; col < 8; ++col)
                {
                    const Piece& piece = position.At(Square{ row, col });
                    if (piece.color == side && piece.type != PieceType::Pawn && piece.type != PieceType::King)
                        squares += static_cast<int>(position.AttackedFrom(Square{ row, col }).size());
                }
            }
            return squares;
        }

        // Own pawns on the king's file and its neighbours, up to two rows ahead.
        int KingShelter(const Position& position, PieceColor side)
        {
            const Square king = position.King(side);
            const int forward = side == PieceColor::White ? -1 : 1;
            int pawns = 0;
            for (int ahead = 1; ahead <= 2; ++ahead)
            {
                for (int col = king.col - 1; col <= king.col + 1; ++col)
                {
                    const Square square{ king.row + forward * ahead, col };
                    pawns += square.valid() && position.At(square).type == PieceType::Pawn && position.At(square).color == side;
                }
            }
            return pawns;
        }
    }

    std::vector<std::string> FindThemes(const Position& before, const Move& setup, const std::vector<std::string>& solution)
    {
        const Position start = before.After(setup);
        const std::vector<SolutionMove> line = Replay(start, solution);
        if (line.empty())
            return {};
        const SolutionMove opening{ before, setup, start };
        const PieceColor solver = start.Turn();
        const int startBalance = start.MaterialBalance();
        std::vector<std::string> themes;
        const auto add = [&themes](const std::string& theme) {
            if (std::find(themes.begin(), themes.end(), theme) == themes.end())
                themes.push_back(theme);
        };

        if (line.back().after.IsCheckmate())
        {
            if (const std::optional<std::string> pattern = MatePattern(line.back().after, solver))
                add(*pattern);
        }

        for (size_t i = 0; i < line.size(); i += 2)
        {
            const SolutionMove& played = line[i];
            const PieceType mover = played.before.At(played.move.from).type;
            const SolutionMove* reply = i + 1 < line.size() ? &line[i + 1] : nullptr;
            const SolutionMove* next = i + 2 < line.size() ? &line[i + 2] : nullptr;
            const SolutionMove* previous = i >= 2 ? &line[i - 2] : nullptr;

            // Still behind after the following move, so it was no mere exchange.
            if (next && -next->after.MaterialBalance() - startBalance <= -2)
                add("Sacrifice");

            const std::vector<Square> checkers = played.after.Attackers(played.after.King(Other(solver)), solver);
            if (checkers.size() > 1)
                add("Double check");
            else if (checkers.size() == 1 && checkers.front() != played.move.to &&
                !played.move.castleKingSide && !played.move.castleQueenSide)
                add("Discovered check");
            if (previous && played.before.IsCapture(played.move) && played.move.from != previous->move.to &&
                played.move.to != previous->move.to && LiesBetween(played.move.from, played.move.to, previous->move.from))
                add("Discovered attack");

            // A capture that ends the line may hit two pieces by accident.
            const bool closesWithCapture = !next && line.size() > 1 && played.before.IsCapture(played.move);
            if (!played.after.IsCheckmate() && !closesWithCapture && ForksPieces(played, solver))
                add("Fork");
            if (ProfitsFromPin(played.after, solver))
                add("Pin");

            // A line piece takes what stood behind the piece that had to move.
            const SolutionMove* forced = i >= 1 ? &line[i - 1] : nullptr;
            if (forced && played.before.IsCapture(played.move) && forced->move.to != played.move.to &&
                (mover == PieceType::Bishop || mover == PieceType::Rook || mover == PieceType::Queen) &&
                LiesBetween(played.move.from, played.move.to, forced->move.from) && !played.after.IsCheckmate() &&
                Worth(forced->before.At(forced->move.from).type) > Worth(played.before.CapturedType(played.move)) &&
                played.before.ExchangeGain(played.move) > 0)
                add("Skewer");

            if (reply && next && next->move.to != reply->move.to && next->move.to != played.move.to)
            {
                const Square target = next->move.to;
                const PieceType taker = next->before.At(next->move.from).type;
                const PieceType taken = next->before.CapturedType(next->move);
                // The guard mattered only if taking a guarded piece would not pay.
                const bool needsNoGuard = next->after.IsCheckmate() || (taken != PieceType::None && Worth(taken) <= Worth(taker));
                const bool takesGuard = played.before.IsCapture(played.move) && !played.move.enPassant &&
                    Attacks(played.before, played.move.to, target);
                if (needsNoGuard && takesGuard && checkers.empty() && !played.before.InCheck() &&
                    next->move.from != played.move.to && (next->after.IsCheckmate() || IsUndefended(next->before, target)))
                    add("Removing the defender");
                const bool forcedAway = reply->move.to == played.move.to || !checkers.empty();
                const int won = PieceValue(played.before.CapturedType(played.move));
                if (needsNoGuard && forcedAway && won < PieceValue(mover) &&
                    Attacks(played.after, reply->move.from, target) && !Attacks(reply->after, reply->move.to, target))
                    add("Deflection");
            }
            if (reply && next && reply->move.to == played.move.to)
            {
                // Lured to a square where the king is checked or a big piece falls.
                const PieceType lured = reply->before.At(reply->move.from).type;
                const bool falls = i + 4 < line.size() && line[i + 4].move.to == reply->move.to;
                if (Attacks(next->after, next->move.to, reply->move.to) &&
                    (lured == PieceType::King || ((lured == PieceType::Queen || lured == PieceType::Rook) && falls)))
                    add("Attraction");
            }
            if (previous && played.before.IsCapture(played.move) && previous->move.to != played.move.to && line[i - 1].move.to != played.move.to)
            {
                // The recapture could wait for something stronger.
                const SolutionMove& hit = i >= 3 ? line[i - 3] : opening;
                if (hit.move.to == played.move.to && hit.before.IsCapture(hit.move) && previous->before.FromUci(MoveToUci(played.move)))
                    add("In-between move");
            }

            if (played.move.promotion == PieceType::Queen)
                add("Promotion");
            else if (played.move.promotion != PieceType::None)
                add("Underpromotion");
            if (played.move.enPassant)
                add("En passant");
            if (played.move.castleKingSide || played.move.castleQueenSide)
                add("Castling");
            const std::vector<Square> reach = played.after.AttackedFrom(played.move.to);
            const bool threatens = std::any_of(reach.begin(), reach.end(), [&](Square square) {
                return played.after.At(square).type != PieceType::None && played.after.At(square).color != solver;
            });
            const int rank = solver == PieceColor::White ? 8 - played.move.to.row : played.move.to.row + 1;
            const bool pawnRuns = mover == PieceType::Pawn && rank >= 6;
            if (next && !threatens && !pawnRuns && checkers.empty() && !played.before.InCheck() && mover != PieceType::King &&
                !played.before.IsCapture(played.move) && played.move.promotion == PieceType::None)
                add("Quiet move");
        }

        const Move& first = line.front().move;
        const int prize = PieceValue(start.CapturedType(first));
        const bool evenTrade = setup.to == first.to && PieceValue(before.CapturedType(setup)) >= prize;
        const bool kept = line.size() < 3 || line[2].after.MaterialBalance() <= line[0].after.MaterialBalance();
        if (prize >= 3 && !evenTrade && kept && !start.IsAttacked(first.to, Other(solver)))
            add("Hanging piece");
        return themes;
    }

    std::vector<std::string> FindPositionalGains(const Position& before, const Position& after, PieceColor solver)
    {
        const PieceColor opponent = Other(solver);
        const std::string them = opponent == PieceColor::White ? "White" : "Black";
        const std::string us = solver == PieceColor::White ? "White" : "Black";
        const auto fileName = [](int col) { return std::string(1, static_cast<char>('a' + col)); };
        std::vector<std::string> gains;

        // Damage to the opponent's pawns.
        const Pawns theirsBefore = CollectPawns(before, opponent);
        const Pawns theirsAfter = CollectPawns(after, opponent);
        for (int file = 0; file < 8; ++file)
        {
            const size_t at = static_cast<size_t>(file);
            if (theirsAfter.onFile[at] > 1 && theirsAfter.onFile[at] > theirsBefore.onFile[at])
                gains.push_back("Leaves " + them + " with doubled " + fileName(file) + "-pawns.");
            else if (IsIsolated(theirsAfter, file) && !IsIsolated(theirsBefore, file))
                gains.push_back("Leaves " + them + " with an isolated " + fileName(file) + "-pawn.");
        }

        // Passed pawns the solver did not have before.
        const Pawns oursBefore = CollectPawns(before, solver);
        const Pawns oursAfter = CollectPawns(after, solver);
        const auto passedOnFile = [&](const Pawns& pawns, const Pawns& enemy, int file) {
            return std::any_of(pawns.squares.begin(), pawns.squares.end(), [&](Square pawn) {
                return pawn.col == file && IsPassed(pawn, solver, enemy);
            });
        };
        for (Square pawn : oursAfter.squares)
        {
            if (IsPassed(pawn, solver, theirsAfter) && !passedOnFile(oursBefore, theirsBefore, pawn.col))
                gains.push_back("Creates a passed pawn on " + SquareName(pawn) + ".");
        }

        // The king.
        const bool theyCouldCastle = opponent == PieceColor::White
            ? before.Castling().whiteKingSide || before.Castling().whiteQueenSide
            : before.Castling().blackKingSide || before.Castling().blackQueenSide;
        const bool theyCanCastle = opponent == PieceColor::White
            ? after.Castling().whiteKingSide || after.Castling().whiteQueenSide
            : after.Castling().blackKingSide || after.Castling().blackQueenSide;
        const Square theirKing = after.King(opponent);
        const bool queensOn = HasPiece(after, solver, PieceType::Queen);
        if (theyCouldCastle && !theyCanCastle && theirKing.col >= 3 && theirKing.col <= 5)
            gains.push_back("Keeps " + them + " from castling.");
        else if (queensOn && KingShelter(after, opponent) + 2 <= KingShelter(before, opponent))
            gains.push_back("Opens up " + them + "'s king.");

        // Pieces on good squares.
        const int forward = solver == PieceColor::White ? -1 : 1;
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                const Square square{ row, col };
                const Piece& piece = after.At(square);
                const bool arrived = piece.color == solver &&
                    (before.At(square).type != piece.type || before.At(square).color != solver);
                if (!arrived)
                    continue;
                const int rank = solver == PieceColor::White ? 8 - row : row + 1;
                if (piece.type == PieceType::Knight && rank >= 4 && rank <= 6 && col >= 1 && col <= 6)
                {
                    const auto ownPawn = [&](int c) {
                        const Square support{ row - forward, c };
                        return support.valid() && after.At(support).type == PieceType::Pawn && after.At(support).color == solver;
                    };
                    const bool chased = std::any_of(theirsAfter.squares.begin(), theirsAfter.squares.end(), [&](Square pawn) {
                        return std::abs(pawn.col - col) == 1 && (pawn.row - row) * forward > 0;
                    });
                    if ((ownPawn(col - 1) || ownPawn(col + 1)) && !chased)
                        gains.push_back("Gives the knight an outpost on " + SquareName(square) + ".");
                }
                if (piece.type == PieceType::Rook)
                {
                    const size_t file = static_cast<size_t>(col);
                    if (rank == 7)
                        gains.push_back("Brings a rook to the seventh rank.");
                    else if (oursAfter.onFile[file] == 0 && theirsAfter.onFile[file] == 0 && before.At(square).type != PieceType::Rook)
                        gains.push_back("Takes the open " + fileName(col) + "-file.");
                }
            }
        }

        if (HasPiece(after, solver, PieceType::Bishop, 2) && !HasPiece(after, opponent, PieceType::Bishop, 2) &&
            HasPiece(before, opponent, PieceType::Bishop, 2))
            gains.push_back("Keeps the bishop pair while " + them + " loses theirs.");
        if (!queensOn && HasPiece(before, solver, PieceType::Queen) && !HasPiece(after, opponent, PieceType::Queen))
            gains.push_back("Trades queens into a better endgame.");

        const int lead = Activity(after, solver) - Activity(after, opponent);
        const int leadBefore = Activity(before, solver) - Activity(before, opponent);
        if (lead >= leadBefore + 8 && lead > 0)
            gains.push_back("Makes " + us + "'s pieces much more active than " + them + "'s.");
        return gains;
    }
}
