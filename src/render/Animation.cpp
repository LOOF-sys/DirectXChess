// Live piece animations and smooth eval-bar interpolation.

#include "app/ChessApp.h"

void ChessApp::StartLivePieceAnimation(
    const Board& finalBoard,
    Piece piece,
    const std::vector<Square>& path,
    const Board* animationBaseOverride)
{
    if (!pieceAnimationsEnabled_ || path.size() < 2 || IsViewingHistory() || variationActive_)
        return;
    const Square destination = path.back();
    if (animationBaseOverride)
    {
        // Checkers keeps jumped pieces on the board until the complete
        // multi-capture sequence finishes. Animate over the before-board
        // with only the moving source removed, then reveal the final board.
        livePieceAnimationBaseBoard_ = *animationBaseOverride;
        const Square source = path.front();
        if (source.valid())
            livePieceAnimationBaseBoard_[source.row][source.col] = Piece{};
    }
    else
    {
        livePieceAnimationBaseBoard_ = finalBoard;
        if (destination.valid())
            livePieceAnimationBaseBoard_[destination.row][destination.col] = Piece{};
    }
    livePieceAnimationPiece_ = piece;
    livePieceAnimationFrom_ = path.front();
    livePieceAnimationTo_ = destination;
    livePieceAnimationPath_ = path;
    livePieceAnimationStartTick_ = GetTickCount();
    livePieceAnimationDurationMs_ = static_cast<DWORD>(
        ClampInt(170 + static_cast<int>(path.size() - 2) * 90, 170, 650));
    livePieceAnimationActive_ = true;
}

void ChessApp::CancelLivePieceAnimation()
{
    const bool wasActive = livePieceAnimationActive_;
    livePieceAnimationActive_ = false;
    livePieceAnimationPiece_ = Piece{};
    livePieceAnimationFrom_ = {};
    livePieceAnimationTo_ = {};
    livePieceAnimationPath_.clear();

    // Some cancellation paths run outside WM_TIMER (board reset, navigation,
    // mode/rule changes). Make the final authoritative board visible immediately
    // instead of leaving the last temporary animation base board on screen.
    if (wasActive && hwnd_ && !closing_.load())
        RequestRepaint();
}

double ChessApp::EvalBarShare() const
{
    return evalValid_ ? EvalShare(evalHasMate_, evalWhiteMate_, evalWhiteCp_) : 0.5;
}

void ChessApp::SnapSmoothEvalToCurrentTarget()
{
    smoothEvalShare_ = EvalBarShare();
    smoothEvalAnimating_ = false;
}

void ChessApp::UpdateLiveAnimations()
{
    const DWORD now = GetTickCount();
    if (livePieceAnimationActive_ &&
        now - livePieceAnimationStartTick_ >= livePieceAnimationDurationMs_)
    {
        CancelLivePieceAnimation();
    }

    const double target = EvalBarShare();
    if (!smoothEvalEnabled_ || std::abs(smoothEvalShare_ - target) < 0.002)
    {
        smoothEvalShare_ = target;
        smoothEvalAnimating_ = false;
        return;
    }
    const DWORD elapsed = smoothEvalAnimating_ ? std::max<DWORD>(1, now - smoothEvalLastTick_) : 16;
    smoothEvalAnimating_ = true;
    smoothEvalLastTick_ = now;
    smoothEvalShare_ += (target - smoothEvalShare_) * (1.0 - std::exp(-static_cast<double>(elapsed) / 120.0));
}
