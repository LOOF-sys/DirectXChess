// Blunder explanations and brilliant-move classification details.

#include "app/ChessApp.h"

bool ChessApp::ChesskitMateIsForMover(bool hasMate, int whiteMate, int whiteScoreCp, PieceColor mover)
{
    const int mateWinnerSign = WhiteMateOutcomeSign(hasMate, whiteMate, whiteScoreCp);
    return hasMate &&
        ((mover == PieceColor::White && mateWinnerSign > 0) ||
            (mover == PieceColor::Black && mateWinnerSign < 0));
}

std::string ChessApp::JoinMoveTokensAscii(const std::vector<std::string>& moves)
{
    std::ostringstream out;
    for (size_t i = 0; i < moves.size(); ++i)
    {
        if (i > 0)
            out << ' ';
        out << moves[i];
    }
    return out.str();
}

std::vector<std::string> ChessApp::BlunderContinuationMoves(
    const StockfishAnalysisResult& playedAnalysis,
    const std::string& playedUci,
    BoardVariant variant)
{
    std::string pv;
    if (!playedAnalysis.lines.empty() && !playedAnalysis.lines.front().pv.empty())
        pv = playedAnalysis.lines.front().pv;
    else
        pv = playedAnalysis.bestMove;

    std::vector<std::string> moves = SplitUciPvMoves(pv);
    if (!moves.empty() && !playedUci.empty() &&
        VariantMoveTextEqual(moves.front(), playedUci, variant))
    {
        moves.erase(moves.begin());
    }
    return moves;
}

bool ChessApp::PrimaryAnalysisMateForMover(
    const StockfishAnalysisResult& analysis,
    PieceColor mover,
    int* distance)
{
    bool hasMate = analysis.hasMate;
    int whiteMate = analysis.whiteMate;
    int whiteScoreCp = analysis.whiteScoreCp;
    if (!analysis.lines.empty() && !analysis.lines.front().pv.empty())
    {
        const StockfishAnalysisLine& primary = analysis.lines.front();
        hasMate = primary.hasMate;
        whiteMate = primary.whiteMate;
        whiteScoreCp = primary.whiteScoreCp;
    }

    if (!ChesskitMateIsForMover(hasMate, whiteMate, whiteScoreCp, mover))
        return false;
    if (distance)
        *distance = std::abs(whiteMate);
    return true;
}

bool ChessApp::ApplyChessExplanationMove(Board& state, const std::string& token, Square& enPassant)
{
    if (token.size() < 4)
        return false;
    const Square from = UciToSquare(token, 0);
    const Square to = UciToSquare(token, 2);
    if (!from.valid() || !to.valid() || state[from.row][from.col].type == PieceType::None)
        return false;
    ChesskitApplyUciMoveToBoard(state, token, enPassant);
    return true;
}

bool ChessApp::ApplyCheckersExplanationMove(Board& state, const std::string& token)
{
    std::vector<Square> path;
    bool capture = false;
    if (!TryParseCheckersPathToken(Utf8ToWide(token), path, capture) || path.size() < 2)
        return false;

    const Piece moving = state[path.front().row][path.front().col];
    if (!IsCheckersPiece(moving) || moving.color == PieceColor::None)
        return false;

    CheckersMove move;
    move.path = path;
    move.capture = capture;
    for (size_t i = 1; i < path.size(); ++i)
    {
        const Square from = path[i - 1];
        const Square to = path[i];
        if (std::abs(to.row - from.row) == 2 && std::abs(to.col - from.col) == 2)
        {
            move.capture = true;
            move.captured.push_back(Square{ (from.row + to.row) / 2, (from.col + to.col) / 2 });
        }
    }
    const Square landing = path.back();
    move.promotes = moving.type == PieceType::Pawn &&
        ((moving.color == PieceColor::White && landing.row == 0) ||
            (moving.color == PieceColor::Black && landing.row == 7));
    ApplyCheckersMoveToBoard(state, move);
    return true;
}

void ChessApp::BuildBlunderExplanation(
    BoardVariant variant,
    const std::string& beforeFen,
    const std::string& afterFen,
    const std::string& playedUci,
    PieceColor mover,
    const StockfishAnalysisResult& beforeAnalysis,
    const StockfishAnalysisResult& playedAnalysis,
    int materialBefore,
    int materialAfter,
    const MoveQualityResult& quality,
    std::wstring& outWhy,
    std::string& outLinePv)
{
    outWhy.clear();
    outLinePv.clear();
    if (quality.kind != MoveQualityKind::Blunder || mover == PieceColor::None)
        return;

    const std::vector<std::string> playedLineMoves =
        BlunderContinuationMoves(playedAnalysis, playedUci, variant);
    const std::vector<std::string> bestLineMoves =
        BlunderContinuationMoves(beforeAnalysis, std::string{}, variant);

    // A missed forced win is more informative than the punishment that follows.
    int missedMateDistance = 0;
    if (PrimaryAnalysisMateForMover(beforeAnalysis, mover, &missedMateDistance) &&
        !PrimaryAnalysisMateForMover(playedAnalysis, mover, nullptr))
    {
        outWhy = missedMateDistance > 0
            ? (L"missed mate in " + std::to_wstring(missedMateDistance))
            : L"missed forced mate";
        outLinePv = JoinMoveTokensAscii(bestLineMoves);
        return;
    }

    outLinePv = JoinMoveTokensAscii(playedLineMoves);

    const PieceColor opponent = mover == PieceColor::White
        ? PieceColor::Black
        : PieceColor::White;
    int opponentMateDistance = 0;
    if (PrimaryAnalysisMateForMover(playedAnalysis, opponent, &opponentMateDistance))
    {
        outWhy = opponentMateDistance > 0
            ? (L"mate in " + std::to_wstring(opponentMateDistance))
            : L"forced mate";
        return;
    }

    bool materialAvailable = false;
    int baselineMaterial = 0;
    int playedFinalMaterial = 0;
    int bestFinalMaterial = 0;

    if (variant == BoardVariant::Standard || variant == BoardVariant::FogOfWar)
    {
        Board beforeBoard{};
        PieceColor beforeTurn = PieceColor::White;
        Square beforeEnPassant{};
        Board afterBoard{};
        PieceColor afterTurn = PieceColor::White;
        Square afterEnPassant{};
        if (ChesskitParseFenBoard(beforeFen, beforeBoard, beforeTurn, beforeEnPassant) &&
            ChesskitParseFenBoard(afterFen, afterBoard, afterTurn, afterEnPassant))
        {
            materialAvailable = true;
            baselineMaterial = ChesskitMaterialForMover(beforeBoard, mover);

            Board playedBoard = afterBoard;
            Square playedEnPassant = afterEnPassant;
            for (const std::string& move : playedLineMoves)
            {
                if (!ApplyChessExplanationMove(playedBoard, move, playedEnPassant))
                    break;
            }
            playedFinalMaterial = ChesskitMaterialForMover(playedBoard, mover);

            Board bestBoard = beforeBoard;
            Square bestEnPassant = beforeEnPassant;
            for (const std::string& move : bestLineMoves)
            {
                if (!ApplyChessExplanationMove(bestBoard, move, bestEnPassant))
                    break;
            }
            bestFinalMaterial = ChesskitMaterialForMover(bestBoard, mover);
        }
    }
    else if (IsCheckersVariant(variant))
    {
        Board beforeBoard{};
        PieceColor beforeTurn = PieceColor::Black;
        Board afterBoard{};
        PieceColor afterTurn = PieceColor::Black;
        if (ParseCheckersPdnFen(beforeFen, beforeBoard, beforeTurn) &&
            ParseCheckersPdnFen(afterFen, afterBoard, afterTurn))
        {
            materialAvailable = true;
            baselineMaterial = BoardMaterialAdvantageForSide(beforeBoard, mover, variant);

            Board playedBoard = afterBoard;
            for (const std::string& move : playedLineMoves)
            {
                if (!ApplyCheckersExplanationMove(playedBoard, move))
                    break;
            }
            playedFinalMaterial = BoardMaterialAdvantageForSide(playedBoard, mover, variant);

            Board bestBoard = beforeBoard;
            for (const std::string& move : bestLineMoves)
            {
                if (!ApplyCheckersExplanationMove(bestBoard, move))
                    break;
            }
            bestFinalMaterial = BoardMaterialAdvantageForSide(bestBoard, mover, variant);
        }
    }

    int materialLossUnits = materialAvailable
        ? std::max(0, baselineMaterial - playedFinalMaterial)
        : 0;

    if (materialLossUnits <= 0 && materialBefore > materialAfter)
    {
        const int rawLoss = materialBefore - materialAfter;
        materialLossUnits = IsCheckersVariant(variant)
            ? std::max(1, rawLoss / 100)
            : std::max(1, static_cast<int>(std::llround(rawLoss / 100.0)));
    }

    if (materialLossUnits > 0)
    {
        outWhy = L"-" + std::to_wstring(materialLossUnits) + L" material";
        return;
    }

    if (materialAvailable)
    {
        const int bestGain = std::max(0, bestFinalMaterial - baselineMaterial);
        const int playedGain = std::max(0, playedFinalMaterial - baselineMaterial);
        const int missedGain = std::max(0, bestGain - playedGain);
        if (missedGain > 0)
        {
            outWhy = L"missed +" + std::to_wstring(missedGain) + L" material";
            outLinePv = JoinMoveTokensAscii(bestLineMoves);
            return;
        }
    }

    // No forced mate or durable material swing: the blunder is positional.
    // Keep the punishment PV so the panel/export still shows how the position worsens.
    outWhy = L"positional";
}

bool ChessApp::ChesskitQualityTooWeakForBrilliant(const MoveQualityResult& quality)
{
    // Allow ?! / Inaccuracy moves to become Brilliant when the capture-path
    // sacrifice verification proves the tactic. Anything below ?! is still
    // too weak and cannot be upgraded.
    return quality.kind == MoveQualityKind::Mistake ||
        quality.kind == MoveQualityKind::Blunder ||
        quality.kind == MoveQualityKind::AnalysisUnavailable;
}

std::string ChessApp::ChesskitPieceTypeDebugName(PieceType type)
{
    switch (type)
    {
    case PieceType::King: return "King";
    case PieceType::Queen: return "Queen";
    case PieceType::Rook: return "Rook";
    case PieceType::Bishop: return "Bishop";
    case PieceType::Knight: return "Knight";
    case PieceType::Pawn: return "Pawn";
    default: return "Piece";
    }
}

std::string ChessApp::ChesskitColorDebugName(PieceColor color)
{
    switch (color)
    {
    case PieceColor::White: return "White";
    case PieceColor::Black: return "Black";
    default: return "Unknown";
    }
}

int ChessApp::ChesskitFullmoveNumberFromFen(const std::string& fen)
{
    std::istringstream stream(fen);
    std::string placement;
    std::string side;
    std::string castling;
    std::string ep;
    int halfmove = 0;
    int fullmove = 1;
    if (stream >> placement >> side >> castling >> ep >> halfmove >> fullmove)
        return std::max(1, fullmove);
    return 1;
}

std::string ChessApp::ChesskitBrilliantMoveLogContext(const std::string& beforeFen, const std::string& playedUci, PieceColor mover)
{
    const int fullmove = ChesskitFullmoveNumberFromFen(beforeFen);
    std::ostringstream out;
    out << "[Brilliant] move " << fullmove << (mover == PieceColor::Black ? "... " : ". ");

    Board beforeBoard{};
    PieceColor turn = PieceColor::White;
    Square enPassant{};
    const Square from = UciToSquare(playedUci, 0);
    if (from.valid() && ChesskitParseFenBoard(beforeFen, beforeBoard, turn, enPassant))
    {
        const Piece moving = beforeBoard[from.row][from.col];
        out << ChesskitColorDebugName(mover) << ' ' << ChesskitPieceTypeDebugName(moving.type) << ' ';
    }
    else
    {
        out << ChesskitColorDebugName(mover) << " move ";
    }

    out << (playedUci.empty() ? "(none)" : playedUci);
    return out.str();
}

std::string ChessApp::ChesskitAnalysisPvForDebug(const StockfishAnalysisResult& result)
{
    if (!result.lines.empty() && !result.lines[0].pv.empty())
        return result.lines[0].pv;
    return result.bestMove;
}

std::string ChessApp::ChesskitCompactMoveSequenceForWhy(const std::string& firstMove, const std::string& pv, int maxMoves)
{
    std::vector<std::string> moves;
    if (!firstMove.empty())
        moves.push_back(firstMove);

    const std::vector<std::string> pvMoves = SplitUciPvMoves(pv);
    for (const std::string& move : pvMoves)
    {
        if (static_cast<int>(moves.size()) >= maxMoves)
            break;
        if (move.empty())
            continue;
        moves.push_back(move);
    }

    std::ostringstream out;
    for (size_t i = 0; i < moves.size(); ++i)
    {
        if (i > 0)
            out << ' ';
        out << moves[i];
    }
    if (static_cast<int>(pvMoves.size()) + (firstMove.empty() ? 0 : 1) > maxMoves)
        out << " ...";
    return out.str();
}

std::wstring ChessApp::StripLeadingSeparatorForUi(std::wstring text)
{
    while (!text.empty() && (text.front() == L' ' || text.front() == L'|' || text.front() == L'-'))
        text.erase(text.begin());
    while (!text.empty() && text.front() == L' ')
        text.erase(text.begin());
    return text;
}

size_t ChessApp::FindStandaloneLineKeyword(const std::wstring& text, size_t start)
{
    for (size_t i = start; i + 4 <= text.size(); ++i)
    {
        if (std::towlower(text[i]) != L'l' ||
            std::towlower(text[i + 1]) != L'i' ||
            std::towlower(text[i + 2]) != L'n' ||
            std::towlower(text[i + 3]) != L'e')
        {
            continue;
        }

        const bool leftBoundary = i == 0 || !std::iswalnum(text[i - 1]);
        const size_t after = i + 4;
        const bool rightBoundary = after < text.size() && std::iswspace(text[after]);
        if (leftBoundary && rightBoundary)
            return i;
    }
    return std::wstring::npos;
}

std::string ChessApp::ChesskitBoolFlagText(bool value)
{
    return value ? "yes" : "no";
}

int ChessApp::ChesskitLineScoreForComparison(const StockfishAnalysisLine& line)
{
    return ScoreForComparison(line.hasMate, line.whiteMate, line.whiteScoreCp);
}

int ChessApp::ChesskitScoreForMover(int whiteScore, PieceColor mover)
{
    return mover == PieceColor::White ? whiteScore : -whiteScore;
}

bool ChessApp::ChesskitBrilliantBlockedByBetterEngineMove(
    const StockfishAnalysisResult& before,
    const StockfishAnalysisResult& after,
    PieceColor mover,
    const std::string& playedUci,
    std::wstring* note)
{
    if (!before.ok || !after.ok || playedUci.size() < 4)
        return false;

    std::string bestMove = before.bestMove;
    bool bestHasMate = before.hasMate;
    int bestWhiteMate = before.whiteMate;
    int bestWhiteScore = before.ScoreForComparisons();

    if (!before.lines.empty() && !before.lines[0].pv.empty())
    {
        bestMove = FirstMoveFromPv(before.lines[0].pv);
        bestHasMate = before.lines[0].hasMate;
        bestWhiteMate = before.lines[0].whiteMate;
        bestWhiteScore = ChesskitLineScoreForComparison(before.lines[0]);
    }

    if (bestMove.empty() || bestMove == playedUci)
        return false;

    const int playedWhiteScore = after.ScoreForComparisons();
    const int bestMoverScore = ChesskitScoreForMover(bestWhiteScore, mover);
    const int playedMoverScore = ChesskitScoreForMover(playedWhiteScore, mover);
    const int betterByCp = bestMoverScore - playedMoverScore;

    const bool bestIsMateForMover = ChesskitMateIsForMover(bestHasMate, bestWhiteMate, bestWhiteScore, mover);
    const bool playedIsMateForMover = ChesskitMateIsForMover(after.hasMate, after.whiteMate, after.whiteScoreCp, mover);

    // Stockfish can report nearly equal lines a few centipawns apart. Do not
    // let noise block a sacrifice/trap brilliant, but reject it when the
    // engine has a clearly better move or a forced mate that this move misses.
    constexpr int kBrilliantBetterMoveToleranceCp = 25;
    const bool missedForcedMate = bestIsMateForMover && !playedIsMateForMover;
    if (!missedForcedMate && betterByCp <= kBrilliantBetterMoveToleranceCp)
        return false;

    if (note)
    {
        *note += L" | brilliant blocked: engine prefers ";
        *note += Utf8ToWide(bestMove);
        if (missedForcedMate)
        {
            *note += L" with mate";
            if (bestWhiteMate != 0)
            {
                *note += L" in ";
                *note += std::to_wstring(std::abs(bestWhiteMate));
            }
        }
        else
        {
            *note += L" by ";
            *note += std::to_wstring(betterByCp);
            *note += L" cp";
        }
    }

    return true;
}

bool ChessApp::TryClassifyHangingAllCaptureTrapBrilliant(
    StockfishEngine* analysisEngine,
    const StockfishAnalysisResult& before,
    const StockfishAnalysisResult& after,
    const std::string& beforeFen,
    const std::string& afterFen,
    PieceColor mover,
    const std::string& playedUci,
    const EngineSettings& settings,
    bool fixedDepth,
    MoveQualityResult& quality,
    std::wstring* note,
    std::wstring* whyText)
{
    if (whyText)
        whyText->clear();

    const std::string logContext = ChesskitBrilliantMoveLogContext(beforeFen, playedUci, mover);
    auto logBrilliant = [&](const std::string& message) {
        AddDebugLogLine(logContext + " | " + message);
        };
    auto failBrilliant = [&](const std::string& reason) -> bool {
        logBrilliant("FAIL: " + reason);
        return false;
        };

    logBrilliant("checking brilliant candidate");

    if (!analysisEngine)
        return failBrilliant("analysis engine is not available");
    if (playedUci.size() < 4)
        return failBrilliant("played move UCI is invalid");
    if (quality.kind == MoveQualityKind::Brilliant)
        return failBrilliant("move is already marked Brilliant");

    Board afterBoard{};
    PieceColor sideToMove = PieceColor::White;
    Square enPassant{};
    if (!ChesskitParseFenBoard(afterFen, afterBoard, sideToMove, enPassant))
        return failBrilliant("could not parse after-move FEN");

    const Square target = UciToSquare(playedUci, 2);
    if (!target.valid())
        return failBrilliant("sacrificed target square is invalid");

    const Piece movedPiece = afterBoard[target.row][target.col];
    if (movedPiece.type == PieceType::None || movedPiece.color != mover)
        return failBrilliant("played piece is not on the target square after the move");

    const PieceColor opponent = mover == PieceColor::White ? PieceColor::Black : PieceColor::White;
    if (sideToMove != opponent)
        return failBrilliant("opponent is not side to move after the sacrifice");

    const bool sacrificeGivesCheck = IsKingInCheck(afterBoard, opponent);
    std::vector<std::string> legalRepliesAfterSacrifice;
    bool checkSacrificeOnlyLegalCapture = false;
    if (sacrificeGivesCheck)
    {
        legalRepliesAfterSacrifice = ChesskitLegalUciMovesFromBoard(afterBoard, opponent, enPassant);
        checkSacrificeOnlyLegalCapture =
            legalRepliesAfterSacrifice.size() == 1 &&
            UciMoveEndsOnSquare(legalRepliesAfterSacrifice.front(), target);

        std::ostringstream checkGate;
        checkGate << "check sacrifice gate: legal replies=" << legalRepliesAfterSacrifice.size()
            << ", only-capture=" << ChesskitBoolFlagText(checkSacrificeOnlyLegalCapture);
        if (!legalRepliesAfterSacrifice.empty())
            checkGate << ", reply=" << legalRepliesAfterSacrifice.front();
        logBrilliant(checkGate.str());
    }

    Board beforeBoard{};
    PieceColor beforeTurn = PieceColor::White;
    Square beforeEnPassant{};
    if (!ChesskitParseFenBoard(beforeFen, beforeBoard, beforeTurn, beforeEnPassant))
        return failBrilliant("could not parse before-move FEN");

    const Square source = UciToSquare(playedUci, 0);
    if (!source.valid())
        return failBrilliant("sacrificed source square is invalid");

    const Piece sacrificedSourcePiece = beforeBoard[source.row][source.col];
    if (sacrificedSourcePiece.type == PieceType::None || sacrificedSourcePiece.color != mover)
        return failBrilliant("could not identify sacrificed piece before the move");

    const int sacrificedSourceValue = ChesskitPieceUnitValue(sacrificedSourcePiece.type);
    if (sacrificedSourceValue <= 1)
    {
        std::ostringstream pawnSacrificeReason;
        pawnSacrificeReason << "sacrificed piece value must be greater than 1; "
            << ChesskitPieceTypeDebugName(sacrificedSourcePiece.type)
            << " value=" << sacrificedSourceValue;
        return failBrilliant(pawnSacrificeReason.str());
    }

    bool initialCapturedOpponentPiece = false;
    int initialMovingValue = 0;
    int initialCapturedValue = 0;
    PieceType initialCapturedType = PieceType::None;
    if (!ChesskitInitialMoveCaptureInfo(beforeFen, playedUci, mover, &initialCapturedOpponentPiece, &initialMovingValue, &initialCapturedValue, &initialCapturedType))
        return failBrilliant("could not inspect initial capture material");

    // Any move that captures enemy material is only a Brilliant sacrifice if
    // the moved/sacrificed piece is worth MORE than the piece it captured.
    // Equal or lower-value captures are trades/wins, not sacrifice brilliants.
    if (!checkSacrificeOnlyLegalCapture && initialCapturedOpponentPiece && initialMovingValue <= initialCapturedValue)
    {
        std::ostringstream tradeReason;
        tradeReason << "initial capture is not a sacrifice: moved value "
            << initialMovingValue << " <= captured value " << initialCapturedValue;
        return failBrilliant(tradeReason.str());
    }

    bool lowerValueCaptureSacrifice = false;
    bool pureHangingPiece = false;
    bool higherValueCapturableByLower = false;
    const bool normalSacrificeBait = ChesskitSacrificeBaitCandidate(beforeFen, afterFen, playedUci, mover, &lowerValueCaptureSacrifice, &pureHangingPiece, &higherValueCapturableByLower);
    if (!normalSacrificeBait && !checkSacrificeOnlyLegalCapture)
        return failBrilliant("move is not a lower-value sacrifice, undefended hanging-piece bait, higher-value piece capturable by lower material, or forced check capture sacrifice");

    {
        std::ostringstream flags;
        flags << "sacrifice flags: lower-value=" << ChesskitBoolFlagText(lowerValueCaptureSacrifice)
            << ", hanging=" << ChesskitBoolFlagText(pureHangingPiece)
            << ", higher-value-capturable-by-lower=" << ChesskitBoolFlagText(higherValueCapturableByLower)
            << ", forced-check-capture=" << ChesskitBoolFlagText(checkSacrificeOnlyLegalCapture);
        logBrilliant(flags.str());
    }

    const std::vector<std::string> captures = ChesskitPossibleCapturesOfTarget(afterBoard, target, opponent, enPassant);
    if (captures.empty())
        return failBrilliant("no opponent piece can capture the sacrificed piece");

    {
        std::ostringstream listedCaptures;
        listedCaptures << "candidate capture paths:";
        for (const std::string& captureUci : captures)
            listedCaptures << ' ' << captureUci;
        logBrilliant(listedCaptures.str());
    }

    std::vector<std::string> legalCaptures;
    for (const std::string& captureUci : captures)
    {
        Board captureBoard = afterBoard;
        Square captureEnPassant = enPassant;
        ChesskitApplyUciMoveToBoard(captureBoard, captureUci, captureEnPassant);
        if (IsKingInCheck(captureBoard, opponent))
        {
            logBrilliant("skip illegal capture path " + captureUci + ": capturer king would be in check");
            continue;
        }
        legalCaptures.push_back(captureUci);
    }

    if (legalCaptures.empty())
        return failBrilliant("all capture candidates were illegal; no legal capture path was checked");

    const bool topEngineSimpleSacrifice =
        quality.engineTopMove &&
        (lowerValueCaptureSacrifice || pureHangingPiece);

    if (topEngineSimpleSacrifice)
    {
        std::vector<std::string> topEngineLegalCaptures = legalCaptures;
        if (!checkSacrificeOnlyLegalCapture)
        {
            std::vector<std::string> unpinnedTopEngineCaptures;
            for (const std::string& captureUci : topEngineLegalCaptures)
            {
                std::string pinReason;
                if (ChesskitCaptureWouldUnpinHigherValuePiece(afterBoard, captureUci, mover, &pinReason))
                {
                    logBrilliant("skip top-engine sacrifice capture path " + captureUci + ": capturer is pinned to higher material" + (pinReason.empty() ? std::string{} : (" | " + pinReason)));
                    continue;
                }
                unpinnedTopEngineCaptures.push_back(captureUci);
            }
            topEngineLegalCaptures = unpinnedTopEngineCaptures;
        }

        if (topEngineLegalCaptures.empty())
            return failBrilliant("top-engine sacrifice relies only on capturers pinned to higher material");

        std::wstring materialDeficitReason;
        if (!ChesskitTopEngineSacrificeMainLineKeepsMoverBehindMaterial(afterFen, after, mover, &materialDeficitReason))
        {
            logBrilliant("skip top-engine sacrifice shortcut: " + WideToUtf8(materialDeficitReason));
        }
        else
        {
            std::wstring sacrificeKind;
            if (lowerValueCaptureSacrifice && pureHangingPiece)
                sacrificeKind = L"lower-value/hanging";
            else if (lowerValueCaptureSacrifice)
                sacrificeKind = L"lower-value";
            else
                sacrificeKind = L"hanging";

            std::wstring captureSummary = L"top engine move " + sacrificeKind + L" sacrifice";
            captureSummary += L" | ";
            captureSummary += materialDeficitReason;

            std::string topEnginePv;
            if (!after.lines.empty() && !after.lines[0].pv.empty())
                topEnginePv = after.lines[0].pv;
            const std::string compactSequence = ChesskitCompactMoveSequenceForWhy(
                topEnginePv.empty() ? after.bestMove : std::string{},
                topEnginePv,
                8);
            if (!compactSequence.empty())
            {
                captureSummary += L" | line ";
                captureSummary += Utf8ToWide(compactSequence);
            }

            quality.kind = MoveQualityKind::Brilliant;
            quality.trapSacrifice = true;

            if (note)
            {
                *note = L" | top-engine ";
                *note += sacrificeKind;
                *note += L" sacrifice verified ";
                *note += captureSummary;
            }
            if (whyText)
                *whyText = StripLeadingSeparatorForUi(captureSummary);

            logBrilliant("PASS: top engine move simple sacrifice classified as Brilliant | " + WideToUtf8(captureSummary));
            return true;
        }
    }

    std::vector<std::string> brilliantCaptures = legalCaptures;
    const int sacrificedValue = ChesskitPieceUnitValue(movedPiece.type);
    if (checkSacrificeOnlyLegalCapture)
    {
        brilliantCaptures.clear();
        brilliantCaptures.push_back(legalRepliesAfterSacrifice.front());
    }
    else if (!pureHangingPiece)
    {
        brilliantCaptures.clear();
        for (const std::string& captureUci : legalCaptures)
        {
            const int attackerValue = ChesskitCaptureAttackerValue(afterBoard, captureUci);
            if (attackerValue > 0 && attackerValue < sacrificedValue)
            {
                brilliantCaptures.push_back(captureUci);
            }
            else
            {
                std::ostringstream skipCapture;
                skipCapture << "skip defended-bait capture path " << captureUci
                    << ": attacker value " << attackerValue
                    << " is not lower than bait value " << sacrificedValue;
                logBrilliant(skipCapture.str());
            }
        }

        if (brilliantCaptures.empty())
            return failBrilliant("defended bait has no legal lower-value capturer; equal/higher-value captures are not Brilliant bait");
    }

    if (!checkSacrificeOnlyLegalCapture)
    {
        std::vector<std::string> unpinnedCaptures;
        for (const std::string& captureUci : brilliantCaptures)
        {
            std::string pinReason;
            if (ChesskitCaptureWouldUnpinHigherValuePiece(afterBoard, captureUci, mover, &pinReason))
            {
                logBrilliant("skip capture path " + captureUci + ": capturer is pinned to higher material" + (pinReason.empty() ? std::string{} : (" | " + pinReason)));
                continue;
            }
            unpinnedCaptures.push_back(captureUci);
        }
        brilliantCaptures = unpinnedCaptures;
        if (brilliantCaptures.empty())
            return failBrilliant("all capture paths rely on a capturer pinned to higher material");
    }

    {
        std::ostringstream verifiedCaptures;
        verifiedCaptures << "verified brilliant capture paths:";
        for (const std::string& captureUci : brilliantCaptures)
            verifiedCaptures << ' ' << captureUci;
        logBrilliant(verifiedCaptures.str());
    }

    const int materialBeforeInitialMove = ChesskitMaterialForMover(beforeBoard, mover);
    const int materialBeforeOpponentCapture = ChesskitMaterialForMover(afterBoard, mover);
    std::wstring captureSummary;
    bool verifiedByDeclinedLowerValueCapture = false;

    // Narrow declined-sacrifice branch: only for an actual higher-value piece
    // taking lower material. If the engine's best reply does NOT recapture
    // the sacrificed piece, the already-computed after-position PV may still
    // prove that declining loses forced mate, queen +2, or 5+ total material
    // including the initially captured piece. This intentionally does not
    // reintroduce the old generic decline check.
    if (lowerValueCaptureSacrifice && initialCapturedOpponentPiece && initialMovingValue > initialCapturedValue)
    {
        std::wstring declineOutcome;
        std::string declineMove;
        std::string declinePv;
        if (ChesskitAnalyzedDeclinedLowerValueCaptureHasBrilliantOutcome(
            afterFen,
            after,
            mover,
            materialBeforeInitialMove,
            brilliantCaptures,
            checkSacrificeOnlyLegalCapture ? 0 : 3,
            &declineOutcome,
            &declineMove,
            &declinePv))
        {
            verifiedByDeclinedLowerValueCapture = true;
            captureSummary = declineOutcome;
            const std::string declinedCompactSequence = ChesskitCompactMoveSequenceForWhy(
                declinePv.empty() ? declineMove : std::string{},
                declinePv,
                8);
            if (!declinedCompactSequence.empty())
            {
                captureSummary += L" | line ";
                captureSummary += Utf8ToWide(declinedCompactSequence);
            }

            std::ostringstream declinePass;
            declinePass << "PASS declined lower-value capture sacrifice";
            if (!declineOutcome.empty())
                declinePass << " | " << WideToUtf8(declineOutcome);
            if (!declinePv.empty())
                declinePass << " | pv " << declinePv;
            logBrilliant(declinePass.str());
        }
        else if (!declineOutcome.empty())
        {
            logBrilliant("declined lower-value capture branch did not pass: " + WideToUtf8(declineOutcome));
        }
    }

    if (!verifiedByDeclinedLowerValueCapture)
    {
        for (const std::string& captureUci : brilliantCaptures)
        {
            Board captureBoard = afterBoard;
            Square captureEnPassant = enPassant;
            ChesskitApplyUciMoveToBoard(captureBoard, captureUci, captureEnPassant);

            const std::string captureFen = ChesskitBuildFenFromBoard(captureBoard, mover, captureEnPassant, 0, 1);
            logBrilliant("checking capture path " + captureUci + " | fen " + captureFen);

            StockfishAnalysisResult captureAnalysis = AnalyzePositionWithPolicy(analysisEngine, captureFen, settings, 1, fixedDepth);
            const std::string capturePv = ChesskitAnalysisPvForDebug(captureAnalysis);
            if (captureAnalysis.engineError || captureAnalysis.timedOut || !captureAnalysis.ok)
            {
                if (note)
                {
                    *note += L" | brilliant blocked: could not verify capture ";
                    *note += Utf8ToWide(captureUci);
                }
                std::string reason = "capture path " + captureUci + " could not be verified by Stockfish";
                if (!captureAnalysis.errorLine.empty())
                    reason += " | engine: " + captureAnalysis.errorLine;
                return failBrilliant(reason);
            }

            std::wstring outcomeNote;
            if (!ChesskitAnalyzedCaptureContinuationHasBrilliantOutcome(
                captureFen,
                captureAnalysis,
                mover,
                materialBeforeOpponentCapture,
                checkSacrificeOnlyLegalCapture ? 0 : 3,
                &outcomeNote))
            {
                if (note)
                {
                    *note += L" | brilliant blocked: capture ";
                    *note += Utf8ToWide(captureUci);
                    if (!outcomeNote.empty())
                    {
                        *note += L" -> ";
                        *note += outcomeNote;
                    }
                }

                std::string reason = "capture path " + captureUci + " failed outcome check";
                if (!outcomeNote.empty())
                    reason += ": " + WideToUtf8(outcomeNote);
                if (!capturePv.empty())
                    reason += " | pv " + capturePv;
                return failBrilliant(reason);
            }

            std::ostringstream pathPass;
            pathPass << "PASS capture path " << captureUci;
            if (!outcomeNote.empty())
                pathPass << " -> " << WideToUtf8(outcomeNote);
            if (!capturePv.empty())
                pathPass << " | pv " << capturePv;
            logBrilliant(pathPass.str());

            if (!captureSummary.empty())
                captureSummary += L", ";
            captureSummary += Utf8ToWide(captureUci);
            if (!outcomeNote.empty())
            {
                captureSummary += L" -> ";
                captureSummary += outcomeNote;
            }
            const std::string compactSequence = ChesskitCompactMoveSequenceForWhy(captureUci, capturePv, 8);
            if (!compactSequence.empty())
            {
                captureSummary += L" | line ";
                captureSummary += Utf8ToWide(compactSequence);
            }
        }
    }

    if (ChesskitQualityTooWeakForBrilliant(quality))
    {
        if (note)
            *note += L" | brilliant blocked: move quality too low";
        return failBrilliant("base move quality is too low for Brilliant");
    }
    logBrilliant("PASS base move quality check");

    std::wstring betterMoveNote;
    if (!verifiedByDeclinedLowerValueCapture &&
        quality.kind != MoveQualityKind::Inaccuracy &&
        ChesskitBrilliantBlockedByBetterEngineMove(before, after, mover, playedUci, &betterMoveNote))
    {
        if (note && !betterMoveNote.empty())
            *note += betterMoveNote;
        std::string reason = "engine had a clearly better move";
        if (!betterMoveNote.empty())
            reason += ": " + WideToUtf8(betterMoveNote);
        return failBrilliant(reason);
    }
    if (verifiedByDeclinedLowerValueCapture)
        logBrilliant("PASS better-engine-move check skipped for verified declined lower-value capture sacrifice");
    else if (quality.kind == MoveQualityKind::Inaccuracy)
        logBrilliant("PASS better-engine-move check skipped for allowed ?! base quality");
    else
        logBrilliant("PASS better-engine-move check");

    quality.kind = MoveQualityKind::Brilliant;
    quality.trapSacrifice = true;
    if (note)
    {
        if (checkSacrificeOnlyLegalCapture)
            *note = L" | forced-check capture sacrifice verified ";
        else if (verifiedByDeclinedLowerValueCapture)
            *note = L" | declined lower-value capture sacrifice verified ";
        else if (lowerValueCaptureSacrifice && pureHangingPiece && higherValueCapturableByLower)
            *note = L" | lower-value/hanging/lower-capturer sacrifice verified ";
        else if (lowerValueCaptureSacrifice && pureHangingPiece)
            *note = L" | sacrifice/hanging captures verified ";
        else if (lowerValueCaptureSacrifice && higherValueCapturableByLower)
            *note = L" | lower-value/lower-capturer sacrifice verified ";
        else if (pureHangingPiece && higherValueCapturableByLower)
            *note = L" | hanging/lower-capturer sacrifice verified ";
        else if (lowerValueCaptureSacrifice)
            *note = L" | lower-value sacrifice captures verified ";
        else if (higherValueCapturableByLower)
            *note = L" | lower-value capturer sacrifice verified ";
        else
            *note = L" | hanging captures verified ";
        *note += captureSummary;
    }
    if (whyText)
    {
        *whyText = captureSummary;
        *whyText = StripLeadingSeparatorForUi(*whyText);
    }

    logBrilliant("PASS: classified as Brilliant | " + WideToUtf8(captureSummary));
    return true;
}
