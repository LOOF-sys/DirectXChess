#include "puzzles/PuzzleGenerator.h"

namespace puzzles
{
    namespace
    {
        // Puzzles of each wanted kind to keep in stock.
        constexpr int kReadyPerKind = 3;
        // How close to the chosen rating stocked puzzles should be.
        constexpr int kStockTolerance = 75;
        constexpr int kFailuresAllowed = 4;
        constexpr int kFailedStartsAllowed = 2;
        constexpr DWORD kHungAfterMs = 30000;
        constexpr size_t kLongestGame = 200;
        constexpr auto kEngineIdleTime = std::chrono::seconds(20);
        // Rare settings would otherwise keep the computer busy for ages.
        constexpr auto kRestockTime = std::chrono::minutes(3);
        // Some combinations hardly exist, such as easy defensive puzzles.
        constexpr int kPatienceSeconds = 30;

        // While the user waits: everything except a little room for the system.
        // Each worker runs two engines, so memory sets a limit as well.
        int UrgentWorkers()
        {
            static const int workers = [] {
                MEMORYSTATUSEX memory{};
                memory.dwLength = sizeof(memory);
                GlobalMemoryStatusEx(&memory);
                constexpr unsigned long long kMemoryPerWorker = 600ull << 20;
                const int byMemory = static_cast<int>(std::min<unsigned long long>(16, memory.ullAvailPhys / kMemoryPerWorker));
                const int byCores = static_cast<int>(std::thread::hardware_concurrency()) - 2;
                return std::clamp(std::min(byCores, byMemory), 1, 16);
            }();
            return workers;
        }
        int BackgroundWorkers()
        {
            return std::clamp(static_cast<int>(std::thread::hardware_concurrency()) / 2, 1, std::min(4, UrgentWorkers()));
        }
    }

    PuzzleGenerator::~PuzzleGenerator()
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            quit_ = true;
        }
        wake_.notify_all();
        KillEngines();
        for (const std::unique_ptr<Worker>& worker : workers_)
        {
            if (worker->thread.joinable())
                worker->thread.join();
        }
    }

    void PuzzleGenerator::Open(const Files& files, std::function<void()> ready)
    {
        ready_ = std::move(ready);
        openings_.Load(files.openings);
        store_.Open(files.starter, files.stock, files.seen);
        open_ = true;
    }

    void PuzzleGenerator::SetEngines(std::vector<std::wstring> paths)
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (paths == engines_)
                return;
            engines_ = std::move(paths);
            engine_ = 0;
            failedStarts_ = 0;
            problem_.clear();
            LaunchWorkers();
        }
        wake_.notify_all();
    }

    void PuzzleGenerator::SetGoal(int rating, const Kinds& kinds)
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (rating == rating_ && kinds == kinds_)
                return;
            rating_ = rating;
            kinds_ = kinds;
            ++goal_;
            waitingSince_ = std::chrono::steady_clock::now();
            restockUntil_ = waitingSince_ + kRestockTime;
        }
        wake_.notify_all();
    }

    std::optional<Puzzle> PuzzleGenerator::Request()
    {
        std::optional<Puzzle> puzzle;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            for (int tolerance : { kStockTolerance, kStockTolerance * 2 })
            {
                PuzzleWish wish = PuzzleWish::ForRating(rating_, tolerance);
                wish.kinds = kinds_;
                puzzle = store_.Take(wish, random_);
                if (puzzle)
                    break;
            }
            waiting_ = !puzzle;
            waitingSince_ = std::chrono::steady_clock::now();
            restockUntil_ = waitingSince_ + kRestockTime;
            if (waiting_)
            {
                games_ = 0;
                positions_ = 0;
                LaunchWorkers();
            }
        }
        wake_.notify_all();
        return puzzle;
    }

    std::optional<Puzzle> PuzzleGenerator::Poll()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!waiting_)
            return std::nullopt;
        std::optional<Puzzle> puzzle = store_.Take(CurrentWish(), random_);
        if (!puzzle && SecondsWaited() >= kPatienceSeconds)
            puzzle = store_.TakeNearest(rating_, kinds_);
        waiting_ = !puzzle;
        restockUntil_ = std::chrono::steady_clock::now() + kRestockTime;
        return puzzle;
    }

    void PuzzleGenerator::Resume()
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            active_ = true;
            if (!problem_.empty())
            {
                problem_.clear();
                engine_ = 0;
                failedStarts_ = 0;
            }
            LaunchWorkers();
        }
        wake_.notify_all();
    }

    void PuzzleGenerator::Pause()
    {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            active_ = false;
            waiting_ = false;
            for (const std::unique_ptr<Worker>& worker : workers_)
            {
                worker->eyes.Kill();
                worker->brain.Kill();
            }
        }
        wake_.notify_all();
    }

    void PuzzleGenerator::KillEngines()
    {
        job_.KillAll();
    }

    void PuzzleGenerator::Supervise()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (const std::unique_ptr<Worker>& worker : workers_)
        {
            for (EngineProcess* engine : { &worker->eyes, &worker->brain })
            {
                if (engine->BusyMs() > kHungAfterMs)
                    engine->Kill();
            }
        }
    }

    PuzzleGenerator::Progress PuzzleGenerator::CurrentProgress() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        Progress progress;
        progress.waiting = waiting_;
        progress.problem = problem_;
        progress.games = games_;
        progress.positions = positions_;
        if (waiting_)
        {
            progress.seconds = SecondsWaited();
            progress.tolerance = Tolerance();
        }
        return progress;
    }

    // -----------------------------------------------------------------------
    // Planning (mutex_ held)
    // -----------------------------------------------------------------------

    int PuzzleGenerator::SecondsWaited() const
    {
        return static_cast<int>(std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - waitingSince_).count());
    }

    int PuzzleGenerator::Tolerance() const
    {
        if (!waiting_)
            return kStockTolerance;
        // The longer somebody waits, the less picky the search gets.
        const int waited = SecondsWaited();
        if (waited < 10)
            return 100;
        return waited < 25 ? 150 : std::min(600, 200 + std::max(0, waited - 25) / 15 * 50);
    }

    PuzzleWish PuzzleGenerator::CurrentWish() const
    {
        const int tolerance = Tolerance();
        PuzzleWish wish = PuzzleWish::ForRating(rating_, tolerance);
        wish.kinds = kinds_;
        if (waiting_)
        {
            // Accepting easier puzzles means accepting their length, too.
            const PuzzleWish easier = PuzzleWish::ForRating(rating_ - tolerance, tolerance);
            for (size_t kind = 0; kind < wish.moves.size(); ++kind)
                wish.moves[kind].least = easier.moves[kind].least;
            return wish;
        }
        // In the background, only look for what is running low.
        for (size_t kind = 0; kind < wish.kinds.size(); ++kind)
        {
            PuzzleWish single = wish;
            single.kinds.fill(false);
            single.kinds[kind] = true;
            wish.kinds[kind] = kinds_[kind] && store_.Count(single) < kReadyPerKind;
        }
        return wish;
    }

    bool PuzzleGenerator::HasWork(const Worker& worker) const
    {
        if (!active_ || !problem_.empty() || engines_.empty())
            return false;
        const auto self = std::find_if(workers_.begin(), workers_.end(),
            [&worker](const std::unique_ptr<Worker>& other) { return other.get() == &worker; });
        const int index = static_cast<int>(self - workers_.begin());
        if (index >= (waiting_ ? UrgentWorkers() : BackgroundWorkers()) ||
            (!waiting_ && std::chrono::steady_clock::now() > restockUntil_))
            return false;
        const PuzzleWish wish = CurrentWish();
        return std::any_of(wish.kinds.begin(), wish.kinds.end(), [](bool wanted) { return wanted; });
    }

    void PuzzleGenerator::LaunchWorkers()
    {
        const int wanted = !active_ || engines_.empty() ? 0 : waiting_ ? UrgentWorkers() : BackgroundWorkers();
        while (static_cast<int>(workers_.size()) < wanted)
        {
            workers_.push_back(std::make_unique<Worker>());
            Worker* worker = workers_.back().get();
            worker->thread = std::thread(&PuzzleGenerator::Work, this, std::ref(*worker), std::random_device{}());
        }
    }

    // -----------------------------------------------------------------------
    // Worker threads
    // -----------------------------------------------------------------------

    void PuzzleGenerator::Work(Worker& worker, unsigned seed)
    {
        std::mt19937 random(seed);
        PuzzleFinder finder(worker.eyes, worker.brain);
        int failures = 0;
        for (;;)
        {
            bool stopEngines = false;
            {
                std::unique_lock<std::mutex> lock(mutex_);
                while (!quit_ && !HasWork(worker) && !stopEngines)
                {
                    // Keep idle engines around for a moment, unless paused.
                    if (!worker.eyes.Running() && !worker.brain.Running())
                        wake_.wait(lock);
                    else
                        stopEngines = !active_ || wake_.wait_for(lock, kEngineIdleTime) == std::cv_status::timeout;
                }
                if (quit_)
                    return;
            }
            if (stopEngines)
            {
                worker.eyes.Stop();
                worker.brain.Stop();
                continue;
            }

            if (!StartEngines(worker))
                continue;
            if (PlayGame(worker, finder, random))
            {
                failures = 0;
                continue;
            }
            std::lock_guard<std::mutex> lock(mutex_);
            if (active_ && !quit_ && ++failures > kFailuresAllowed)
            {
                failures = 0;
                problem_ = L"The engine keeps stopping while it looks for puzzles.";
            }
        }
    }

    bool PuzzleGenerator::StartEngines(Worker& worker)
    {
        if (worker.eyes.Running() && worker.brain.Running())
            return true;
        size_t choice = 0;
        std::wstring path;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (engine_ >= engines_.size())
                return false;
            choice = engine_;
            path = engines_[choice];
        }
        const auto stillWanted = [this] {
            std::lock_guard<std::mutex> lock(mutex_);
            return active_ && !quit_;
        };
        bool started = true;
        for (EngineProcess* engine : { &worker.eyes, &worker.brain })
            started = started && stillWanted() && engine->Start(path, job_);
        if (started)
            return true;
        const bool interrupted = worker.eyes.WasKilled() || worker.brain.WasKilled();
        worker.eyes.Stop();
        worker.brain.Stop();

        // Give up on an engine after a few honest failures and try the next,
        // unless another worker already moved on.
        std::lock_guard<std::mutex> lock(mutex_);
        const bool sameEngine = engine_ == choice && choice < engines_.size() && engines_[choice] == path;
        if (interrupted || !active_ || quit_ || !sameEngine || ++failedStarts_ <= kFailedStartsAllowed)
            return false;
        failedStarts_ = 0;
        if (++engine_ >= engines_.size())
            problem_ = L"The generator needs a chess engine that supports MultiPV, such as Stockfish.";
        return false;
    }

    bool PuzzleGenerator::PlayGame(Worker& worker, PuzzleFinder& finder, std::mt19937& random)
    {
        int rating = 0;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            rating = rating_;
        }
        // Better players make subtler mistakes, which make harder puzzles.
        const double level = std::clamp(760.0 + 0.56 * rating + std::normal_distribution<double>(0.0, 180.0)(random), 1000.0, 2400.0);
        std::normal_distribution<double> difference(0.0, 70.0);
        SimulatedGame game(openings_.Pick(random), level + difference(random), level + difference(random));
        ++games_;

        Kinds taken{};  // one puzzle of each kind per game keeps them varied
        std::optional<bool> background;
        while (game.Moves().size() < kLongestGame)
        {
            PuzzleWish wish;
            bool waiting = false;
            unsigned goal = 0;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                if (quit_ || !HasWork(worker) || rating != rating_)
                    return true;
                wish = CurrentWish();
                waiting = waiting_;
                goal = goal_;
            }
            for (size_t kind = 0; kind < taken.size(); ++kind)
                wish.kinds[kind] = wish.kinds[kind] && !taken[kind];
            if (std::none_of(wish.kinds.begin(), wish.kinds.end(), [](bool wanted) { return wanted; }))
                return true;
            if (background != !waiting)
            {
                background = !waiting;
                worker.eyes.SetBackground(*background);
                worker.brain.SetBackground(*background);
            }

            const long long before = finder.PositionsSeen();
            const bool more = finder.Advance(game, wish, random, [&](Puzzle&& puzzle) {
                const size_t kind = static_cast<size_t>(puzzle.kind);
                if (taken[kind] || !finder.Prove(puzzle) || !store_.Add(puzzle))
                    return;
                taken[kind] = true;
                {
                    // The puzzle stays in stock if the goal changed meanwhile.
                    std::lock_guard<std::mutex> lock(mutex_);
                    if (goal != goal_)
                        return;
                }
                ready_();
            });
            positions_ += finder.PositionsSeen() - before;
            if (!more)
                break;
        }
        return worker.eyes.Running() && worker.brain.Running();
    }
}
