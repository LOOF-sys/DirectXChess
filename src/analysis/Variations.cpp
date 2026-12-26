// What-if lines: moves tried out from a position of the game (the gray board).
//
// While a line is active, board_ and the other position fields hold the what-if
// position; the game itself waits in the variationReturn fields. The moves are
// kept in variationLine_, apart from the game's history, so nothing done here
// touches the game, its evaluation graph or its accuracy.

#include "app/ChessApp.h"

std::vector<std::string> ChessApp::SplitPvMoves(const std::string& pv)
{
    std::vector<std::string> moves;
    std::istringstream stream(pv);
    std::string move;
    while (stream >> move)
    {
        if (!move.empty())
            moves.push_back(move);
    }
    return moves;
}

PieceType ChessApp::PieceTypeFromFenChar(char ch)
{
    switch (static_cast<char>(std::tolower(static_cast<unsigned char>(ch))))
    {
    case 'p': return PieceType::Pawn;
    case 'n': return PieceType::Knight;
    case 'b': return PieceType::Bishop;
    case 'r': return PieceType::Rook;
    case 'q': return PieceType::Queen;
    case 'k': return PieceType::King;
    default: return PieceType::None;
    }
}

bool ChessApp::SetVariationBaseFromFen(const std::string& fen)
{
    // Checkers uses PDN-FEN rather than chess FEN. Supporting it here makes
    // saved PV rows, history positions, and manually played what-if moves use
    // the same gray-board workflow as chess.
    if (IsCheckersVariant(boardVariant_) ||
        (fen.size() >= 2 && (fen[0] == 'B' || fen[0] == 'W' || fen[0] == 'b' || fen[0] == 'w') && fen[1] == ':'))
    {
        Board parsed{};
        PieceColor turn = PieceColor::Black;
        if (!ParseCheckersPdnFen(fen, parsed, turn))
            return false;
        variationBaseVariant_ = IsCheckersVariant(boardVariant_)
            ? boardVariant_
            : BoardVariant::Checkers;
        variationBaseBoard_ = parsed;
        variationBaseTurn_ = turn;
        variationBaseCastling_ = CastlingRights{};
        variationBaseEnPassant_ = {};
        variationBaseHalfmove_ = 0;
        variationBaseFullmove_ = 1;
        return true;
    }

    variationBaseVariant_ = boardVariant_;
    std::istringstream stream(fen);
    std::string placement;
    std::string side;
    std::string castling;
    std::string ep;
    int halfmove = 0;
    int fullmove = 1;

    if (!(stream >> placement >> side >> castling >> ep))
        return false;
    // The halfmove/fullmove counters are optional (EPD-style FENs omit them).
    if (int value = 0; stream >> value)
    {
        halfmove = value;
        if (stream >> value)
            fullmove = value;
    }

    Board parsed{};
    int row = 0;
    int col = 0;
    for (char ch : placement)
    {
        if (ch == '/')
        {
            if (col != 8)
                return false;
            ++row;
            col = 0;
            continue;
        }

        if (row < 0 || row >= 8)
            return false;

        if (std::isdigit(static_cast<unsigned char>(ch)))
        {
            const int empty = ch - '0';
            if (empty <= 0 || col + empty > 8)
                return false;
            col += empty;
            continue;
        }

        if (col < 0 || col >= 8)
            return false;

        const PieceType type = PieceTypeFromFenChar(ch);
        if (type == PieceType::None)
            return false;

        parsed[row][col] = Piece{ type, std::isupper(static_cast<unsigned char>(ch)) ? PieceColor::White : PieceColor::Black };
        ++col;
    }

    if (row != 7 || col != 8)
        return false;

    CastlingRights rights{};
    rights.whiteKingSide = castling.find('K') != std::string::npos;
    rights.whiteQueenSide = castling.find('Q') != std::string::npos;
    rights.blackKingSide = castling.find('k') != std::string::npos;
    rights.blackQueenSide = castling.find('q') != std::string::npos;

    Square epSquare{};
    if (ep != "-")
        epSquare = UciToSquare(ep, 0);

    variationBaseBoard_ = parsed;
    variationBaseTurn_ = (!side.empty() && side[0] == 'b') ? PieceColor::Black : PieceColor::White;
    variationBaseCastling_ = rights;
    variationBaseEnPassant_ = epSquare;
    variationBaseHalfmove_ = std::max(0, halfmove);
    variationBaseFullmove_ = std::max(1, fullmove);
    return true;
}

void ChessApp::RestoreVariationBase()
{
    boardVariant_ = variationBaseVariant_;
    board_ = variationBaseBoard_;
    currentTurn_ = variationBaseTurn_;
    castlingRights_ = variationBaseCastling_;
    enPassantTarget_ = variationBaseEnPassant_;
    halfmoveClock_ = variationBaseHalfmove_;
    fullmoveNumber_ = variationBaseFullmove_;
    gameOver_ = false;
    viewedPly_ = -1;
    viewedBoard_ = board_;
}

bool ChessApp::SetCurrentBoardFromFen(const std::string& fen, bool resetHistory)
{
    if (!SetVariationBaseFromFen(fen))
        return false;

    DropVariation();
    RestoreVariationBase();
    ClearRemoteTerminalStateForNewPosition(resetHistory ? "loaded new FEN/current position" : "synced current position");
    ClearSelection();

    if (resetHistory)
    {
        initialBoard_ = board_;
        history_.clear();
        ClearRecordedResult();
        lastMoveFromSquare_ = {};
        lastMoveToSquare_ = {};
        UpdateReviewSummary();
    }

    UpdateMoveNavButtons();
    UpdateGameStatus();
    RequestRepaint();
    return true;
}

void ChessApp::SaveVariationReturnState()
{
    variationReturnVariant_ = boardVariant_;
    variationReturnBoard_ = board_;
    variationReturnTurn_ = currentTurn_;
    variationReturnCastling_ = castlingRights_;
    variationReturnEnPassant_ = enPassantTarget_;
    variationReturnHalfmove_ = halfmoveClock_;
    variationReturnFullmove_ = fullmoveNumber_;
    variationReturnViewedPly_ = viewedPly_;
    variationReturnWasHistory_ = IsViewingHistory();
}

void ChessApp::RestoreVariationReturnState()
{
    boardVariant_ = variationReturnVariant_;
    board_ = variationReturnBoard_;
    currentTurn_ = variationReturnTurn_;
    castlingRights_ = variationReturnCastling_;
    enPassantTarget_ = variationReturnEnPassant_;
    halfmoveClock_ = variationReturnHalfmove_;
    fullmoveNumber_ = variationReturnFullmove_;
    viewedPly_ = variationReturnWasHistory_ ? variationReturnViewedPly_ : -1;
    RefreshViewedBoard();
}

bool ChessApp::BeginVariation(const std::string& baseFen)
{
    if (appMode_ != AppMode::AnalyzePosition || baseFen.empty() || !SetVariationBaseFromFen(baseFen))
        return false;
    if (!variationActive_)
        SaveVariationReturnState();
    variationActive_ = true;
    variationLine_.clear();
    ShowVariationPly(0);
    return true;
}

void ChessApp::DropVariation()
{
    // For callers that replace the position anyway.
    variationActive_ = false;
    variationLine_.clear();
    variationPly_ = 0;
}

void ChessApp::LeaveVariation()
{
    if (!variationActive_)
        return;
    RestoreVariationReturnState();
    DropVariation();
    ClearSelection();
}

void ChessApp::ExitVariationView()
{
    if (!variationActive_)
        return;
    LeaveVariation();
    engineStatusText_ = L"Back in the game.";
    UpdateMoveNavButtons();
    UpdateGameStatus();
    RefreshAnalysis();
    RequestRepaint();
}

void ChessApp::ShowVariationPly(int ply)
{
    if (!variationActive_)
        return;
    variationPly_ = ClampInt(ply, 0, static_cast<int>(variationLine_.size()));
    RestoreVariationBase();
    for (int i = 0; i < variationPly_; ++i)
    {
        if (!PlayUciOnBoard(variationLine_[static_cast<size_t>(i)].uci))
        {
            variationLine_.resize(static_cast<size_t>(i));
            variationPly_ = i;
            break;
        }
    }
    ClearSelection();
    engineStatusText_ = L"What-if line: the game, its graph and its accuracy stay as they are.";
    UpdateMoveNavButtons();
    UpdateGameStatus();
    RefreshAnalysis();
    RequestRepaint();
}

bool ChessApp::PlayUciOnBoard(const std::string& uci)
{
    if (IsCheckersVariant(boardVariant_))
    {
        std::vector<Square> path;
        bool capture = false;
        if (!TryParseCheckersPathToken(Utf8ToWide(uci), path, capture))
            return false;
        const CheckersMove* legal = FindLegalCheckersMoveByPath(path);
        if (!legal)
            return false;
        const CheckersMove chosen = *legal;
        ApplyCheckersMoveToBoard(board_, chosen);
        currentTurn_ = Opponent(currentTurn_);
        if (currentTurn_ == PieceColor::Black)
            ++fullmoveNumber_;
        return true;
    }
    Move move;
    if (!FindLegalMoveFromUci(uci, move))
        return false;
    MakeMove(move, false);
    return true;
}

bool ChessApp::AppendVariationMove(const std::string& uci)
{
    // The board shows the end of the line here.
    MoveRecord record;
    record.boardVariant = boardVariant_;
    record.uci = uci;
    record.mover = currentTurn_;
    record.beforeFen = BuildFen();
    record.materialBefore = MaterialScoreFor(record.mover);
    TryVariantMoveEndpoints(uci, boardVariant_, record.from, record.to);
    if (IsCheckersVariant(boardVariant_))
        record.san = uci;
    else if (Move move; FindLegalMoveFromUci(uci, move))
        record.san = BuildSanPrefix(move);
    if (!PlayUciOnBoard(uci))
        return false;
    if (!IsCheckersVariant(boardVariant_) && IsKingInCheck(board_, currentTurn_))
        record.san += HasAnyLegalMoves(currentTurn_) ? "+" : "#";
    record.boardAfter = board_;
    record.turnAfter = currentTurn_;
    record.afterFen = BuildFen();
    record.materialAfter = MaterialScoreFor(record.mover);
    variationLine_.push_back(std::move(record));
    return true;
}

bool ChessApp::PlayInVariation(const std::vector<std::string>& moves, int shownMoves)
{
    // Continue from the shown position; a different continuation is replaced.
    const int start = variationPly_;
    const bool sameLine = static_cast<int>(variationLine_.size()) >= start + static_cast<int>(moves.size()) &&
        std::equal(moves.begin(), moves.end(), variationLine_.begin() + start,
            [](const std::string& uci, const MoveRecord& known) { return uci == known.uci; });
    if (!sameLine)
    {
        variationLine_.resize(static_cast<size_t>(start));
        for (const std::string& uci : moves)
        {
            if (!AppendVariationMove(uci))
                break;
        }
        if (static_cast<int>(variationLine_.size()) == start)
            return false;
    }
    ShowVariationPly(start + shownMoves);
    return true;
}

void ChessApp::EnterVariationFromPv(const std::string& pv, int moveCount, const std::string& baseFen)
{
    const std::vector<std::string> moves = SplitPvMoves(pv);
    if (moves.empty() || appMode_ != AppMode::AnalyzePosition)
        return;
    // A line that starts from the shown what-if position extends it.
    const std::string base = baseFen.empty() ? DisplayedFen() : baseFen;
    if (!(variationActive_ && base == BuildFen()) && !BeginVariation(base))
        return;
    if (!PlayInVariation(moves, ClampInt(moveCount, 1, static_cast<int>(moves.size()))) && variationLine_.empty())
        ExitVariationView();
}

std::string ChessApp::BestMoveForShownPosition() const
{
    const std::string fen = DisplayedFen();
    if (const PositionAnalysis* analysis = FindAnalysis(fen); analysis && analysis->Deepest())
        return analysis->Deepest()->bestMove;
    // A game that was saved with its analysis knows the best reply as well.
    for (const MoveRecord& move : history_)
    {
        if (!move.bestMoveUci.empty() && move.beforeFen == fen)
            return move.bestMoveUci;
    }
    return {};
}

bool ChessApp::HandleVariationForward()
{
    if (!variationActive_)
        return false;
    if (variationPly_ < static_cast<int>(variationLine_.size()))
        ShowVariationPly(variationPly_ + 1);
    else if (const std::string best = BestMoveForShownPosition(); !best.empty())
        PlayInVariation({ best }, 1);   // at the end, follow the engine
    return true;
}

bool ChessApp::HandleVariationBack()
{
    if (!variationActive_)
        return false;
    if (variationPly_ > 0)
        ShowVariationPly(variationPly_ - 1);
    else
        ExitVariationView();
    return true;
}
