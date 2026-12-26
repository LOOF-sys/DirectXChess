// Board setup, making moves, castling rights, game status and draw rules.

#include "app/ChessApp.h"

void ChessApp::SetBoardVariant(BoardVariant variant, bool resetPosition)
{
    if (appMode_ == AppMode::RemotePlay && variant != BoardVariant::Standard)
    {
        variant = BoardVariant::Standard;
        engineStatusText_ = L"Remote Play supports Standard boards only.";
    }
    if (appMode_ == AppMode::Puzzles)
        return;

    if (boardVariant_ == variant && !resetPosition)
        return;

    CancelLivePieceAnimation();

    boardVariant_ = variant;
    RequestPlayEngineRestartDeferred(L"board variant changed", 50,
        appMode_ != AppMode::NoOperation && appMode_ != AppMode::CustomPlay);
    UiSetChecked(boardVariantStandardRadio_, variant == BoardVariant::Standard);
    UiSetChecked(boardVariantFogRadio_, variant == BoardVariant::FogOfWar);
    UiSetChecked(boardVariantCheckersRadio_, variant == BoardVariant::Checkers);
    UiSetChecked(boardVariantComplexCheckersRadio_, variant == BoardVariant::ComplexCheckers);

    if (resetPosition)
        ResetBoard();
    UpdateControlEnabledState();

    if (IsCheckersVariant(boardVariant_) && !EngineSlotSupportsBoardVariant(1, boardVariant_))
        engineStatusText_ = L"Checkers needs an engine whose name contains 4checkers.";

    // Playing and analyzing are separate responsibilities. A mismatched
    // optional analysis selector must never suppress the primary 4checkers
    // engine's Black opening move when the human selected White.
    if (appMode_ != AppMode::NoOperation && appMode_ != AppMode::CustomPlay)
        ScheduleMaybeStartEngineMove();

    UpdateGameStatus();
    RefreshAnalysis();
    RequestRepaint();
}

void ChessApp::ResetBoard(bool invalidatePlayingSearch)
{
    DropVariation();
    if (invalidatePlayingSearch)
    {
        RequestPlayEngineRestartDeferred(
            L"board reset",
            60,
            AppModeUsesPlayingEngine(appMode_));
    }

    ClearBoardEditCopyMode(false);
    for (auto& row : board_)
        for (auto& piece : row)
            piece = Piece{};

    if (boardVariant_ == BoardVariant::ComplexCheckers)
    {
        // Chess-like density with checker movement: every square on each side's
        // back two ranks contains a normal checker. Black still moves first.
        for (int col = 0; col < 8; ++col)
        {
            board_[0][col] = { PieceType::Pawn, PieceColor::Black };
            board_[1][col] = { PieceType::Pawn, PieceColor::Black };
            board_[6][col] = { PieceType::Pawn, PieceColor::White };
            board_[7][col] = { PieceType::Pawn, PieceColor::White };
        }
    }
    else if (boardVariant_ == BoardVariant::Checkers)
    {
        for (int number = 1; number <= 12; ++number)
        {
            const Square square = CheckersSquareFromNumber(number);
            board_[square.row][square.col] = { PieceType::Pawn, PieceColor::Black };
        }
        for (int number = 21; number <= 32; ++number)
        {
            const Square square = CheckersSquareFromNumber(number);
            board_[square.row][square.col] = { PieceType::Pawn, PieceColor::White };
        }
    }
    else
    {
        board_[0][0] = { PieceType::Rook, PieceColor::Black };
        board_[0][1] = { PieceType::Knight, PieceColor::Black };
        board_[0][2] = { PieceType::Bishop, PieceColor::Black };
        board_[0][3] = { PieceType::Queen, PieceColor::Black };
        board_[0][4] = { PieceType::King, PieceColor::Black };
        board_[0][5] = { PieceType::Bishop, PieceColor::Black };
        board_[0][6] = { PieceType::Knight, PieceColor::Black };
        board_[0][7] = { PieceType::Rook, PieceColor::Black };

        for (int col = 0; col < 8; ++col)
            board_[1][col] = { PieceType::Pawn, PieceColor::Black };

        board_[7][0] = { PieceType::Rook, PieceColor::White };
        board_[7][1] = { PieceType::Knight, PieceColor::White };
        board_[7][2] = { PieceType::Bishop, PieceColor::White };
        board_[7][3] = { PieceType::Queen, PieceColor::White };
        board_[7][4] = { PieceType::King, PieceColor::White };
        board_[7][5] = { PieceType::Bishop, PieceColor::White };
        board_[7][6] = { PieceType::Knight, PieceColor::White };
        board_[7][7] = { PieceType::Rook, PieceColor::White };

        for (int col = 0; col < 8; ++col)
            board_[6][col] = { PieceType::Pawn, PieceColor::White };
    }

    currentTurn_ = IsCheckersVariant(boardVariant_) ? PieceColor::Black : PieceColor::White;
    initialBoard_ = board_;
    viewedBoard_ = board_;
    viewedPly_ = -1;
    castlingRights_ = CastlingRights{};
    enPassantTarget_ = {};
    halfmoveClock_ = 0;
    fullmoveNumber_ = 1;
    gameOver_ = false;
    gameEndedOnTime_ = false;
    gameWinner_ = PieceColor::None;
    timedOutColor_ = PieceColor::None;
    gameResultText_.clear();
    ClearOptionalDrawState();
    boardEditedPosition_ = false;
    engineThinking_ = playEngineJobCount_.load(std::memory_order_acquire) > 0;
    ClearPlayableDrag();
    ClearPendingPremove();
    history_.clear();
    lastMoveFromSquare_ = {};
    lastMoveToSquare_ = {};
    evalWhiteCp_ = 0;
    evalHasMate_ = false;
    evalWhiteMate_ = 0;
    evalDepth_ = 0;
    evalValid_ = false;
    UpdateReviewSummary();
    ClearRecordedResult();
    loadedTags_.clear();
    fogEngineSeesAll_ = false;
    // These settings belong to one game.
    mp4ExportStartPly_ = 0;
    mp4ExportEndPly_ = -1;
    mp4ExportFindMoveNumber_ = 1;
    pgnWhiteName_.clear();
    pgnBlackName_.clear();
    UpdatePlayerNameFields();
    ResetGameClockFromInput(false);
    ClearSelection();
    selectedCheckersMoves_.clear();
    CancelLivePieceAnimation();
    SnapSmoothEvalToCurrentTarget();
    hover_ = {};
    UpdateMoveNavButtons();
}

bool ChessApp::IsStandardStartingBoardPosition() const
{
    auto isPiece = [this](int row, int col, PieceType type, PieceColor color) {
        const Piece& piece = board_[row][col];
        return piece.type == type && piece.color == color;
        };

    const PieceType backRank[8] = {
        PieceType::Rook,
        PieceType::Knight,
        PieceType::Bishop,
        PieceType::Queen,
        PieceType::King,
        PieceType::Bishop,
        PieceType::Knight,
        PieceType::Rook,
    };

    for (int col = 0; col < 8; ++col)
    {
        if (!isPiece(0, col, backRank[col], PieceColor::Black))
            return false;
        if (!isPiece(1, col, PieceType::Pawn, PieceColor::Black))
            return false;
        if (!isPiece(6, col, PieceType::Pawn, PieceColor::White))
            return false;
        if (!isPiece(7, col, backRank[col], PieceColor::White))
            return false;
    }

    for (int row = 2; row <= 5; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            if (board_[row][col].type != PieceType::None ||
                board_[row][col].color != PieceColor::None)
                return false;
        }
    }

    return true;
}

void ChessApp::EnsureWhiteToMoveForStandardRemoteStart()
{
    if (appMode_ == AppMode::RemotePlay &&
        history_.empty() &&
        IsStandardStartingBoardPosition() &&
        currentTurn_ != PieceColor::White)
    {
        currentTurn_ = PieceColor::White;
        enPassantTarget_ = {};
        halfmoveClock_ = 0;
        fullmoveNumber_ = 1;
        castlingRights_ = CastlingRights{};
        engineStatusText_ = L"Remote Play corrected standard starting position to White to move.";
    }
}

void ChessApp::MakeMove(const Move& move, bool recordHistory)
{
    const PieceColor mover = currentTurn_;
    const Piece moving = board_[move.from.row][move.from.col];
    const Piece captured = move.enPassant ? board_[move.from.row][move.to.col] : board_[move.to.row][move.to.col];
    std::string sanPrefix;
    std::string uci;
    std::string beforeFen;
    int materialBefore = 0;
    if (recordHistory)
    {
        StartGameClockIfNeeded();
        UpdateGameClockFromTick();
        sanPrefix = BuildSanPrefix(move);
        uci = MoveToUci(move);
        beforeFen = BuildFen();
        materialBefore = MaterialScoreFor(mover);
    }

    ApplyMoveToBoard(board_, move);
    UpdateCastlingRightsAfterMove(move, moving, captured);

    if (moving.type == PieceType::Pawn || captured.type != PieceType::None)
        halfmoveClock_ = 0;
    else
        ++halfmoveClock_;

    enPassantTarget_ = {};
    if (moving.type == PieceType::Pawn && std::abs(move.to.row - move.from.row) == 2)
        enPassantTarget_ = Square{ (move.from.row + move.to.row) / 2, move.from.col };

    if (currentTurn_ == PieceColor::Black)
        ++fullmoveNumber_;

    currentTurn_ = Opponent(currentTurn_);

    if (recordHistory)
    {
        CreditMoveIncrement(mover);
        ClearRecordedResult();
        std::string suffix;
        const bool inCheck = IsKingInCheck(board_, currentTurn_);
        if (inCheck)
            suffix = HasAnyLegalMoves(currentTurn_) ? "+" : "#";
        MoveRecord record{};
        record.boardVariant = boardVariant_;
        record.san = sanPrefix + suffix;
        record.uci = uci;
        record.mover = mover;
        record.from = move.from;
        record.to = move.to;
        lastMoveFromSquare_ = move.from;
        lastMoveToSquare_ = move.to;
        record.boardAfter = board_;
        record.turnAfter = currentTurn_;
        record.beforeFen = beforeFen;
        record.afterFen = BuildFen();
        record.materialBefore = materialBefore;
        record.materialAfter = MaterialScoreFor(mover);
        record.hasClockSnapshot = IsClockEnabled();
        record.whiteClockAfterMs = std::max(0, whiteClockMs_);
        record.blackClockAfterMs = std::max(0, blackClockMs_);
        history_.push_back(record);
        const int newHistoryIndex = static_cast<int>(history_.size()) - 1;
        if (!FogHidesPieces() && IsMoveByBookIndex(newHistoryIndex))
        {
            MoveRecord& stored = history_.back();
            stored.qualityKind = MoveQualityKind::ByTheBook;
            stored.engineTopMove = false;
            stored.hasQualityMarker = true;
            stored.qualityText = L"Opening";
        }
        UpdateReviewSummary();
        UpdateMoveNavButtons();
        StartGameClockIfNeeded();
        CheckEnabledDrawRulesAfterMove();
        StartLivePieceAnimation(board_, moving, { move.from, move.to });
    }
}

void ChessApp::ApplyMoveToBoard(Board& board, const Move& move) const
{
    Piece moving = board[move.from.row][move.from.col];
    board[move.from.row][move.from.col] = Piece{};

    if (move.enPassant)
        board[move.from.row][move.to.col] = Piece{};

    if (move.castleKingSide)
    {
        const int row = move.from.row;
        board[row][5] = board[row][7];
        board[row][7] = Piece{};
    }
    else if (move.castleQueenSide)
    {
        const int row = move.from.row;
        board[row][3] = board[row][0];
        board[row][0] = Piece{};
    }

    if (move.promotion != PieceType::None)
        moving.type = move.promotion;

    board[move.to.row][move.to.col] = moving;
}

void ChessApp::UpdateCastlingRightsAfterMove(const Move& move, const Piece& moving, const Piece& captured)
{
    if (moving.type == PieceType::King)
    {
        if (moving.color == PieceColor::White)
        {
            castlingRights_.whiteKingSide = false;
            castlingRights_.whiteQueenSide = false;
        }
        else
        {
            castlingRights_.blackKingSide = false;
            castlingRights_.blackQueenSide = false;
        }
    }

    if (moving.type == PieceType::Rook)
        DisableRookCastlingRight(moving.color, move.from);

    if (captured.type == PieceType::Rook)
        DisableRookCastlingRight(captured.color, move.to);
}

void ChessApp::DisableRookCastlingRight(PieceColor color, Square rookSquare)
{
    if (color == PieceColor::White)
    {
        if (rookSquare.row == 7 && rookSquare.col == 0)
            castlingRights_.whiteQueenSide = false;
        if (rookSquare.row == 7 && rookSquare.col == 7)
            castlingRights_.whiteKingSide = false;
    }
    else if (color == PieceColor::Black)
    {
        if (rookSquare.row == 0 && rookSquare.col == 0)
            castlingRights_.blackQueenSide = false;
        if (rookSquare.row == 0 && rookSquare.col == 7)
            castlingRights_.blackKingSide = false;
    }
}

void ChessApp::UpdateGameStatus()
{
    if (updateGameStatusActive_)
        return;

    struct StatusGuard
    {
        bool& flag;
        explicit StatusGuard(bool& f) : flag(f) { flag = true; }
        ~StatusGuard() { flag = false; }
    } guard(updateGameStatusActive_);

    if (appMode_ == AppMode::NoOperation)
    {
        gameOver_ = false;
        statusText_ = currentTurn_ == PieceColor::White ? L"Board editor  |  White to move" : L"Board editor  |  Black to move";
        return;
    }

    if (appMode_ == AppMode::Puzzles)
    {
        gameOver_ = false;
        statusText_ = PuzzleStatusText();
        return;
    }

    if (gameEndedOnTime_ && !variationActive_)
    {
        gameOver_ = true;
        statusText_ = gameResultText_.empty() ? L"Game ended on time" : gameResultText_;
        return;
    }

    if (appMode_ == AppMode::CustomPlay)
    {
        gameOver_ = false;
        statusText_ = currentTurn_ == PieceColor::White ? L"Free play  |  White to move" : L"Free play  |  Black to move";
        return;
    }

    if (IsCheckersVariant(boardVariant_))
    {
        CheckEnabledDrawRulesAfterMove();
        if (drawByRepetition_)
        {
            SetCheckersDrawOutcome(L"threefold repetition");
            return;
        }

        if (IsCheckersDisconnectedComplexDraw(board_))
        {
            SetCheckersDrawOutcome(L"a disconnected square-colour dead position");
            return;
        }

        const bool hasMoves = !GenerateAllCheckersMoves(currentTurn_, board_).empty();
        if (!hasMoves)
        {
            gameOver_ = true;
            gameWinner_ = Opponent(currentTurn_);
            gameResultText_ = gameWinner_ == PieceColor::White
                ? L"White won at checkers"
                : L"Black won at checkers";
            statusText_ = gameResultText_;
            return;
        }

        gameOver_ = false;
        gameWinner_ = PieceColor::None;
        gameResultText_.clear();
        if (engineThinking_)
        {
            const int slot = appMode_ == AppMode::EngineVsEngine ? EngineSlotForSide(currentTurn_) : 1;
            statusText_ = L"4checkers engine thinking as ";
            statusText_ += currentTurn_ == PieceColor::White ? L"White" : L"Black";
            statusText_ += L" (" + SelectedEngineDisplayName(slot) + L")...";
            return;
        }
        statusText_ = currentTurn_ == PieceColor::White ? L"White to move | Checkers" : L"Black to move | Checkers";
        if (!forceJumpEnabled_)
            statusText_ += L" | Optional captures";
        if (majorityEnabled_)
            statusText_ += L" | Majority";
        return;
    }

    if (!variationActive_)
        CheckEnabledDrawRulesAfterMove();
    if (AnyOptionalDrawActive() && !variationActive_)
    {
        gameOver_ = true;
        gameWinner_ = PieceColor::None;
        gameResultText_ = drawByInsufficientMaterial_ ? L"Draw by insufficient material"
            : (drawByFiftyMoveRule_ ? L"Draw by the 50-move rule" : L"Draw by threefold repetition");
        statusText_ = gameResultText_;
        return;
    }

    const bool inCheck = IsKingInCheck(board_, currentTurn_);
    const bool hasMoves = HasAnyLegalMoves(currentTurn_);

    if (!hasMoves && inCheck)
    {
        gameOver_ = true;
        gameWinner_ = Opponent(currentTurn_);
        gameResultText_ = gameWinner_ == PieceColor::White
            ? L"White won by checkmate"
            : L"Black won by checkmate";
        statusText_ = gameResultText_;
        return;
    }

    if (!hasMoves && !inCheck)
    {
        gameOver_ = true;
        gameWinner_ = PieceColor::None;
        gameResultText_ = L"Draw by stalemate";
        statusText_ = gameResultText_;
        return;
    }

    gameOver_ = false;
    gameWinner_ = PieceColor::None;
    gameResultText_.clear();

    if (engineThinking_ && AppModeUsesPlayingEngine(appMode_) && !variationActive_ && !IsViewingHistory())
    {
        const int slot = appMode_ == AppMode::EngineVsEngine ? EngineSlotForSide(currentTurn_) : 1;
        statusText_ = std::wstring(currentTurn_ == PieceColor::White ? L"White to move" : L"Black to move") +
            L"  |  " + SelectedEngineDisplayName(slot) + L" is thinking\u2026";
        return;
    }

    // What the shown position is about; the engines are named elsewhere.
    const bool shownIsLast = variationActive_ || !IsViewingHistory();
    if (!recordedResult_.empty() && shownIsLast && !variationActive_)
    {
        statusText_ = RecordedResultText();
        return;
    }
    statusText_ = DisplayTurnForDrawing() == PieceColor::Black ? L"Black to move" : L"White to move";
    if (IsKingInCheck(DisplayBoardForDrawing(), DisplayTurnForDrawing()))
        statusText_ += L", in check";
    if (variationActive_)
        statusText_ += L"  |  What-if line";
    else if (!shownIsLast)
        statusText_ = (viewedPly_ > 0 ? L"After " + MoveRecordPgnLabel(viewedPly_ - 1) : std::wstring(L"Start position")) + L"  |  " + statusText_;
    if (IsFiftyMoveDrawEnabled() && RepetitionDrawModeApplies() && halfmoveClock_ >= 60)
        statusText_ += L"  |  50-move rule: " + std::to_wstring(halfmoveClock_ / 2) + L" of 50 moves";
    if (enginesPaused_)
        statusText_ += L"  |  Engines paused";

    if (appMode_ == AppMode::EngineVsEngine)
        statusText_ += L"  |  " + EngineSideAssignmentText();
    else if (appMode_ == AppMode::RemotePlay)
        statusText_ += remoteEvalEnabled_ ? L"  |  Remote play, analysis on" : L"  |  Remote play, analysis off";
    if (AppModeUsesPlayingEngine(appMode_) && !engineReady_)
        statusText_ += L"  |  the engine is not ready yet";
    if (appMode_ == AppMode::EngineVsEngine && !secondaryEngineReady_)
        statusText_ += L"  |  the secondary engine is not ready yet";
}

std::string ChessApp::RepetitionKeyFromFen(const std::string& fen)
{
    if (fen.size() >= 3 && (fen[0] == 'W' || fen[0] == 'B') && fen[1] == ':')
        return fen;

    std::istringstream input(fen);
    std::string placement;
    std::string side;
    std::string castling;
    std::string enPassant;

    if (!(input >> placement >> side >> castling >> enPassant))
        return fen;

    // FEN records the en-passant square after every double pawn push, but two
    // positions only differ for repetition purposes if an en-passant capture is
    // actually available. Otherwise the position right after a double push could
    // never match the same position reached another way.
    if (enPassant.size() == 2 && enPassant[0] >= 'a' && enPassant[0] <= 'h' &&
        (enPassant[1] == '3' || enPassant[1] == '6'))
    {
        char grid[8][8]{};
        int row = 0;
        int col = 0;
        for (char ch : placement)
        {
            if (ch == '/')
            {
                ++row;
                col = 0;
            }
            else if (ch >= '1' && ch <= '8')
            {
                col += ch - '0';
            }
            else if (row < 8 && col < 8)
            {
                grid[row][col++] = ch;
            }
        }

        const bool whiteToMove = side != "b";
        const char capturingPawn = whiteToMove ? 'P' : 'p';
        const int epCol = enPassant[0] - 'a';
        const int epRank = enPassant[1] - '0';
        const int pawnRank = whiteToMove ? epRank - 1 : epRank + 1;
        const int pawnRow = 8 - pawnRank;
        bool capturePossible = false;
        for (int dc : { -1, 1 })
        {
            const int c = epCol + dc;
            if (c >= 0 && c < 8 && pawnRow >= 0 && pawnRow < 8 && grid[pawnRow][c] == capturingPawn)
                capturePossible = true;
        }
        if (!capturePossible)
            enPassant = "-";
    }

    return placement + " " + side + " " + castling + " " + enPassant;
}

bool ChessApp::IsInsufficientMaterial(const Board& board)
{
    // Dead positions (FIDE 5.2.2) that can be detected from material alone:
    // K v K, K+N v K, and kings with any number of bishops all on one colour.
    int knights = 0;
    int bishops = 0;
    int lightBishops = 0;
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            switch (board[row][col].type)
            {
            case PieceType::None:
            case PieceType::King:
                break;
            case PieceType::Knight:
                ++knights;
                break;
            case PieceType::Bishop:
                ++bishops;
                if ((row + col) % 2 == 0)
                    ++lightBishops;
                break;
            default:
                return false; // pawn, rook or queen: mate is still possible
            }
        }
    }

    if (knights == 0)
        return lightBishops == 0 || lightBishops == bishops;
    return knights == 1 && bishops == 0;
}

bool ChessApp::AnyOptionalDrawActive() const
{
    return drawByRepetition_ || drawByFiftyMoveRule_ || drawByInsufficientMaterial_;
}

bool ChessApp::RepetitionDrawModeApplies() const
{
    return appMode_ == AppMode::PlayStockfish ||
        appMode_ == AppMode::EngineVsEngine ||
        appMode_ == AppMode::RemotePlay;
}

int ChessApp::CountPositionRepetitions(const std::string& key) const
{
    if (key.empty())
        return 0;

    int count = 0;

    if (!history_.empty())
    {
        const std::string initialKey = RepetitionKeyFromFen(history_.front().beforeFen);
        if (initialKey == key)
            ++count;
    }
    else if (RepetitionKeyFromFen(BuildFen()) == key)
    {
        ++count;
    }

    for (const MoveRecord& record : history_)
    {
        if (RepetitionKeyFromFen(record.afterFen) == key)
            ++count;
    }

    return count;
}

int ChessApp::CurrentPositionRepetitionCount() const
{
    return CountPositionRepetitions(RepetitionKeyFromFen(BuildFen()));
}

void ChessApp::ClearOptionalDrawState()
{
    drawByRepetition_ = false;
    repetitionDrawCount_ = 0;
    drawByFiftyMoveRule_ = false;
    drawByInsufficientMaterial_ = false;
}

void ChessApp::ClearRemoteTerminalStateForNewPosition(const std::string& reason)
{
    const bool hadTerminalState = gameOver_ || AnyOptionalDrawActive() || repetitionDrawCount_ != 0;
    ClearOptionalDrawState();
    gameOver_ = false;
    gameEndedOnTime_ = false;
    gameWinner_ = PieceColor::None;
    timedOutColor_ = PieceColor::None;
    gameResultText_.clear();

    if (hadTerminalState)
    {
        RequestPlayEngineRestartDeferred(
            L"remote terminal state cleared",
            0,
            AppModeUsesPlayingEngine(appMode_));
        ClearRemoteMoveInFlight();
        if (!reason.empty())
        {
            engineStatusText_ = L"Remote Play cleared previous draw/game-over state: ";
            engineStatusText_ += Utf8ToWide(reason);
        }
    }
}

bool ChessApp::CheckEnabledDrawRulesAfterMove()
{
    // Always judged from the current position, so switching a rule on or off
    // ends or resumes the game right away. In the other modes a draw that was
    // reached earlier simply stays the result of the game.
    if (!RepetitionDrawModeApplies())
        return AnyOptionalDrawActive();

    const bool wasDrawn = AnyOptionalDrawActive();
    ClearOptionalDrawState();
    const int repetitions = CurrentPositionRepetitionCount();
    if (IsRepetitionDrawEnabled() && repetitions >= 3)
    {
        drawByRepetition_ = true;
        repetitionDrawCount_ = repetitions;
    }
    else if (!IsCheckersVariant(boardVariant_))
    {
        // A checkmate delivered on the hundredth half-move still wins (FIDE 9.3).
        const auto checkmated = [this]() { return IsKingInCheck(board_, currentTurn_) && !HasAnyLegalMoves(currentTurn_); };
        if (IsMaterialDrawEnabled() && IsInsufficientMaterial(board_))
            drawByInsufficientMaterial_ = true;
        else if (IsFiftyMoveDrawEnabled() && halfmoveClock_ >= 100 && !checkmated())
            drawByFiftyMoveRule_ = true;
    }

    const bool drawn = AnyOptionalDrawActive();
    if (drawn && !wasDrawn)
    {
        gameOver_ = true;
        RequestPlayEngineRestartDeferred(L"game drawn", 0, false);
        ClearRemoteMoveInFlight();
        engineStatusText_ = drawByRepetition_
            ? L"Draw: the position occurred " + std::to_wstring(repetitionDrawCount_) + L" times."
            : std::wstring(drawByFiftyMoveRule_
                ? L"Draw: 50 moves by each side without a capture or a pawn move."
                : L"Draw: neither side can checkmate any more.");
    }
    return drawn;
}

void ChessApp::ClearRecordedResult()
{
    recordedResult_.clear();
    recordedTermination_.clear();
}

void ChessApp::LoadRecordedResultFromTags(const std::string& pgn)
{
    ClearRecordedResult();
    const std::string result = TrimAscii(PgnTagValue(pgn, "Result"));
    if (gameOver_ || (result != "1-0" && result != "0-1" && result != "1/2-1/2"))
        return;
    recordedResult_ = result;
    recordedTermination_ = NormalizeConfiguredPlayerName(PgnTagValue(pgn, "Termination"));
}

std::wstring ChessApp::RecordedResultText() const
{
    if (recordedResult_.empty())
        return {};
    std::wstring text = recordedResult_ == "1-0" ? L"White won" : (recordedResult_ == "0-1" ? L"Black won" : L"Draw");
    const std::string reason = LowerAsciiText(recordedTermination_);
    // Chess.com spells it out ("anna won by resignation"), Lichess names a category.
    if (reason.find(" won ") != std::string::npos || reason.find("drawn") != std::string::npos)
        return Utf8ToWide(recordedTermination_);
    if (reason == "time forfeit")
        return text + L" on time";
    if (reason == "abandoned")
        return text + L", game abandoned";
    return text;
}
