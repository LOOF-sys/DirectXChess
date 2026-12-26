// Move-quality classification (Chesskit-style win-percentage model).

#include "app/ChessApp.h"

std::wstring ChessApp::FormatEvalText(const StockfishAnalysisResult& result)
{
    if (!result.ok)
        return L"...";
    if (result.hasMate)
        return FormatMateEvaluationText(result.whiteMate, result.whiteScoreCp);

    const int cp = result.whiteScoreCp;
    std::wostringstream out;
    if (cp > 0)
        out << L"W +" << std::fixed << std::setprecision(2) << (static_cast<double>(cp) / 100.0);
    else if (cp < 0)
        out << L"B +" << std::fixed << std::setprecision(2) << (static_cast<double>(-cp) / 100.0);
    else
        out << L"0.00";
    return out.str();
}

std::wstring ChessApp::FormatAnalysisLineText(const StockfishAnalysisLine& line)
{
    std::wostringstream out;
    out << line.multipv << L") ";
    if (line.hasMate)
    {
        out << FormatMateEvaluationText(line.whiteMate, line.whiteScoreCp);
    }
    else
    {
        const double pawns = static_cast<double>(std::abs(line.whiteScoreCp)) / 100.0;
        out << (line.whiteScoreCp >= 0 ? L"W +" : L"B +") << std::fixed << std::setprecision(2) << pawns;
    }
    out << L"   " << Utf8ToWide(line.pv);
    return out.str();
}

std::wstring ChessApp::FormatAnalysisLineText(const StockfishSearchLine& line)
{
    std::wostringstream out;
    out << line.multipv << L") ";
    if (line.hasMate)
    {
        out << FormatMateEvaluationText(line.whiteMate, line.whiteScoreCp);
    }
    else
    {
        const double pawns = static_cast<double>(std::abs(line.whiteScoreCp)) / 100.0;
        out << (line.whiteScoreCp >= 0 ? L"W +" : L"B +") << std::fixed << std::setprecision(2) << pawns;
    }
    out << L"   " << Utf8ToWide(line.pv);
    return out.str();
}

std::string ChessApp::FirstMoveFromPv(const std::string& pv)
{
    std::istringstream stream(pv);
    std::string first;
    stream >> first;
    return first;
}

int ChessApp::ScoreForComparison(bool hasMate, int whiteMate, int whiteScoreCp)
{
    if (!hasMate)
        return whiteScoreCp;

    const int sign = WhiteMateOutcomeSign(true, whiteMate, whiteScoreCp);
    const int distance = std::min(80, std::abs(whiteMate));
    return sign * (100000 - distance * 1000);
}

MoveQualityKind ChessApp::ChesskitBasicClassification(double winPercentageDiffForMover)
{
    // Ported from Chesskit getMoveBasicClassification:
    // diff < -20 blunder, < -10 mistake, < -5 inaccuracy,
    // < -2 okay, otherwise excellent.
    if (winPercentageDiffForMover < -20.0)
        return MoveQualityKind::Blunder;
    if (winPercentageDiffForMover < -10.0)
        return MoveQualityKind::Mistake;
    if (winPercentageDiffForMover < -5.0)
        return MoveQualityKind::Inaccuracy;
    if (winPercentageDiffForMover < -2.0)
        return MoveQualityKind::Good; // Chesskit Okay
    return MoveQualityKind::Excellent;
}

std::wstring ChessApp::FormatSearchEvalText(bool hasScore, bool hasMate, int whiteMate, int whiteScoreCp)
{
    if (!hasScore)
        return L"...";

    if (hasMate)
        return FormatMateEvaluationText(whiteMate, whiteScoreCp);

    std::wostringstream out;
    if (whiteScoreCp > 0)
        out << L"W +" << std::fixed << std::setprecision(2) << (static_cast<double>(whiteScoreCp) / 100.0);
    else if (whiteScoreCp < 0)
        out << L"B +" << std::fixed << std::setprecision(2) << (static_cast<double>(-whiteScoreCp) / 100.0);
    else
        out << L"0.00";
    return out.str();
}

double ChessApp::ChesskitWinPercentageFromCp(int cp)
{
    const int clamped = ClampInt(cp, -1000, 1000);
    constexpr double kMultiplier = -0.00368208;
    const double winChances = 2.0 / (1.0 + std::exp(kMultiplier * static_cast<double>(clamped))) - 1.0;
    return 50.0 + 50.0 * winChances;
}

double ChessApp::ChesskitApproxWinPercentageLossFromCpLoss(int lossCp)
{
    const int clampedLoss = ClampInt(std::max(0, lossCp), 0, 1000);
    return std::max(0.0, ChesskitWinPercentageFromCp(0) - ChesskitWinPercentageFromCp(-clampedLoss));
}

MoveQualityKind ChessApp::MoveQualityKindFromLoss(int lossCp, bool engineTopMove)
{
    // Compatibility path for places that can only compare raw engine-search
    // line loss, not a full before/after position pair. Keep it Chesskit-like
    // by converting the centipawn loss into the same win-percentage-loss
    // thresholds used by ChesskitBasicClassification.
    if (engineTopMove)
        return MoveQualityKind::Best;

    const double winPercentageLoss = ChesskitApproxWinPercentageLossFromCpLoss(lossCp);
    return ChesskitBasicClassification(-winPercentageLoss);
}

double ChessApp::ChesskitLineWinPercentage(bool hasMate, int whiteMate, int whiteScoreCp)
{
    if (hasMate)
    {
        const int sign = WhiteMateOutcomeSign(true, whiteMate, whiteScoreCp);
        return sign > 0 ? 100.0 : (sign < 0 ? 0.0 : 50.0);
    }
    return ChesskitWinPercentageFromCp(whiteScoreCp);
}

double ChessApp::ChesskitLineWinPercentage(const StockfishAnalysisLine& line)
{
    return ChesskitLineWinPercentage(line.hasMate, line.whiteMate, line.whiteScoreCp);
}

double ChessApp::ChesskitPositionWinPercentage(const StockfishAnalysisResult& position)
{
    if (!position.lines.empty() && !position.lines[0].pv.empty())
        return ChesskitLineWinPercentage(position.lines[0]);
    return ChesskitLineWinPercentage(position.hasMate, position.whiteMate, position.whiteScoreCp);
}

bool ChessApp::TryGetChesskitAlternativeLineWinPercentage(const StockfishAnalysisResult& before, const std::string& playedUci, double& outWinPercentage)
{
    for (const StockfishAnalysisLine& line : before.lines)
    {
        if (line.pv.empty())
            continue;
        if (FirstMoveFromPv(line.pv) == playedUci)
            continue;
        outWinPercentage = ChesskitLineWinPercentage(line);
        return true;
    }
    return false;
}

int ChessApp::ChesskitMoveAccuracyLossCp(const StockfishAnalysisResult& before, const StockfishAnalysisResult& after, PieceColor mover)
{
    const int beforeWhite = before.ScoreForComparisons();
    const int afterWhite = after.ScoreForComparisons();
    const int beforeMover = mover == PieceColor::White ? beforeWhite : -beforeWhite;
    const int afterMover = mover == PieceColor::White ? afterWhite : -afterWhite;
    return std::max(0, beforeMover - afterMover);
}

int ChessApp::ChesskitMoveEvalGainCp(const StockfishAnalysisResult& before, const StockfishAnalysisResult& after, PieceColor mover)
{
    const int beforeWhite = before.ScoreForComparisons();
    const int afterWhite = after.ScoreForComparisons();
    const int beforeMover = mover == PieceColor::White ? beforeWhite : -beforeWhite;
    const int afterMover = mover == PieceColor::White ? afterWhite : -afterWhite;
    return afterMover - beforeMover;
}

bool ChessApp::ChesskitTopEngineMoveIsPerfectByEvalGain(const StockfishAnalysisResult& before, const StockfishAnalysisResult& after, PieceColor mover, bool engineTopMove)
{
    if (!engineTopMove)
        return false;

    // Getting one move closer to a mate that is already on the board is no gain.
    if (before.hasMate && after.hasMate &&
        WhiteMateOutcomeSign(true, before.whiteMate, before.whiteScoreCp) == WhiteMateOutcomeSign(true, after.whiteMate, after.whiteScoreCp))
        return false;

    return ChesskitMoveEvalGainCp(before, after, mover) >= kPerfectTopEngineMoveEvalGainCp;
}

MoveQualityResult ChessApp::EvaluateMoveQuality(const StockfishAnalysisResult& before, const StockfishAnalysisResult& after, PieceColor mover, const std::string& playedUci, const std::string& beforeFen, const std::string& fenTwoMovesAgo, const std::string& previousUci)
{
    MoveQualityResult result{};
    if (!before.ok || !after.ok)
    {
        result.kind = MoveQualityKind::AnalysisUnavailable;
        return result;
    }

    result.lossCp = ChesskitMoveAccuracyLossCp(before, after, mover);
    result.engineTopMove = (!before.bestMove.empty() && before.bestMove == playedUci) ||
        (!before.lines.empty() && FirstMoveFromPv(before.lines[0].pv) == playedUci);

    const double lastPositionWinPercentage = ChesskitPositionWinPercentage(before);
    const double positionWinPercentage = ChesskitPositionWinPercentage(after);
    const bool isWhiteMove = mover == PieceColor::White;
    const double winPercentageDiff = (positionWinPercentage - lastPositionWinPercentage) * (isWhiteMove ? 1.0 : -1.0);

    result.beforeWinPercentage = lastPositionWinPercentage;
    result.afterWinPercentage = positionWinPercentage;
    result.winPercentageLoss = std::max(0.0, -winPercentageDiff);

    double alternativeWinPercentage = 0.0;
    result.hasAlternative = TryGetChesskitAlternativeLineWinPercentage(before, playedUci, alternativeWinPercentage);
    result.alternativeWinPercentage = result.hasAlternative ? alternativeWinPercentage : 50.0;

    if (ChesskitTopEngineMoveIsPerfectByEvalGain(before, after, mover, result.engineTopMove))
    {
        result.kind = MoveQualityKind::Great; // Perfect: top engine move improves eval by >= 125 cp
        return result;
    }

    if (ChesskitIsPerfectMove(
        lastPositionWinPercentage,
        positionWinPercentage,
        isWhiteMove,
        result.hasAlternative,
        alternativeWinPercentage,
        fenTwoMovesAgo,
        previousUci,
        playedUci))
    {
        result.kind = MoveQualityKind::Great; // Chesskit Perfect
        return result;
    }

    if (result.engineTopMove)
    {
        result.kind = MoveQualityKind::Best;
        return result;
    }

    result.kind = ChesskitBasicClassification(winPercentageDiff);
    return result;
}

MoveQualityResult ChessApp::EvaluateVariantMoveQualitySimple(
    const StockfishAnalysisResult& before,
    const StockfishAnalysisResult& playedResult,
    PieceColor mover,
    const std::string& playedMove,
    BoardVariant variant)
{
    MoveQualityResult quality{};
    if (!before.ok || !playedResult.ok)
    {
        quality.kind = MoveQualityKind::AnalysisUnavailable;
        return quality;
    }

    std::string topMove = before.bestMove;
    if (!before.lines.empty() && !before.lines.front().pv.empty())
    {
        const std::string pvFirst = FirstMoveFromPv(before.lines.front().pv);
        if (!pvFirst.empty())
            topMove = pvFirst;
    }
    quality.engineTopMove = !topMove.empty() &&
        VariantMoveTextEqual(topMove, playedMove, variant);

    int bestWhiteScore = before.ScoreForComparisons();
    if (!before.lines.empty())
    {
        const StockfishAnalysisLine& line = before.lines.front();
        if (!line.pv.empty())
            bestWhiteScore = ScoreForComparison(line.hasMate, line.whiteMate, line.whiteScoreCp);
    }
    const int playedWhiteScore = playedResult.ScoreForComparisons();
    const int bestMoverScore = mover == PieceColor::White ? bestWhiteScore : -bestWhiteScore;
    const int playedMoverScore = mover == PieceColor::White ? playedWhiteScore : -playedWhiteScore;
    quality.lossCp = quality.engineTopMove ? 0 : std::max(0, bestMoverScore - playedMoverScore);
    quality.winPercentageLoss = ChesskitApproxWinPercentageLossFromCpLoss(quality.lossCp);
    quality.kind = MoveQualityKindFromLoss(quality.lossCp, quality.engineTopMove);
    return quality;
}

bool ChessApp::IsPotentialBrilliantCandidateFromBoardOnly(const std::string& beforeFen, const std::string& afterFen, const std::string& playedUci, PieceColor mover)
{
    return ChesskitSacrificeBaitCandidate(beforeFen, afterFen, playedUci, mover);
}

std::wstring ChessApp::MoveQualityKindText(MoveQualityKind kind)
{
    switch (kind)
    {
    case MoveQualityKind::ByTheBook: return L"Opening";
    case MoveQualityKind::Brilliant: return L"Brilliant";
    case MoveQualityKind::Best: return L"Best";
    case MoveQualityKind::Excellent: return L"Excellent";
    case MoveQualityKind::Great: return L"Perfect";
    case MoveQualityKind::Good: return L"Okay";
    case MoveQualityKind::Inaccuracy: return L"Inaccuracy";
    case MoveQualityKind::Mistake: return L"Mistake";
    case MoveQualityKind::Blunder: return L"Blunder";
    case MoveQualityKind::AnalysisUnavailable: return L"Analysis unavailable";
    default: return L"";
    }
}

std::wstring ChessApp::FormatMoveQualityText(const MoveQualityResult& result)
{
    std::wstring label = MoveQualityKindText(result.kind);
    if (result.kind == MoveQualityKind::AnalysisUnavailable ||
        result.kind == MoveQualityKind::ByTheBook)
    {
        return label;
    }

    std::wostringstream out;
    out << label
        << L" (lost "
        << std::fixed << std::setprecision(2) << result.winPercentageLoss
        << L"% win chance, "
        << result.lossCp << L" cp";
    if (result.engineTopMove)
        out << L", engine top move";
    if (result.trapSacrifice)
        out << L", trap sacrifice";
    out << L")";
    return out.str();
}

std::string ChessApp::FenBoardAndSideKey(const std::string& fen)
{
    std::istringstream input(fen);
    std::string board;
    std::string side;
    input >> board >> side;
    if (board.empty())
        return {};
    if (side.empty())
        side = "w";
    return board + " " + side;
}

std::string ChessApp::FenBoardKey(const std::string& fen)
{
    std::istringstream input(fen);
    std::string board;
    input >> board;
    return board;
}

