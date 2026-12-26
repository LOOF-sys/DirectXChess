// Custom-play board mutations and typed board commands.

#include "app/ChessApp.h"

bool ChessApp::CustomMutationCommandsAllowed() const
{
    // The configurator remains visible in every mode and legal move syntax is
    // accepted there, but unrestricted movement/spawn/delete/turn editing is
    // deliberately confined to Custom play. This prevents a stale engine
    // result from being applied to a board that was structurally rewritten.
    return appMode_ == AppMode::CustomPlay;
}

void ChessApp::BeginCustomBoardMutation()
{
    // Invalidate every result that belongs to the previous board. Analysis
    // workers are asked to stop; play-engine replies are invalidated by token
    // and ignored if they arrive later. Engines are not destroyed, so leaving
    // Custom play does not require a costly engine reload.
    RequestPlayEngineRestartDeferred(L"custom board mutation", 0, false);
    engineThinking_ = playEngineJobCount_.load(std::memory_order_acquire) > 0;
    ClearRecordedResult();
    evalValid_ = false;
    ClearPendingPremove();
    ClearSelection();
    CancelLivePieceAnimation();
    SnapSmoothEvalToCurrentTarget();
}

void ChessApp::RecordCustomBoardAction(
    const Board& beforeBoard,
    PieceColor mover,
    Square from,
    Square to,
    const std::string& notation,
    const std::string& beforePosition,
    int materialBefore,
    Piece animatedPiece,
    const std::vector<Square>& animationPath)
{
    MoveRecord record{};
    record.boardVariant = boardVariant_;
    record.san = notation;
    // Export animation/path reconstruction must not depend on whether the
    // human-facing notation is legal SAN. A real source/destination pair is
    // always stored as coordinate transport; spawn/delete actions have no path.
    record.uci = from.valid() && to.valid() && from != to
        ? SquareToUci(from) + SquareToUci(to)
        : std::string{};
    record.mover = mover;
    record.customAction = !IsCheckersVariant(boardVariant_);
    record.from = from;
    record.to = to;
    record.boardAfter = board_;
    record.turnAfter = currentTurn_;
    record.beforeFen = beforePosition;
    record.afterFen = BuildFen();
    record.materialBefore = materialBefore;
    record.materialAfter = MaterialScoreFor(mover);
    record.hasClockSnapshot = IsClockEnabled();
    record.whiteClockAfterMs = std::max(0, whiteClockMs_);
    record.blackClockAfterMs = std::max(0, blackClockMs_);
    history_.push_back(std::move(record));
    lastMoveFromSquare_ = from;
    lastMoveToSquare_ = to;
    viewedPly_ = -1;
    viewedBoard_ = board_;
    UpdateReviewSummary();
    UpdateMoveNavButtons();
    if (animatedPiece.type != PieceType::None)
        StartLivePieceAnimation(board_, animatedPiece, animationPath);
    (void)beforeBoard;
}

bool ChessApp::ApplyArbitraryMove(Square from, Square to, const std::string& notation)
{
    if (!CustomMutationCommandsAllowed() || !from.valid() || !to.valid())
        return false;
    const Piece moving = board_[from.row][from.col];
    if (moving.type == PieceType::None)
        return false;
    BeginCustomBoardMutation();
    const Board beforeBoard = board_;
    const std::string beforePosition = BuildFen();
    const PieceColor mover = moving.color;
    const int materialBefore = MaterialScoreFor(mover);
    const bool capture = board_[to.row][to.col].type != PieceType::None;
    board_[from.row][from.col] = Piece{};
    board_[to.row][to.col] = moving;
    currentTurn_ = Opponent(mover);
    enPassantTarget_ = {};
    castlingRights_ = CastlingRights{};
    ++halfmoveClock_;
    if (mover == PieceColor::Black)
        ++fullmoveNumber_;
    gameOver_ = false;
    gameEndedOnTime_ = false;
    gameWinner_ = PieceColor::None;
    gameResultText_.clear();
    RecordCustomBoardAction(beforeBoard, mover, from, to, notation,
        beforePosition, materialBefore, moving, { from, to });
    PlayMoveSound(capture);
    return true;
}

bool ChessApp::ApplySpawnOrDelete(Piece piece, Square target, bool remove, const std::string& notation)
{
    if (!CustomMutationCommandsAllowed() || !target.valid())
        return false;
    BeginCustomBoardMutation();
    const Board beforeBoard = board_;
    const std::string beforePosition = BuildFen();
    const Piece old = board_[target.row][target.col];
    const PieceColor mover = remove
        ? (old.color == PieceColor::None ? currentTurn_ : old.color)
        : piece.color;
    const int materialBefore = MaterialScoreFor(mover);
    board_[target.row][target.col] = remove ? Piece{} : piece;
    currentTurn_ = Opponent(mover == PieceColor::None ? PieceColor::White : mover);
    gameOver_ = false;
    gameEndedOnTime_ = false;
    gameWinner_ = PieceColor::None;
    gameResultText_.clear();
    RecordCustomBoardAction(beforeBoard, mover, {}, target, notation,
        beforePosition, materialBefore, piece, {});
    PlayMoveSound(old.type != PieceType::None);
    return true;
}

void ChessApp::MakeCheckersMove(const CheckersMove& move, bool recordHistory, bool playFeedback)
{
    if (!move.valid())
        return;
    const Piece movingBefore = board_[move.from().row][move.from().col];
    const PieceColor mover = movingBefore.color;
    const Board beforeBoard = board_;
    std::string beforePosition;
    int materialBefore = 0;
    if (recordHistory)
    {
        StartGameClockIfNeeded();
        UpdateGameClockFromTick();
        beforePosition = BuildFen();
        materialBefore = MaterialScoreFor(mover);
    }

    ApplyCheckersMoveToBoard(board_, move);
    if (mover == PieceColor::White)
        ++fullmoveNumber_;
    currentTurn_ = Opponent(mover);
    halfmoveClock_ = move.capture ? 0 : halfmoveClock_ + 1;
    enPassantTarget_ = {};
    castlingRights_ = CastlingRights{};

    if (recordHistory)
    {
        CreditMoveIncrement(mover);
        MoveRecord record{};
        record.boardVariant = boardVariant_;
        record.san = CheckersMoveToPdn(move);
        record.uci = record.san;
        record.mover = mover;
        record.from = move.from();
        record.to = move.to();
        record.boardAfter = board_;
        record.turnAfter = currentTurn_;
        record.beforeFen = beforePosition;
        record.afterFen = BuildFen();
        record.materialBefore = materialBefore;
        record.materialAfter = MaterialScoreFor(mover);
        record.hasClockSnapshot = IsClockEnabled();
        record.whiteClockAfterMs = std::max(0, whiteClockMs_);
        record.blackClockAfterMs = std::max(0, blackClockMs_);
        history_.push_back(std::move(record));
        lastMoveFromSquare_ = move.from();
        lastMoveToSquare_ = move.to();
        viewedPly_ = -1;
        viewedBoard_ = board_;
        UpdateReviewSummary();
        UpdateMoveNavButtons();
        StartGameClockIfNeeded();
        CheckEnabledDrawRulesAfterMove();
    }

    if (playFeedback)
    {
        StartLivePieceAnimation(board_, movingBefore, move.path, &beforeBoard);
        PlayMoveSound(move.capture);
    }
}

bool ChessApp::ApplyTypedBoardCommand(const std::wstring& rawCommand)
{
    const std::wstring command = TrimWideText(rawCommand);
    const std::wstring lower = LowerWideText(command);
    if (command.empty())
        return false;

    if (lower == L"turn white" || lower == L"white to move")
    {
        if (!CustomMutationCommandsAllowed())
            return false;
        BeginCustomBoardMutation();
        currentTurn_ = PieceColor::White;
        viewedPly_ = -1;
        viewedBoard_ = board_;
        gameOver_ = false;
        gameEndedOnTime_ = false;
        gameWinner_ = PieceColor::None;
        gameResultText_.clear();
        return true;
    }
    if (lower == L"turn black" || lower == L"black to move")
    {
        if (!CustomMutationCommandsAllowed())
            return false;
        BeginCustomBoardMutation();
        currentTurn_ = PieceColor::Black;
        viewedPly_ = -1;
        viewedBoard_ = board_;
        gameOver_ = false;
        gameEndedOnTime_ = false;
        gameWinner_ = PieceColor::None;
        gameResultText_.clear();
        return true;
    }
    if (lower == L"standard")
    {
        SetBoardVariant(BoardVariant::Standard, true);
        return true;
    }
    if (lower == L"checkers")
    {
        SetBoardVariant(BoardVariant::Checkers, true);
        return true;
    }
    if (lower == L"complex-checkers" || lower == L"complex checkers")
    {
        SetBoardVariant(BoardVariant::ComplexCheckers, true);
        return true;
    }
    if (lower == L"reset")
    {
        SetBoardVariant(boardVariant_, true);
        return true;
    }
    if (lower == L"clear" || lower == L"clear board")
    {
        if (!CustomMutationCommandsAllowed())
            return false;
        BeginCustomBoardMutation();
        for (auto& row : board_)
            for (Piece& piece : row)
                piece = Piece{};
        initialBoard_ = board_;
        history_.clear();
        currentTurn_ = IsCheckersVariant(boardVariant_) ? PieceColor::Black : PieceColor::White;
        castlingRights_ = CastlingRights{};
        enPassantTarget_ = {};
        halfmoveClock_ = 0;
        fullmoveNumber_ = 1;
        viewedPly_ = -1;
        viewedBoard_ = board_;
        lastMoveFromSquare_ = {};
        lastMoveToSquare_ = {};
        gameOver_ = false;
        gameEndedOnTime_ = false;
        gameWinner_ = PieceColor::None;
        gameResultText_.clear();
        UpdateReviewSummary();
        UpdateMoveNavButtons();
        return true;
    }

    if (lower.rfind(L"clear ", 0) == 0 || lower.rfind(L"empty ", 0) == 0)
    {
        if (!CustomMutationCommandsAllowed())
            return false;
        const size_t space = command.find(L' ');
        const std::wstring targetText = TrimWideText(command.substr(space + 1));
        Square target{};
        if (IsCheckersVariant(boardVariant_))
        {
            if (!TryParseCheckersPlacementToken(targetText, target))
                return false;
        }
        else if (!TryParseBoardCoordinate(targetText, target))
        {
            return false;
        }
        return ApplySpawnOrDelete(Piece{}, target, true, WideToUtf8(command));
    }

    const size_t at = command.find(L'@');
    if (at != std::wstring::npos && at >= 2)
    {
        if (!CustomMutationCommandsAllowed())
            return false;
        const std::wstring pieceToken = LowerWideText(TrimWideText(command.substr(0, at)));
        const std::wstring targetToken = TrimWideText(command.substr(at + 1));
        if (pieceToken.size() < 2)
            return false;
        const PieceColor color = pieceToken[0] == L'w' ? PieceColor::White :
            (pieceToken[0] == L'b' ? PieceColor::Black : PieceColor::None);
        if (color == PieceColor::None)
            return false;
        PieceType type = PieceType::None;
        switch (pieceToken[1])
        {
        case L'p': case L'm': type = PieceType::Pawn; break;
        case L'n': type = PieceType::Knight; break;
        case L'b': type = PieceType::Bishop; break;
        case L'r': type = PieceType::Rook; break;
        case L'q': type = PieceType::Queen; break;
        case L'k': type = PieceType::King; break;
        default: return false;
        }
        if (IsCheckersVariant(boardVariant_) && type != PieceType::Pawn && type != PieceType::King)
            return false;
        Square target{};
        if (IsCheckersVariant(boardVariant_))
        {
            if (!TryParseCheckersPlacementToken(targetToken, target))
                return false;
        }
        else if (!TryParseBoardCoordinate(targetToken, target))
        {
            return false;
        }
        return ApplySpawnOrDelete(Piece{ type, color }, target, false, WideToUtf8(command));
    }

    if (IsCheckersVariant(boardVariant_))
    {
        std::vector<Square> path;
        bool capture = false;
        if (!TryParseCheckersPathToken(command, path, capture))
            return false;
        if (appMode_ == AppMode::CustomPlay)
        {
            if (board_[path.front().row][path.front().col].type == PieceType::None)
                return false;

            CheckersMove arbitrary{};
            if (!capture && path.size() == 2 &&
                BuildCustomCheckersJumpFromEndpoints(path.front(), path.back(), arbitrary))
            {
                return ApplyCustomCheckersMove(arbitrary);
            }

            arbitrary.path = path;
            arbitrary.capture = capture;
            if (capture)
            {
                for (size_t i = 1; i < path.size(); ++i)
                {
                    const Square mid{ (path[i - 1].row + path[i].row) / 2,
                        (path[i - 1].col + path[i].col) / 2 };
                    if (mid.valid())
                        arbitrary.captured.push_back(mid);
                }
            }
            const Piece moving = board_[path.front().row][path.front().col];
            arbitrary.promotes = moving.type == PieceType::Pawn &&
                ((moving.color == PieceColor::White && path.back().row == 0) ||
                    (moving.color == PieceColor::Black && path.back().row == 7));
            return ApplyCustomCheckersMove(arbitrary);
        }
        if (const CheckersMove* legal = FindLegalCheckersMoveByPath(path))
        {
            PrepareBoardConfiguratorMoveOverride();
            ApplyHumanChosenCheckersMove(*legal);
            return true;
        }
        return false;
    }

    // "e4", "Nf3", "O-O", "e7e8q"
    const std::string text = WideToUtf8(command);
    if (appMode_ == AppMode::CustomPlay)
    {
        // Free play takes any two squares; otherwise the move has to make sense.
        std::wstring compact;
        for (wchar_t ch : command)
        {
            if (!iswspace(ch) && ch != L'-')
                compact.push_back(ch);
        }
        Square from{};
        Square to{};
        if (compact.size() >= 4 && TryParseBoardCoordinate(compact.substr(0, 2), from) && TryParseBoardCoordinate(compact.substr(2, 2), to))
            return ApplyArbitraryMove(from, to, text);
        Move move{};
        return FindLegalMoveFromSan(text, move) && ApplyArbitraryMove(move.from, move.to, text);
    }

    Move move{};
    bool found = false;
    if (MovesBranchOff())
        OnShownPosition([&]() { found = FindLegalMoveFromSan(text, move); });
    else
        found = FindLegalMoveFromSan(text, move);
    if (!found)
        return false;
    if (MovesBranchOff())
        PlayBranchMove(move);
    else
    {
        PrepareBoardConfiguratorMoveOverride();
        ApplyHumanChosenMove(move);
    }
    return true;
}

void ChessApp::ApplyBoardConfiguratorMoveText()
{
    const std::wstring command = UiGetText(boardConfigMoveEdit_);
    if (command.empty())
    {
        engineStatusText_ = L"Type a move such as e4, Nf3 or e2e4.";
        RequestRepaint();
        return;
    }
    if (appMode_ == AppMode::Puzzles)
    {
        // A typed move answers the puzzle like one made on the board.
        Move move{};
        if (PuzzleAcceptsMoves() && FindLegalMoveFromSan(WideToUtf8(command), move))
        {
            UiSetText(boardConfigMoveEdit_, L"");
            OnPuzzleMove(move);
        }
        return;
    }
    if (!ApplyBoardConfiguratorCommand(command))
    {
        PlayInvalidSound();
        const std::wstring lower = LowerWideText(TrimWideText(command));
        const bool structural = lower == L"turn white" || lower == L"white to move" ||
            lower == L"turn black" || lower == L"black to move" ||
            lower == L"clear" || lower == L"clear board" ||
            lower.rfind(L"clear ", 0) == 0 || lower.rfind(L"empty ", 0) == 0 ||
            command.find(L'@') != std::wstring::npos;
        engineStatusText_ = structural && !CustomMutationCommandsAllowed()
            ? std::wstring(L"Pieces can only be placed or removed in Free play.")
            : L"\u201C" + command + L"\u201D is not a possible move here.";
    }
    else if (boardConfigMoveEdit_)
    {
        UiSetText(boardConfigMoveEdit_, L"");
    }
    UpdateGameStatus();
    RequestRepaint();
}

bool ChessApp::ApplyBoardConfiguratorCommand(const std::wstring& command)
{
    return ApplyTypedBoardCommand(command);
}
