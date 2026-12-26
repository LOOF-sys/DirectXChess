// The best line after a brilliant move, played out on the gray board of an export.

#include "app/ChessApp.h"

std::string ChessApp::ExportLowerAscii(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
        });
    return value;
}

void ChessApp::AddUniqueBrilliantPathwayCandidate(
    std::vector<BrilliantPathwayCandidate>& candidates,
    std::vector<std::string> moves,
    bool directTopEnginePv)
{
    for (std::string& move : moves)
        move = ExportLowerAscii(TrimAscii(move));
    moves.erase(std::remove_if(moves.begin(), moves.end(), [](const std::string& move) {
        return !IsUciMoveTokenText(move);
        }), moves.end());
    if (moves.empty())
        return;

    for (BrilliantPathwayCandidate& existing : candidates)
    {
        if (existing.moves == moves)
        {
            existing.directTopEnginePv = existing.directTopEnginePv || directTopEnginePv;
            return;
        }
    }

    BrilliantPathwayCandidate candidate;
    candidate.moves = std::move(moves);
    candidate.directTopEnginePv = directTopEnginePv;
    candidate.sourceOrder = static_cast<int>(candidates.size());
    candidates.push_back(std::move(candidate));
}

std::vector<ChessApp::BrilliantPathwayCandidate> ChessApp::BrilliantPathwayCandidates(const ExportFrame& frame) const
{
    std::vector<BrilliantPathwayCandidate> candidates;

    const std::string why = WideToUtf8(frame.brilliantWhyText);
    const std::string lowerWhy = ExportLowerAscii(why);
    size_t search = 0;
    while ((search = lowerWhy.find("line ", search)) != std::string::npos)
    {
        const size_t start = search + 5;
        size_t end = why.size();
        for (char delimiter : { ',', ';', '\n', '\r' })
        {
            const size_t found = why.find(delimiter, start);
            if (found != std::string::npos)
                end = std::min(end, found);
        }
        AddUniqueBrilliantPathwayCandidate(
            candidates,
            ExtractUciMoveTokens(why.substr(start, end - start)),
            false);
        search = std::max(start, end);
    }

    // A verified Brilliant explanation can contain a compact engine line
    // without the literal word "line". Legality validation safely trims it.
    AddUniqueBrilliantPathwayCandidate(candidates, ExtractUciMoveTokens(why), false);

    // Only the first usable MultiPV entry is the direct top-engine
    // continuation. Lower MultiPV alternatives may still verify mate/material,
    // but they cannot drive the positional-only four-ply simulation.
    bool assignedDirectTopEnginePv = false;
    for (const std::string& pv : frame.topLinePvs)
    {
        std::vector<std::string> moves = SplitUciPvMoves(pv);
        for (std::string& move : moves)
            move = ExportLowerAscii(move);
        if (!moves.empty() && !frame.playedUci.empty() &&
            moves.front() == ExportLowerAscii(frame.playedUci))
        {
            moves.erase(moves.begin());
        }
        if (moves.empty())
            continue;

        const bool directTopEnginePv = !assignedDirectTopEnginePv;
        AddUniqueBrilliantPathwayCandidate(
            candidates, std::move(moves), directTopEnginePv);
        assignedDirectTopEnginePv = true;
    }

    return candidates;
}

std::vector<std::string> ChessApp::ValidateBrilliantPathwayMoves(
    const ExportFrame& frame,
    const std::vector<std::string>& candidate) const
{
    std::vector<std::string> valid;
    if (candidate.empty() || frame.turn == PieceColor::None)
        return valid;

    Board board = frame.board;
    PieceColor turn = frame.turn;
    Square enPassant{};
    Board parsedBoard{};
    PieceColor parsedTurn = PieceColor::None;
    if (!frame.fen.empty() && ChesskitParseFenBoard(frame.fen, parsedBoard, parsedTurn, enPassant))
    {
        board = parsedBoard;
        turn = parsedTurn;
    }

    constexpr size_t kMaxPathwayMoves = 64;
    for (std::string move : candidate)
    {
        move = ExportLowerAscii(TrimAscii(move));
        if (!IsUciMoveTokenText(move))
            break;

        // A saved PV can still include the already-played Brilliant move.
        if (valid.empty() && !frame.playedUci.empty() &&
            move == ExportLowerAscii(frame.playedUci))
        {
            continue;
        }

        const std::vector<std::string> legalMoves = ChesskitLegalUciMovesFromBoard(board, turn, enPassant);
        if (std::find(legalMoves.begin(), legalMoves.end(), move) == legalMoves.end())
            break;

        valid.push_back(move);
        ChesskitApplyUciMoveToBoard(board, move, enPassant);
        turn = Opponent(turn);
        if (valid.size() >= kMaxPathwayMoves)
            break;
    }
    return valid;
}

int ChessApp::BrilliantMaterialBeforeMove(const ExportFrame& frame) const
{
    int materialBeforeBrilliant = ChesskitMaterialForMover(frame.board, frame.mover);
    Board beforeBoard{};
    PieceColor beforeTurn = PieceColor::None;
    Square beforeEnPassant{};
    if (!frame.beforeFen.empty() &&
        ChesskitParseFenBoard(frame.beforeFen, beforeBoard, beforeTurn, beforeEnPassant))
    {
        materialBeforeBrilliant = ChesskitMaterialForMover(beforeBoard, frame.mover);
    }
    return materialBeforeBrilliant;
}

ChessApp::BrilliantPathwayPlan ChessApp::EvaluateBrilliantPathwayCandidate(
    const ExportFrame& frame,
    const BrilliantPathwayCandidate& candidate,
    int materialBeforeBrilliant) const
{
    BrilliantPathwayPlan plan;
    std::vector<std::string> valid = ValidateBrilliantPathwayMoves(frame, candidate.moves);
    if (valid.empty())
        return plan;

    Board board = frame.board;
    PieceColor turn = frame.turn;
    Square enPassant{};
    Board parsedBoard{};
    PieceColor parsedTurn = PieceColor::None;
    if (!frame.fen.empty() && ChesskitParseFenBoard(frame.fen, parsedBoard, parsedTurn, enPassant))
    {
        board = parsedBoard;
        turn = parsedTurn;
    }

    const int materialAfterBrilliant = ChesskitMaterialForMover(board, frame.mover);
    int previousNetGain = materialAfterBrilliant - materialBeforeBrilliant;
    int lastMaterialChangeIndex = -1;
    int mateEnd = -1;
    std::vector<int> netGains;
    netGains.reserve(valid.size());

    for (size_t i = 0; i < valid.size(); ++i)
    {
        ChesskitApplyUciMoveToBoard(board, valid[i], enPassant);
        turn = Opponent(turn);

        const int netGain = ChesskitMaterialForMover(board, frame.mover) - materialBeforeBrilliant;
        netGains.push_back(netGain);
        if (netGain != previousNetGain)
        {
            previousNetGain = netGain;
            lastMaterialChangeIndex = static_cast<int>(i);
        }

        const std::vector<std::string> replies = ChesskitLegalUciMovesFromBoard(board, turn, enPassant);
        if (replies.empty() && IsKingInCheck(board, turn))
        {
            mateEnd = static_cast<int>(i) + 1;
            break;
        }
    }

    plan.directTopEnginePv = candidate.directTopEnginePv;
    plan.sourceOrder = candidate.sourceOrder;

    if (mateEnd > 0)
    {
        plan.moves.assign(valid.begin(), valid.begin() + mateEnd);
        plan.outcome = BrilliantPathwayOutcome::Checkmate;
        plan.materialGainUnits = netGains.empty() ? 0 : netGains[static_cast<size_t>(mateEnd - 1)];
        plan.rankScore = 3000000000000LL - static_cast<long long>(plan.moves.size()) * 1000LL - candidate.sourceOrder;
        return plan;
    }

    // "Material fully won" means the continuation has resolved to a positive
    // material balance and the line includes the final material-changing ply.
    // Quiet PV moves after that conversion are intentionally omitted.
    const int finalNetGain = netGains.empty() ? 0 : netGains.back();
    if (finalNetGain > 0 && lastMaterialChangeIndex >= 0)
    {
        const int materialEnd = lastMaterialChangeIndex + 1;
        plan.moves.assign(valid.begin(), valid.begin() + materialEnd);
        plan.outcome = BrilliantPathwayOutcome::MaterialWin;
        plan.materialGainUnits = finalNetGain;
        plan.rankScore = 2000000000000LL +
            static_cast<long long>(finalNetGain) * 1000000LL -
            static_cast<long long>(plan.moves.size()) * 1000LL -
            candidate.sourceOrder;
        return plan;
    }

    // A non-material, non-mating Brilliant needs a direct top-engine PV
    // and a real advantage for the mover. Show four individual continuation
    // moves (four plies) and then return.
    constexpr size_t kPositionalContinuationPlies = 4;
    constexpr int kMinimumPositionalAdvantageCp = 50;
    const int moverEvalCp = frame.mover == PieceColor::White
        ? frame.evalWhiteCp
        : -frame.evalWhiteCp;
    const bool hasPositionalAdvantage =
        frame.hasEval && !frame.evalHasMate &&
        moverEvalCp >= kMinimumPositionalAdvantageCp;
    if (candidate.directTopEnginePv && hasPositionalAdvantage &&
        valid.size() >= kPositionalContinuationPlies)
    {
        plan.moves.assign(valid.begin(), valid.begin() + kPositionalContinuationPlies);
        plan.outcome = BrilliantPathwayOutcome::PositionalAdvantage;
        plan.rankScore = 1000000000000LL -
            static_cast<long long>(candidate.sourceOrder) * 1000LL;
        return plan;
    }

    return plan;
}

std::vector<ChessApp::BrilliantPathwayPlan> ChessApp::BuildBrilliantPathwayPlans(const ExportFrame& frame) const
{
    std::vector<BrilliantPathwayPlan> plans;
    if (frame.qualityKind != MoveQualityKind::Brilliant ||
        frame.historyIndex < 0 || frame.mover == PieceColor::None)
    {
        return plans;
    }

    const int materialBeforeBrilliant = BrilliantMaterialBeforeMove(frame);
    const std::vector<BrilliantPathwayCandidate> candidates = BrilliantPathwayCandidates(frame);
    for (const BrilliantPathwayCandidate& candidate : candidates)
    {
        BrilliantPathwayPlan plan = EvaluateBrilliantPathwayCandidate(
            frame, candidate, materialBeforeBrilliant);
        if (plan.moves.empty() || plan.outcome == BrilliantPathwayOutcome::None)
            continue;

        bool duplicate = false;
        for (BrilliantPathwayPlan& existing : plans)
        {
            if (existing.moves == plan.moves && existing.outcome == plan.outcome)
            {
                if (plan.rankScore > existing.rankScore)
                    existing = std::move(plan);
                duplicate = true;
                break;
            }
        }
        if (!duplicate)
            plans.push_back(std::move(plan));
    }

    std::sort(plans.begin(), plans.end(), [](const BrilliantPathwayPlan& a, const BrilliantPathwayPlan& b) {
        if (a.rankScore != b.rankScore)
            return a.rankScore > b.rankScore;
        if (a.moves.size() != b.moves.size())
            return a.moves.size() < b.moves.size();
        return a.sourceOrder < b.sourceOrder;
        });
    return plans;
}

bool ChessApp::MainLineCompletesBrilliantPathwayPlan(
    const std::vector<ExportFrame>& frames,
    size_t brilliantFrameIndex,
    const BrilliantPathwayPlan& plan)
{
    if (plan.moves.empty() || brilliantFrameIndex >= frames.size())
        return false;

    size_t cursor = brilliantFrameIndex + 1;
    for (const std::string& plannedMove : plan.moves)
    {
        while (cursor < frames.size() &&
            (frames[cursor].bestLine || frames[cursor].backFromBestLine))
        {
            ++cursor;
        }
        if (cursor >= frames.size())
            return false;

        const std::string mainLineMove = ExportLowerAscii(TrimAscii(frames[cursor].playedUci));
        if (mainLineMove != ExportLowerAscii(TrimAscii(plannedMove)))
            return false;
        ++cursor;
    }
    return true;
}

std::wstring ChessApp::BrilliantPathwayOutcomeText(const BrilliantPathwayPlan& plan)
{
    switch (plan.outcome)
    {
    case BrilliantPathwayOutcome::Checkmate:
        return L"checkmate";
    case BrilliantPathwayOutcome::MaterialWin:
        return L"wins material";
    case BrilliantPathwayOutcome::PositionalAdvantage:
        return L"a lasting advantage";
    default:
        return {};
    }
}

void ChessApp::AppendBestLineFrames(std::vector<ExportFrame>& destination, const ExportFrame& source, const BrilliantPathwayPlan& plan) const
{
    if (plan.moves.empty() || plan.outcome == BrilliantPathwayOutcome::None)
        return;

    Board board = source.board;
    PieceColor turn = source.turn;
    Square enPassant{};
    Board parsedBoard{};
    PieceColor parsedTurn = PieceColor::None;
    if (!source.fen.empty() && ChesskitParseFenBoard(source.fen, parsedBoard, parsedTurn, enPassant))
    {
        board = parsedBoard;
        turn = parsedTurn;
    }
    const std::vector<std::string> san = PvToSan(source.fen, plan.moves);
    const std::wstring outcome = BrilliantPathwayOutcomeText(plan);

    // The card with the engine lines shows the whole line and marks the move
    // that is on the board.
    AnalysisLinesView lines = source.lines;
    lines.title = L"Best line";
    lines.detail = outcome;
    lines.emptyText.clear();
    AnalysisLineView line;
    line.uciMoves = plan.moves;
    line.sanMoves = san;
    lines.lines = { line };

    const auto arrow = [&](ExportFrame& frame, size_t move) {
        frame.hasArrow = move < plan.moves.size();
        if (frame.hasArrow)
        {
            frame.arrowFrom = UciToSquare(plan.moves[move], 0);
            frame.arrowTo = UciToSquare(plan.moves[move], 2);
        }
    };
    const std::wstring count = std::to_wstring(plan.moves.size());

    ExportFrame preview = source;
    preview.bestLine = true;
    preview.qualityKind = MoveQualityKind::None;
    preview.engineTopMove = false;
    preview.playedUci.clear();
    preview.from = preview.to = {};
    preview.verdict.text = source.moveLabel + L" is brilliant. This is why:";
    preview.why = {};
    preview.lines = lines;
    preview.banner = L"Best line";
    arrow(preview, 0);
    destination.push_back(std::move(preview));

    for (size_t i = 0; i < plan.moves.size(); ++i)
    {
        ExportFrame frame = source;
        frame.boardBefore = board;
        frame.beforeFen = ChesskitBuildFenFromBoard(board, turn, enPassant, 0, 1);
        frame.mover = turn;
        ChesskitApplyUciMoveToBoard(board, plan.moves[i], enPassant);
        turn = Opponent(turn);
        frame.board = board;
        frame.turn = turn;
        frame.fen = ChesskitBuildFenFromBoard(board, turn, enPassant, 0, 1);
        frame.playedUci = plan.moves[i];
        frame.from = UciToSquare(plan.moves[i], 0);
        frame.to = UciToSquare(plan.moves[i], 2);
        DescribeExportPosition(frame);

        frame.bestLine = true;
        frame.bestLineFinal = i + 1 == plan.moves.size();
        frame.qualityKind = MoveQualityKind::None;
        frame.engineTopMove = false;
        frame.why = {};
        frame.lines = lines;
        frame.lineMove = static_cast<int>(i);
        frame.banner = L"Best line  \u2022  " + std::to_wstring(i + 1) + L" of " + count;
        arrow(frame, i + 1);
        frame.holdMultiplier = frame.bestLineFinal ? 2.0 : 1.0;

        const size_t ply = i + (lines.blackToMove ? 1 : 0);
        frame.moveLabel = std::to_wstring(lines.firstMoveNumber + static_cast<int>(ply / 2)) + (ply % 2 == 0 ? L". " : L"... ") +
            Utf8ToWide(i < san.size() ? san[i] : plan.moves[i]);
        frame.verdict = {};
        frame.verdict.visible = true;
        frame.verdict.text = frame.bestLineFinal ? frame.moveLabel + L"  \u2013  " + outcome : frame.moveLabel;
        destination.push_back(std::move(frame));
    }

    ExportFrame back = source;
    back.backFromBestLine = true;
    back.playedUci.clear();
    back.holdMultiplier = 0.55;
    destination.push_back(std::move(back));
}

ChessApp::BestLineStats ChessApp::InsertBestLines(std::vector<ExportFrame>& frames) const
{
    BestLineStats stats;
    std::vector<ExportFrame> all;
    all.reserve(frames.size() * 2u);
    for (size_t i = 0; i < frames.size(); ++i)
    {
        all.push_back(frames[i]);
        if (frames[i].qualityKind != MoveQualityKind::Brilliant)
            continue;
        ++stats.brilliantMoves;
        const std::vector<BrilliantPathwayPlan> plans = BuildBrilliantPathwayPlans(frames[i]);
        // No need for a detour when the game itself went on like that.
        if (plans.empty() || MainLineCompletesBrilliantPathwayPlan(frames, i, plans.front()))
            continue;
        AppendBestLineFrames(all, frames[i], plans.front());
        ++stats.shown;
    }
    frames.swap(all);
    return stats;
}
