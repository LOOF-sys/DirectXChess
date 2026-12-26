#include "engine/StockfishEngine.h"

bool IsTerminalNoBestMoveResult(const StockfishAnalysisResult& result)
{
    return result.ok &&
        result.bestMove.empty() &&
        !result.engineError &&
        !result.timedOut &&
        !result.abandoned;
}

StockfishEngine::~StockfishEngine()
{
    Stop();
}

bool StockfishEngine::Start(const std::wstring& exePath, DWORD loadTimeoutMs)
{
    // Engine switch/restart must never block behind a stuck UCI search.
    // Kill anything already owned by this wrapper before launching fresh.
    EmergencyKillForExit();
    ClearStopSearchRequest();

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE stdoutRead = nullptr;
    HANDLE stdoutWrite = nullptr;
    HANDLE stdinRead = nullptr;
    HANDLE stdinWrite = nullptr;

    if (!CreatePipe(&stdoutRead, &stdoutWrite, &sa, 0))
        return false;
    if (!SetHandleInformation(stdoutRead, HANDLE_FLAG_INHERIT, 0))
    {
        CloseHandle(stdoutRead);
        CloseHandle(stdoutWrite);
        return false;
    }

    if (!CreatePipe(&stdinRead, &stdinWrite, &sa, 0))
    {
        CloseHandle(stdoutRead);
        CloseHandle(stdoutWrite);
        return false;
    }
    if (!SetHandleInformation(stdinWrite, HANDLE_FLAG_INHERIT, 0))
    {
        CloseHandle(stdoutRead);
        CloseHandle(stdoutWrite);
        CloseHandle(stdinRead);
        CloseHandle(stdinWrite);
        return false;
    }

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdInput = stdinRead;
    si.hStdOutput = stdoutWrite;
    si.hStdError = stdoutWrite;

    PROCESS_INFORMATION pi{};
    std::wstring command = L"\"" + exePath + L"\"";

    const BOOL ok = CreateProcessW(
        nullptr,
        command.data(),
        nullptr,
        nullptr,
        TRUE,
        CREATE_NO_WINDOW,
        nullptr,
        nullptr,
        &si,
        &pi
    );

    CloseHandle(stdinRead);
    CloseHandle(stdoutWrite);

    if (!ok)
    {
        CloseHandle(stdoutRead);
        CloseHandle(stdinWrite);
        return false;
    }

    stdoutRead_ = stdoutRead;
    stdinWrite_ = stdinWrite;
    readBuffer_.clear();
    outputClosed_ = false;
    process_ = pi.hProcess;
    thread_ = pi.hThread;
    processId_.store(pi.dwProcessId, std::memory_order_relaxed);
    running_ = true;
    ClearStopSearchRequest();

    AddDebugLogLine("[" + logTag_ + "] engine process started");

    SendLine("uci");
    if (!WaitForToken("uciok", loadTimeoutMs))
    {
        Stop();
        return false;
    }

    SendLine("isready");
    if (!WaitForToken("readyok", loadTimeoutMs))
    {
        Stop();
        return false;
    }

    return true;
}

void StockfishEngine::Stop()
{
    std::lock_guard<std::mutex> lock(ioMutex_);

    if (running_)
    {
        SendLineUnlocked("quit");
        if (process_)
            WaitForSingleObject(process_, 500);
    }

    CloseOwnedHandlesUnlocked(true);
}

void StockfishEngine::EmergencyKillForExit()
{
    RequestStopSearch();

    // Hard close path: do not politely quit, do not wait on UCI I/O, and do not
    // block behind a search thread.  Terminate the known child process by PID
    // and by the owned handle when available so no engine process is left alive.
    const DWORD pid = processId_.exchange(0, std::memory_order_relaxed);
    running_ = false;

    HANDLE processSnapshot = process_;
    if (processSnapshot)
        TerminateProcess(processSnapshot, 0);

    if (pid != 0)
    {
        HANDLE killHandle = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, pid);
        if (killHandle)
        {
            TerminateProcess(killHandle, 0);
            CloseHandle(killHandle);
        }
    }

    std::unique_lock<std::mutex> lock(ioMutex_, std::try_to_lock);
    if (lock.owns_lock())
        CloseOwnedHandlesUnlocked(false);
}

bool StockfishEngine::IsRunning() const
{
    return running_;
}

void StockfishEngine::SetLogTag(const std::string& tag)
{
    logTag_ = tag.empty() ? "Engine" : tag;
}

void StockfishEngine::SetTerminalPositionProbe(TerminalPositionProbe probe)
{
    std::lock_guard<std::mutex> lock(ioMutex_);
    terminalProbe_ = std::move(probe);
}

bool StockfishEngine::AnswerTerminalPositionUnlocked(const std::string& fen, StockfishAnalysisResult& result) const
{
    bool checkmate = false;
    if (!terminalProbe_ || !terminalProbe_(fen, checkmate))
        return false;

    AppendLogUnlocked(std::string("!! ") + (checkmate ? "checkmate" : "stalemate") +
        " position answered without searching: " + fen);
    ParseAnalysisInfoLine(checkmate ? "info depth 0 score mate 0" : "info depth 0 score cp 0",
        SideToMoveFromFen(fen) != 'b', result);
    result.ok = true;
    return true;
}

void StockfishEngine::RequestStopSearch()
{
    stopSearchRequested_.store(true, std::memory_order_relaxed);
    stopGeneration_.fetch_add(1, std::memory_order_relaxed);
}

void StockfishEngine::ClearStopSearchRequest()
{
    stopSearchRequested_.store(false, std::memory_order_relaxed);
}

bool StockfishEngine::StopSearchRequested() const
{
    return stopSearchRequested_.load(std::memory_order_relaxed);
}

bool StockfishEngine::ApplyUciOptions(const std::vector<std::pair<std::string, std::string>>& options)
{
    if (options.empty())
        return true;

    std::lock_guard<std::mutex> lock(ioMutex_);
    if (!running_)
        return false;

    for (const auto& option : options)
    {
        if (option.first.empty())
            continue;

        std::string command = "setoption name " + option.first;
        if (!option.second.empty())
            command += " value " + option.second;
        SendLineUnlocked(command);
    }

    SendLineUnlocked("isready");
    return WaitForTokenUnlocked("readyok", kUciEngineLoadTimeoutMs);
}

StockfishSearchResult StockfishEngine::GetBestMove(const std::string& fen, bool maximumStrength, int elo, int depth, int multiPv, int timeoutMs, int threads, bool clockEnabled, int whiteTimeMs, int blackTimeMs, int whiteIncrementMs, int blackIncrementMs, const std::string& eloOptionName, bool sendForceJumpOption, bool forceJump, bool sendMajorityOption, bool majority)
{
    std::lock_guard<std::mutex> lock(ioMutex_);
    StockfishSearchResult result;
    result.maximumStrength = maximumStrength;

    // Ordinary gameplay callers pass 1. Values above 1 are reserved for
    // explicit line-consuming features: Randomize Lines, Human Move/Time,
    // and Remote Play evaluation. Dedicated analysis uses AnalyzePosition.
    multiPv = ClampInt(multiPv, 1, 256);
    result.lines.resize(static_cast<size_t>(multiPv));
    for (int i = 0; i < multiPv; ++i)
        result.lines[static_cast<size_t>(i)].multipv = i + 1;

    if (!running_)
        return result;

    if (stopSearchRequested_.load(std::memory_order_relaxed))
    {
        result.abandoned = true;
        result.errorLine = "analysis cancelled";
        return result;
    }
    const unsigned int stopGenerationAtStart = stopGeneration_.load(std::memory_order_relaxed);

    if (StockfishAnalysisResult terminal; AnswerTerminalPositionUnlocked(fen, terminal))
    {
        CopyAnalysisResultToSearchResult(terminal, result);
        return result;
    }

    const bool usesStockfishLimitStrength = eloOptionName.empty() || eloOptionName == "UCI_Elo";
    if (maximumStrength)
    {
        depth = PositiveSearchDepth(depth);
        result.requestedDepth = clockEnabled ? 0 : depth;
        if (usesStockfishLimitStrength)
            SendLineUnlocked("setoption name UCI_LimitStrength value false");
        else if (elo > 0)
            SendLineUnlocked("setoption name " + eloOptionName + " value " + std::to_string(elo));
    }
    else
    {
        result.requestedElo = elo;
        if (usesStockfishLimitStrength)
        {
            SendLineUnlocked("setoption name UCI_LimitStrength value true");
            SendLineUnlocked("setoption name UCI_Elo value " + std::to_string(elo));
        }
        else
        {
            SendLineUnlocked("setoption name " + eloOptionName + " value " + std::to_string(elo));
        }
    }

    threads = ClampInt(threads, 1, 512);
    SendLineUnlocked("setoption name Threads value " + std::to_string(threads));
    SendLineUnlocked("setoption name MultiPV value " + std::to_string(multiPv));
    if (sendForceJumpOption)
        SendLineUnlocked(std::string("setoption name ForceJump value ") + (forceJump ? "true" : "false"));
    if (sendMajorityOption)
        SendLineUnlocked(std::string("setoption name Majority value ") + (majority ? "true" : "false"));
    SendLineUnlocked("isready");
    if (!WaitForTokenUnlocked("readyok", kUciEngineLoadTimeoutMs))
    {
        // The engine hung or died. Report it as an engine error so the app
        // restarts the process, instead of every later search waiting on it
        // again and failing the same way.
        result.engineError = true;
        result.errorLine = "engine stopped responding (no readyok)";
        running_ = false;
        return result;
    }

    SendLineUnlocked("position fen " + fen);
    const bool whiteToMove = SideToMoveFromFen(fen) != 'b';
    StockfishAnalysisResult searchInfo;
    searchInfo.lines.resize(static_cast<size_t>(multiPv));
    for (int i = 0; i < multiPv; ++i)
        searchInfo.lines[static_cast<size_t>(i)].multipv = i + 1;

    const DWORD searchStart = GetTickCount();
    if (clockEnabled)
    {
        whiteTimeMs = std::max(1, whiteTimeMs);
        blackTimeMs = std::max(1, blackTimeMs);
        whiteIncrementMs = std::max(0, whiteIncrementMs);
        blackIncrementMs = std::max(0, blackIncrementMs);
        SendLineUnlocked("go wtime " + std::to_string(whiteTimeMs) +
            " btime " + std::to_string(blackTimeMs) +
            " winc " + std::to_string(whiteIncrementMs) +
            " binc " + std::to_string(blackIncrementMs));
    }
    else if (maximumStrength)
    {
        SendLineUnlocked("go depth " + std::to_string(depth));
    }
    else
    {
        // In Elo mode, Stockfish deliberately weakens its move choice. A short fixed think time keeps the UI snappy.
        SendLineUnlocked("go movetime 750");
    }

    std::string line;
    const DWORD timeoutStart = searchStart;
    bool stopSent = false;
    DWORD stopSentTick = 0;
    auto pollStopRequest = [&]() {
        if (!stopSent &&
            (stopSearchRequested_.load(std::memory_order_relaxed) ||
                stopGeneration_.load(std::memory_order_relaxed) != stopGenerationAtStart))
        {
            result.abandoned = true;
            result.errorLine = "analysis cancelled";
            SendLineUnlocked("stop");
            stopSent = true;
            stopSentTick = GetTickCount();
        }
        };
    while ((timeoutMs <= 0 || GetTickCount() - timeoutStart < static_cast<DWORD>(timeoutMs)) &&
        (!stopSent || GetTickCount() - stopSentTick < 2000))
    {
        pollStopRequest();
        if (!ReadLineUnlocked(line, 50))
        {
            if (OutputClosedUnlocked())
            {
                // The engine process died mid-search. Without this the loop
                // would spin forever when no search timeout is configured.
                result.elapsedMs = GetTickCount() - searchStart;
                if (!stopSent)
                {
                    result.engineError = true;
                    result.errorLine = "engine process exited during search";
                }
                return result;
            }
            continue;
        }
        pollStopRequest();

        if (IsStockfishErrorLine(line))
        {
            result.engineError = true;
            result.errorLine = line;
            result.elapsedMs = GetTickCount() - searchStart;

            // Do not try to continue using this process after a Stockfish
            // CRITICAL ERROR. Some builds stop answering isready afterward.
            // The UI recovery path will restart the selected
            // engine process, which is the same fix as manually reselecting it.
            result.recoveredAfterError = false;
            running_ = false;
            return result;
        }

        if (line.rfind("info ", 0) == 0)
        {
            result.lastInfoLine = line;
            searchInfo.lastInfoLine = line;
            ParseAnalysisInfoLine(line, whiteToMove, searchInfo);
            CopyAnalysisResultToSearchResult(searchInfo, result);
            continue;
        }

        if (line.rfind("bestmove ", 0) == 0)
        {
            result.elapsedMs = GetTickCount() - searchStart;

            std::istringstream ss(line);
            std::string token;
            std::string best;
            ss >> token >> best;
            if (best != "(none)")
                result.bestMove = best;
            if (multiPv != 1)
                SendLineUnlocked("setoption name MultiPV value 1");
            return result;
        }
    }

    result.elapsedMs = GetTickCount() - searchStart;
    if (stopSent)
    {
        result.abandoned = true;
        result.errorLine = "analysis cancelled";
    }
    else if (timeoutMs > 0)
    {
        result.timedOut = true;
        result.abandoned = true;
        result.errorLine = "engine timed out";
        SendLineUnlocked("stop");
    }
    if (multiPv != 1)
        SendLineUnlocked("setoption name MultiPV value 1");
    return result;
}

int StockfishEngine::ScoredLineDepth(const std::string& line)
{
    const size_t at = line.find(" depth ");
    if (at == std::string::npos || line.find(" score ") == std::string::npos || line.find(" pv ") == std::string::npos)
        return 0;
    return std::atoi(line.c_str() + at + 7);
}

StockfishAnalysisResult StockfishEngine::AnalyzePosition(const std::string& fen, const EngineSettings& settings, int multiPv, int timeoutMs, const DepthCallback& onDepth)
{
    std::lock_guard<std::mutex> lock(ioMutex_);
    StockfishAnalysisResult result;
    const int depth = PositiveSearchDepth(settings.depth);
    const int elo = settings.elo;
    multiPv = ClampInt(multiPv, 1, 256);
    result.requestedDepth = depth;
    result.lines.resize(static_cast<size_t>(multiPv));
    for (int i = 0; i < multiPv; ++i)
        result.lines[static_cast<size_t>(i)].multipv = i + 1;

    if (!running_)
        return result;

    if (stopSearchRequested_.load(std::memory_order_relaxed))
    {
        result.abandoned = true;
        result.errorLine = "analysis cancelled";
        return result;
    }
    const unsigned int stopGenerationAtStart = stopGeneration_.load(std::memory_order_relaxed);

    if (AnswerTerminalPositionUnlocked(fen, result))
        return result;

    const bool usesStockfishLimitStrength = settings.eloOptionName.empty() || settings.eloOptionName == "UCI_Elo";
    if (usesStockfishLimitStrength)
    {
        SendLineUnlocked(std::string("setoption name UCI_LimitStrength value ") + (settings.maximumStrength ? "false" : "true"));
        if (!settings.maximumStrength)
            SendLineUnlocked("setoption name UCI_Elo value " + std::to_string(elo));
    }
    else if (elo > 0)
    {
        SendLineUnlocked("setoption name " + settings.eloOptionName + " value " + std::to_string(elo));
    }
    const int threads = ClampInt(settings.threads, 1, 512);
    SendLineUnlocked("setoption name Threads value " + std::to_string(threads));
    SendLineUnlocked("setoption name MultiPV value " + std::to_string(multiPv));
    if (settings.sendForceJumpOption)
        SendLineUnlocked(std::string("setoption name ForceJump value ") + (settings.forceJump ? "true" : "false"));
    if (settings.sendMajorityOption)
        SendLineUnlocked(std::string("setoption name Majority value ") + (settings.majority ? "true" : "false"));
    SendLineUnlocked("isready");
    if (!WaitForTokenUnlocked("readyok", kUciEngineLoadTimeoutMs))
    {
        // The engine hung or died. Report it as an engine error so the app
        // restarts the process, instead of every later search waiting on it
        // again and failing the same way.
        result.engineError = true;
        result.errorLine = "engine stopped responding (no readyok)";
        running_ = false;
        return result;
    }

    SendLineUnlocked("position fen " + fen);
    const bool whiteToMove = SideToMoveFromFen(fen) != 'b';
    const DWORD searchStart = GetTickCount();
    SendLineUnlocked("go depth " + std::to_string(depth));

    std::string line;
    const DWORD timeoutStart = searchStart;
    bool stopSent = false;
    DWORD stopSentTick = 0;
    auto pollStopRequest = [&]() {
        if (!stopSent &&
            (stopSearchRequested_.load(std::memory_order_relaxed) ||
                stopGeneration_.load(std::memory_order_relaxed) != stopGenerationAtStart))
        {
            result.abandoned = true;
            result.errorLine = "analysis cancelled";
            SendLineUnlocked("stop");
            stopSent = true;
            stopSentTick = GetTickCount();
        }
        };
    while ((timeoutMs <= 0 || GetTickCount() - timeoutStart < static_cast<DWORD>(timeoutMs)) &&
        (!stopSent || GetTickCount() - stopSentTick < 2000))
    {
        pollStopRequest();
        if (!ReadLineUnlocked(line, 50))
        {
            if (OutputClosedUnlocked())
            {
                result.elapsedMs = GetTickCount() - searchStart;
                if (!stopSent)
                {
                    result.engineError = true;
                    result.errorLine = "engine process exited during analysis";
                }
                return result;
            }
            continue;
        }
        pollStopRequest();

        if (IsStockfishErrorLine(line))
        {
            result.engineError = true;
            result.errorLine = line;
            result.elapsedMs = GetTickCount() - searchStart;

            // Do not try to continue using this process after a Stockfish
            // CRITICAL ERROR. Some builds stop answering isready afterward.
            // The UI recovery path will restart the selected
            // engine process, which is the same fix as manually reselecting it.
            result.recoveredAfterError = false;
            running_ = false;
            return result;
        }

        if (line.rfind("info ", 0) == 0)
        {
            // The first line of a new depth means the previous one is complete.
            if (onDepth && !stopSent && result.reachedDepth > 0 && ScoredLineDepth(line) > result.reachedDepth)
                onDepth(result);
            result.lastInfoLine = line;
            ParseAnalysisInfoLine(line, whiteToMove, result);
            continue;
        }

        if (line.rfind("bestmove ", 0) == 0)
        {
            result.elapsedMs = GetTickCount() - searchStart;
            std::istringstream ss(line);
            std::string token;
            std::string best;
            ss >> token >> best;
            if (best != "(none)")
                result.bestMove = best;
            result.ok = !stopSent;
            if (stopSent)
            {
                result.abandoned = true;
                result.errorLine = "analysis cancelled";
            }

            // Keep later normal searches from accidentally inheriting MultiPV 3.
            if (multiPv != 1)
                SendLineUnlocked("setoption name MultiPV value 1");
            return result;
        }
    }

    result.elapsedMs = GetTickCount() - searchStart;
    if (stopSent)
    {
        result.abandoned = true;
        result.errorLine = "analysis cancelled";
    }
    else if (timeoutMs > 0)
    {
        result.timedOut = true;
        result.abandoned = true;
        result.errorLine = "engine timed out";
        SendLineUnlocked("stop");
    }
    if (multiPv != 1)
        SendLineUnlocked("setoption name MultiPV value 1");
    return result;
}

char StockfishEngine::SideToMoveFromFen(const std::string& fen)
{
    // PDN-FEN starts with W: or B:. Keep the rest of the UCI-style score
    // conversion identical so a 4checkers engine can report side-relative cp.
    if (fen.size() >= 2 && (fen[0] == 'W' || fen[0] == 'B') && fen[1] == ':')
        return fen[0] == 'B' ? 'b' : 'w';
    const size_t firstSpace = fen.find(' ');
    if (firstSpace == std::string::npos || firstSpace + 1 >= fen.size())
        return 'w';
    return fen[firstSpace + 1];
}

void StockfishEngine::ParseAnalysisInfoLine(const std::string& line, bool whiteToMove, StockfishAnalysisResult& result)
{
    std::istringstream info(line);
    std::string token;
    int depth = 0;
    int multipv = 1;
    bool sawScore = false;
    bool hasMate = false;
    int whiteScoreCp = 0;
    int whiteMate = 0;
    std::string pv;
    std::string previous;

    while (info >> token)
    {
        if (token == "depth")
        {
            int value = 0;
            if (info >> value)
                depth = value;
        }
        else if (token == "multipv")
        {
            int value = 1;
            if (info >> value)
                multipv = std::max(1, value);
        }
        else if (token == "nodes")
        {
            long long value = 0;
            if (info >> value)
                result.nodes = value;
        }
        else if (token == "nps")
        {
            long long value = 0;
            if (info >> value)
                result.nps = value;
        }
        else if (token == "score")
        {
            std::string scoreType;
            int scoreValue = 0;
            if (info >> scoreType >> scoreValue)
            {
                const int sign = whiteToMove ? 1 : -1;
                sawScore = true;
                if (scoreType == "cp")
                {
                    hasMate = false;
                    whiteScoreCp = scoreValue * sign;
                }
                else if (scoreType == "mate")
                {
                    hasMate = true;
                    whiteMate = scoreValue * sign;

                    // Stockfish emits mate 0 when the side to move is already
                    // checkmated. Because signed zero cannot identify the
                    // winner, derive it from the FEN side to move: White to
                    // move at mate 0 means Black won, and vice versa.
                    const int mateSign = scoreValue == 0
                        ? (whiteToMove ? -1 : 1)
                        : EvaluationSign(whiteMate);
                    const int distance = std::min(80, std::abs(whiteMate));
                    whiteScoreCp = mateSign * (100000 - distance * 1000);
                }
            }
        }
        else if (token == "pv")
        {
            std::getline(info, pv);
            pv = TrimAscii(pv);
            break;
        }

        previous = token;
    }

    // Lines such as "depth 20 currmove e2e4" announce a depth that has only begun.
    if (depth > 0 && sawScore)
        result.reachedDepth = std::max(result.reachedDepth, depth);

    if (multipv == 1 && sawScore)
    {
        result.hasMate = hasMate;
        result.whiteScoreCp = whiteScoreCp;
        result.whiteMate = whiteMate;
    }

    if (!pv.empty() && multipv >= 1 && multipv <= static_cast<int>(result.lines.size()))
    {
        StockfishAnalysisLine& out = result.lines[static_cast<size_t>(multipv - 1)];
        out.multipv = multipv;
        out.reachedDepth = std::max(out.reachedDepth, depth);
        out.whiteScoreCp = whiteScoreCp;
        out.hasMate = hasMate;
        out.whiteMate = whiteMate;
        out.pv = pv;
    }
}

void StockfishEngine::CopyAnalysisResultToSearchResult(const StockfishAnalysisResult& info, StockfishSearchResult& result)
{
    result.reachedDepth = std::max(result.reachedDepth, info.reachedDepth);
    result.nodes = info.nodes;
    result.nps = info.nps;
    if (!info.lastInfoLine.empty())
        result.lastInfoLine = info.lastInfoLine;

    if (info.reachedDepth > 0)
    {
        result.hasScore = true;
        result.whiteScoreCp = info.whiteScoreCp;
        result.hasMate = info.hasMate;
        result.whiteMate = info.whiteMate;
    }

    for (size_t i = 0; i < info.lines.size() && i < result.lines.size(); ++i)
    {
        const StockfishAnalysisLine& src = info.lines[i];
        StockfishSearchLine& dst = result.lines[i];
        dst.multipv = src.multipv;
        dst.reachedDepth = src.reachedDepth;
        dst.whiteScoreCp = src.whiteScoreCp;
        dst.hasMate = src.hasMate;
        dst.whiteMate = src.whiteMate;
        dst.pv = src.pv;
    }

    if (!info.lines.empty() && !info.lines[0].pv.empty())
        result.pv = info.lines[0].pv;
}

bool StockfishEngine::SendLine(const std::string& line)
{
    std::lock_guard<std::mutex> lock(ioMutex_);
    return SendLineUnlocked(line);
}

bool StockfishEngine::RecoverAfterErrorUnlocked()
{
    if (!running_ || !stdinWrite_ || !stdoutRead_)
        return false;

    AppendLogUnlocked("!! Stockfish error detected; attempting UCI recovery with isready");

    // Do not stop/restart here. Many Stockfish errors are recoverable after the
    // rejected command. A fresh isready lets us resynchronize before the next
    // valid command/search.
    if (!SendLineUnlocked("isready"))
        return false;

    const bool ready = WaitForTokenUnlocked("readyok", kUciEngineLoadTimeoutMs);
    if (ready)
    {
        // Reassert the play-search invariant after recovery.
        SendLineUnlocked("setoption name MultiPV value 1");
        SendLineUnlocked("isready");
        return WaitForTokenUnlocked("readyok", kUciEngineLoadTimeoutMs);
    }

    AppendLogUnlocked("!! Stockfish did not recover after error");
    return false;
}

bool StockfishEngine::SendLineUnlocked(const std::string& line)
{
    if (!stdinWrite_)
        return false;

    AppendLogUnlocked(">> " + line);

    std::string withNewline = line + "\n";
    DWORD written = 0;
    return WriteFile(stdinWrite_, withNewline.data(), static_cast<DWORD>(withNewline.size()), &written, nullptr) && written == withNewline.size();
}

void StockfishEngine::AppendLogUnlocked(const std::string& line) const
{
    AddDebugLogLine("[" + logTag_ + "] " + line);
}

bool StockfishEngine::WaitForToken(const std::string& token, DWORD timeoutMs)
{
    std::lock_guard<std::mutex> lock(ioMutex_);
    return WaitForTokenUnlocked(token, timeoutMs);
}

bool StockfishEngine::WaitForTokenUnlocked(const std::string& token, DWORD timeoutMs)
{
    const DWORD start = GetTickCount();
    std::string line;

    for (;;)
    {
        if (timeoutMs != 0 && GetTickCount() - start >= timeoutMs)
            break;

        if (!ReadLineUnlocked(line, 50))
        {
            if (OutputClosedUnlocked())
                break;
            continue;
        }

        if (line.find(token) != std::string::npos)
            return true;
    }

    return false;
}

bool StockfishEngine::ReadLineUnlocked(std::string& line, DWORD timeoutMs)
{
    line.clear();
    const DWORD start = GetTickCount();

    for (;;)
    {
        const size_t newline = readBuffer_.find('\n');
        if (newline != std::string::npos)
        {
            line.assign(readBuffer_, 0, newline);
            readBuffer_.erase(0, newline + 1);
            line.erase(std::remove(line.begin(), line.end(), '\r'), line.end());
            AppendLogUnlocked("<< " + line);
            return true;
        }

        if (OutputClosedUnlocked())
            return false;

        DWORD available = 0;
        if (!PeekNamedPipe(stdoutRead_, nullptr, 0, nullptr, &available, nullptr))
        {
            outputClosed_ = true;
            running_ = false;
            AppendLogUnlocked("!! engine output closed (process exited)");
            return false;
        }

        if (available > 0)
        {
            char chunk[4096];
            const DWORD toRead = std::min<DWORD>(available, static_cast<DWORD>(sizeof(chunk)));
            DWORD read = 0;
            if (!ReadFile(stdoutRead_, chunk, toRead, &read, nullptr) || read == 0)
            {
                outputClosed_ = true;
                running_ = false;
                AppendLogUnlocked("!! engine output closed (process exited)");
                return false;
            }
            readBuffer_.append(chunk, read);
            continue;
        }

        if (GetTickCount() - start >= timeoutMs)
            return false;
        Sleep(1);
    }
}

bool StockfishEngine::OutputClosedUnlocked() const
{
    return !stdoutRead_ || outputClosed_;
}

void StockfishEngine::CloseOwnedHandlesUnlocked(bool terminateProcess)
{
    if (process_)
    {
        if (terminateProcess)
            TerminateProcess(process_, 0);
        CloseHandle(process_);
        process_ = nullptr;
    }
    if (thread_)
    {
        CloseHandle(thread_);
        thread_ = nullptr;
    }
    if (stdoutRead_)
    {
        CloseHandle(stdoutRead_);
        stdoutRead_ = nullptr;
    }
    if (stdinWrite_)
    {
        CloseHandle(stdinWrite_);
        stdinWrite_ = nullptr;
    }

    running_ = false;
    readBuffer_.clear();
    outputClosed_ = false;
    processId_.store(0, std::memory_order_relaxed);
}
