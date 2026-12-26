// Move-history viewing and navigation.
//
// Browsing only changes which position is shown. Evaluations, engine lines and
// classifications belong to positions and moves, so there is nothing to save or
// restore here; RefreshAnalysis() lets the engine follow the board.

#include "app/ChessApp.h"

bool ChessApp::IsViewingHistory() const
{
    return viewedPly_ >= 0;
}

const ChessApp::Board& ChessApp::DisplayBoardForDrawing() const
{
    if (variationActive_)
        return board_;
    return IsViewingHistory() ? viewedBoard_ : board_;
}

PieceColor ChessApp::DisplayTurnForDrawing() const
{
    if (variationActive_ || !IsViewingHistory())
        return currentTurn_;
    if (viewedPly_ <= 0)
        return history_.empty() ? currentTurn_ : history_.front().mover;
    if (viewedPly_ <= static_cast<int>(history_.size()))
        return history_[static_cast<size_t>(viewedPly_ - 1)].turnAfter;
    return currentTurn_;
}

bool ChessApp::GetDisplayedMoveBadge(Square& square, MoveQualityKind& kind, bool& topMove) const
{
    const MoveRecord* move = DisplayedMove();
    if (!move || !move->hasQualityMarker || !move->to.valid() || move->qualityKind == MoveQualityKind::None)
        return false;
    square = move->to;
    kind = move->qualityKind;
    topMove = move->engineTopMove;
    return true;
}

void ChessApp::RefreshViewedBoard()
{
    if (viewedPly_ > static_cast<int>(history_.size()))
        viewedPly_ = -1;
    if (!IsViewingHistory())
        viewedBoard_ = board_;
    else if (viewedPly_ == 0)
        viewedBoard_ = initialBoard_;
    else
        viewedBoard_ = history_[static_cast<size_t>(viewedPly_ - 1)].boardAfter;
    ClearSelection();
}

void ChessApp::ShowPly(int ply)
{
    // The position after the last move is the live board, where play goes on.
    LeaveVariation();
    const int last = static_cast<int>(history_.size());
    viewedPly_ = ply >= last ? -1 : std::max(0, ply);
    CancelLivePieceAnimation();
    ClearPlayableDrag();
    RefreshViewedBoard();
    UpdateMoveNavButtons();
    UpdateGameStatus();
    RefreshAnalysis();
    RequestRepaint();
}

void ChessApp::NavigateMoveHistory(int direction)
{
    if (appMode_ == AppMode::NoOperation || history_.empty())
        return;
    if (variationActive_)
    {
        if (direction < 0)
            HandleVariationBack();
        else if (direction > 0)
            HandleVariationForward();
        return;
    }
    const int shown = DashboardActivePly();
    const int target = ClampInt(shown + (direction < 0 ? -1 : 1), 0, static_cast<int>(history_.size()));
    if (target != shown)
        ShowPly(target);
}

void ChessApp::JumpMoveHistoryToStart()
{
    // On the gray board the buttons walk the what-if line.
    if (variationActive_)
        ShowVariationPly(0);
    else if (!history_.empty())
        ShowPly(0);
}

void ChessApp::JumpMoveHistoryToEnd()
{
    if (variationActive_)
        ShowVariationPly(static_cast<int>(variationLine_.size()));
    else if (!history_.empty())
        ShowPly(static_cast<int>(history_.size()));
}

bool ChessApp::ViewMoveQualityHistoryIndex(int historyIndex)
{
    if (historyIndex < 0 || historyIndex >= static_cast<int>(history_.size()))
        return false;
    ShowPly(historyIndex + 1);
    return true;
}

bool ChessApp::JumpToFirstMoveWithQuality(MoveQualityKind kind, PieceColor side)
{
    if (kind == MoveQualityKind::None)
        return false;

    selectedMoveQualityKind_ = kind;

    for (int i = 0; i < static_cast<int>(history_.size()); ++i)
    {
        const MoveRecord& record = history_[static_cast<size_t>(i)];
        if (record.qualityKind != kind)
            continue;
        if (side != PieceColor::None && record.mover != side)
            continue;

        return ViewMoveQualityHistoryIndex(i);
    }

    RequestRepaint();
    return true;
}

bool ChessApp::NavigateSelectedMoveQuality(int direction)
{
    if (selectedMoveQualityKind_ == MoveQualityKind::None || history_.empty())
        return false;

    const int total = static_cast<int>(history_.size());
    const int current = std::max(0, DashboardActivePly() - 1);
    const int step = direction < 0 ? -1 : 1;
    for (int scanned = 1; scanned <= total; ++scanned)
    {
        int index = (current + step * scanned) % total;
        if (index < 0)
            index += total;

        if (history_[static_cast<size_t>(index)].qualityKind == selectedMoveQualityKind_)
            return ViewMoveQualityHistoryIndex(index);
    }

    return false;
}

void ChessApp::UpdateMoveNavButtons()
{
    bool back = false;
    bool forward = false;
    bool start = false;
    bool end = false;
    if (variationActive_)
    {
        // One more step back from the first position leaves the gray board, and
        // a step forward at the end follows the engine's best move.
        back = true;
        start = variationPly_ > 0;
        end = variationPly_ < static_cast<int>(variationLine_.size());
        forward = end || !BestMoveForShownPosition().empty();
    }
    else if (!history_.empty() && appMode_ != AppMode::NoOperation)
    {
        const int shown = DashboardActivePly();
        back = start = shown > 0;
        forward = end = shown < static_cast<int>(history_.size());
    }
    UiSetEnabled(firstMoveButton_, start);
    UiSetEnabled(prevMoveButton_, back);
    UiSetEnabled(nextMoveButton_, forward);
    UiSetEnabled(lastMoveButton_, end);
}
