// Lightweight FEN board model used for brilliant/sacrifice detection.

#include "app/ChessApp.h"

int ChessApp::ChesskitPieceUnitValue(PieceType type)
{
    switch (type)
    {
    case PieceType::Pawn: return 1;
    case PieceType::Knight: return 3;
    case PieceType::Bishop: return 3;
    case PieceType::Rook: return 5;
    case PieceType::Queen: return 9;
    default: return 0;
    }
}

PieceType ChessApp::ChesskitPieceTypeFromFenChar(char ch)
{
    switch (static_cast<char>(std::tolower(static_cast<unsigned char>(ch))))
    {
    case 'p': return PieceType::Pawn;
    case 'n': return PieceType::Knight;
    case 'b': return PieceType::Bishop;
    case 'r': return PieceType::Rook;
    case 'q': return PieceType::Queen;
    case 'k': return PieceType::King;
    default: return PieceType::None;
    }
}

bool ChessApp::ChesskitParseFenBoard(const std::string& fen, Board& outBoard, PieceColor& outTurn, Square& outEnPassant)
{
    std::istringstream stream(fen);
    std::string placement;
    std::string side;
    std::string castling;
    std::string ep;
    int halfmove = 0;
    int fullmove = 1;

    if (!(stream >> placement >> side >> castling >> ep))
        return false;
    // The halfmove/fullmove counters are optional (EPD-style FENs omit them).
    if (int value = 0; stream >> value)
    {
        halfmove = value;
        if (stream >> value)
            fullmove = value;
    }

    Board parsed{};
    int row = 0;
    int col = 0;
    for (char ch : placement)
    {
        if (ch == '/')
        {
            if (col != 8)
                return false;
            ++row;
            col = 0;
            continue;
        }

        if (row < 0 || row >= 8)
            return false;

        if (std::isdigit(static_cast<unsigned char>(ch)))
        {
            const int empty = ch - '0';
            if (empty <= 0 || col + empty > 8)
                return false;
            col += empty;
            continue;
        }

        if (col < 0 || col >= 8)
            return false;

        const PieceType type = ChesskitPieceTypeFromFenChar(ch);
        if (type == PieceType::None)
            return false;

        parsed[row][col] = Piece{ type, std::isupper(static_cast<unsigned char>(ch)) ? PieceColor::White : PieceColor::Black };
        ++col;
    }

    if (row != 7 || col != 8)
        return false;

    outBoard = parsed;
    outTurn = (!side.empty() && side[0] == 'b') ? PieceColor::Black : PieceColor::White;
    outEnPassant = ep == "-" ? Square{} : UciToSquare(ep, 0);
    return true;
}

int ChessApp::ChesskitMaterialDifference(const Board& board)
{
    int total = 0;
    for (const auto& row : board)
    {
        for (const Piece& piece : row)
        {
            const int value = ChesskitPieceUnitValue(piece.type);
            if (piece.color == PieceColor::White)
                total += value;
            else if (piece.color == PieceColor::Black)
                total -= value;
        }
    }
    return total;
}

void ChessApp::ChesskitApplyUciMoveToBoard(Board& board, const std::string& uci, Square& enPassant)
{
    if (uci.size() < 4)
        return;

    const Square from = UciToSquare(uci, 0);
    const Square to = UciToSquare(uci, 2);
    if (!from.valid() || !to.valid())
        return;

    Piece moving = board[from.row][from.col];
    if (moving.type == PieceType::None)
        return;

    board[from.row][from.col] = Piece{};

    if (moving.type == PieceType::Pawn && to == enPassant && from.col != to.col && board[to.row][to.col].type == PieceType::None)
        board[from.row][to.col] = Piece{};

    if (moving.type == PieceType::King && std::abs(to.col - from.col) == 2)
    {
        if (to.col == 6)
        {
            board[from.row][5] = board[from.row][7];
            board[from.row][7] = Piece{};
        }
        else if (to.col == 2)
        {
            board[from.row][3] = board[from.row][0];
            board[from.row][0] = Piece{};
        }
    }

    if (uci.size() >= 5)
    {
        const char promo = static_cast<char>(std::tolower(static_cast<unsigned char>(uci[4])));
        if (promo == 'q')
            moving.type = PieceType::Queen;
        else if (promo == 'r')
            moving.type = PieceType::Rook;
        else if (promo == 'b')
            moving.type = PieceType::Bishop;
        else if (promo == 'n')
            moving.type = PieceType::Knight;
    }

    board[to.row][to.col] = moving;

    enPassant = {};
    if (moving.type == PieceType::Pawn && std::abs(to.row - from.row) == 2)
        enPassant = Square{ (from.row + to.row) / 2, from.col };
}

bool ChessApp::ChesskitMoveCaptures(Board& board, const std::string& uci, Square enPassant, PieceColor& outCapturingColor, PieceType& outCapturedType)
{
    outCapturingColor = PieceColor::None;
    outCapturedType = PieceType::None;
    if (uci.size() < 4)
        return false;

    const Square from = UciToSquare(uci, 0);
    const Square to = UciToSquare(uci, 2);
    if (!from.valid() || !to.valid())
        return false;

    const Piece moving = board[from.row][from.col];
    if (moving.type == PieceType::None)
        return false;

    Piece captured = board[to.row][to.col];
    if (moving.type == PieceType::Pawn && to == enPassant && from.col != to.col && captured.type == PieceType::None)
        captured = board[from.row][to.col];

    if (captured.type == PieceType::None)
        return false;

    outCapturingColor = moving.color;
    outCapturedType = captured.type;
    return true;
}

bool ChessApp::IsUciMoveTokenText(const std::string& token)
{
    if (token.size() != 4 && token.size() != 5)
        return false;
    const auto fileOk = [](char ch) { return ch >= 'a' && ch <= 'h'; };
    const auto rankOk = [](char ch) { return ch >= '1' && ch <= '8'; };
    if (!fileOk(token[0]) || !rankOk(token[1]) || !fileOk(token[2]) || !rankOk(token[3]))
        return false;
    if (token.size() == 5)
    {
        const char promo = static_cast<char>(std::tolower(static_cast<unsigned char>(token[4])));
        return promo == 'q' || promo == 'r' || promo == 'b' || promo == 'n';
    }
    return true;
}

std::vector<std::string> ChessApp::ExtractUciMoveTokens(const std::string& text)
{
    std::vector<std::string> moves;
    std::string token;
    const auto flushToken = [&]()
        {
            if (IsUciMoveTokenText(token))
                moves.push_back(token);
            token.clear();
        };

    for (char ch : text)
    {
        const unsigned char uch = static_cast<unsigned char>(ch);
        if (std::isalnum(uch))
            token.push_back(static_cast<char>(std::tolower(uch)));
        else
            flushToken();
    }
    flushToken();
    return moves;
}

std::vector<std::string> ChessApp::SplitUciPvMoves(const std::string& pv)
{
    std::vector<std::string> moves;
    std::istringstream stream(pv);
    std::string move;
    while (stream >> move)
    {
        if (move.size() >= 4)
            moves.push_back(move);
    }
    return moves;
}

bool ChessApp::ChesskitSquareIsOnBoard(int row, int col)
{
    return row >= 0 && row < 8 && col >= 0 && col < 8;
}

bool ChessApp::ChesskitSlidingPathClear(const Board& board, Square from, Square to)
{
    const int dr = (to.row > from.row) ? 1 : (to.row < from.row ? -1 : 0);
    const int dc = (to.col > from.col) ? 1 : (to.col < from.col ? -1 : 0);

    int row = from.row + dr;
    int col = from.col + dc;
    while (row != to.row || col != to.col)
    {
        if (!ChesskitSquareIsOnBoard(row, col))
            return false;
        if (board[row][col].type != PieceType::None)
            return false;
        row += dr;
        col += dc;
    }

    return true;
}

bool ChessApp::ChesskitPieceAttacksSquare(const Board& board, Square from, Square target)
{
    if (!from.valid() || !target.valid() || from == target)
        return false;

    const Piece piece = board[from.row][from.col];
    if (piece.type == PieceType::None)
        return false;

    const int dr = target.row - from.row;
    const int dc = target.col - from.col;
    const int adr = std::abs(dr);
    const int adc = std::abs(dc);

    switch (piece.type)
    {
    case PieceType::Pawn:
    {
        const int dir = piece.color == PieceColor::White ? -1 : 1;
        return dr == dir && adc == 1;
    }
    case PieceType::Knight:
        return (adr == 2 && adc == 1) || (adr == 1 && adc == 2);
    case PieceType::Bishop:
        return adr == adc && adr > 0 && ChesskitSlidingPathClear(board, from, target);
    case PieceType::Rook:
        return (dr == 0 || dc == 0) && (adr + adc > 0) && ChesskitSlidingPathClear(board, from, target);
    case PieceType::Queen:
        return ((adr == adc && adr > 0) || ((dr == 0 || dc == 0) && (adr + adc > 0))) &&
            ChesskitSlidingPathClear(board, from, target);
    case PieceType::King:
        return std::max(adr, adc) == 1;
    default:
        return false;
    }
}

int ChessApp::ChesskitCountAttackers(const Board& board, Square target, PieceColor attackerColor, Square ignoredSquare)
{
    if (!target.valid())
        return 0;

    int count = 0;
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Square from{ row, col };
            if (ignoredSquare.valid() && from == ignoredSquare)
                continue;

            const Piece piece = board[row][col];
            if (piece.type == PieceType::None || piece.color != attackerColor)
                continue;

            if (ChesskitPieceAttacksSquare(board, from, target))
                ++count;
        }
    }

    return count;
}

int ChessApp::ChesskitMaterialForMover(const Board& board, PieceColor mover)
{
    const int whiteMinusBlack = ChesskitMaterialDifference(board);
    return mover == PieceColor::White ? whiteMinusBlack : -whiteMinusBlack;
}

std::string ChessApp::ChesskitBuildFenFromBoard(const Board& board, PieceColor sideToMove, Square enPassant, int halfmove, int fullmove)
{
    std::ostringstream fen;
    for (int row = 0; row < 8; ++row)
    {
        int empty = 0;
        for (int col = 0; col < 8; ++col)
        {
            const Piece& piece = board[row][col];
            if (piece.type == PieceType::None)
            {
                ++empty;
                continue;
            }

            if (empty > 0)
            {
                fen << empty;
                empty = 0;
            }

            char ch = PieceFenChar(piece.type);
            if (piece.color == PieceColor::White)
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            fen << ch;
        }

        if (empty > 0)
            fen << empty;
        if (row != 7)
            fen << '/';
    }

    fen << ' ' << (sideToMove == PieceColor::Black ? 'b' : 'w') << " - ";
    fen << (enPassant.valid() ? SquareToUci(enPassant) : "-") << ' ';
    fen << std::max(0, halfmove) << ' ' << std::max(1, fullmove);
    return fen.str();
}

std::vector<std::string> ChessApp::ChesskitPossibleCapturesOfTarget(const Board& board, Square target, PieceColor capturer, Square enPassant)
{
    std::vector<std::string> captures;
    if (!target.valid())
        return captures;

    const Piece targetPiece = board[target.row][target.col];
    if (targetPiece.type == PieceType::None || targetPiece.color == capturer)
        return captures;

    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Square from{ row, col };
            const Piece piece = board[row][col];
            if (piece.type == PieceType::None || piece.color != capturer)
                continue;

            if (!ChesskitPieceAttacksSquare(board, from, target))
                continue;

            std::string uci = SquareToUci(from) + SquareToUci(target);
            if (piece.type == PieceType::Pawn && (target.row == 0 || target.row == 7))
                uci.push_back('q');

            captures.push_back(uci);
        }
    }

    // De-duplicate in case a malformed position creates repeated candidates.
    std::sort(captures.begin(), captures.end());
    captures.erase(std::unique(captures.begin(), captures.end()), captures.end());
    return captures;
}

bool ChessApp::ChesskitTopEngineSacrificeMainLineKeepsMoverBehindMaterial(
    const std::string& afterFen,
    const StockfishAnalysisResult& afterAnalysis,
    PieceColor mover,
    std::wstring* reason)
{
    if (reason)
        reason->clear();

    if (!afterAnalysis.ok || afterAnalysis.engineError || afterAnalysis.timedOut)
    {
        if (reason)
            *reason = L"top-engine material-deficit check has no usable after-position analysis";
        return false;
    }

    std::vector<std::string> pvMoves;
    if (!afterAnalysis.lines.empty() && !afterAnalysis.lines[0].pv.empty())
        pvMoves = SplitUciPvMoves(afterAnalysis.lines[0].pv);
    else if (!afterAnalysis.bestMove.empty())
        pvMoves.push_back(afterAnalysis.bestMove);

    if (pvMoves.empty())
    {
        if (reason)
            *reason = L"top-engine material-deficit check has no main-line moves";
        return false;
    }

    Board lineBoard{};
    PieceColor turn = PieceColor::White;
    Square lineEnPassant{};
    if (!ChesskitParseFenBoard(afterFen, lineBoard, turn, lineEnPassant))
    {
        if (reason)
            *reason = L"top-engine material-deficit check could not parse after-position FEN";
        return false;
    }

    int plyAfterSacrifice = 0;
    for (const std::string& move : pvMoves)
    {
        const Square from = UciToSquare(move, 0);
        const Square to = UciToSquare(move, 2);
        if (!from.valid() || !to.valid() || lineBoard[from.row][from.col].type == PieceType::None)
        {
            if (reason)
                *reason = L"top-engine material-deficit check hit an invalid PV move " + Utf8ToWide(move);
            return false;
        }

        ChesskitApplyUciMoveToBoard(lineBoard, move, lineEnPassant);
        ++plyAfterSacrifice;

        const int moverMaterial = ChesskitMaterialForMover(lineBoard, mover);
        if (moverMaterial >= 0)
        {
            if (reason)
            {
                *reason = L"top-engine shortcut skipped: material is ";
                if (moverMaterial == 0)
                    *reason += L"equal";
                else
                    *reason += L"+" + std::to_wstring(moverMaterial);
                *reason += L" for mover at ply ";
                *reason += std::to_wstring(plyAfterSacrifice);
                *reason += L" of the main line";
            }
            return false;
        }
    }

    if (reason)
        *reason = L"top-engine main line keeps opponent at least +1 material";
    return true;
}

bool ChessApp::ChesskitAnalyzedCaptureContinuationHasBrilliantOutcome(
    const std::string& afterCaptureFen,
    const StockfishAnalysisResult& captureAnalysis,
    PieceColor mover,
    int materialBeforeOpponentCapture,
    int minimumPlyForMaterialGoal,
    std::wstring* outcomeNote)
{
    if (outcomeNote)
        outcomeNote->clear();
    if (!captureAnalysis.ok || captureAnalysis.engineError || captureAnalysis.timedOut)
        return false;

    const int mateWinnerSign = WhiteMateOutcomeSign(
        captureAnalysis.hasMate, captureAnalysis.whiteMate, captureAnalysis.whiteScoreCp);
    const bool mateForMover =
        captureAnalysis.hasMate &&
        ((mover == PieceColor::White && mateWinnerSign > 0) ||
            (mover == PieceColor::Black && mateWinnerSign < 0));

    Board lineBoard{};
    PieceColor turn = PieceColor::White;
    Square lineEnPassant{};
    if (!ChesskitParseFenBoard(afterCaptureFen, lineBoard, turn, lineEnPassant))
    {
        if (mateForMover && outcomeNote)
            *outcomeNote = L"mate in " + std::to_wstring(std::abs(captureAnalysis.whiteMate));
        return mateForMover;
    }

    bool queenCapturedByMover = false;
    int firstMaterialGoalPly = 0;
    int firstMaterialGoalGain = 0;
    bool firstMaterialGoalWasQueen = false;
    std::vector<std::string> pvMoves;
    if (!captureAnalysis.lines.empty() && !captureAnalysis.lines[0].pv.empty())
        pvMoves = SplitUciPvMoves(captureAnalysis.lines[0].pv);
    else if (!captureAnalysis.bestMove.empty())
        pvMoves.push_back(captureAnalysis.bestMove);

    auto rememberMaterialGoal = [&](int plyAfterSacrifice)
        {
            const int currentMaterial = ChesskitMaterialForMover(lineBoard, mover);
            const int currentGain = currentMaterial - materialBeforeOpponentCapture;
            const bool significant = currentGain >= 5;
            const bool queenEnough = queenCapturedByMover && currentGain >= 2;
            if (firstMaterialGoalPly == 0 && (significant || queenEnough))
            {
                firstMaterialGoalPly = plyAfterSacrifice;
                firstMaterialGoalGain = currentGain;
                firstMaterialGoalWasQueen = queenEnough;
            }
        };

    // afterCaptureFen is already one half-move after the sacrifice: the opponent
    // has accepted the bait. Track this so non-check traps cannot be called
    // Brilliant just because the bait exposed an already-pinned high-value piece.
    rememberMaterialGoal(1);

    int plyAfterSacrifice = 1;
    for (const std::string& move : pvMoves)
    {
        PieceColor capturingColor = PieceColor::None;
        PieceType capturedType = PieceType::None;
        if (ChesskitMoveCaptures(lineBoard, move, lineEnPassant, capturingColor, capturedType))
        {
            if (capturingColor == mover && capturedType == PieceType::Queen)
                queenCapturedByMover = true;
        }

        ChesskitApplyUciMoveToBoard(lineBoard, move, lineEnPassant);
        ++plyAfterSacrifice;
        rememberMaterialGoal(plyAfterSacrifice);
    }

    const int finalMaterial = ChesskitMaterialForMover(lineBoard, mover);
    const int materialGain = finalMaterial - materialBeforeOpponentCapture;
    const bool winsSignificantMaterial = materialGain >= 5;
    const bool winsQueenAndEnoughMaterial = queenCapturedByMover && materialGain >= 2;

    if (mateForMover)
    {
        if (outcomeNote)
            *outcomeNote = L"mate in " + std::to_wstring(std::abs(captureAnalysis.whiteMate));
        return true;
    }

    if ((winsSignificantMaterial || winsQueenAndEnoughMaterial) &&
        minimumPlyForMaterialGoal > 0 &&
        firstMaterialGoalPly > 0 &&
        firstMaterialGoalPly < minimumPlyForMaterialGoal)
    {
        if (outcomeNote)
        {
            *outcomeNote = firstMaterialGoalWasQueen
                ? (L"queen +" + std::to_wstring(firstMaterialGoalGain) + L" material too early at ply " + std::to_wstring(firstMaterialGoalPly))
                : (L"+" + std::to_wstring(firstMaterialGoalGain) + L" material too early at ply " + std::to_wstring(firstMaterialGoalPly));
        }
        return false;
    }

    if (winsSignificantMaterial)
    {
        if (outcomeNote)
            *outcomeNote = L"+" + std::to_wstring(materialGain) + L" material";
        return true;
    }

    if (winsQueenAndEnoughMaterial)
    {
        if (outcomeNote)
            *outcomeNote = L"queen +" + std::to_wstring(materialGain) + L" material";
        return true;
    }

    if (outcomeNote)
    {
        if (queenCapturedByMover)
            *outcomeNote = L"queen only +" + std::to_wstring(materialGain) + L" material";
        else
            *outcomeNote = L"only +" + std::to_wstring(materialGain) + L" material";
    }
    return false;
}

bool ChessApp::ChesskitInitialMoveCaptureInfo(
    const std::string& beforeFen,
    const std::string& playedUci,
    PieceColor mover,
    bool* outCapturedOpponentPiece,
    int* outMovingValue,
    int* outCapturedValue,
    PieceType* outCapturedType)
{
    if (outCapturedOpponentPiece)
        *outCapturedOpponentPiece = false;
    if (outMovingValue)
        *outMovingValue = 0;
    if (outCapturedValue)
        *outCapturedValue = 0;
    if (outCapturedType)
        *outCapturedType = PieceType::None;

    if (playedUci.size() < 4)
        return false;

    Board beforeBoard{};
    PieceColor beforeTurn = PieceColor::White;
    Square beforeEnPassant{};
    if (!ChesskitParseFenBoard(beforeFen, beforeBoard, beforeTurn, beforeEnPassant))
        return false;

    const Square from = UciToSquare(playedUci, 0);
    const Square to = UciToSquare(playedUci, 2);
    if (!from.valid() || !to.valid())
        return false;

    const Piece moving = beforeBoard[from.row][from.col];
    if (moving.type == PieceType::None || moving.color != mover)
        return false;

    Piece captured = beforeBoard[to.row][to.col];
    if (moving.type == PieceType::Pawn && to == beforeEnPassant && from.col != to.col && captured.type == PieceType::None)
        captured = beforeBoard[from.row][to.col];

    const PieceColor opponent = mover == PieceColor::White ? PieceColor::Black : PieceColor::White;
    const int movingValue = ChesskitPieceUnitValue(moving.type);
    const int capturedValue = ChesskitPieceUnitValue(captured.type);
    const bool capturedOpponentPiece = captured.type != PieceType::None && captured.color == opponent;

    if (outCapturedOpponentPiece)
        *outCapturedOpponentPiece = capturedOpponentPiece;
    if (outMovingValue)
        *outMovingValue = movingValue;
    if (outCapturedValue)
        *outCapturedValue = capturedValue;
    if (outCapturedType)
        *outCapturedType = captured.type;
    return true;
}

bool ChessApp::ChesskitMoveMatchesAnyByFromTo(const std::string& move, const std::vector<std::string>& moves)
{
    if (move.size() < 4)
        return false;

    const std::string moveFromTo = move.substr(0, 4);
    for (const std::string& candidate : moves)
    {
        if (candidate.size() >= 4 && candidate.substr(0, 4) == moveFromTo)
            return true;
    }
    return false;
}

int ChessApp::ChesskitCaptureAttackerValue(const Board& board, const std::string& captureUci)
{
    if (captureUci.size() < 4)
        return 0;

    const Square from = UciToSquare(captureUci, 0);
    if (!from.valid())
        return 0;

    const Piece attacker = board[from.row][from.col];
    return ChesskitPieceUnitValue(attacker.type);
}

bool ChessApp::ChesskitSliderCanAttackAlongDelta(PieceType type, int dr, int dc)
{
    dr = (dr > 0) ? 1 : (dr < 0 ? -1 : 0);
    dc = (dc > 0) ? 1 : (dc < 0 ? -1 : 0);
    const bool diagonal = dr != 0 && dc != 0;
    const bool orthogonal = (dr == 0) != (dc == 0);
    if (type == PieceType::Queen)
        return diagonal || orthogonal;
    if (type == PieceType::Bishop)
        return diagonal;
    if (type == PieceType::Rook)
        return orthogonal;
    return false;
}

bool ChessApp::ChesskitFindFirstPieceInDirection(const Board& board, Square origin, int dr, int dc, Square& outSquare, Piece& outPiece)
{
    int row = origin.row + dr;
    int col = origin.col + dc;
    while (ChesskitSquareIsOnBoard(row, col))
    {
        const Piece piece = board[row][col];
        if (piece.type != PieceType::None)
        {
            outSquare = Square{ row, col };
            outPiece = piece;
            return true;
        }
        row += dr;
        col += dc;
    }
    outSquare = {};
    outPiece = Piece{};
    return false;
}

bool ChessApp::ChesskitCaptureWouldUnpinHigherValuePiece(const Board& board, const std::string& captureUci, PieceColor mover, std::string* why)
{
    if (why)
        why->clear();
    if (captureUci.size() < 4)
        return false;

    const Square from = UciToSquare(captureUci, 0);
    if (!from.valid())
        return false;

    const Piece pinned = board[from.row][from.col];
    if (pinned.type == PieceType::None || pinned.color == mover)
        return false;

    const int pinnedValue = ChesskitPieceUnitValue(pinned.type);
    if (pinnedValue <= 0)
        return false;

    static constexpr int dirs[8][2] = {
        { -1, -1 }, { -1, 0 }, { -1, 1 },
        { 0, -1 },             { 0, 1 },
        { 1, -1 },  { 1, 0 },  { 1, 1 }
    };

    for (const auto& dir : dirs)
    {
        const int dr = dir[0];
        const int dc = dir[1];

        Square aSq{};
        Piece aPiece{};
        Square bSq{};
        Piece bPiece{};
        if (!ChesskitFindFirstPieceInDirection(board, from, dr, dc, aSq, aPiece))
            continue;
        if (!ChesskitFindFirstPieceInDirection(board, from, -dr, -dc, bSq, bPiece))
            continue;

        const auto checkPair = [&](Square sliderSq, Piece slider, Square victimSq, Piece victim) -> bool
            {
                if (slider.color != mover || victim.color == mover)
                    return false;
                if (!ChesskitSliderCanAttackAlongDelta(slider.type, from.row - sliderSq.row, from.col - sliderSq.col))
                    return false;
                const int victimValue = ChesskitPieceUnitValue(victim.type);
                if (victimValue <= pinnedValue || victim.type == PieceType::King)
                    return false;
                if (why)
                {
                    std::ostringstream out;
                    out << captureUci << " unpins " << ChesskitPieceTypeDebugName(victim.type)
                        << " behind " << ChesskitPieceTypeDebugName(pinned.type);
                    *why = out.str();
                }
                return true;
            };

        if (checkPair(aSq, aPiece, bSq, bPiece) || checkPair(bSq, bPiece, aSq, aPiece))
            return true;
    }

    return false;
}

std::vector<std::string> ChessApp::ChesskitLegalUciMovesFromBoard(const Board& board, PieceColor turn, Square enPassant) const
{
    std::vector<std::string> moves;
    if (turn == PieceColor::None)
        return moves;

    const auto addIfLegal = [&](const std::string& uci)
        {
            if (uci.size() < 4)
                return;
            Board after = board;
            Square ep = enPassant;
            ChesskitApplyUciMoveToBoard(after, uci, ep);
            if (!IsKingInCheck(after, turn))
                moves.push_back(uci);
        };

    const auto addPromotionsOrMove = [&](Square from, Square to, Piece piece)
        {
            std::string base = SquareToUci(from) + SquareToUci(to);
            const bool promotes = piece.type == PieceType::Pawn && (to.row == 0 || to.row == 7);
            if (!promotes)
            {
                addIfLegal(base);
                return;
            }
            for (char promo : { 'q', 'r', 'b', 'n' })
                addIfLegal(base + promo);
        };

    const auto canMoveTo = [&](int row, int col, PieceColor color) -> bool
        {
            if (!ChesskitSquareIsOnBoard(row, col))
                return false;
            const Piece target = board[row][col];
            return target.type == PieceType::None || (target.color != color && target.type != PieceType::King);
        };

    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Square from{ row, col };
            const Piece piece = board[row][col];
            if (piece.type == PieceType::None || piece.color != turn)
                continue;

            if (piece.type == PieceType::Pawn)
            {
                const int dir = turn == PieceColor::White ? -1 : 1;
                const int startRow = turn == PieceColor::White ? 6 : 1;
                const int oneRow = row + dir;
                if (ChesskitSquareIsOnBoard(oneRow, col) && board[oneRow][col].type == PieceType::None)
                {
                    addPromotionsOrMove(from, Square{ oneRow, col }, piece);
                    const int twoRow = row + dir * 2;
                    if (row == startRow && ChesskitSquareIsOnBoard(twoRow, col) && board[twoRow][col].type == PieceType::None)
                        addIfLegal(SquareToUci(from) + SquareToUci(Square{ twoRow, col }));
                }

                for (int dc : { -1, 1 })
                {
                    const int targetRow = row + dir;
                    const int targetCol = col + dc;
                    if (!ChesskitSquareIsOnBoard(targetRow, targetCol))
                        continue;
                    const Square to{ targetRow, targetCol };
                    const Piece target = board[targetRow][targetCol];
                    if (target.type != PieceType::None && target.color != turn && target.type != PieceType::King)
                        addPromotionsOrMove(from, to, piece);
                    else if (enPassant.valid() && to == enPassant)
                        addIfLegal(SquareToUci(from) + SquareToUci(to));
                }
                continue;
            }

            if (piece.type == PieceType::Knight)
            {
                static constexpr int offsets[8][2] = {
                    { -2, -1 }, { -2, 1 }, { -1, -2 }, { -1, 2 },
                    { 1, -2 }, { 1, 2 }, { 2, -1 }, { 2, 1 }
                };
                for (const auto& offset : offsets)
                {
                    const int tr = row + offset[0];
                    const int tc = col + offset[1];
                    if (canMoveTo(tr, tc, turn))
                        addIfLegal(SquareToUci(from) + SquareToUci(Square{ tr, tc }));
                }
                continue;
            }

            if (piece.type == PieceType::King)
            {
                for (int dr = -1; dr <= 1; ++dr)
                {
                    for (int dc = -1; dc <= 1; ++dc)
                    {
                        if (dr == 0 && dc == 0)
                            continue;
                        const int tr = row + dr;
                        const int tc = col + dc;
                        if (canMoveTo(tr, tc, turn))
                            addIfLegal(SquareToUci(from) + SquareToUci(Square{ tr, tc }));
                    }
                }
                continue;
            }

            const int(*dirs)[2] = nullptr;
            int dirCount = 0;
            if (piece.type == PieceType::Bishop)
            {
                dirs = bishopDirections_;
                dirCount = 4;
            }
            else if (piece.type == PieceType::Rook)
            {
                dirs = rookDirections_;
                dirCount = 4;
            }
            else if (piece.type == PieceType::Queen)
            {
                dirs = queenDirections_;
                dirCount = 8;
            }

            if (!dirs)
                continue;

            for (int i = 0; i < dirCount; ++i)
            {
                int tr = row + dirs[i][0];
                int tc = col + dirs[i][1];
                while (ChesskitSquareIsOnBoard(tr, tc))
                {
                    const Piece target = board[tr][tc];
                    if (target.type == PieceType::None)
                    {
                        addIfLegal(SquareToUci(from) + SquareToUci(Square{ tr, tc }));
                    }
                    else
                    {
                        if (target.color != turn && target.type != PieceType::King)
                            addIfLegal(SquareToUci(from) + SquareToUci(Square{ tr, tc }));
                        break;
                    }
                    tr += dirs[i][0];
                    tc += dirs[i][1];
                }
            }
        }
    }

    std::sort(moves.begin(), moves.end());
    moves.erase(std::unique(moves.begin(), moves.end()), moves.end());
    return moves;
}

bool ChessApp::IsFinishedChessFen(const std::string& fen, bool& checkmate) const
{
    checkmate = false;

    Board board{};
    PieceColor turn = PieceColor::White;
    Square enPassant{};
    // Checkers (PDN) positions and malformed FENs fail to parse here.
    if (!ChesskitParseFenBoard(fen, board, turn, enPassant))
        return false;

    // Leave positions without exactly one king per side to the engine, as
    // before: they are not finished games, just invalid boards.
    int whiteKings = 0;
    int blackKings = 0;
    for (const auto& row : board)
    {
        for (const Piece& piece : row)
        {
            if (piece.type != PieceType::King)
                continue;
            if (piece.color == PieceColor::White)
                ++whiteKings;
            else if (piece.color == PieceColor::Black)
                ++blackKings;
        }
    }
    if (whiteKings != 1 || blackKings != 1)
        return false;

    // The generator skips castling, which never matters here: whenever
    // castling is legal the king can also step to the square next to it.
    if (!ChesskitLegalUciMovesFromBoard(board, turn, enPassant).empty())
        return false;

    checkmate = IsKingInCheck(board, turn);
    return true;
}

bool ChessApp::IsSearchablePosition(const std::string& fen) const
{
    Board board{};
    PieceColor turn = PieceColor::White;
    Square enPassant{};
    if (!ChesskitParseFenBoard(fen, board, turn, enPassant))
        return fen.size() >= 2 && fen[1] == ':';    // checkers (PDN) positions
    int whiteKings = 0;
    int blackKings = 0;
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Piece& piece = board[row][col];
            if (piece.type == PieceType::King)
                ++(piece.color == PieceColor::White ? whiteKings : blackKings);
            if (piece.type == PieceType::Pawn && (row == 0 || row == 7))
                return false;
        }
    }
    return whiteKings == 1 && blackKings == 1 && !IsKingInCheck(board, Opponent(turn));
}

bool ChessApp::ChesskitAnalyzedDeclinedLowerValueCaptureHasBrilliantOutcome(
    const std::string& afterFen,
    const StockfishAnalysisResult& afterAnalysis,
    PieceColor mover,
    int materialBeforeInitialMove,
    const std::vector<std::string>& legalCaptureUcis,
    int minimumPlyForMaterialGoal,
    std::wstring* outcomeNote,
    std::string* outDeclineMove,
    std::string* outPv)
{
    if (outcomeNote)
        outcomeNote->clear();
    if (outDeclineMove)
        outDeclineMove->clear();
    if (outPv)
        outPv->clear();

    if (!afterAnalysis.ok || afterAnalysis.engineError || afterAnalysis.timedOut)
        return false;

    std::string topPv;
    if (!afterAnalysis.lines.empty() && !afterAnalysis.lines[0].pv.empty())
        topPv = afterAnalysis.lines[0].pv;

    std::string firstMove = FirstMoveFromPv(topPv);
    if (firstMove.empty())
        firstMove = afterAnalysis.bestMove;
    if (firstMove.empty())
        return false;

    // This narrow branch only applies when the engine's best reply declines
    // the recapture of the sacrificed piece. If the top move takes it, the
    // regular capture-path verification owns the Brilliant decision.
    if (ChesskitMoveMatchesAnyByFromTo(firstMove, legalCaptureUcis))
        return false;

    Board lineBoard{};
    PieceColor turn = PieceColor::White;
    Square lineEnPassant{};
    if (!ChesskitParseFenBoard(afterFen, lineBoard, turn, lineEnPassant))
        return false;

    std::vector<std::string> pvMoves = SplitUciPvMoves(topPv);
    if (pvMoves.empty())
        pvMoves.push_back(firstMove);

    bool queenCapturedByMover = false;
    int firstMaterialGoalPly = 0;
    int firstMaterialGoalGain = 0;
    bool firstMaterialGoalWasQueen = false;
    int plyAfterSacrifice = 0;
    for (const std::string& move : pvMoves)
    {
        PieceColor capturingColor = PieceColor::None;
        PieceType capturedType = PieceType::None;
        if (ChesskitMoveCaptures(lineBoard, move, lineEnPassant, capturingColor, capturedType))
        {
            if (capturingColor == mover && capturedType == PieceType::Queen)
                queenCapturedByMover = true;
        }

        ChesskitApplyUciMoveToBoard(lineBoard, move, lineEnPassant);
        ++plyAfterSacrifice;

        const int currentMaterial = ChesskitMaterialForMover(lineBoard, mover);
        const int currentGain = currentMaterial - materialBeforeInitialMove;
        const bool significant = currentGain >= 5;
        const bool queenEnough = queenCapturedByMover && currentGain >= 2;
        if (firstMaterialGoalPly == 0 && (significant || queenEnough))
        {
            firstMaterialGoalPly = plyAfterSacrifice;
            firstMaterialGoalGain = currentGain;
            firstMaterialGoalWasQueen = queenEnough;
        }
    }

    const int mateWinnerSign = WhiteMateOutcomeSign(
        afterAnalysis.hasMate, afterAnalysis.whiteMate, afterAnalysis.whiteScoreCp);
    const bool mateForMover =
        afterAnalysis.hasMate &&
        ((mover == PieceColor::White && mateWinnerSign > 0) ||
            (mover == PieceColor::Black && mateWinnerSign < 0));

    const int finalMaterial = ChesskitMaterialForMover(lineBoard, mover);
    const int materialGain = finalMaterial - materialBeforeInitialMove;
    const bool winsSignificantMaterial = materialGain >= 5;
    const bool winsQueenAndEnoughMaterial = queenCapturedByMover && materialGain >= 2;

    if ((winsSignificantMaterial || winsQueenAndEnoughMaterial) &&
        !mateForMover &&
        minimumPlyForMaterialGoal > 0 &&
        firstMaterialGoalPly > 0 &&
        firstMaterialGoalPly < minimumPlyForMaterialGoal)
    {
        if (outcomeNote)
        {
            *outcomeNote = L"decline " + Utf8ToWide(firstMove) + L" -> ";
            *outcomeNote += firstMaterialGoalWasQueen
                ? (L"queen +" + std::to_wstring(firstMaterialGoalGain) + L" material too early at ply " + std::to_wstring(firstMaterialGoalPly))
                : (L"+" + std::to_wstring(firstMaterialGoalGain) + L" material too early at ply " + std::to_wstring(firstMaterialGoalPly));
        }
        return false;
    }

    if (!(mateForMover || winsSignificantMaterial || winsQueenAndEnoughMaterial))
    {
        if (outcomeNote)
        {
            if (queenCapturedByMover)
                *outcomeNote = L"decline " + Utf8ToWide(firstMove) + L" -> queen only +" + std::to_wstring(materialGain) + L" material";
            else
                *outcomeNote = L"decline " + Utf8ToWide(firstMove) + L" -> only +" + std::to_wstring(materialGain) + L" material";
        }
        return false;
    }

    if (outDeclineMove)
        *outDeclineMove = firstMove;
    if (outPv)
        *outPv = topPv;
    if (outcomeNote)
    {
        *outcomeNote = L"decline " + Utf8ToWide(firstMove) + L" -> ";
        if (mateForMover)
            *outcomeNote += L"mate in " + std::to_wstring(std::abs(afterAnalysis.whiteMate));
        else if (winsQueenAndEnoughMaterial)
            *outcomeNote += L"queen +" + std::to_wstring(materialGain) + L" material";
        else
            *outcomeNote += L"+" + std::to_wstring(materialGain) + L" material";
    }
    return true;
}

bool ChessApp::ChesskitSacrificeBaitCandidate(
    const std::string& beforeFen,
    const std::string& afterFen,
    const std::string& playedUci,
    PieceColor mover,
    bool* outLowerValueCapture,
    bool* outHangingAfterMove,
    bool* outHigherValueCapturableByLower)
{
    if (outLowerValueCapture)
        *outLowerValueCapture = false;
    if (outHangingAfterMove)
        *outHangingAfterMove = false;
    if (outHigherValueCapturableByLower)
        *outHigherValueCapturableByLower = false;

    if (playedUci.size() < 4)
        return false;

    Board beforeBoard{};
    PieceColor beforeTurn = PieceColor::White;
    Square beforeEnPassant{};
    if (!ChesskitParseFenBoard(beforeFen, beforeBoard, beforeTurn, beforeEnPassant))
        return false;

    Board afterBoard{};
    PieceColor afterTurn = PieceColor::White;
    Square afterEnPassant{};
    if (!ChesskitParseFenBoard(afterFen, afterBoard, afterTurn, afterEnPassant))
        return false;

    const Square from = UciToSquare(playedUci, 0);
    const Square to = UciToSquare(playedUci, 2);
    if (!from.valid() || !to.valid())
        return false;

    const Piece moving = beforeBoard[from.row][from.col];
    if (moving.type == PieceType::None || moving.color != mover)
        return false;

    const Piece landed = afterBoard[to.row][to.col];
    if (landed.type == PieceType::None || landed.color != mover)
        return false;

    const PieceColor opponent = mover == PieceColor::White ? PieceColor::Black : PieceColor::White;
    const int opponentAttackers = ChesskitCountAttackers(afterBoard, to, opponent);
    if (opponentAttackers <= 0)
        return false;

    const int defendersAfterMove = ChesskitCountAttackers(afterBoard, to, mover, to);
    const bool hangingAfterMove = defendersAfterMove == 0;

    const int movedValue = ChesskitPieceUnitValue(landed.type);
    bool higherValueCapturableByLower = false;
    if (movedValue > 0)
    {
        for (int row = 0; row < 8 && !higherValueCapturableByLower; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                const Square attackerFrom{ row, col };
                const Piece attacker = afterBoard[row][col];
                if (attacker.type == PieceType::None || attacker.color != opponent)
                    continue;

                const int attackerValue = ChesskitPieceUnitValue(attacker.type);
                if (attackerValue <= 0 || attackerValue >= movedValue)
                    continue;

                if (ChesskitPieceAttacksSquare(afterBoard, attackerFrom, to))
                {
                    higherValueCapturableByLower = true;
                    break;
                }
            }
        }
    }

    Piece captured = beforeBoard[to.row][to.col];
    if (moving.type == PieceType::Pawn && to == beforeEnPassant && from.col != to.col && captured.type == PieceType::None)
        captured = beforeBoard[from.row][to.col];

    bool lowerValueCapture = false;
    if (captured.type != PieceType::None && captured.color == opponent)
    {
        const int movingValue = ChesskitPieceUnitValue(moving.type);
        const int capturedValue = ChesskitPieceUnitValue(captured.type);
        // Full Brilliant sacrifice definition:
        // a higher-value piece intentionally takes lower material, whether
        // the moved piece is defended or hanging afterward. Opponent
        // recaptures are engine-tested before classifying.
        lowerValueCapture = movingValue > 0 && capturedValue > 0 && movingValue > capturedValue;
    }

    if (outLowerValueCapture)
        *outLowerValueCapture = lowerValueCapture;
    if (outHangingAfterMove)
        *outHangingAfterMove = hangingAfterMove;
    if (outHigherValueCapturableByLower)
        *outHigherValueCapturableByLower = higherValueCapturableByLower;

    return lowerValueCapture || hangingAfterMove || higherValueCapturableByLower;
}

bool ChessApp::ChesskitIsSimplePieceRecapture(const std::string& fenTwoMovesAgo, const std::string& previousUci, const std::string& currentUci)
{
    if (fenTwoMovesAgo.empty() || previousUci.size() < 4 || currentUci.size() < 4)
        return false;

    const Square previousTo = UciToSquare(previousUci, 2);
    const Square currentTo = UciToSquare(currentUci, 2);
    if (!previousTo.valid() || !currentTo.valid() || previousTo != currentTo)
        return false;

    Board board{};
    PieceColor turn = PieceColor::White;
    Square ep{};
    if (!ChesskitParseFenBoard(fenTwoMovesAgo, board, turn, ep))
        return false;

    return board[previousTo.row][previousTo.col].type != PieceType::None;
}

bool ChessApp::ChesskitIsLosingOrAlternateCompletelyWinning(double positionWinPercentage, double alternativeWinPercentage, bool isWhiteMove)
{
    const bool isLosing = isWhiteMove
        ? positionWinPercentage < 50.0
        : positionWinPercentage > 50.0;
    const bool alternateCompletelyWinning = isWhiteMove
        ? alternativeWinPercentage > 97.0
        : alternativeWinPercentage < 3.0;
    return isLosing || alternateCompletelyWinning;
}

bool ChessApp::ChesskitHasChangedGameOutcome(double lastWinPercentage, double positionWinPercentage, bool isWhiteMove)
{
    const double diff = (positionWinPercentage - lastWinPercentage) * (isWhiteMove ? 1.0 : -1.0);
    return diff > 10.0 &&
        ((lastWinPercentage < 50.0 && positionWinPercentage > 50.0) ||
            (lastWinPercentage > 50.0 && positionWinPercentage < 50.0));
}

bool ChessApp::ChesskitIsOnlyGoodMove(double positionWinPercentage, double alternativeWinPercentage, bool isWhiteMove)
{
    const double diff = (positionWinPercentage - alternativeWinPercentage) * (isWhiteMove ? 1.0 : -1.0);
    return diff > 10.0;
}

bool ChessApp::ChesskitIsPerfectMove(double lastWinPercentage, double positionWinPercentage, bool isWhiteMove, bool hasAlternative, double alternativeWinPercentage, const std::string& fenTwoMovesAgo, const std::string& previousUci, const std::string& currentUci)
{
    if (!hasAlternative)
        return false;

    const double diff = (positionWinPercentage - lastWinPercentage) * (isWhiteMove ? 1.0 : -1.0);
    if (diff < -2.0)
        return false;

    if (!fenTwoMovesAgo.empty() && !previousUci.empty() &&
        ChesskitIsSimplePieceRecapture(fenTwoMovesAgo, previousUci, currentUci))
    {
        return false;
    }

    if (ChesskitIsLosingOrAlternateCompletelyWinning(positionWinPercentage, alternativeWinPercentage, isWhiteMove))
        return false;

    return ChesskitHasChangedGameOutcome(lastWinPercentage, positionWinPercentage, isWhiteMove) ||
        ChesskitIsOnlyGoodMove(positionWinPercentage, alternativeWinPercentage, isWhiteMove);
}
