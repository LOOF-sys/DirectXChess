// View-model helpers: board geometry, displayed-move lookups, material counts
// and the data snapshots the Qt widgets paint from.

#include "app/ChessApp.h"

// --- board geometry and displayed position ---

bool ChessApp::GetDisplayedLastMoveSquares(Square& from, Square& to) const
{
    if (const MoveRecord* move = DisplayedMove())
    {
        from = move->from;
        to = move->to;
    }
    else if (!variationActive_ && !IsViewingHistory())
    {
        from = lastMoveFromSquare_;
        to = lastMoveToSquare_;
    }
    return from.valid() && to.valid();
}

D2D1_RECT_F ChessApp::InterpolatedLivePieceRect() const
{
    if (!livePieceAnimationActive_ || livePieceAnimationPath_.size() < 2)
        return D2D1::RectF(0, 0, 0, 0);
    const DWORD now = GetTickCount();
    const float raw = livePieceAnimationDurationMs_ > 0
        ? std::min(1.0f, static_cast<float>(now - livePieceAnimationStartTick_) /
            static_cast<float>(livePieceAnimationDurationMs_))
        : 1.0f;
    const float eased = raw * raw * (3.0f - 2.0f * raw);
    const int segmentCount = std::max(1, static_cast<int>(livePieceAnimationPath_.size()) - 1);
    const float scaled = eased * static_cast<float>(segmentCount);
    const int segment = std::min(segmentCount - 1, static_cast<int>(scaled));
    const float local = std::min(1.0f, scaled - static_cast<float>(segment));
    const D2D1_RECT_F from = SquareRect(livePieceAnimationPath_[static_cast<size_t>(segment)].row,
        livePieceAnimationPath_[static_cast<size_t>(segment)].col);
    const D2D1_RECT_F to = SquareRect(livePieceAnimationPath_[static_cast<size_t>(segment + 1)].row,
        livePieceAnimationPath_[static_cast<size_t>(segment + 1)].col);
    return D2D1::RectF(
        from.left + (to.left - from.left) * local,
        from.top + (to.top - from.top) * local,
        from.right + (to.right - from.right) * local,
        from.bottom + (to.bottom - from.bottom) * local);
}

int ChessApp::BoardToDisplayRow(int row) const
{
    return boardSide_ == PieceColor::Black ? 7 - row : row;
}

int ChessApp::BoardToDisplayCol(int col) const
{
    return boardSide_ == PieceColor::Black ? 7 - col : col;
}

int ChessApp::DisplayToBoardRow(int row) const
{
    return boardSide_ == PieceColor::Black ? 7 - row : row;
}

int ChessApp::DisplayToBoardCol(int col) const
{
    return boardSide_ == PieceColor::Black ? 7 - col : col;
}

D2D1_RECT_F ChessApp::SquareRect(int row, int col) const
{
    const int displayRow = BoardToDisplayRow(row);
    const int displayCol = BoardToDisplayCol(col);
    const float x = boardLeft_ + static_cast<float>(displayCol) * squareSize_;
    const float y = boardTop_ + static_cast<float>(displayRow) * squareSize_;
    return D2D1::RectF(x, y, x + squareSize_, y + squareSize_);
}

Square ChessApp::PointToSquare(float x, float y) const
{
    if (x < boardLeft_ || y < boardTop_ || x >= boardLeft_ + boardSize_ || y >= boardTop_ + boardSize_)
        return {};

    int displayCol = static_cast<int>((x - boardLeft_) / squareSize_);
    int displayRow = static_cast<int>((y - boardTop_) / squareSize_);
    return Square{ DisplayToBoardRow(displayRow), DisplayToBoardCol(displayCol) };
}

bool ChessApp::PointInD2DRect(float x, float y, const D2D1_RECT_F& rect)
{
    return x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom;
}

// --- material ---

int ChessApp::StandardPieceCount(PieceType type)
{
    switch (type)
    {
    case PieceType::Queen: return 1;
    case PieceType::Rook: return 2;
    case PieceType::Bishop: return 2;
    case PieceType::Knight: return 2;
    case PieceType::Pawn: return 8;
    default: return 0;
    }
}

int ChessApp::MaterialDisplayValue(PieceType type)
{
    switch (type)
    {
    case PieceType::Queen: return 9;
    case PieceType::Rook: return 5;
    case PieceType::Bishop: return 3;
    case PieceType::Knight: return 3;
    case PieceType::Pawn: return 1;
    default: return 0;
    }
}

int ChessApp::PieceCountOnBoard(const Board& board, PieceColor color, PieceType type)
{
    int count = 0;
    for (const auto& row : board)
    {
        for (const Piece& piece : row)
        {
            if (piece.color == color && piece.type == type)
                ++count;
        }
    }
    return count;
}

int ChessApp::CapturedPieceCountOnBoard(const Board& board, PieceColor color, PieceType type)
{
    return std::max(0, StandardPieceCount(type) - PieceCountOnBoard(board, color, type));
}

int ChessApp::BoardMaterialScoreForColor(const Board& board, PieceColor color)
{
    int score = 0;
    for (const auto& row : board)
    {
        for (const Piece& piece : row)
        {
            if (piece.color == color)
                score += MaterialDisplayValue(piece.type);
        }
    }
    return score;
}

int ChessApp::BoardMaterialAdvantageForSide(const Board& board, PieceColor side, BoardVariant variant)
{
    if (side == PieceColor::None)
        return 0;
    if (IsCheckersVariant(variant))
    {
        // The visible material rail treats every checker as one point. A king
        // remains more valuable to engines, but it is still one physical piece
        // for the audience-facing captured-piece and +N display.
        return CheckersPieceCountOnBoard(board, side) -
            CheckersPieceCountOnBoard(board, Opponent(side));
    }
    return BoardMaterialScoreForColor(board, side) -
        BoardMaterialScoreForColor(board, Opponent(side));
}

// --- move quality text ---

std::string ChessApp::StoredBlunderLinePv(const MoveRecord& record)
{
    if (!record.blunderLinePv.empty())
        return record.blunderLinePv;

    for (const std::string& pv : record.topLinePvs)
    {
        std::vector<std::string> moves = SplitUciPvMoves(pv);
        if (moves.empty() || !VariantMoveTextEqual(moves.front(), record.uci, record.boardVariant))
            continue;
        moves.erase(moves.begin());
        return JoinMoveTokensAscii(moves);
    }
    return {};
}

std::wstring ChessApp::TrimBlunderWhyTextForUi(std::wstring text)
{
    // Unlike Brilliant notes, a leading '-' is semantic here: `-5 material`.
    // Trim only whitespace and transport separators, never arithmetic signs.
    while (!text.empty() && (std::iswspace(text.front()) || text.front() == L'|'))
        text.erase(text.begin());
    while (!text.empty() && std::iswspace(text.back()))
        text.pop_back();
    return text;
}

std::wstring ChessApp::StoredBlunderWhyText(const MoveRecord& record)
{
    if (!record.blunderWhyText.empty())
    {
        // Upgrade v106 positional fallbacks when loading older saved analysis.
        std::wstring stored = TrimBlunderWhyTextForUi(record.blunderWhyText);
        std::wstring lower = stored;
        std::transform(lower.begin(), lower.end(), lower.begin(), [](wchar_t ch) {
            return static_cast<wchar_t>(std::towlower(ch));
            });
        if (lower.find(L" evaluation") != std::wstring::npos ||
            lower.find(L"% win chance") != std::wstring::npos ||
            lower == L"loses the position")
        {
            return L"positional";
        }
        return stored;
    }

    const PieceColor opponent = record.mover == PieceColor::White
        ? PieceColor::Black
        : PieceColor::White;
    if (ChesskitMateIsForMover(
        record.evalHasMate,
        record.evalWhiteMate,
        record.evalWhiteCp,
        opponent))
    {
        const int distance = std::abs(record.evalWhiteMate);
        return distance > 0
            ? (L"mate in " + std::to_wstring(distance))
            : L"forced mate";
    }

    if (record.materialBefore > record.materialAfter)
    {
        const int rawLoss = record.materialBefore - record.materialAfter;
        const int units = std::max(1, static_cast<int>(std::llround(rawLoss / 100.0)));
        return L"-" + std::to_wstring(units) + L" material";
    }

    return L"positional";
}

std::wstring ChessApp::MoveQualityWhyText(const MoveRecord& record)
{
    if (record.qualityKind == MoveQualityKind::Blunder)
    {
        std::wstring why = TrimBlunderWhyTextForUi(StoredBlunderWhyText(record));
        const std::string linePv = StoredBlunderLinePv(record);
        if (!linePv.empty())
            why += L" | line " + Utf8ToWide(linePv);
        return why;
    }
    return record.qualityKind == MoveQualityKind::Brilliant ? record.brilliantWhyText : std::wstring();
}

std::wstring ChessApp::MoveLabel(const MoveRecord& record)
{
    // The number comes from the position, so games that start later count right.
    std::istringstream fields(record.beforeFen);
    std::string field;
    int number = 1;
    for (int i = 0; i < 6 && fields >> field; ++i)
    {
        if (i == 5)
            number = std::max(1, std::atoi(field.c_str()));
    }
    const std::string& move = record.san.empty() ? record.uci : record.san;
    return std::to_wstring(number) + (record.mover == PieceColor::Black ? L"... " : L". ") +
        (move.empty() ? std::wstring(L"(unknown)") : Utf8ToWide(move));
}

std::wstring ChessApp::MoveRecordPgnLabel(int historyIndex) const
{
    if (historyIndex < 0 || historyIndex >= static_cast<int>(history_.size()))
        return L"";
    return MoveLabel(history_[static_cast<size_t>(historyIndex)]);
}

std::vector<MoveQualityKind> ChessApp::MoveQualityNavigationKinds()
{
    return {
        MoveQualityKind::Brilliant,
        MoveQualityKind::Great,
        MoveQualityKind::Best,
        MoveQualityKind::Excellent,
        MoveQualityKind::Good,
        MoveQualityKind::ByTheBook,
        MoveQualityKind::Inaccuracy,
        MoveQualityKind::Mistake,
        MoveQualityKind::Blunder
    };
}

int ChessApp::DashboardActivePly() const
{
    // In a what-if line this is the position of the game it branched off from.
    const bool inHistory = variationActive_ ? variationReturnWasHistory_ : IsViewingHistory();
    const int last = static_cast<int>(history_.size());
    return inHistory ? ClampInt(variationActive_ ? variationReturnViewedPly_ : viewedPly_, 0, last) : last;
}

std::wstring ChessApp::GraphCaption() const
{
    const ReviewProgressView progress = CurrentReviewProgress();
    int evaluated = 0;
    for (const MoveRecord& move : history_)
        evaluated += move.hasEval ? 1 : 0;
    std::wstring text = SelectedAnalysisEngineDisplayName();
    if (progress.depth > 0)
        text += L"  \u2022  depth " + std::to_wstring(progress.depth);
    if (!history_.empty())
        text += L"  \u2022  " + std::to_wstring(evaluated) + L" of " + std::to_wstring(history_.size()) + L" moves evaluated";
    return text;
}

// ---------------------------------------------------------------------------
// GUI snapshots
// ---------------------------------------------------------------------------

std::wstring ChessApp::ToDisplayEvalText(const std::wstring& raw, bool* whiteBetter)
{
    std::wstring text = raw;
    const size_t depthPos = text.find(L" d");
    if (depthPos != std::wstring::npos)
        text = text.substr(0, depthPos);
    while (!text.empty() && std::iswspace(text.front()))
        text.erase(text.begin());

    bool white = true;
    if (text.rfind(L"W ", 0) == 0)
    {
        text = text.substr(2);
    }
    else if (text.rfind(L"B ", 0) == 0)
    {
        white = false;
        text = text.substr(2);
    }
    else if (!text.empty() && text.front() == L'-')
    {
        white = false;
    }

    if (!text.empty() && text.front() == L'+')
        text.erase(text.begin());
    if (!white && !text.empty() && text.front() != L'-' && text != L"0.00")
        text = L"-" + text;
    else if (white && !text.empty() && text.front() != L'M' && text != L"0.00" && text != L"...")
        text = L"+" + text;

    if (whiteBetter)
        *whiteBetter = white;
    return text;
}

std::wstring ChessApp::ShortScoreText(bool hasMate, int whiteMate, int whiteCp, bool* whiteBetter)
{
    const bool white = hasMate ? WhiteMateOutcomeSign(true, whiteMate, whiteCp) >= 0 : whiteCp >= 0;
    if (whiteBetter)
        *whiteBetter = white;
    if (hasMate)
    {
        if (whiteMate == 0)
            return white ? L"1-0" : L"0-1";
        return (white ? L"M" : L"-M") + std::to_wstring(std::abs(whiteMate));
    }
    if (whiteCp == 0)
        return L"0.00";
    wchar_t buffer[32]{};
    swprintf_s(buffer, L"%+.2f", static_cast<double>(whiteCp) / 100.0);
    return buffer;
}

EvalBarView ChessApp::CurrentEvalBarView() const
{
    EvalBarView view;
    if (!evalValid_)
        return view;

    view = EvalBarFor(evalHasMate_, evalWhiteMate_, evalWhiteCp_, evalDepth_);
    // Only the height is animated; the number is always the real one.
    if (smoothEvalEnabled_)
        view.whiteFraction = smoothEvalShare_;
    return view;
}

double ChessApp::EvalShare(bool hasMate, int whiteMate, int whiteCp)
{
    // White's share of the evaluation bar. Same logistic curve as Chesskit's bar.
    if (hasMate)
        return WhiteMateOutcomeSign(true, whiteMate, whiteCp) >= 0 ? 1.0 : 0.0;
    const double share = 1.0 / (1.0 + std::exp(-static_cast<double>(ClampInt(whiteCp, -3000, 3000)) / 400.0));
    return std::max(0.03, std::min(0.97, share));
}

EvalBarView ChessApp::EvalBarFor(bool hasMate, int whiteMate, int whiteCp, int depth)
{
    EvalBarView view;
    view.valid = true;
    view.depth = depth;
    view.whiteFraction = EvalShare(hasMate, whiteMate, whiteCp);
    view.whiteAhead = view.whiteFraction >= 0.5;
    if (hasMate)
    {
        const bool whiteMates = view.whiteAhead;
        const int distance = std::abs(whiteMate);
        view.label = distance == 0 ? std::wstring(L"#") : L"M" + std::to_wstring(distance);
        view.longLabel = distance == 0
            ? std::wstring(whiteMates ? L"1-0 (checkmate)" : L"0-1 (checkmate)")
            : (whiteMates ? L"" : L"-") + view.label;
        return view;
    }

    wchar_t buffer[32]{};
    swprintf_s(buffer, L"%.1f", std::abs(whiteCp) / 100.0);
    view.label = buffer;
    view.longLabel = ShortScoreText(false, 0, whiteCp, nullptr);
    return view;
}

bool ChessApp::GetHintArrow(Square& from, Square& to) const
{
    if (!hintsCheck_ || !UiIsChecked(hintsCheck_) || !HintsAvailable())
        return false;
    // In a game, only the player gets a hint, and only when it is their turn.
    if ((appMode_ == AppMode::PlayStockfish || appMode_ == AppMode::RemotePlay) &&
        !IsViewingHistory() && (gameOver_ || currentTurn_ != playerColor_))
        return false;

    const std::string best = BestMoveForShownPosition();
    if (best.empty())
        return false;
    // Nothing to point out if that is the move that was played here.
    const MoveRecord* next = nullptr;
    if (variationActive_ && variationPly_ < static_cast<int>(variationLine_.size()))
        next = &variationLine_[static_cast<size_t>(variationPly_)];
    else if (!variationActive_ && DashboardActivePly() < static_cast<int>(history_.size()))
        next = &history_[static_cast<size_t>(DashboardActivePly())];
    if (next && VariantMoveTextEqual(next->uci, best, boardVariant_))
        return false;
    return TryVariantMoveEndpoints(best, boardVariant_, from, to) && from.valid() && to.valid();
}

bool ChessApp::HintsAvailable() const
{
    return appMode_ == AppMode::AnalyzePosition || GradesMoves();
}

MoveVerdictView ChessApp::CurrentMoveVerdict() const
{
    MoveVerdictView view;
    const MoveRecord* move = DisplayedMove();
    if (!move || appMode_ == AppMode::Puzzles || appMode_ == AppMode::NoOperation)
        return view;
    const std::wstring label = MoveLabel(*move);
    if (!move->hasQualityMarker)
    {
        view.pending = (variationActive_ || GradesMoves()) && move->qualityKind == MoveQualityKind::None && !enginesPaused_;
        view.visible = view.pending;
        view.text = L"Analyzing " + label + L"\u2026";
        return view;
    }
    return VerdictFor(*move);
}

MoveVerdictView ChessApp::VerdictFor(const MoveRecord& record) const
{
    MoveVerdictView view;
    const MoveRecord* move = &record;
    const std::wstring label = MoveLabel(record);
    view.visible = true;
    view.qualityKind = static_cast<int>(move->qualityKind);
    view.topMove = move->engineTopMove;
    const wchar_t* verdict = L"";
    switch (move->qualityKind)
    {
    case MoveQualityKind::Brilliant: verdict = L" is brilliant."; break;
    case MoveQualityKind::Great: verdict = L" is a perfect move."; break;
    case MoveQualityKind::Best: verdict = L" is the best move."; break;
    case MoveQualityKind::Excellent: verdict = L" is excellent."; break;
    case MoveQualityKind::Good: verdict = L" is okay."; break;
    case MoveQualityKind::ByTheBook: verdict = L" is an opening move."; break;
    case MoveQualityKind::Inaccuracy: verdict = L" is an inaccuracy."; break;
    case MoveQualityKind::Mistake: verdict = L" is a mistake."; break;
    case MoveQualityKind::Blunder: verdict = L" is a blunder."; break;
    default: break;
    }
    view.text = label + verdict;
    if (!move->engineTopMove && !move->bestMoveUci.empty() && move->bestMoveUci != move->uci &&
        move->qualityKind != MoveQualityKind::ByTheBook && !IsCheckersVariant(move->boardVariant))
    {
        const std::vector<std::string> best = PvToSan(move->beforeFen, { move->bestMoveUci });
        if (!best.empty())
            view.text += L" Best was " + Utf8ToWide(best.front()) + L".";
    }
    return view;
}

AnalysisLinesView ChessApp::CurrentAnalysisLinesView() const
{
    AnalysisLinesView view;
    if (appMode_ != AppMode::AnalyzePosition && !(appMode_ == AppMode::RemotePlay && RemoteShouldEvaluate()))
        return view;

    const std::string shown = DisplayedFen();
    view = AnalysisLinesFor(shown);
    view.visible = true;
    view.clickable = appMode_ == AppMode::AnalyzePosition;
    view.title = variationActive_ ? L"What-if line" : L"Engine lines";
    if (!view.lines.empty() || !view.emptyText.empty())
        return view;

    const PositionAnalysis* analysis = FindAnalysis(shown);
    if (enginesPaused_)
        view.emptyText = L"The engines are paused.";
    else if (!HaveReadyEngines() && !engineStartupLoading_)
        view.emptyText = L"No chess engine found next to the app.";
    else if (!analysisEngineReady_)
        view.emptyText = L"The analysis engine is starting\u2026";
    else if (analysis && analysis->finished)
        view.emptyText = L"The engine has nothing to say about this position.";
    else
    {
        AnalysisLineView waiting;
        waiting.pending = true;
        view.lines.assign(static_cast<size_t>(ClampInt(AnalysisMultiPvCount(), 1, kMaxShownLines)), waiting);
    }
    return view;
}

AnalysisLinesView ChessApp::AnalysisLinesFor(const std::string& fen) const
{
    // Everything the engine has found out about a position so far.
    AnalysisLinesView view;
    view.title = L"Engine lines";
    view.detail = SelectedAnalysisEngineDisplayName();
    view.baseFen = fen;
    {
        std::istringstream fields(view.baseFen);
        std::string placement, side, castling, ep;
        int halfmove = 0;
        int fullmove = 1;
        fields >> placement >> side >> castling >> ep;
        if (fields >> halfmove)
            fields >> fullmove;
        view.blackToMove = side == "b";
        view.firstMoveNumber = std::max(1, fullmove);
    }

    // A finished or impossible position is never searched; say why instead of
    // showing rows that would be "calculating" forever.
    if (bool checkmate = false; IsFinishedChessFen(view.baseFen, checkmate))
    {
        view.emptyText = checkmate ? L"Checkmate. There are no moves left to analyze." : L"Stalemate. There are no moves left to analyze.";
        return view;
    }
    if (!IsSearchablePosition(view.baseFen))
    {
        view.emptyText = L"This is not a possible chess position, so the engine cannot analyze it.";
        return view;
    }

    const PositionAnalysis* analysis = FindAnalysis(view.baseFen);
    const StockfishAnalysisResult* result = analysis ? analysis->Deepest() : nullptr;
    const auto addLine = [&](const std::string& pv, const std::wstring& score, bool whiteBetter) {
        AnalysisLineView line;
        line.pv = pv;
        line.evalText = score;
        line.whiteBetter = whiteBetter;
        line.uciMoves = SplitPvMoves(pv);
        if (line.uciMoves.size() > 24)
            line.uciMoves.resize(24);
        if (!IsCheckersVariant(boardVariant_))
        {
            // SAN conversion generates legal moves for every ply, and the same
            // lines are repainted many times per second.
            const std::string key = view.baseFen + "|" + pv;
            auto cached = pvSanCache_.find(key);
            if (cached == pvSanCache_.end())
            {
                if (pvSanCache_.size() > 512)
                    pvSanCache_.clear();
                cached = pvSanCache_.emplace(key, PvToSan(view.baseFen, line.uciMoves)).first;
            }
            line.sanMoves = cached->second;
        }
        view.lines.push_back(std::move(line));
    };

    if (result)
    {
        for (const StockfishAnalysisLine& line : result->lines)
        {
            if (line.pv.empty() || static_cast<int>(view.lines.size()) >= kMaxShownLines)
                continue;
            bool whiteBetter = true;
            const std::wstring score = ShortScoreText(line.hasMate, line.whiteMate, line.whiteScoreCp, &whiteBetter);
            addLine(line.pv, score, whiteBetter);
        }
        view.detail += L"  \u2022  depth " + std::to_wstring(analysis->Depth());
    }
    else
    {
        // A game saved with its analysis has the lines from before each move.
        for (const MoveRecord& move : history_)
        {
            if (!move.hasTopLines || move.beforeFen != view.baseFen)
                continue;
            for (size_t i = 0; i < std::min({ move.topLinePvs.size(), move.topLineTexts.size(), static_cast<size_t>(kMaxShownLines) }); ++i)
            {
                std::wstring header = move.topLineTexts[i];
                if (const size_t close = header.find(L") "); close != std::wstring::npos)
                    header = header.substr(close + 2);
                header = header.substr(0, header.find(L"   "));
                bool whiteBetter = true;
                const std::wstring score = ToDisplayEvalText(header, &whiteBetter);
                addLine(move.topLinePvs[i], score, whiteBetter);
            }
            if (!move.analysisEngineName.empty())
                view.detail = move.analysisEngineName;
            view.detail += L"  \u2022  depth " + std::to_wstring(move.topLinesDepth);
            break;
        }
    }
    return view;
}

std::vector<EvalGraphPoint> ChessApp::CurrentEvalGraph() const
{
    // One point per position. A position that is not evaluated yet continues the
    // line at the last known height.
    std::vector<EvalGraphPoint> points(1);
    for (const MoveRecord& record : history_)
    {
        EvalGraphPoint point = points.back();
        point.qualityKind = static_cast<int>(record.qualityKind);
        if (record.hasEval)
            point.whiteShare = ChesskitLineWinPercentage(record.evalHasMate, record.evalWhiteMate, record.evalWhiteCp) / 100.0;
        points.push_back(point);
    }
    return points;
}

WhyBoxView ChessApp::CurrentWhyBoxView() const
{
    WhyBoxView view;
    if (appMode_ == AppMode::Puzzles)
        return view;
    const MoveRecord* move = DisplayedMove();
    return move ? WhyBoxFor(*move) : view;
}

WhyBoxView ChessApp::WhyBoxFor(const MoveRecord& record) const
{
    WhyBoxView view;
    view.blunder = record.qualityKind == MoveQualityKind::Blunder;
    std::wstring why = MoveQualityWhyText(record);
    if (why.empty())
        return view;

    why = view.blunder ? TrimBlunderWhyTextForUi(why) : StripLeadingSeparatorForUi(why);
    std::wstring lower = why;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](wchar_t ch) {
        return static_cast<wchar_t>(std::towlower(ch));
        });
    if (lower.rfind(L"why?", 0) == 0)
        why = view.blunder ? TrimBlunderWhyTextForUi(why.substr(4)) : StripLeadingSeparatorForUi(why.substr(4));

    view.visible = true;
    view.baseFen = record.beforeFen;

    // "f2e3 -> mate in 4" is about a reply to the move: say "fxe3".
    if (const size_t arrow = why.find(L" -> "); arrow != std::wstring::npos)
    {
        const std::vector<std::string> reply = ExtractUciMoveTokens(WideToUtf8(why.substr(0, arrow)));
        const std::vector<std::string> san = reply.size() == 1 ? PvToSan(record.afterFen, reply) : std::vector<std::string>{};
        if (!san.empty())
        {
            const size_t at = why.find(Utf8ToWide(reply.front()));
            why = why.substr(0, at) + Utf8ToWide(san.front()) + L" leads to " + why.substr(arrow + 4);
        }
    }

    // Locate the move tokens that can be clicked: the ones following a
    // standalone "line" keyword, or every UCI token when there is none.
    struct Hit { size_t pos; size_t len; std::string pv; int moveCount; std::wstring san; };
    std::vector<Hit> hits;
    auto addHits = [&](size_t from, size_t to) {
        const std::wstring segment = why.substr(from, to - from);
        const std::vector<std::string> moves = ExtractUciMoveTokens(WideToUtf8(segment));
        if (moves.empty() || record.uci.empty())
            return false;
        std::string pv = record.uci;
        for (const std::string& move : moves)
            pv += " " + move;
        const std::vector<std::string> san = PvToSan(record.beforeFen, SplitPvMoves(pv));
        size_t search = from;
        for (size_t i = 0; i < moves.size(); ++i)
        {
            const std::wstring wide = Utf8ToWide(moves[i]);
            const size_t at = why.find(wide, search);
            if (at == std::wstring::npos || at >= to)
                continue;
            search = at + wide.size();
            hits.push_back(Hit{ at, wide.size(), pv, static_cast<int>(i) + 2, i + 1 < san.size() ? Utf8ToWide(san[i + 1]) : wide });
        }
        return true;
        };

    bool added = false;
    size_t linePos = 0;
    while ((linePos = FindStandaloneLineKeyword(why, linePos)) != std::wstring::npos)
    {
        size_t segmentStart = linePos + 4;
        size_t segmentEnd = why.find(L",", segmentStart);
        if (segmentEnd == std::wstring::npos)
            segmentEnd = why.size();
        added = addHits(segmentStart, segmentEnd) || added;
        linePos = segmentEnd;
    }
    if (!added)
        addHits(0, why.size());

    std::sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) { return a.pos < b.pos; });
    size_t cursor = 0;
    for (const Hit& hit : hits)
    {
        if (hit.pos < cursor)
            continue;
        if (hit.pos > cursor)
            view.tokens.push_back(WhyTextToken{ why.substr(cursor, hit.pos - cursor), std::string(), 0 });
        view.tokens.push_back(WhyTextToken{ hit.san, hit.pv, hit.moveCount });
        cursor = hit.pos + hit.len;
    }
    if (cursor < why.size())
        view.tokens.push_back(WhyTextToken{ why.substr(cursor), std::string(), 0 });
    return view;
}

std::wstring ChessApp::FormatClockMs(int ms)
{
    ms = std::max(0, ms);
    const int totalSeconds = ms / 1000;
    const int hours = totalSeconds / 3600;
    const int minutes = (totalSeconds / 60) % 60;
    const int seconds = totalSeconds % 60;
    wchar_t buffer[32]{};
    if (hours > 0)
        swprintf_s(buffer, L"%d:%02d:%02d", hours, minutes, seconds);
    else if (totalSeconds < 20)
        swprintf_s(buffer, L"%d:%02d.%d", minutes, seconds, (ms % 1000) / 100);
    else
        swprintf_s(buffer, L"%d:%02d", minutes, seconds);
    return buffer;
}

PlayerHeaderView ChessApp::CurrentPlayerHeaderView(PieceColor side) const
{
    PlayerHeaderView view = PlayerHeaderFor(side, DisplayBoardForDrawing());
    if (appMode_ == AppMode::Puzzles && puzzle_.Has())
        view.name = side == puzzle_.solver ? L"You" : L"Opponent";

    if (IsClockEnabled() && appMode_ != AppMode::AnalyzePosition && appMode_ != AppMode::NoOperation)
    {
        const int ms = side == PieceColor::White ? whiteClockMs_ : blackClockMs_;
        view.hasClock = true;
        view.clockText = FormatClockMs(ms);
        view.clockActive = !gameOver_ && !IsViewingHistory() && currentTurn_ == side;
        view.clockLow = ms < 20000;
    }

    return view;
}

PlayerHeaderView ChessApp::PlayerHeaderFor(PieceColor side, const Board& board) const
{
    PlayerHeaderView view;
    view.white = side == PieceColor::White;
    const std::string name = PgnHeaderName(side);
    view.name = name.empty() || name == "?" ? (view.white ? L"White" : L"Black") : Utf8ToWide(name);
    // Pieces this side has captured are the ones the opponent is missing.
    const PieceType types[] = { PieceType::Pawn, PieceType::Knight, PieceType::Bishop, PieceType::Rook, PieceType::Queen };
    for (size_t i = 0; i < view.captured.size(); ++i)
        view.captured[i] = CapturedPieceCountOnBoard(board, Opponent(side), types[i]);
    view.materialAdvantage = std::max(0, BoardMaterialAdvantageForSide(board, side, boardVariant_));
    return view;
}
