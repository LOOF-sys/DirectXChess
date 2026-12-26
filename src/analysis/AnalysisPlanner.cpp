// Decides what the analysis engine works on and stores what it finds.
//
// There is a single background search at a time. RefreshAnalysis() compares it
// with what the current state calls for (the position on the board, the moves to
// classify) and replaces it if something more urgent turned up. It is called
// after every change and by the UI timer, so no other code has to start, stop
// or invalidate searches. Results are kept per position and never thrown away.

#include "app/ChessApp.h"

namespace
{
    constexpr int kMaxAnalysisDepth = 60;
    constexpr int kDeepeningStep = 2;
    constexpr int kShownPositionLead = 6;     // how far the shown position may run ahead of the game
    constexpr int kFirstShownDepth = 10;      // shallower depths only fill a longer wait
    constexpr DWORD kShallowDepthsAfterMs = 120;
    constexpr int kUnlimitedDepth = 1000;     // depth of a position that is fully explored
    constexpr int kMaxFailuresPerPosition = 2;

    enum Priority
    {
        kShownPosition,
        kShownMove,
        kGameReview,
        kDeepenShownPosition,
        kDeepenGame
    };

    int EffectiveDepth(const PositionAnalysis* analysis)
    {
        if (!analysis)
            return 0;
        return analysis->finished ? kUnlimitedDepth : analysis->Depth();
    }

    bool NeedsSearch(const PositionAnalysis* analysis, int depth, int lines)
    {
        if (!analysis)
            return true;
        return !analysis->finished && (analysis->Depth() < depth || analysis->lines < lines);
    }
}

void PositionAnalysis::Store(const StockfishAnalysisResult& result, int keepFromDepth)
{
    const int depth = result.reachedDepth;
    // Shallow results only bridge the time until a proper one arrives.
    byDepth.erase(byDepth.begin(), byDepth.lower_bound(std::min(depth, keepFromDepth)));
    // Older depths are only needed for comparisons, not for display.
    if (!byDepth.empty() && depth > byDepth.rbegin()->first)
    {
        std::vector<StockfishAnalysisLine>& older = byDepth.rbegin()->second.lines;
        if (older.size() > 3)
            older.resize(3);
    }
    byDepth[depth] = result;
}

// ---------------------------------------------------------------------------
// What the current state calls for
// ---------------------------------------------------------------------------

std::string ChessApp::DisplayedFen() const
{
    if (!variationActive_ && IsViewingHistory() && !history_.empty())
    {
        if (viewedPly_ <= 0)
            return history_.front().beforeFen;
        if (viewedPly_ <= static_cast<int>(history_.size()))
            return history_[static_cast<size_t>(viewedPly_ - 1)].afterFen;
    }
    return BuildFen();
}

std::string ChessApp::AnalysisKey(const std::string& fen) const
{
    // What the engine is told, which is also what the results are stored under.
    return fen;
}

const PositionAnalysis* ChessApp::FindAnalysis(const std::string& fen) const
{
    const auto found = positionAnalyses_.find(AnalysisKey(fen));
    return found == positionAnalyses_.end() ? nullptr : &found->second;
}

int ChessApp::AnalysisBaseDepth() const
{
    return PositiveSearchDepth(ReadDepthEditForEngine(UseSecondaryForAnalysisSelection() ? secondaryDepthEdit_ : depthEdit_));
}

bool ChessApp::GradesMoves() const
{
    if (FogHidesPieces())
        return false;
    if (appMode_ == AppMode::RemotePlay)
        return RemoteShouldEvaluate();
    return IsMoveEvaluationEnabled() && (appMode_ == AppMode::AnalyzePosition ||
        appMode_ == AppMode::PlayStockfish || appMode_ == AppMode::EngineVsEngine);
}

bool ChessApp::AnalysisEngineWanted() const
{
    // An evaluation would give away what the fog hides.
    if (FogHidesPieces())
        return false;
    switch (appMode_)
    {
    case AppMode::AnalyzePosition:
    case AppMode::PlayStockfish:
        return true;
    case AppMode::EngineVsEngine:
        // The playing engines evaluate every position themselves; a third
        // search would only take processor time away from them.
        return GradesMoves();
    case AppMode::RemotePlay:
        return RemoteShouldEvaluate();
    default:
        return false;
    }
}

bool ChessApp::ShownPositionWanted() const
{
    if (appMode_ == AppMode::AnalyzePosition || IsViewingHistory())
        return true;
    // While the opponent is thinking, leave the processor to it.
    if (appMode_ == AppMode::PlayStockfish)
        return GradesMoves() || gameOver_ || currentTurn_ == playerColor_;
    if (appMode_ == AppMode::RemotePlay)
        return !ShouldReuseRemoteEngineMoveSearchForEval();
    return true;
}

const MoveRecord* ChessApp::DisplayedMove() const
{
    if (variationActive_)
    {
        return variationPly_ > 0 && variationPly_ <= static_cast<int>(variationLine_.size())
            ? &variationLine_[static_cast<size_t>(variationPly_ - 1)] : nullptr;
    }
    if (history_.empty())
        return nullptr;
    if (!IsViewingHistory())
        return &history_.back();
    return viewedPly_ > 0 && viewedPly_ <= static_cast<int>(history_.size())
        ? &history_[static_cast<size_t>(viewedPly_ - 1)] : nullptr;
}

std::vector<MoveRecord*> ChessApp::MovesToGrade()
{
    std::vector<MoveRecord*> moves;
    // The move that led to the shown position comes first.
    MoveRecord* shown = const_cast<MoveRecord*>(DisplayedMove());
    // Moves tried out in a what-if line are always classified.
    if (variationActive_)
    {
        if (shown)
            moves.push_back(shown);
        for (int i = 0; i + 1 < variationPly_ && i < static_cast<int>(variationLine_.size()); ++i)
            moves.push_back(&variationLine_[static_cast<size_t>(i)]);
    }
    if (!GradesMoves())
        return moves;
    if (!variationActive_ && shown)
        moves.push_back(shown);
    if (appMode_ != AppMode::AnalyzePosition || IsFullContinuousAnalysisEnabled())
    {
        for (MoveRecord& move : history_)
        {
            if (&move != shown)
                moves.push_back(&move);
        }
    }
    return moves;
}

std::optional<AnalysisRequest> ChessApp::PlanAnalysis()
{
    if (!AnalysisEngineWanted() || enginesPaused_ || !AnalysisSelectionSupportsBoardVariant(boardVariant_))
        return std::nullopt;

    const int base = AnalysisBaseDepth();
    const int lines = AnalysisMultiPvCount();
    const auto find = [this](const std::string& key) -> const PositionAnalysis* {
        const auto found = positionAnalyses_.find(key);
        return found == positionAnalyses_.end() ? nullptr : &found->second;
    };
    const auto search = [&](const std::string& key, int depth, int priority) {
        AnalysisRequest request;
        request.position = key;
        request.depth = depth;
        request.lines = lines;
        request.priority = priority;
        return request;
    };

    const std::string shown = AnalysisKey(DisplayedFen());
    const bool wantShown = ShownPositionWanted() && IsSearchablePosition(shown);
    if (wantShown && NeedsSearch(find(shown), base, lines))
        return search(shown, base, kShownPosition);

    const MoveRecord* shownMove = DisplayedMove();
    const std::vector<MoveRecord*> moves = MovesToGrade();
    int slowestDepth = kMaxAnalysisDepth;
    std::string slowest;
    for (MoveRecord* move : moves)
    {
        const int priority = move == shownMove ? kShownMove : kGameReview;
        for (const std::string* fen : { &move->beforeFen, &move->afterFen })
        {
            const std::string key = AnalysisKey(*fen);
            const PositionAnalysis* analysis = find(key);
            if (!analysis && !IsSearchablePosition(key))
            {
                // Free play and the editor allow boards that no engine understands.
                move->gradedDepth = kUnlimitedDepth;
                move->qualityKind = MoveQualityKind::AnalysisUnavailable;
                break;
            }
            // A move that was graded in an earlier session needs no search.
            if (move->gradedDepth < base && NeedsSearch(analysis, base, lines))
                return search(key, base, priority);
            if (key != shown && EffectiveDepth(analysis) < slowestDepth)
            {
                slowestDepth = EffectiveDepth(analysis);
                slowest = key;
            }
        }
        if (move->sacrifice == SacrificeCheck::Pending)
        {
            const PositionAnalysis* before = find(AnalysisKey(move->beforeFen));
            const PositionAnalysis* after = find(AnalysisKey(move->afterFen));
            const StockfishAnalysisResult* beforeResult = before ? before->At(move->gradedDepth) : nullptr;
            const StockfishAnalysisResult* afterResult = after ? after->At(move->gradedDepth) : nullptr;
            if (!beforeResult || !afterResult)
            {
                move->sacrifice = SacrificeCheck::None;
                continue;
            }
            AnalysisRequest request = search(AnalysisKey(move->afterFen), base, priority);
            request.kind = AnalysisRequest::Kind::Sacrifice;
            request.beforeFen = move->beforeFen;
            request.afterFen = move->afterFen;
            request.uci = move->uci;
            request.mover = move->mover;
            request.before = *beforeResult;
            request.after = *afterResult;
            request.quality = QualityFromRecord(*move);
            return request;
        }
    }

    // Everything has been searched once. In Analysis mode keep going deeper: the
    // shown position first, but not so far ahead that the game never gets a turn.
    if (appMode_ != AppMode::AnalyzePosition || IsFixedDepthAnalysisEnabled())
        return std::nullopt;
    const int shownDepth = slowest.empty() ? kMaxAnalysisDepth
        : std::min(kMaxAnalysisDepth, std::max(base, slowestDepth) + kShownPositionLead);
    if (wantShown && NeedsSearch(find(shown), shownDepth, lines))
        return search(shown, shownDepth, kDeepenShownPosition);
    if (!slowest.empty())
        return search(slowest, std::min(kMaxAnalysisDepth, std::max(base, slowestDepth + kDeepeningStep)), kDeepenGame);
    return std::nullopt;
}

bool ChessApp::AnalysisStillWanted(const AnalysisRequest& request)
{
    if (request.position == AnalysisKey(DisplayedFen()))
        return true;
    for (const MoveRecord* move : MovesToGrade())
    {
        if (AnalysisKey(move->beforeFen) == request.position || AnalysisKey(move->afterFen) == request.position)
            return true;
    }
    return false;
}

// ---------------------------------------------------------------------------
// Running it
// ---------------------------------------------------------------------------

void ChessApp::RefreshAnalysis()
{
    if (closing_.load())
        return;

    UpdateShownEvaluation();

    if (fullEngineRestartPending_ || analysisEngineRestartPending_)
    {
        StopAnalysisSearch();
        return;
    }
    if (analysisEngineReady_ && !analysisEngine_.IsRunning())
    {
        OnAnalysisEngineFailure(L"the analysis engine stopped running");
        return;
    }
    if (!AnalysisEngineReady())
        return;

    GradeOutstandingMoves();
    const std::optional<AnalysisRequest> next = PlanAnalysis();
    if (analysisRunner_.Busy())
    {
        // Let the search finish unless something more urgent has come up or
        // nobody is interested in its result any more.
        const AnalysisRequest& running = runningAnalysis_;
        const bool same = next && next->kind == running.kind && next->position == running.position &&
            next->lines == running.lines && next->depth <= running.depth;
        if (same)
            return;
        const int urgency = running.position == AnalysisKey(DisplayedFen())
            ? running.priority : std::max<int>(running.priority, kGameReview);
        if (!next || next->lines != running.lines || next->priority < urgency || !AnalysisStillWanted(running))
            StopAnalysisSearch();
        return;
    }
    if (next)
        StartAnalysisSearch(*next);
}

void ChessApp::StopAnalysisSearch()
{
    if (analysisRunner_.Busy() && !analysisEngine_.StopSearchRequested())
        analysisEngine_.RequestStopSearch();
}

void ChessApp::StartAnalysisSearch(const AnalysisRequest& request)
{
    if (request.kind == AnalysisRequest::Kind::Position)
    {
        // Lines from a narrower search are of no use next to the new ones.
        PositionAnalysis& analysis = positionAnalyses_[request.position];
        if (analysis.lines < request.lines)
        {
            analysis.byDepth.clear();
            analysis.lines = request.lines;
        }
    }

    EngineSettings settings = ReadAnalysisEngineSettings();
    settings.depth = request.depth;
    runningAnalysis_ = request;
    analysisEngine_.ClearStopSearchRequest();

    const auto last = std::make_shared<AnalysisReply>();
    last->generation = analysisGeneration_;
    last->request = request;
    last->finished = true;
    const bool fixedDepth = IsFixedDepthAnalysisEnabled();
    analysisRunner_.Start([this, settings, last, fixedDepth]() {
        try
        {
            RunAnalysisSearch(settings, fixedDepth, *last);
        }
        catch (const std::exception& error)
        {
            last->interrupted = true;
            last->result.ok = false;
            last->result.engineError = true;
            last->result.errorLine = error.what();
        }
        // OnAnalysisReply() releases the runner; a lost message must not block it.
        if (!PostAnalysisReply(*last))
            analysisRunner_.Release();
        });
}

bool ChessApp::PostAnalysisReply(const AnalysisReply& reply)
{
    if (closing_.load())
        return false;
    AnalysisReply* message = new AnalysisReply(reply);
    if (PostMessageW(hwnd_, WM_ANALYSIS_DONE, 0, reinterpret_cast<LPARAM>(message)))
        return true;
    delete message;
    return false;
}

void ChessApp::RunAnalysisSearch(const EngineSettings& settings, bool fixedDepth, AnalysisReply& reply)
{
    // Runs on the analysis thread: nothing here may touch the game state.
    const AnalysisRequest& request = reply.request;
    if (request.kind == AnalysisRequest::Kind::Sacrifice)
    {
        MoveQualityResult quality = request.quality;
        std::wstring note;
        TryClassifyHangingAllCaptureTrapBrilliant(&analysisEngine_, request.before, request.after, request.beforeFen,
            request.afterFen, request.mover, request.uci, settings, fixedDepth, quality, &note, &reply.brilliantWhyText);
        reply.request.quality = quality;
        reply.interrupted = analysisEngine_.StopSearchRequested();
        return;
    }

    const DWORD start = GetTickCount();
    const int timeoutMs = settings.timeoutMs <= 0 ? 0 : std::max(1000, settings.timeoutMs);
    reply.result = analysisEngine_.AnalyzePosition(request.position, settings, request.lines, timeoutMs,
        [&](const StockfishAnalysisResult& completed) {
            if (completed.reachedDepth < std::min(request.depth, kFirstShownDepth) &&
                GetTickCount() - start < kShallowDepthsAfterMs)
                return;
            AnalysisReply progress;
            progress.generation = reply.generation;
            progress.request = request;
            progress.result = completed;
            progress.result.ok = true;
            PostAnalysisReply(progress);
        });
}

void ChessApp::OnAnalysisReply(const AnalysisReply& reply)
{
    if (reply.finished)
        analysisRunner_.Release();
    if (reply.generation == analysisGeneration_)
    {
        if (reply.request.kind == AnalysisRequest::Kind::Sacrifice)
        {
            if (!reply.interrupted)
                ApplySacrificeVerdict(reply);
        }
        else
        {
            const std::string& key = reply.request.position;
            PositionAnalysis& analysis = positionAnalyses_[key];
            const StockfishAnalysisResult& result = reply.result;
            if (result.engineError)
            {
                // Never let one position bring the engine down over and over.
                if (++analysis.failures >= kMaxFailuresPerPosition)
                    analysis.finished = true;
                std::wstring message = result.errorLine.empty() ? L"unknown error" : Utf8ToWide(result.errorLine);
                OnAnalysisEngineFailure(message);
                return;
            }
            if (result.ok && analysis.lines <= reply.request.lines)
            {
                StockfishAnalysisResult stored = result;
                if (stored.bestMove.empty() && !stored.lines.empty())
                    stored.bestMove = FirstMoveFromPv(stored.lines.front().pv);
                analysis.Store(stored, AnalysisBaseDepth());
                KeepEvaluationWithMoves(key, stored);
            }
            // No legal moves, out of time (the limit on the Engines page) or an
            // engine that is satisfied earlier: there is nothing more to learn.
            if (reply.finished && (result.timedOut || (result.ok && result.reachedDepth < reply.request.depth)))
                analysis.finished = true;
        }
    }
    RefreshAnalysis();
    RequestRepaint();
}

void ChessApp::OnAnalysisEngineFailure(const std::wstring& reason)
{
    // An engine that keeps dying is switched off instead of restarted forever.
    const DWORD now = GetTickCount();
    if (analysisFailureCount_ == 0 || now - analysisFailureTick_ > 60000)
    {
        analysisFailureTick_ = now;
        analysisFailureCount_ = 0;
    }
    if (++analysisFailureCount_ > 5)
    {
        analysisEngineReady_ = false;
        engineStatusText_ = L"The analysis engine keeps failing and was switched off (" + reason + L"). Select another engine.";
        UpdateGameStatus();
        RequestRepaint();
        return;
    }
    RestartEnginesAfterEngineProblemKeepingBoard(L"Analysis engine problem: " + reason + L".");
}

void ChessApp::ForgetAnalysis()
{
    // Another engine has its own opinion about everything.
    ++analysisGeneration_;
    positionAnalyses_.clear();
    for (std::vector<MoveRecord>* moves : { &history_, &variationLine_ })
    {
        for (MoveRecord& move : *moves)
        {
            move.gradedDepth = 0;
            move.sacrifice = SacrificeCheck::None;
        }
    }
}

// ---------------------------------------------------------------------------
// What is shown
// ---------------------------------------------------------------------------

void ChessApp::UpdateShownEvaluation()
{
    if (appMode_ == AppMode::Puzzles || appMode_ == AppMode::NoOperation || appMode_ == AppMode::CustomPlay)
        return;
    if (FogHidesPieces())
    {
        evalValid_ = false;
        return;
    }

    if (const PositionAnalysis* analysis = FindAnalysis(DisplayedFen()); analysis && analysis->Deepest())
    {
        const StockfishAnalysisResult& result = *analysis->Deepest();
        evalValid_ = true;
        evalWhiteCp_ = result.whiteScoreCp;
        evalHasMate_ = result.hasMate;
        evalWhiteMate_ = result.whiteMate;
        evalDepth_ = analysis->Depth();
        return;
    }
    // An evaluation that came with the move: the playing engine's own search or
    // a game that was saved with its analysis.
    if (const MoveRecord* move = DisplayedMove(); move && move->hasEval)
    {
        evalValid_ = true;
        evalWhiteCp_ = move->evalWhiteCp;
        evalHasMate_ = move->evalHasMate;
        evalWhiteMate_ = move->evalWhiteMate;
        evalDepth_ = move->evalDepth;
        return;
    }
    // Otherwise the last evaluation stays until the engine has a new one,
    // instead of the bar jumping to the middle on every move.
}

void ChessApp::SetEnginesPaused(bool paused)
{
    if (enginesPaused_ == paused)
        return;
    enginesPaused_ = paused;
    if (paused)
    {
        StopAnalysisSearch();
        RequestPlayEngineRestartDeferred(L"paused", 0, false);
        engineStatusText_ = L"Engines paused.";
    }
    else
    {
        engineStatusText_ = L"Engines running.";
        ScheduleMaybeStartEngineMove();
    }
    RefreshAnalysis();
    UpdateControlEnabledState();
    UpdateGameStatus();
    RequestRepaint();
}
