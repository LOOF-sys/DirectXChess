// Puzzle mode: hands out puzzles, checks the solver's moves, plays the replies
// and explains the solution afterwards.

#include "app/ChessApp.h"
#include "puzzles/PuzzleThemes.h"

namespace
{
    using puzzles::Position;
    using puzzles::Puzzle;
    using puzzles::PuzzleKind;
    using Stage = PuzzleSession::Stage;

    constexpr DWORD kSetupDelayMs = 700;
    constexpr DWORD kReplyDelayMs = 450;
    constexpr DWORD kTakeBackDelayMs = 900;
    constexpr DWORD kShowDelayMs = 850;
    constexpr DWORD kHousekeepingMs = 1000;
    constexpr const wchar_t* kModeDescription = L"Puzzles come from simulated games and are checked by the engine.";

    const wchar_t* SideName(PieceColor side)
    {
        return side == PieceColor::Black ? L"Black" : L"White";
    }

    std::wstring CountOf(int count, const wchar_t* noun)
    {
        return std::to_wstring(count) + L" " + noun + (count == 1 ? L"" : L"s");
    }

    std::wstring Headline(const Puzzle& puzzle)
    {
        const int moves = puzzle.SolverMoves();
        switch (puzzle.kind)
        {
        case PuzzleKind::Mate: return L"Checkmate in " + std::to_wstring(moves);
        case PuzzleKind::WinMaterial: return L"Win material";
        case PuzzleKind::Positional: return L"Gain a positional advantage";
        case PuzzleKind::Hold: return moves == 1 ? L"Hold the balance" : L"Hold the balance for " + std::to_wstring(moves) + L" moves";
        }
        return L"Find the best move";
    }

    std::wstring Task(const Puzzle& puzzle, PieceColor solver)
    {
        const int moves = puzzle.SolverMoves();
        const std::wstring many = moves == 1 ? L"There is one good move." : L"There is one good move each time, " + CountOf(moves, L"move") + L" in all.";
        switch (puzzle.kind)
        {
        case PuzzleKind::Mate:
            return moves == 1 ? L"Find the move that ends the game." : std::wstring(L"Force mate, whatever ") + SideName(puzzles::Other(solver)) + L" plays.";
        case PuzzleKind::WinMaterial: return L"Find the tactic that comes out ahead. " + many;
        case PuzzleKind::Positional: return L"Improve your position without winning material. " + many;
        case PuzzleKind::Hold: return L"You are under pressure and everything else loses. " + many;
        }
        return many;
    }

    // Moves in SAN with move numbers: "24. Rxe8+ Kh7 25. Qf5+".
    std::wstring NumberedMoves(Position position, const std::vector<std::string>& moves)
    {
        std::ostringstream text;
        bool first = true;
        for (const std::string& uci : moves)
        {
            const std::optional<Move> move = position.FromUci(uci);
            if (!move)
                break;
            if (position.Turn() == PieceColor::White)
                text << (first ? "" : " ") << position.FullmoveNumber() << ". ";
            else if (first)
                text << position.FullmoveNumber() << "... ";
            else
                text << " ";
            text << position.San(*move);
            position.Play(*move);
            first = false;
        }
        return Utf8ToWide(text.str());
    }

    Position PlayAll(Position position, const std::vector<std::string>& moves)
    {
        for (const std::string& uci : moves)
        {
            const std::optional<Move> move = position.FromUci(uci);
            if (!move)
                break;
            position.Play(*move);
        }
        return position;
    }

    // True when the solver gives check on every move until a position returns.
    bool IsPerpetualCheck(Position position, const Puzzle& puzzle)
    {
        const PieceColor solver = position.Turn();
        std::set<std::string> seen{ position.Key() };
        for (const std::vector<std::string>* part : { &puzzle.solution, &puzzle.aftermath })
        {
            for (const std::string& uci : *part)
            {
                const std::optional<Move> move = position.FromUci(uci);
                if (!move || (position.Turn() == solver && !position.GivesCheck(*move)))
                    return false;
                position.Play(*move);
                if (!seen.insert(position.Key()).second)
                    return true;
            }
        }
        return false;
    }

    std::vector<std::wstring> Explain(const Puzzle& puzzle)
    {
        std::vector<std::wstring> notes;
        const std::optional<Position> start = puzzle.Start();
        if (!start)
            return notes;
        const Position solved = PlayAll(*start, puzzle.solution);

        wchar_t evaluation[32]{};
        swprintf_s(evaluation, L"%+.1f", puzzle.evaluation / 100.0);
        const bool forcesMate = puzzle.evaluation >= 10000;
        if (puzzle.kind == PuzzleKind::WinMaterial)
            notes.push_back(L"Comes out " + CountOf(puzzle.materialGain, L"pawn") + L" better in material" +
                (forcesMate ? L", with mate to follow." : L" (evaluation " + std::wstring(evaluation) + L")."));
        if (puzzle.kind == PuzzleKind::Hold)
            notes.push_back((IsPerpetualCheck(*start, puzzle) ? L"Draws by perpetual check: " + std::wstring(SideName(puzzles::Other(start->Turn()))) + L" cannot escape."
                : L"Keeps the game level (evaluation " + std::wstring(evaluation) + L").") + L" Every other move loses.");
        if (puzzle.kind == PuzzleKind::Positional)
        {
            const Position end = PlayAll(solved, puzzle.aftermath);
            for (const std::string& gain : puzzles::FindPositionalGains(*start, end, start->Turn()))
            {
                if (notes.size() < 3)
                    notes.push_back(Utf8ToWide(gain));
            }
            notes.push_back(forcesMate ? std::wstring(L"The engine even finds a forced mate from here.")
                : L"The engine puts the advantage at " + std::wstring(evaluation) + L".");
        }

        notes.push_back(L"Solution: " + NumberedMoves(*start, puzzle.solution));
        if (!puzzle.aftermath.empty())
            notes.push_back(L"Best play goes on: " + NumberedMoves(solved, puzzle.aftermath));
        std::wstring origin = L"From a simulated game between " + std::to_wstring(puzzle.players / 50 * 50) + L"-rated players";
        if (!puzzle.opening.empty())
            origin += L", " + Utf8ToWide(puzzle.opening);
        notes.push_back(origin + L".");
        return notes;
    }
}

// ---------------------------------------------------------------------------
// Entering, leaving and settings
// ---------------------------------------------------------------------------

void ChessApp::EnterPuzzleMode()
{
    if (!puzzleGenerator_.IsOpen())
    {
        wchar_t modulePath[MAX_PATH]{};
        GetModuleFileNameW(nullptr, modulePath, MAX_PATH);
        const std::wstring folder = DirectoryOf(modulePath);
        puzzles::PuzzleGenerator::Files files;
        files.openings = AssetPath(L"puzzles\\openings.tsv");
        files.starter = AssetPath(L"puzzles\\starter.tsv");
        files.stock = folder + L"\\puzzles_generated.tsv";
        files.seen = folder + L"\\puzzles_seen.txt";
        const HWND window = hwnd_;
        puzzleGenerator_.Open(files, [window]() { PostMessageW(window, WM_PUZZLE_READY, 0, 0); });
    }
    engineStatusText_ = kModeDescription;
    RefreshPuzzleEngines();
    puzzleGenerator_.SetGoal(puzzleRating_, puzzleKinds_);
    puzzleGenerator_.Resume();

    // Coming back to an unfinished puzzle starts it over.
    if (puzzle_.Has() && !puzzle_.counted)
        SetUpPuzzleBoard();
    else
        NextPuzzle();
}

void ChessApp::LeavePuzzleMode()
{
    if (puzzle_.stage == Stage::TakeBack)
        TakeBackPuzzleMove();
    puzzle_.stage = Stage::None;
    puzzle_.hintLevel = 0;
    puzzle_.message.clear();
    puzzleGenerator_.Pause();
}

void ChessApp::RefreshPuzzleEngines()
{
    // The rating model was fitted with Stockfish, so it goes first if present,
    // then the engine chosen for analysis, then any other.
    const std::wstring selected = SelectedAnalysisEnginePath();
    std::vector<std::pair<int, std::wstring>> ranked;
    for (const EngineCandidate& engine : detectedEngines_)
    {
        const bool lines = std::any_of(engine.allUciOptions.begin(), engine.allUciOptions.end(),
            [](const CustomUciOption& option) { return option.name == "MultiPV"; });
        if (!engine.startupReady || !lines || engine.hasForceJumpOption)
            continue;
        std::wstring name = FileNameOf(engine.path);
        std::transform(name.begin(), name.end(), name.begin(), [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); });
        const int rank = name.find(L"stockfish") != std::wstring::npos ? 0 : engine.path == selected ? 1 : 2;
        ranked.emplace_back(rank, engine.path);
    }
    std::stable_sort(ranked.begin(), ranked.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<std::wstring> paths;
    for (const auto& entry : ranked)
        paths.push_back(entry.second);
    puzzleGenerator_.SetEngines(std::move(paths));
}

void ChessApp::SetPuzzleSettings(int rating, const puzzles::PuzzleGenerator::Kinds& kinds)
{
    puzzleRating_ = rating;
    puzzleKinds_ = kinds;
    puzzleGenerator_.SetGoal(rating, kinds);
    RequestRepaint();
}

// ---------------------------------------------------------------------------
// Serving puzzles
// ---------------------------------------------------------------------------

void ChessApp::NextPuzzle()
{
    if (appMode_ != AppMode::Puzzles)
        return;
    puzzleGenerator_.Resume();
    if (std::optional<Puzzle> next = puzzleGenerator_.Request())
    {
        BeginPuzzle(std::move(*next));
        return;
    }
    if (puzzle_.stage == Stage::TakeBack)
        TakeBackPuzzleMove();
    puzzle_.stage = Stage::Waiting;
    puzzle_.counted = true;     // moving on without solving it is not a miss
    puzzle_.hintLevel = 0;
    puzzle_.message.clear();
    ClearSelection();
    UpdateGameStatus();
    RequestRepaint();
}

void ChessApp::StopPuzzleSearch()
{
    if (puzzle_.stage != Stage::Waiting)
        return;
    // Also ends the quiet work in the background, until the next request.
    puzzleGenerator_.Pause();
    puzzle_.stage = Stage::None;
    UpdateGameStatus();
    RequestRepaint();
}

void ChessApp::PollPuzzleGenerator()
{
    if (appMode_ != AppMode::Puzzles || puzzle_.stage != Stage::Waiting)
        return;
    if (std::optional<Puzzle> next = puzzleGenerator_.Poll())
        BeginPuzzle(std::move(*next));
}

void ChessApp::BeginPuzzle(Puzzle puzzle)
{
    const std::optional<Position> start = puzzle.Start();
    if (!start)
        return;
    puzzle_.solver = start->Turn();
    puzzle_.puzzle = std::move(puzzle);
    puzzle_.counted = false;
    puzzle_.helped = false;
    SetUpPuzzleBoard();
}

void ChessApp::SetUpPuzzleBoard()
{
    // The simulated game goes into the move list, so the solver can look back
    // at how the position came about. Its last move is played a moment later.
    ResetBoard(false);
    const std::vector<std::string>& game = puzzle_.puzzle->game;
    for (size_t i = 0; i + 1 < game.size(); ++i)
    {
        Move move{};
        if (!FindLegalMoveFromUci(game[i], move))
            break;
        MakeMove(move);
    }
    CancelLivePieceAnimation();
    OnPlayerColorChanged(puzzle_.solver);
    engineStatusText_ = kModeDescription;

    puzzle_.step = 0;
    puzzle_.hintLevel = 0;
    puzzle_.message.clear();
    puzzle_.themes.clear();
    puzzle_.notes.clear();
    puzzle_.stage = Stage::Setup;
    puzzle_.actAtTick = GetTickCount() + kSetupDelayMs;
    UpdateMoveNavButtons();
    UpdateGameStatus();
    RequestRepaint();
}

void ChessApp::RetryPuzzle()
{
    if (appMode_ != AppMode::Puzzles || !puzzle_.Has())
        return;
    puzzle_.helped = false;     // the score keeps the first result
    SetUpPuzzleBoard();
}

void ChessApp::AnalyzePuzzle()
{
    if (appMode_ == AppMode::Puzzles && puzzle_.Has())
        SelectModeFromUi(AppMode::AnalyzePosition);
}

// ---------------------------------------------------------------------------
// Solving
// ---------------------------------------------------------------------------

bool ChessApp::PuzzleAcceptsMoves() const
{
    return appMode_ == AppMode::Puzzles && puzzle_.stage == Stage::Solving && !IsViewingHistory();
}

void ChessApp::PlayPuzzleMove(const Move& move, MoveQualityKind mark)
{
    const bool capture = move.enPassant || board_[move.to.row][move.to.col].type != PieceType::None;
    if (IsViewingHistory())
        JumpMoveHistoryToEnd();
    ClearSelection();
    MakeMove(move);
    PlayMoveSound(capture);
    if (history_.empty())
        return;
    MoveRecord& record = history_.back();
    record.qualityKind = mark;
    record.hasQualityMarker = mark != MoveQualityKind::None;
    record.engineTopMove = mark == MoveQualityKind::Best;
}

void ChessApp::OnPuzzleMove(const Move& move)
{
    if (!PuzzleAcceptsMoves())
        return;
    const Puzzle& puzzle = *puzzle_.puzzle;
    const std::string uci = MoveToUci(move);
    bool correct = uci == puzzle.solution[puzzle_.step];
    std::wstring san = Utf8ToWide(uci);
    if (const std::optional<Position> position = Position::FromFen(BuildFen()))
    {
        if (const std::optional<Move> played = position->FromUci(uci))
        {
            san = Utf8ToWide(position->San(*played));
            // Any mate will do where the solution mates.
            const bool last = puzzle_.step + 1 == puzzle.solution.size();
            correct = correct || (puzzle.kind == PuzzleKind::Mate && last && position->After(*played).IsCheckmate());
        }
    }

    puzzle_.hintLevel = 0;
    if (!correct)
    {
        PuzzleSession::Snapshot& before = puzzle_.beforeWrongMove;
        before = PuzzleSession::Snapshot{ board_, currentTurn_, castlingRights_, enPassantTarget_, halfmoveClock_,
            fullmoveNumber_, lastMoveFromSquare_, lastMoveToSquare_, history_.size() };
        PlayPuzzleMove(move, MoveQualityKind::Blunder);
        puzzle_.helped = true;
        puzzle_.message = san + L" is not the move. Try again.";
        puzzle_.messageIsGood = false;
        puzzle_.stage = Stage::TakeBack;
        puzzle_.actAtTick = GetTickCount() + kTakeBackDelayMs;
    }
    else
    {
        PlayPuzzleMove(move, MoveQualityKind::Best);
        if (++puzzle_.step >= puzzle.solution.size())
        {
            FinishPuzzle();
        }
        else
        {
            puzzle_.message = san + L" is right. Keep going.";
            puzzle_.messageIsGood = true;
            puzzle_.stage = Stage::Reply;
            puzzle_.actAtTick = GetTickCount() + kReplyDelayMs;
        }
    }
    UpdateGameStatus();
    RequestRepaint();
}

void ChessApp::TakeBackPuzzleMove()
{
    const PuzzleSession::Snapshot& before = puzzle_.beforeWrongMove;
    if (IsViewingHistory())
        JumpMoveHistoryToEnd();
    const Piece piece = before.board[lastMoveFromSquare_.row][lastMoveFromSquare_.col];
    const std::vector<Square> path = { lastMoveToSquare_, lastMoveFromSquare_ };
    board_ = before.board;
    currentTurn_ = before.turn;
    castlingRights_ = before.castling;
    enPassantTarget_ = before.enPassant;
    halfmoveClock_ = before.halfmoveClock;
    fullmoveNumber_ = before.fullmoveNumber;
    lastMoveFromSquare_ = before.lastFrom;
    lastMoveToSquare_ = before.lastTo;
    history_.resize(std::min(history_.size(), before.historySize));
    ClearSelection();
    UpdateReviewSummary();
    UpdateMoveNavButtons();
    StartLivePieceAnimation(board_, piece, path);
    puzzle_.stage = Stage::Solving;
}

void ChessApp::GivePuzzleHint()
{
    if (!PuzzleAcceptsMoves())
        return;
    puzzle_.hintLevel = std::min(2, puzzle_.hintLevel + 1);
    puzzle_.helped = true;
    const Square from = UciToSquare(puzzle_.puzzle->solution[puzzle_.step], 0);
    const wchar_t* piece = L"piece";
    switch (board_[from.row][from.col].type)
    {
    case PieceType::Pawn: piece = L"pawn"; break;
    case PieceType::Knight: piece = L"knight"; break;
    case PieceType::Bishop: piece = L"bishop"; break;
    case PieceType::Rook: piece = L"rook"; break;
    case PieceType::Queen: piece = L"queen"; break;
    case PieceType::King: piece = L"king"; break;
    default: break;
    }
    puzzle_.message = puzzle_.hintLevel == 1
        ? std::wstring(L"Look at your ") + piece + L" on " + Utf8ToWide(SquareToUci(from)) + L"."
        : L"The arrow shows the move.";
    puzzle_.messageIsGood = true;
    RequestRepaint();
}

void ChessApp::ShowPuzzleSolution()
{
    if (appMode_ != AppMode::Puzzles || !puzzle_.Has() || puzzle_.stage == Stage::Finished ||
        puzzle_.stage == Stage::Showing || puzzle_.stage == Stage::Waiting)
        return;
    if (puzzle_.stage == Stage::TakeBack)
        TakeBackPuzzleMove();
    puzzle_.helped = true;
    puzzle_.hintLevel = 0;
    puzzle_.message = L"This is how it goes.";
    puzzle_.messageIsGood = true;
    // If the opponent's first move is still to come, it is played first.
    const bool setup = puzzle_.stage == Stage::Setup;
    puzzle_.stage = Stage::Showing;
    puzzle_.actAtTick = GetTickCount() + (setup ? 0 : kReplyDelayMs);
    if (setup)
        PlaySetupMove();
    ClearSelection();
    UpdateGameStatus();
    RequestRepaint();
}

void ChessApp::PlaySetupMove()
{
    Move move{};
    if (FindLegalMoveFromUci(puzzle_.puzzle->game.back(), move))
        PlayPuzzleMove(move, MoveQualityKind::None);
}

void ChessApp::FinishPuzzle()
{
    const Puzzle& puzzle = *puzzle_.puzzle;
    puzzle_.stage = Stage::Finished;
    if (!puzzle_.counted)
        ++(puzzle_.helped ? puzzle_.missed : puzzle_.solved);
    puzzle_.counted = true;
    puzzle_.messageIsGood = true;
    puzzle_.message = puzzle_.helped ? L"That is the solution." : L"Solved!";
    puzzle_.notes = Explain(puzzle);
    puzzle_.themes.clear();
    const Position before = PlayAll(Position(), std::vector<std::string>(puzzle.game.begin(), puzzle.game.end() - 1));
    if (const std::optional<Move> setup = before.FromUci(puzzle.game.back()))
    {
        for (const std::string& theme : puzzles::FindThemes(before, *setup, puzzle.solution))
            puzzle_.themes.push_back(Utf8ToWide(theme));
    }

    // The evaluation bar stays neutral while solving and moves only now.
    const int sign = puzzle_.solver == PieceColor::White ? 1 : -1;
    evalValid_ = true;
    evalHasMate_ = puzzle.kind == PuzzleKind::Mate;
    evalWhiteMate_ = 0;
    evalWhiteCp_ = sign * (evalHasMate_ ? 100000 : ClampInt(puzzle.evaluation, -3000, 3000));
    evalDepth_ = 0;
}

void ChessApp::UpdatePuzzleTimeline()
{
    if (appMode_ != AppMode::Puzzles)
        return;
    const DWORD now = GetTickCount();
    if (now - puzzleHousekeepingTick_ >= kHousekeepingMs)
    {
        puzzleHousekeepingTick_ = now;
        RefreshPuzzleEngines();
        puzzleGenerator_.Supervise();
        if (puzzle_.stage == Stage::Waiting)
        {
            // A growing tolerance can make a stocked puzzle acceptable.
            PollPuzzleGenerator();
            UpdateGameStatus();
            RequestRepaint();
        }
    }

    const bool timed = puzzle_.stage == Stage::Setup || puzzle_.stage == Stage::Reply ||
        puzzle_.stage == Stage::TakeBack || puzzle_.stage == Stage::Showing;
    if (!timed || static_cast<LONG>(now - puzzle_.actAtTick) < 0)
        return;

    switch (puzzle_.stage)
    {
    case Stage::Setup:
        PlaySetupMove();
        puzzle_.stage = Stage::Solving;
        break;
    case Stage::TakeBack:
        TakeBackPuzzleMove();
        break;
    case Stage::Reply:
    case Stage::Showing:
    {
        const std::vector<std::string>& solution = puzzle_.puzzle->solution;
        const bool solverMove = puzzle_.step % 2 == 0;
        Move move{};
        if (puzzle_.step >= solution.size() || !FindLegalMoveFromUci(solution[puzzle_.step], move))
        {
            FinishPuzzle();
            break;
        }
        PlayPuzzleMove(move, solverMove ? MoveQualityKind::Best : MoveQualityKind::None);
        ++puzzle_.step;
        if (puzzle_.step >= solution.size())
            FinishPuzzle();
        else if (puzzle_.stage == Stage::Reply)
            puzzle_.stage = Stage::Solving;
        else
            puzzle_.actAtTick = now + kShowDelayMs;
        break;
    }
    default:
        break;
    }
    UpdateGameStatus();
    RequestRepaint();
}

// ---------------------------------------------------------------------------
// What the user interface shows
// ---------------------------------------------------------------------------

bool ChessApp::GetPuzzleHint(Square& from, Square& to) const
{
    from = {};
    to = {};
    if (appMode_ != AppMode::Puzzles || puzzle_.stage != Stage::Solving || puzzle_.hintLevel == 0)
        return false;
    const std::string& uci = puzzle_.puzzle->solution[puzzle_.step];
    from = UciToSquare(uci, 0);
    if (puzzle_.hintLevel > 1)
        to = UciToSquare(uci, 2);
    return true;
}

std::wstring ChessApp::PuzzleStatusText() const
{
    switch (puzzle_.stage)
    {
    case Stage::None: return L"Puzzles";
    case Stage::Waiting: return L"Generating a puzzle";
    case Stage::Finished: return L"Puzzle finished";
    default: return std::wstring(SideName(puzzle_.solver)) + L" to move  |  " + Headline(*puzzle_.puzzle);
    }
}

PuzzlePanelView ChessApp::CurrentPuzzlePanelView() const
{
    PuzzlePanelView view;
    view.visible = appMode_ == AppMode::Puzzles;
    if (!view.visible)
        return view;
    if (puzzle_.solved + puzzle_.missed > 0)
        view.score = L"Solved " + std::to_wstring(puzzle_.solved) + L" of " + std::to_wstring(puzzle_.solved + puzzle_.missed) + L" without help";

    if (puzzle_.stage == Stage::Waiting || puzzle_.stage == Stage::None)
    {
        const puzzles::PuzzleGenerator::Progress progress = puzzleGenerator_.CurrentProgress();
        const bool noEngine = !HaveReadyEngines() && !engineStartupLoading_;
        view.waiting = puzzle_.stage == Stage::Waiting && progress.problem.empty() && !noEngine;
        view.headline = view.waiting ? L"Making a puzzle\u2026" : L"No puzzle yet";
        if (noEngine)
            view.task = L"New puzzles need a chess engine such as Stockfish next to the app.";
        else if (!progress.problem.empty())
            view.task = progress.problem;
        else if (!view.waiting)
            view.task = L"Choose a rating and press New puzzle.";
        else if (!HaveReadyEngines())
            view.task = L"Waiting for the chess engine to start.";
        else
            view.task = L"Simulating games and looking for a position rated " +
                std::to_wstring(puzzleRating_ - progress.tolerance) + L"\u2013" + std::to_wstring(puzzleRating_ + progress.tolerance) + L": " +
                CountOf(static_cast<int>(progress.games), L"game") + L", " + CountOf(static_cast<int>(progress.positions), L"position") +
                L", " + CountOf(progress.seconds, L"second") + L".";
        return view;
    }

    const Puzzle& puzzle = *puzzle_.puzzle;
    view.hasPuzzle = true;
    view.finished = puzzle_.stage == Stage::Finished;
    view.canHelp = !view.finished && puzzle_.stage != Stage::Showing;
    view.whiteToMove = puzzle_.solver == PieceColor::White;
    view.headline = Headline(puzzle);
    view.task = Task(puzzle, puzzle_.solver);
    view.movesTotal = puzzle.SolverMoves();
    view.movesFound = static_cast<int>(puzzle_.step + 1) / 2;
    view.rating = puzzle.rating;
    view.message = puzzle_.message;
    view.messageIsGood = puzzle_.messageIsGood;
    view.themes = puzzle_.themes;
    view.notes = puzzle_.notes;
    return view;
}
