#include "export/FramePipeline.h"

FramePipeline::FramePipeline(const FramePainter& painter, const std::vector<ExportFrame>& frames, int first, int last, int threads)
    : painter_(painter), frames_(frames), last_(last), ahead_(std::max(2, threads * 2)), nextToPaint_(first), nextToTake_(first)
{
    threads = std::max(1, std::min(threads, last - first + 1));
    try
    {
        for (int i = 0; i < threads; ++i)
            threads_.emplace_back([this]() { Work(); });
    }
    catch (const std::system_error&)
    {
        // Fewer threads only make it slower; with none, Next() paints itself.
    }
}

FramePipeline::~FramePipeline()
{
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        stop_ = true;
    }
    changed_.notify_all();
    for (std::thread& thread : threads_)
        thread.join();
}

void FramePipeline::Work()
{
    std::unique_lock<std::mutex> lock(mutex_);
    for (;;)
    {
        changed_.wait(lock, [this]() { return stop_ || nextToPaint_ > last_ || nextToPaint_ < nextToTake_ + ahead_; });
        if (stop_ || nextToPaint_ > last_)
            return;
        const int index = nextToPaint_++;
        lock.unlock();
        QImage image;
        try
        {
            image = painter_.Paint(frames_[static_cast<size_t>(index)]);
        }
        catch (const std::bad_alloc&)
        {
            image = QImage();
        }
        lock.lock();
        ready_.emplace(index, std::move(image));
        changed_.notify_all();
    }
}

QImage FramePipeline::Next()
{
    if (nextToTake_ > last_)
        return QImage();
    if (threads_.empty())
        return painter_.Paint(frames_[static_cast<size_t>(nextToTake_++)]);

    std::unique_lock<std::mutex> lock(mutex_);
    changed_.wait(lock, [this]() { return ready_.count(nextToTake_) > 0; });
    const auto found = ready_.find(nextToTake_);
    QImage image = std::move(found->second);
    ready_.erase(found);
    ++nextToTake_;
    changed_.notify_all();
    return image;
}
