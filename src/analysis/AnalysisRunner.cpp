#include "analysis/AnalysisRunner.h"

AnalysisRunner::~AnalysisRunner()
{
    Shutdown();
}

void AnalysisRunner::Start(Job job)
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (quit_)
            return;
        job_ = std::move(job);
        busy_.store(true, std::memory_order_release);
        if (!thread_.joinable())
            thread_ = std::thread([this]() { Run(); });
    }
    wake_.notify_one();
}

void AnalysisRunner::Run()
{
    std::unique_lock<std::mutex> lock(mutex_);
    for (;;)
    {
        wake_.wait(lock, [this]() { return quit_ || job_; });
        if (quit_)
            return;
        const Job job = std::exchange(job_, nullptr);
        lock.unlock();
        job();
        lock.lock();
    }
}

void AnalysisRunner::Shutdown()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        quit_ = true;
    }
    wake_.notify_one();
    if (thread_.joinable())
        thread_.join();
}
