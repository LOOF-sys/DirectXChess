// Engine combo population and asynchronous engine startup.

#include "app/ChessApp.h"

void ChessApp::PopulateEngineCombosSelectingPaths(const std::wstring& primaryPath, const std::wstring& secondaryPath)
{
    if (!primaryEngineCombo_ || !secondaryEngineCombo_)
        return;

    UiComboClear(primaryEngineCombo_);
    UiComboClear(secondaryEngineCombo_);

    for (const EngineCandidate& engine : detectedEngines_)
    {
        UiComboAdd(primaryEngineCombo_, engine.displayName.c_str());
        UiComboAdd(secondaryEngineCombo_, engine.displayName.c_str());
    }

    if (!detectedEngines_.empty())
    {
        int primaryIndex = EngineIndexForPath(primaryPath);
        if (primaryIndex < 0)
            primaryIndex = FirstReadyEngineIndex();
        if (primaryIndex < 0)
            primaryIndex = 0;

        int secondaryIndex = EngineIndexForPath(secondaryPath);
        if (secondaryIndex < 0)
            secondaryIndex = primaryIndex;

        UiComboSetIndex(primaryEngineCombo_, primaryIndex);
        UiComboSetIndex(secondaryEngineCombo_, secondaryIndex);
        ApplyEngineEloRangesToEdits();
        RefreshCustomOptionControls();
    }
}

void ChessApp::PopulateEngineCombosLoadingPlaceholdersForPaths(const std::vector<std::wstring>& paths)
{
    detectedEngines_.clear();
    detectedEngines_.reserve(paths.size());

    for (const std::wstring& path : paths)
    {
        EngineCandidate loading{};
        loading.path = path;
        loading.displayName = L"(loading...)";
        loading.startupReady = false;
        detectedEngines_.push_back(std::move(loading));
    }

    const std::wstring firstPath = paths.empty() ? std::wstring{} : paths.front();
    PopulateEngineCombosSelectingPaths(firstPath, firstPath);
}

void ChessApp::PopulateEngineCombosNoEnginePlaceholder()
{
    if (!primaryEngineCombo_ || !secondaryEngineCombo_)
        return;

    UiComboClear(primaryEngineCombo_);
    UiComboClear(secondaryEngineCombo_);
    UiComboAdd(primaryEngineCombo_, L"(none)");
    UiComboAdd(secondaryEngineCombo_, L"(none)");
    UiComboSetIndex(primaryEngineCombo_, 0);
    UiComboSetIndex(secondaryEngineCombo_, 0);
}

void ChessApp::ReplaceEngineComboString(QWidget* combo, int index, const std::wstring& text)
{
    if (!combo || index < 0)
        return;

    const int selected = static_cast<int>(UiComboIndex(combo));
    const int count = static_cast<int>(UiComboCount(combo));
    if (index >= count)
        return;

    UiComboRemove(combo, index);
    UiComboInsert(combo, index, text.c_str());

    const int newCount = static_cast<int>(UiComboCount(combo));
    if (newCount > 0)
    {
        const int nextSelected = selected == CB_ERR ? 0 : ClampInt(selected, 0, newCount - 1);
        UiComboSetIndex(combo, nextSelected);
    }
}

void ChessApp::RemoveUnreadyStartupEngineRows()
{
    const std::wstring primarySelection = SelectedEnginePathIncludingLoading(primaryEngineCombo_);
    const std::wstring secondarySelection = SelectedEnginePathIncludingLoading(secondaryEngineCombo_);

    detectedEngines_.erase(
        std::remove_if(detectedEngines_.begin(), detectedEngines_.end(), [](const EngineCandidate& engine) {
            return !engine.startupReady;
            }),
        detectedEngines_.end());

    if (!startupPendingPrimarySelectionPath_.empty() && EngineIndexForPath(startupPendingPrimarySelectionPath_) < 0)
        startupPendingPrimarySelectionPath_.clear();
    if (!startupPendingSecondarySelectionPath_.empty() && EngineIndexForPath(startupPendingSecondarySelectionPath_) < 0)
        startupPendingSecondarySelectionPath_.clear();

    if (!detectedEngines_.empty())
        PopulateEngineCombosSelectingPaths(primarySelection, secondarySelection);
}

void ChessApp::StartStartupEngineSlotAsync(int slot, const std::wstring& path, unsigned int token)
{
    startupEngineSlotJobCount_.fetch_add(1, std::memory_order_acq_rel);
    try
    {
        std::thread([this, slot, path, token]() {
            StockfishEngine* target = nullptr;
            if (slot == 1)
                target = &engine_;
            else if (slot == 2)
                target = &secondaryEngine_;
            else
                target = &analysisEngine_;

            bool ok = false;
            if (target && !closing_.load())
            {
                target->SetLogTag(slot == 1
                    ? "Primary play"
                    : (slot == 2 ? "Secondary play" : "Analysis"));

                // A malformed/non-UCI executable must not leave an engine slot
                // forever in the loading state. The normal 15-second handshake
                // deadline applies to both uciok and readyok.
                ok = target->Start(path, kUciEngineLoadTimeoutMs);
            }

            startupEngineSlotJobCount_.fetch_sub(1, std::memory_order_acq_rel);

            if (!closing_.load() && hwnd_)
            {
                StartupEngineSlotResult* result = new StartupEngineSlotResult{};
                result->slot = slot;
                result->ok = ok;
                result->path = path;
                if (!PostMessageW(hwnd_, WM_STARTUP_SLOT_READY,
                    static_cast<WPARAM>(token), reinterpret_cast<LPARAM>(result)))
                {
                    delete result;
                }
            }
            }).detach();
    }
    catch (...)
    {
        startupEngineSlotJobCount_.fetch_sub(1, std::memory_order_acq_rel);
        AddDebugLogLine("!! failed to create startup engine-slot worker");
    }
}

void ChessApp::StartStartupDefaultEnginesAsync(const std::wstring& path)
{
    if (startupDefaultEnginesStarted_ || path.empty())
        return;

    startupDefaultEnginesStarted_ = true;
    engineReady_ = false;
    secondaryEngineReady_ = false;
    analysisEngineReady_ = false;
    engineStatusText_ = L"First engine ready; starting primary, secondary, and analysis engines...";

    const unsigned int token = startupEngineSlotToken_.fetch_add(1, std::memory_order_acq_rel) + 1;
    StartStartupEngineSlotAsync(1, path, token);
    StartStartupEngineSlotAsync(2, path, token);
    StartStartupEngineSlotAsync(3, path, token);
    UpdateControlEnabledState();
    RequestRepaint();
}

void ChessApp::OnStartupEngineCandidateReady(const EngineCandidate& candidate)
{
    if (candidate.path.empty())
        return;

    if (CandidateIs4Checkers(&candidate))
    {
        // This build is a chess application: checkers engines remain supported
        // internally but are never offered in the engine selectors.
        const int placeholder = EngineIndexForPath(candidate.path);
        if (placeholder >= 0 && !detectedEngines_[static_cast<size_t>(placeholder)].startupReady)
        {
            detectedEngines_.erase(detectedEngines_.begin() + placeholder);
            UiComboRemove(primaryEngineCombo_, placeholder);
            UiComboRemove(secondaryEngineCombo_, placeholder);
        }
        AddDebugLogLine("!! skipped checkers engine in chess-only GUI: " + WideToUtf8(candidate.displayName));
        return;
    }

    const bool hadReadyEngine = HaveReadyEngines();
    int index = EngineIndexForPath(candidate.path);
    if (index >= 0 && detectedEngines_[static_cast<size_t>(index)].startupReady)
        return;

    EngineCandidate readyCandidate = candidate;
    readyCandidate.startupReady = true;

    if (index < 0)
    {
        detectedEngines_.push_back(readyCandidate);
        index = static_cast<int>(detectedEngines_.size()) - 1;
        UiComboAdd(primaryEngineCombo_, readyCandidate.displayName.c_str());
        UiComboAdd(secondaryEngineCombo_, readyCandidate.displayName.c_str());
    }
    else
    {
        detectedEngines_[static_cast<size_t>(index)] = readyCandidate;
        ReplaceEngineComboString(primaryEngineCombo_, index, readyCandidate.displayName);
        ReplaceEngineComboString(secondaryEngineCombo_, index, readyCandidate.displayName);
    }

    bool completedRequestedLoadingSelection = false;
    if (!startupPendingPrimarySelectionPath_.empty() && SamePathNoCase(startupPendingPrimarySelectionPath_, readyCandidate.path))
    {
        UiComboSetIndex(primaryEngineCombo_, index);
        startupPendingPrimarySelectionPath_.clear();
        completedRequestedLoadingSelection = true;
    }
    if (!startupPendingSecondarySelectionPath_.empty() && SamePathNoCase(startupPendingSecondarySelectionPath_, readyCandidate.path))
    {
        UiComboSetIndex(secondaryEngineCombo_, index);
        startupPendingSecondarySelectionPath_.clear();
        completedRequestedLoadingSelection = true;
    }

    if (!hadReadyEngine)
    {
        // Unless the user explicitly clicked a still-loading row, the first
        // engine to finish the full uci + isready handshake becomes the
        // default for both selectors.
        if (startupPendingPrimarySelectionPath_.empty())
            UiComboSetIndex(primaryEngineCombo_, index);
        if (startupPendingSecondarySelectionPath_.empty())
            UiComboSetIndex(secondaryEngineCombo_, index);

        startupLoadingSelectionRequested_ = false;
        ApplyEngineEloRangesToEdits();
        RefreshCustomOptionControls();
        StartStartupDefaultEnginesAsync(readyCandidate.path);
    }
    else if (completedRequestedLoadingSelection &&
        !SelectedEngineIsStartupLoading(primaryEngineCombo_) &&
        !SelectedEngineIsStartupLoading(secondaryEngineCombo_))
    {
        ApplyEngineEloRangesToEdits();
        RefreshCustomOptionControls();
        RestartSelectedEngines(false);
        UpdatePlayerNameFields();
        return;
    }

    engineStatusText_ = readyCandidate.displayName + L" is ready.";
    if (engineStartupLoading_)
        engineStatusText_ += L" Looking for more engines\u2026";
    UpdateControlEnabledState();
    RequestRepaint();
}

std::wstring ChessApp::ReadyEnginesText() const
{
    const std::wstring primary = SelectedEngineDisplayName(1);
    const std::wstring secondary = SelectedEngineDisplayName(2);
    return !secondaryEngineReady_ || primary == secondary ? primary + L" is ready." : primary + L" and " + secondary + L" are ready.";
}

void ChessApp::OnStartupEngineDiscoveryDone()
{
    engineStartupLoading_ = false;
    startupPendingEngineLoads_.store(0, std::memory_order_release);
    RemoveUnreadyStartupEngineRows();

    if (!HaveReadyEngines())
    {
        engineReady_ = false;
        secondaryEngineReady_ = false;
        analysisEngineReady_ = false;
        PopulateEngineCombosNoEnginePlaceholder();
        engineStatusText_ = L"No chess engine found. Put the .exe of a UCI engine such as Stockfish next to DirectXChess.exe.";
    }
    else
    {
        engineStatusText_ = ReadyEngineCount() == 1 ? SelectedEngineDisplayName(1) + L" is ready."
            : std::to_wstring(ReadyEngineCount()) + L" engines are ready.";
    }

    UpdateControlEnabledState();
    UpdateGameStatus();
    RequestRepaint();
}

void ChessApp::OnStartupEngineSlotReady(const StartupEngineSlotResult& result)
{
    if (result.slot == 1)
    {
        stockfishPath_ = result.path;
        engineReady_ = result.ok && engine_.IsRunning();
        if (engineReady_)
            ApplyUciConfigToEngineSlot(1);
    }
    else if (result.slot == 2)
    {
        secondaryStockfishPath_ = result.path;
        secondaryEngineReady_ = result.ok && secondaryEngine_.IsRunning();
        if (secondaryEngineReady_)
            ApplyUciConfigToEngineSlot(2);
    }
    else if (result.slot == 3)
    {
        if (analysisStockfishPath_ != result.path)
            ForgetAnalysis();
        analysisStockfishPath_ = result.path;
        analysisEngineReady_ = result.ok && analysisEngine_.IsRunning();
        if (analysisEngineReady_)
            ApplyUciConfigToAnalysisEngine();
    }

    if ((result.slot == 1 && engineReady_) || (result.slot == 2 && secondaryEngineReady_))
        UpdatePlayerNameFields();

    if (engineReady_ || secondaryEngineReady_ || analysisEngineReady_)
    {
        engineStatusText_ = ReadyEnginesText();
    }
    else
    {
        engineStatusText_ = startupEngineSlotJobCount_.load(std::memory_order_acquire) > 0
            ? L"The engines are still starting\u2026"
            : L"The engines could not be started.";
    }

    UpdateControlEnabledState();
    RefreshAnalysis();
    ScheduleMaybeStartEngineMove();
    RequestRepaint();
}

void ChessApp::StartAsyncEngineStartup()
{
    const unsigned int token = startupEngineLoadToken_.fetch_add(1, std::memory_order_acq_rel) + 1;
    startupEngineSlotToken_.fetch_add(1, std::memory_order_acq_rel);
    engineStartupLoading_ = true;
    startupDefaultEnginesStarted_ = false;
    startupLoadingSelectionRequested_ = false;
    startupPendingPrimarySelectionPath_.clear();
    startupPendingSecondarySelectionPath_.clear();
    startupPendingEngineLoads_.store(0, std::memory_order_release);

    detectedEngines_.clear();
    engineReady_ = false;
    secondaryEngineReady_ = false;
    analysisEngineReady_ = false;

    std::vector<std::wstring> paths = FindUciEngineExecutablePaths();
    if (paths.empty())
    {
        OnStartupEngineDiscoveryDone();
        return;
    }

    PopulateEngineCombosLoadingPlaceholdersForPaths(paths);
    RefreshCustomOptionControls();

    const int pathCount = static_cast<int>(paths.size());
    startupPendingEngineLoads_.store(pathCount, std::memory_order_release);
    const auto generationRemaining = std::make_shared<std::atomic<int>>(pathCount);

    engineStatusText_ = L"Loading UCI engines...";
    UpdateControlEnabledState();
    RequestRepaint();

    for (const std::wstring& path : paths)
    {
        try
        {
            std::thread([this, token, path, generationRemaining]() {
                std::wstring displayName;
                bool hasEloRange = false;
                int eloMin = 0;
                int eloMax = 0;
                std::string eloOptionName = "UCI_Elo";
                bool hasForceJumpOption = false;
                std::vector<CustomUciOption> allUciOptions;
                std::vector<CustomUciOption> customOptions;

                // A startup row stays named "(loading...)" until the engine has
                // completed both UCI discovery and the final isready/readyok gate.
                // The bounded timeout guarantees that a GUI/non-UCI executable
                // cannot strand the selector indefinitely.
                const bool ok = TryProbeUciEngine(
                    path,
                    displayName,
                    hasEloRange,
                    eloMin,
                    eloMax,
                    eloOptionName,
                    hasForceJumpOption,
                    allUciOptions,
                    customOptions,
                    kUciEngineLoadTimeoutMs);

                if (ok && !closing_.load() && hwnd_)
                {
                    EngineCandidate* candidate = new EngineCandidate{
                        path,
                        displayName,
                        hasEloRange,
                        eloMin,
                        eloMax,
                        eloOptionName,
                        hasForceJumpOption,
                        allUciOptions,
                        customOptions
                    };
                    candidate->startupReady = true;
                    if (!PostMessageW(hwnd_, WM_STARTUP_ENGINE_READY,
                        static_cast<WPARAM>(token), reinterpret_cast<LPARAM>(candidate)))
                    {
                        delete candidate;
                    }
                }
                else if (!ok)
                {
                    AddDebugLogLine("!! startup UCI probe timed out or failed: " +
                        WideToUtf8(path));
                }

                const int remaining =
                    generationRemaining->fetch_sub(1, std::memory_order_acq_rel) - 1;

                // Only the currently active discovery generation owns the public
                // counter. A cancelled old generation must not decrement the
                // counter belonging to a later rescan.
                if (token == startupEngineLoadToken_.load(std::memory_order_acquire))
                    startupPendingEngineLoads_.store(std::max(0, remaining), std::memory_order_release);

                if (remaining <= 0 && !closing_.load() && hwnd_)
                    PostMessageW(hwnd_, WM_STARTUP_ENGINE_DONE, static_cast<WPARAM>(token), 0);
                }).detach();
        }
        catch (...)
        {
            const int remaining =
                generationRemaining->fetch_sub(1, std::memory_order_acq_rel) - 1;
            AddDebugLogLine("!! failed to create startup UCI-probe worker: " +
                WideToUtf8(path));
            if (token == startupEngineLoadToken_.load(std::memory_order_acquire))
                startupPendingEngineLoads_.store(std::max(0, remaining), std::memory_order_release);
            if (remaining <= 0 && !closing_.load() && hwnd_)
                PostMessageW(hwnd_, WM_STARTUP_ENGINE_DONE, static_cast<WPARAM>(token), 0);
        }
    }
}

void ChessApp::InitializeStockfish()
{
    StartAsyncEngineStartup();
}

bool ChessApp::StartEngineSlot(int slot)
{
    StockfishEngine* target = slot == 2 ? &secondaryEngine_ : &engine_;
    target->SetLogTag(slot == 2 ? "Secondary play" : "Primary play");
    bool* ready = slot == 2 ? &secondaryEngineReady_ : &engineReady_;
    std::wstring* path = slot == 2 ? &secondaryStockfishPath_ : &stockfishPath_;

    target->EmergencyKillForExit();
    *ready = false;
    *path = SelectedEnginePath(slot == 2 ? secondaryEngineCombo_ : primaryEngineCombo_);
    if (path->empty())
        return false;

    if (target->Start(*path))
    {
        *ready = true;
        ApplyUciConfigToEngineSlot(slot);
        return true;
    }

    return false;
}

void ChessApp::OnEngineSelectionCommitted(int comboId)
{
    QWidget* changedCombo = comboId == ID_SECONDARY_ENGINE_COMBO ? secondaryEngineCombo_ : primaryEngineCombo_;

    if (SelectedEngineIsStartupLoading(changedCombo))
    {
        const std::wstring selectedPath = SelectedEnginePathIncludingLoading(changedCombo);
        if (comboId == ID_SECONDARY_ENGINE_COMBO)
            startupPendingSecondarySelectionPath_ = selectedPath;
        else
            startupPendingPrimarySelectionPath_ = selectedPath;

        startupLoadingSelectionRequested_ = true;
        engineStatusText_ = L"Selected engine is still loading. It will switch automatically after readyok.";
        UpdateControlEnabledState();
        RequestRepaint();
        return;
    }

    if (comboId == ID_SECONDARY_ENGINE_COMBO)
        startupPendingSecondarySelectionPath_.clear();
    else
        startupPendingPrimarySelectionPath_.clear();

    if (SelectedEngineIsStartupLoading(primaryEngineCombo_) || SelectedEngineIsStartupLoading(secondaryEngineCombo_))
    {
        engineStatusText_ = L"One selected engine is still loading. Engine switch will wait for readyok.";
        UpdateControlEnabledState();
        RequestRepaint();
        return;
    }

    if (!HaveReadyEngines())
    {
        if (engineStartupLoading_)
        {
            startupLoadingSelectionRequested_ = true;
            engineStatusText_ = L"Engine selector is still loading. The first ready engine will be selected automatically.";
            UpdateControlEnabledState();
            RequestRepaint();
        }
        return;
    }

    const DWORD now = GetTickCount();
    if (lastEngineSelectionRestartTick_ != 0 && now - lastEngineSelectionRestartTick_ < 150)
        return;
    lastEngineSelectionRestartTick_ = now;

    ApplyEngineEloRangesToEdits();
    RefreshCustomOptionControls();
    RestartSelectedEngines();
    UpdatePlayerNameFields();
}

void ChessApp::HardCancelAndTerminateEnginesForSwitch(bool cancelStartupDiscovery)
{
    // Manual engine switching/reselecting keeps the old hard-restart protocol.
    // Invalidate any startup background probe/start messages so they cannot
    // overwrite the user's selected engine after a manual switch.
    if (cancelStartupDiscovery)
    {
        startupEngineLoadToken_.fetch_add(1, std::memory_order_acq_rel);
        startupPendingEngineLoads_.store(0, std::memory_order_release);
        engineStartupLoading_ = false;
        startupLoadingSelectionRequested_ = false;
        startupPendingPrimarySelectionPath_.clear();
        startupPendingSecondarySelectionPath_.clear();
    }
    startupEngineSlotToken_.fetch_add(1, std::memory_order_acq_rel);
    startupDefaultEnginesStarted_ = false;

    ++engineSearchToken_;
    engineThinking_ = false;
    playEngineRestartPending_ = false;
    playEngineRestartReason_.clear();
    analysisEngineRestartPending_ = false;
    ClearRemoteMoveInFlight();

    engine_.EmergencyKillForExit();
    secondaryEngine_.EmergencyKillForExit();
    analysisEngine_.EmergencyKillForExit();

    engineReady_ = false;
    secondaryEngineReady_ = false;
    analysisEngineReady_ = false;
}

void ChessApp::RestartSelectedEnginesNow(bool cancelStartupDiscovery, bool resumePlay)
{
    if (!EngineLifecycleWorkersIdle())
    {
        AddDebugLogLine("!! refused unsafe immediate engine reload while worker is active");
        RequestFullEngineRestartDeferred(
            L"engine reload retried after active worker exits",
            cancelStartupDiscovery,
            0,
            resumePlay);
        return;
    }

    HardCancelAndTerminateEnginesForSwitch(cancelStartupDiscovery);

    if (detectedEngines_.empty())
    {
        AddDebugLogLine("!! no fully probed engine remained; starting asynchronous UCI rescan");
        engineStatusText_ = L"No ready engine remained; rescanning UCI executables...";
        StartAsyncEngineStartup();
        UpdateControlEnabledState();
        RequestRepaint();
        return;
    }

    RefreshCustomOptionControls();

    const bool primaryOk = StartEngineSlot(1);
    const bool secondaryOk = StartEngineSlot(2);
    const bool analysisOk = StartAnalysisEngine();

    if (primaryOk && secondaryOk)
    {
        engineStatusText_ = ReadyEnginesText();
        if (!analysisOk)
            engineStatusText_ += L" The analysis engine could not be started.";
    }
    else if (primaryOk)
    {
        engineStatusText_ = SelectedEngineDisplayName(1) + L" is ready, but the secondary engine could not be started.";
    }
    else
    {
        engineStatusText_ = SelectedEngineDisplayName(1) + L" could not be started.";
    }

    engine_.ClearStopSearchRequest();
    secondaryEngine_.ClearStopSearchRequest();
    analysisEngine_.ClearStopSearchRequest();
    engineThinking_ = false;

    ClearSelection();
    UpdateControlEnabledState();
    RefreshAnalysis();
    if (resumePlay && AppModeUsesPlayingEngine(appMode_))
        ScheduleMaybeStartEngineMove();
    RequestRepaint();
}

void ChessApp::RestartSelectedEngines(bool cancelStartupDiscovery)
{
    RequestFullEngineRestartDeferred(
        L"engine selection changed",
        cancelStartupDiscovery,
        0,
        AppModeUsesPlayingEngine(appMode_));
}
