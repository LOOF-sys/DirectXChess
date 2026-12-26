// Game clock state, formatting and remote clock sync.

#include "app/ChessApp.h"

int ChessApp::ClockInputSecondsNoWrite() const
{
    return ReadIntEditNoWrite(clockEdit_, 0, 0, 86400);
}

int ChessApp::ClockInputMsNoWrite() const
{
    return ClockInputSecondsNoWrite() * 1000;
}

int ChessApp::TimePercentNoWrite() const
{
    return ReadIntEditNoWrite(timePercentEdit_, 0, 0, 100);
}

int ChessApp::ReadTimePercent()
{
    return ReadIntEdit(timePercentEdit_, 0, 0, 100);
}

int ChessApp::DynamicIncrementFromRemainingMs(int remainingMs, int timePercent)
{
    remainingMs = std::max(0, remainingMs);
    timePercent = ClampInt(timePercent, 0, 100);
    const long long scaled = static_cast<long long>(remainingMs) * timePercent;
    return static_cast<int>(scaled / 100LL);
}

bool ChessApp::IsClockEnabled() const
{
    return appMode_ != AppMode::Puzzles && ClockInputSecondsNoWrite() > 0;
}

bool ChessApp::IsGameClockExpired() const
{
    return IsClockEnabled() &&
        ((whiteClockMs_ <= 0 && currentTurn_ == PieceColor::White) ||
            (blackClockMs_ <= 0 && currentTurn_ == PieceColor::Black));
}

void ChessApp::ResetGameClockFromInput(bool clearStatus)
{
    const int initialMs = ClockInputMsNoWrite();
    whiteClockMs_ = initialMs;
    blackClockMs_ = initialMs;
    gameClockStarted_ = false;
    gameClockLastTick_ = 0;
    gameClockExpired_ = false;

    if (initialMs <= 0)
    {
        if (clearStatus)
            engineStatusText_ = L"Clock off.";
        return;
    }

    if (clearStatus)
    {
        engineStatusText_ = L"Clock reset to ";
        engineStatusText_ += std::to_wstring(initialMs / 1000);
        engineStatusText_ += L" seconds.";
    }
}

void ChessApp::StartGameClockIfNeeded()
{
    if (!IsClockEnabled() || gameClockStarted_ || gameOver_)
        return;

    if (whiteClockMs_ <= 0 || blackClockMs_ <= 0)
        ResetGameClockFromInput(false);

    gameClockStarted_ = true;
    gameClockLastTick_ = GetTickCount();
}

void ChessApp::StampLatestMoveClockSnapshot()
{
    if (history_.empty() || !IsClockEnabled())
        return;
    MoveRecord& record = history_.back();
    record.hasClockSnapshot = true;
    record.whiteClockAfterMs = std::max(0, whiteClockMs_);
    record.blackClockAfterMs = std::max(0, blackClockMs_);
}

std::wstring ChessApp::CurrentGameResultDisplayText() const
{
    if (gameEndedOnTime_)
        return gameResultText_;
    if (!gameOver_)
        return RecordedResultText();
    if (!gameResultText_.empty())
        return gameResultText_;

    const bool inCheck = IsKingInCheck(board_, currentTurn_);
    const bool hasMoves = HasAnyLegalMoves(currentTurn_);
    if (!hasMoves && inCheck)
        return currentTurn_ == PieceColor::White
        ? L"Black won by checkmate"
        : L"White won by checkmate";
    if (!hasMoves && !inCheck)
        return L"Draw by stalemate";
    return L"Game over";
}

std::wstring ChessApp::TurnStatusForColor(PieceColor turn)
{
    return turn == PieceColor::Black ? L"Black to move" : L"White to move";
}

void ChessApp::ApplyRemoteClockSyncFromJson(const std::string& body, bool resetAndStartIfMissing)
{
    if (!IsClockEnabled())
        return;

    const unsigned long long missing = ~0ULL;
    const unsigned long long whiteRaw = JsonUnsignedLongLongValue(body, "whiteTimeMs", missing);
    const unsigned long long blackRaw = JsonUnsignedLongLongValue(body, "blackTimeMs", missing);

    const bool hasWhite = whiteRaw != missing;
    const bool hasBlack = blackRaw != missing;
    if (hasWhite && hasBlack)
    {
        constexpr unsigned long long kMaxClockMs = 86400ULL * 1000ULL;
        whiteClockMs_ = static_cast<int>(std::min(whiteRaw, kMaxClockMs));
        blackClockMs_ = static_cast<int>(std::min(blackRaw, kMaxClockMs));
        gameClockStarted_ = true;
        gameClockLastTick_ = GetTickCount();
        gameClockExpired_ = false;
        StampLatestMoveClockSnapshot();
        return;
    }

    if (resetAndStartIfMissing)
    {
        ResetGameClockFromInput(false);
        if (ClockInputMsNoWrite() > 0)
        {
            gameClockStarted_ = true;
            gameClockLastTick_ = GetTickCount();
            gameClockExpired_ = false;
        }
    }
    StampLatestMoveClockSnapshot();
}

void ChessApp::UpdateGameClockFromTick()
{
    if (!IsClockEnabled())
    {
        if (whiteClockMs_ != 0 || blackClockMs_ != 0 || gameClockStarted_)
            ResetGameClockFromInput(false);
        return;
    }

    if (!gameClockStarted_ || gameOver_ || gameClockExpired_)
        return;

    const DWORD now = GetTickCount();
    if (gameClockLastTick_ == 0)
    {
        gameClockLastTick_ = now;
        return;
    }

    const DWORD elapsed = now - gameClockLastTick_;
    gameClockLastTick_ = now;
    if (elapsed == 0)
        return;

    int* activeClock = currentTurn_ == PieceColor::Black ? &blackClockMs_ : &whiteClockMs_;
    *activeClock = std::max(0, *activeClock - static_cast<int>(elapsed));

    if (*activeClock == 0)
    {
        gameClockExpired_ = true;
        gameEndedOnTime_ = true;
        timedOutColor_ = currentTurn_;
        gameOver_ = true;
        const PieceColor opponent = Opponent(currentTurn_);
        if (!IsCheckersVariant(boardVariant_) && !HasMatingMaterial(board_, opponent))
        {
            // Running out of time only loses if the opponent could still
            // possibly checkmate; against a bare king it is a draw.
            gameWinner_ = PieceColor::None;
            gameResultText_ = currentTurn_ == PieceColor::White
                ? L"Draw: White ran out of time, but Black cannot checkmate"
                : L"Draw: Black ran out of time, but White cannot checkmate";
        }
        else
        {
            gameWinner_ = opponent;
            gameResultText_ = gameWinner_ == PieceColor::White
                ? L"White won on time"
                : L"Black won on time";
        }
        RequestPlayEngineRestartDeferred(L"game ended on time", 0, false);
        engineStatusText_ = gameResultText_;
        StampLatestMoveClockSnapshot();
    }
}

bool ChessApp::HasMatingMaterial(const Board& board, PieceColor color)
{
    if (IsInsufficientMaterial(board))
        return false;
    for (const auto& row : board)
    {
        for (const Piece& piece : row)
        {
            if (piece.color == color && piece.type != PieceType::None && piece.type != PieceType::King)
                return true;
        }
    }
    return false;
}

void ChessApp::CreditMoveIncrement(PieceColor mover)
{
    // "Time %" is a per-move increment (a percentage of the mover's remaining
    // time). Engines are told about it through winc/binc, so the mover has to
    // actually receive it, otherwise engines budget for time they never get.
    // Remote Play takes its clocks from the website instead.
    if (!IsClockEnabled() || !gameClockStarted_ || gameClockExpired_ || gameOver_ ||
        appMode_ == AppMode::RemotePlay)
        return;

    constexpr int kMaxClockMs = 86400 * 1000;
    int& clock = mover == PieceColor::Black ? blackClockMs_ : whiteClockMs_;
    const int increment = DynamicIncrementFromRemainingMs(clock, TimePercentNoWrite());
    clock = std::min(kMaxClockMs, clock + increment);
}

void ChessApp::FillClockSettings(EngineSettings& settings)
{
    UpdateGameClockFromTick();

    const int initialMs = ClockInputMsNoWrite();
    settings.clockEnabled = initialMs > 0;
    settings.timePercent = TimePercentNoWrite();
    if (!settings.clockEnabled)
    {
        settings.whiteTimeMs = 0;
        settings.blackTimeMs = 0;
        settings.whiteIncrementMs = 0;
        settings.blackIncrementMs = 0;
        return;
    }

    if (whiteClockMs_ <= 0 && blackClockMs_ <= 0)
    {
        whiteClockMs_ = initialMs;
        blackClockMs_ = initialMs;
    }

    settings.whiteTimeMs = std::max(1, whiteClockMs_);
    settings.blackTimeMs = std::max(1, blackClockMs_);
    settings.whiteIncrementMs = DynamicIncrementFromRemainingMs(
        settings.whiteTimeMs, settings.timePercent);
    settings.blackIncrementMs = DynamicIncrementFromRemainingMs(
        settings.blackTimeMs, settings.timePercent);
}

