#pragma once

// A lean UCI client for the puzzle generator, which runs thousands of short
// node-limited searches. StockfishEngine re-sends options before each search,
// polls for output and logs every line; this one keeps the engine configured,
// blocks on the pipe and stays silent.

#include "puzzles/PuzzlePosition.h"

namespace puzzles
{
    // Chance of winning on a -1 (lost) to +1 (won) scale; 0 is an even game.
    double WinChanceFromCentipawns(double centipawns);

    // A score from the point of view of the side to move.
    struct Score
    {
        int centipawns = 0;
        // Moves until mate; negative when the side to move is the one mated.
        int mate = 0;

        bool IsMate() const { return mate != 0; }
        double WinChance() const;
        // Orders all scores on one axis, faster mates first.
        int Rank() const;
        Score Reversed() const { return Score{ -centipawns, -mate }; }
    };

    struct EngineLine
    {
        std::string move;   // first move of the line, in UCI notation
        std::string pv;     // the whole line, space separated
        Score score;
        int depth = 0;
    };

    struct SearchLimits
    {
        int nodes = 10000;
        int lines = 1;                      // MultiPV
        bool keepIterations = false;        // also return the lines of every depth
        std::vector<std::string> onlyMoves; // restrict the search to these root moves
    };

    struct SearchResult
    {
        std::vector<EngineLine> lines;                      // best first
        std::vector<std::vector<EngineLine>> iterations;    // index 0 is depth 1

        const EngineLine* Find(const std::string& move) const;
    };

    // Engines started into one job end with it, even if the app is killed.
    class EngineJob
    {
    public:
        EngineJob();
        ~EngineJob();
        EngineJob(const EngineJob&) = delete;
        EngineJob& operator=(const EngineJob&) = delete;
        HANDLE Handle() const { return job_; }
        // Ends every engine in the job at once. Safe from any thread.
        void KillAll();

    private:
        HANDLE job_ = nullptr;
    };

    class EngineProcess
    {
    public:
        EngineProcess() = default;
        ~EngineProcess();
        EngineProcess(const EngineProcess&) = delete;
        EngineProcess& operator=(const EngineProcess&) = delete;

        // Starts the engine single-threaded. Fails for engines that cannot
        // report several lines at once (MultiPV).
        bool Start(const std::wstring& path, const EngineJob& job);
        void Stop();
        bool Running() const { return running_; }

        bool NewGame();
        // Blocks until the engine answers. Returns false if the engine ended or
        // produced no usable line. The position must have a legal move.
        bool Search(const Position& position, const SearchLimits& limits, SearchResult& result);

        // Lowers the engine's priority. On CPUs with efficiency cores, Windows
        // runs low-priority processes only there: quiet, but 2-3 times slower.
        void SetBackground(bool background);

        // Milliseconds the current engine call has been waiting (0 when idle).
        // A supervisor can end an engine that stopped answering with Kill().
        DWORD BusyMs() const;
        void Kill();
        // True if Kill() ended the engine since it was last started.
        bool WasKilled() const { return killed_; }

    private:
        bool Configure();
        bool Send(const std::string& text);
        bool ReadLine(std::string& line);
        bool WaitFor(const char* token);
        void SetLines(int lines);

        std::mutex processMutex_;   // guards process_ against Kill()
        HANDLE process_ = nullptr;
        HANDLE input_ = nullptr;
        HANDLE output_ = nullptr;
        std::atomic<bool> running_{ false };
        std::atomic<bool> killed_{ false };
        std::atomic<DWORD> busySince_{ 0 };
        std::string buffer_;
        size_t bufferPos_ = 0;
        int configuredLines_ = 1;
    };
}
