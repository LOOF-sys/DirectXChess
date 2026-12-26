#pragma once

// In-app UCI/debug log buffer.

#include "Common.h"
#include "app/AppIds.h"

class DebugLogBuffer
{
public:
    void Add(const std::string& line)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        lines_.push_back(line);
        while (lines_.size() > kMaxLines)
            lines_.pop_front();
    }

    std::vector<std::string> Snapshot() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return std::vector<std::string>(lines_.begin(), lines_.end());
    }

private:
    static constexpr size_t kMaxLines = 300;
    mutable std::mutex mutex_;
    std::deque<std::string> lines_;
};

inline DebugLogBuffer g_debugLog;

// Window notified (via WM_UCI_LOG_UPDATED) when new log lines arrive. Written on
// the UI thread and read from engine worker threads.
inline std::atomic<HWND> g_debugNotifyHwnd{ nullptr };

// True while a WM_UCI_LOG_UPDATED message is queued and not yet handled. Engines
// can log thousands of lines per second; posting one message per line could fill
// the UI thread's message queue (10,000-message limit) and make unrelated posts
// such as engine-move notifications fail.
inline std::atomic<bool> g_debugLogNotifyPending{ false };

inline std::mutex g_debugLogFileMutex;

void AddDebugLogLine(const std::string& line);
