// Human-like move selection and think-time modelling.

#include "app/ChessApp.h"

ChessApp::HumanEloSpec ChessApp::HumanSpecForElo(int elo)
{
    elo = ClampInt(elo, 600, 3600);

    // Fast selector spec:
    // - depth controls candidate quality
    // - MultiPV controls how many human alternatives exist
    // - allowedLoss/temperature still stay per Elo so every band has a distinct style
    if (elo >= 3200) return HumanEloSpec{ elo, 3, 18, 24, 5.5, 2, 30, 0.10, 55, 0.015 };
    if (elo >= 3000) return HumanEloSpec{ elo, 4, 16, 32, 7.0, 3, 40, 0.13, 70, 0.025 };
    if (elo >= 2800) return HumanEloSpec{ elo, 5, 16, 38, 8.5, 3, 48, 0.15, 82, 0.030 };
    if (elo >= 2600) return HumanEloSpec{ elo, 6, 14, 45, 10.0, 4, 55, 0.18, 95, 0.035 };
    if (elo >= 2400) return HumanEloSpec{ elo, 7, 14, 60, 14.0, 4, 70, 0.22, 120, 0.050 };
    if (elo >= 2200) return HumanEloSpec{ elo, 8, 12, 78, 19.0, 5, 90, 0.28, 150, 0.070 };
    if (elo >= 2000) return HumanEloSpec{ elo, 9, 12, 100, 26.0, 5, 115, 0.34, 185, 0.090 };
    if (elo >= 1800) return HumanEloSpec{ elo, 10, 10, 135, 36.0, 6, 150, 0.42, 230, 0.120 };
    if (elo >= 1600) return HumanEloSpec{ elo, 11, 10, 185, 52.0, 7, 205, 0.52, 310, 0.160 };
    if (elo >= 1400) return HumanEloSpec{ elo, 12, 8, 255, 74.0, 8, 280, 0.62, 430, 0.220 };
    if (elo >= 1200) return HumanEloSpec{ elo, 13, 8, 360, 105.0, 9, 390, 0.72, 590, 0.300 };
    if (elo >= 1000) return HumanEloSpec{ elo, 14, 6, 510, 150.0, 10, 550, 0.82, 820, 0.390 };
    return HumanEloSpec{ elo, 15, 6, 720, 215.0, 12, 770, 0.90, 1120, 0.500 };
}

int ChessApp::HumanMultiPvForElo(int elo)
{
    return HumanSpecForElo(elo).multiPv;
}

int ChessApp::HumanBaseDepthForElo(int elo)
{
    return HumanSpecForElo(elo).baseDepth;
}

int ChessApp::HumanDepthForElo(int elo, int offset)
{
    return ClampInt(HumanBaseDepthForElo(elo) + offset, 1, 64);
}

int ChessApp::FullmoveNumberFromFen(const std::string& fen)
{
    std::istringstream stream(fen);
    std::string field;
    int fullmove = 1;
    for (int i = 0; i < 5; ++i)
    {
        if (!(stream >> field))
            return fullmove;
    }
    if (stream >> fullmove)
        return std::max(1, fullmove);
    return 1;
}

bool ChessApp::HumanApplyUciMoveToBoard(Board& board, PieceColor mover, const std::string& uci) const
{
    if (uci.size() < 4)
        return false;

    const Square from = UciToSquare(uci, 0);
    const Square to = UciToSquare(uci, 2);
    if (!from.valid() || !to.valid())
        return false;

    Piece moving = board[from.row][from.col];
    if (moving.type == PieceType::None || moving.color != mover)
        return false;

    board[from.row][from.col] = Piece{};

    // Minimal board-only handling is enough here because candidates come from
    // engine-legal UCI moves.  This function is used for static human safety
    // checks, not for recording game state/castling rights.
    if (moving.type == PieceType::Pawn &&
        from.col != to.col &&
        board[to.row][to.col].type == PieceType::None &&
        InBounds(from.row, to.col))
    {
        board[from.row][to.col] = Piece{};
    }

    if (moving.type == PieceType::King && std::abs(to.col - from.col) == 2)
    {
        const int row = from.row;
        if (to.col == 6)
        {
            board[row][5] = board[row][7];
            board[row][7] = Piece{};
        }
        else if (to.col == 2)
        {
            board[row][3] = board[row][0];
            board[row][0] = Piece{};
        }
    }

    if (uci.size() >= 5)
    {
        const PieceType promotion = PromotionFromUciChar(uci[4]);
        if (promotion != PieceType::None)
            moving.type = promotion;
    }

    board[to.row][to.col] = moving;
    return true;
}

int ChessApp::HumanLineScoreForMover(const StockfishSearchLine& line, PieceColor mover)
{
    const int whiteScore = ScoreForComparison(line.hasMate, line.whiteMate, line.whiteScoreCp);
    return mover == PieceColor::White ? whiteScore : -whiteScore;
}

DWORD ChessApp::HumanRandomSeed()
{
    return GetTickCount() ^ (GetCurrentThreadId() * 2654435761u) ^ static_cast<DWORD>(std::chrono::high_resolution_clock::now().time_since_epoch().count());
}

double ChessApp::HumanMajorLineChanceForCount(int lineCount)
{
    lineCount = std::max(1, lineCount);
    if (lineCount <= 3)
        return 1.0 / static_cast<double>(lineCount);

    // 1-5 lines: median line gets 1/3.
    // 6-10 lines: median line gets 1/4.
    // 11-15 lines: median line gets 3/16, etc.
    const int reductions = std::max(0, (lineCount - 1) / 5);
    return (1.0 / 3.0) * std::pow(0.75, reductions);
}

void ChessApp::HumanShiftLineWeightsWhenLosing(std::vector<double>& weights, int bestMoverScoreCp)
{
    const int lineCount = static_cast<int>(weights.size());
    if (lineCount <= 1 || bestMoverScoreCp >= 0)
        return;

    const int losingCp = ClampInt(-bestMoverScoreCp, 0, 200);
    if (losingCp <= 0)
        return;

    // Losing pressure shifts up to 10 percentage points of the pie toward
    // the better half of the lines.  For 3 lines this boosts lines 1-2;
    // for 4 lines this boosts lines 1-2; for 5 lines this boosts lines 1-3.
    const double requestedShift = (static_cast<double>(losingCp) / 200.0) * 0.10;
    const int topCount = (lineCount + 1) / 2;
    const int bottomCount = lineCount - topCount;
    if (topCount <= 0 || bottomCount <= 0)
        return;

    double bottomMass = 0.0;
    for (int i = topCount; i < lineCount; ++i)
        bottomMass += std::max(0.0, weights[static_cast<size_t>(i)]);

    const double floorPerBottomLine = 0.0025;
    const double movableMass = std::max(0.0, bottomMass - floorPerBottomLine * bottomCount);
    const double actualShift = std::min(requestedShift, movableMass);
    if (actualShift <= 0.0)
        return;

    const double addEachTop = actualShift / static_cast<double>(topCount);
    for (int i = 0; i < topCount; ++i)
        weights[static_cast<size_t>(i)] += addEachTop;

    if (bottomMass > 0.0)
    {
        for (int i = topCount; i < lineCount; ++i)
        {
            const size_t idx = static_cast<size_t>(i);
            const double share = std::max(0.0, weights[idx]) / bottomMass;
            weights[idx] = std::max(floorPerBottomLine, weights[idx] - actualShift * share);
        }
    }

    double total = 0.0;
    for (double w : weights)
        total += std::max(0.0, w);

    if (total > 0.0)
    {
        for (double& w : weights)
            w = std::max(0.0, w) / total;
    }
}

const char* ChessApp::HumanDelayBucketName(HumanDelayBucket bucket)
{
    switch (bucket)
    {
    case HumanDelayBucket::Obvious: return "B obvious";
    case HumanDelayBucket::Routine: return "C routine";
    case HumanDelayBucket::Trade: return "D trade";
    case HumanDelayBucket::Tactical: return "D tactical";
    case HumanDelayBucket::Critical: return "E critical";
    default: return "C routine";
    }
}

int ChessApp::HumanDelayBucketIndex(HumanDelayBucket bucket)
{
    switch (bucket)
    {
    case HumanDelayBucket::Obvious: return 0;
    case HumanDelayBucket::Routine: return 1;
    case HumanDelayBucket::Trade: return 2;
    case HumanDelayBucket::Tactical: return 3;
    case HumanDelayBucket::Critical: return 4;
    default: return 1;
    }
}

double ChessApp::HumanDelayEloMultiplier(int elo, HumanDelayBucket bucket)
{
    elo = ClampInt(elo, 600, 3600);

    switch (bucket)
    {
    case HumanDelayBucket::Obvious:
        if (elo >= 3200) return 0.45;
        if (elo >= 2800) return 0.55;
        if (elo >= 2200) return 0.70;
        if (elo >= 1600) return 0.90;
        return 1.10;

    case HumanDelayBucket::Routine:
        if (elo >= 3200) return 0.65;
        if (elo >= 2800) return 0.75;
        if (elo >= 2200) return 0.95;
        if (elo >= 1600) return 1.15;
        return 1.30;

    case HumanDelayBucket::Trade:
        if (elo >= 3200) return 0.70;
        if (elo >= 2800) return 0.85;
        if (elo >= 2200) return 1.05;
        if (elo >= 1600) return 1.25;
        return 1.45;

    case HumanDelayBucket::Tactical:
        if (elo >= 3200) return 0.90;
        if (elo >= 2800) return 1.00;
        if (elo >= 2200) return 1.20;
        if (elo >= 1600) return 1.45;
        return 1.70;

    case HumanDelayBucket::Critical:
        if (elo >= 3200) return 1.10;
        if (elo >= 2800) return 1.20;
        if (elo >= 2200) return 1.40;
        if (elo >= 1600) return 1.70;
        return 2.00;

    default:
        return 1.0;
    }
}

double ChessApp::HumanDelaySkew(std::mt19937& rng)
{
    std::uniform_real_distribution<double> rollDist(0.0, 1.0);
    const double roll = rollDist(rng);

    if (roll < 0.70)
    {
        std::uniform_real_distribution<double> d(0.75, 1.25);
        return d(rng);
    }
    if (roll < 0.90)
    {
        std::uniform_real_distribution<double> d(1.25, 2.20);
        return d(rng);
    }
    if (roll < 0.98)
    {
        std::uniform_real_distribution<double> d(2.20, 4.00);
        return d(rng);
    }

    std::uniform_real_distribution<double> d(0.25, 0.60);
    return d(rng);
}

bool ChessApp::HumanBestMoveIsObviousCapture(const Board& board, PieceColor turn, const std::string& uci) const
{
    if (uci.size() < 4)
        return false;

    const Square from = UciToSquare(uci, 0);
    const Square to = UciToSquare(uci, 2);
    if (!from.valid() || !to.valid())
        return false;

    const Piece moving = board[from.row][from.col];
    const Piece target = board[to.row][to.col];
    if (moving.type == PieceType::None ||
        moving.color != turn ||
        target.type == PieceType::None ||
        target.color == turn ||
        target.type == PieceType::King)
    {
        return false;
    }

    const int movingValue = PieceValue(moving.type);
    const int targetValue = PieceValue(target.type);
    if (targetValue >= movingValue - 80)
        return true;
    if (targetValue >= PieceValue(PieceType::Rook))
        return true;
    if (moving.type == PieceType::Pawn && targetValue >= PieceValue(PieceType::Knight))
        return true;
    return false;
}

bool ChessApp::HumanUciCapturesPiece(const Board& board, Square enPassant, PieceColor turn, const std::string& uci, int* capturedValue) const
{
    if (capturedValue)
        *capturedValue = 0;
    if (uci.size() < 4)
        return false;

    const Square from = UciToSquare(uci, 0);
    const Square to = UciToSquare(uci, 2);
    if (!from.valid() || !to.valid())
        return false;

    const Piece moving = board[from.row][from.col];
    if (moving.type == PieceType::None || moving.color != turn)
        return false;

    Piece captured = board[to.row][to.col];
    if (moving.type == PieceType::Pawn && to == enPassant && from.col != to.col && captured.type == PieceType::None)
        captured = board[from.row][to.col];

    if (captured.type == PieceType::None || captured.color == turn)
        return false;

    if (capturedValue)
        *capturedValue = PieceValue(captured.type);
    return true;
}

int ChessApp::HumanPseudoCaptureCount(const Board& board, PieceColor turn) const
{
    if (turn == PieceColor::None)
        return 0;

    int count = 0;
    const PieceColor opponent = Opponent(turn);
    for (int fromRow = 0; fromRow < 8; ++fromRow)
    {
        for (int fromCol = 0; fromCol < 8; ++fromCol)
        {
            const Piece moving = board[fromRow][fromCol];
            if (moving.type == PieceType::None || moving.color != turn)
                continue;

            const Square from{ fromRow, fromCol };
            for (int toRow = 0; toRow < 8; ++toRow)
            {
                for (int toCol = 0; toCol < 8; ++toCol)
                {
                    const Piece target = board[toRow][toCol];
                    if (target.type == PieceType::None || target.color != opponent || target.type == PieceType::King)
                        continue;

                    if (ChesskitPieceAttacksSquare(board, from, Square{ toRow, toCol }))
                        ++count;
                }
            }
        }
    }

    return count;
}

bool ChessApp::HumanMoveGivesCheckCheap(const Board& board, PieceColor turn, const std::string& uci) const
{
    Board after = board;
    if (!HumanApplyUciMoveToBoard(after, turn, uci))
        return false;

    return IsKingInCheck(after, Opponent(turn));
}

bool ChessApp::HumanMoveEscapesPieceDanger(const Board& board, PieceColor turn, const std::string& uci) const
{
    if (uci.size() < 4 || turn == PieceColor::None)
        return false;

    const Square from = UciToSquare(uci, 0);
    const Square to = UciToSquare(uci, 2);
    if (!from.valid() || !to.valid())
        return false;

    const Piece moving = board[from.row][from.col];
    if (moving.type == PieceType::None || moving.color != turn)
        return false;

    const PieceColor opponent = Opponent(turn);
    if (!IsSquareAttacked(board, from, opponent))
        return false;

    Board after = board;
    if (!HumanApplyUciMoveToBoard(after, turn, uci))
        return false;

    return !IsSquareAttacked(after, to, opponent);
}

int ChessApp::HumanLowestAttackerValueToSquare(const Board& board, Square square, PieceColor byColor) const
{
    if (!square.valid() || byColor == PieceColor::None)
        return 0;

    int best = 0;
    const auto consider = [&](int row, int col, PieceType requiredA, PieceType requiredB = PieceType::None)
        {
            if (!InBounds(row, col))
                return;
            const Piece& piece = board[row][col];
            if (piece.color != byColor)
                return;
            if (piece.type == requiredA || (requiredB != PieceType::None && piece.type == requiredB))
            {
                const int value = PieceValue(piece.type);
                if (value > 0 && (best == 0 || value < best))
                    best = value;
            }
        };

    const int pawnDir = byColor == PieceColor::White ? -1 : 1;
    const int pawnSourceRow = square.row - pawnDir;
    consider(pawnSourceRow, square.col - 1, PieceType::Pawn);
    consider(pawnSourceRow, square.col + 1, PieceType::Pawn);

    static const int knightOffsets[8][2] = {
        { -2, -1 }, { -2, 1 }, { -1, -2 }, { -1, 2 },
        { 1, -2 }, { 1, 2 }, { 2, -1 }, { 2, 1 }
    };
    for (const auto& offset : knightOffsets)
        consider(square.row + offset[0], square.col + offset[1], PieceType::Knight);

    const auto scanSlider = [&](const int directions[][2], int count, PieceType sliderA, PieceType sliderB)
        {
            for (int i = 0; i < count; ++i)
            {
                int row = square.row + directions[i][0];
                int col = square.col + directions[i][1];
                while (InBounds(row, col))
                {
                    const Piece& piece = board[row][col];
                    if (piece.type != PieceType::None)
                    {
                        if (piece.color == byColor && (piece.type == sliderA || piece.type == sliderB))
                        {
                            const int value = PieceValue(piece.type);
                            if (value > 0 && (best == 0 || value < best))
                                best = value;
                        }
                        break;
                    }
                    row += directions[i][0];
                    col += directions[i][1];
                }
            }
        };

    scanSlider(bishopDirections_, 4, PieceType::Bishop, PieceType::Queen);
    scanSlider(rookDirections_, 4, PieceType::Rook, PieceType::Queen);

    for (int dr = -1; dr <= 1; ++dr)
    {
        for (int dc = -1; dc <= 1; ++dc)
        {
            if (dr == 0 && dc == 0)
                continue;
            if (!InBounds(square.row + dr, square.col + dc))
                continue;
            const Piece& piece = board[square.row + dr][square.col + dc];
            if (piece.type == PieceType::King && piece.color == byColor && best == 0)
                best = 10000;
        }
    }

    return best;
}

bool ChessApp::HumanPieceLooksLooseOrHanging(const Board& board, Square square, PieceColor owner) const
{
    if (!square.valid() || owner == PieceColor::None)
        return false;

    const Piece& piece = board[square.row][square.col];
    if (piece.type == PieceType::None || piece.color != owner || piece.type == PieceType::King)
        return false;

    const int value = PieceValue(piece.type);
    if (value < PieceValue(PieceType::Knight))
        return false; // Do not force main line just to save or win ordinary pawns.

    const int lowestEnemyAttacker = HumanLowestAttackerValueToSquare(board, square, Opponent(owner));
    if (lowestEnemyAttacker <= 0)
        return false;

    const int lowestOwnDefender = HumanLowestAttackerValueToSquare(board, square, owner);
    if (lowestOwnDefender <= 0)
        return true;

    // Even if defended, a high-value piece attacked by a much cheaper piece is
    // practically loose because a human should usually address it.
    return lowestEnemyAttacker + 80 < value;
}

bool ChessApp::HumanMainLineTakesHangingPiece(const Board& board, PieceColor turn, const std::string& uci) const
{
    if (uci.size() < 4)
        return false;

    const Square from = UciToSquare(uci, 0);
    const Square to = UciToSquare(uci, 2);
    if (!from.valid() || !to.valid())
        return false;

    const Piece moving = board[from.row][from.col];
    const Piece target = board[to.row][to.col];
    if (moving.type == PieceType::None ||
        moving.color != turn ||
        target.type == PieceType::None ||
        target.color == turn ||
        target.type == PieceType::King)
    {
        return false;
    }

    const int targetValue = PieceValue(target.type);
    if (targetValue < PieceValue(PieceType::Knight))
        return false;

    const int lowestDefender = HumanLowestAttackerValueToSquare(board, to, target.color);
    if (lowestDefender <= 0)
        return true;

    const int movingValue = PieceValue(moving.type);
    return movingValue <= targetValue && lowestDefender > movingValue + 80;
}

bool ChessApp::HumanMainLinePreventsOwnPieceLoss(const Board& board, PieceColor turn, const std::string& uci) const
{
    if (uci.size() < 4)
        return false;

    const Square from = UciToSquare(uci, 0);
    const Square to = UciToSquare(uci, 2);
    if (!from.valid() || !to.valid())
        return false;

    struct LoosePiece
    {
        Square square{};
        PieceType type = PieceType::None;
        int value = 0;
    };

    std::vector<LoosePiece> loosePieces;
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Piece& piece = board[row][col];
            if (piece.color != turn || piece.type == PieceType::None || piece.type == PieceType::King)
                continue;

            const Square square{ row, col };
            if (HumanPieceLooksLooseOrHanging(board, square, turn))
                loosePieces.push_back(LoosePiece{ square, piece.type, PieceValue(piece.type) });
        }
    }

    if (loosePieces.empty())
        return false;

    Board after = board;
    if (!HumanApplyUciMoveToBoard(after, turn, uci))
        return false;

    for (const LoosePiece& loose : loosePieces)
    {
        if (loose.square == from)
        {
            const Piece& movedPiece = after[to.row][to.col];
            if (movedPiece.color == turn &&
                movedPiece.type == loose.type &&
                !HumanPieceLooksLooseOrHanging(after, to, turn))
            {
                return true;
            }
            continue;
        }

        const Piece& sameSquarePiece = after[loose.square.row][loose.square.col];
        if (sameSquarePiece.color == turn &&
            sameSquarePiece.type == loose.type &&
            !HumanPieceLooksLooseOrHanging(after, loose.square, turn))
        {
            return true;
        }
    }

    return false;
}

int ChessApp::HumanBoardPieceCount(const Board& board)
{
    int count = 0;
    for (const auto& row : board)
    {
        for (const Piece& piece : row)
        {
            if (piece.type != PieceType::None && piece.color != PieceColor::None)
                ++count;
        }
    }
    return count;
}

int ChessApp::HumanMateForceLimitForElo(int elo)
{
    elo = ClampInt(elo, 600, 3600);

    // Lower ratings can miss longer mating nets, but should still take immediate mates.
    // 3200+ treats any mate score as decisive and always follows the main line.
    if (elo >= 3200) return 1000000; // Any mate found.
    if (elo >= 3000) return 20;
    if (elo >= 2800) return 14;
    if (elo >= 2600) return 10;
    if (elo >= 2400) return 8;
    if (elo >= 2200) return 6;
    if (elo >= 2000) return 5;
    if (elo >= 1800) return 4;
    if (elo >= 1600) return 3;
    if (elo >= 1200) return 2;
    return 1;
}

bool ChessApp::HumanMainLineMateWithinEloLimit(const StockfishSearchLine& line, int elo)
{
    if (!line.hasMate)
        return false;

    const int limit = HumanMateForceLimitForElo(elo);
    if (limit >= 1000000)
        return true;

    return std::abs(line.whiteMate) <= limit;
}

StockfishSearchResult ChessApp::ApplyHumanMoveSelection(const std::string& fen, StockfishSearchResult result, int humanElo, bool selectHumanMove, bool humanTime, const EngineSettings& settings) const
{
    result.humanTargetElo = ClampInt(humanElo, 600, 3600);
    const HumanEloSpec spec = HumanSpecForElo(result.humanTargetElo);
    // Report the number of lines actually available. Play searches never ask
    // the engine for more than one PV, even when the Elo profile historically
    // allowed a wider human-choice candidate set.
    result.humanMultiPv = std::max(1, std::min(spec.multiPv, static_cast<int>(result.lines.size())));
    result.engineRawBestMove = result.bestMove;

    Board parsed{};
    PieceColor turn = PieceColor::White;
    Square ep{};
    if (result.lines.empty() || !ChesskitParseFenBoard(fen, parsed, turn, ep))
        return result;

    struct HumanCandidate
    {
        std::string move;
        int multipv = 1;
        int moverScore = 0;
        int lossCp = 0;
    };

    std::vector<HumanCandidate> candidates;
    candidates.reserve(result.lines.size());
    int bestMoverScore = std::numeric_limits<int>::min();

    for (const StockfishSearchLine& line : result.lines)
    {
        std::string move = FirstMoveFromPv(line.pv);
        if (move.empty() && line.multipv == 1)
            move = result.bestMove;
        if (move.empty())
            continue;

        bool duplicate = false;
        for (const HumanCandidate& existing : candidates)
        {
            if (existing.move == move)
            {
                duplicate = true;
                break;
            }
        }
        if (duplicate)
            continue;

        const int moverScore = HumanLineScoreForMover(line, turn);
        bestMoverScore = std::max(bestMoverScore, moverScore);
        candidates.push_back(HumanCandidate{ move, line.multipv, moverScore, 0 });
    }

    if (candidates.empty() || bestMoverScore == std::numeric_limits<int>::min())
        return result;

    std::sort(candidates.begin(), candidates.end(), [](const HumanCandidate& a, const HumanCandidate& b) {
        return a.multipv < b.multipv;
        });

    for (HumanCandidate& c : candidates)
        c.lossCp = std::max(0, bestMoverScore - c.moverScore);

    std::string mainLineMove = result.bestMove;
    if (!result.lines.empty())
    {
        std::string pvMove = FirstMoveFromPv(result.lines.front().pv);
        if (!pvMove.empty())
            mainLineMove = pvMove;
    }

    bool forceMainLineMate = false;
    std::string forcedMainLineMove;
    if (!result.lines.empty() && HumanMainLineMateWithinEloLimit(result.lines.front(), result.humanTargetElo))
    {
        forcedMainLineMove = mainLineMove;
        forceMainLineMate = !forcedMainLineMove.empty();
    }

    if (selectHumanMove && forceMainLineMate)
    {
        result.bestMove = forcedMainLineMove;
        result.humanMoveSelected = true;
    }
    else if (selectHumanMove && HumanBestMoveIsObviousCapture(parsed, turn, mainLineMove))
    {
        result.bestMove = mainLineMove;
        result.humanMoveSelected = true;
    }
    else if (selectHumanMove && HumanMainLineTakesHangingPiece(parsed, turn, mainLineMove))
    {
        result.bestMove = mainLineMove;
        result.humanMoveSelected = true;
    }
    else if (selectHumanMove && HumanMainLinePreventsOwnPieceLoss(parsed, turn, mainLineMove))
    {
        result.bestMove = mainLineMove;
        result.humanMoveSelected = true;
    }
    else if (selectHumanMove)
    {
        std::vector<HumanCandidate> usable;
        usable.reserve(candidates.size());
        const int maxLines = result.humanMultiPv;
        for (const HumanCandidate& c : candidates)
        {
            if (static_cast<int>(usable.size()) >= maxLines)
                break;
            if (c.lossCp <= spec.allowedLossCp || usable.empty())
                usable.push_back(c);
        }

        if (usable.empty())
        {
            result.bestMove = candidates.front().move;
        }
        else if (usable.size() == 1)
        {
            result.bestMove = usable.front().move;
        }
        else
        {
            const int lineCount = static_cast<int>(usable.size());
            std::vector<double> weights(static_cast<size_t>(lineCount), 0.0);

            if (lineCount <= 3)
            {
                for (double& w : weights)
                    w = 1.0 / static_cast<double>(lineCount);
            }
            else
            {
                const double majorLineChance = std::min(0.90, std::max(0.01, HumanMajorLineChanceForCount(lineCount)));
                const double splitter = (1.0 - majorLineChance) / static_cast<double>(lineCount - 1);
                const int medianIndex = (lineCount - 1) / 2; // 4 lines -> line 2, 5 lines -> line 3.

                for (double& w : weights)
                    w = splitter;
                weights[static_cast<size_t>(medianIndex)] = majorLineChance;
            }

            HumanShiftLineWeightsWhenLosing(weights, bestMoverScore);

            std::mt19937 rng(HumanRandomSeed() ^ 0xA341316Cu);
            std::uniform_real_distribution<double> dist(0.0, 1.0);
            double pick = dist(rng);
            int chosenIndex = lineCount - 1;
            for (int i = 0; i < lineCount; ++i)
            {
                pick -= weights[static_cast<size_t>(i)];
                if (pick <= 0.0)
                {
                    chosenIndex = i;
                    break;
                }
            }

            result.bestMove = usable[static_cast<size_t>(chosenIndex)].move;
        }

        result.humanMoveSelected = true;
    }

    if (humanTime)
    {
        int closeMoveCount = 0;
        int decentMoveCount = 0;
        int lineSpreadCp = 0;
        for (const HumanCandidate& c : candidates)
        {
            if (c.lossCp <= 60)
                ++closeMoveCount;
            if (c.lossCp <= 160)
                ++decentMoveCount;
            lineSpreadCp = std::max(lineSpreadCp, c.lossCp);
        }

        const int fullmove = FullmoveNumberFromFen(fen);
        const bool openingish = fullmove <= 8;
        const bool humanClockActive = settings.humanClockEnabled || settings.clockEnabled;
        const int preservedWhiteTimeMs = settings.humanClockEnabled ? settings.humanWhiteTimeMs : settings.whiteTimeMs;
        const int preservedBlackTimeMs = settings.humanClockEnabled ? settings.humanBlackTimeMs : settings.blackTimeMs;
        const int remainingMs = turn == PieceColor::White ? preservedWhiteTimeMs : preservedBlackTimeMs;
        const int opponentRemainingMs = turn == PieceColor::White ? preservedBlackTimeMs : preservedWhiteTimeMs;

        int chosenCapturedValue = 0;
        const bool chosenCaptures = HumanUciCapturesPiece(parsed, ep, turn, result.bestMove, &chosenCapturedValue);
        const bool chosenGivesCheck = HumanMoveGivesCheckCheap(parsed, turn, result.bestMove);
        const bool sideInCheck = IsKingInCheck(parsed, turn);
        const bool firstConfiguredPgnHalfMoves = settings.humanTimeOpeningHalfMoveLimit > 0 &&
            history_.size() < static_cast<size_t>(settings.humanTimeOpeningHalfMoveLimit);
        const bool escapesPieceDanger = HumanMoveEscapesPieceDanger(parsed, turn, result.bestMove);
        const bool ownClockUnderMin = humanClockActive && settings.humanTimeOwnClockSkipMs > 0 &&
            remainingMs > 0 && remainingMs < settings.humanTimeOwnClockSkipMs;
        const bool opponentClockUnderMin = humanClockActive && settings.humanTimeOpponentClockSkipMs > 0 &&
            opponentRemainingMs > 0 && opponentRemainingMs < settings.humanTimeOpponentClockSkipMs;
        const int totalPiecesOnBoard = HumanBoardPieceCount(parsed);
        const bool lowPieceCount = settings.humanTimePieceCountSkipThreshold > 0 &&
            totalPiecesOnBoard < settings.humanTimePieceCountSkipThreshold;
        const bool skipLowPieceCount = settings.humanTimeSkipChecks[kHtSkipLowPieceCount] && lowPieceCount;
        const bool skipSideInCheck = settings.humanTimeSkipChecks[kHtSkipInCheck] && sideInCheck;
        const bool skipOpeningPgn = settings.humanTimeSkipChecks[kHtSkipOpeningPgn] && firstConfiguredPgnHalfMoves;
        const bool skipChosenCaptures = settings.humanTimeSkipChecks[kHtSkipCapture] && chosenCaptures;
        const bool skipSafetyMove = settings.humanTimeSkipChecks[kHtSkipSafety] && escapesPieceDanger;
        const bool skipOwnClock = settings.humanTimeSkipChecks[kHtSkipOwnClock] && ownClockUnderMin;
        const bool skipOpponentClock = settings.humanTimeSkipChecks[kHtSkipOpponentClock] && opponentClockUnderMin;
        if (skipLowPieceCount || skipSideInCheck || skipOpeningPgn || skipChosenCaptures || skipSafetyMove || skipOwnClock || skipOpponentClock)
        {
            result.humanDelayTargetMs = 0;
            result.humanDelayMs = 0;
            if (skipLowPieceCount)
                result.humanDelayBucket = "HT skipped piece count <" + std::to_string(settings.humanTimePieceCountSkipThreshold);
            else if (skipSideInCheck)
                result.humanDelayBucket = "HT skipped check";
            else if (skipOpeningPgn)
                result.humanDelayBucket = "HT skipped opening PGN";
            else if (skipChosenCaptures)
                result.humanDelayBucket = "HT skipped capture";
            else if (skipSafetyMove)
                result.humanDelayBucket = "HT skipped safety";
            else if (skipOwnClock)
                result.humanDelayBucket = "HT skipped own clock";
            else
                result.humanDelayBucket = "HT skipped opponent clock";
            return result;
        }

        const int captureOptions = HumanPseudoCaptureCount(parsed, turn);
        const bool losing = bestMoverScore < -100;
        const bool badlyLosing = bestMoverScore < -300;

        const bool mainLineForcedOrObvious =
            forceMainLineMate ||
            HumanBestMoveIsObviousCapture(parsed, turn, mainLineMove) ||
            HumanMainLineTakesHangingPiece(parsed, turn, mainLineMove) ||
            HumanMainLinePreventsOwnPieceLoss(parsed, turn, mainLineMove);

        HumanDelayBucket bucket = HumanDelayBucket::Routine;
        const bool openingForcesRealThink = chosenGivesCheck || chosenCaptures || mainLineForcedOrObvious || (!result.lines.empty() && result.lines.front().hasMate);

        if (openingish && !openingForcesRealThink)
        {
            // Early opening positions should not randomly become 5-20 second
            // thinks just because MultiPV spread/capture noise looks tactical.
            bucket = HumanDelayBucket::Routine;
        }
        else if (mainLineForcedOrObvious || closeMoveCount <= 1)
        {
            bucket = HumanDelayBucket::Obvious;
        }
        else if (badlyLosing ||
            lineSpreadCp >= 420 ||
            (!result.lines.empty() && result.lines.front().hasMate) ||
            (closeMoveCount >= 4 && decentMoveCount >= 7))
        {
            bucket = HumanDelayBucket::Critical;
        }
        else if (chosenGivesCheck ||
            captureOptions >= 4 ||
            closeMoveCount >= 3 ||
            lineSpreadCp >= 220 ||
            (losing && decentMoveCount >= 4))
        {
            bucket = HumanDelayBucket::Tactical;
        }
        else if (chosenCaptures || captureOptions > 0)
        {
            bucket = HumanDelayBucket::Trade;
        }

        double complexity = 1.0;
        complexity += std::min(5, closeMoveCount) * 0.10;
        complexity += std::min(8, decentMoveCount) * 0.045;
        complexity += std::min(6, captureOptions) * 0.055;
        complexity += std::min(500, lineSpreadCp) / 900.0;
        if (chosenCaptures)
            complexity += chosenCapturedValue >= PieceValue(PieceType::Rook) ? 0.20 : 0.10;
        if (chosenGivesCheck)
            complexity += 0.20;
        if (losing)
            complexity += badlyLosing ? 0.35 : 0.15;
        if (openingish && bucket == HumanDelayBucket::Routine)
            complexity *= 0.72;
        complexity = std::max(0.35, std::min(1.55, complexity));

        std::mt19937 rng(HumanRandomSeed() ^ 0xB5297A4Du);
        auto sampleRange = [&](double low, double high) -> double {
            std::uniform_real_distribution<double> d(low, high);
            return d(rng);
            };

        double baseDelayMs = 900.0;
        switch (bucket)
        {
        case HumanDelayBucket::Obvious:
            if (settings.instantReply)
                baseDelayMs = sampleRange(40.0, 180.0);
            else
                baseDelayMs = sampleRange(90.0, 420.0);
            break;
        case HumanDelayBucket::Routine:
            baseDelayMs = sampleRange(220.0, 850.0);
            break;
        case HumanDelayBucket::Trade:
            baseDelayMs = sampleRange(300.0, 1100.0);
            break;
        case HumanDelayBucket::Tactical:
            baseDelayMs = sampleRange(550.0, 1900.0);
            break;
        case HumanDelayBucket::Critical:
            baseDelayMs = sampleRange(900.0, 3600.0);
            break;
        }

        const double eloMultiplier = HumanDelayEloMultiplier(result.humanTargetElo, bucket);
        const double skew = bucket == HumanDelayBucket::Obvious ? sampleRange(0.75, 1.25) : HumanDelaySkew(rng);
        const int bucketIndex = HumanDelayBucketIndex(bucket);
        double bucketMultiplier = 1.0;
        if (bucketIndex >= 0 && bucketIndex < kHumanTimeBucketMultiplierCount)
        {
            const size_t multiplierIndex = static_cast<size_t>(bucketIndex);
            const double minMultiplier = std::max(0.0, std::min(10.0, settings.humanTimeBucketMultipliers[multiplierIndex]));
            const double maxMultiplier = std::max(0.0, std::min(10.0, settings.humanTimeBucketMultiplierMaxes[multiplierIndex]));
            bucketMultiplier = minMultiplier;

            if (maxMultiplier > 0.0 && std::fabs(maxMultiplier - minMultiplier) > 0.0001)
            {
                const double low = std::min(minMultiplier, maxMultiplier);
                const double high = std::max(minMultiplier, maxMultiplier);
                bucketMultiplier = sampleRange(low, high);
            }
        }
        int delay = static_cast<int>(baseDelayMs * complexity * eloMultiplier * skew * bucketMultiplier);

        if (openingish)
        {
            if (bucket == HumanDelayBucket::Obvious)
                delay = std::min(delay, settings.instantReply ? 220 : 420);
            else if (bucket == HumanDelayBucket::Trade)
                delay = std::min(delay, 550);
            else if (bucket == HumanDelayBucket::Tactical)
                delay = std::min(delay, 800);
            else if (bucket == HumanDelayBucket::Critical)
                delay = std::min(delay, 1200);
            else
                delay = std::min(delay, 650);
        }
        else if (bucket == HumanDelayBucket::Obvious)
        {
            delay = std::min(delay, settings.instantReply ? 360 : 700);
        }

        delay = static_cast<int>(delay * 0.85);

        bool clockScaledDelay = false;
        if (humanClockActive && remainingMs > 0 && remainingMs < 30000)
        {
            // If own clock is below 30s but above the configured skip threshold, scale HT by:
            // remaining_seconds / 45.
            // Below the configured threshold is handled above by skipping HT entirely.
            const double scale = std::max(0.0, static_cast<double>(remainingMs) / 45000.0);
            delay = static_cast<int>(delay * scale);
            clockScaledDelay = true;
        }

        delay = clockScaledDelay ? ClampInt(delay, 0, 4500) : ClampInt(delay, 20, 4500);
        result.humanDelayTargetMs = delay;
        result.humanDelayMs = delay;
        result.humanDelayBucket = HumanDelayBucketName(bucket);
        if (clockScaledDelay)
            result.humanDelayBucket += " clock scaled";
    }

    return result;
}

StockfishSearchResult ChessApp::SearchBestMoveWithPolicy(StockfishEngine* searchEngine, const std::string& fen, EngineSettings settings, int multiPv)
{
    StockfishSearchResult finalResult;
    const bool randomizeMoveMode = settings.randomizeLines && settings.randomizeLineCount > 1;
    const bool humanMoveMode = settings.humanMove && !randomizeMoveMode;
    const bool humanInfoMode = settings.humanMove || settings.humanTime;
    if (humanMoveMode)
        settings.maximumStrength = true;
    if (humanInfoMode)
    {
        // Preserve the real game clock for HT delay rules before disabling
        // clock-managed engine search for stable human-style fixed-depth input.
        settings.humanClockEnabled = settings.clockEnabled;
        settings.humanWhiteTimeMs = settings.whiteTimeMs;
        settings.humanBlackTimeMs = settings.blackTimeMs;

        if (!randomizeMoveMode)
            multiPv = std::max(multiPv, HumanMultiPvForElo(settings.humanElo));
        settings.depth = HumanDepthForElo(settings.humanElo, settings.humanDepthOffset);
        settings.clockEnabled = false; // Human mode uses Elo-driven fixed depth for stable human-style input.
    }
    if (randomizeMoveMode)
        multiPv = std::max(multiPv, ClampInt(settings.randomizeLineCount, 1, 256));
    multiPv = ClampInt(multiPv, 1, 256);

    const int timeoutMs = settings.timeoutMs <= 0 ? 0 : std::max(1000, settings.timeoutMs);
    const bool allowRetry = settings.maximumStrength && settings.retryLowerDepth && !settings.clockEnabled;

    int depth = PositiveSearchDepth(settings.depth);
    int attempts = 0;

    for (;;)
    {
        ++attempts;
        StockfishSearchResult result = searchEngine->GetBestMove(
            fen,
            settings.maximumStrength,
            settings.elo,
            depth,
            multiPv,
            timeoutMs,
            settings.threads,
            settings.clockEnabled,
            settings.whiteTimeMs,
            settings.blackTimeMs,
            settings.whiteIncrementMs,
            settings.blackIncrementMs,
            settings.eloOptionName,
            settings.sendForceJumpOption,
            settings.forceJump,
            settings.sendMajorityOption,
            settings.majority
        );
        result.retryAttempts = attempts - 1;

        if (randomizeMoveMode && !result.timedOut && !result.engineError && !result.abandoned)
        {
            std::vector<std::pair<int, std::string>> randomMoves;
            randomMoves.reserve(result.lines.size());
            const int lineLimit = ClampInt(settings.randomizeLineCount, 1, 256);
            for (const StockfishSearchLine& line : result.lines)
            {
                if (line.multipv > lineLimit)
                    continue;
                std::string move = FirstMoveFromPv(line.pv);
                if (move.empty() && line.multipv == 1)
                    move = result.bestMove;
                if (move.empty())
                    continue;

                bool duplicate = false;
                for (const auto& existing : randomMoves)
                {
                    if (existing.second == move)
                    {
                        duplicate = true;
                        break;
                    }
                }
                if (!duplicate)
                    randomMoves.push_back({ line.multipv, move });
            }

            if (!randomMoves.empty())
            {
                std::mt19937 rng(HumanRandomSeed() ^ 0xC64A9B35u);
                std::uniform_int_distribution<int> dist(0, static_cast<int>(randomMoves.size()) - 1);
                const auto& selected = randomMoves[static_cast<size_t>(dist(rng))];
                result.bestMove = selected.second;
                result.randomizeMoveSelected = true;
                result.randomizeChosenLine = selected.first;
            }
        }

        if (humanInfoMode && !result.timedOut && !result.engineError && !result.abandoned)
            result = ApplyHumanMoveSelection(fen, result, settings.humanElo, settings.humanMove && !randomizeMoveMode, settings.humanTime, settings);
        finalResult = result;

        if (!result.timedOut || !allowRetry || depth <= 1)
            return finalResult;

        const int nextDepth = std::max(1, depth - 2);
        AddDebugLogLine("!! Engine timed out at depth " + std::to_string(depth) +
            "; retrying move search at depth " + std::to_string(nextDepth));
        depth = nextDepth;
    }
}

StockfishAnalysisResult ChessApp::AnalyzePositionWithPolicy(StockfishEngine* analysisEngine, const std::string& fen, EngineSettings settings, int multiPv, bool ignoreRetry)
{
    StockfishAnalysisResult finalResult;
    const int timeoutMs = settings.timeoutMs <= 0 ? 0 : std::max(1000, settings.timeoutMs);
    const bool allowRetry = settings.maximumStrength && settings.retryLowerDepth && !ignoreRetry;

    int depth = PositiveSearchDepth(settings.depth);
    int attempts = 0;

    for (;;)
    {
        ++attempts;
        settings.depth = depth;
        StockfishAnalysisResult result = analysisEngine->AnalyzePosition(fen, settings, multiPv, timeoutMs);
        result.retryAttempts = attempts - 1;
        finalResult = result;

        if (!result.timedOut || !allowRetry || depth <= 1)
            return finalResult;

        const int nextDepth = std::max(1, depth - 2);
        AddDebugLogLine("!! Analysis timed out at depth " + std::to_string(depth) +
            "; retrying analysis at depth " + std::to_string(nextDepth));
        depth = nextDepth;
    }
}
