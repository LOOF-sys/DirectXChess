// The WIC factory (reads and writes GIF files), asset paths and sound playback.

#include "app/ChessApp.h"

HRESULT ChessApp::CreateDeviceIndependentResources()
{
    HR_CHECK(CoCreateInstance(
        CLSID_WICImagingFactory,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_PPV_ARGS(wicFactory_.GetAddressOf())
    ));

    return S_OK;
}

std::wstring ChessApp::AssetPath(const std::wstring& relative)
{
    wchar_t modulePath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, modulePath, MAX_PATH);
    return DirectoryOf(modulePath) + L"\\assets\\" + relative;
}

bool ChessApp::InitializeDirectSound()
{
    if (directSound_)
        return true;

    HRESULT hr = DirectSoundCreate8(nullptr, directSound_.GetAddressOf(), nullptr);
    if (FAILED(hr) || !directSound_)
    {
        engineStatusText_ = L"DirectSound init failed; move sounds disabled.";
        return false;
    }

    hr = directSound_->SetCooperativeLevel(MainWindowHandle(), DSSCL_PRIORITY);
    if (FAILED(hr))
        hr = directSound_->SetCooperativeLevel(MainWindowHandle(), DSSCL_NORMAL);

    if (FAILED(hr))
    {
        directSound_.Reset();
        engineStatusText_ = L"DirectSound cooperative level failed; move sounds disabled.";
        return false;
    }

    return true;
}

void ChessApp::LoadSoundAssets()
{
    if (!InitializeDirectSound())
        return;

    const bool moveOk = moveSound_.Load(directSound_.Get(), AssetPath(L"sounds\\move.wav"));
    const bool captureOk = captureSound_.Load(directSound_.Get(), AssetPath(L"sounds\\capture.wav"));

    std::ostringstream status;
    status << "!! sound assets loaded: move=" << (moveOk ? 1 : 0)
        << " capture=" << (captureOk ? 1 : 0)
        << " invalid=disabled";
    AddDebugLogLine(status.str());
}

void ChessApp::PlayMoveSound(bool capture)
{
    if (!soundsEnabled_)
        return;

    if (capture)
        captureSound_.Play();
    else
        moveSound_.Play();
}

void ChessApp::PlayInvalidSound()
{
    // Invalid/error-click sound intentionally disabled.
}

void ChessApp::ToggleSoundsEnabled()
{
    soundsEnabled_ = !soundsEnabled_;
    engineStatusText_ = soundsEnabled_ ? L"Move sounds enabled." : L"Move sounds muted.";
    UpdateGameStatus();
    RequestRepaint();
}
