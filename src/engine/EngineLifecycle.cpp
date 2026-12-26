// Engine restart/teardown orchestration and UCI config application.

#include "app/ChessApp.h"

void ChessApp::ScheduleMaybeStartEngineMove()
{
    if (!hwnd_ || closing_.load())
        return;
    if (engineStartQueued_)
        return;

    engineStartQueued_ = true;
    PostMessageW(hwnd_, WM_DEFER_ENGINE_START, 0, 0);
}

bool ChessApp::AppModeUsesPlayingEngine(AppMode mode) const
{
    return mode == AppMode::PlayStockfish ||
        mode == AppMode::EngineVsEngine ||
        (mode == AppMode::RemotePlay && IsRemotePlayAsEngineEnabled());
}

bool ChessApp::EngineLifecycleWorkersIdle() const
{
    return playEngineJobCount_.load(std::memory_order_acquire) <= 0 &&
        !analysisRunner_.Busy() &&
        startupEngineSlotJobCount_.load(std::memory_order_acquire) <= 0;
}

void ChessApp::HandleEngineThreadsChanged(DWORD settleDelayMs)
{
    if (!engineControlEventsArmed_)
        return;

    const int threads = ReadEngineThreads();

    // During the initial scan the combo rows are intentional placeholders.
    // Cancelling that scan before one candidate reaches readyok leaves both
    // selectors permanently on "(loading...)" and gives a safe reload no path
    // from which to restart an engine. No process has completed a usable search
    // yet, so the current Threads value can simply be applied by the first search.
    if (!HaveReadyEngines() &&
        (engineStartupLoading_ ||
            startupEngineSlotJobCount_.load(std::memory_order_acquire) > 0))
    {
        engineStatusText_ = L"Threads set to ";
        engineStatusText_ += std::to_wstring(threads);
        engineStatusText_ += L".";
        return;
    }

    // With no discovered UCI engine there is nothing to restart. Keep the edit
    // value and allow a later asynchronous scan/selection to use it.
    if (!HaveReadyEngines() && !engineReady_ && !secondaryEngineReady_ && !analysisEngineReady_)
    {
        engineStatusText_ = L"Threads set to ";
        engineStatusText_ += std::to_wstring(threads);
        engineStatusText_ += L".";
        return;
    }

    RequestFullEngineRestartDeferred(
        L"thread count changed",
        true,
        settleDelayMs,
        AppModeUsesPlayingEngine(appMode_));
}

void ChessApp::RequestPlayEngineRestartDeferred(
    const std::wstring& reason,
    DWORD settleDelayMs,
    bool restartWhenIdle)
{
    ++engineSearchToken_;

    // A complete process reload supersedes a search-only restart. The new
    // Threads/ForceJump/Majority values will be read after the selected engines start.
    if (fullEngineRestartPending_)
    {
        engine_.RequestStopSearch();
        secondaryEngine_.RequestStopSearch();
        engineThinking_ = playEngineJobCount_.load(std::memory_order_acquire) > 0;
        return;
    }

    playEngineRestartPending_ = restartWhenIdle && AppModeUsesPlayingEngine(appMode_);
    playEngineRestartReason_ = reason;
    const DWORD now = GetTickCount();
    playEngineRestartNotBeforeTick_ = now + settleDelayMs;
    playEngineRestartStopRequestedTick_ = now;

    const int jobs = playEngineJobCount_.load(std::memory_order_acquire);
    if (jobs > 0)
    {
        // UCI options such as Threads must never be changed under a search.
        // Invalidate its token, send stop, and wait until the detached worker
        // releases the engine wrapper before starting exactly one replacement.
        engine_.RequestStopSearch();
        secondaryEngine_.RequestStopSearch();
        engineThinking_ = true;
    }
    else
    {
        engine_.ClearStopSearchRequest();
        secondaryEngine_.ClearStopSearchRequest();
        engineThinking_ = false;
    }

    TryApplyPendingPlayEngineRestart();
}

void ChessApp::RequestFullEngineRestartDeferred(
    const std::wstring& reason,
    bool cancelStartupDiscovery,
    DWORD settleDelayMs,
    bool resumePlay)
{
    // Do not invalidate the only discovery generation while every selector row
    // is still a placeholder. There is no usable process to reload yet, and all
    // current settings are read when the first real search begins.
    if (cancelStartupDiscovery && engineStartupLoading_ && !HaveReadyEngines())
    {
        engineStatusText_ = L"The engines are still starting\u2026";
        return;
    }

    ++engineSearchToken_;

    playEngineRestartPending_ = false;
    playEngineRestartReason_.clear();
    analysisEngineRestartPending_ = false;

    fullEngineRestartPending_ = true;
    fullEngineRestartCancelStartupDiscovery_ = cancelStartupDiscovery;
    fullEngineRestartResumePlay_ = resumePlay;
    const DWORD now = GetTickCount();
    fullEngineRestartNotBeforeTick_ = now + settleDelayMs;
    fullEngineRestartForceKillTick_ = now + 3000;
    fullEngineRestartForceKillIssued_ = false;
    fullEngineRestartReason_ = reason;

    if (cancelStartupDiscovery)
    {
        // Prevent a late startup probe from replacing the user's currently
        // selected rows while the safe restart is waiting for workers to exit.
        startupEngineLoadToken_.fetch_add(1, std::memory_order_acq_rel);
        startupPendingEngineLoads_.store(0, std::memory_order_release);
        engineStartupLoading_ = false;
        startupLoadingSelectionRequested_ = false;
        startupPendingPrimarySelectionPath_.clear();
        startupPendingSecondarySelectionPath_.clear();

        // Do not preserve unresolved placeholder rows as selectable engines.
        // A safe reload must either use a fully probed candidate or launch a
        // new asynchronous discovery generation.
        RemoveUnreadyStartupEngineRows();
    }
    startupEngineSlotToken_.fetch_add(1, std::memory_order_acq_rel);
    startupDefaultEnginesStarted_ = false;

    engine_.RequestStopSearch();
    secondaryEngine_.RequestStopSearch();
    analysisEngine_.RequestStopSearch();

    engineThinking_ = playEngineJobCount_.load(std::memory_order_acquire) > 0;

    engineStatusText_ = L"Restarting the engines\u2026";

    TryApplyPendingFullEngineRestart();
}

void ChessApp::TryApplyPendingFullEngineRestart()
{
    if (!fullEngineRestartPending_ || closing_.load())
        return;

    const DWORD now = GetTickCount();
    if (!EngineLifecycleWorkersIdle())
    {
        // A non-conforming engine may ignore stop while rebuilding or using its
        // SMP pool. Terminate the child processes after a grace period, but do
        // not reuse their wrappers until every detached worker has actually
        // unwound and released its UCI mutex.
        if (!fullEngineRestartForceKillIssued_ &&
            static_cast<LONG>(now - fullEngineRestartForceKillTick_) >= 0)
        {
            fullEngineRestartForceKillIssued_ = true;
            AddDebugLogLine("!! engine-reload watchdog: force-terminating stuck engine processes");
            engine_.EmergencyKillForExit();
            secondaryEngine_.EmergencyKillForExit();
            analysisEngine_.EmergencyKillForExit();
        }
        return;
    }

    if (static_cast<LONG>(now - fullEngineRestartNotBeforeTick_) < 0)
        return;

    const bool cancelStartupDiscovery = fullEngineRestartCancelStartupDiscovery_;
    const bool resumePlay = fullEngineRestartResumePlay_;
    const std::wstring reason = fullEngineRestartReason_;

    fullEngineRestartPending_ = false;
    fullEngineRestartReason_.clear();
    engineThinking_ = false;

    AddDebugLogLine("!! applying safe full-engine reload" +
        (reason.empty() ? std::string{} : std::string(": ") + WideToUtf8(reason)));

    RestartSelectedEnginesNow(cancelStartupDiscovery, resumePlay);
    // A problem with an engine is worth telling, a changed setting is not.
    if (reason.find(L"roblem") != std::wstring::npos || reason.find(L"error") != std::wstring::npos)
        engineStatusText_ = reason + L"  \u2022  " + engineStatusText_;

    UpdateControlEnabledState();
    UpdateGameStatus();
    RequestRepaint();
}

void ChessApp::TryApplyPendingPlayEngineRestart()
{
    if (!playEngineRestartPending_ || closing_.load() || fullEngineRestartPending_)
        return;

    const DWORD now = GetTickCount();
    if (playEngineJobCount_.load(std::memory_order_acquire) > 0)
    {
        if (now - playEngineRestartStopRequestedTick_ >= 3000)
        {
            const std::wstring reason = playEngineRestartReason_.empty()
                ? L"play search did not stop"
                : playEngineRestartReason_ + L" (search did not stop)";
            RequestFullEngineRestartDeferred(
                reason,
                true,
                0,
                AppModeUsesPlayingEngine(appMode_));
        }
        return;
    }

    if (static_cast<LONG>(now - playEngineRestartNotBeforeTick_) < 0)
        return;

    playEngineRestartPending_ = false;
    engine_.ClearStopSearchRequest();
    secondaryEngine_.ClearStopSearchRequest();
    engineThinking_ = false;

    if (!playEngineRestartReason_.empty())
    {
        AddDebugLogLine("!! applying queued play-engine restart: " +
            WideToUtf8(playEngineRestartReason_));
    }
    playEngineRestartReason_.clear();

    ScheduleMaybeStartEngineMove();
    UpdateGameStatus();
    RequestRepaint();
}

void ChessApp::OnPlayEngineWorkerIdle()
{
    if (playEngineJobCount_.load(std::memory_order_acquire) > 0)
        return;

    if (fullEngineRestartPending_)
    {
        TryApplyPendingFullEngineRestart();
        return;
    }
    if (playEngineRestartPending_)
    {
        TryApplyPendingPlayEngineRestart();
        return;
    }

    // Self-heal an orphaned busy flag if a worker ended without a usable reply.
    // A normal valid reply clears engineThinking_ before this idle message runs.
    if (engineThinking_)
    {
        engineThinking_ = false;
        ScheduleMaybeStartEngineMove();
        UpdateGameStatus();
        RequestRepaint();
    }
}

void ChessApp::SwapEngineSides()
{
    if (appMode_ == AppMode::PlayStockfish)
    {
        // Play Engine does not use primaryEnginePlaysWhite_. Its primary engine
        // always controls engineColor_, opposite playerColor_. Route the button
        // through the same path as clicking Play White / Play Black so the board,
        // clocks, history, pending search token, orientation, and mover all reset
        // together instead of changing only an Engine 1v1 label.
        const PieceColor nextPlayerColor = Opponent(playerColor_);
        OnPlayerColorChanged(nextPlayerColor);

        // English/American Checkers starts with Black regardless of which side is
        // human or which direction the board is viewed. Keep that invariant
        // explicit here so a future orientation change cannot leak White-to-move
        // state into a freshly swapped Play Engine game.
        if (IsCheckersVariant(boardVariant_) && history_.empty())
            currentTurn_ = PieceColor::Black;

        UpdatePlayerNameFields();
        UpdateEngineSideLabels();
        if (IsCheckersVariant(boardVariant_))
        {
            engineStatusText_ = playerColor_ == PieceColor::Black
                ? L"Play Engine sides swapped: you are Black and move first; the primary engine is White."
                : L"Play Engine sides swapped: you are White; the primary engine is Black and moves first.";
        }
        else
        {
            engineStatusText_ = playerColor_ == PieceColor::White
                ? L"Play Engine sides swapped: you are White; the primary engine is Black."
                : L"Play Engine sides swapped: you are Black; the primary engine is White.";
        }

        // OnPlayerColorChanged queues a safe search restart. Schedule once more so
        // the Black 4checkers opening is guaranteed to begin after that restart
        // when the human selected White; when the human selected Black this call
        // exits normally because it is not the engine's turn.
        ScheduleMaybeStartEngineMove();
        UpdateControlEnabledState();
        UpdateGameStatus();
        RequestRepaint();
        return;
    }

    // Engine 1v1 retains its original Primary/Secondary assignment behavior.
    primaryEnginePlaysWhite_ = !primaryEnginePlaysWhite_;
    UpdatePlayerNameFields();
    RequestPlayEngineRestartDeferred(L"engine side assignment changed", 0,
        appMode_ == AppMode::EngineVsEngine);

    engineStatusText_ = EngineSideAssignmentText();
    UpdateControlEnabledState();
    UpdateGameStatus();
    RequestRepaint();

    if (appMode_ == AppMode::EngineVsEngine)
        ScheduleMaybeStartEngineMove();
}

void ChessApp::ApplyUciConfigToEngineSlot(int slot)
{
    StockfishEngine* target = slot == 2 ? &secondaryEngine_ : &engine_;
    if (!target || !target->IsRunning())
        return;

    const auto options = UciConfigOptionsForSlot(slot);
    if (options.empty())
        return;

    target->ApplyUciOptions(options);
}

void ChessApp::ApplyUciConfigToAnalysisEngine()
{
    if (!analysisEngine_.IsRunning())
        return;

    const int slot = UseSecondaryForAnalysisSelection() ? 2 : 1;
    const auto options = UciConfigOptionsForSlot(slot);
    if (options.empty())
        return;

    analysisEngine_.ApplyUciOptions(options);
}

void ChessApp::RestartEnginesAfterEngineProblemKeepingBoard(const std::wstring& message)
{
    // Do not reuse an engine wrapper from this UI callback while an older
    // detached worker can still be unwinding. Queue one complete reload and
    // preserve the exact board/history position that caused the failure.
    RequestFullEngineRestartDeferred(
        message + L" Board kept unchanged.",
        true,
        0,
        AppModeUsesPlayingEngine(appMode_));
}

bool ChessApp::StartAnalysisEngine()
{
    analysisEngine_.SetLogTag("Analysis");
    analysisEngine_.EmergencyKillForExit();
    analysisEngineReady_ = false;
    const std::wstring path = SelectedAnalysisEnginePath();
    if (path != analysisStockfishPath_)
        ForgetAnalysis();
    analysisStockfishPath_ = path;
    if (analysisStockfishPath_.empty())
        return false;

    analysisEngineReady_ = analysisEngine_.Start(analysisStockfishPath_);
    if (analysisEngineReady_)
        ApplyUciConfigToAnalysisEngine();
    return analysisEngineReady_;
}

void ChessApp::RequestAnalysisEngineRestartDeferred(const std::wstring& reason)
{
    // The running search has to end before the engine process can be replaced;
    // the timer applies the switch as soon as that is the case.
    analysisEngineRestartPending_ = true;
    StopAnalysisSearch();

    engineStatusText_ = L"Analysis engine switch queued";
    if (!reason.empty())
    {
        engineStatusText_ += L": ";
        engineStatusText_ += reason;
    }

    TryApplyPendingAnalysisEngineRestart();
}

void ChessApp::TryApplyPendingAnalysisEngineRestart()
{
    if (!analysisEngineRestartPending_ || closing_.load() || fullEngineRestartPending_ || analysisRunner_.Busy())
        return;

    analysisEngineRestartPending_ = false;
    engineStatusText_ = StartAnalysisEngine()
        ? L"Analysis engine: " + SelectedAnalysisEngineDisplayName()
        : std::wstring(L"The selected analysis engine could not be started.");
    RefreshAnalysis();
    RequestRepaint();
}
