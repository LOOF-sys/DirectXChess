#pragma once

// DirectSound wrapper that caches decoded WAV buffers.

#include "Common.h"

class CachedDirectSound
{

public:
    bool Load(IDirectSound8* device, const std::wstring& path);
    void Play();

private:
    void CleanupFinished();

    IDirectSound8* directSound_ = nullptr;
    ComPtr<IDirectSoundBuffer> buffer_;
    std::vector<ComPtr<IDirectSoundBuffer>> active_;
};
