#pragma once

// UCI engine process wrapper (search/analysis results and the engine class).

#include "Common.h"
#include "engine/EngineTypes.h"
#include "engine/UciDiscovery.h"
#include "util/Util.h"
#include "util/DebugLog.h"

struct StockfishSearchLine
{
    int multipv = 1;
    int reachedDepth = 0;
    int whiteScoreCp = 0;
    bool hasMate = false;
    int whiteMate = 0;
    std::string pv;
};

struct StockfishSearchResult
{
    std::string bestMove;
    int reachedDepth = 0;
    long long nodes = 0;
    long long nps = 0;
    DWORD elapsedMs = 0;
    bool maximumStrength = false;
    int requestedDepth = 0;
    int requestedElo = 0;
    bool hasScore = false;
    int whiteScoreCp = 0;
    bool hasMate = false;
    int whiteMate = 0;
    std::string pv;
    std::vector<StockfishSearchLine> lines;
    std::string lastInfoLine;
    bool engineError = false;
    bool recoveredAfterError = false;
    bool timedOut = false;
    bool abandoned = false;
    int retryAttempts = 0;
    std::string errorLine;
    bool humanMoveSelected = false;
    int humanTargetElo = 0;
    int humanMultiPv = 0;
    int humanDelayMs = 0;
    int humanDelayTargetMs = 0;
    int extraMoveDelayMs = 0;
    bool instantReply = false;
    std::string humanDelayBucket;
    bool randomizeMoveSelected = false;
    int randomizeChosenLine = 0;
    std::string engineRawBestMove;
};

struct StockfishAnalysisLine
{
    int multipv = 1;
    int reachedDepth = 0;
    int whiteScoreCp = 0;
    bool hasMate = false;
    int whiteMate = 0;
    std::string pv;
};

struct StockfishAnalysisResult
{
    bool ok = false;
    std::string bestMove;
    int reachedDepth = 0;
    long long nodes = 0;
    long long nps = 0;
    DWORD elapsedMs = 0;
    int requestedDepth = 0;
    int whiteScoreCp = 0;
    bool hasMate = false;
    int whiteMate = 0;
    std::string lastInfoLine;
    bool engineError = false;
    bool recoveredAfterError = false;
    bool timedOut = false;
    bool abandoned = false;
    int retryAttempts = 0;
    std::string errorLine;
    std::vector<StockfishAnalysisLine> lines;

    int ScoreForComparisons() const
    {
        if (!hasMate)
            return whiteScoreCp;
        const int sign = WhiteMateOutcomeSign(true, whiteMate, whiteScoreCp);
        const int distance = std::min(80, std::abs(whiteMate));
        return sign * (100000 - distance * 1000);
    }
};

bool IsTerminalNoBestMoveResult(const StockfishAnalysisResult& result);

class StockfishEngine
{

public:
    ~StockfishEngine();
    bool Start(const std::wstring& exePath, DWORD loadTimeoutMs = kUciEngineLoadTimeoutMs);
    void Stop();
    void EmergencyKillForExit();
    bool IsRunning() const;
    void SetLogTag(const std::string& tag);
    void RequestStopSearch();
    void ClearStopSearchRequest();
    bool StopSearchRequested() const;
    bool ApplyUciOptions(const std::vector<std::pair<std::string, std::string>>& options);
    StockfishSearchResult GetBestMove(const std::string& fen, bool maximumStrength, int elo, int depth, int multiPv = 1, int timeoutMs = 0, int threads = 1, bool clockEnabled = false, int whiteTimeMs = 0, int blackTimeMs = 0, int whiteIncrementMs = 0, int blackIncrementMs = 0, const std::string& eloOptionName = "UCI_Elo", bool sendForceJumpOption = false, bool forceJump = true, bool sendMajorityOption = false, bool majority = false);
    // Reports a result for every depth the engine completes on the way, so an
    // interrupted search still leaves something usable. Runs on the caller's thread.
    using DepthCallback = std::function<void(const StockfishAnalysisResult& completedDepth)>;
    StockfishAnalysisResult AnalyzePosition(const std::string& fen, const EngineSettings& settings, int multiPv, int timeoutMs = 0, const DepthCallback& onDepth = {});

    // Recognises finished positions (no legal moves). Returns true for one and
    // sets checkmate. Searches on such a position are answered here the way a
    // conforming UCI engine answers them ("score mate 0" or "score cp 0", then
    // "bestmove (none)") without sending them to the engine, because some
    // engines crash or hang when asked to search a position with no moves.
    // Set it before the engine is used from other threads.
    using TerminalPositionProbe = std::function<bool(const std::string& fen, bool& checkmate)>;
    void SetTerminalPositionProbe(TerminalPositionProbe probe);

private:
    bool AnswerTerminalPositionUnlocked(const std::string& fen, StockfishAnalysisResult& result) const;
    static char SideToMoveFromFen(const std::string& fen);
    static void ParseAnalysisInfoLine(const std::string& line, bool whiteToMove, StockfishAnalysisResult& result);
    static int ScoredLineDepth(const std::string& line);
    static void CopyAnalysisResultToSearchResult(const StockfishAnalysisResult& info, StockfishSearchResult& result);
    bool SendLine(const std::string& line);
    bool RecoverAfterErrorUnlocked();
    bool SendLineUnlocked(const std::string& line);
    void AppendLogUnlocked(const std::string& line) const;
    bool WaitForToken(const std::string& token, DWORD timeoutMs);
    bool WaitForTokenUnlocked(const std::string& token, DWORD timeoutMs);
    bool ReadLineUnlocked(std::string& line, DWORD timeoutMs);
    bool OutputClosedUnlocked() const;
    void CloseOwnedHandlesUnlocked(bool terminateProcess);

private:
    HANDLE process_ = nullptr;
    HANDLE thread_ = nullptr;
    HANDLE stdoutRead_ = nullptr;
    HANDLE stdinWrite_ = nullptr;
    std::atomic<DWORD> processId_{ 0 };
    // Read from the UI thread while search threads update it.
    std::atomic<bool> running_{ false };
    // Engine output that has been read from the pipe but not yet consumed as a
    // complete line. Keeping it across calls means a line split across two pipe
    // reads (or a read timeout) is never lost.
    std::string readBuffer_;
    // Set once the engine's stdout pipe fails (process exited or was killed).
    bool outputClosed_ = false;
    std::atomic<unsigned int> stopGeneration_{ 0 };
    std::atomic<bool> stopSearchRequested_{ false };
    mutable std::mutex ioMutex_;
    std::string logTag_ = "Engine";
    TerminalPositionProbe terminalProbe_;
};
