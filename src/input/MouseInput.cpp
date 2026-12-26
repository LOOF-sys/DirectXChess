// Mouse input on the playable board: drag/drop, clicks, variations, selection.

#include "app/ChessApp.h"

void ChessApp::ClearPlayableDrag()
{
    playableDragging_ = false;
    playableDragMoved_ = false;
    playableDragStartedWaitingForTurn_ = false;
    playableDragFrom_ = {};
    playableDragPiece_ = Piece{};
    playableDragStartX_ = 0.0f;
    playableDragStartY_ = 0.0f;
    playableDragX_ = 0.0f;
    playableDragY_ = 0.0f;
}

bool ChessApp::CanStartPlayableDragFrom(Square square) const
{
    if (!square.valid() || appMode_ == AppMode::NoOperation || appMode_ == AppMode::EngineVsEngine || pendingPromotionActive_)
        return false;
    if (appMode_ == AppMode::AnalyzePosition)
    {
        // Moves can be tried out from any position that is on the board.
        const Piece& shown = DisplayBoardForDrawing()[square.row][square.col];
        return shown.type != PieceType::None && shown.color == DisplayTurnForDrawing();
    }
    if (IsViewingHistory() || (gameOver_ && appMode_ != AppMode::CustomPlay))
        return false;

    const Piece& piece = board_[square.row][square.col];
    if (piece.type == PieceType::None)
        return false;

    if (appMode_ == AppMode::CustomPlay)
        return true;

    if (appMode_ == AppMode::PlayStockfish)
        return piece.color == playerColor_;

    if (appMode_ == AppMode::RemotePlay)
        return piece.color == playerColor_ && !IsRemotePlayAsEngineEnabled();

    if (appMode_ == AppMode::Puzzles)
        return PuzzleAcceptsMoves() && piece.color == currentTurn_;

    return false;
}

void ChessApp::OnPlayableLeftDown(int x, int y)
{

    if (pendingPromotionActive_)
    {
        OnLeftClick(x, y);
        return;
    }

    const Square clicked = PointToSquare(static_cast<float>(x), static_cast<float>(y));
    if (CanStartPlayableDragFrom(clicked))
    {
        playableDragging_ = true;
        playableDragMoved_ = false;
        playableDragPiece_ = DisplayBoardForDrawing()[clicked.row][clicked.col];
        playableDragStartedWaitingForTurn_ = playableDragPiece_.color != DisplayTurnForDrawing();
        playableDragFrom_ = clicked;
        playableDragStartX_ = static_cast<float>(x);
        playableDragStartY_ = static_cast<float>(y);
        playableDragX_ = playableDragStartX_;
        playableDragY_ = playableDragStartY_;
        RequestRepaint();
        return;
    }

    if (HandlePremoveClick(clicked))
        return;

    OnLeftClick(x, y);
}

void ChessApp::OnPlayableMouseMove(int x, int y)
{
    if (!playableDragging_)
        return;

    playableDragX_ = static_cast<float>(x);
    playableDragY_ = static_cast<float>(y);

    const float dx = playableDragX_ - playableDragStartX_;
    const float dy = playableDragY_ - playableDragStartY_;
    if (std::sqrt(dx * dx + dy * dy) >= std::max(4.0f, squareSize_ * 0.08f))
        playableDragMoved_ = true;
}

bool ChessApp::DragSourceStillHeld() const
{
    if (!playableDragFrom_.valid())
        return false;

    const Piece& current = DisplayBoardForDrawing()[playableDragFrom_.row][playableDragFrom_.col];
    return current.type == playableDragPiece_.type && current.color == playableDragPiece_.color;
}

bool ChessApp::CanCommitPlayableDrag(std::wstring& reason)
{
    if (!DragSourceStillHeld())
    {
        reason = L"Dragged piece was captured or moved before release.";
        return false;
    }

    if (appMode_ == AppMode::CustomPlay)
        return true;

    if (appMode_ == AppMode::PlayStockfish)
    {
        if (engineThinking_ || currentTurn_ != playerColor_)
        {
            reason = L"Release after Stockfish finishes and it is your turn.";
            return false;
        }
        return true;
    }

    if (appMode_ == AppMode::RemotePlay)
    {
        if (IsRemotePlayAsEngineEnabled())
        {
            reason = L"Remote Play: Play as Engine is enabled.";
            return false;
        }

        ClearStaleRemoteMoveIfPlayersTurn();

        if (currentTurn_ != playerColor_)
        {
            reason = L"Remote Play: keep holding and release after the opponent move is received.";
            return false;
        }

        if (!IsRemoteExtensionReady())
        {
            reason = L"Remote Play: waiting for extension init and /poll connection.";
            return false;
        }

        if (HasRemoteMoveInFlight())
        {
            reason = L"Remote Play: waiting for extension to apply the previous move.";
            return false;
        }

        return true;
    }

    if (appMode_ == AppMode::AnalyzePosition)
    {
        if (playableDragPiece_.color != DisplayTurnForDrawing())
        {
            reason = L"Dragged piece is not the side to move.";
            return false;
        }
        return true;
    }

    if (appMode_ == AppMode::Puzzles)
        return PuzzleAcceptsMoves();

    reason = L"Drag move is not allowed in this mode.";
    return false;
}

bool ChessApp::ApplyPlayableDragMove(Square destination)
{
    if (!destination.valid())
        return false;

    if (appMode_ == AppMode::CustomPlay)
    {
        if (IsCheckersVariant(boardVariant_))
        {
            selected_ = playableDragFrom_;
            selectedCheckersMoves_ = GenerateCheckersMovesFrom(playableDragFrom_);
            if (const CheckersMove* shown = FindSelectedCheckersMove(destination))
            {
                const CheckersMove chosen = *shown;
                return ApplyCustomCheckersMove(chosen);
            }

            CheckersMove jump{};
            if (BuildCustomCheckersJumpFromEndpoints(playableDragFrom_, destination, jump))
                return ApplyCustomCheckersMove(jump);

            CheckersMove arbitrary{};
            arbitrary.path = { playableDragFrom_, destination };
            arbitrary.capture = false;
            return ApplyArbitraryMove(playableDragFrom_, destination,
                CheckersMoveToPdn(arbitrary));
        }

        return ApplyArbitraryMove(playableDragFrom_, destination,
            SquareToUci(playableDragFrom_) + SquareToUci(destination));
    }

    if (IsCheckersVariant(boardVariant_))
    {
        if (MovesBranchOff())
        {
            const Square from = playableDragFrom_;
            if (!variationActive_ && !BeginVariation(DisplayedFen()))
                return false;
            selected_ = from;
            selectedCheckersMoves_ = GenerateCheckersMovesFrom(from);
            const CheckersMove* chosen = FindSelectedCheckersMove(destination);
            if (chosen)
                return PlayInVariation({ CheckersMoveToPdn(*chosen) }, 1);
            if (variationLine_.empty())
                ExitVariationView();
            ClearSelection();
            return false;
        }

        std::wstring reason;
        if (!CanCommitPlayableDrag(reason))
            return false;
        selected_ = playableDragFrom_;
        selectedCheckersMoves_ = GenerateCheckersMovesFrom(playableDragFrom_);
        const CheckersMove* chosen = FindSelectedCheckersMove(destination);
        if (!chosen)
            return false;
        ApplyHumanChosenCheckersMove(*chosen);
        return true;
    }

    if (IsPremoveInputWindow())
        return QueuePremoveFromDrag(destination);

    std::wstring reason;
    if (!CanCommitPlayableDrag(reason))
        return false;

    selected_ = playableDragFrom_;
    selectedMoves_ = LegalMovesOnShownBoard(playableDragFrom_);

    const Move* found = FindSelectedMove(destination);
    if (!found)
        return false;

    const Move chosen = *found;
    if (IsHumanPromotionChoiceMove(chosen))
    {
        BeginPromotionChoice(chosen);
        return true;
    }

    ApplyHumanChosenMove(chosen);
    return true;
}

void ChessApp::OnPlayableLeftUp(int x, int y)
{
    if (!playableDragging_)
        return;

    const Square source = playableDragFrom_;
    const float downX = playableDragStartX_;
    const float downY = playableDragStartY_;
    const bool moved = playableDragMoved_;
    const bool startedWaitingForTurn = playableDragStartedWaitingForTurn_;

    const Square destination = PointToSquare(static_cast<float>(x), static_cast<float>(y));

    if (!moved || !destination.valid() || destination == source)
    {
        ClearPlayableDrag();

        // Preserve normal click-to-select behavior when this was just a click.
        // If this click happened while waiting for the opponent, use it as a
        // premove source selection instead of treating it as invalid.
        if (!startedWaitingForTurn)
            OnLeftClick(static_cast<int>(downX), static_cast<int>(downY));
        else
            BeginPremoveSelection(source);
        return;
    }

    ApplyPlayableDragMove(destination);
    ClearPlayableDrag();
    RequestRepaint();
}

// ---------------------------------------------------------------------------
// Analysis mode: moves can be made from any position that is shown
// ---------------------------------------------------------------------------

bool ChessApp::MovesBranchOff() const
{
    // From an earlier position, or after the end of a finished game, a move
    // starts a what-if line. Only at the open end does it continue the game.
    return appMode_ == AppMode::AnalyzePosition && (variationActive_ || IsViewingHistory() || HasFinalResult());
}

bool ChessApp::OnShownPosition(const std::function<void()>& ask)
{
    if (variationActive_ || !IsViewingHistory())
    {
        ask();
        return true;
    }
    // The move generator works on the live position, so lend it the shown one.
    if (!SetVariationBaseFromFen(DisplayedFen()))
        return false;
    const Board board = std::exchange(board_, variationBaseBoard_);
    const PieceColor turn = std::exchange(currentTurn_, variationBaseTurn_);
    const CastlingRights castling = std::exchange(castlingRights_, variationBaseCastling_);
    const Square enPassant = std::exchange(enPassantTarget_, variationBaseEnPassant_);
    ask();
    board_ = board;
    currentTurn_ = turn;
    castlingRights_ = castling;
    enPassantTarget_ = enPassant;
    return true;
}

std::vector<Move> ChessApp::LegalMovesOnShownBoard(Square from)
{
    std::vector<Move> moves;
    OnShownPosition([&]() { moves = GenerateLegalMovesFrom(from); });
    return moves;
}

void ChessApp::PlayBranchMove(const Move& move)
{
    const std::string uci = MoveToUci(move);
    const bool capture = move.enPassant || DisplayBoardForDrawing()[move.to.row][move.to.col].type != PieceType::None;
    ClearSelection();

    // Playing what was played in the game anyway just steps forward.
    const size_t next = static_cast<size_t>(DashboardActivePly());
    if (!variationActive_ && next < history_.size() && history_[next].uci == uci)
        ShowPly(static_cast<int>(next) + 1);
    else if ((!variationActive_ && !BeginVariation(DisplayedFen())) || !PlayInVariation({ uci }, 1))
        return;
    PlayMoveSound(capture);
}

void ChessApp::OnAnalysisBoardClick(Square clicked)
{
    if (!clicked.valid())
    {
        ClearSelection();
        RequestRepaint();
        return;
    }
    const Piece& piece = DisplayBoardForDrawing()[clicked.row][clicked.col];
    if (piece.type != PieceType::None && piece.color == DisplayTurnForDrawing())
    {
        const bool again = clicked == selected_;
        ClearSelection();
        if (!again)
        {
            selected_ = clicked;
            selectedMoves_ = LegalMovesOnShownBoard(clicked);
        }
    }
    else if (const Move* found = FindSelectedMove(clicked))
    {
        const Move chosen = *found;
        if (IsHumanPromotionChoiceMove(chosen))
            BeginPromotionChoice(chosen);
        else
            ApplyHumanChosenMove(chosen);
    }
    else
    {
        ClearSelection();
    }
    RequestRepaint();
}

void ChessApp::OnLeftClick(int x, int y)
{
    if (appMode_ == AppMode::AnalyzePosition && !IsCheckersVariant(boardVariant_))
    {
        if (!pendingPromotionActive_ || !HandlePromotionPickerClick(static_cast<float>(x), static_cast<float>(y)))
            OnAnalysisBoardClick(PointToSquare(static_cast<float>(x), static_cast<float>(y)));
        return;
    }
    if (IsViewingHistory())
        return;
    if (appMode_ == AppMode::NoOperation)
        return;
    if (appMode_ == AppMode::Puzzles && !PuzzleAcceptsMoves())
        return;
    if (appMode_ == AppMode::EngineVsEngine)
    {
        PlayInvalidSound();
        return;
    }
    if (appMode_ == AppMode::PlayStockfish && (engineThinking_ || currentTurn_ == engineColor_))
    {
        PlayInvalidSound();
        return;
    }
    if (appMode_ == AppMode::RemotePlay && currentTurn_ != playerColor_)
    {
        PlayInvalidSound();
        engineStatusText_ = L"Remote Play: waiting for remote opponent.";
        RequestRepaint();
        return;
    }
    if (appMode_ == AppMode::RemotePlay)
        ClearStaleRemoteMoveIfPlayersTurn();

    if (appMode_ == AppMode::RemotePlay && !IsRemoteExtensionReady())
    {
        PlayInvalidSound();
        engineStatusText_ = L"Remote Play: waiting for extension init and /poll connection.";
        RequestRepaint();
        return;
    }
    if (appMode_ == AppMode::RemotePlay && HasRemoteMoveInFlight())
    {
        if (IsRemoteMoveInFlightStale())
        {
            ClearRemoteMoveInFlight();
            engineStatusText_ = L"Remote Play: stale pending move cleared; your turn is unlocked.";
        }
        else
        {
            PlayInvalidSound();
            engineStatusText_ = L"Remote Play: waiting for extension to apply the previous move.";
            RequestRepaint();
            return;
        }
    }
    if (appMode_ == AppMode::RemotePlay && IsRemotePlayAsEngineEnabled())
    {
        PlayInvalidSound();
        engineStatusText_ = L"Remote Play: Play as Engine is enabled.";
        MaybeStartEngineMove();
        RequestRepaint();
        return;
    }

    if (pendingPromotionActive_ && HandlePromotionPickerClick(static_cast<float>(x), static_cast<float>(y)))
        return;

    Square clicked = PointToSquare(static_cast<float>(x), static_cast<float>(y));
    if (!clicked.valid())
    {
        PlayInvalidSound();
        ClearSelection();
        RequestRepaint();
        return;
    }

    if (gameOver_ && appMode_ != AppMode::CustomPlay)
    {
        PlayInvalidSound();
        RequestRepaint();
        return;
    }

    const Piece& clickedPiece = board_[clicked.row][clicked.col];

    if (!selected_.valid())
    {
        TrySelect(clicked);
        if (!selected_.valid())
            PlayInvalidSound();
        RequestRepaint();
        return;
    }

    if (clicked == selected_)
    {
        ClearSelection();
        RequestRepaint();
        return;
    }

    if (appMode_ == AppMode::CustomPlay)
    {
        const Square from = selected_;
        bool applied = false;
        if (IsCheckersVariant(boardVariant_))
        {
            if (const CheckersMove* shown = FindSelectedCheckersMove(clicked))
            {
                const CheckersMove chosen = *shown;
                applied = ApplyCustomCheckersMove(chosen);
            }
            else
            {
                CheckersMove jump{};
                if (BuildCustomCheckersJumpFromEndpoints(from, clicked, jump))
                    applied = ApplyCustomCheckersMove(jump);
                else
                {
                    CheckersMove arbitrary{};
                    arbitrary.path = { from, clicked };
                    arbitrary.capture = false;
                    applied = ApplyArbitraryMove(from, clicked,
                        CheckersMoveToPdn(arbitrary));
                }
            }
        }
        else
        {
            applied = ApplyArbitraryMove(from, clicked,
                SquareToUci(from) + SquareToUci(clicked));
        }

        if (!applied)
            PlayInvalidSound();
        ClearSelection();
        UpdateGameStatus();
        RequestRepaint();
        return;
    }

    if (clickedPiece.type != PieceType::None && clickedPiece.color == currentTurn_)
    {
        if (appMode_ == AppMode::RemotePlay && currentTurn_ != playerColor_)
        {
            engineStatusText_ = L"Remote Play: waiting for remote opponent.";
            RequestRepaint();
            return;
        }

        TrySelect(clicked);
        RequestRepaint();
        return;
    }

    if (IsCheckersVariant(boardVariant_))
    {
        const CheckersMove* chosenCheckers = FindSelectedCheckersMove(clicked);
        if (chosenCheckers)
        {
            ApplyHumanChosenCheckersMove(*chosenCheckers);
            return;
        }
        PlayInvalidSound();
        return;
    }

    const Move* chosen = FindSelectedMove(clicked);
    if (chosen)
    {
        if (IsHumanPromotionChoiceMove(*chosen))
        {
            BeginPromotionChoice(*chosen);
            return;
        }

        ApplyHumanChosenMove(*chosen);
        return;
    }

    if (selected_.valid())
    {
        PlayInvalidSound();
    }
    RequestRepaint();
}

void ChessApp::OnRightClick(int x, int y)
{
    if (appMode_ != AppMode::NoOperation || IsViewingHistory())
        return;

    ClearBoardEditCopyMode(false);
    Square clicked = PointToSquare(static_cast<float>(x), static_cast<float>(y));
    if (!clicked.valid())
    {
        PlayInvalidSound();
        return;
    }

    QMenu menu(view_ ? view_->DialogParent() : nullptr);
    menu.addAction(QStringLiteral("Clear square"))->setData(ID_EDIT_EMPTY);
    menu.addAction(QStringLiteral("Clear board"))->setData(ID_EDIT_CLEAR_BOARD);
    menu.addSeparator();
    struct PieceEntry { const char* label; int whiteId; int blackId; };
    const PieceEntry entries[] = {
        { "King", ID_EDIT_WHITE_KING, ID_EDIT_BLACK_KING },
        { "Queen", ID_EDIT_WHITE_QUEEN, ID_EDIT_BLACK_QUEEN },
        { "Rook", ID_EDIT_WHITE_ROOK, ID_EDIT_BLACK_ROOK },
        { "Bishop", ID_EDIT_WHITE_BISHOP, ID_EDIT_BLACK_BISHOP },
        { "Knight", ID_EDIT_WHITE_KNIGHT, ID_EDIT_BLACK_KNIGHT },
        { "Pawn", ID_EDIT_WHITE_PAWN, ID_EDIT_BLACK_PAWN },
    };
    QMenu* whiteMenu = menu.addMenu(QStringLiteral("White piece"));
    QMenu* blackMenu = menu.addMenu(QStringLiteral("Black piece"));
    for (const PieceEntry& entry : entries)
    {
        whiteMenu->addAction(QString::fromLatin1(entry.label))->setData(entry.whiteId);
        blackMenu->addAction(QString::fromLatin1(entry.label))->setData(entry.blackId);
    }

    const QPoint global = view_ ? view_->BoardPointToGlobal(x, y) : QCursor::pos();
    QAction* picked = menu.exec(global);
    const int command = picked ? picked->data().toInt() : 0;

    if (command == 0)
        return;

    if (command == ID_EDIT_CLEAR_BOARD)
    {
        bool hadAnyPiece = false;
        for (auto& row : board_)
        {
            for (Piece& piece : row)
            {
                if (piece.type != PieceType::None)
                    hadAnyPiece = true;
                piece = Piece{};
            }
        }
        PlayMoveSound(hadAnyPiece);
        MarkBoardEdited(L"Board cleared. Add pieces with right-click before playing/exporting custom PGN.");
        return;
    }

    const bool squareHadPiece = board_[clicked.row][clicked.col].type != PieceType::None;
    if (command == ID_EDIT_EMPTY)
    {
        board_[clicked.row][clicked.col] = Piece{};
        PlayMoveSound(squareHadPiece);
    }
    else
    {
        board_[clicked.row][clicked.col] = EditorPieceFromMenuId(command);
        PlayMoveSound(squareHadPiece);
    }

    MarkBoardEdited(L"Board edited. Any layout is allowed. Stockfish may reject unsupported fantasy positions, but the board will be kept.");
}

void ChessApp::TrySelect(Square square)
{
    if (!square.valid())
        return;

    const Piece& piece = board_[square.row][square.col];
    if (piece.type == PieceType::None)
        return;

    if (appMode_ == AppMode::CustomPlay)
    {
        selected_ = square;
        selectedMoves_.clear();
        selectedCheckersMoves_ = IsCheckersVariant(boardVariant_) && IsCheckersPiece(piece)
            ? GenerateCheckersMovesFrom(square)
            : std::vector<CheckersMove>{};
        return;
    }

    if (piece.color != currentTurn_)
        return;

    selected_ = square;
    if (IsCheckersVariant(boardVariant_))
    {
        selectedMoves_.clear();
        selectedCheckersMoves_ = GenerateCheckersMovesFrom(square);
    }
    else
    {
        selectedCheckersMoves_.clear();
        selectedMoves_ = GenerateLegalMovesFrom(square);
    }
}

void ChessApp::ClearSelection()
{
    selected_ = {};
    selectedMoves_.clear();
    selectedCheckersMoves_.clear();
    ClearPendingPromotionChoice();
}

const Move* ChessApp::FindSelectedMove(Square destination) const
{
    for (const Move& move : selectedMoves_)
    {
        if (move.to == destination)
            return &move;
    }
    return nullptr;
}
