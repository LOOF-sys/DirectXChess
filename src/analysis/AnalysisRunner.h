#pragma once

// One background thread that carries out analysis searches, one at a time.
// What to search next is decided on the UI thread (AnalysisPlanner.cpp).

#include "Common.h"

class AnalysisRunner
{
public:
    using Job = std::function<void()>;

    AnalysisRunner() = default;
    ~AnalysisRunner();
    AnalysisRunner(const AnalysisRunner&) = delete;
    AnalysisRunner& operator=(const AnalysisRunner&) = delete;

    // Hands over a job; only valid while not Busy().
    void Start(Job job);

    // Stays true until Release() is called, which the UI thread does once it has
    // taken in the result. Until then it would plan the same search again.
    bool Busy() const { return busy_.load(std::memory_order_acquire); }
    void Release() { busy_.store(false, std::memory_order_release); }

    // Waits for the current job; the caller must have told it to stop.
    void Shutdown();

private:
    void Run();

    std::thread thread_;
    std::mutex mutex_;
    std::condition_variable wake_;
    Job job_;
    bool quit_ = false;
    std::atomic<bool> busy_{ false };
};
