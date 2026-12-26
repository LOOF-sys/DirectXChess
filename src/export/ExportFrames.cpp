// Builds the frames of a GIF or MP4 export from the game and its analysis.

#include "app/ChessApp.h"

namespace
{
    // How long a piece takes to slide to its square.
    constexpr double kSlideSeconds = 0.25;
}

ExportScene ChessApp::BuildExportScene(const std::vector<ExportFrame>& frames) const
{
    ExportScene scene;
    if (view_)
    {
        const AppView::BoardLook look = view_->CurrentBoardLook();
        scene.lightSquare = look.light;
        scene.darkSquare = look.dark;
        scene.coordinates = look.coordinates;
    }
    scene.blackBelow = boardSide_ == PieceColor::Black;
    for (const MoveRecord& record : history_)
    {
        ExportScene::Move move;
        move.san = QString::fromStdString(record.san.empty() ? record.uci : record.san);
        move.label = ToQString(MoveLabel(record));
        move.number = move.label.section(QLatin1Char('.'), 0, 0).toInt();
        move.white = record.mover != PieceColor::Black;
        move.kind = record.hasQualityMarker ? record.qualityKind : MoveQualityKind::None;
        move.topMove = record.engineTopMove;
        scene.moves.push_back(std::move(move));
    }
    scene.graphPoints = CurrentEvalGraph();
    scene.evalBar = std::any_of(frames.begin(), frames.end(), [](const ExportFrame& frame) { return frame.hasEval; });
    scene.graph = scene.evalBar && !history_.empty();
    scene.moveList = !history_.empty();
    scene.counts = std::any_of(scene.moves.begin(), scene.moves.end(), [](const ExportScene::Move& move) { return move.kind != MoveQualityKind::None; });
    for (const ExportFrame& frame : frames)
    {
        scene.accuracy = scene.accuracy || frame.whiteAccuracy.moves + frame.blackAccuracy.moves > 0;
        scene.explanations = scene.explanations || frame.why.visible;
        scene.lineRows = std::max(scene.lineRows, static_cast<int>(frame.lines.lines.size()));
    }
    return scene;
}

void ChessApp::DescribeExportPosition(ExportFrame& frame) const
{
    // What follows from the position on the board.
    frame.checkedKing = IsKingInCheck(frame.board, frame.turn) ? FindKing(frame.board, frame.turn) : Square{};
    const auto header = [&](PieceColor side) {
        PlayerHeaderView view = PlayerHeaderFor(side, frame.board);
        const bool white = side == PieceColor::White;
        view.hasClock = (white ? frame.white : frame.black).hasClock;
        view.clockText = (white ? frame.white : frame.black).clockText;
        view.clockActive = view.hasClock && frame.turn == side;
        return view;
    };
    frame.white = header(PieceColor::White);
    frame.black = header(PieceColor::Black);
    frame.lines = AnalysisLinesFor(frame.fen);
    if (frame.lines.lines.empty() && frame.lines.emptyText.empty())
        frame.lines.emptyText = L"Not analyzed";
}

void ChessApp::SetExportClocks(ExportFrame& frame, int whiteMs, int blackMs)
{
    frame.white.hasClock = frame.black.hasClock = true;
    frame.white.clockText = FormatClockMs(whiteMs);
    frame.black.clockText = FormatClockMs(blackMs);
}

std::vector<ExportFrame> ChessApp::BuildExportFrames() const
{
    std::vector<ExportFrame> frames;
    frames.reserve(history_.size() + 1);

    ExportFrame start;
    start.fen = PgnStartingFen();
    Square enPassant{};
    if (!ChesskitParseFenBoard(start.fen, start.board, start.turn, enPassant))
    {
        start.board = initialBoard_;
        start.turn = history_.empty() ? currentTurn_ : history_.front().mover;
    }
    start.boardBefore = start.board;
    start.verdict.visible = true;
    start.verdict.text = L"Start position";
    if (const PositionAnalysis* analysis = FindAnalysis(start.fen); analysis && analysis->Deepest())
    {
        const StockfishAnalysisResult& result = *analysis->Deepest();
        start.hasEval = true;
        start.evalBar = EvalBarFor(result.hasMate, result.whiteMate, result.whiteScoreCp, result.reachedDepth);
    }
    if (IsClockEnabled() && appMode_ != AppMode::AnalyzePosition)
        SetExportClocks(start, ClockInputMsNoWrite(), ClockInputMsNoWrite());
    DescribeExportPosition(start);
    frames.push_back(std::move(start));

    std::vector<double> whiteLosses;
    std::vector<double> blackLosses;
    for (size_t i = 0; i < history_.size(); ++i)
    {
        const MoveRecord& record = history_[i];
        const ExportFrame& previous = frames.back();
        const bool white = record.mover != PieceColor::Black;

        ExportFrame frame;
        frame.board = record.boardAfter;
        frame.boardBefore = previous.board;
        frame.turn = record.turnAfter;
        frame.mover = record.mover;
        frame.fen = record.afterFen;
        frame.beforeFen = record.beforeFen;
        frame.historyIndex = static_cast<int>(i);
        frame.shownMoves = frame.gradedMoves = static_cast<int>(i) + 1;
        frame.playedUci = record.uci;
        frame.from = record.from;
        frame.to = record.to;
        frame.qualityKind = record.hasQualityMarker ? record.qualityKind : MoveQualityKind::None;
        frame.engineTopMove = record.engineTopMove;

        frame.hasEval = record.hasEval;
        frame.evalWhiteCp = record.evalWhiteCp;
        frame.evalHasMate = record.evalHasMate;
        frame.evalWhiteMate = record.evalWhiteMate;
        if (record.hasEval)
            frame.evalBar = EvalBarFor(record.evalHasMate, record.evalWhiteMate, record.evalWhiteCp, record.evalDepth);
        else
        {
            // Not analyzed: keep the height, but do not claim a number.
            frame.evalBar = previous.evalBar;
            frame.evalBar.label.clear();
        }
        frame.hasArrow = record.hasSuggestedArrow && !record.engineTopMove && record.qualityKind != MoveQualityKind::ByTheBook;
        frame.arrowFrom = record.suggestedArrowFrom;
        frame.arrowTo = record.suggestedArrowTo;

        frame.info = OpeningTextThroughPly(static_cast<int>(i) + 1);
        frame.moveLabel = MoveLabel(record);
        if (record.hasQualityMarker)
            frame.verdict = VerdictFor(record);
        else
        {
            frame.verdict.visible = true;
            frame.verdict.text = frame.moveLabel;
        }
        frame.why = WhyBoxFor(record);
        frame.brilliantWhyText = record.brilliantWhyText;
        frame.topLinePvs = record.topLinePvs;

        frame.whiteAccuracy = previous.whiteAccuracy;
        frame.blackAccuracy = previous.blackAccuracy;
        if (record.hasAccuracyLoss)
        {
            std::vector<double>& losses = white ? whiteLosses : blackLosses;
            losses.push_back(record.accuracyLoss);
            ExportFrame::Accuracy& accuracy = white ? frame.whiteAccuracy : frame.blackAccuracy;
            accuracy.moves = static_cast<int>(losses.size());
            accuracy.percent = accuracy::OfGame(losses);
            accuracy.elo = accuracy::EstimatedElo(accuracy.percent, accuracy.moves);
        }

        const bool last = i + 1 == history_.size();
        if (IsClockEnabled() && last && appMode_ != AppMode::AnalyzePosition)
            SetExportClocks(frame, whiteClockMs_, blackClockMs_);
        else if (record.hasClockSnapshot)
            SetExportClocks(frame, record.whiteClockAfterMs, record.blackClockAfterMs);
        DescribeExportPosition(frame);
        if (last && HasFinalResult())
        {
            frame.info = CurrentGameResultDisplayText();
            frame.white.clockActive = frame.black.clockActive = false;
        }
        frames.push_back(std::move(frame));
    }
    return frames;
}

// ---------------------------------------------------------------------------
// Animation
// ---------------------------------------------------------------------------

std::vector<ExportFrame::Traveller> ChessApp::ExportTravellers(const ExportFrame& frame)
{
    std::vector<ExportFrame::Traveller> travellers;
    if (frame.playedUci.size() < 4)
        return travellers;
    const Square from = UciToSquare(frame.playedUci, 0);
    const Square to = UciToSquare(frame.playedUci, 2);
    if (!from.valid() || !to.valid() || from == to)
        return travellers;
    const Piece piece = frame.boardBefore[from.row][from.col];
    if (piece.type == PieceType::None)
        return travellers;
    travellers.push_back(ExportFrame::Traveller{ piece, from, to });
    if (piece.type == PieceType::King && from.row == to.row && std::abs(to.col - from.col) == 2)
    {
        // Castling: the rook moves along.
        const Square rook{ from.row, to.col > from.col ? 7 : 0 };
        if (frame.boardBefore[rook.row][rook.col].type == PieceType::Rook)
            travellers.push_back(ExportFrame::Traveller{ frame.boardBefore[rook.row][rook.col], rook, Square{ from.row, (from.col + to.col) / 2 } });
    }
    return travellers;
}

int ChessApp::ExportSlideSteps(int framesPerSecond, double speed)
{
    return ClampInt(static_cast<int>(std::lround(kSlideSeconds * framesPerSecond / std::max(0.1, speed))), 2, 60);
}

void ChessApp::AddExportAnimation(std::vector<ExportFrame>& frames, bool slidePieces, bool smoothEval, int steps, int repeatFrames)
{
    if (frames.size() < 2 || (!slidePieces && !smoothEval))
        return;

    std::vector<ExportFrame> all;
    all.reserve(frames.size() * static_cast<size_t>(steps + 1));
    all.push_back(std::move(frames.front()));
    size_t resting = 0;
    for (size_t i = 1; i < frames.size(); ++i)
    {
        ExportFrame next = std::move(frames[i]);
        const std::vector<ExportFrame::Traveller> travellers = slidePieces ? ExportTravellers(next) : std::vector<ExportFrame::Traveller>{};
        const double fromShare = all[resting].evalBar.valid ? all[resting].evalBar.whiteFraction : 0.5;
        const double toShare = next.evalBar.whiteFraction;
        const bool slides = !travellers.empty();
        const bool evalMoves = smoothEval && next.evalBar.valid && std::abs(toShare - fromShare) > 0.002;
        for (int step = 1; step <= steps && (slides || evalMoves); ++step)
        {
            const double linear = static_cast<double>(step) / (steps + 1);
            const double eased = linear * linear * (3.0 - 2.0 * linear);
            ExportFrame frame;
            if (slides)
            {
                // Everything stays as it was until the piece has landed. Then
                // come the sound, the colours and the verdict.
                frame = all[resting];
                frame.board = next.boardBefore;
                for (const ExportFrame::Traveller& traveller : travellers)
                    frame.board[traveller.from.row][traveller.from.col] = Piece{};
                frame.travellers = travellers;
                frame.travelled = eased;
                frame.checkedKing = {};
                frame.from = next.from;
                frame.to = next.to;
                frame.qualityKind = MoveQualityKind::None;
                frame.engineTopMove = false;
                frame.hasArrow = false;
                frame.why = {};
                frame.lineMove = next.bestLine ? next.lineMove : -1;
                frame.lines = next.bestLine ? next.lines : frame.lines;
                frame.verdict = {};
                frame.verdict.visible = true;
                frame.verdict.text = next.moveLabel;
                frame.historyIndex = next.historyIndex;
                frame.shownMoves = next.shownMoves;
                frame.bestLine = next.bestLine;
                frame.banner = next.banner;
                frame.playedUci.clear();
            }
            else
            {
                // Only the bar moves; the sound belongs to the first picture.
                frame = next;
                next.playedUci.clear();
            }
            frame.tween = true;
            if (evalMoves)
            {
                frame.evalBar = next.evalBar;
                frame.evalBar.whiteFraction = fromShare + (toShare - fromShare) * eased;
            }
            frame.holdMultiplier = 0.055;
            frame.repeatFrames = repeatFrames;
            frame.holdMs = 0;
            all.push_back(std::move(frame));
        }
        resting = all.size();
        all.push_back(std::move(next));
    }
    frames.swap(all);
}

// ---------------------------------------------------------------------------
// Intro, "find the move" and result of an MP4
// ---------------------------------------------------------------------------

std::pair<std::wstring, std::wstring> ChessApp::ExportResultTexts() const
{
    const std::string result = CurrentPgnResult();
    std::wstring title = L"Draw";
    if (result == "1-0" || result == "0-1")
        title = PlayerHeaderFor(result == "1-0" ? PieceColor::White : PieceColor::Black, board_).name + L" won";

    // "White won by checkmate" -> "by checkmate",
    // "anna won - game abandoned" -> "game abandoned"
    std::wstring reason = CurrentGameResultDisplayText();
    size_t start = std::wstring::npos;
    for (const wchar_t* word : { L" won", L"Draw", L"drawn" })
    {
        if (const size_t at = reason.find(word); at != std::wstring::npos)
        {
            start = at + wcslen(word);
            break;
        }
    }
    reason = start == std::wstring::npos ? std::wstring() : reason.substr(start);
    reason.erase(0, std::min(reason.find_first_not_of(L" ,-"), reason.size()));
    if (reason.empty())
        reason = result == "1/2-1/2" ? L"\u00BD \u2013 \u00BD" : (result == "1-0" ? L"1 \u2013 0" : L"0 \u2013 1");
    return { title, reason };
}

std::wstring ChessApp::ExportEventText() const
{
    // "Live Chess  •  2026.12.25", or the time each side has.
    std::wstring text;
    for (const char* wanted : { "Event", "Date" })
    {
        for (const auto& [tag, value] : loadedTags_)
        {
            if (tag == wanted && !value.empty() && value.find('?') == std::string::npos)
                text += (text.empty() ? L"" : L"  \u2022  ") + Utf8ToWide(value);
        }
    }
    if (text.empty() && IsClockEnabled())
        text = FormatClockMs(ClockInputMsNoWrite()) + L" per side";
    return text;
}

void ChessApp::HideExportAnswer(ExportFrame& frame)
{
    // A frame that shows a position without saying anything about it.
    frame.qualityKind = MoveQualityKind::None;
    frame.engineTopMove = false;
    frame.hasArrow = false;
    frame.why = {};
    frame.lines.lines.clear();
    frame.playedUci.clear();
    frame.holdMultiplier = 1.0;
}

ChessApp::ExportMomentStats ChessApp::InsertExportMoments(std::vector<ExportFrame>& frames, int& startFrame, int& endFrame, int startPly, int endPly) const
{
    ExportMomentStats stats;
    if (frames.empty())
        return stats;
    startFrame = ClampInt(startFrame, 0, static_cast<int>(frames.size()) - 1);
    endFrame = ClampInt(endFrame, startFrame, static_cast<int>(frames.size()) - 1);

    const int fps = ClampInt(mp4ExportFps_, 1, 120);
    // Fades and countdowns do not need more than 30 pictures per second.
    const auto animate = [&](const ExportFrame& base, double seconds, const std::function<void(ExportFrame&, double)>& change) {
        const int pictures = std::max(2, static_cast<int>(std::lround(seconds * std::min(30, fps))));
        const int videoFrames = std::max(pictures, static_cast<int>(std::lround(seconds * fps)));
        std::vector<ExportFrame> result;
        result.reserve(static_cast<size_t>(pictures));
        for (int i = 0; i < pictures; ++i)
        {
            ExportFrame frame = base;
            frame.momentProgress = static_cast<double>(i + 1) / pictures;
            frame.repeatFrames = (i + 1) * videoFrames / pictures - i * videoFrames / pictures;
            change(frame, static_cast<double>(i) / pictures);
            result.push_back(std::move(frame));
        }
        return result;
    };
    const auto insert = [&](int at, std::vector<ExportFrame> added) {
        endFrame += static_cast<int>(added.size());
        frames.insert(frames.begin() + at, std::make_move_iterator(added.begin()), std::make_move_iterator(added.end()));
    };

    if (mp4ExportFindMove_)
    {
        const int target = mp4ExportFindMoveNumber_ - 1;
        const auto first = frames.begin() + startFrame;
        const auto last = frames.begin() + endFrame + 1;
        const auto found = std::find_if(first, last, [&](const ExportFrame& frame) { return frame.historyIndex == target; });
        const bool inRange = mp4ExportFindMoveNumber_ >= std::max(1, startPly) && mp4ExportFindMoveNumber_ <= endPly;
        const auto before = std::find_if(std::make_reverse_iterator(found), frames.rend(), [&](const ExportFrame& frame) {
            return !frame.tween && !frame.bestLine && !frame.backFromBestLine && frame.historyIndex == target - 1; });
        if (!inRange || found == last || before == frames.rend())
            stats.findMoveOutsideRange = true;
        else
        {
            ExportFrame base = *before;
            HideExportAnswer(base);
            base.moment = ExportMoment::FindMove;
            base.title = L"Find the best move";
            base.subtitle = TurnStatusForColor(base.turn);
            const int seconds = ClampInt(mp4ExportFindMoveSeconds_, 1, 60);
            insert(static_cast<int>(found - frames.begin()), animate(base, seconds, [seconds](ExportFrame& frame, double progress) {
                frame.secondsLeft = std::max(1, static_cast<int>(std::ceil(seconds * (1.0 - progress) - 1e-6)));
                }));
            stats.findMove = true;
        }
    }

    if (mp4ExportIntro_)
    {
        constexpr double kIntroSeconds = 2.6;
        ExportFrame base = frames[static_cast<size_t>(startFrame)];
        HideExportAnswer(base);
        base.moment = ExportMoment::Intro;
        base.subtitle = ExportEventText();
        insert(startFrame, animate(base, kIntroSeconds, [](ExportFrame&, double) {}));
        stats.intro = true;
    }

    if (mp4ExportShowWinner_)
    {
        if (!HasFinalResult() || endPly != static_cast<int>(history_.size()))
            stats.resultUnavailable = true;
        else
        {
            ExportFrame result = frames[static_cast<size_t>(endFrame)];
            for (int i = endFrame; i >= startFrame; --i)
            {
                const ExportFrame& candidate = frames[static_cast<size_t>(i)];
                if (!candidate.tween && !candidate.bestLine)
                {
                    result = candidate;
                    break;
                }
            }
            const std::string score = CurrentPgnResult();
            result.moment = ExportMoment::Result;
            result.winner = score == "1-0" ? PieceColor::White : (score == "0-1" ? PieceColor::Black : PieceColor::None);
            std::tie(result.title, result.subtitle) = ExportResultTexts();
            result.playedUci.clear();
            result.hasArrow = false;
            result.repeatFrames = 0;
            result.holdMs = ClampInt(mp4ExportFinalDelayMs_, 10, 60000);
            frames.insert(frames.begin() + endFrame + 1, std::move(result));
            ++endFrame;
            stats.result = true;
        }
    }
    return stats;
}

int ChessApp::ExportStartFrameForPly(const std::vector<ExportFrame>& frames, int ply)
{
    for (size_t i = 0; i < frames.size(); ++i)
    {
        if (!frames[i].tween && !frames[i].bestLine && frames[i].historyIndex == ply - 1)
            return static_cast<int>(i);
    }
    return 0;
}

int ChessApp::ExportEndFrameForPly(const std::vector<ExportFrame>& frames, int ply)
{
    // The best line of the last move belongs to it.
    for (size_t i = frames.size(); i-- > 0;)
    {
        if (frames[i].historyIndex == ply - 1)
            return static_cast<int>(i);
    }
    return std::max(0, static_cast<int>(frames.size()) - 1);
}
