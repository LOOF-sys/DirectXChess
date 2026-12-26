// ChessApp lifecycle: shutdown, initialization against the Qt window and the
// hidden message window used by worker threads.

#include "app/ChessApp.h"

ChessApp::~ChessApp()
{
    BeginApplicationShutdown(false);
    if (hwnd_)
        DestroyWindow(hwnd_);
}

void ChessApp::ForceTerminateEverythingNow()
{
    SaveHumanTimeInstantSettingsFile();

    // Hard-close path: no polite UCI quit, no waits. Kill every engine child
    // process first, then the process itself, so nothing can linger.
    shutdownStarted_.store(true, std::memory_order_release);
    closing_.store(true, std::memory_order_relaxed);

    if (g_debugNotifyHwnd == hwnd_)
        g_debugNotifyHwnd = nullptr;

    ++engineSearchToken_;
    engineThinking_ = false;

    engine_.EmergencyKillForExit();
    secondaryEngine_.EmergencyKillForExit();
    analysisEngine_.EmergencyKillForExit();
    puzzleGenerator_.KillEngines();

    TerminateProcess(GetCurrentProcess(), 0);
    ExitProcess(0);
}

void ChessApp::BeginApplicationShutdown(bool forceSelfExit)
{
    if (forceSelfExit)
    {
        ForceTerminateEverythingNow();
        return;
    }

    SaveHumanTimeInstantSettingsFile();

    const bool alreadyStarted = shutdownStarted_.exchange(true, std::memory_order_acq_rel);
    closing_.store(true, std::memory_order_relaxed);

    if (g_debugNotifyHwnd == hwnd_)
        g_debugNotifyHwnd = nullptr;

    ++engineSearchToken_;
    engineThinking_ = false;
    analysisEngineRestartPending_ = false;

    engine_.RequestStopSearch();
    secondaryEngine_.RequestStopSearch();
    analysisEngine_.RequestStopSearch();

    StopRemoteServer();

    // Emergency kill does not wait on the UCI mutex, so closing cannot hang
    // behind a stuck engine read/search.
    engine_.EmergencyKillForExit();
    secondaryEngine_.EmergencyKillForExit();
    analysisEngine_.EmergencyKillForExit();
    analysisRunner_.Shutdown();
    puzzleGenerator_.Pause();

    if (!alreadyStarted)
        AddDebugLogLine("!! application shutdown: engine processes force-terminated");
}

HRESULT ChessApp::Initialize(AppView* view, const ControlHosts& hosts)
{
    view_ = view;
    instance_ = GetModuleHandleW(nullptr);
    // Qt already initialised COM for the GUI thread; this is a no-op then.
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    // Worker threads post their results to this message-only window; Qt's
    // event loop dispatches them on the UI thread.
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = ChessApp::WndProc;
    wc.hInstance = instance_;
    wc.lpszClassName = L"DirectXChessMessageWindow";
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return HRESULT_FROM_WIN32(GetLastError());

    hwnd_ = CreateWindowExW(0, wc.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, instance_, this);
    if (!hwnd_)
        return HRESULT_FROM_WIN32(GetLastError());

    g_debugNotifyHwnd = hwnd_;
    g_debugLog.Add("DirectXChess tagged UCI log");

    HR_CHECK(CreateDeviceIndependentResources());
    CreateControls(hosts);
    LoadSoundAssets();
    LoadOpeningBook();
    ResetBoard(false);

    // Never send an engine a finished position (checkmate or stalemate); the
    // engine wrapper answers those itself.
    const auto terminalProbe = [this](const std::string& fen, bool& checkmate) {
        return IsFinishedChessFen(fen, checkmate);
    };
    engine_.SetTerminalPositionProbe(terminalProbe);
    secondaryEngine_.SetTerminalPositionProbe(terminalProbe);
    analysisEngine_.SetTerminalPositionProbe(terminalProbe);

    InitializeStockfish();
    UpdateGameStatus();
    return S_OK;
}

void ChessApp::StartRuntime()
{
    SetTimer(hwnd_, 1, 16, nullptr);
    StartRemoteServer();
    ScheduleMaybeStartEngineMove();
    RequestRepaint();
}
