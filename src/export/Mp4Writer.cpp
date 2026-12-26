// MP4 encoding via Media Foundation, audio clips.

#include "app/ChessApp.h"
#include "export/FramePipeline.h"

int ChessApp::Mp4HoldMillisecondsForFrame(const std::vector<ExportFrame>& frames, int frameIndex, int startFrame, int endFrame) const
{
    const ExportFrame& frame = frames[static_cast<size_t>(frameIndex)];
    // Fixed times are what the user asked for, at any playback speed.
    if (frame.holdMs > 0)
        return ClampInt(frame.holdMs, 10, 60000);

    int milliseconds = mp4ExportMoveDelayMs_;
    if (frameIndex == startFrame)
        milliseconds = mp4ExportStartDelayMs_;
    if (frameIndex == endFrame && !frame.bestLine)
        milliseconds = startFrame == endFrame ? std::max(mp4ExportStartDelayMs_, mp4ExportFinalDelayMs_) : mp4ExportFinalDelayMs_;
    if (frame.bestLine)
        milliseconds = mp4ExportGreyboardMoveDelayMs_;

    double factor = 1.0;
    if (frameIndex > startFrame && frame.qualityKind == MoveQualityKind::Brilliant)
        factor = mp4ExportBrilliantPauseMultiplier_;
    else if (frameIndex > startFrame && frame.qualityKind == MoveQualityKind::Blunder)
    {
        // A blunder stays for a second, whatever the usual time per move is.
        milliseconds = frameIndex == endFrame ? std::max(milliseconds, 1000) : 1000;
        factor = mp4ExportBlunderPauseMultiplier_;
    }
    factor *= frame.holdMultiplier;
    if (std::isfinite(factor) && factor > 0.0)
        milliseconds = static_cast<int>(std::lround(milliseconds * factor));
    if (frameIndex == endFrame && frame.bestLine)
        milliseconds = std::max(milliseconds, mp4ExportFinalDelayMs_);

    const double speed = std::max(0.10, std::min(8.0, mp4ExportPlaybackSpeed_));
    return ClampInt(static_cast<int>(std::lround(milliseconds / speed)), 10, 60000);
}

HRESULT ChessApp::CreateMp4FrameBuffer(const QImage& image, ComPtr<IMFMediaBuffer>& buffer) const
{
    buffer.Reset();
    const DWORD stride = static_cast<DWORD>(image.width()) * 4u;
    const DWORD bytes = stride * static_cast<DWORD>(image.height());
    BYTE* destination = nullptr;
    HRESULT hr = image.isNull() ? E_OUTOFMEMORY : MFCreateMemoryBuffer(bytes, buffer.GetAddressOf());
    if (SUCCEEDED(hr))
        hr = buffer->Lock(&destination, nullptr, nullptr);
    if (SUCCEEDED(hr))
    {
        hr = MFCopyImage(destination, static_cast<LONG>(stride), image.constBits(), static_cast<LONG>(image.bytesPerLine()),
            stride, static_cast<DWORD>(image.height()));
        buffer->Unlock();
    }
    if (SUCCEEDED(hr))
        hr = buffer->SetCurrentLength(bytes);
    if (FAILED(hr))
        buffer.Reset();
    return hr;
}

HRESULT ChessApp::WriteMp4Sample(
    IMFSinkWriter* writer,
    DWORD streamIndex,
    IMFMediaBuffer* frameBuffer,
    LONGLONG sampleTime,
    LONGLONG sampleDuration) const
{
    if (!writer || !frameBuffer)
        return E_INVALIDARG;

    ComPtr<IMFSample> sample;
    HRESULT hr = MFCreateSample(sample.GetAddressOf());
    if (SUCCEEDED(hr))
        hr = sample->AddBuffer(frameBuffer);
    if (SUCCEEDED(hr))
        hr = sample->SetSampleTime(sampleTime);
    if (SUCCEEDED(hr))
        hr = sample->SetSampleDuration(sampleDuration);
    if (SUCCEEDED(hr))
        hr = writer->WriteSample(streamIndex, sample.Get());
    return hr;
}

bool ChessApp::LoadMp4PcmClip(const std::wstring& path, UINT targetSampleRate, Mp4PcmClip& clip) const
{
    clip = Mp4PcmClip{};
    clip.sampleRate = targetSampleRate;
    if (path.empty() || targetSampleRate == 0)
        return false;

    std::ifstream file(path.c_str(), std::ios::binary);
    if (!file)
        return false;

    std::vector<BYTE> bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (bytes.size() < 44)
        return false;

    auto readU16 = [&](size_t offset) -> uint16_t {
        if (offset + 2 > bytes.size())
            return 0;
        return static_cast<uint16_t>(bytes[offset]) |
            static_cast<uint16_t>(static_cast<uint16_t>(bytes[offset + 1]) << 8);
        };
    auto readU32 = [&](size_t offset) -> uint32_t {
        if (offset + 4 > bytes.size())
            return 0;
        return static_cast<uint32_t>(bytes[offset]) |
            (static_cast<uint32_t>(bytes[offset + 1]) << 8) |
            (static_cast<uint32_t>(bytes[offset + 2]) << 16) |
            (static_cast<uint32_t>(bytes[offset + 3]) << 24);
        };
    auto tagEquals = [&](size_t offset, const char* tag) -> bool {
        return offset + 4 <= bytes.size() &&
            bytes[offset + 0] == static_cast<BYTE>(tag[0]) &&
            bytes[offset + 1] == static_cast<BYTE>(tag[1]) &&
            bytes[offset + 2] == static_cast<BYTE>(tag[2]) &&
            bytes[offset + 3] == static_cast<BYTE>(tag[3]);
        };

    if (!tagEquals(0, "RIFF") || !tagEquals(8, "WAVE"))
        return false;

    uint16_t formatTag = 0;
    uint16_t channels = 0;
    uint32_t sourceSampleRate = 0;
    uint16_t blockAlign = 0;
    uint16_t bitsPerSample = 0;
    size_t fmtOffset = 0;
    uint32_t fmtSize = 0;
    size_t dataOffset = 0;
    uint32_t dataSize = 0;

    size_t offset = 12;
    while (offset + 8 <= bytes.size())
    {
        const uint32_t chunkSize = readU32(offset + 4);
        const size_t chunkData = offset + 8;
        if (chunkData + static_cast<size_t>(chunkSize) > bytes.size())
            break;

        if (tagEquals(offset, "fmt ") && chunkSize >= 16)
        {
            fmtOffset = chunkData;
            fmtSize = chunkSize;
            formatTag = readU16(chunkData + 0);
            channels = readU16(chunkData + 2);
            sourceSampleRate = readU32(chunkData + 4);
            blockAlign = readU16(chunkData + 12);
            bitsPerSample = readU16(chunkData + 14);
        }
        else if (tagEquals(offset, "data") && dataSize == 0)
        {
            dataOffset = chunkData;
            dataSize = chunkSize;
        }

        offset = chunkData + static_cast<size_t>(chunkSize) + (chunkSize & 1u);
    }

    if (fmtOffset == 0 || dataOffset == 0 || dataSize == 0 ||
        channels == 0 || sourceSampleRate == 0 || bitsPerSample == 0)
    {
        return false;
    }

    // WAVE_FORMAT_EXTENSIBLE stores the actual PCM/float subtype in the
    // SubFormat GUID's Data1 field at byte 24 of WAVEFORMATEXTENSIBLE.
    if (formatTag == 0xFFFEu && fmtSize >= 40)
        formatTag = static_cast<uint16_t>(readU32(fmtOffset + 24) & 0xFFFFu);

    const bool pcm = formatTag == 1u;
    const bool ieeeFloat = formatTag == 3u;
    if (!pcm && !ieeeFloat)
        return false;
    if (ieeeFloat && bitsPerSample != 32)
        return false;
    if (pcm && bitsPerSample != 8 && bitsPerSample != 16 &&
        bitsPerSample != 24 && bitsPerSample != 32)
    {
        return false;
    }

    const size_t bytesPerSample = static_cast<size_t>((bitsPerSample + 7u) / 8u);
    if (blockAlign == 0)
        blockAlign = static_cast<uint16_t>(channels * bytesPerSample);
    if (blockAlign < channels * bytesPerSample)
        return false;

    const size_t sourceFrames = dataSize / blockAlign;
    if (sourceFrames == 0)
        return false;

    auto decodeSample = [&](size_t frame, UINT requestedChannel) -> double {
        const UINT sourceChannel = channels == 1
            ? 0u
            : std::min<UINT>(requestedChannel, static_cast<UINT>(channels - 1));
        const size_t sampleOffset = dataOffset + frame * blockAlign +
            static_cast<size_t>(sourceChannel) * bytesPerSample;
        if (sampleOffset + bytesPerSample > bytes.size())
            return 0.0;

        const BYTE* sample = bytes.data() + sampleOffset;
        double value = 0.0;
        if (ieeeFloat)
        {
            float floatValue = 0.0f;
            memcpy(&floatValue, sample, sizeof(floatValue));
            value = std::isfinite(floatValue) ? static_cast<double>(floatValue) : 0.0;
        }
        else if (bitsPerSample == 8)
        {
            value = (static_cast<int>(sample[0]) - 128) / 128.0;
        }
        else if (bitsPerSample == 16)
        {
            const int16_t signedValue = static_cast<int16_t>(
                static_cast<uint16_t>(sample[0]) |
                static_cast<uint16_t>(static_cast<uint16_t>(sample[1]) << 8));
            value = static_cast<double>(signedValue) / 32768.0;
        }
        else if (bitsPerSample == 24)
        {
            int32_t signedValue = static_cast<int32_t>(sample[0]) |
                (static_cast<int32_t>(sample[1]) << 8) |
                (static_cast<int32_t>(sample[2]) << 16);
            if (signedValue & 0x00800000)
                signedValue |= static_cast<int32_t>(0xFF000000u);
            value = static_cast<double>(signedValue) / 8388608.0;
        }
        else
        {
            const int32_t signedValue = static_cast<int32_t>(
                static_cast<uint32_t>(sample[0]) |
                (static_cast<uint32_t>(sample[1]) << 8) |
                (static_cast<uint32_t>(sample[2]) << 16) |
                (static_cast<uint32_t>(sample[3]) << 24));
            value = static_cast<double>(signedValue) / 2147483648.0;
        }

        return std::max(-1.0, std::min(1.0, value));
        };

    const long double targetFrameEstimate =
        static_cast<long double>(sourceFrames) * targetSampleRate / sourceSampleRate;
    const size_t targetFrames = std::max<size_t>(1,
        static_cast<size_t>(std::llround(targetFrameEstimate)));
    clip.stereoSamples.resize(targetFrames * 2u);

    constexpr double kAssetVolume = 0.82;
    for (size_t frame = 0; frame < targetFrames; ++frame)
    {
        const long double sourcePosition =
            static_cast<long double>(frame) * sourceSampleRate / targetSampleRate;
        const size_t first = std::min(sourceFrames - 1,
            static_cast<size_t>(sourcePosition));
        const size_t second = std::min(sourceFrames - 1, first + 1);
        const double fraction = static_cast<double>(sourcePosition - first);

        for (UINT channel = 0; channel < 2; ++channel)
        {
            const double a = decodeSample(first, channel);
            const double b = decodeSample(second, channel);
            const double mixed = (a + (b - a) * fraction) * kAssetVolume;
            const int sample = static_cast<int>(std::llround(
                std::max(-1.0, std::min(1.0, mixed)) * 32767.0));
            clip.stereoSamples[frame * 2u + channel] = static_cast<int16_t>(sample);
        }
    }

    return clip.valid();
}

void ChessApp::BuildFallbackMp4PcmClip(bool capture, UINT sampleRate, Mp4PcmClip& clip)
{
    clip = Mp4PcmClip{};
    clip.sampleRate = sampleRate;
    const double durationSeconds = capture ? 0.145 : 0.095;
    const size_t frames = std::max<size_t>(1,
        static_cast<size_t>(std::llround(durationSeconds * sampleRate)));
    clip.stereoSamples.resize(frames * 2u);

    constexpr double kPi = 3.1415926535897932384626433832795;
    uint32_t noiseState = capture ? 0xC4A5B6D7u : 0x51A7E123u;
    for (size_t frame = 0; frame < frames; ++frame)
    {
        const double t = static_cast<double>(frame) / sampleRate;
        const double progress = static_cast<double>(frame) / std::max<size_t>(1, frames - 1);
        const double envelope = std::pow(std::max(0.0, 1.0 - progress), capture ? 2.1 : 3.0);
        const double primaryFrequency = capture ? 310.0 : 780.0;
        const double secondaryFrequency = capture ? 178.0 : 1170.0;
        double value = std::sin(2.0 * kPi * primaryFrequency * t) * (capture ? 0.42 : 0.34);
        value += std::sin(2.0 * kPi * secondaryFrequency * t) * (capture ? 0.24 : 0.16);
        if (capture)
        {
            noiseState = noiseState * 1664525u + 1013904223u;
            const double noise = (static_cast<double>((noiseState >> 8) & 0xFFFFu) / 32767.5) - 1.0;
            value += noise * 0.20;
        }
        value *= envelope;

        const int left = static_cast<int>(std::llround(
            std::max(-1.0, std::min(1.0, value)) * 32767.0));
        const int right = static_cast<int>(std::llround(
            std::max(-1.0, std::min(1.0, value * (capture ? 0.94 : 0.97))) * 32767.0));
        clip.stereoSamples[frame * 2u + 0u] = static_cast<int16_t>(left);
        clip.stereoSamples[frame * 2u + 1u] = static_cast<int16_t>(right);
    }
}

bool ChessApp::ExportFrameMoveWasCapture(const ExportFrame& frame) const
{
    if (frame.beforeFen.empty() || frame.playedUci.size() < 4)
        return false;

    Board before{};
    PieceColor turn = PieceColor::White;
    Square enPassant{};
    if (!ChesskitParseFenBoard(frame.beforeFen, before, turn, enPassant))
        return false;

    const Square from = UciToSquare(frame.playedUci, 0);
    const Square to = UciToSquare(frame.playedUci, 2);
    if (!from.valid() || !to.valid())
        return false;

    const Piece moving = before[from.row][from.col];
    if (moving.type == PieceType::None)
        return false;
    if (before[to.row][to.col].type != PieceType::None)
        return true;

    return moving.type == PieceType::Pawn && from.col != to.col && to == enPassant;
}

bool ChessApp::WriteAnalysisMp4Attempt(
    const std::wstring& path,
    const FramePainter& painter,
    const std::vector<ExportFrame>& frames,
    int startFrame,
    int endFrame,
    int renderThreads,
    bool includeAudio,
    const ExportProgress& progress,
    bool& usedSynthesizedAudio,
    HRESULT& failureHr) const
{
    failureHr = S_OK;
    usedSynthesizedAudio = false;
    if (path.empty() || frames.empty())
    {
        failureHr = E_INVALIDARG;
        return false;
    }

    const UINT width = static_cast<UINT>(painter.Size().width());
    const UINT height = static_cast<UINT>(painter.Size().height());
    const UINT fps = static_cast<UINT>(ClampInt(mp4ExportFps_, 1, 120));
    const UINT bitrate = static_cast<UINT>(ClampInt(mp4ExportBitrateMbps_, 1, 200)) * 1000000u;
    startFrame = ClampInt(startFrame, 0, static_cast<int>(frames.size()) - 1);
    endFrame = ClampInt(endFrame, startFrame, static_cast<int>(frames.size()) - 1);
    const LONGLONG frameDuration = 10000000LL / std::max<UINT>(1, fps);

    static constexpr UINT kAudioSampleRate = 48000;
    static constexpr UINT kAudioChannels = 2;
    static constexpr UINT kAudioBitsPerSample = 16;
    static constexpr UINT kAudioBlockAlign = kAudioChannels * (kAudioBitsPerSample / 8u);
    static constexpr UINT kAudioAverageBytesPerSecond = kAudioSampleRate * kAudioBlockAlign;
    static constexpr UINT kAudioAacAverageBytesPerSecond = 24000; // 192 kbps AAC-LC.
    static constexpr LONGLONG kHundredNanosecondsPerSecond = 10000000LL;

    Mp4PcmClip moveClip;
    Mp4PcmClip captureClip;
    if (includeAudio)
    {
        const bool moveLoaded = LoadMp4PcmClip(
            AssetPath(L"sounds\\move.wav"), kAudioSampleRate, moveClip);
        const bool captureLoaded = LoadMp4PcmClip(
            AssetPath(L"sounds\\capture.wav"), kAudioSampleRate, captureClip);
        if (!moveLoaded)
            BuildFallbackMp4PcmClip(false, kAudioSampleRate, moveClip);
        if (!captureLoaded)
            BuildFallbackMp4PcmClip(true, kAudioSampleRate, captureClip);
        usedSynthesizedAudio = !moveLoaded || !captureLoaded;
    }

    HRESULT hr = MFStartup(MF_VERSION);
    if (FAILED(hr))
    {
        failureHr = hr;
        return false;
    }

    ComPtr<IMFAttributes> attributes;
    // WriteSample() waits when the encoder falls behind; otherwise every frame
    // painted ahead of it would pile up in memory.
    if (SUCCEEDED(MFCreateAttributes(attributes.GetAddressOf(), 1)))
        attributes->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE);

    ComPtr<IMFSinkWriter> writer;
    hr = MFCreateSinkWriterFromURL(path.c_str(), nullptr, attributes.Get(), writer.GetAddressOf());
    DWORD videoStreamIndex = 0;
    DWORD audioStreamIndex = 0;

    ComPtr<IMFMediaType> videoOutputType;
    if (SUCCEEDED(hr))
        hr = MFCreateMediaType(videoOutputType.GetAddressOf());
    if (SUCCEEDED(hr))
        hr = videoOutputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    if (SUCCEEDED(hr))
        hr = videoOutputType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264);
    if (SUCCEEDED(hr))
        hr = videoOutputType->SetUINT32(MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_High);
    if (SUCCEEDED(hr))
        hr = videoOutputType->SetUINT32(MF_MT_AVG_BITRATE, bitrate);
    if (SUCCEEDED(hr))
        hr = videoOutputType->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    if (SUCCEEDED(hr))
        hr = MFSetAttributeSize(videoOutputType.Get(), MF_MT_FRAME_SIZE, width, height);
    if (SUCCEEDED(hr))
        hr = MFSetAttributeRatio(videoOutputType.Get(), MF_MT_FRAME_RATE, fps, 1);
    if (SUCCEEDED(hr))
        hr = MFSetAttributeRatio(videoOutputType.Get(), MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
    if (SUCCEEDED(hr))
    {
        // HD players assume these colours. Without the note, the board would
        // come out slightly different from the one on screen.
        videoOutputType->SetUINT32(MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709);
        videoOutputType->SetUINT32(MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_709);
        videoOutputType->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709);
        videoOutputType->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235);
        hr = writer->AddStream(videoOutputType.Get(), &videoStreamIndex);
        if (FAILED(hr))
        {
            // A few older Media Foundation encoders reject an explicit High
            // profile even though they can still encode H.264. Keep quality
            // compatibility by retrying with the encoder-selected profile.
            videoOutputType->DeleteItem(MF_MT_MPEG2_PROFILE);
            hr = writer->AddStream(videoOutputType.Get(), &videoStreamIndex);
        }
    }

    ComPtr<IMFMediaType> audioOutputType;
    if (includeAudio && SUCCEEDED(hr))
        hr = MFCreateMediaType(audioOutputType.GetAddressOf());
    if (includeAudio && SUCCEEDED(hr))
        hr = audioOutputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
    if (includeAudio && SUCCEEDED(hr))
        hr = audioOutputType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_AAC);
    if (includeAudio && SUCCEEDED(hr))
        hr = audioOutputType->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, kAudioChannels);
    if (includeAudio && SUCCEEDED(hr))
        hr = audioOutputType->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, kAudioSampleRate);
    if (includeAudio && SUCCEEDED(hr))
        hr = audioOutputType->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, kAudioBitsPerSample);
    if (includeAudio && SUCCEEDED(hr))
        hr = audioOutputType->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, kAudioAacAverageBytesPerSecond);
    if (includeAudio && SUCCEEDED(hr))
        hr = audioOutputType->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 1);
    if (includeAudio && SUCCEEDED(hr))
        hr = audioOutputType->SetUINT32(MF_MT_AAC_PAYLOAD_TYPE, 0);
    if (includeAudio && SUCCEEDED(hr))
        hr = audioOutputType->SetUINT32(MF_MT_AAC_AUDIO_PROFILE_LEVEL_INDICATION, 0x29);
    if (includeAudio && SUCCEEDED(hr))
        hr = writer->AddStream(audioOutputType.Get(), &audioStreamIndex);

    ComPtr<IMFMediaType> videoInputType;
    if (SUCCEEDED(hr))
        hr = MFCreateMediaType(videoInputType.GetAddressOf());
    if (SUCCEEDED(hr))
        hr = videoInputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    if (SUCCEEDED(hr))
        hr = videoInputType->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
    if (SUCCEEDED(hr))
        hr = videoInputType->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive);
    if (SUCCEEDED(hr))
        hr = videoInputType->SetUINT32(MF_MT_ALL_SAMPLES_INDEPENDENT, TRUE);
    if (SUCCEEDED(hr))
        hr = videoInputType->SetUINT32(MF_MT_FIXED_SIZE_SAMPLES, TRUE);
    if (SUCCEEDED(hr))
        hr = videoInputType->SetUINT32(MF_MT_SAMPLE_SIZE, width * height * 4u);
    if (SUCCEEDED(hr))
        hr = videoInputType->SetUINT32(MF_MT_DEFAULT_STRIDE, width * 4u); // positive = top-down
    if (SUCCEEDED(hr))
        hr = MFSetAttributeSize(videoInputType.Get(), MF_MT_FRAME_SIZE, width, height);
    if (SUCCEEDED(hr))
        hr = MFSetAttributeRatio(videoInputType.Get(), MF_MT_FRAME_RATE, fps, 1);
    if (SUCCEEDED(hr))
        hr = MFSetAttributeRatio(videoInputType.Get(), MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
    if (SUCCEEDED(hr))
        hr = writer->SetInputMediaType(videoStreamIndex, videoInputType.Get(), nullptr);

    ComPtr<IMFMediaType> audioInputType;
    if (includeAudio && SUCCEEDED(hr))
        hr = MFCreateMediaType(audioInputType.GetAddressOf());
    if (includeAudio && SUCCEEDED(hr))
        hr = audioInputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
    if (includeAudio && SUCCEEDED(hr))
        hr = audioInputType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
    if (includeAudio && SUCCEEDED(hr))
        hr = audioInputType->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, kAudioChannels);
    if (includeAudio && SUCCEEDED(hr))
        hr = audioInputType->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, kAudioSampleRate);
    if (includeAudio && SUCCEEDED(hr))
        hr = audioInputType->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, kAudioBitsPerSample);
    if (includeAudio && SUCCEEDED(hr))
        hr = audioInputType->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, kAudioBlockAlign);
    if (includeAudio && SUCCEEDED(hr))
        hr = audioInputType->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, kAudioAverageBytesPerSecond);
    if (includeAudio && SUCCEEDED(hr))
        hr = audioInputType->SetUINT32(MF_MT_ALL_SAMPLES_INDEPENDENT, TRUE);
    if (includeAudio && SUCCEEDED(hr))
        hr = writer->SetInputMediaType(audioStreamIndex, audioInputType.Get(), nullptr);

    if (SUCCEEDED(hr))
        hr = writer->BeginWriting();

    LONGLONG videoSampleTime = 0;
    LONGLONG audioSampleCursor = 0;
    std::vector<Mp4AudioEvent> activeAudioEvents;
    std::vector<int32_t> audioMix;
    std::vector<int16_t> audioPcm;

    static constexpr LONGLONG kAudioChunkFrames = 1024;

    auto writeAudioUntilSample = [&](LONGLONG targetSample, bool forcePartialChunk) -> HRESULT {
        if (!includeAudio)
            return S_OK;

        targetSample = std::max<LONGLONG>(0, targetSample);
        while (audioSampleCursor < targetSample)
        {
            const LONGLONG available = targetSample - audioSampleCursor;
            if (!forcePartialChunk && available < kAudioChunkFrames)
                break;
            const LONGLONG chunkFrames64 = std::min(kAudioChunkFrames, available);
            if (chunkFrames64 <= 0)
                break;
            const size_t chunkFrames = static_cast<size_t>(chunkFrames64);

            audioMix.assign(chunkFrames * kAudioChannels, 0);
            const LONGLONG chunkStart = audioSampleCursor;
            const LONGLONG chunkEnd = audioSampleCursor + chunkFrames64;
            for (const Mp4AudioEvent& event : activeAudioEvents)
            {
                if (!event.clip || !event.clip->valid())
                    continue;
                const LONGLONG eventEnd = event.startSample +
                    static_cast<LONGLONG>(event.clip->FrameCount());
                const LONGLONG overlapStart = std::max(chunkStart, event.startSample);
                const LONGLONG overlapEnd = std::min(chunkEnd, eventEnd);
                if (overlapStart >= overlapEnd)
                    continue;

                for (LONGLONG sampleIndex = overlapStart; sampleIndex < overlapEnd; ++sampleIndex)
                {
                    const size_t destinationFrame = static_cast<size_t>(sampleIndex - chunkStart);
                    const size_t sourceFrame = static_cast<size_t>(sampleIndex - event.startSample);
                    audioMix[destinationFrame * 2u + 0u] += event.clip->stereoSamples[sourceFrame * 2u + 0u];
                    audioMix[destinationFrame * 2u + 1u] += event.clip->stereoSamples[sourceFrame * 2u + 1u];
                }
            }

            audioPcm.resize(chunkFrames * kAudioChannels);
            for (size_t i = 0; i < audioPcm.size(); ++i)
            {
                const int32_t clamped = std::max<int32_t>(
                    std::numeric_limits<int16_t>::min(),
                    std::min<int32_t>(std::numeric_limits<int16_t>::max(), audioMix[i]));
                audioPcm[i] = static_cast<int16_t>(clamped);
            }

            ComPtr<IMFMediaBuffer> audioBuffer;
            const DWORD audioBytes = static_cast<DWORD>(audioPcm.size() * sizeof(int16_t));
            HRESULT audioHr = MFCreateMemoryBuffer(audioBytes, audioBuffer.GetAddressOf());
            BYTE* destination = nullptr;
            if (SUCCEEDED(audioHr))
                audioHr = audioBuffer->Lock(&destination, nullptr, nullptr);
            if (SUCCEEDED(audioHr))
            {
                memcpy(destination, audioPcm.data(), audioBytes);
                audioBuffer->Unlock();
                audioHr = audioBuffer->SetCurrentLength(audioBytes);
            }
            if (FAILED(audioHr))
                return audioHr;

            const LONGLONG audioTime =
                audioSampleCursor * kHundredNanosecondsPerSecond / kAudioSampleRate;
            const LONGLONG audioEndTime =
                (audioSampleCursor + chunkFrames64) * kHundredNanosecondsPerSecond / kAudioSampleRate;
            audioHr = WriteMp4Sample(
                writer.Get(),
                audioStreamIndex,
                audioBuffer.Get(),
                audioTime,
                std::max<LONGLONG>(1, audioEndTime - audioTime));
            if (FAILED(audioHr))
                return audioHr;

            audioSampleCursor += chunkFrames64;
            activeAudioEvents.erase(
                std::remove_if(
                    activeAudioEvents.begin(),
                    activeAudioEvents.end(),
                    [&](const Mp4AudioEvent& event) {
                        return !event.clip ||
                            event.startSample + static_cast<LONGLONG>(event.clip->FrameCount()) <= audioSampleCursor;
                    }),
                activeAudioEvents.end());
        }

        return S_OK;
        };

    auto writeAudioUntil = [&](LONGLONG targetTime, bool forcePartialChunk) -> HRESULT {
        const LONGLONG targetSample = targetTime <= 0
            ? 0
            : (targetTime * kAudioSampleRate + kHundredNanosecondsPerSecond - 1) /
            kHundredNanosecondsPerSecond;
        return writeAudioUntilSample(targetSample, forcePartialChunk);
        };

    FramePipeline pipeline(painter, frames, startFrame, endFrame, renderThreads);
    for (int frameIndex = startFrame; SUCCEEDED(hr) && frameIndex <= endFrame; ++frameIndex)
    {
        if (!progress(frameIndex - startFrame))
        {
            hr = E_ABORT;
            break;
        }
        ComPtr<IMFMediaBuffer> frameBuffer;
        hr = CreateMp4FrameBuffer(pipeline.Next(), frameBuffer);
        if (FAILED(hr))
            break;

        const ExportFrame& frame = frames[static_cast<size_t>(frameIndex)];
        if (includeAudio && !frame.playedUci.empty())
        {
            const Mp4PcmClip* clip = ExportFrameMoveWasCapture(frame) ? &captureClip : &moveClip;
            const LONGLONG startSample = (videoSampleTime * kAudioSampleRate + kHundredNanosecondsPerSecond / 2) / kHundredNanosecondsPerSecond;
            activeAudioEvents.push_back(Mp4AudioEvent{ startSample, clip });
        }

        const int holdMs = Mp4HoldMillisecondsForFrame(frames, frameIndex, startFrame, endFrame);
        const int repeatFrames = frame.repeatFrames > 0
            ? frame.repeatFrames
            : std::max(1, static_cast<int>(std::lround(static_cast<double>(holdMs) * fps / 1000.0)));
        for (int repeat = 0; repeat < repeatFrames && SUCCEEDED(hr); ++repeat)
        {
            hr = WriteMp4Sample(writer.Get(), videoStreamIndex, frameBuffer.Get(), videoSampleTime, frameDuration);
            videoSampleTime += frameDuration;
            if (SUCCEEDED(hr) && includeAudio)
                hr = writeAudioUntil(videoSampleTime, false);
        }
    }

    if (SUCCEEDED(hr) && includeAudio)
    {
        // The Windows AAC encoder consumes PCM in 1024-sample access units.
        // Pad the tail with silence to a complete AAC block so very short
        // exports and non-integral frame durations never end on a partial unit.
        const LONGLONG exactTargetSample = videoSampleTime <= 0
            ? 0
            : (videoSampleTime * kAudioSampleRate + kHundredNanosecondsPerSecond - 1) /
            kHundredNanosecondsPerSecond;
        const LONGLONG paddedTargetSample = std::max<LONGLONG>(
            kAudioChunkFrames * 3,
            ((exactTargetSample + kAudioChunkFrames - 1) / kAudioChunkFrames) *
            kAudioChunkFrames);
        hr = writeAudioUntilSample(paddedTargetSample, true);
    }
    if (SUCCEEDED(hr))
        hr = writer->Finalize();
    writer.Reset();
    MFShutdown();

    if (FAILED(hr))
    {
        DeleteFileW(path.c_str());
        failureHr = hr;
        return false;
    }
    return true;
}

ChessApp::Mp4WriteResult ChessApp::WriteAnalysisMp4(const std::wstring& path, const FramePainter& painter, const std::vector<ExportFrame>& frames,
    int startFrame, int endFrame, int renderThreads, const ExportProgress& progress) const
{
    Mp4WriteResult result;
    bool synthesized = false;
    if (mp4ExportIncludeAudio_)
    {
        result.ok = WriteAnalysisMp4Attempt(path, painter, frames, startFrame, endFrame, renderThreads, true, progress, synthesized, result.failureHr);
        if (result.ok || result.failureHr == E_ABORT)
            return result;
        // Some Windows editions come without the AAC encoder. A video without
        // sound is better than none.
        result.soundMissing = true;
    }
    result.ok = WriteAnalysisMp4Attempt(path, painter, frames, startFrame, endFrame, renderThreads, false, progress, synthesized, result.failureHr);
    return result;
}

bool ChessApp::AppendPgnMetadataToMp4(const std::wstring& mp4Path, const std::string& pgn)
{
    if (mp4Path.empty() || pgn.empty())
        return false;

    // ISO BMFF permits unknown top-level uuid boxes.  Players safely ignore
    // this box, while DirectXChess can preserve the same PGN payload that the
    // GIF exporter stores in a comment extension.
    const std::string payload = "DIRECTXCHESS_PGN_V1\n" + pgn;
    constexpr size_t kHeaderBytes = 4u + 4u + 16u;
    if (payload.size() > static_cast<size_t>(std::numeric_limits<uint32_t>::max()) - kHeaderBytes)
        return false;

    const uint32_t boxSize = static_cast<uint32_t>(kHeaderBytes + payload.size());
    const BYTE uuid[16] = {
        0x44, 0x58, 0x43, 0x48, 0x45, 0x53, 0x53, 0x50,
        0x47, 0x4E, 0x4D, 0x45, 0x54, 0x41, 0x30, 0x31
    };

    FILE* out = nullptr;
    _wfopen_s(&out, mp4Path.c_str(), L"ab");
    if (!out)
        return false;

    const BYTE sizeBytes[4] = {
        static_cast<BYTE>((boxSize >> 24) & 0xFFu),
        static_cast<BYTE>((boxSize >> 16) & 0xFFu),
        static_cast<BYTE>((boxSize >> 8) & 0xFFu),
        static_cast<BYTE>(boxSize & 0xFFu)
    };
    const bool ok =
        fwrite(sizeBytes, 1, sizeof(sizeBytes), out) == sizeof(sizeBytes) &&
        fwrite("uuid", 1, 4, out) == 4 &&
        fwrite(uuid, 1, sizeof(uuid), out) == sizeof(uuid) &&
        fwrite(payload.data(), 1, payload.size(), out) == payload.size();
    fclose(out);
    return ok;
}

bool ChessApp::ExportMp4(const std::wstring& path)
{
    std::vector<ExportFrame> frames = BuildExportFrames();
    ExportScene scene = BuildExportScene(frames);
    scene.evalBar = scene.evalBar && mp4ExportShowEvalBar_;
    scene.graph = scene.graph && mp4ExportShowEvalGraph_;
    scene.moveList = scene.moveList && mp4ExportShowMoveList_;
    scene.counts = scene.counts && mp4ExportShowQualitySummary_;
    scene.accuracy = scene.accuracy && mp4ExportShowEloAccuracy_;
    if (!mp4ExportShowLines_)
        scene.lineRows = 0;
    scene.boardScale = ClampInt(mp4ExportBoardScalePercent_, 60, 120) / 100.0;
    if (!mp4ExportShowArrows_)
    {
        for (ExportFrame& frame : frames)
            frame.hasArrow = false;
    }

    BestLineStats bestLines;
    if (mp4ExportShowBrilliantPathway_)
        bestLines = InsertBestLines(frames);
    AddExportAnimation(frames, mp4ExportPieceAnimations_, mp4ExportSmoothEval_, ExportSlideSteps(mp4ExportFps_, mp4ExportPlaybackSpeed_), 1);

    const int maxPly = static_cast<int>(history_.size());
    const int startPly = ClampInt(mp4ExportStartPly_, 0, maxPly);
    const int endPly = ClampInt(mp4ExportEndPly_ < 0 ? maxPly : mp4ExportEndPly_, startPly, maxPly);
    int startFrame = ExportStartFrameForPly(frames, startPly);
    int endFrame = std::max(startFrame, ExportEndFrameForPly(frames, endPly));
    const ExportMomentStats moments = InsertExportMoments(frames, startFrame, endFrame, startPly, endPly);

    const AppView::BoardLook look = view_->CurrentBoardLook();
    const QSize size = mp4ExportYoutubeShorts_ ? QSize(1080, 1920)
        : QSize(std::max(1280, mp4ExportWidth_ & ~1), std::max(720, mp4ExportHeight_ & ~1));
    const FramePainter painter(scene, look.pieces, look.icons,
        size.height() > size.width() ? FramePainter::Layout::Tall : FramePainter::Layout::Wide, size);
    const std::string pgn = mp4ExportEmbedPgn_ ? BuildPgnText() : std::string();
    const int threads = ReadExportThreadCount();
    Mp4WriteResult result;
    RunExport(QStringLiteral("MP4 export"), endFrame - startFrame + 1, [&](const ExportProgress& progress) {
        result = WriteAnalysisMp4(path, painter, frames, startFrame, endFrame, threads, progress);
        return result.ok;
        });

    if (result.ok)
    {
        const bool embedded = pgn.empty() || AppendPgnMetadataToMp4(path, pgn);
        engineStatusText_ = L"Saved " + ExportFileSummary(path) + L": " + std::to_wstring(endPly - startPly) + (endPly - startPly == 1 ? L" move, " : L" moves, ") +
            std::to_wstring(size.width()) + L"\u00D7" + std::to_wstring(size.height()) + L", " + std::to_wstring(ClampInt(mp4ExportFps_, 1, 120)) + L" fps";
        if (bestLines.shown > 0)
            engineStatusText_ += L", " + std::to_wstring(bestLines.shown) + (bestLines.shown == 1 ? L" best line played out" : L" best lines played out");
        if (moments.findMoveOutsideRange)
            engineStatusText_ += L". Guess-the-move was left out: that move is not in the exported range";
        if (moments.resultUnavailable)
            engineStatusText_ += L". The result screen was left out: the export does not end with a finished game";
        if (result.soundMissing)
            engineStatusText_ += L". There is no sound: Windows has no AAC encoder";
        if (!embedded)
            engineStatusText_ += L". The PGN could not be embedded";
    }
    else if (result.failureHr == E_ABORT)
        engineStatusText_ = L"MP4 export cancelled";
    else
    {
        wchar_t code[32]{};
        swprintf_s(code, L"0x%08X", static_cast<unsigned int>(result.failureHr));
        engineStatusText_ = L"The MP4 could not be written (Media Foundation error " + std::wstring(code) + L")";
    }
    UpdateGameStatus();
    RequestRepaint();
    return result.ok;
}

void ChessApp::ExportMp4ToFileDialog()
{
    if (optionsPopupKind_ == OptionsPopupKind::Mp4Export)
        CommitMp4ExportPopupState(false);
    wchar_t path[MAX_PATH] = L"game-analysis.mp4";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = MainWindowHandle();
    ofn.lpstrFilter = L"MP4 video files (*.mp4)\0*.mp4\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = L"mp4";
    if (GetSaveFileNameW(&ofn))
        ExportMp4(path);
}
