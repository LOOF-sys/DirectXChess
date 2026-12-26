// Starting engine moves and applying engine replies.

#include "app/ChessApp.h"
#include "analysis/AccuracyModel.h"

bool ChessApp::LastMoveWasOpponentCaptureOfCurrentSide(Square* capturedSquare) const
{
    if (history_.empty())
        return false;

    const MoveRecord& last = history_.back();
    if (last.mover != Opponent(currentTurn_))
        return false;
    if (last.uci.size() < 4)
        return false;

    Board before{};
    PieceColor beforeTurn = PieceColor::White;
    Square ep{};
    if (!ChesskitParseFenBoard(last.beforeFen, before, beforeTurn, ep))
        return false;

    const Square from = UciToSquare(last.uci, 0);
    const Square to = UciToSquare(last.uci, 2);
    if (!from.valid() || !to.valid())
        return false;

    const Piece moving = before[from.row][from.col];
    if (moving.type == PieceType::None || moving.color != last.mover)
        return false;

    Piece captured = before[to.row][to.col];
    if (moving.type == PieceType::Pawn && to == ep && from.col != to.col && captured.type == PieceType::None)
        captured = before[from.row][to.col];

    if (captured.type == PieceType::None || captured.color != currentTurn_)
        return false;

    if (capturedSquare)
        *capturedSquare = to;
    return true;
}

bool ChessApp::UciMoveEndsOnSquare(const std::string& uci, Square square)
{
    if (uci.size() < 4 || !square.valid())
        return false;
    const Square to = UciToSquare(uci, 2);
    return to.valid() && to == square;
}

bool ChessApp::UciMoveIsPromotion(const std::string& uci)
{
    if (uci.size() < 5)
        return false;

    const char promo = static_cast<char>(std::tolower(static_cast<unsigned char>(uci[4])));
    return promo == 'q' || promo == 'r' || promo == 'b' || promo == 'n';
}

bool ChessApp::PvContainsPromotionWithinPlies(const std::string& pv, int maxPlies)
{
    if (maxPlies <= 0)
        return false;

    std::istringstream stream(pv);
    std::string move;
    int plies = 0;
    while (plies < maxPlies && stream >> move)
    {
        ++plies;
        if (UciMoveIsPromotion(move))
            return true;
    }

    return false;
}

bool ChessApp::InstantProbeMainLineHasMate(const StockfishSearchResult& probe)
{
    if (probe.hasMate)
        return true;
    return !probe.lines.empty() && probe.lines.front().hasMate;
}

bool ChessApp::InstantProbeMainLineHasPromotion(const StockfishSearchResult& probe)
{
    std::string first = probe.bestMove;
    if (!probe.lines.empty())
    {
        const std::string pvFirst = FirstMoveFromPv(probe.lines.front().pv);
        if (!pvFirst.empty())
            first = pvFirst;
    }

    return UciMoveIsPromotion(first) ||
        (!probe.lines.empty() && PvContainsPromotionWithinPlies(probe.lines.front().pv, 8));
}

void ChessApp::MaybeStartEngineMove()
{
    if (maybeStartEngineMoveActive_)
    {
        ScheduleMaybeStartEngineMove();
        return;
    }

    struct StartGuard
    {
        bool& flag;
        explicit StartGuard(bool& f) : flag(f) { flag = true; }
        ~StartGuard() { flag = false; }
    } guard(maybeStartEngineMoveActive_);

    if (appMode_ == AppMode::AnalyzePosition || appMode_ == AppMode::NoOperation ||
        appMode_ == AppMode::CustomPlay || appMode_ == AppMode::Puzzles || enginesPaused_)
        return;

    TryApplyPendingFullEngineRestart();
    if (fullEngineRestartPending_)
        return;
    TryApplyPendingPlayEngineRestart();
    if (playEngineRestartPending_)
        return;

    // Never let two detached playing-engine workers own/wait on the same UCI
    // wrapper. This is the central fix for bestmove replies being discarded
    // after a Threads or mode change.
    if (playEngineJobCount_.load(std::memory_order_acquire) > 0)
    {
        engineThinking_ = true;
        return;
    }

    // Recover from an old token/mode path that left the UI busy flag set after
    // the actual worker had already exited. The job counter is authoritative.
    if (engineThinking_)
    {
        AddDebugLogLine("!! cleared orphaned play-engine busy flag before starting a new search");
        engineThinking_ = false;
    }

    UpdateGameClockFromTick();
    if (gameOver_)
        return;
    if (IsGameClockExpired())
    {
        engineStatusText_ = currentTurn_ == PieceColor::White
            ? L"White ran out of time."
            : L"Black ran out of time.";
        UpdateGameStatus();
        RequestRepaint();
        return;
    }

    int slot = 1;
    if (appMode_ == AppMode::PlayStockfish)
    {
        if (currentTurn_ != engineColor_)
            return;
        slot = 1;
    }
    else if (appMode_ == AppMode::RemotePlay)
    {
        if (!IsRemotePlayAsEngineEnabled() || currentTurn_ != playerColor_)
            return;
        if (remoteLastClickFailureBlocked_)
        {
            engineStatusText_ = L"Remote Play: last browser click failed; waiting for a new website move or Remote Play restart.";
            UpdateGameStatus();
            RequestRepaint();
            return;
        }
        if (!IsRemoteExtensionReady())
        {
            engineStatusText_ = L"Remote Play: engine is waiting for extension init and /poll connection.";
            UpdateGameStatus();
            RequestRepaint();
            return;
        }
        if (HasRemoteMoveInFlight())
        {
            if (IsRemoteMoveInFlightStale())
            {
                ClearRemoteMoveInFlight();
                engineStatusText_ = L"Remote Play: stale pending move cleared before engine move.";
            }
            else
            {
                engineStatusText_ = L"Remote Play: engine is waiting for extension to apply previous move.";
                UpdateGameStatus();
                RequestRepaint();
                return;
            }
        }

        // Remote Play "Play as Engine" always uses the selected primary engine.
        slot = 1;
    }
    else if (appMode_ == AppMode::EngineVsEngine)
    {
        slot = EngineSlotForSide(currentTurn_);
    }

    if (!EngineSlotSupportsBoardVariant(slot, boardVariant_))
    {
        if (IsCheckersVariant(boardVariant_))
        {
            if (!forceJumpEnabled_)
                engineStatusText_ = L"Optional-capture play requires a 4checkers engine that advertises option name ForceJump type check.";
            else if (majorityEnabled_)
                engineStatusText_ = L"Majority play requires a 4checkers engine that advertises option name Majority type check.";
            else
                engineStatusText_ = boardVariant_ == BoardVariant::ComplexCheckers
                ? L"Complex Checkers requires a selected 4checkers engine; the full-rank starting position is sent through 64-square PDN-FEN."
                : L"Checkers play requires a selected engine whose display name contains 4checkers.";
        }
        else
        {
            engineStatusText_ = L"A 4checkers engine cannot play or evaluate a chess/fog board.";
        }
        UpdateGameStatus();
        RequestRepaint();
        return;
    }

    StockfishEngine* searchEngine = slot == 2 ? &secondaryEngine_ : &engine_;
    const bool ready = slot == 2 ? secondaryEngineReady_ : engineReady_;
    if (!ready || !searchEngine->IsRunning())
    {
        engineStatusText_ = slot == 2 ? L"Secondary engine is not ready." : L"Primary engine is not ready.";
        UpdateGameStatus();
        RequestRepaint();
        return;
    }

    const BoardVariant variantAtStart = boardVariant_;
    const PieceColor turnAtStart = currentTurn_;
    const std::string fen = PositionForPlayingEngine();
    EngineSettings settings = slot == 2 ? ReadSecondaryEngineSettings() : ReadPrimaryEngineSettings();
    if (variantAtStart != BoardVariant::Standard)
    {
        // Human-move heuristics inspect normal chess geometry and must not
        // reinterpret fog-masked or PDN-FEN positions. The selected engine's
        // native best move / MultiPV output remains fully supported.
        settings.humanMove = false;
        settings.humanTime = false;
        settings.instantReply = false;
    }
    EngineSettings instantProbeSettings = ReadSecondaryEngineSettings();
    instantProbeSettings.maximumStrength = true;
    instantProbeSettings.depth = 8;
    instantProbeSettings.clockEnabled = false;
    instantProbeSettings.humanClockEnabled = false;
    instantProbeSettings.humanMove = false;
    instantProbeSettings.humanTime = false;
    instantProbeSettings.instantReply = false;
    instantProbeSettings.randomizeLines = false;
    instantProbeSettings.randomizeLineCount = 1;

    Board instantReplyBoard{};
    PieceColor instantReplyTurn = PieceColor::None;
    Square instantReplyEp{};
    const bool instantReplyBoardParsed = variantAtStart == BoardVariant::Standard &&
        ChesskitParseFenBoard(fen, instantReplyBoard, instantReplyTurn, instantReplyEp);
    const bool instantReplyPositionInCheck = instantReplyBoardParsed && IsKingInCheck(instantReplyBoard, instantReplyTurn);

    Square instantReplyTarget{};
    const bool instantRecaptureEnabled = settings.instantReply && settings.instantReplyConditions[kInstantReplyConditionRecapture];
    const bool instantMateEnabled = settings.instantReply && settings.instantReplyConditions[kInstantReplyConditionMate];
    const bool instantPromotionEnabled = settings.instantReply && settings.instantReplyConditions[kInstantReplyConditionPromotion];
    const bool instantReplyRecaptureCandidate = instantRecaptureEnabled && LastMoveWasOpponentCaptureOfCurrentSide(&instantReplyTarget);
    const bool instantProbeHasEnabledCheck = instantRecaptureEnabled || instantMateEnabled || instantPromotionEnabled;
    const bool instantProbeAvailable = variantAtStart == BoardVariant::Standard && settings.instantReply &&
        instantProbeHasEnabledCheck && secondaryEngineReady_ && secondaryEngine_.IsRunning() &&
        EngineSlotSupportsBoardVariant(2, variantAtStart);
    const unsigned int token = ++engineSearchToken_;

    engineThinking_ = true;
    UpdateGameStatus();
    RequestRepaint();

    int moveMultiPv = 1;
    std::string multiPvReason = "normal play";
    if (appMode_ == AppMode::RemotePlay && RemoteShouldEvaluate())
    {
        moveMultiPv = std::max(moveMultiPv, AnalysisLineCount());
        multiPvReason = "remote evaluation";
    }
    if (settings.randomizeLines && settings.randomizeLineCount > 1)
    {
        moveMultiPv = std::max(moveMultiPv, ClampInt(settings.randomizeLineCount, 1, 256));
        multiPvReason = "randomize lines";
    }
    else if (slot == 1 && (settings.humanMove || settings.humanTime))
    {
        moveMultiPv = std::max(moveMultiPv, HumanMultiPvForElo(settings.humanElo));
        multiPvReason = settings.humanMove ? "human move" : "human time";
    }
    moveMultiPv = ClampInt(moveMultiPv, 1, 256);

    AddDebugLogLine("!! play search start token=" + std::to_string(token) +
        " slot=" + std::to_string(slot) +
        " variant=" + std::to_string(static_cast<int>(variantAtStart)) +
        " turn=" + std::string(turnAtStart == PieceColor::White ? "white" : "black") +
        " threads=" + std::to_string(settings.threads) +
        " forceJump=" + (settings.forceJump ? std::string("true") : std::string("false")) +
        " majority=" + (settings.majority ? std::string("true") : std::string("false")) +
        " timePercent=" + std::to_string(settings.timePercent) +
        " winc=" + std::to_string(settings.whiteIncrementMs) +
        " binc=" + std::to_string(settings.blackIncrementMs) +
        " multipv=" + std::to_string(moveMultiPv) +
        " multipvReason=" + multiPvReason +
        " position=" + fen);

    playEngineJobCount_.fetch_add(1, std::memory_order_acq_rel);
    try
    {
        std::thread([this, fen, settings, instantProbeSettings, token, searchEngine, slot, moveMultiPv, instantProbeAvailable, instantReplyRecaptureCandidate, instantReplyTarget, instantReplyBoard, instantReplyTurn, instantReplyPositionInCheck, variantAtStart, turnAtStart]() {
            try
            {
                StockfishSearchResult search;
                bool instantReplyUsed = false;
                bool instantProbeSkipHumanTime = false;
                std::string instantProbeSkipReason;
                DWORD instantProbeElapsedMs = 0;
                if (instantProbeAvailable)
                {
                    const int quickTimeoutMs = instantProbeSettings.timeoutMs <= 0 ? 0 : std::max(1000, instantProbeSettings.timeoutMs);
                    StockfishSearchResult quick = secondaryEngine_.GetBestMove(
                        fen,
                        true,
                        instantProbeSettings.elo,
                        8,
                        1,
                        quickTimeoutMs,
                        instantProbeSettings.threads,
                        false,
                        0,
                        0,
                        0,
                        0,
                        instantProbeSettings.eloOptionName,
                        instantProbeSettings.sendForceJumpOption,
                        instantProbeSettings.forceJump,
                        instantProbeSettings.sendMajorityOption,
                        instantProbeSettings.majority);
                    instantProbeElapsedMs = quick.elapsedMs;

                    if (!quick.engineError && !quick.timedOut && !quick.abandoned)
                    {
                        const bool instantRecaptureLandsOnTarget =
                            instantReplyRecaptureCandidate && UciMoveEndsOnSquare(quick.bestMove, instantReplyTarget);
                        const bool instantRecaptureGivesCheck =
                            instantRecaptureLandsOnTarget &&
                            settings.instantReplyConditions[kInstantReplyConditionBlockGivesCheck] &&
                            HumanMoveGivesCheckCheap(instantReplyBoard, instantReplyTurn, quick.bestMove);
                        const bool instantRecaptureBlockedByCheck =
                            instantRecaptureLandsOnTarget &&
                            ((settings.instantReplyConditions[kInstantReplyConditionBlockInCheck] && instantReplyPositionInCheck) || instantRecaptureGivesCheck);

                        if (instantRecaptureLandsOnTarget && !instantRecaptureBlockedByCheck)
                        {
                            search = quick;
                            search.instantReply = true;
                            search.humanDelayMs = 0;
                            search.humanDelayTargetMs = 0;
                            search.humanDelayBucket = "A instant secondary depth 8 recapture";
                            instantReplyUsed = true;
                        }
                        else if (settings.instantReplyConditions[kInstantReplyConditionMate] && InstantProbeMainLineHasMate(quick))
                        {
                            instantProbeSkipHumanTime = true;
                            instantProbeSkipReason = "HT skipped instant secondary depth 8 mate";
                        }
                        else if (settings.instantReplyConditions[kInstantReplyConditionPromotion] && InstantProbeMainLineHasPromotion(quick))
                        {
                            instantProbeSkipHumanTime = true;
                            instantProbeSkipReason = "HT skipped instant secondary depth 8 promotion";
                        }
                    }
                }
                if (!instantReplyUsed)
                    search = SearchBestMoveWithPolicy(searchEngine, fen, settings, moveMultiPv);

                if (!instantReplyUsed && instantProbeSkipHumanTime)
                {
                    search.instantReply = true;
                    search.humanDelayMs = 0;
                    search.humanDelayTargetMs = 0;
                    search.humanDelayBucket = instantProbeSkipReason;
                }

                if (search.humanDelayMs > 0)
                {
                    const int targetDelayMs = search.humanDelayMs;
                    const unsigned long long combinedElapsedMs =
                        static_cast<unsigned long long>(search.elapsedMs) + static_cast<unsigned long long>(instantProbeElapsedMs);
                    const int elapsedMs = combinedElapsedMs > 2147483647ULL ? 2147483647 : static_cast<int>(combinedElapsedMs);
                    const int waitMs = std::max(0, targetDelayMs - elapsedMs);
                    search.humanDelayTargetMs = targetDelayMs;
                    search.humanDelayMs = waitMs;
                    if (waitMs > 0 && !closing_.load())
                        Sleep(static_cast<DWORD>(waitMs));
                }

                int extraMoveDelayMs = 0;
                if (settings.moveDelayMs >= 500 &&
                    !search.bestMove.empty() &&
                    !search.engineError &&
                    !search.timedOut &&
                    !search.abandoned)
                {
                    const int low = std::max(0, settings.moveDelayMs - 500);
                    const int high = settings.moveDelayMs + 500;
                    std::mt19937 delayRng(HumanRandomSeed() ^ 0x6D764465u);
                    std::uniform_int_distribution<int> delayDist(low, high);
                    extraMoveDelayMs = delayDist(delayRng);
                    if (extraMoveDelayMs > 0 && !closing_.load())
                        Sleep(static_cast<DWORD>(extraMoveDelayMs));
                }

                if (!instantReplyUsed && instantProbeElapsedMs > 0)
                {
                    const unsigned long long shownElapsed =
                        static_cast<unsigned long long>(search.elapsedMs) + static_cast<unsigned long long>(instantProbeElapsedMs);
                    search.elapsedMs = shownElapsed > 0xFFFFFFFFULL ? 0xFFFFFFFFu : static_cast<DWORD>(shownElapsed);
                }

                EngineReply* reply = new EngineReply{};
                reply->uciMove = search.bestMove;
                reply->token = token;
                reply->engineSlot = slot;
                reply->reachedDepth = search.reachedDepth;
                reply->requestedDepth = search.requestedDepth;
                reply->requestedElo = search.requestedElo;
                reply->hasScore = search.hasScore;
                reply->whiteScoreCp = search.whiteScoreCp;
                reply->hasMate = search.hasMate;
                reply->whiteMate = search.whiteMate;
                reply->pv = search.pv;
                reply->lines = search.lines;
                reply->nodes = search.nodes;
                reply->nps = search.nps;
                reply->elapsedMs = search.elapsedMs;
                reply->maximumStrength = search.maximumStrength;
                reply->engineError = search.engineError;
                reply->engineRecovered = search.recoveredAfterError;
                reply->timedOut = search.timedOut;
                reply->abandoned = search.abandoned;
                reply->retryAttempts = search.retryAttempts;
                reply->engineErrorText = Utf8ToWide(search.errorLine);
                reply->humanMoveSelected = search.humanMoveSelected;
                reply->humanTargetElo = search.humanTargetElo;
                reply->humanMultiPv = search.humanMultiPv;
                reply->humanDelayMs = search.humanDelayMs;
                reply->humanDelayTargetMs = search.humanDelayTargetMs;
                reply->extraMoveDelayMs = extraMoveDelayMs;
                reply->instantReply = search.instantReply;
                reply->humanDelayBucket = search.humanDelayBucket;
                reply->randomizeMoveSelected = search.randomizeMoveSelected;
                reply->randomizeChosenLine = search.randomizeChosenLine;
                reply->engineRawBestMove = search.engineRawBestMove;
                reply->searchedPosition = fen;
                reply->searchedTurn = turnAtStart;
                reply->searchedVariant = static_cast<int>(variantAtStart);

                const int remainingJobs = playEngineJobCount_.fetch_sub(1, std::memory_order_acq_rel) - 1;

                if (!closing_.load())
                {
                    // Post the result before the idle notification. Messages posted by
                    // one worker are processed in order, so a valid bestmove is applied
                    // before any queued restart/continuation examines the idle state.
                    if (!PostMessageW(hwnd_, WM_STOCKFISH_MOVE, 0, reinterpret_cast<LPARAM>(reply)))
                    {
                        AddDebugLogLine("!! failed to post play-engine result to the UI thread");
                        delete reply;
                    }
                    if (remainingJobs <= 0)
                        PostMessageW(hwnd_, WM_PLAY_ENGINE_IDLE, 0, 0);
                }
                else
                {
                    delete reply;
                }
            }
            catch (...)
            {
                const int remainingJobs =
                    playEngineJobCount_.fetch_sub(1, std::memory_order_acq_rel) - 1;
                AddDebugLogLine("!! play-engine worker terminated with an unexpected exception");
                if (!closing_.load() && remainingJobs <= 0)
                    PostMessageW(hwnd_, WM_PLAY_ENGINE_IDLE, 0, 0);
            }
            }).detach();
    }
    catch (...)
    {
        playEngineJobCount_.fetch_sub(1, std::memory_order_acq_rel);
        engineThinking_ = false;
        engineStatusText_ = L"Failed to start the play-engine worker thread.";
        AddDebugLogLine("!! failed to create play-engine worker thread");
        ScheduleMaybeStartEngineMove();
    }
}

void ChessApp::MarkEngineMoveQualityFast(int historyIndex, const EngineReply* reply)
{
    if (!reply || historyIndex < 0 || historyIndex >= static_cast<int>(history_.size()))
        return;

    // What the engine thinks of a move it made in the fog is none of the player's business.
    if (FogHidesPieces())
        return;

    MoveRecord& record = history_[static_cast<size_t>(historyIndex)];
    if (!record.to.valid())
    {
        Square parsedFrom{};
        TryVariantMoveEndpoints(record.uci, record.boardVariant, parsedFrom, record.to);
    }
    record.analysisEngineName = SelectedEngineDisplayName(reply->engineSlot);

    if (reply->hasScore)
    {
        record.hasEval = true;
        record.evalWhiteCp = reply->whiteScoreCp;
        record.evalHasMate = reply->hasMate;
        record.evalWhiteMate = reply->whiteMate;
        record.evalDepth = std::max(record.evalDepth, reply->reachedDepth);
        record.evalText = FormatSearchEvalText(reply->hasScore, reply->hasMate, reply->whiteMate, reply->whiteScoreCp);
    }

    record.hasTopLines = false;
    record.topLineTexts.clear();
    record.topLinePvs.clear();
    record.bestMoveUci.clear();
    record.hasSuggestedArrow = false;
    record.suggestedArrowDepth = 0;
    record.suggestedArrowFrom = {};
    record.suggestedArrowTo = {};
    record.brilliantWhyText.clear();
    record.blunderWhyText.clear();
    record.blunderLinePv.clear();

    for (const StockfishSearchLine& line : reply->lines)
    {
        if (line.pv.empty())
            continue;

        record.topLineTexts.push_back(FormatAnalysisLineText(line));
        record.topLinePvs.push_back(line.pv);
        if (record.topLineTexts.size() >= 3)
            break;
    }

    if (!record.topLineTexts.empty())
    {
        record.hasTopLines = true;
        record.topLinesDepth = std::max(record.topLinesDepth, reply->reachedDepth);
    }

    const std::string topMove = !reply->lines.empty() ? FirstMoveFromPv(reply->lines[0].pv) : reply->uciMove;
    if (!topMove.empty())
        record.bestMoveUci = topMove;

    if (!topMove.empty() && !VariantMoveTextEqual(topMove, record.uci, record.boardVariant))
    {
        record.hasSuggestedArrow = TryVariantMoveEndpoints(
            topMove, record.boardVariant, record.suggestedArrowFrom, record.suggestedArrowTo);
        record.suggestedArrowDepth = record.hasSuggestedArrow
            ? std::max(record.suggestedArrowDepth, reply->reachedDepth)
            : 0;
    }

    // The search that chose the move also says how it compares with the best
    // line. With Analyze on, GradeOutstandingMoves() replaces this verdict.
    MoveQualityResult quality{};
    const auto played = std::find_if(reply->lines.begin(), reply->lines.end(), [&record](const StockfishSearchLine& line) {
        return !line.pv.empty() && VariantMoveTextEqual(FirstMoveFromPv(line.pv), record.uci, record.boardVariant);
        });
    if (played != reply->lines.end())
    {
        const StockfishSearchLine& best = reply->lines.front();
        const bool white = record.mover == PieceColor::White;
        const double win = ChesskitLineWinPercentage(best.hasMate, best.whiteMate, best.whiteScoreCp) -
            ChesskitLineWinPercentage(played->hasMate, played->whiteMate, played->whiteScoreCp);
        const int cp = ScoreForComparison(best.hasMate, best.whiteMate, best.whiteScoreCp) -
            ScoreForComparison(played->hasMate, played->whiteMate, played->whiteScoreCp);
        quality.engineTopMove = played == reply->lines.begin();
        quality.winPercentageLoss = std::max(0.0, white ? win : -win);
        quality.lossCp = std::max(0, white ? cp : -cp);
        quality.accuracyLoss = accuracy::Loss(
            MoverScore(best.hasMate, best.whiteMate, best.whiteScoreCp, record.mover),
            MoverScore(played->hasMate, played->whiteMate, played->whiteScoreCp, record.mover));
        quality.kind = quality.engineTopMove ? MoveQualityKind::Best : ChesskitBasicClassification(-quality.winPercentageLoss);
    }
    else if (reply->maximumStrength)
    {
        quality.engineTopMove = true;
        quality.kind = MoveQualityKind::Best;
    }
    // Else a weakened engine left its own lines and there is nothing to compare
    // the move with, so it gets no verdict.

    if (record.boardVariant == BoardVariant::Standard && IsMoveByBookIndex(historyIndex))
        quality.kind = MoveQualityKind::ByTheBook;
    ApplyQuality(record, quality);
    // An engine always agrees with itself, so this says nothing about accuracy.
    record.hasAccuracyLoss = false;

    if (quality.kind == MoveQualityKind::Blunder)
    {
        const auto convert = [](const StockfishSearchLine& line) {
            StockfishAnalysisResult result{};
            result.ok = true;
            result.bestMove = FirstMoveFromPv(line.pv);
            result.reachedDepth = line.reachedDepth;
            result.whiteScoreCp = line.whiteScoreCp;
            result.hasMate = line.hasMate;
            result.whiteMate = line.whiteMate;
            StockfishAnalysisLine converted{};
            converted.multipv = line.multipv;
            converted.reachedDepth = line.reachedDepth;
            converted.whiteScoreCp = line.whiteScoreCp;
            converted.hasMate = line.hasMate;
            converted.whiteMate = line.whiteMate;
            converted.pv = line.pv;
            result.lines.push_back(converted);
            return result;
            };
        BuildBlunderExplanation(record.boardVariant, record.beforeFen, record.afterFen,
            record.uci, record.mover, convert(reply->lines.front()), convert(*played),
            record.materialBefore, record.materialAfter, quality,
            record.blunderWhyText, record.blunderLinePv);
    }

    UpdateReviewSummary();
}

void ChessApp::OnStockfishMove(const EngineReply* reply)
{
    if (!reply)
        return;

    if (reply->token != engineSearchToken_)
    {
        AddDebugLogLine("!! discarded stale play-engine bestmove token " +
            std::to_string(reply->token) + " (current " +
            std::to_string(engineSearchToken_.load(std::memory_order_relaxed)) + ")");

        // A stale bestmove is also the completion notification for a worker
        // stopped by Threads, Force Jump, board variant, or mode changes.
        if (playEngineJobCount_.load(std::memory_order_acquire) == 0)
        {
            if (playEngineRestartPending_)
                TryApplyPendingPlayEngineRestart();
            else if (engineThinking_)
            {
                engineThinking_ = false;
                ScheduleMaybeStartEngineMove();
            }
        }
        return;
    }

    const std::string currentSearchedPosition =
        PositionForPlayingEngine();
    if (reply->searchedVariant != static_cast<int>(boardVariant_) ||
        reply->searchedTurn != currentTurn_ ||
        reply->searchedPosition != currentSearchedPosition)
    {
        AddDebugLogLine("!! discarded play-engine bestmove for a changed position: move=" +
            reply->uciMove +
            " searched=" + reply->searchedPosition +
            " current=" + currentSearchedPosition);
        engineThinking_ = false;
        ScheduleMaybeStartEngineMove();
        UpdateGameStatus();
        RequestRepaint();
        return;
    }

    engineThinking_ = false;
    if (appMode_ != AppMode::PlayStockfish && appMode_ != AppMode::EngineVsEngine && appMode_ != AppMode::RemotePlay)
        return;

    if (appMode_ == AppMode::PlayStockfish)
    {
        if (gameOver_ || currentTurn_ != engineColor_ || reply->engineSlot != 1)
        {
            UpdateGameStatus();
            RequestRepaint();
            return;
        }
    }
    else if (appMode_ == AppMode::EngineVsEngine)
    {
        const int expectedSlot = EngineSlotForSide(currentTurn_);
        if (gameOver_ || reply->engineSlot != expectedSlot)
        {
            UpdateGameStatus();
            RequestRepaint();
            return;
        }
    }
    else if (appMode_ == AppMode::RemotePlay)
    {
        if (gameOver_ || currentTurn_ != playerColor_ || reply->engineSlot != 1 || !IsRemotePlayAsEngineEnabled())
        {
            UpdateGameStatus();
            RequestRepaint();
            return;
        }
    }

    if (reply->timedOut)
    {
        // Keep the board and let the user decide how to go on.
        SetEnginesPaused(true);
        engineStatusText_ = L"The engine ran out of its move time limit. Raise the limit on the Engines page and press Resume.";
        return;
    }

    if (reply->engineError)
    {
        if (!reply->engineRecovered)
        {
            if (reply->engineSlot == 2)
                secondaryEngineReady_ = false;
            else
                engineReady_ = false;
        }

        std::wstring message = reply->engineSlot == 2 ? L"Secondary Stockfish error detected: " : L"Primary Stockfish error detected: ";
        message += reply->engineErrorText.empty() ? L"(no details)" : reply->engineErrorText;
        message += L" | Stockfish rejected this position/command.";
        message += L" Engine process will be restarted and the board will be kept unchanged.";

        RestartEnginesAfterEngineProblemKeepingBoard(message);
        return;
    }

    if (appMode_ == AppMode::RemotePlay && IsRemotePlayAsEngineEnabled() && RemoteShouldEvaluate())
        ApplyRemoteEngineMoveSearchToCurrentAnalysis(reply);

    if (IsCheckersVariant(boardVariant_))
    {
        // A conforming engine reports bestmove (none) at a terminal position.
        // The wrapper converts that payload to an empty string. Accept legacy
        // bestmove 0000 as well, then let the client adjudicate the exact result
        // (including Majority and disconnected square-colour draws).
        if (reply->uciMove.empty() || reply->uciMove == "0000")
        {
            UpdateGameStatus();
            if (gameOver_)
            {
                AddDebugLogLine("[Client] accepted terminal 4checkers bestmove from slot " +
                    std::to_string(reply->engineSlot) +
                    " position=" + BuildFen() +
                    " forceJump=" + (forceJumpEnabled_ ? std::string("true") : std::string("false")) +
                    " majority=" + (majorityEnabled_ ? std::string("true") : std::string("false")));
                RequestRepaint();
                return;
            }

            engineStatusText_ = L"4checkers engine returned no move in a non-terminal position.";
            AddDebugLogLine("!! rejected empty 4checkers bestmove from slot " +
                std::to_string(reply->engineSlot) +
                " position=" + BuildFen());
            RequestRepaint();
            return;
        }

        std::vector<Square> path;
        bool capture = false;
        if (!TryParseCheckersPathToken(Utf8ToWide(reply->uciMove), path, capture))
        {
            engineStatusText_ = L"4checkers engine returned an invalid PDN move: " +
                Utf8ToWide(reply->uciMove);
            AddDebugLogLine("!! rejected invalid 4checkers bestmove from slot " +
                std::to_string(reply->engineSlot) + ": " + reply->uciMove);
            UpdateGameStatus();
            RequestRepaint();
            return;
        }

        const CheckersMove* legal = FindLegalCheckersMoveByPath(path);
        if (!legal)
        {
            engineStatusText_ = L"4checkers engine move is not legal in the current PDN position: " +
                Utf8ToWide(reply->uciMove);
            std::ostringstream legalList;
            const std::vector<CheckersMove> legalMoves =
                GenerateAllCheckersMoves(currentTurn_, board_);
            for (size_t i = 0; i < legalMoves.size(); ++i)
            {
                if (i > 0)
                    legalList << ',';
                legalList << CheckersMoveToPdn(legalMoves[i]);
            }
            AddDebugLogLine("!! rejected illegal 4checkers bestmove from slot " +
                std::to_string(reply->engineSlot) + ": " + reply->uciMove +
                " position " + BuildFen() +
                " forceJump=" + (forceJumpEnabled_ ? std::string("true") : std::string("false")) +
                " majority=" + (majorityEnabled_ ? std::string("true") : std::string("false")) +
                " legal=[" + legalList.str() + "]");
            UpdateGameStatus();
            RequestRepaint();
            return;
        }

        const CheckersMove chosen = *legal;
        const std::string appliedBeforePosition = BuildFen();
        MakeCheckersMove(chosen);
        const std::string appliedAfterPosition = BuildFen();
        AddDebugLogLine("[Client] applied 4checkers bestmove slot " +
            std::to_string(reply->engineSlot) + ": " + reply->uciMove +
            " | before " + appliedBeforePosition +
            " | after " + appliedAfterPosition);
        const int historyIndex = static_cast<int>(history_.size()) - 1;
        MarkEngineMoveQualityFast(historyIndex, reply);
        ClearSelection();

        engineStatusText_ = reply->engineSlot == 2
            ? L"Secondary 4checkers engine played "
            : L"Primary 4checkers engine played ";
        engineStatusText_ += Utf8ToWide(reply->uciMove);
        if (reply->reachedDepth > 0)
        {
            engineStatusText_ += L" | depth ";
            engineStatusText_ += std::to_wstring(reply->reachedDepth);
        }

        // Adjudicate the resulting board before starting another analysis or
        // playing search. This is essential when the move creates a disconnected
        // square-colour dead position: under Majority it may immediately be a
        // win for the material leader rather than a neutral draw.
        UpdateGameStatus();
        RequestRepaint();
        if (!gameOver_)
            ScheduleMaybeStartEngineMove();
        return;
    }

    Move move;
    if (!reply->uciMove.empty() && FindLegalMoveFromUci(reply->uciMove, move))
    {
        const std::string remoteBeforeFen = appMode_ == AppMode::RemotePlay ? BuildFen() : std::string();
        if (appMode_ == AppMode::RemotePlay)
        {
            if (!IsRemoteExtensionReady() || !BeginRemoteLocalMove(reply->uciMove, remoteBeforeFen))
            {
                engineStatusText_ = L"Remote Play: eval updated, but engine move is held because extension is not ready or previous move is still in flight.";
                UpdateGameStatus();
                RequestRepaint();
                return;
            }
        }

        if (appMode_ == AppMode::RemotePlay && IsRemotePlayAsEngineEnabled())
        {
            // Do not MakeMove() locally in Remote Play. Queue the UCI move and
            // wait for the extension to confirm the browser actually applied it.
            // This prevents local currentTurn_ from desyncing or the piece
            // visually bouncing back inside the DirectX client.
            ClearSelection();
            engineStatusText_ = L"Remote Play engine move sent to extension; waiting for browser confirmation.";
            UpdateGameStatus();
            RequestRepaint();
            return;
        }

        const bool wasCapture = move.enPassant || board_[move.to.row][move.to.col].type != PieceType::None;
        fogEngineSeesAll_ = false;
        MakeMove(move);
        if (appMode_ == AppMode::RemotePlay)
            MarkRemoteLocalMoveAppliedLocally(BuildFen());
        PlayMoveSound(wasCapture);
        const int historyIndex = static_cast<int>(history_.size()) - 1;

        // Reuse the search that selected the engine move. No extra before/after
        // grading search is launched for engine moves.
        MarkEngineMoveQualityFast(historyIndex, reply);

        ClearSelection();

        // "Stockfish 18 played 1... e5  •  depth 14  •  0.3 s"
        const std::wstring separator = L"  \u2022  ";
        engineStatusText_ = SelectedEngineDisplayName(reply->engineSlot) + (FogHidesPieces() ? std::wstring(L" has moved") : L" played " + MoveLabel(history_.back()));
        if (reply->instantReply)
            engineStatusText_ += separator + L"instant recapture";
        else if (reply->humanMoveSelected)
            engineStatusText_ += separator + L"human-like, Elo " + std::to_wstring(reply->humanTargetElo);
        else if (!reply->maximumStrength)
            engineStatusText_ += separator + L"Elo " + std::to_wstring(reply->requestedElo);
        else if (reply->reachedDepth > 0)
            engineStatusText_ += separator + L"depth " + std::to_wstring(reply->reachedDepth);
        if (reply->randomizeMoveSelected)
            engineStatusText_ += separator + L"choice " + std::to_wstring(reply->randomizeChosenLine);
        wchar_t seconds[32]{};
        swprintf_s(seconds, L"%.1f s", (reply->elapsedMs + std::max(0, reply->humanDelayMs) + std::max(0, reply->extraMoveDelayMs)) / 1000.0);
        engineStatusText_ += separator + seconds;

        AddDebugLogLine("[Client] engine slot " + std::to_string(reply->engineSlot) + " played " + reply->uciMove +
            ": requested depth " + std::to_string(reply->requestedDepth) + ", reached depth " + std::to_string(reply->reachedDepth) +
            ", " + std::to_string(reply->elapsedMs) + " ms, nodes " + std::to_string(reply->nodes) +
            (reply->humanMoveSelected ? ", engine's own choice " + reply->engineRawBestMove : std::string()) +
            (reply->humanDelayBucket.empty() ? std::string() : ", " + reply->humanDelayBucket + " target " + std::to_string(reply->humanDelayTargetMs) + " ms") +
            ", waited " + std::to_string(reply->humanDelayMs + reply->extraMoveDelayMs) + " ms");
    }
    else
    {
        if (FogHidesPieces() && !fogEngineSeesAll_)
        {
            // It ran into something it could not see.
            fogEngineSeesAll_ = true;
            ScheduleMaybeStartEngineMove();
            return;
        }
        engineStatusText_ = SelectedEngineDisplayName(reply->engineSlot) + L" did not return a legal move. The board stays as it is.";
        UpdateGameStatus();
        RequestRepaint();
        return;
    }

    if (appMode_ == AppMode::PlayStockfish && TryApplyPendingPremove())
        return;

    UpdateGameStatus();
    RefreshAnalysis();
    RequestRepaint();
    ScheduleMaybeStartEngineMove();
}
