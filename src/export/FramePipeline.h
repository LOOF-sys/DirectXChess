#pragma once

// Paints export frames on several threads, some way ahead of the encoder, and
// hands them out in order.

#include "export/FramePainter.h"

class FramePipeline
{
public:
    FramePipeline(const FramePainter& painter, const std::vector<ExportFrame>& frames, int first, int last, int threads);
    ~FramePipeline();
    FramePipeline(const FramePipeline&) = delete;
    FramePipeline& operator=(const FramePipeline&) = delete;

    // Waits for the next frame. A null image means that painting failed.
    QImage Next();

private:
    void Work();

    const FramePainter& painter_;
    const std::vector<ExportFrame>& frames_;
    const int last_;
    const int ahead_;                 // how many finished frames may wait
    int nextToPaint_;
    int nextToTake_;
    std::map<int, QImage> ready_;
    bool stop_ = false;
    std::mutex mutex_;
    std::condition_variable changed_;
    std::vector<std::thread> threads_;
};
