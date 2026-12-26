// Board-editor mouse handling and editing state.

#include "app/ChessApp.h"

Piece ChessApp::EditorPieceFromMenuId(int id)
{
    switch (id)
    {
    case ID_EDIT_WHITE_KING:   return Piece{ PieceType::King, PieceColor::White };
    case ID_EDIT_WHITE_QUEEN:  return Piece{ PieceType::Queen, PieceColor::White };
    case ID_EDIT_WHITE_ROOK:   return Piece{ PieceType::Rook, PieceColor::White };
    case ID_EDIT_WHITE_BISHOP: return Piece{ PieceType::Bishop, PieceColor::White };
    case ID_EDIT_WHITE_KNIGHT: return Piece{ PieceType::Knight, PieceColor::White };
    case ID_EDIT_WHITE_PAWN:   return Piece{ PieceType::Pawn, PieceColor::White };
    case ID_EDIT_BLACK_KING:   return Piece{ PieceType::King, PieceColor::Black };
    case ID_EDIT_BLACK_QUEEN:  return Piece{ PieceType::Queen, PieceColor::Black };
    case ID_EDIT_BLACK_ROOK:   return Piece{ PieceType::Rook, PieceColor::Black };
    case ID_EDIT_BLACK_BISHOP: return Piece{ PieceType::Bishop, PieceColor::Black };
    case ID_EDIT_BLACK_KNIGHT: return Piece{ PieceType::Knight, PieceColor::Black };
    case ID_EDIT_BLACK_PAWN:   return Piece{ PieceType::Pawn, PieceColor::Black };
    default:                   return Piece{};
    }
}

void ChessApp::MarkBoardEdited(const std::wstring& message)
{
    RequestPlayEngineRestartDeferred(L"board edited", 0, false);
    boardEditedPosition_ = true;
    engineThinking_ = playEngineJobCount_.load(std::memory_order_acquire) > 0;
    ClearPlayableDrag();
    ClearPendingPremove();

    // Board Edit changes the position layout; it is not a played move. The old
    // code forced White to move after every copy, drag-swap, placement, delete,
    // or clear operation. That silently changed a freshly reset Checkers board
    // from Black-to-move to White-to-move and made Play Engine start the wrong
    // side. Preserve the current side exactly. The fallback is only defensive
    // for malformed imported state where no side was assigned.
    if (currentTurn_ == PieceColor::None)
        currentTurn_ = IsCheckersVariant(boardVariant_)
        ? PieceColor::Black
        : PieceColor::White;

    castlingRights_ = CastlingRights{};
    enPassantTarget_ = {};
    halfmoveClock_ = 0;
    fullmoveNumber_ = 1;
    history_.clear();
    ClearRecordedResult();
    loadedTags_.clear();
    pgnWhiteName_.clear();
    pgnBlackName_.clear();
    UpdatePlayerNameFields();
    initialBoard_ = board_;
    viewedBoard_ = board_;
    viewedPly_ = -1;
    ClearSelection();
    lastMoveFromSquare_ = {};
    lastMoveToSquare_ = {};
    evalValid_ = false;
    UpdateReviewSummary();
    engineStatusText_ = message;
    UpdateMoveNavButtons();
    UpdateGameStatus();
    RequestRepaint();
}

void ChessApp::ClearBoardEditCopyMode(bool redraw)
{
    boardEditCopyActive_ = false;
    boardEditCopySource_ = {};
    boardEditCopyPiece_ = Piece{};
    boardEditCopyX_ = 0.0f;
    boardEditCopyY_ = 0.0f;
    if (redraw && hwnd_)
        RequestRepaint();
}

void ChessApp::OnBoardEditDoubleClick(int x, int y)
{
    if (appMode_ != AppMode::NoOperation || IsViewingHistory())
        return;

    const Square clicked = PointToSquare(static_cast<float>(x), static_cast<float>(y));
    if (!clicked.valid())
        return;

    const Piece clickedPiece = board_[clicked.row][clicked.col];
    if (clickedPiece.type == PieceType::None)
        return;

    boardEditDragging_ = false;
    boardEditDragFrom_ = {};
    boardEditDragPiece_ = Piece{};

    if (boardEditCopyActive_ && clicked == boardEditCopySource_ &&
        clickedPiece.type == boardEditCopyPiece_.type && clickedPiece.color == boardEditCopyPiece_.color)
    {
        ClearBoardEditCopyMode();
        engineStatusText_ = L"Board-edit copy mode cancelled.";
        UpdateGameStatus();
        return;
    }

    boardEditCopyActive_ = true;
    boardEditCopySource_ = clicked;
    boardEditCopyPiece_ = clickedPiece;
    boardEditCopyX_ = static_cast<float>(x);
    boardEditCopyY_ = static_cast<float>(y);
    engineStatusText_ = L"Board-edit copy mode active. Click squares to copy the selected piece; click the highlighted source piece to cancel.";
    UpdateGameStatus();
    RequestRepaint();
}

void ChessApp::OnBoardEditLeftDown(int x, int y)
{
    if (appMode_ != AppMode::NoOperation || IsViewingHistory())
        return;

    Square clicked = PointToSquare(static_cast<float>(x), static_cast<float>(y));

    if (boardEditCopyActive_)
    {
        boardEditCopyX_ = static_cast<float>(x);
        boardEditCopyY_ = static_cast<float>(y);

        if (!clicked.valid())
            return;

        const Piece clickedPiece = board_[clicked.row][clicked.col];
        if (clicked == boardEditCopySource_ &&
            clickedPiece.type == boardEditCopyPiece_.type && clickedPiece.color == boardEditCopyPiece_.color)
        {
            ClearBoardEditCopyMode(false);
            engineStatusText_ = L"Board-edit copy mode cancelled.";
            UpdateGameStatus();
            RequestRepaint();
            return;
        }

        const bool wasOccupied = clickedPiece.type != PieceType::None;
        board_[clicked.row][clicked.col] = boardEditCopyPiece_;
        PlayMoveSound(wasOccupied);
        MarkBoardEdited(L"Board edited by piece copy. Copy mode is still active; click the highlighted source piece to cancel.");
        return;
    }

    if (!clicked.valid() || board_[clicked.row][clicked.col].type == PieceType::None)
    {
        boardEditDragging_ = false;
        boardEditDragFrom_ = {};
        return;
    }

    boardEditDragging_ = true;
    boardEditDragFrom_ = clicked;
    boardEditDragPiece_ = board_[clicked.row][clicked.col];
    boardEditDragX_ = static_cast<float>(x);
    boardEditDragY_ = static_cast<float>(y);
    RequestRepaint();
}

void ChessApp::OnBoardEditMouseMove(int x, int y)
{
    if (!boardEditDragging_)
        return;

    boardEditDragX_ = static_cast<float>(x);
    boardEditDragY_ = static_cast<float>(y);
}

void ChessApp::OnBoardEditLeftUp(int x, int y)
{
    if (!boardEditDragging_)
        return;

    boardEditDragging_ = false;

    if (appMode_ != AppMode::NoOperation || IsViewingHistory())
    {
        boardEditDragFrom_ = {};
        boardEditDragPiece_ = Piece{};
        return;
    }

    Square destination = PointToSquare(static_cast<float>(x), static_cast<float>(y));
    Square source = boardEditDragFrom_;
    boardEditDragFrom_ = {};
    boardEditDragPiece_ = Piece{};

    if (!source.valid() || !destination.valid() || source == destination)
    {
        RequestRepaint();
        return;
    }

    const bool wasCaptureOrSwap = board_[destination.row][destination.col].type != PieceType::None;
    std::swap(board_[source.row][source.col], board_[destination.row][destination.col]);
    PlayMoveSound(wasCaptureOrSwap);
    MarkBoardEdited(L"Board edited by drag-swap. Any layout is allowed. Stockfish may reject unsupported fantasy positions, but the board will be kept.");
}
