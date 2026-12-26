// Application modes, the pause switch and which side is played or shown.

#include "app/ChessApp.h"

namespace
{
    const wchar_t* ModeDescription(AppMode mode)
    {
        switch (mode)
        {
        case AppMode::PlayStockfish: return L"Play against the primary engine.";
        case AppMode::AnalyzePosition: return L"Analysis: the engine evaluates the position on the board.";
        case AppMode::EngineVsEngine: return L"The primary and the secondary engine play each other.";
        case AppMode::RemotePlay: return L"Remote play: waiting for the browser extension on localhost:3000.";
        case AppMode::CustomPlay: return L"Free play: any piece can move anywhere.";
        case AppMode::NoOperation: return L"Board editor: drag pieces, or right-click a square to place and remove them.";
        default: return L"";
        }
    }
}

void ChessApp::OnAppModeChanged(AppMode mode)
{
    const bool changed = appMode_ != mode;
    if (changed)
    {
        const AppMode previous = appMode_;
        LeaveVariation();
        KeepPlayerNamesWithGame();
        if (previous == AppMode::Puzzles)
            LeavePuzzleMode();

        appMode_ = mode;
        enginesPaused_ = false;
        ClearSelection();
        ClearPlayableDrag();
        ClearPendingPremove();
        ClearBoardEditCopyMode(false);
        boardEditDragging_ = false;
        boardEditDragFrom_ = {};
        boardEditDragPiece_ = Piece{};
        // Only Analysis mode works with earlier positions; everywhere else play
        // goes on from the current one, so that is what has to be on the board.
        if (mode != AppMode::AnalyzePosition && IsViewingHistory())
        {
            viewedPly_ = -1;
            RefreshViewedBoard();
        }

        if ((mode == AppMode::RemotePlay || mode == AppMode::Puzzles) && boardVariant_ != BoardVariant::Standard)
        {
            boardVariant_ = BoardVariant::Standard;
            ResetBoard();
            UiSetChecked(boardVariantStandardRadio_, true);
            UiSetChecked(boardVariantFogRadio_, false);
        }
        remoteExtensionConnected_ = false;
        remoteLastPollTick_ = 0;
        ClearRemoteMoveInFlight();

        RequestPlayEngineRestartDeferred(L"mode changed", 40, AppModeUsesPlayingEngine(mode));
        UpdatePlayerNameFields();
        engineStatusText_ = ModeDescription(mode);
        if (mode == AppMode::NoOperation || mode == AppMode::CustomPlay)
        {
            evalValid_ = false;
            SnapSmoothEvalToCurrentTarget();
        }
        if (mode == AppMode::Puzzles)
            EnterPuzzleMode();
    }
    // The selected button always shows the actual mode.
    for (const auto& [entry, button] : modeButtons_)
        UiSetChecked(button, entry == appMode_);
    if (!changed)
        return;

    UpdateControlEnabledState();
    UpdateMoveNavButtons();
    UpdateGameStatus();
    RefreshAnalysis();
    MaybeStartEngineMove();
    RequestRepaint();
}

void ChessApp::SelectModeFromUi(AppMode mode)
{
    OnAppModeChanged(mode);
}

void ChessApp::TogglePause()
{
    if (appMode_ == AppMode::Puzzles)
        StopPuzzleSearch();
    else
        SetEnginesPaused(!enginesPaused_);
}

void ChessApp::FlipBoardFromUi()
{
    // While a side is being played, turning the board only changes the view.
    // Elsewhere the "View as" buttons follow.
    const PieceColor side = Opponent(boardSide_);
    if (appMode_ == AppMode::PlayStockfish || appMode_ == AppMode::RemotePlay || appMode_ == AppMode::Puzzles)
    {
        boardSide_ = side;
        CancelLivePieceAnimation();
        ClearPlayableDrag();
        RequestRepaint();
        return;
    }
    OnPlayerColorChanged(side);
}

void ChessApp::OnPlayerColorChanged(PieceColor color)
{
    if (color == PieceColor::None)
        return;

    const bool sameSide = color == playerColor_;
    playerColor_ = color;
    engineColor_ = Opponent(color);
    boardSide_ = color;
    UiSetChecked(playWhiteRadio_, playerColor_ == PieceColor::White);
    UiSetChecked(playBlackRadio_, playerColor_ == PieceColor::Black);
    CancelLivePieceAnimation();
    ClearPlayableDrag();

    if (sameSide)
    {
        ScheduleMaybeStartEngineMove();
        RequestRepaint();
        return;
    }

    UpdatePlayerNameFields();
    UpdateEngineSideLabels();
    if (appMode_ == AppMode::PlayStockfish)
        ResetBoard();       // choosing the other side starts a new game
    else if (appMode_ == AppMode::RemotePlay)
        ClearRemoteTerminalStateForNewPosition("player color/orientation changed");
    UpdateGameStatus();
    RefreshAnalysis();
    MaybeStartEngineMove();
    RequestRepaint();
}
