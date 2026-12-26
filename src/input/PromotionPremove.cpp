// Promotion picker and premove handling.

#include "app/ChessApp.h"

PieceType ChessApp::PromotionPieceForPickerIndex(int index)
{
    switch (index)
    {
    case 0: return PieceType::Queen;
    case 1: return PieceType::Knight;
    case 2: return PieceType::Rook;
    case 3: return PieceType::Bishop;
    default: return PieceType::None;
    }
}

bool ChessApp::IsHumanPromotionChoiceMove(const Move& move) const
{
    if (move.promotion == PieceType::None)
        return false;

    if (!move.from.valid() || !move.to.valid())
        return false;

    const Piece& moving = DisplayBoardForDrawing()[move.from.row][move.from.col];
    return moving.type == PieceType::Pawn &&
        moving.color == DisplayTurnForDrawing() &&
        (move.to.row == 0 || move.to.row == 7);
}

D2D1_RECT_F ChessApp::PromotionPickerRectForIndex(int index) const
{
    if (!pendingPromotionActive_ || !pendingPromotionMove_.to.valid())
        return D2D1::RectF(0.0f, 0.0f, 0.0f, 0.0f);

    const D2D1_RECT_F dest = SquareRect(pendingPromotionMove_.to.row, pendingPromotionMove_.to.col);
    // Stack the choices from the promotion square toward the centre of the
    // board, so they stay on the board whichever way it is oriented.
    const bool extendUp = BoardToDisplayRow(pendingPromotionMove_.to.row) >= 4;
    const float top = dest.top + static_cast<float>(extendUp ? -index : index) * squareSize_;
    return D2D1::RectF(dest.left, top, dest.right, top + squareSize_);
}

void ChessApp::BeginPromotionChoice(const Move& move)
{
    pendingPromotionActive_ = true;
    pendingPromotionMove_ = move;
    pendingPromotionMove_.promotion = PieceType::None;

    pendingPromotionColor_ = DisplayBoardForDrawing()[move.from.row][move.from.col].color;

    selected_ = move.from;
    selectedMoves_.clear();

    engineStatusText_ = L"Select promotion piece: queen, knight, rook, or bishop.";
    RequestRepaint();
}

void ChessApp::ClearPendingPromotionChoice()
{
    pendingPromotionActive_ = false;
    pendingPromotionMove_ = Move{};
    pendingPromotionColor_ = PieceColor::None;
}

void ChessApp::ApplyHumanChosenMove(const Move& chosen)
{
    if (appMode_ == AppMode::Puzzles)
    {
        OnPuzzleMove(chosen);
        return;
    }

    if (MovesBranchOff())
    {
        PlayBranchMove(chosen);
        return;
    }

    const std::string beforeFen = BuildFen();
    const std::string uci = MoveToUci(chosen);
    const bool wasCapture = chosen.enPassant || board_[chosen.to.row][chosen.to.col].type != PieceType::None;

    if (appMode_ == AppMode::RemotePlay)
    {
        if (!BeginRemoteLocalMove(uci, beforeFen))
        {
            PlayInvalidSound();
            engineStatusText_ = HasRemoteMoveInFlight()
                ? L"Remote Play: waiting for extension to apply the previous move."
                : L"Remote Play: waiting for extension connection.";
            RequestRepaint();
            return;
        }

        // Do not mutate the DirectX board yet. The browser is the source
        // of truth in Remote Play. /moveApplied will apply the confirmed
        // promotion/move and flip currentTurn_ exactly once.
        ClearSelection();
        engineStatusText_ = L"Remote Play move sent to extension; waiting for browser confirmation.";
        UpdateGameStatus();
        RequestRepaint();
        return;
    }

    SetEnginesPaused(false);
    MakeMove(chosen);
    PlayMoveSound(wasCapture);
    ClearSelection();
    UpdateGameStatus();
    RefreshAnalysis();
    RequestRepaint();
    MaybeStartEngineMove();
}

void ChessApp::PrepareBoardConfiguratorMoveOverride()
{
    // The syntax box is deliberately usable in every playable mode. If an
    // engine search is already in flight, invalidate its reply before the
    // typed move changes the board. The old worker may finish normally, but
    // its token can no longer apply a stale move to the new position.
    if (engineThinking_ ||
        playEngineJobCount_.load(std::memory_order_acquire) > 0)
    {
        RequestPlayEngineRestartDeferred(
            L"board configurator move changed the position",
            0,
            AppModeUsesPlayingEngine(appMode_));
    }
}

void ChessApp::ApplyHumanChosenCheckersMove(const CheckersMove& chosen)
{
    MakeCheckersMove(chosen);
    ClearSelection();
    UpdateGameStatus();
    RefreshAnalysis();
    RequestRepaint();
    MaybeStartEngineMove();
}

bool ChessApp::HandlePromotionPickerClick(float x, float y)
{
    if (!pendingPromotionActive_)
        return false;

    for (int i = 0; i < 4; ++i)
    {
        const D2D1_RECT_F rect = PromotionPickerRectForIndex(i);
        if (!PointInD2DRect(x, y, rect))
            continue;

        Move move = pendingPromotionMove_;
        move.promotion = PromotionPieceForPickerIndex(i);
        ClearPendingPromotionChoice();
        ClearSelection();

        if (move.promotion == PieceType::None)
        {
            PlayInvalidSound();
            return true;
        }

        ApplyHumanChosenMove(move);
        return true;
    }

    PlayInvalidSound();
    engineStatusText_ = L"Choose a promotion piece from the promotion popup.";
    RequestRepaint();
    return true;
}

bool ChessApp::IsPremoveInputWindow() const
{
    if (gameOver_ || variationActive_ || IsViewingHistory())
        return false;

    if (appMode_ == AppMode::PlayStockfish)
        return currentTurn_ != playerColor_;

    if (appMode_ == AppMode::RemotePlay)
        return currentTurn_ != playerColor_ && !IsRemotePlayAsEngineEnabled();

    return false;
}

bool ChessApp::IsPremoveSourcePiece(Square square) const
{
    if (!square.valid())
        return false;

    const Piece& piece = board_[square.row][square.col];
    return piece.type != PieceType::None && piece.color == playerColor_;
}

bool ChessApp::FindLegalPremoveMove(Square from, Square to, Move& outMove) const
{
    if (!from.valid() || !to.valid())
        return false;

    const Piece& piece = board_[from.row][from.col];
    if (piece.type == PieceType::None || piece.color != playerColor_)
        return false;

    const std::vector<Move> legal = GenerateLegalMovesFrom(from);
    for (const Move& move : legal)
    {
        if (move.to == to)
        {
            outMove = move;
            return true;
        }
    }

    return false;
}

void ChessApp::ClearPendingPremove()
{
    pendingPremoveActive_ = false;
    pendingPremoveAwaitingConfirmation_ = false;
    pendingPremoveMove_ = Move{};
    pendingPremoveColor_ = PieceColor::None;
}

void ChessApp::SetPendingPremove(const Move& move)
{
    pendingPremoveActive_ = true;
    pendingPremoveAwaitingConfirmation_ = false;
    pendingPremoveMove_ = move;
    pendingPremoveColor_ = playerColor_;
    selected_ = move.from;
    selectedMoves_.clear();
    engineStatusText_ = L"Premove queued.";
    RequestRepaint();
}

void ChessApp::BeginPremoveSelection(Square from)
{
    if (!IsPremoveInputWindow() || !IsPremoveSourcePiece(from))
        return;

    selected_ = from;
    selectedMoves_ = GenerateLegalMovesFrom(from);
    engineStatusText_ = L"Premove source selected. Click or drag to the target square.";
    RequestRepaint();
}

bool ChessApp::HandlePremoveClick(Square clicked)
{
    if (!IsPremoveInputWindow() || !clicked.valid())
        return false;

    if (selected_.valid() && IsPremoveSourcePiece(selected_))
    {
        Move move{};
        if (FindLegalPremoveMove(selected_, clicked, move))
        {
            SetPendingPremove(move);
            return true;
        }
    }

    if (IsPremoveSourcePiece(clicked))
    {
        BeginPremoveSelection(clicked);
        return true;
    }

    if (selected_.valid())
    {
        ClearSelection();
        RequestRepaint();
        return true;
    }

    return false;
}

bool ChessApp::QueuePremoveFromDrag(Square destination)
{
    if (!IsPremoveInputWindow() || !destination.valid())
        return false;

    Move move{};
    if (!FindLegalPremoveMove(playableDragFrom_, destination, move))
        return false;

    SetPendingPremove(move);
    return true;
}

bool ChessApp::TryApplyPendingPremove()
{
    if (!pendingPremoveActive_ || pendingPremoveAwaitingConfirmation_)
        return false;

    if (currentTurn_ != playerColor_)
        return false;

    Move legalMove{};
    if (!FindLegalPremoveMove(pendingPremoveMove_.from, pendingPremoveMove_.to, legalMove))
    {
        ClearPendingPremove();
        ClearSelection();
        engineStatusText_ = L"Premove cancelled: no longer legal.";
        RequestRepaint();
        return false;
    }

    // Keep the original promotion selection if the queued move was a promotion.
    if (pendingPremoveMove_.promotion != PieceType::None)
        legalMove.promotion = pendingPremoveMove_.promotion;

    if (appMode_ == AppMode::RemotePlay)
    {
        if (!IsRemoteExtensionReady() || HasRemoteMoveInFlight())
            return false;

        const std::string beforeFen = BuildFen();
        const std::string uci = MoveToUci(legalMove);
        if (!BeginRemoteLocalMove(uci, beforeFen))
            return false;

        pendingPremoveMove_ = legalMove;
        pendingPremoveAwaitingConfirmation_ = true;
        ClearSelection();

        engineStatusText_ = L"Remote Play premove sent to extension; waiting for browser confirmation.";
        UpdateGameStatus();
        RequestRepaint();
        return true;
    }

    ClearPendingPremove();
    ClearSelection();
    ApplyHumanChosenMove(legalMove);
    return true;
}
