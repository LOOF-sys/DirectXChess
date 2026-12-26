// Classifying moves and summing up a game: accuracy, estimated rating, counts.
//
// A move is judged by comparing the analysis of the position before it with the
// one after it, both at the same depth. Moves of a what-if line are classified
// the same way but never count towards the game.

#include "app/ChessApp.h"

int ChessApp::AnalysisLineCount() const
{
    return ReadIntEditNoWrite(linesCountEdit_, 1, 1, 256);
}

int ChessApp::AnalysisMultiPvCount() const
{
    return appMode_ == AppMode::AnalyzePosition || (appMode_ == AppMode::RemotePlay && RemoteShouldEvaluate())
        ? AnalysisLineCount()
        : 1;
}

bool ChessApp::IsMoveEvaluationEnabled() const
{
    return evaluateMovesCheck_ && UiIsChecked(evaluateMovesCheck_);
}

bool ChessApp::IsFullContinuousAnalysisEnabled() const
{
    return fullContinuousAnalysisCheck_ && UiIsChecked(fullContinuousAnalysisCheck_);
}

bool ChessApp::IsFixedDepthAnalysisEnabled() const
{
    return fixedDepthAnalysisCheck_ && UiIsChecked(fixedDepthAnalysisCheck_);
}

// ---------------------------------------------------------------------------
// Classifying moves
// ---------------------------------------------------------------------------

void ChessApp::KeepEvaluationWithMoves(const std::string& key, const StockfishAnalysisResult& result)
{
    // The graph, saved games and exports read evaluations from the moves.
    for (std::vector<MoveRecord>* moves : { &history_, &variationLine_ })
    {
        for (MoveRecord& move : *moves)
        {
            if (AnalysisKey(move.afterFen) == key)
                KeepEvaluation(move, result);
        }
    }
}

void ChessApp::KeepEvaluation(MoveRecord& move, const StockfishAnalysisResult& result)
{
    if (move.hasEval && result.reachedDepth <= move.evalDepth)
        return;
    move.hasEval = true;
    move.evalWhiteCp = result.whiteScoreCp;
    move.evalHasMate = result.hasMate;
    move.evalWhiteMate = result.whiteMate;
    move.evalDepth = result.reachedDepth;
    move.evalText = FormatEvalText(result);
}

void ChessApp::GradeOutstandingMoves()
{
    bool gameChanged = false;
    for (MoveRecord* move : MovesToGrade())
    {
        const bool inGame = !history_.empty() && move >= &history_.front() && move <= &history_.back();
        const size_t index = static_cast<size_t>(move - (inGame ? history_.data() : variationLine_.data()));
        const MoveRecord* previous = nullptr;
        if (index > 0)
            previous = move - 1;
        else if (!inGame)
        {
            // The first move of a what-if line follows a move of the game.
            const auto branch = std::find_if(history_.begin(), history_.end(),
                [move](const MoveRecord& played) { return played.afterFen == move->beforeFen; });
            if (branch != history_.end())
                previous = &*branch;
        }
        const bool book = inGame && !IsCheckersVariant(move->boardVariant) && IsMoveByBookIndex(static_cast<int>(index));
        if (GradeMove(*move, previous, book) && inGame)
            gameChanged = true;
    }
    if (gameChanged)
        UpdateReviewSummary();
}

bool ChessApp::GradeMove(MoveRecord& move, const MoveRecord* previous, bool book)
{
    const PositionAnalysis* before = FindAnalysis(move.beforeFen);
    const PositionAnalysis* after = FindAnalysis(move.afterFen);
    // The position may be known from before the game was loaded.
    if (after && after->Deepest())
        KeepEvaluation(move, *after->Deepest());
    if (!before || !after)
        return false;
    // A finished position is as good as any depth.
    constexpr int kAnyDepth = 1000;
    const int depth = std::min(before->finished ? kAnyDepth : before->Depth(), after->finished ? kAnyDepth : after->Depth());
    if (depth < AnalysisBaseDepth() || depth <= move.gradedDepth)
        return false;

    move.gradedDepth = depth;
    // Results from before the depth setting was lowered may all be deeper.
    const auto resultAt = [depth](const PositionAnalysis& analysis) {
        const StockfishAnalysisResult* result = analysis.At(depth);
        return result ? result : analysis.Deepest();
    };
    const StockfishAnalysisResult* best = resultAt(*before);
    const StockfishAnalysisResult* played = resultAt(*after);
    if (!best || !played)
    {
        // The engine cannot handle one of the positions.
        move.qualityKind = MoveQualityKind::AnalysisUnavailable;
        move.qualityText = MoveQualityKindText(move.qualityKind);
        return true;
    }

    const bool standard = !IsCheckersVariant(move.boardVariant);
    MoveQualityResult quality = standard
        ? EvaluateMoveQuality(*best, *played, move.mover, move.uci, move.beforeFen,
            previous ? previous->beforeFen : std::string(), previous ? previous->uci : std::string())
        : EvaluateVariantMoveQualitySimple(*best, *played, move.mover, move.uci, move.boardVariant);

    if (book)
    {
        quality = MoveQualityResult{};
        quality.kind = MoveQualityKind::ByTheBook;
    }
    else if (standard && !ChesskitQualityTooWeakForBrilliant(quality) &&
        IsPotentialBrilliantCandidateFromBoardOnly(move.beforeFen, move.afterFen, move.uci, move.mover))
    {
        // The engine still has to confirm that taking the piece loses.
        if (move.sacrifice == SacrificeCheck::None)
            move.sacrifice = SacrificeCheck::Pending;
        if (move.sacrifice == SacrificeCheck::Passed)
            quality.kind = MoveQualityKind::Brilliant;
    }
    quality.accuracyLoss = accuracy::Loss(
        MoverScore(best->hasMate, best->whiteMate, best->whiteScoreCp, move.mover),
        MoverScore(played->hasMate, played->whiteMate, played->whiteScoreCp, move.mover));
    ApplyQuality(move, quality);

    move.analysisEngineName = SelectedAnalysisEngineDisplayName();
    BuildBlunderExplanation(move.boardVariant, move.beforeFen, move.afterFen, move.uci, move.mover, *best, *played,
        move.materialBefore, move.materialAfter, quality, move.blunderWhyText, move.blunderLinePv);

    move.topLineTexts.clear();
    move.topLinePvs.clear();
    for (const StockfishAnalysisLine& line : best->lines)
    {
        if (line.pv.empty() || static_cast<int>(move.topLinePvs.size()) >= AnalysisLineCount())
            break;
        move.topLineTexts.push_back(FormatAnalysisLineText(line));
        move.topLinePvs.push_back(line.pv);
    }
    move.hasTopLines = !move.topLinePvs.empty();
    move.topLinesDepth = best->reachedDepth;
    move.bestMoveUci = best->bestMove;
    move.hasSuggestedArrow = !quality.engineTopMove && !best->bestMove.empty() &&
        !VariantMoveTextEqual(best->bestMove, move.uci, move.boardVariant) &&
        TryVariantMoveEndpoints(best->bestMove, move.boardVariant, move.suggestedArrowFrom, move.suggestedArrowTo);
    move.suggestedArrowDepth = move.hasSuggestedArrow ? best->reachedDepth : 0;
    return true;
}

void ChessApp::ApplyQuality(MoveRecord& move, const MoveQualityResult& quality)
{
    move.qualityKind = quality.kind;
    move.engineTopMove = quality.engineTopMove;
    move.hasQualityMarker = quality.kind != MoveQualityKind::None && quality.kind != MoveQualityKind::AnalysisUnavailable;
    move.qualityText = FormatMoveQualityText(quality);
    if (quality.kind != MoveQualityKind::Brilliant)
        move.brilliantWhyText.clear();
    move.hasAccuracyLoss = move.hasQualityMarker;
    move.accuracyLossCp = AccuracySummaryLossCp(quality.lossCp);
    move.winPercentageLoss = quality.winPercentageLoss;
    move.accuracyLoss = quality.accuracyLoss;
}

accuracy::Score ChessApp::MoverScore(bool hasMate, int whiteMate, int whiteScoreCp, PieceColor mover)
{
    const int white = hasMate ? WhiteMateOutcomeSign(true, whiteMate, whiteScoreCp) : whiteScoreCp;
    return accuracy::Score{ mover == PieceColor::White ? white : -white, hasMate };
}

MoveQualityResult ChessApp::QualityFromRecord(const MoveRecord& move)
{
    MoveQualityResult quality;
    quality.kind = move.qualityKind;
    quality.engineTopMove = move.engineTopMove;
    quality.lossCp = move.accuracyLossCp;
    quality.winPercentageLoss = move.winPercentageLoss;
    quality.accuracyLoss = move.accuracyLoss;
    return quality;
}

void ChessApp::ApplySacrificeVerdict(const AnalysisReply& reply)
{
    const bool brilliant = reply.request.quality.kind == MoveQualityKind::Brilliant;
    bool gameChanged = false;
    for (std::vector<MoveRecord>* moves : { &history_, &variationLine_ })
    {
        for (MoveRecord& move : *moves)
        {
            if (move.sacrifice != SacrificeCheck::Pending || move.uci != reply.request.uci || move.beforeFen != reply.request.beforeFen)
                continue;
            move.sacrifice = brilliant ? SacrificeCheck::Passed : SacrificeCheck::Failed;
            if (!brilliant)
                continue;
            MoveQualityResult quality = QualityFromRecord(move);
            quality.kind = MoveQualityKind::Brilliant;
            ApplyQuality(move, quality);
            move.brilliantWhyText = reply.brilliantWhyText;
            gameChanged = gameChanged || moves == &history_;
        }
    }
    if (gameChanged)
        UpdateReviewSummary();
}

// ---------------------------------------------------------------------------
// The game as a whole
// ---------------------------------------------------------------------------

int ChessApp::AccuracySummaryLossCp(int lossCp)
{
    // Mates are scored near +/-100000 for ordering. One missed mate must not
    // drown everything else in the average loss.
    return ClampInt(lossCp, 0, 600);
}

void ChessApp::UpdateReviewSummary()
{
    // Always computed from scratch from the moves of the game, so nothing that
    // happens on the board can leave the numbers half-updated.
    review_ = ReviewSummary{};
    std::vector<double> whiteLosses;
    std::vector<double> blackLosses;
    for (const MoveRecord& move : history_)
    {
        const bool white = move.mover == PieceColor::White;
        ReviewSummary::Side& side = white ? review_.white : review_.black;
        if (const int index = QualityStatsIndex(move.qualityKind); index >= 0)
            ++side.counts[static_cast<size_t>(index)];
        if (move.hasAccuracyLoss)
        {
            (white ? whiteLosses : blackLosses).push_back(move.accuracyLoss);
            ++side.moves;
            side.averageLossCp += move.accuracyLossCp;
        }
    }
    for (const bool white : { true, false })
    {
        ReviewSummary::Side& side = white ? review_.white : review_.black;
        if (side.moves == 0)
            continue;
        side.averageLossCp /= side.moves;
        side.accuracy = accuracy::OfGame(white ? whiteLosses : blackLosses);
        side.elo = accuracy::EstimatedElo(side.accuracy, side.moves);
    }
}

ReviewProgressView ChessApp::CurrentReviewProgress() const
{
    ReviewProgressView view;
    if (!GradesMoves() || history_.empty())
        return view;
    if (appMode_ == AppMode::AnalyzePosition && !IsFullContinuousAnalysisEnabled())
        return view;
    const int base = AnalysisBaseDepth();
    view.total = static_cast<int>(history_.size());
    view.depth = base;
    int shallowest = 0;
    for (const MoveRecord& move : history_)
    {
        if (move.gradedDepth >= base)
        {
            ++view.done;
            if (shallowest == 0 || move.gradedDepth < shallowest)
                shallowest = move.gradedDepth;
        }
    }
    view.active = view.done < view.total;
    if (!view.active)
        view.depth = shallowest;
    return view;
}
