// Worker-thread message window, control commands and board input entry points.
//
// Engine and remote-play threads post their results to a hidden
// message-only window (hwnd_); Qt's event loop dispatches those messages on the
// UI thread. Qt widgets report user actions through OnControlCommand, and the
// board view forwards mouse/keyboard input to the OnBoard* handlers below.

#include "app/ChessApp.h"

LRESULT CALLBACK ChessApp::WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    ChessApp* app = nullptr;

    if (message == WM_NCCREATE)
    {
        auto create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        app = reinterpret_cast<ChessApp*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
        app->hwnd_ = hwnd;
    }
    else
    {
        app = reinterpret_cast<ChessApp*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (app)
        return app->HandleMessage(message, wParam, lParam);

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

LRESULT ChessApp::HandleMessage(UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_UCI_LOG_UPDATED:
        g_debugLogNotifyPending.store(false);
        RequestRepaint();
        return 0;

    case WM_STARTUP_ENGINE_READY:
    {
        EngineCandidate* candidate = reinterpret_cast<EngineCandidate*>(lParam);
        if (candidate)
        {
            if (static_cast<unsigned int>(wParam) == startupEngineLoadToken_.load(std::memory_order_acquire))
                OnStartupEngineCandidateReady(*candidate);
            delete candidate;
        }
        RequestRepaint();
        return 0;
    }

    case WM_STARTUP_ENGINE_DONE:
        if (static_cast<unsigned int>(wParam) == startupEngineLoadToken_.load(std::memory_order_acquire))
            OnStartupEngineDiscoveryDone();
        RequestRepaint();
        return 0;

    case WM_STARTUP_SLOT_READY:
    {
        StartupEngineSlotResult* result = reinterpret_cast<StartupEngineSlotResult*>(lParam);
        if (result)
        {
            if (static_cast<unsigned int>(wParam) == startupEngineSlotToken_.load(std::memory_order_acquire))
                OnStartupEngineSlotReady(*result);
            delete result;
        }
        RequestRepaint();
        return 0;
    }

    case WM_PLAY_ENGINE_IDLE:
        OnPlayEngineWorkerIdle();
        return 0;

    case WM_PUZZLE_READY:
        PollPuzzleGenerator();
        return 0;

    case WM_TIMER:
    {
        UpdateGameClockFromTick();

        // UpdateLiveAnimations() clears its active flags as soon as an animation
        // reaches the end. Remember the pre-update state so the final frame is
        // still painted.
        const bool pieceAnimationWasActive = livePieceAnimationActive_;
        const bool smoothEvalWasAnimating = smoothEvalAnimating_;
        UpdateLiveAnimations();

        UpdatePuzzleTimeline();

        TryApplyPendingFullEngineRestart();
        TryApplyPendingPlayEngineRestart();
        TryApplyPendingAnalysisEngineRestart();

        const bool animating = livePieceAnimationActive_ || smoothEvalAnimating_ ||
            pieceAnimationWasActive || smoothEvalWasAnimating;
        const bool ticking = engineThinking_ || IsClockEnabled() || fullEngineRestartPending_ ||
            analysisEngineRestartPending_;
        const DWORD now = GetTickCount();
        // Whatever changed the board or the settings, the analysis follows.
        if (now - analysisRefreshTick_ >= 100)
        {
            analysisRefreshTick_ = now;
            RefreshAnalysis();
        }
        // Animations repaint every tick; clocks and "thinking" indicators only
        // need ~10 repaints per second.
        if (animating || (ticking && now - lastPeriodicRepaintTick_ >= 100))
        {
            lastPeriodicRepaintTick_ = now;
            RequestRepaint();
        }
        return 0;
    }

    case WM_STOCKFISH_MOVE:
    {
        EngineReply* reply = reinterpret_cast<EngineReply*>(lParam);
        OnStockfishMove(reply);
        delete reply;
        RequestRepaint();
        return 0;
    }

    case WM_ANALYSIS_DONE:
    {
        const std::unique_ptr<AnalysisReply> reply(reinterpret_cast<AnalysisReply*>(lParam));
        if (reply)
            OnAnalysisReply(*reply);
        return 0;
    }

    case WM_REMOTE_HTTP:
    {
        RemoteHttpRequest* request = reinterpret_cast<RemoteHttpRequest*>(lParam);
        if (request)
            request->response = HandleRemoteHttpRequest(request->method, request->path, request->body);
        RequestRepaint();
        return 0;
    }

    case WM_DEFER_ENGINE_START:
        engineStartQueued_ = false;
        MaybeStartEngineMove();
        return 0;
    }

    return DefWindowProcW(hwnd_, message, wParam, lParam);
}

void ChessApp::RequestRepaint()
{
    if (view_)
        view_->ScheduleRefresh();
}

HWND ChessApp::MainWindowHandle() const
{
    return view_ ? view_->MainWindowHandle() : nullptr;
}

// ---------------------------------------------------------------------------
// Control commands
// ---------------------------------------------------------------------------

void ChessApp::OnControlCommand(int id, UiEvent event)
{
    HandleControlCommand(id, event);
    RequestRepaint();
}

void ChessApp::HandleControlCommand(int id, UiEvent event)
{
    const bool clicked = event == UiEvent::Clicked;
    const bool changed = event == UiEvent::Changed;
    const bool committed = event == UiEvent::Committed;

    if (suppressControlChangeRestart_)
    {
        // Internal normalisation of edit boxes must never be treated as a
        // user change (it would recursively restart analysis).
        if (id == ID_LINES_COUNT_EDIT || id == ID_ENGINE_TIMEOUT_EDIT ||
            id == ID_ENGINE_THREADS_EDIT || id == ID_CLOCK_EDIT || id == ID_TIME_PERCENT_EDIT ||
            id == ID_DEPTH_EDIT || id == ID_SECONDARY_DEPTH_EDIT ||
            id == ID_HUMAN_DEPTH_OFFSET_EDIT || id == ID_MOVE_DELAY_EDIT ||
            id == ID_BOARD_CONFIG_WHITE_NAME_EDIT || id == ID_BOARD_CONFIG_BLACK_NAME_EDIT ||
            IsCustomOptionEditId(id))
            return;
    }

    if (HandleOptionsPopupCommand(id, event))
        return;

    if (id == ID_PRIMARY_ENGINE_COMBO || id == ID_SECONDARY_ENGINE_COMBO)
    {
        if (event == UiEvent::Selected)
            OnEngineSelectionCommitted(id);
        return;
    }
    if (id == ID_DEPTH_EDIT || id == ID_SECONDARY_DEPTH_EDIT)
    {
        // The analysis picks up the new depth by itself.
        if (!suppressControlChangeRestart_ && changed)
            UpdatePlayerNameFields();
        return;
    }
    if (id == ID_MAX_STRENGTH_CHECK || id == ID_SECONDARY_MAX_STRENGTH_CHECK)
    {
        EnforceMaxStrengthForEnginesWithoutElo(true);
        UpdateControlEnabledState();
        UpdateGameStatus();
        return;
    }
    if (id == ID_SECONDARY_USE_ANALYSIS_CHECK)
    {
        RequestAnalysisEngineRestartDeferred(L"Use for analysis changed");
        UpdateControlEnabledState();
        UpdateGameStatus();
        return;
    }
    if (id == ID_BOARD_CONFIG_APPLY_BUTTON)
    {
        if (clicked)
            ApplyBoardConfiguratorMoveText();
        return;
    }
    if (id == ID_BOARD_CONFIG_WHITE_NAME_EDIT || id == ID_BOARD_CONFIG_BLACK_NAME_EDIT)
    {
        CommitPlayerNameFields();
        return;
    }
    if (id == ID_BOARD_VARIANT_STANDARD_RADIO || id == ID_BOARD_VARIANT_FOG_RADIO ||
        id == ID_BOARD_VARIANT_CHECKERS_RADIO || id == ID_BOARD_VARIANT_COMPLEX_CHECKERS_RADIO)
    {
        BoardVariant variant = BoardVariant::Standard;
        if (id == ID_BOARD_VARIANT_FOG_RADIO)
            variant = BoardVariant::FogOfWar;
        else if (id == ID_BOARD_VARIANT_CHECKERS_RADIO)
            variant = BoardVariant::Checkers;
        else if (id == ID_BOARD_VARIANT_COMPLEX_CHECKERS_RADIO)
            variant = BoardVariant::ComplexCheckers;
        SetBoardVariant(variant, true);
        return;
    }
    if (id == ID_PIECE_ANIMATIONS_CHECK)
    {
        pieceAnimationsEnabled_ = UiIsChecked(pieceAnimationsCheck_);
        if (!pieceAnimationsEnabled_)
            CancelLivePieceAnimation();
        return;
    }
    if (id == ID_SMOOTH_EVAL_CHECK)
    {
        smoothEvalEnabled_ = UiIsChecked(smoothEvalCheck_);
        SnapSmoothEvalToCurrentTarget();
        return;
    }
    if (id == ID_FORCE_JUMP_CHECK || id == ID_MAJORITY_CHECK)
    {
        // Checkers rules remain implemented internally even though the GUI
        // offers chess only.
        forceJumpEnabled_ = UiIsChecked(forceJumpCheck_);
        majorityEnabled_ = UiIsChecked(majorityCheck_);
        SyncForceJumpCustomOptionControls();
        SyncMajorityCustomOptionControls();
        ClearSelection();
        RequestPlayEngineRestartDeferred(L"checkers rules changed", 50,
            IsCheckersVariant(boardVariant_) && appMode_ != AppMode::NoOperation && appMode_ != AppMode::CustomPlay);
        if (IsCheckersVariant(boardVariant_))
            ForgetAnalysis();
        UpdateControlEnabledState();
        UpdateGameStatus();
        return;
    }
    if (id == ID_LINES_COUNT_EDIT)
    {
        if (changed)
        {
            RefreshAnalysis();
            ScheduleMaybeStartEngineMove();
        }
        return;
    }
    if (id == ID_MOVE_DELAY_EDIT)
    {
        if (changed)
            UpdateGameStatus();
        return;
    }
    if (id == ID_RANDOMIZE_LINES_CHECK)
    {
        engineStatusText_ = IsRandomizeLinesEnabled()
            ? L"Engine move randomization enabled: playing engines choose randomly from the Lines count."
            : L"Engine move randomization disabled.";
        ScheduleMaybeStartEngineMove();
        UpdateControlEnabledState();
        UpdateGameStatus();
        return;
    }
    if (id == ID_EVALUATE_MOVES_CHECK || id == ID_FULL_CONTINUOUS_ANALYSIS_CHECK || id == ID_FIXED_DEPTH_ANALYSIS_CHECK)
    {
        if (id == ID_EVALUATE_MOVES_CHECK && IsMoveEvaluationEnabled())
            SetEnginesPaused(false);
        RefreshAnalysis();
        UpdateControlEnabledState();
        return;
    }
    if (id == ID_HINTS_CHECK)
        return;     // only changes what is painted
    if (id == ID_REMOTE_EVAL_CHECK)
    {
        remoteEvalEnabled_ = UiIsChecked(remoteEvalCheck_);
        RefreshAnalysis();
        UpdateControlEnabledState();
        return;
    }
    if (id == ID_REMOTE_PLAY_AS_ENGINE_CHECK)
    {
        UpdatePlayerNameFields();
        engineStatusText_ = IsRemotePlayAsEngineEnabled()
            ? L"Remote Play: primary engine will play your side."
            : L"Remote Play: manual client moves enabled.";
        ScheduleMaybeStartEngineMove();
        UpdateGameStatus();
        return;
    }
    if (id == ID_CLOCK_EDIT)
    {
        if (changed)
            ResetGameClockFromInput(false);
        UpdateGameStatus();
        return;
    }
    if (id == ID_TIME_PERCENT_EDIT)
    {
        if (committed)
            ReadTimePercent();
        UpdateGameStatus();
        return;
    }
    if (id == ID_HUMAN_MOVE_CHECK || id == ID_HUMAN_TIME_CHECK || id == ID_INSTANT_REPLY_CHECK)
    {
        if (id == ID_INSTANT_REPLY_CHECK)
            engineStatusText_ = IsInstantReplyEnabled()
            ? L"Instant recaptures enabled (see Settings for the conditions)."
            : L"Instant recaptures disabled.";
        else
            engineStatusText_ = IsHumanMoveEnabled()
            ? L"Human-like move choice enabled for the primary engine."
            : L"Human-like move choice disabled; the primary engine plays its best move.";
        UpdateControlEnabledState();
        ScheduleMaybeStartEngineMove();
        UpdateGameStatus();
        return;
    }
    if (id == ID_HUMAN_ELO_EDIT || id == ID_HUMAN_DEPTH_OFFSET_EDIT)
    {
        if (changed)
        {
            ScheduleMaybeStartEngineMove();
            UpdateGameStatus();
        }
        return;
    }
    if (id == ID_DRAW_REPETITION_CHECK || id == ID_DRAW_FIFTY_MOVES_CHECK || id == ID_DRAW_MATERIAL_CHECK)
    {
        // Applied to the current position at once: this can end the game or,
        // if it was drawn by the rule just switched off, let it go on.
        UpdateGameStatus();
        if (!gameOver_)
            ScheduleMaybeStartEngineMove();
        return;
    }
    if (id == ID_ENGINE_TIMEOUT_EDIT || id == ID_ENGINE_THREADS_EDIT)
    {
        if (changed)
        {
            if (id == ID_ENGINE_THREADS_EDIT)
                HandleEngineThreadsChanged(250);
            else
            {
                // Positions that ran into the old limit may be searched deeper now.
                for (auto& [position, analysis] : positionAnalyses_)
                {
                    if (analysis.finished && analysis.Deepest() && !analysis.Deepest()->bestMove.empty())
                        analysis.finished = false;
                }
                RefreshAnalysis();
            }
        }
        UpdateGameStatus();
        return;
    }

    int customOptionSlot = 0;
    int customOptionIndex = -1;
    if (IsCustomOptionCheckId(id, &customOptionSlot, &customOptionIndex))
    {
        if (clicked && !suppressControlChangeRestart_)
            ApplyCustomOptionCheckChange(customOptionSlot, customOptionIndex);
        return;
    }
    if (IsCustomOptionButtonId(id, &customOptionSlot, &customOptionIndex))
    {
        if (clicked)
            ApplyCustomOptionButton(customOptionSlot, customOptionIndex);
        return;
    }
    if (IsCustomOptionEditId(id, &customOptionSlot, &customOptionIndex))
    {
        // Send the UCI setoption only once the value is complete.
        if (committed && !suppressControlChangeRestart_)
            ApplyCustomOptionEditChange(customOptionSlot, customOptionIndex);
        return;
    }

    if (!clicked)
    {
        if (id == ID_EXPORT_THREADS_EDIT && committed)
        {
            const int threads = ReadExportThreadCount();
            engineStatusText_ = L"Export renderer configured for up to " + std::to_wstring(threads) + L" threads.";
            UpdateGameStatus();
        }
        return;
    }

    switch (id)
    {
    case ID_PAUSE_ENGINES_BUTTON: TogglePause(); break;
    case ID_PLAY_WHITE_RADIO: OnPlayerColorChanged(PieceColor::White); break;
    case ID_PLAY_BLACK_RADIO: OnPlayerColorChanged(PieceColor::Black); break;
    case ID_SWAP_ENGINE_SIDES_BUTTON: SwapEngineSides(); break;
    case ID_SOUND_TOGGLE_BUTTON: ToggleSoundsEnabled(); break;
    case ID_LOAD_PGN_BUTTON: LoadPgnFromFileDialog(); break;
    case ID_LOAD_GIF_BUTTON: LoadGifFromFileDialog(); break;
    case ID_PASTE_PGN_BUTTON: PastePgnFromClipboard(); break;
    case ID_COPY_PGN_BUTTON: CopyPgnToClipboard(); break;
    case ID_SAVE_PGN_BUTTON: SavePgnToFileDialog(); break;
    case ID_SAVE_POSITION_BUTTON: SavePositionToFileDialog(); break;
    case ID_EXPORT_GIF_BUTTON: ExportGifToFileDialog(); break;
    case ID_EXPORT_MP4_BUTTON: ExportMp4ToFileDialog(); break;
    case ID_FIRST_MOVE_BUTTON: JumpMoveHistoryToStart(); break;
    case ID_PREV_MOVE_BUTTON: NavigateMoveHistory(-1); break;
    case ID_NEXT_MOVE_BUTTON: NavigateMoveHistory(1); break;
    case ID_LAST_MOVE_BUTTON: JumpMoveHistoryToEnd(); break;
    default: break;
    }
}

// ---------------------------------------------------------------------------
// Board input (coordinates are board-view pixels)
// ---------------------------------------------------------------------------

void ChessApp::OnBoardLeftDown(int x, int y)
{
    CloseOptionsPopup();
    if (appMode_ == AppMode::NoOperation)
        OnBoardEditLeftDown(x, y);
    else
        OnPlayableLeftDown(x, y);
    RequestRepaint();
}

void ChessApp::OnBoardDoubleClick(int x, int y)
{
    if (appMode_ == AppMode::NoOperation)
        OnBoardEditDoubleClick(x, y);
    else
        OnPlayableLeftDown(x, y);   // a quick second click is just another click
    RequestRepaint();
}

void ChessApp::OnBoardLeftUp(int x, int y)
{
    if (appMode_ == AppMode::NoOperation)
        OnBoardEditLeftUp(x, y);
    else
        OnPlayableLeftUp(x, y);
    RequestRepaint();
}

void ChessApp::OnBoardRightDown(int x, int y)
{
    CloseOptionsPopup();

    // In board-edit copy mode, right-click cancels the copy.
    if (appMode_ == AppMode::NoOperation && boardEditCopyActive_)
    {
        ClearBoardEditCopyMode(false);
        engineStatusText_ = L"Board-edit copy mode cancelled.";
        UpdateGameStatus();
        RequestRepaint();
        return;
    }

    if (appMode_ != AppMode::NoOperation && (selected_.valid() || pendingPremoveActive_))
    {
        // Outside the editor a right-click cancels the current selection or premove.
        ClearSelection();
        ClearPendingPremove();
        RequestRepaint();
        return;
    }

    OnRightClick(x, y);
    RequestRepaint();
}

bool ChessApp::OnBoardMouseMove(int x, int y)
{
    const Square oldHover = hover_;
    hover_ = PointToSquare(static_cast<float>(x), static_cast<float>(y));
    if (playableDragging_)
        OnPlayableMouseMove(x, y);
    if (boardEditDragging_)
        OnBoardEditMouseMove(x, y);
    if (boardEditCopyActive_)
    {
        boardEditCopyX_ = static_cast<float>(x);
        boardEditCopyY_ = static_cast<float>(y);
    }
    return hover_ != oldHover || boardEditDragging_ || playableDragging_ || boardEditCopyActive_;
}

void ChessApp::OnBoardMouseLeave()
{
    hover_ = {};
}

void ChessApp::OnBoardEscape()
{
    if (pendingPromotionActive_)
    {
        ClearPendingPromotionChoice();
        ClearSelection();
    }
    else if (variationActive_)
    {
        ExitVariationView();
    }
    else
    {
        ClearSelection();
        ClearPendingPremove();
        if (boardEditCopyActive_)
            ClearBoardEditCopyMode(false);
    }
    UpdateGameStatus();
    RequestRepaint();
}

void ChessApp::NewGameFromUi()
{
    if (appMode_ == AppMode::Puzzles)
    {
        NextPuzzle();
        return;
    }
    enginesPaused_ = false;
    ResetBoard();
    engineStatusText_ = L"New game.";
    UpdateControlEnabledState();
    UpdateGameStatus();
    RefreshAnalysis();
    ScheduleMaybeStartEngineMove();
    RequestRepaint();
}
