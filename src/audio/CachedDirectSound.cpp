#include "audio/CachedDirectSound.h"

bool CachedDirectSound::Load(IDirectSound8* device, const std::wstring& path)
{
    buffer_.Reset();
    active_.clear();
    directSound_ = device;

    if (!device)
        return false;

    std::ifstream file(path.c_str(), std::ios::binary);
    if (!file)
        return false;

    std::vector<BYTE> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (bytes.size() < 44)
        return false;

    auto readU16 = [&](size_t off) -> uint16_t {
        if (off + 2 > bytes.size())
            return 0;
        return static_cast<uint16_t>(bytes[off] | (bytes[off + 1] << 8));
        };
    auto readU32 = [&](size_t off) -> uint32_t {
        if (off + 4 > bytes.size())
            return 0;
        return static_cast<uint32_t>(bytes[off]) |
            (static_cast<uint32_t>(bytes[off + 1]) << 8) |
            (static_cast<uint32_t>(bytes[off + 2]) << 16) |
            (static_cast<uint32_t>(bytes[off + 3]) << 24);
        };
    auto tagEquals = [&](size_t off, const char* tag) -> bool {
        return off + 4 <= bytes.size() &&
            bytes[off + 0] == static_cast<BYTE>(tag[0]) &&
            bytes[off + 1] == static_cast<BYTE>(tag[1]) &&
            bytes[off + 2] == static_cast<BYTE>(tag[2]) &&
            bytes[off + 3] == static_cast<BYTE>(tag[3]);
        };

    if (!tagEquals(0, "RIFF") || !tagEquals(8, "WAVE"))
        return false;

    WAVEFORMATEX format{};
    bool haveFmt = false;
    bool haveData = false;
    size_t dataOffset = 0;
    uint32_t dataSize = 0;

    size_t off = 12;
    while (off + 8 <= bytes.size())
    {
        const uint32_t chunkSize = readU32(off + 4);
        const size_t chunkData = off + 8;
        if (chunkData + chunkSize > bytes.size())
            break;

        if (tagEquals(off, "fmt ") && chunkSize >= 16)
        {
            format.wFormatTag = readU16(chunkData + 0);
            format.nChannels = readU16(chunkData + 2);
            format.nSamplesPerSec = readU32(chunkData + 4);
            format.nAvgBytesPerSec = readU32(chunkData + 8);
            format.nBlockAlign = readU16(chunkData + 12);
            format.wBitsPerSample = readU16(chunkData + 14);
            format.cbSize = 0;
            haveFmt = true;
        }
        else if (tagEquals(off, "data"))
        {
            dataOffset = chunkData;
            dataSize = chunkSize;
            haveData = true;
        }

        off = chunkData + chunkSize + (chunkSize & 1u);
    }

    if (!haveFmt || !haveData || dataSize == 0)
        return false;
    if (format.wFormatTag != WAVE_FORMAT_PCM)
        return false;

    DSBUFFERDESC desc{};
    desc.dwSize = sizeof(desc);
    desc.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_STATIC | DSBCAPS_GETCURRENTPOSITION2;
    desc.dwBufferBytes = dataSize;
    desc.lpwfxFormat = &format;

    ComPtr<IDirectSoundBuffer> buffer;
    HRESULT hr = device->CreateSoundBuffer(&desc, buffer.GetAddressOf(), nullptr);
    if (FAILED(hr))
        return false;

    void* ptr1 = nullptr;
    void* ptr2 = nullptr;
    DWORD size1 = 0;
    DWORD size2 = 0;
    hr = buffer->Lock(0, dataSize, &ptr1, &size1, &ptr2, &size2, 0);
    if (FAILED(hr))
        return false;

    memcpy(ptr1, bytes.data() + dataOffset, size1);
    if (ptr2 && size2 > 0)
        memcpy(ptr2, bytes.data() + dataOffset + size1, size2);
    buffer->Unlock(ptr1, size1, ptr2, size2);

    buffer_ = buffer;
    return true;
}

void CachedDirectSound::Play()
{
    if (!buffer_)
        return;

    CleanupFinished();

    ComPtr<IDirectSoundBuffer> playback;
    HRESULT hr = buffer_->GetCurrentPosition(nullptr, nullptr);
    if (hr == DSERR_BUFFERLOST)
        buffer_->Restore();

    // DuplicateSoundBuffer gives each sound event its own playback cursor.
    // That prevents rapid move sounds from cutting each other off.
    if (directSound_)
        hr = directSound_->DuplicateSoundBuffer(buffer_.Get(), playback.GetAddressOf());
    else
        hr = E_FAIL;

    if (FAILED(hr) || !playback)
    {
        playback = buffer_;
        playback->Stop();
    }

    playback->SetCurrentPosition(0);
    hr = playback->Play(0, 0, 0);
    if (SUCCEEDED(hr) && playback.Get() != buffer_.Get())
        active_.push_back(playback);
}

void CachedDirectSound::CleanupFinished()
{
    active_.erase(std::remove_if(active_.begin(), active_.end(), [](const ComPtr<IDirectSoundBuffer>& buffer) {
        DWORD status = 0;
        if (!buffer || FAILED(buffer->GetStatus(&status)))
            return true;
        return (status & DSBSTATUS_PLAYING) == 0;
        }), active_.end());
}
