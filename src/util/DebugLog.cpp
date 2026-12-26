#include "util/DebugLog.h"

void AddDebugLogLine(const std::string& line)
{
    g_debugLog.Add(line);

    {
        // Keep the log open for the whole session (reopening it for every engine
        // line is slow) and start a fresh file each run so it cannot grow forever.
        std::lock_guard<std::mutex> lock(g_debugLogFileMutex);
        static std::ofstream log("DirectXChess_stockfish_uci.log", std::ios::out | std::ios::trunc);
        if (log)
        {
            log << line << '\n';
            log.flush();
        }
    }

    HWND notify = g_debugNotifyHwnd.load();
    if (!notify)
        return;
    if (!IsWindow(notify))
    {
        g_debugNotifyHwnd.compare_exchange_strong(notify, nullptr);
        return;
    }
    if (!g_debugLogNotifyPending.exchange(true))
    {
        if (!PostMessageW(notify, WM_UCI_LOG_UPDATED, 0, 0))
            g_debugLogNotifyPending.store(false);
    }
}
