#pragma once

// Keeps the puzzle store filled for the rating and kinds the user has chosen.
//
// Workers simulate games and look for puzzles in them. They run at full speed
// while the user is waiting for a puzzle, and quietly in the background until a
// few are in stock or a few minutes have passed since the last request.

#include "puzzles/PuzzleStore.h"

namespace puzzles
{
    class PuzzleGenerator
    {
    public:
        using Kinds = std::array<bool, kPuzzleKindCount>;

        struct Files
        {
            std::wstring openings;
            std::wstring starter;
            std::wstring stock;
            std::wstring seen;
        };

        struct Progress
        {
            bool waiting = false;       // a requested puzzle is still being looked for
            int seconds = 0;            // for how long
            int tolerance = 0;          // how far from the chosen rating is acceptable now
            long long games = 0;
            long long positions = 0;
            std::wstring problem;       // why no puzzles can be generated, if so
        };

        PuzzleGenerator() = default;
        ~PuzzleGenerator();
        PuzzleGenerator(const PuzzleGenerator&) = delete;
        PuzzleGenerator& operator=(const PuzzleGenerator&) = delete;

        // Opens the store. `ready` is called from a worker thread whenever a
        // new puzzle has been added.
        void Open(const Files& files, std::function<void()> ready);
        bool IsOpen() const { return open_; }

        // UCI engines to use, best choice first. The first one that starts and
        // supports MultiPV does the work.
        void SetEngines(std::vector<std::wstring> paths);
        void SetGoal(int rating, const Kinds& kinds);

        // Hands out a puzzle if one is in stock. Otherwise the workers start
        // looking for one; Poll() returns it once it has been found. After half
        // a minute without success it settles for the closest one in stock.
        std::optional<Puzzle> Request();
        std::optional<Puzzle> Poll();

        // Allows or forbids work. Resuming gives failed engines another chance;
        // pausing drops an open request and ends the engines at once.
        void Resume();
        void Pause();

        Progress CurrentProgress() const;

        // Ends engines that stopped answering. Call every now and then.
        void Supervise();

        // Ends the engines without waiting for anything, for a hard app exit.
        void KillEngines();

    private:
        struct Worker
        {
            EngineProcess eyes;
            EngineProcess brain;
            std::thread thread;
        };

        void Work(Worker& worker, unsigned seed);
        bool StartEngines(Worker& worker);
        // Plays one simulated game. Returns false if an engine failed.
        bool PlayGame(Worker& worker, PuzzleFinder& finder, std::mt19937& random);

        // The functions below expect mutex_ to be held.
        bool HasWork(const Worker& worker) const;
        PuzzleWish CurrentWish() const;
        int SecondsWaited() const;
        int Tolerance() const;
        void LaunchWorkers();

        PuzzleStore store_;
        OpeningLines openings_;
        std::function<void()> ready_;
        std::atomic<bool> open_{ false };

        EngineJob job_;
        mutable std::mutex mutex_;
        std::condition_variable wake_;
        std::vector<std::unique_ptr<Worker>> workers_;
        std::vector<std::wstring> engines_;
        size_t engine_ = 0;             // index of the engine in use
        int failedStarts_ = 0;          // of that engine
        std::wstring problem_;
        int rating_ = 1500;
        Kinds kinds_{ true, true, true, true };
        unsigned goal_ = 0;             // counts changes, so workers notice them
        bool active_ = false;
        bool quit_ = false;
        bool waiting_ = false;
        std::chrono::steady_clock::time_point waitingSince_{};
        std::chrono::steady_clock::time_point restockUntil_{};

        std::mt19937 random_{ std::random_device{}() };     // UI thread only
        std::atomic<long long> games_{ 0 };
        std::atomic<long long> positions_{ 0 };
    };
}
