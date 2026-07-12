#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <d2d1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <mmsystem.h>
#include <dsound.h>
#include <wrl/client.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cctype>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <deque>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <random>
#include <limits>
#include <unordered_map>
#include <memory>
#include <iterator>
#include <ctime>
#include <utility>
#undef small

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "Comdlg32.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "Winmm.lib")
#pragma comment(lib, "dsound.lib")
#pragma comment(lib, "dxguid.lib")
#pragma comment(lib, "Ws2_32.lib")
#pragma comment(lib, "Msimg32.lib")
#pragma comment(lib, "Ole32.lib")

using Microsoft::WRL::ComPtr;

static constexpr const char* kRemotePlayBuild = "HumanBotStartupReadyBeforeName_v70_20260706";

#define HR_CHECK(x) do { HRESULT _hr = (x); if (FAILED(_hr)) return _hr; } while (0)

static constexpr UINT WM_STOCKFISH_MOVE = WM_APP + 100;
static constexpr UINT WM_UCI_LOG_UPDATED = WM_APP + 101;
static constexpr UINT WM_DEFER_ANALYSIS_RESTART = WM_APP + 106;
static constexpr UINT WM_ANALYSIS_DONE = WM_APP + 102;
static constexpr UINT WM_REMOTE_HTTP = WM_APP + 103;
static constexpr UINT WM_DEFER_ENGINE_START = WM_APP + 104;
static constexpr UINT WM_PGN_ANALYSIS_IDLE = WM_APP + 105;
static constexpr UINT WM_STARTUP_ENGINE_READY = WM_APP + 107;
static constexpr UINT WM_STARTUP_ENGINE_DONE = WM_APP + 108;
static constexpr UINT WM_STARTUP_SLOT_READY = WM_APP + 109;

static constexpr int ID_ELO_EDIT = 1001;
static constexpr int ID_MAX_STRENGTH_CHECK = 1002;
static constexpr int ID_DEPTH_EDIT = 1003;
static constexpr int ID_PLAY_WHITE_RADIO = 1004;
static constexpr int ID_PLAY_BLACK_RADIO = 1005;
static constexpr int ID_LOAD_PGN_BUTTON = 1006;
static constexpr int ID_COPY_PGN_BUTTON = 1007;
static constexpr int ID_SAVE_PGN_BUTTON = 1008;
static constexpr int ID_PREV_MOVE_BUTTON = 1009;
static constexpr int ID_NEXT_MOVE_BUTTON = 1010;
static constexpr int ID_FIRST_MOVE_BUTTON = 1024;
static constexpr int ID_LAST_MOVE_BUTTON = 1025;
static constexpr int ID_MODE_PLAY_STOCKFISH_RADIO = 1011;
static constexpr int ID_MODE_ANALYZE_POSITION_RADIO = 1012;
static constexpr int ID_SHOW_LINES_CHECK = 1013;
static constexpr int ID_PASTE_PGN_BUTTON = 1014;
static constexpr int ID_PRIMARY_ENGINE_COMBO = 1015;
static constexpr int ID_SECONDARY_ENGINE_COMBO = 1016;
static constexpr int ID_SECONDARY_ELO_EDIT = 1017;
static constexpr int ID_SECONDARY_MAX_STRENGTH_CHECK = 1018;
static constexpr int ID_SECONDARY_DEPTH_EDIT = 1019;
static constexpr int ID_SECONDARY_USE_ANALYSIS_CHECK = 1020;
static constexpr int ID_MODE_ENGINE_VS_ENGINE_RADIO = 1021;
static constexpr int ID_MODE_NO_OPERATION_RADIO = 1022;
static constexpr int ID_EVALUATE_MOVES_CHECK = 1023;
static constexpr int ID_SWAP_ENGINE_SIDES_BUTTON = 1026;
static constexpr int ID_SOUND_TOGGLE_BUTTON = 1027;
static constexpr int ID_LINES_COUNT_EDIT = 1028;
static constexpr int ID_FULL_CONTINUOUS_ANALYSIS_CHECK = 1029;
static constexpr int ID_MODE_REMOTE_PLAY_RADIO = 1030;
static constexpr int ID_REMOTE_EVAL_CHECK = 1031;
static constexpr int ID_REMOTE_PLAY_AS_ENGINE_CHECK = 1032;
static constexpr int ID_ENGINE_TIMEOUT_EDIT = 1033;
static constexpr int ID_DRAWS_CHECK = 1034;
static constexpr int ID_CANCEL_ANALYSIS_BUTTON = 1035;
static constexpr int ID_CANCEL_PLAY_ENGINE_BUTTON = 1036;
static constexpr int ID_ENGINE_THREADS_EDIT = 1037;
static constexpr int ID_DEPTH_DOWN_BUTTON = 1038;
static constexpr int ID_DEPTH_UP_BUTTON = 1039;
static constexpr int ID_SECONDARY_DEPTH_DOWN_BUTTON = 1040;
static constexpr int ID_SECONDARY_DEPTH_UP_BUTTON = 1041;
static constexpr int ID_ENGINE_THREADS_DOWN_BUTTON = 1042;
static constexpr int ID_ENGINE_THREADS_UP_BUTTON = 1043;
static constexpr int ID_UCI_CONFIG_SWITCH_BUTTON = 1044;
static constexpr int ID_UCI_CONFIG_SAVE_BUTTON = 1045;
static constexpr int ID_UCI_CONFIG_EDIT = 1046;
static constexpr int ID_CLOCK_EDIT = 1047;
static constexpr int ID_FIXED_DEPTH_ANALYSIS_CHECK = 1048;
static constexpr int ID_HUMAN_MOVE_CHECK = 1049;
static constexpr int ID_HUMAN_ELO_EDIT = 1050;
static constexpr int ID_HUMAN_TIME_CHECK = 1051;
static constexpr int ID_HUMAN_DEPTH_OFFSET_EDIT = 1052;
static constexpr int ID_HUMAN_DEPTH_OFFSET_DOWN_BUTTON = 1053;
static constexpr int ID_HUMAN_DEPTH_OFFSET_UP_BUTTON = 1054;
static constexpr int ID_INSTANT_REPLY_CHECK = 1055;
static constexpr int ID_RANDOMIZE_LINES_CHECK = 1056;
static constexpr int ID_PRIMARY_CUSTOM_SCROLL = 1057;
static constexpr int ID_SECONDARY_CUSTOM_SCROLL = 1058;
static constexpr int ID_MOVE_DELAY_EDIT = 1059;
static constexpr int ID_EXPORT_GIF_BUTTON = 1060;
static constexpr int ID_LOAD_GIF_BUTTON = 1061;
static constexpr int ID_PRIMARY_CUSTOM_OPTION_EDIT_BASE = 1100;
static constexpr int ID_SECONDARY_CUSTOM_OPTION_EDIT_BASE = 1120;
static constexpr int kHumanTimeBucketMultiplierCount = 5;
static constexpr int kHumanTimeSkipCheckCount = 7;
static constexpr int kHumanTimeThresholdEditCount = 4;
static constexpr int kInstantReplyConditionCount = 5;
static constexpr int ID_HUMAN_TIME_MULTIPLIER_EDIT_BASE = 1300;
static constexpr int ID_HUMAN_TIME_MULTIPLIER_MAX_EDIT_BASE = 1310;
static constexpr int ID_HUMAN_TIME_THRESHOLD_EDIT_BASE = 1320;
static constexpr int ID_HUMAN_TIME_SKIP_CHECK_BASE = 1340;
static constexpr int ID_INSTANT_REPLY_CONDITION_CHECK_BASE = 1360;
static constexpr int kGifExportSettingEditCount = 7;
static constexpr int ID_GIF_EXPORT_SETTING_EDIT_BASE = 1380;
static constexpr int ID_GIF_EXPORT_USE_ASSET_PIECES_CHECK = 1390;
static constexpr int ID_GIF_EXPORT_EVALUATE_POSITION_CHECK = 1391;
static constexpr int ID_GIF_EXPORT_SHOW_LINES_CHECK = 1392;
static constexpr int ID_GIF_EXPORT_EMBED_PGN_CHECK = 1393;
static constexpr int ID_GIF_EXPORT_SHOW_ELO_ACCURACY_CHECK = 1394;
static constexpr int kMaxCustomOptionInputs = 12;
static constexpr int kVisibleCustomOptionRows = 4;
static constexpr int kCustomOptionLabelFontMinPx = 7;
static constexpr int kCustomOptionLabelFontMaxPx = 12;
static constexpr int kCustomOptionLabelFontCount = kCustomOptionLabelFontMaxPx - kCustomOptionLabelFontMinPx + 1;
static constexpr DWORD kUciEngineLoadTimeoutMs = 15000;

static constexpr int ID_EDIT_EMPTY = 1200;
static constexpr int ID_EDIT_WHITE_KING = 1201;
static constexpr int ID_EDIT_WHITE_QUEEN = 1202;
static constexpr int ID_EDIT_WHITE_ROOK = 1203;
static constexpr int ID_EDIT_WHITE_BISHOP = 1204;
static constexpr int ID_EDIT_WHITE_KNIGHT = 1205;
static constexpr int ID_EDIT_WHITE_PAWN = 1206;
static constexpr int ID_EDIT_BLACK_KING = 1211;
static constexpr int ID_EDIT_BLACK_QUEEN = 1212;
static constexpr int ID_EDIT_BLACK_ROOK = 1213;
static constexpr int ID_EDIT_BLACK_BISHOP = 1214;
static constexpr int ID_EDIT_BLACK_KNIGHT = 1215;
static constexpr int ID_EDIT_BLACK_PAWN = 1216;
static constexpr int ID_EDIT_CLEAR_BOARD = 1217;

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

static DebugLogBuffer g_debugLog;
static HWND g_debugNotifyHwnd = nullptr;
static std::mutex g_debugLogFileMutex;

static void AddDebugLogLine(const std::string& line)
{
    g_debugLog.Add(line);

    {
        std::lock_guard<std::mutex> lock(g_debugLogFileMutex);
        std::ofstream log("DirectXChess_stockfish_uci.log", std::ios::app);
        if (log)
            log << line << '\n';
    }

    HWND notify = g_debugNotifyHwnd;
    if (notify && IsWindow(notify))
        PostMessageW(notify, WM_UCI_LOG_UPDATED, 0, 0);
    else if (notify)
        g_debugNotifyHwnd = nullptr;
}

static int ClampInt(int value, int low, int high)
{
    return std::max(low, std::min(high, value));
}

static std::string WideToUtf8(const std::wstring& value)
{
    if (value.empty())
        return {};

    const int bytes = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (bytes <= 1)
        return {};

    std::string out(static_cast<size_t>(bytes - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, out.data(), bytes, nullptr, nullptr);
    return out;
}


static std::wstring Utf8ToWide(const std::string& value)
{
    if (value.empty())
        return {};

    const int chars = MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, nullptr, 0);
    if (chars <= 1)
        return {};

    std::wstring out(static_cast<size_t>(chars - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, out.data(), chars);
    return out;
}

static std::string TrimAscii(const std::string& text)
{
    size_t first = 0;
    while (first < text.size() && std::isspace(static_cast<unsigned char>(text[first])))
        ++first;
    size_t last = text.size();
    while (last > first && std::isspace(static_cast<unsigned char>(text[last - 1])))
        --last;
    return text.substr(first, last - first);
}

static std::string ReadUtf8TextFile(const std::wstring& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
        return {};

    std::ostringstream stream;
    stream << file.rdbuf();
    return stream.str();
}

static bool WriteUtf8TextFile(const std::wstring& path, const std::string& text)
{
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file)
        return false;

    file.write(text.data(), static_cast<std::streamsize>(text.size()));
    return !!file;
}

static std::vector<std::pair<std::string, std::string>> ParseUciConfigText(const std::string& text)
{
    std::vector<std::pair<std::string, std::string>> options;
    std::istringstream input(text);
    std::string line;

    while (std::getline(input, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        line = TrimAscii(line);
        if (line.empty())
            continue;
        if (line[0] == '#')
            continue;
        if (line.rfind("//", 0) == 0)
            continue;

        const size_t equals = line.find('=');
        std::string name = equals == std::string::npos ? line : line.substr(0, equals);
        std::string value = equals == std::string::npos ? std::string{} : line.substr(equals + 1);
        name = TrimAscii(name);
        value = TrimAscii(value);

        if (!name.empty())
            options.push_back({ name, value });
    }

    return options;
}

static bool IsStockfishErrorLine(const std::string& line)
{
    std::string lower = line;
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
        });

    return lower.find("critical") != std::string::npos ||
        lower.find("error") != std::string::npos ||
        lower.find("invalid fen") != std::string::npos ||
        lower.find("invalid position") != std::string::npos ||
        lower.find("unknown command") != std::string::npos;
}

static bool FileExists(const std::wstring& path)
{
    const DWORD attrs = GetFileAttributesW(path.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
}

static std::wstring DirectoryOf(const std::wstring& path)
{
    const size_t slash = path.find_last_of(L"\\/");
    if (slash == std::wstring::npos)
        return L".";
    return path.substr(0, slash);
}

static std::wstring FileNameOf(const std::wstring& path)
{
    const size_t slash = path.find_last_of(L"\\/");
    if (slash == std::wstring::npos)
        return path;
    return path.substr(slash + 1);
}

class CachedDirectSound
{
public:
    bool Load(IDirectSound8* device, const std::wstring& path)
    {
        buffer_.Reset();
        active_.clear();
        directSound_ = device;

        if (!device)
            return false;

        std::ifstream file(path, std::ios::binary);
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

    void Play()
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

private:
    void CleanupFinished()
    {
        active_.erase(std::remove_if(active_.begin(), active_.end(), [](const ComPtr<IDirectSoundBuffer>& buffer) {
            DWORD status = 0;
            if (!buffer || FAILED(buffer->GetStatus(&status)))
                return true;
            return (status & DSBSTATUS_PLAYING) == 0;
            }), active_.end());
    }

    IDirectSound8* directSound_ = nullptr;
    ComPtr<IDirectSoundBuffer> buffer_;
    std::vector<ComPtr<IDirectSoundBuffer>> active_;
};

struct EngineSettings
{
    int elo = 0;
    bool maximumStrength = true;
    int depth = 14;
    int timeoutMs = 0;
    int threads = 4;
    bool clockEnabled = false;
    int whiteTimeMs = 0;
    int blackTimeMs = 0;
    bool humanClockEnabled = false;
    int humanWhiteTimeMs = 0;
    int humanBlackTimeMs = 0;
    bool retryLowerDepth = false;
    bool humanMove = false;
    bool humanTime = false;
    bool instantReply = false;
    int moveDelayMs = 0;
    std::array<double, kHumanTimeBucketMultiplierCount> humanTimeBucketMultipliers = { 1.0, 1.0, 1.0, 1.0, 1.0 };
    std::array<double, kHumanTimeBucketMultiplierCount> humanTimeBucketMultiplierMaxes = { 0.0, 0.0, 0.0, 0.0, 0.0 };
    std::array<bool, kHumanTimeSkipCheckCount> humanTimeSkipChecks = { true, true, true, true, true, true, true };
    int humanTimeOpeningHalfMoveLimit = 6;
    int humanTimePieceCountSkipThreshold = 14;
    int humanTimeOwnClockSkipMs = 15000;
    int humanTimeOpponentClockSkipMs = 15000;
    std::array<bool, kInstantReplyConditionCount> instantReplyConditions = { true, true, true, true, true };
    bool randomizeLines = false;
    int randomizeLineCount = 1;
    std::string eloOptionName = "UCI_Elo";
    int humanElo = 2400;
    int humanDepthOffset = 0;
};

struct GifPieceSprite
{
    UINT width = 0;
    UINT height = 0;
    std::vector<BYTE> pixels;

    bool valid() const
    {
        return width > 0 && height > 0 && pixels.size() >= static_cast<size_t>(width) * static_cast<size_t>(height) * 4u;
    }
};

struct CustomUciOption
{
    std::string name;
    std::string type;
    std::string defaultValue;
};

struct EngineCandidate
{
    std::wstring path;
    std::wstring displayName;
    bool hasEloRange = false;
    int eloMin = 0;
    int eloMax = 0;
    std::string eloOptionName = "UCI_Elo";
    std::vector<CustomUciOption> customOptions;
    bool startupReady = true;
};

static bool SamePathNoCase(const std::wstring& a, const std::wstring& b)
{
    return _wcsicmp(a.c_str(), b.c_str()) == 0;
}

static std::wstring BaseFileName(const std::wstring& path)
{
    const size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? path : path.substr(slash + 1);
}

static std::wstring StripExeExtension(const std::wstring& name)
{
    if (name.size() >= 4 && _wcsicmp(name.c_str() + name.size() - 4, L".exe") == 0)
        return name.substr(0, name.size() - 4);
    return name;
}

static int PositiveSearchDepth(int depth)
{
    return std::max(1, depth);
}

static bool TryParseUciOptionLineParts(const std::string& line, std::string& name, std::string& type, std::string& defaultValue)
{
    name.clear();
    type.clear();
    defaultValue.clear();

    const std::string prefix = "option name ";
    const size_t nameStart = line.find(prefix);
    if (nameStart != 0)
        return false;

    const size_t typePos = line.find(" type ", prefix.size());
    if (typePos == std::string::npos)
        return false;

    name = TrimAscii(line.substr(prefix.size(), typePos - prefix.size()));

    const size_t typeValueStart = typePos + 6;
    size_t typeEnd = line.find(' ', typeValueStart);
    if (typeEnd == std::string::npos)
        typeEnd = line.size();
    type = TrimAscii(line.substr(typeValueStart, typeEnd - typeValueStart));

    const size_t defaultPos = line.find(" default ");
    if (defaultPos != std::string::npos)
    {
        const size_t valueStart = defaultPos + 9;
        size_t valueEnd = line.size();
        for (const char* marker : { " min ", " max ", " var " })
        {
            const size_t markerPos = line.find(marker, valueStart);
            if (markerPos != std::string::npos)
                valueEnd = std::min(valueEnd, markerPos);
        }
        defaultValue = TrimAscii(line.substr(valueStart, valueEnd - valueStart));
    }

    return !name.empty() && !type.empty();
}

static bool IsKnownAutomatedUciOptionName(const std::string& name)
{
    std::string lower;
    lower.reserve(name.size());
    for (char ch : name)
        lower.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));

    return lower == "uci_limitstrength" ||
        lower == "uci_elo" ||
        lower == "elo" ||
        lower == "threads" ||
        lower == "multipv" ||
        lower == "hash" ||
        lower == "ponder" ||
        lower == "debug log file" ||
        lower == "nodestime" ||
        lower == "uci_chess960" ||
        lower == "uci_analysemode" ||
        lower == "syzygypath" ||
        lower == "syzygyprobe depth" ||
        lower == "syzygy50moverule" ||
        lower == "move overhead" ||
        lower == "slow mover" ||
        lower == "minimum thinking time" ||
        lower == "skill level";
}

static bool TryParseUciEloRangeLine(const std::string& line, int& minElo, int& maxElo, std::string& eloOptionName)
{
    std::string name;
    std::string type;
    std::string defaultValue;
    if (!TryParseUciOptionLineParts(line, name, type, defaultValue))
        return false;

    if (name != "UCI_Elo" && name != "Elo")
        return false;
    if (type != "spin")
        return false;

    std::istringstream stream(line);
    std::string token;
    bool sawMin = false;
    bool sawMax = false;
    bool sawDefault = false;
    int parsedMin = minElo;
    int parsedMax = maxElo;
    int parsedDefault = minElo;

    while (stream >> token)
    {
        if (token == "default")
        {
            int value = 0;
            if (stream >> value)
            {
                parsedDefault = value;
                sawDefault = true;
            }
        }
        else if (token == "min")
        {
            int value = 0;
            if (stream >> value)
            {
                parsedMin = value;
                sawMin = true;
            }
        }
        else if (token == "max")
        {
            int value = 0;
            if (stream >> value)
            {
                parsedMax = value;
                sawMax = true;
            }
        }
    }

    if (!sawMin && sawDefault)
        parsedMin = parsedDefault;
    if (!sawMax)
        return false;
    if (parsedMin > parsedMax)
        std::swap(parsedMin, parsedMax);

    minElo = parsedMin;
    maxElo = parsedMax;
    eloOptionName = name;
    return true;
}

static bool TryParseCustomUciOptionLine(const std::string& line, CustomUciOption& out)
{
    std::string name;
    std::string type;
    std::string defaultValue;
    if (!TryParseUciOptionLineParts(line, name, type, defaultValue))
        return false;

    if (IsKnownAutomatedUciOptionName(name))
        return false;
    if (type == "button")
        return false;
    if (type != "spin" && type != "string" && type != "check" && type != "combo")
        return false;

    out.name = name;
    out.type = type;
    out.defaultValue = defaultValue;
    return true;
}

static bool ReadPipeAvailable(HANDLE pipe, std::string& out)
{
    DWORD available = 0;
    if (!PeekNamedPipe(pipe, nullptr, 0, nullptr, &available, nullptr) || available == 0)
        return true;

    std::string chunk;
    chunk.resize(static_cast<size_t>(available));
    DWORD read = 0;
    if (!ReadFile(pipe, chunk.data(), available, &read, nullptr))
        return false;

    chunk.resize(static_cast<size_t>(read));
    out += chunk;
    return true;
}

static bool TryProbeUciEngine(const std::wstring& exePath, std::wstring& displayName, bool& hasEloRange, int& eloMin, int& eloMax, std::string& eloOptionName, std::vector<CustomUciOption>& customOptions, DWORD timeoutMs = kUciEngineLoadTimeoutMs)
{
    displayName.clear();
    hasEloRange = false;
    eloMin = 0;
    eloMax = 0;
    eloOptionName = "UCI_Elo";
    customOptions.clear();
    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE stdoutRead = nullptr;
    HANDLE stdoutWrite = nullptr;
    HANDLE stdinRead = nullptr;
    HANDLE stdinWrite = nullptr;

    if (!CreatePipe(&stdoutRead, &stdoutWrite, &sa, 0))
        return false;
    if (!SetHandleInformation(stdoutRead, HANDLE_FLAG_INHERIT, 0))
    {
        CloseHandle(stdoutRead);
        CloseHandle(stdoutWrite);
        return false;
    }

    if (!CreatePipe(&stdinRead, &stdinWrite, &sa, 0))
    {
        CloseHandle(stdoutRead);
        CloseHandle(stdoutWrite);
        return false;
    }
    if (!SetHandleInformation(stdinWrite, HANDLE_FLAG_INHERIT, 0))
    {
        CloseHandle(stdoutRead);
        CloseHandle(stdoutWrite);
        CloseHandle(stdinRead);
        CloseHandle(stdinWrite);
        return false;
    }

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdInput = stdinRead;
    si.hStdOutput = stdoutWrite;
    si.hStdError = stdoutWrite;

    PROCESS_INFORMATION pi{};
    std::wstring command = L"\"" + exePath + L"\"";

    const BOOL ok = CreateProcessW(
        nullptr,
        command.data(),
        nullptr,
        nullptr,
        TRUE,
        CREATE_NO_WINDOW,
        nullptr,
        nullptr,
        &si,
        &pi
    );

    CloseHandle(stdinRead);
    CloseHandle(stdoutWrite);

    if (!ok)
    {
        CloseHandle(stdoutRead);
        CloseHandle(stdinWrite);
        return false;
    }

    auto cleanup = [&]() {
        const char* quit = "quit\n";
        DWORD written = 0;
        WriteFile(stdinWrite, quit, static_cast<DWORD>(strlen(quit)), &written, nullptr);
        WaitForSingleObject(pi.hProcess, 250);
        TerminateProcess(pi.hProcess, 0);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        CloseHandle(stdoutRead);
        CloseHandle(stdinWrite);
        };

    const char* uci = "uci\n";
    DWORD written = 0;
    WriteFile(stdinWrite, uci, static_cast<DWORD>(strlen(uci)), &written, nullptr);

    std::string buffer;
    std::string pending;
    std::string idName;
    bool sawUciOk = false;
    const DWORD startTick = GetTickCount();

    while (timeoutMs == 0 || GetTickCount() - startTick < timeoutMs)
    {
        DWORD exitCode = STILL_ACTIVE;
        if (!GetExitCodeProcess(pi.hProcess, &exitCode) || exitCode != STILL_ACTIVE)
            break;

        if (!ReadPipeAvailable(stdoutRead, buffer))
            break;

        size_t pos = 0;
        while ((pos = buffer.find('\n')) != std::string::npos)
        {
            std::string line = TrimAscii(buffer.substr(0, pos));
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            buffer.erase(0, pos + 1);

            if (line.rfind("id name ", 0) == 0)
                idName = TrimAscii(line.substr(8));
            else
            {
                int parsedMin = eloMin;
                int parsedMax = eloMax;
                std::string parsedEloOption = eloOptionName;
                if (TryParseUciEloRangeLine(line, parsedMin, parsedMax, parsedEloOption))
                {
                    hasEloRange = true;
                    eloMin = parsedMin;
                    eloMax = parsedMax;
                    eloOptionName = parsedEloOption;
                }
                else
                {
                    CustomUciOption customOption;
                    if (TryParseCustomUciOptionLine(line, customOption))
                    {
                        bool duplicate = false;
                        for (const CustomUciOption& existing : customOptions)
                        {
                            if (_stricmp(existing.name.c_str(), customOption.name.c_str()) == 0)
                            {
                                duplicate = true;
                                break;
                            }
                        }
                        if (!duplicate && customOptions.size() < static_cast<size_t>(kMaxCustomOptionInputs))
                            customOptions.push_back(customOption);
                    }
                }
            }

            if (line == "uciok")
            {
                sawUciOk = true;
                break;
            }
        }

        if (sawUciOk)
            break;

        Sleep(25);
    }

    if (!sawUciOk)
    {
        cleanup();
        return false;
    }

    // Do not expose this engine in the selector yet.  The startup UI stays on
    // "(loading...)" until the engine has also accepted isready and returned
    // readyok, proving it is actually ready to receive normal commands.
    const char* isready = "isready\n";
    written = 0;
    WriteFile(stdinWrite, isready, static_cast<DWORD>(strlen(isready)), &written, nullptr);

    bool sawReadyOk = false;
    std::string readyBuffer;
    const DWORD readyStartTick = GetTickCount();

    while (timeoutMs == 0 || GetTickCount() - readyStartTick < timeoutMs)
    {
        DWORD exitCode = STILL_ACTIVE;
        if (!GetExitCodeProcess(pi.hProcess, &exitCode) || exitCode != STILL_ACTIVE)
            break;

        if (!ReadPipeAvailable(stdoutRead, readyBuffer))
            break;

        size_t pos = 0;
        while ((pos = readyBuffer.find('\n')) != std::string::npos)
        {
            std::string line = TrimAscii(readyBuffer.substr(0, pos));
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            readyBuffer.erase(0, pos + 1);

            if (line == "readyok")
            {
                sawReadyOk = true;
                break;
            }
        }

        if (sawReadyOk)
            break;

        Sleep(25);
    }

    cleanup();

    if (!sawReadyOk)
        return false;

    if (!idName.empty())
        displayName = Utf8ToWide(idName);
    if (displayName.empty())
        displayName = StripExeExtension(BaseFileName(exePath));

    return true;
}

static void AddDetectedUciExeMatches(const std::wstring& directory, const std::wstring& currentExe, std::vector<EngineCandidate>& out)
{
    WIN32_FIND_DATAW data{};
    const std::wstring pattern = directory + L"\\*.exe";
    HANDLE find = FindFirstFileW(pattern.c_str(), &data);
    if (find == INVALID_HANDLE_VALUE)
        return;

    do
    {
        if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            continue;

        const std::wstring path = directory + L"\\" + data.cFileName;
        if (SamePathNoCase(path, currentExe))
            continue;

        bool exists = false;
        for (const EngineCandidate& item : out)
        {
            if (SamePathNoCase(item.path, path))
            {
                exists = true;
                break;
            }
        }
        if (exists)
            continue;

        std::wstring displayName;
        bool hasEloRange = false;
        int eloMin = 0;
        int eloMax = 0;
        std::string eloOptionName = "UCI_Elo";
        std::vector<CustomUciOption> customOptions;
        if (TryProbeUciEngine(path, displayName, hasEloRange, eloMin, eloMax, eloOptionName, customOptions))
            out.push_back(EngineCandidate{ path, displayName, hasEloRange, eloMin, eloMax, eloOptionName, customOptions });
    } while (FindNextFileW(find, &data));

    FindClose(find);
}

static void AddDetectedExePathMatches(const std::wstring& directory, const std::wstring& currentExe, std::vector<std::wstring>& out)
{
    WIN32_FIND_DATAW data{};
    const std::wstring pattern = directory + L"\\*.exe";
    HANDLE find = FindFirstFileW(pattern.c_str(), &data);
    if (find == INVALID_HANDLE_VALUE)
        return;

    do
    {
        if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            continue;

        const std::wstring path = directory + L"\\" + data.cFileName;
        if (SamePathNoCase(path, currentExe))
            continue;

        bool exists = false;
        for (const std::wstring& item : out)
        {
            if (SamePathNoCase(item, path))
            {
                exists = true;
                break;
            }
        }
        if (!exists)
            out.push_back(path);
    } while (FindNextFileW(find, &data));

    FindClose(find);
}

static std::vector<std::wstring> FindUciEngineExecutablePaths()
{
    std::vector<std::wstring> paths;

    wchar_t modulePath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, modulePath, MAX_PATH);
    const std::wstring currentExe = modulePath;

    AddDetectedExePathMatches(DirectoryOf(modulePath), currentExe, paths);

    wchar_t currentDir[MAX_PATH]{};
    if (GetCurrentDirectoryW(MAX_PATH, currentDir))
        AddDetectedExePathMatches(currentDir, currentExe, paths);

    std::sort(paths.begin(), paths.end(), [](const std::wstring& a, const std::wstring& b) {
        return _wcsicmp(BaseFileName(a).c_str(), BaseFileName(b).c_str()) < 0;
        });

    return paths;
}


static std::vector<EngineCandidate> FindStockfishExecutables()
{
    std::vector<EngineCandidate> engines;

    wchar_t modulePath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, modulePath, MAX_PATH);
    const std::wstring currentExe = modulePath;

    AddDetectedUciExeMatches(DirectoryOf(modulePath), currentExe, engines);

    wchar_t currentDir[MAX_PATH]{};
    if (GetCurrentDirectoryW(MAX_PATH, currentDir))
        AddDetectedUciExeMatches(currentDir, currentExe, engines);

    std::sort(engines.begin(), engines.end(), [](const EngineCandidate& a, const EngineCandidate& b) {
        return _wcsicmp(a.displayName.c_str(), b.displayName.c_str()) < 0;
        });

    return engines;
}

struct StockfishSearchLine
{
    int multipv = 1;
    int reachedDepth = 0;
    int whiteScoreCp = 0;
    bool hasMate = false;
    int whiteMate = 0;
    std::string pv;
};

struct StockfishSearchResult
{
    std::string bestMove;
    int reachedDepth = 0;
    long long nodes = 0;
    long long nps = 0;
    DWORD elapsedMs = 0;
    bool maximumStrength = false;
    int requestedDepth = 0;
    int requestedElo = 0;
    bool hasScore = false;
    int whiteScoreCp = 0;
    bool hasMate = false;
    int whiteMate = 0;
    std::string pv;
    std::vector<StockfishSearchLine> lines;
    std::string lastInfoLine;
    bool engineError = false;
    bool recoveredAfterError = false;
    bool timedOut = false;
    bool abandoned = false;
    int retryAttempts = 0;
    std::string errorLine;
    bool humanMoveSelected = false;
    int humanTargetElo = 0;
    int humanMultiPv = 0;
    int humanDelayMs = 0;
    int humanDelayTargetMs = 0;
    int extraMoveDelayMs = 0;
    bool instantReply = false;
    std::string humanDelayBucket;
    bool randomizeMoveSelected = false;
    int randomizeChosenLine = 0;
    std::string engineRawBestMove;
};

struct StockfishAnalysisLine
{
    int multipv = 1;
    int reachedDepth = 0;
    int whiteScoreCp = 0;
    bool hasMate = false;
    int whiteMate = 0;
    std::string pv;
};

struct StockfishAnalysisResult
{
    bool ok = false;
    std::string bestMove;
    int reachedDepth = 0;
    long long nodes = 0;
    long long nps = 0;
    DWORD elapsedMs = 0;
    int requestedDepth = 0;
    int whiteScoreCp = 0;
    bool hasMate = false;
    int whiteMate = 0;
    std::string lastInfoLine;
    bool engineError = false;
    bool recoveredAfterError = false;
    bool timedOut = false;
    bool abandoned = false;
    int retryAttempts = 0;
    std::string errorLine;
    std::vector<StockfishAnalysisLine> lines;

    int ScoreForComparisons() const
    {
        if (!hasMate)
            return whiteScoreCp;
        const int sign = whiteMate >= 0 ? 1 : -1;
        const int distance = std::min(80, std::abs(whiteMate));
        return sign * (100000 - distance * 1000);
    }
};

static bool IsTerminalNoBestMoveResult(const StockfishAnalysisResult& result)
{
    return result.ok &&
        result.bestMove.empty() &&
        !result.engineError &&
        !result.timedOut &&
        !result.abandoned;
}

class StockfishEngine
{
public:
    ~StockfishEngine()
    {
        Stop();
    }

    bool Start(const std::wstring& exePath, DWORD loadTimeoutMs = kUciEngineLoadTimeoutMs)
    {
        // Engine switch/restart must never block behind a stuck UCI search.
        // Kill anything already owned by this wrapper before launching fresh.
        EmergencyKillForExit();
        ClearStopSearchRequest();

        SECURITY_ATTRIBUTES sa{};
        sa.nLength = sizeof(sa);
        sa.bInheritHandle = TRUE;

        HANDLE stdoutRead = nullptr;
        HANDLE stdoutWrite = nullptr;
        HANDLE stdinRead = nullptr;
        HANDLE stdinWrite = nullptr;

        if (!CreatePipe(&stdoutRead, &stdoutWrite, &sa, 0))
            return false;
        if (!SetHandleInformation(stdoutRead, HANDLE_FLAG_INHERIT, 0))
        {
            CloseHandle(stdoutRead);
            CloseHandle(stdoutWrite);
            return false;
        }

        if (!CreatePipe(&stdinRead, &stdinWrite, &sa, 0))
        {
            CloseHandle(stdoutRead);
            CloseHandle(stdoutWrite);
            return false;
        }
        if (!SetHandleInformation(stdinWrite, HANDLE_FLAG_INHERIT, 0))
        {
            CloseHandle(stdoutRead);
            CloseHandle(stdoutWrite);
            CloseHandle(stdinRead);
            CloseHandle(stdinWrite);
            return false;
        }

        STARTUPINFOW si{};
        si.cb = sizeof(si);
        si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
        si.hStdInput = stdinRead;
        si.hStdOutput = stdoutWrite;
        si.hStdError = stdoutWrite;

        PROCESS_INFORMATION pi{};
        std::wstring command = L"\"" + exePath + L"\"";

        const BOOL ok = CreateProcessW(
            nullptr,
            command.data(),
            nullptr,
            nullptr,
            TRUE,
            CREATE_NO_WINDOW,
            nullptr,
            nullptr,
            &si,
            &pi
        );

        CloseHandle(stdinRead);
        CloseHandle(stdoutWrite);

        if (!ok)
        {
            CloseHandle(stdoutRead);
            CloseHandle(stdinWrite);
            return false;
        }

        stdoutRead_ = stdoutRead;
        stdinWrite_ = stdinWrite;
        process_ = pi.hProcess;
        thread_ = pi.hThread;
        processId_.store(pi.dwProcessId, std::memory_order_relaxed);
        running_ = true;
        ClearStopSearchRequest();

        {
            std::ofstream log("DirectXChess_stockfish_uci.log", std::ios::trunc);
            if (log)
                log << "DirectXChess Stockfish UCI log\n";
            g_debugLog.Add("DirectXChess Stockfish UCI log");
        }

        SendLine("uci");
        if (!WaitForToken("uciok", loadTimeoutMs))
        {
            Stop();
            return false;
        }

        SendLine("isready");
        if (!WaitForToken("readyok", loadTimeoutMs))
        {
            Stop();
            return false;
        }

        return true;
    }

    void Stop()
    {
        std::lock_guard<std::mutex> lock(ioMutex_);

        if (running_)
        {
            SendLineUnlocked("quit");
            if (process_)
                WaitForSingleObject(process_, 500);
        }

        CloseOwnedHandlesUnlocked(true);
    }

    void EmergencyKillForExit()
    {
        RequestStopSearch();

        // Hard close path: do not politely quit, do not wait on UCI I/O, and do not
        // block behind a search thread.  Terminate the known child process by PID
        // and by the owned handle when available so no engine process is left alive.
        const DWORD pid = processId_.exchange(0, std::memory_order_relaxed);
        running_ = false;

        HANDLE processSnapshot = process_;
        if (processSnapshot)
            TerminateProcess(processSnapshot, 0);

        if (pid != 0)
        {
            HANDLE killHandle = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, pid);
            if (killHandle)
            {
                TerminateProcess(killHandle, 0);
                CloseHandle(killHandle);
            }
        }

        std::unique_lock<std::mutex> lock(ioMutex_, std::try_to_lock);
        if (lock.owns_lock())
            CloseOwnedHandlesUnlocked(false);
    }

    bool IsRunning() const
    {
        return running_;
    }

    void RequestStopSearch()
    {
        stopSearchRequested_.store(true, std::memory_order_relaxed);
        stopGeneration_.fetch_add(1, std::memory_order_relaxed);
    }

    void ClearStopSearchRequest()
    {
        stopSearchRequested_.store(false, std::memory_order_relaxed);
    }

    bool StopSearchRequested() const
    {
        return stopSearchRequested_.load(std::memory_order_relaxed);
    }

    bool ApplyUciOptions(const std::vector<std::pair<std::string, std::string>>& options)
    {
        if (options.empty())
            return true;

        std::lock_guard<std::mutex> lock(ioMutex_);
        if (!running_)
            return false;

        for (const auto& option : options)
        {
            if (option.first.empty())
                continue;

            std::string command = "setoption name " + option.first;
            if (!option.second.empty())
                command += " value " + option.second;
            SendLineUnlocked(command);
        }

        SendLineUnlocked("isready");
        return WaitForTokenUnlocked("readyok", kUciEngineLoadTimeoutMs);
    }

    StockfishSearchResult GetBestMove(const std::string& fen, bool maximumStrength, int elo, int depth, int multiPv = 1, int timeoutMs = 0, int threads = 1, bool clockEnabled = false, int whiteTimeMs = 0, int blackTimeMs = 0, const std::string& eloOptionName = "UCI_Elo")
    {
        std::lock_guard<std::mutex> lock(ioMutex_);
        StockfishSearchResult result;
        result.maximumStrength = maximumStrength;
        multiPv = ClampInt(multiPv, 1, 256);
        result.lines.resize(static_cast<size_t>(multiPv));
        for (int i = 0; i < multiPv; ++i)
            result.lines[static_cast<size_t>(i)].multipv = i + 1;

        if (!running_)
            return result;

        if (stopSearchRequested_.load(std::memory_order_relaxed))
        {
            result.abandoned = true;
            result.errorLine = "analysis cancelled";
            return result;
        }
        const unsigned int stopGenerationAtStart = stopGeneration_.load(std::memory_order_relaxed);

        const bool usesStockfishLimitStrength = eloOptionName.empty() || eloOptionName == "UCI_Elo";
        if (maximumStrength)
        {
            depth = PositiveSearchDepth(depth);
            result.requestedDepth = clockEnabled ? 0 : depth;
            if (usesStockfishLimitStrength)
                SendLineUnlocked("setoption name UCI_LimitStrength value false");
            else if (elo > 0)
                SendLineUnlocked("setoption name " + eloOptionName + " value " + std::to_string(elo));
        }
        else
        {
            result.requestedElo = elo;
            if (usesStockfishLimitStrength)
            {
                SendLineUnlocked("setoption name UCI_LimitStrength value true");
                SendLineUnlocked("setoption name UCI_Elo value " + std::to_string(elo));
            }
            else
            {
                SendLineUnlocked("setoption name " + eloOptionName + " value " + std::to_string(elo));
            }
        }

        threads = ClampInt(threads, 1, 512);
        SendLineUnlocked("setoption name Threads value " + std::to_string(threads));
        SendLineUnlocked("setoption name MultiPV value " + std::to_string(multiPv));
        SendLineUnlocked("isready");
        if (!WaitForTokenUnlocked("readyok", kUciEngineLoadTimeoutMs))
            return result;

        SendLineUnlocked("position fen " + fen);
        const bool whiteToMove = SideToMoveFromFen(fen) != 'b';
        StockfishAnalysisResult searchInfo;
        searchInfo.lines.resize(static_cast<size_t>(multiPv));
        for (int i = 0; i < multiPv; ++i)
            searchInfo.lines[static_cast<size_t>(i)].multipv = i + 1;

        const DWORD searchStart = GetTickCount();
        if (clockEnabled)
        {
            whiteTimeMs = std::max(1, whiteTimeMs);
            blackTimeMs = std::max(1, blackTimeMs);
            SendLineUnlocked("go wtime " + std::to_string(whiteTimeMs) + " btime " + std::to_string(blackTimeMs));
        }
        else if (maximumStrength)
        {
            SendLineUnlocked("go depth " + std::to_string(depth));
        }
        else
        {
            // In Elo mode, Stockfish deliberately weakens its move choice. A short fixed think time keeps the UI snappy.
            SendLineUnlocked("go movetime 750");
        }

        std::string line;
        const DWORD timeoutStart = searchStart;
        bool stopSent = false;
        DWORD stopSentTick = 0;
        auto pollStopRequest = [&]() {
            if (!stopSent &&
                (stopSearchRequested_.load(std::memory_order_relaxed) ||
                    stopGeneration_.load(std::memory_order_relaxed) != stopGenerationAtStart))
            {
                result.abandoned = true;
                result.errorLine = "analysis cancelled";
                SendLineUnlocked("stop");
                stopSent = true;
                stopSentTick = GetTickCount();
            }
            };
        while ((timeoutMs <= 0 || GetTickCount() - timeoutStart < static_cast<DWORD>(timeoutMs)) &&
            (!stopSent || GetTickCount() - stopSentTick < 2000))
        {
            pollStopRequest();
            if (!ReadLineUnlocked(line, 50))
                continue;
            pollStopRequest();

            if (IsStockfishErrorLine(line))
            {
                result.engineError = true;
                result.errorLine = line;
                result.elapsedMs = GetTickCount() - searchStart;

                // Do not try to continue using this process after a Stockfish
                // CRITICAL ERROR. Some builds stop answering isready afterward.
                // The UI recovery path will restart the selected
                // engine process, which is the same fix as manually reselecting it.
                result.recoveredAfterError = false;
                running_ = false;
                return result;
            }

            if (line.rfind("info ", 0) == 0)
            {
                result.lastInfoLine = line;
                searchInfo.lastInfoLine = line;
                ParseAnalysisInfoLine(line, whiteToMove, searchInfo);
                CopyAnalysisResultToSearchResult(searchInfo, result);
                continue;
            }

            if (line.rfind("bestmove ", 0) == 0)
            {
                result.elapsedMs = GetTickCount() - searchStart;

                std::istringstream ss(line);
                std::string token;
                std::string best;
                ss >> token >> best;
                if (best != "(none)")
                    result.bestMove = best;
                if (multiPv != 1)
                    SendLineUnlocked("setoption name MultiPV value 1");
                return result;
            }
        }

        result.elapsedMs = GetTickCount() - searchStart;
        if (stopSent)
        {
            result.abandoned = true;
            result.errorLine = "analysis cancelled";
        }
        else if (timeoutMs > 0)
        {
            result.timedOut = true;
            result.abandoned = true;
            result.errorLine = "engine timed out";
            SendLineUnlocked("stop");
        }
        if (multiPv != 1)
            SendLineUnlocked("setoption name MultiPV value 1");
        return result;
    }


    StockfishAnalysisResult AnalyzePosition(const std::string& fen, const EngineSettings& settings, int multiPv, int timeoutMs = 0)
    {
        std::lock_guard<std::mutex> lock(ioMutex_);
        StockfishAnalysisResult result;
        const int depth = PositiveSearchDepth(settings.depth);
        const int elo = settings.elo;
        multiPv = ClampInt(multiPv, 1, 256);
        result.requestedDepth = depth;
        result.lines.resize(static_cast<size_t>(multiPv));
        for (int i = 0; i < multiPv; ++i)
            result.lines[static_cast<size_t>(i)].multipv = i + 1;

        if (!running_)
            return result;

        if (stopSearchRequested_.load(std::memory_order_relaxed))
        {
            result.abandoned = true;
            result.errorLine = "analysis cancelled";
            return result;
        }
        const unsigned int stopGenerationAtStart = stopGeneration_.load(std::memory_order_relaxed);

        const bool usesStockfishLimitStrength = settings.eloOptionName.empty() || settings.eloOptionName == "UCI_Elo";
        if (usesStockfishLimitStrength)
        {
            SendLineUnlocked(std::string("setoption name UCI_LimitStrength value ") + (settings.maximumStrength ? "false" : "true"));
            if (!settings.maximumStrength)
                SendLineUnlocked("setoption name UCI_Elo value " + std::to_string(elo));
        }
        else if (elo > 0)
        {
            SendLineUnlocked("setoption name " + settings.eloOptionName + " value " + std::to_string(elo));
        }
        const int threads = ClampInt(settings.threads, 1, 512);
        SendLineUnlocked("setoption name Threads value " + std::to_string(threads));
        SendLineUnlocked("setoption name MultiPV value " + std::to_string(multiPv));
        SendLineUnlocked("isready");
        if (!WaitForTokenUnlocked("readyok", kUciEngineLoadTimeoutMs))
            return result;

        SendLineUnlocked("position fen " + fen);
        const bool whiteToMove = SideToMoveFromFen(fen) != 'b';
        const DWORD searchStart = GetTickCount();
        SendLineUnlocked("go depth " + std::to_string(depth));

        std::string line;
        const DWORD timeoutStart = searchStart;
        bool stopSent = false;
        DWORD stopSentTick = 0;
        auto pollStopRequest = [&]() {
            if (!stopSent &&
                (stopSearchRequested_.load(std::memory_order_relaxed) ||
                    stopGeneration_.load(std::memory_order_relaxed) != stopGenerationAtStart))
            {
                result.abandoned = true;
                result.errorLine = "analysis cancelled";
                SendLineUnlocked("stop");
                stopSent = true;
                stopSentTick = GetTickCount();
            }
            };
        while ((timeoutMs <= 0 || GetTickCount() - timeoutStart < static_cast<DWORD>(timeoutMs)) &&
            (!stopSent || GetTickCount() - stopSentTick < 2000))
        {
            pollStopRequest();
            if (!ReadLineUnlocked(line, 50))
                continue;
            pollStopRequest();

            if (IsStockfishErrorLine(line))
            {
                result.engineError = true;
                result.errorLine = line;
                result.elapsedMs = GetTickCount() - searchStart;

                // Do not try to continue using this process after a Stockfish
                // CRITICAL ERROR. Some builds stop answering isready afterward.
                // The UI recovery path will restart the selected
                // engine process, which is the same fix as manually reselecting it.
                result.recoveredAfterError = false;
                running_ = false;
                return result;
            }

            if (line.rfind("info ", 0) == 0)
            {
                result.lastInfoLine = line;
                ParseAnalysisInfoLine(line, whiteToMove, result);
                continue;
            }

            if (line.rfind("bestmove ", 0) == 0)
            {
                result.elapsedMs = GetTickCount() - searchStart;
                std::istringstream ss(line);
                std::string token;
                std::string best;
                ss >> token >> best;
                if (best != "(none)")
                    result.bestMove = best;
                result.ok = !stopSent;
                if (stopSent)
                {
                    result.abandoned = true;
                    result.errorLine = "analysis cancelled";
                }

                // Keep later normal searches from accidentally inheriting MultiPV 3.
                if (multiPv != 1)
                    SendLineUnlocked("setoption name MultiPV value 1");
                return result;
            }
        }

        result.elapsedMs = GetTickCount() - searchStart;
        if (stopSent)
        {
            result.abandoned = true;
            result.errorLine = "analysis cancelled";
        }
        else if (timeoutMs > 0)
        {
            result.timedOut = true;
            result.abandoned = true;
            result.errorLine = "engine timed out";
            SendLineUnlocked("stop");
        }
        if (multiPv != 1)
            SendLineUnlocked("setoption name MultiPV value 1");
        return result;
    }

private:
    static char SideToMoveFromFen(const std::string& fen)
    {
        const size_t firstSpace = fen.find(' ');
        if (firstSpace == std::string::npos || firstSpace + 1 >= fen.size())
            return 'w';
        return fen[firstSpace + 1];
    }

    static void ParseAnalysisInfoLine(const std::string& line, bool whiteToMove, StockfishAnalysisResult& result)
    {
        std::istringstream info(line);
        std::string token;
        int depth = 0;
        int multipv = 1;
        bool sawScore = false;
        bool hasMate = false;
        int whiteScoreCp = 0;
        int whiteMate = 0;
        std::string pv;
        std::string previous;

        while (info >> token)
        {
            if (token == "depth")
            {
                int value = 0;
                if (info >> value)
                    depth = value;
            }
            else if (token == "multipv")
            {
                int value = 1;
                if (info >> value)
                    multipv = std::max(1, value);
            }
            else if (token == "nodes")
            {
                long long value = 0;
                if (info >> value)
                    result.nodes = value;
            }
            else if (token == "nps")
            {
                long long value = 0;
                if (info >> value)
                    result.nps = value;
            }
            else if (token == "score")
            {
                std::string scoreType;
                int scoreValue = 0;
                if (info >> scoreType >> scoreValue)
                {
                    const int sign = whiteToMove ? 1 : -1;
                    sawScore = true;
                    if (scoreType == "cp")
                    {
                        hasMate = false;
                        whiteScoreCp = scoreValue * sign;
                    }
                    else if (scoreType == "mate")
                    {
                        hasMate = true;
                        whiteMate = scoreValue * sign;
                        const int mateSign = whiteMate >= 0 ? 1 : -1;
                        const int distance = std::min(80, std::abs(whiteMate));
                        whiteScoreCp = mateSign * (100000 - distance * 1000);
                    }
                }
            }
            else if (token == "pv")
            {
                std::getline(info, pv);
                pv = TrimAscii(pv);
                break;
            }

            previous = token;
        }

        if (depth > 0)
            result.reachedDepth = std::max(result.reachedDepth, depth);

        if (multipv == 1 && sawScore)
        {
            result.hasMate = hasMate;
            result.whiteScoreCp = whiteScoreCp;
            result.whiteMate = whiteMate;
        }

        if (!pv.empty() && multipv >= 1 && multipv <= static_cast<int>(result.lines.size()))
        {
            StockfishAnalysisLine& out = result.lines[static_cast<size_t>(multipv - 1)];
            out.multipv = multipv;
            out.reachedDepth = std::max(out.reachedDepth, depth);
            out.whiteScoreCp = whiteScoreCp;
            out.hasMate = hasMate;
            out.whiteMate = whiteMate;
            out.pv = pv;
        }
    }

    static void CopyAnalysisResultToSearchResult(const StockfishAnalysisResult& info, StockfishSearchResult& result)
    {
        result.reachedDepth = std::max(result.reachedDepth, info.reachedDepth);
        result.nodes = info.nodes;
        result.nps = info.nps;
        if (!info.lastInfoLine.empty())
            result.lastInfoLine = info.lastInfoLine;

        if (info.reachedDepth > 0)
        {
            result.hasScore = true;
            result.whiteScoreCp = info.whiteScoreCp;
            result.hasMate = info.hasMate;
            result.whiteMate = info.whiteMate;
        }

        for (size_t i = 0; i < info.lines.size() && i < result.lines.size(); ++i)
        {
            const StockfishAnalysisLine& src = info.lines[i];
            StockfishSearchLine& dst = result.lines[i];
            dst.multipv = src.multipv;
            dst.reachedDepth = src.reachedDepth;
            dst.whiteScoreCp = src.whiteScoreCp;
            dst.hasMate = src.hasMate;
            dst.whiteMate = src.whiteMate;
            dst.pv = src.pv;
        }

        if (!info.lines.empty() && !info.lines[0].pv.empty())
            result.pv = info.lines[0].pv;
    }

    bool SendLine(const std::string& line)
    {
        std::lock_guard<std::mutex> lock(ioMutex_);
        return SendLineUnlocked(line);
    }

    bool RecoverAfterErrorUnlocked()
    {
        if (!running_ || !stdinWrite_ || !stdoutRead_)
            return false;

        AppendLogUnlocked("!! Stockfish error detected; attempting UCI recovery with isready");

        // Do not stop/restart here. Many Stockfish errors are recoverable after the
        // rejected command. A fresh isready lets us resynchronize before the next
        // valid command/search.
        if (!SendLineUnlocked("isready"))
            return false;

        const bool ready = WaitForTokenUnlocked("readyok", kUciEngineLoadTimeoutMs);
        if (ready)
        {
            // Keep stale MultiPV settings from leaking into later normal searches.
            SendLineUnlocked("setoption name MultiPV value 1");
            SendLineUnlocked("isready");
            return WaitForTokenUnlocked("readyok", kUciEngineLoadTimeoutMs);
        }

        AppendLogUnlocked("!! Stockfish did not recover after error");
        return false;
    }

    bool SendLineUnlocked(const std::string& line)
    {
        if (!stdinWrite_)
            return false;

        AppendLogUnlocked(">> " + line);

        std::string withNewline = line + "\n";
        DWORD written = 0;
        return WriteFile(stdinWrite_, withNewline.data(), static_cast<DWORD>(withNewline.size()), &written, nullptr) && written == withNewline.size();
    }

    static void AppendLogUnlocked(const std::string& line)
    {
        AddDebugLogLine(line);
    }

    bool WaitForToken(const std::string& token, DWORD timeoutMs)
    {
        std::lock_guard<std::mutex> lock(ioMutex_);
        return WaitForTokenUnlocked(token, timeoutMs);
    }

    bool WaitForTokenUnlocked(const std::string& token, DWORD timeoutMs)
    {
        const DWORD start = GetTickCount();
        std::string line;

        for (;;)
        {
            if (timeoutMs != 0 && GetTickCount() - start >= timeoutMs)
                break;

            if (!ReadLineUnlocked(line, 50))
                continue;

            if (line.find(token) != std::string::npos)
                return true;
        }

        return false;
    }

    bool ReadLineUnlocked(std::string& line, DWORD timeoutMs)
    {
        line.clear();
        if (!stdoutRead_)
            return false;

        const DWORD start = GetTickCount();

        for (;;)
        {
            DWORD available = 0;
            if (!PeekNamedPipe(stdoutRead_, nullptr, 0, nullptr, &available, nullptr))
                return false;

            if (available > 0)
            {
                char ch = 0;
                DWORD read = 0;
                if (!ReadFile(stdoutRead_, &ch, 1, &read, nullptr) || read == 0)
                    return false;

                if (ch == '\n')
                {
                    AppendLogUnlocked("<< " + line);
                    return true;
                }
                if (ch != '\r')
                    line.push_back(ch);
            }
            else
            {
                if (GetTickCount() - start >= timeoutMs)
                    return false;
                Sleep(1);
            }
        }
    }

    void CloseOwnedHandlesUnlocked(bool terminateProcess)
    {
        if (process_)
        {
            if (terminateProcess)
                TerminateProcess(process_, 0);
            CloseHandle(process_);
            process_ = nullptr;
        }
        if (thread_)
        {
            CloseHandle(thread_);
            thread_ = nullptr;
        }
        if (stdoutRead_)
        {
            CloseHandle(stdoutRead_);
            stdoutRead_ = nullptr;
        }
        if (stdinWrite_)
        {
            CloseHandle(stdinWrite_);
            stdinWrite_ = nullptr;
        }

        running_ = false;
        processId_.store(0, std::memory_order_relaxed);
    }

private:
    HANDLE process_ = nullptr;
    HANDLE thread_ = nullptr;
    HANDLE stdoutRead_ = nullptr;
    HANDLE stdinWrite_ = nullptr;
    std::atomic<DWORD> processId_{ 0 };
    bool running_ = false;
    std::atomic<unsigned int> stopGeneration_{ 0 };
    std::atomic<bool> stopSearchRequested_{ false };
    mutable std::mutex ioMutex_;
};

enum class PieceType
{
    None,
    Pawn,
    Knight,
    Bishop,
    Rook,
    Queen,
    King
};

enum class PieceColor
{
    None,
    White,
    Black
};

struct Piece
{
    PieceType type = PieceType::None;
    PieceColor color = PieceColor::None;
};

struct Square
{
    int row = -1;
    int col = -1;

    bool valid() const
    {
        return row >= 0 && row < 8 && col >= 0 && col < 8;
    }

    bool operator==(const Square& other) const
    {
        return row == other.row && col == other.col;
    }

    bool operator!=(const Square& other) const
    {
        return !(*this == other);
    }
};

struct Move
{
    Square from{};
    Square to{};
    PieceType promotion = PieceType::None;
    bool enPassant = false;
    bool castleKingSide = false;
    bool castleQueenSide = false;
};

struct CastlingRights
{
    bool whiteKingSide = true;
    bool whiteQueenSide = true;
    bool blackKingSide = true;
    bool blackQueenSide = true;
};

struct EngineReply
{
    std::string uciMove;
    unsigned int token = 0;
    int engineSlot = 1;
    int reachedDepth = 0;
    int requestedDepth = 0;
    int requestedElo = 0;
    bool hasScore = false;
    int whiteScoreCp = 0;
    bool hasMate = false;
    int whiteMate = 0;
    std::string pv;
    std::vector<StockfishSearchLine> lines;
    long long nodes = 0;
    long long nps = 0;
    DWORD elapsedMs = 0;
    bool maximumStrength = false;
    bool engineError = false;
    bool engineRecovered = false;
    bool timedOut = false;
    bool abandoned = false;
    int retryAttempts = 0;
    std::wstring engineErrorText;
    bool humanMoveSelected = false;
    int humanTargetElo = 0;
    int humanMultiPv = 0;
    int humanDelayMs = 0;
    int humanDelayTargetMs = 0;
    int extraMoveDelayMs = 0;
    bool instantReply = false;
    std::string humanDelayBucket;
    bool randomizeMoveSelected = false;
    int randomizeChosenLine = 0;
    std::string engineRawBestMove;
};

enum class AppMode
{
    PlayStockfish,
    AnalyzePosition,
    EngineVsEngine,
    RemotePlay,
    NoOperation
};

enum class MoveQualityKind
{
    None,
    Brilliant,          // Brilliant / custom trap
    Great,              // Perfect
    Best,
    Excellent,
    Good,               // Okay
    ByTheBook,          // Opening
    Inaccuracy,
    Mistake,
    Blunder,
    AnalysisUnavailable
};

struct AnalysisReply
{
    unsigned int token = 0;
    bool isMoveAnalysis = false;
    bool batchMoveAnalysis = false;
    bool ok = false;
    bool engineError = false;
    bool engineRecovered = false;
    bool timedOut = false;
    bool abandoned = false;
    int retryAttempts = 0;
    std::wstring engineErrorText;
    int whiteScoreCp = 0;
    bool hasMate = false;
    int whiteMate = 0;
    int reachedDepth = 0;
    int requestedDepth = 0;
    int progressiveEndDepth = 0;
    bool progressiveComplete = true;
    bool terminalPosition = false;
    DWORD elapsedMs = 0;
    std::wstring evalText;
    std::wstring qualityText;
    MoveQualityKind qualityKind = MoveQualityKind::None;
    bool engineTopMove = false;
    int qualityLossCp = 0;
    std::wstring brilliantWhyText;
    int pgnMoveNextDepth = 0;
    bool pgnFullAnalysisComplete = false;
    bool focusedMoveOnly = false;
    bool pgnPartialProgress = false;
    std::string analyzedBeforeFen;
    std::string analyzedUci;
    Square moveTo{};
    int historyIndex = -1;
    bool pgnFirstPass = false;
    int pgnFirstPassDone = 0;
    int pgnFirstPassTotal = 0;
    std::vector<std::wstring> lineTexts;
    std::vector<std::string> linePvs;
    bool variationAnalysis = false;
    bool variationMoveAnalysis = false;
    std::string bestMoveUci;
    Square arrowFrom{};
    Square arrowTo{};
    Square whiteArrowFrom{};
    Square whiteArrowTo{};
    Square blackArrowFrom{};
    Square blackArrowTo{};
};

struct MoveRecord
{
    std::string san;
    std::string uci;
    PieceColor mover = PieceColor::None;
    Square from{};
    Square to{};
    std::array<std::array<Piece, 8>, 8> boardAfter{};
    PieceColor turnAfter = PieceColor::White;
    std::string beforeFen;
    std::string afterFen;
    int materialBefore = 0;
    int materialAfter = 0;
    bool analysisRequested = false;
    bool hasEval = false;
    int evalWhiteCp = 0;
    bool evalHasMate = false;
    int evalWhiteMate = 0;
    int evalDepth = 0;
    std::wstring evalText;
    bool hasTopLines = false;
    int topLinesDepth = 0;
    std::vector<std::wstring> topLineTexts;
    std::vector<std::string> topLinePvs;
    std::string bestMoveUci;
    bool hasSuggestedArrow = false;
    int suggestedArrowDepth = 0;
    Square suggestedArrowFrom{};
    Square suggestedArrowTo{};
    MoveQualityKind qualityKind = MoveQualityKind::None;
    bool engineTopMove = false;
    bool hasQualityMarker = false;
    bool hasAccuracyLoss = false;
    int accuracyLossCp = 0;
    int nextAnalysisDepth = 0;
    int analysisTargetDepth = 0;
    bool analysisDepthComplete = false;
    bool analysisTerminal = false;
    std::wstring qualityText;
    std::wstring brilliantWhyText;
};

struct MoveQualityResult
{
    MoveQualityKind kind = MoveQualityKind::None;
    bool engineTopMove = false;
    int lossCp = 0;
    double winPercentageLoss = 0.0;
    double beforeWinPercentage = 50.0;
    double afterWinPercentage = 50.0;
    double alternativeWinPercentage = 50.0;
    bool hasAlternative = false;
    bool trapSacrifice = false;
};

struct OpeningEntry
{
    std::wstring name;
    std::vector<std::string> moves;
};

struct AnalysisLineMoveHit
{
    D2D1_RECT_F rect{};
    std::string pv;
    int moveCount = 0;
};

struct QualityStatHit
{
    D2D1_RECT_F rect{};
    MoveQualityKind kind = MoveQualityKind::None;
    PieceColor side = PieceColor::None;
};

struct QualityNavHit
{
    D2D1_RECT_F rect{};
    MoveQualityKind kind = MoveQualityKind::None;
    int direction = 0;
};

struct RemoteHttpRequest
{
    std::string method;
    std::string path;
    std::string body;
    std::string response;
};

struct StartupEngineSlotResult
{
    int slot = 0; // 1 = primary, 2 = secondary, 3 = dedicated analysis
    bool ok = false;
    std::wstring path;
};



static constexpr int kMoveQualityCount = 10;

static int QualityStatsIndex(MoveQualityKind kind)
{
    // UI/stat order mirrors Chesskit's visible classification order:
    // Brilliant, Perfect, Best, Excellent, Okay, Opening, Inaccuracy, Mistake, Blunder.
    switch (kind)
    {
    case MoveQualityKind::Brilliant: return 0;       // Brilliant / Chesskit Splendid
    case MoveQualityKind::Great: return 1;           // Perfect
    case MoveQualityKind::Best: return 2;
    case MoveQualityKind::Excellent: return 3;
    case MoveQualityKind::Good: return 4;            // Okay
    case MoveQualityKind::ByTheBook: return 5;       // Opening
    case MoveQualityKind::Inaccuracy: return 6;
    case MoveQualityKind::Mistake: return 7;
    case MoveQualityKind::Blunder: return 8;
    case MoveQualityKind::AnalysisUnavailable: return 9;
    default: return -1;
    }
}

class ChessApp
{
public:
    ~ChessApp()
    {
        CloseOptionsPopup();
        BeginApplicationShutdown(false);
        DestroyCustomOptionLabelFonts();
    }

    void ForceTerminateEverythingNow()
    {
        SaveHumanTimeInstantSettingsFile();

        // Absolute hard-close path.  Do not run remote-server cleanup, save paths,
        // normal destructors, polite UCI quit, or any waits.  Kill all known engine
        // child processes first, then kill this process immediately.
        shutdownStarted_.store(true, std::memory_order_release);
        closing_.store(true, std::memory_order_relaxed);

        if (g_debugNotifyHwnd == hwnd_)
            g_debugNotifyHwnd = nullptr;

        ++engineSearchToken_;
        ++positionAnalysisToken_;
        ++moveAnalysisToken_;
        analysisThinking_ = false;
        engineThinking_ = false;
        pgnMoveAnalysisActive_ = false;
        pgnMoveAnalysisRestartPending_ = false;
        analysisRestartPending_ = false;
        analysisEngineRestartPending_ = false;

        engine_.EmergencyKillForExit();
        secondaryEngine_.EmergencyKillForExit();
        analysisEngine_.EmergencyKillForExit();

        TerminateProcess(GetCurrentProcess(), 0);
        ExitProcess(0);
    }

    void BeginApplicationShutdown(bool forceSelfExit)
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

        CancelAllAnalysisTokens();
        ++engineSearchToken_;
        ++moveAnalysisToken_;

        analysisThinking_ = false;
        engineThinking_ = false;
        pgnMoveAnalysisActive_ = false;
        pgnMoveAnalysisRestartPending_ = false;
        analysisRestartPending_ = false;
        analysisEngineRestartPending_ = false;

        engine_.RequestStopSearch();
        secondaryEngine_.RequestStopSearch();
        analysisEngine_.RequestStopSearch();

        StopRemoteServer();

        // Emergency kill does not wait on the UCI mutex, so closing the UI cannot hang
        // behind a stuck engine read/search.
        engine_.EmergencyKillForExit();
        secondaryEngine_.EmergencyKillForExit();
        analysisEngine_.EmergencyKillForExit();

        if (!alreadyStarted)
            AddDebugLogLine("!! application shutdown: engine processes force-terminated");

        if (forceSelfExit)
            QueueForcedSelfExit();
    }

    static DWORD WINAPI ForcedSelfExitThreadProc(LPVOID)
    {
        TerminateProcess(GetCurrentProcess(), 0);
        ExitProcess(0);
        return 0;
    }

    void QueueForcedSelfExit()
    {
        if (forcedSelfExitQueued_.exchange(true, std::memory_order_acq_rel))
            return;

        // WM_CLOSE/WM_DESTROY should not leave the client around long enough for
        // detached search threads or child processes to linger.
        TerminateProcess(GetCurrentProcess(), 0);
        ExitProcess(0);
    }

    HRESULT Initialize(HINSTANCE instance, int showCmd)
    {
        CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        instance_ = instance;

        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
        wc.lpfnWndProc = ChessApp::WndProc;
        wc.hInstance = instance_;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = nullptr;
        wc.lpszClassName = L"DirectXChessWindowClass";

        if (!RegisterClassExW(&wc))
            return HRESULT_FROM_WIN32(GetLastError());

        hwnd_ = CreateWindowExW(
            0,
            wc.lpszClassName,
            L"DirectX Chess - Stockfish Opponent",
            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
            CW_USEDEFAULT,
            CW_USEDEFAULT,
            1260,
            940,
            nullptr,
            nullptr,
            instance_,
            this
        );

        if (!hwnd_)
            return HRESULT_FROM_WIN32(GetLastError());

        g_debugNotifyHwnd = hwnd_;

        HR_CHECK(CreateDeviceIndependentResources());
        CreateControls();
        LoadSoundAssets();
        LoadOpeningBook();
        ResetBoard();
        InitializeStockfish();
        UpdateGameStatus();

        ShowWindow(hwnd_, showCmd);
        UpdateWindow(hwnd_);
        SetTimer(hwnd_, 1, 150, nullptr);
        StartRemoteServer();
        StartPositionAnalysis(BuildFen());
        ScheduleMaybeStartEngineMove();
        return S_OK;
    }

    int Run()
    {
        MSG msg{};
        while (GetMessageW(&msg, nullptr, 0, 0) > 0)
        {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        return static_cast<int>(msg.wParam);
    }

private:
    using Board = std::array<std::array<Piece, 8>, 8>;

    struct GifDecodedFrame
    {
        UINT width = 0;
        UINT height = 0;
        std::vector<BYTE> pixels;
    };

    struct GifBoardRect
    {
        int left = 0;
        int top = 0;
        int squareSize = 0;

        bool valid() const
        {
            return squareSize > 0;
        }
    };

    using GifObservedBoard = std::array<std::array<PieceColor, 8>, 8>;

    struct GifExportFrame
    {
        Board board{};
        Square from{};
        Square to{};
        PieceColor turn = PieceColor::White;
        std::string fen;
        int historyIndex = -1;
        PieceColor mover = PieceColor::None;
        std::string playedUci;
        std::string beforeFen;
        std::string fenTwoMovesAgo;
        std::string previousUci;
        std::wstring caption;
        bool hasEval = false;
        int evalWhiteCp = 0;
        bool evalHasMate = false;
        int evalWhiteMate = 0;
        int evalDepth = 0;
        std::wstring evalText;
        bool hasSuggestedArrow = false;
        Square suggestedArrowFrom{};
        Square suggestedArrowTo{};
        MoveQualityKind qualityKind = MoveQualityKind::None;
        bool engineTopMove = false;
        bool hasQualityMarker = false;
        bool hasAccuracyLoss = false;
        int accuracyLossCp = 0;
        bool hasAccuracySummary = false;
        int whiteAccuracyMoveCount = 0;
        int blackAccuracyMoveCount = 0;
        double whiteAccuracyPercent = 0.0;
        double blackAccuracyPercent = 0.0;
        int whiteEstimatedElo = 0;
        int blackEstimatedElo = 0;
        std::vector<std::wstring> topLineTexts;
        std::wstring brilliantWhyText;
    };

    enum class OptionsPopupKind
    {
        None,
        HumanTime,
        InstantReply,
        GifExport
    };

    enum GifExportSettingEditIndex
    {
        kGifSettingWidth = 0,
        kGifSettingHeight,
        kGifSettingMoveDelayMs,
        kGifSettingStartDelayMs,
        kGifSettingFinalDelayMs,
        kGifSettingBrilliantPauseMultiplier,
        kGifSettingBlunderPauseMultiplier
    };

    enum HumanTimeSkipCheckIndex
    {
        kHtSkipLowPieceCount = 0,
        kHtSkipInCheck,
        kHtSkipOpeningPgn,
        kHtSkipCapture,
        kHtSkipSafety,
        kHtSkipOwnClock,
        kHtSkipOpponentClock
    };

    enum HumanTimeThresholdEditIndex
    {
        kHtThresholdOpeningHalfMoves = 0,
        kHtThresholdPieceCount,
        kHtThresholdOwnClockSeconds,
        kHtThresholdOpponentClockSeconds
    };

    enum InstantReplyConditionIndex
    {
        kInstantReplyConditionRecapture = 0,
        kInstantReplyConditionMate,
        kInstantReplyConditionPromotion,
        kInstantReplyConditionBlockInCheck,
        kInstantReplyConditionBlockGivesCheck
    };

    struct AnalysisJobGuard
    {
        std::atomic<int>& count;
        explicit AnalysisJobGuard(std::atomic<int>& c) : count(c) { count.fetch_add(1, std::memory_order_relaxed); }
        ~AnalysisJobGuard() { count.fetch_sub(1, std::memory_order_relaxed); }
    };

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
    {
        ChessApp* app = nullptr;

        if (message == WM_NCCREATE)
        {
            auto create = reinterpret_cast<CREATESTRUCTW*>(lParam);
            app = reinterpret_cast<ChessApp*>(create->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
            app->hwnd_ = hwnd;
        }
        else
        {
            app = reinterpret_cast<ChessApp*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        }

        if (app)
            return app->HandleMessage(message, wParam, lParam);

        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    static LRESULT CALLBACK OptionsPopupWndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
    {
        ChessApp* app = nullptr;

        if (message == WM_NCCREATE)
        {
            auto create = reinterpret_cast<CREATESTRUCTW*>(lParam);
            app = reinterpret_cast<ChessApp*>(create->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
        }
        else
        {
            app = reinterpret_cast<ChessApp*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        }

        switch (message)
        {
        case WM_ACTIVATE:
            if (LOWORD(wParam) == WA_INACTIVE && app)
            {
                app->CloseOptionsPopup();
                return 0;
            }
            break;

        case WM_COMMAND:
            if (app && app->HandleOptionsPopupCommand(LOWORD(wParam), HIWORD(wParam)))
                return 0;
            break;

        case WM_CLOSE:
            if (app)
                app->CloseOptionsPopup();
            else
                DestroyWindow(hwnd);
            return 0;

        case WM_NCDESTROY:
            if (app)
                app->OnOptionsPopupDestroyed(hwnd);
            break;
        }

        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam)
    {
        switch (message)
        {
        case WM_SIZE:
        {
            if (wParam == SIZE_MINIMIZED)
                return 0;

            const UINT width = std::max<UINT>(1, LOWORD(lParam));
            const UINT height = std::max<UINT>(1, HIWORD(lParam));

            LayoutControls(width);

            if (renderTarget_)
            {
                const HRESULT resizeHr = renderTarget_->Resize(D2D1::SizeU(width, height));
                if (resizeHr == D2DERR_RECREATE_TARGET || FAILED(resizeHr))
                    DiscardDeviceResources();
            }

            // Redraw parent and child controls. Without WS_CLIPCHILDREN plus this
            // full child redraw, Direct2D can visually paint over the Win32 menu
            // controls while the window is being resized.
            RedrawWindow(hwnd_, nullptr, nullptr,
                RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
            return 0;
        }

        case WM_DISPLAYCHANGE:
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;

        case WM_UCI_LOG_UPDATED:
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;

        case WM_STARTUP_ENGINE_READY:
        {
            EngineCandidate* candidate = reinterpret_cast<EngineCandidate*>(lParam);
            if (candidate)
            {
                if (static_cast<unsigned int>(wParam) == startupEngineLoadToken_.load(std::memory_order_acquire))
                    OnStartupEngineCandidateReady(*candidate);
                delete candidate;
            }
            return 0;
        }

        case WM_STARTUP_ENGINE_DONE:
            if (static_cast<unsigned int>(wParam) == startupEngineLoadToken_.load(std::memory_order_acquire))
                OnStartupEngineDiscoveryDone();
            return 0;

        case WM_STARTUP_SLOT_READY:
        {
            StartupEngineSlotResult* result = reinterpret_cast<StartupEngineSlotResult*>(lParam);
            if (result)
            {
                if (static_cast<unsigned int>(wParam) == startupEngineSlotToken_.load(std::memory_order_acquire))
                    OnStartupEngineSlotReady(*result);
                delete result;
            }
            return 0;
        }

        case WM_DEFER_ANALYSIS_RESTART:
            analysisRestartMessageQueued_ = false;
            TryApplyPendingAnalysisRestart();
            return 0;

        case WM_TIMER:
            UpdateGameClockFromTick();
            TryApplyPendingAnalysisEngineRestart();
            TryApplyPendingAnalysisRestart();
            if (engineThinking_ || IsClockEnabled() || analysisEngineRestartPending_ || analysisRestartPending_)
                InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;

        case WM_VSCROLL:
            if (HandleCustomOptionScroll(reinterpret_cast<HWND>(lParam), LOWORD(wParam)))
                return 0;
            break;

        case WM_MOUSEWHEEL:
        {
            POINT screenPoint{ static_cast<SHORT>(LOWORD(lParam)), static_cast<SHORT>(HIWORD(lParam)) };
            if (HandleCustomOptionMouseWheel(screenPoint, GET_WHEEL_DELTA_WPARAM(wParam)))
                return 0;
            break;
        }

        case WM_CONTEXTMENU:
        {
            HWND source = reinterpret_cast<HWND>(wParam);
            POINT screenPoint{};
            if (static_cast<LONG>(lParam) == -1)
            {
                RECT rect{};
                if (source && GetWindowRect(source, &rect))
                {
                    screenPoint.x = rect.left;
                    screenPoint.y = rect.bottom;
                }
                else
                {
                    GetCursorPos(&screenPoint);
                }
            }
            else
            {
                screenPoint.x = GET_X_LPARAM(lParam);
                screenPoint.y = GET_Y_LPARAM(lParam);
            }

            if (source == humanTimeCheck_)
            {
                ShowHumanTimeOptionsPopup(screenPoint);
                return 0;
            }
            if (source == instantReplyCheck_)
            {
                ShowInstantReplyOptionsPopup(screenPoint);
                return 0;
            }
            if (source == exportGifButton_)
            {
                ShowGifExportOptionsPopup(screenPoint);
                return 0;
            }
            break;
        }

        case WM_COMMAND:
        {
            const int id = LOWORD(wParam);
            if (suppressControlChangeRestart_)
            {
                // Internal SetWindowTextW calls used to normalize edit boxes can
                // synchronously fire EN_CHANGE.  Do not treat those as user
                // changes or they recursively restart analysis from inside
                // ReadAnalysisEngineSettings().
                if (id == ID_LINES_COUNT_EDIT || id == ID_ENGINE_TIMEOUT_EDIT ||
                    id == ID_ENGINE_THREADS_EDIT || id == ID_CLOCK_EDIT ||
                    id == ID_HUMAN_DEPTH_OFFSET_EDIT || id == ID_MOVE_DELAY_EDIT || IsCustomOptionEditId(id))
                    return 0;
            }
            if (id == ID_PRIMARY_ENGINE_COMBO || id == ID_SECONDARY_ENGINE_COMBO)
            {
                if (HIWORD(wParam) == CBN_SELCHANGE || HIWORD(wParam) == CBN_SELENDOK)
                    OnEngineSelectionCommitted(id);
                return 0;
            }
            if (id == ID_MAX_STRENGTH_CHECK || id == ID_SECONDARY_MAX_STRENGTH_CHECK)
            {
                EnforceMaxStrengthForEnginesWithoutElo(true);
                UpdateControlEnabledState();
                UpdateGameStatus();
                RestartPositionAnalysisForCurrentMode();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
            if (id == ID_SECONDARY_USE_ANALYSIS_CHECK)
            {
                RequestAnalysisEngineRestartDeferred(L"Use for analysis changed");
                UpdateControlEnabledState();
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
            if (id == ID_MODE_PLAY_STOCKFISH_RADIO || id == ID_MODE_ANALYZE_POSITION_RADIO || id == ID_MODE_ENGINE_VS_ENGINE_RADIO || id == ID_MODE_REMOTE_PLAY_RADIO || id == ID_MODE_NO_OPERATION_RADIO)
            {
                AppMode mode = AppMode::PlayStockfish;
                if (id == ID_MODE_ANALYZE_POSITION_RADIO)
                    mode = AppMode::AnalyzePosition;
                else if (id == ID_MODE_ENGINE_VS_ENGINE_RADIO)
                    mode = AppMode::EngineVsEngine;
                else if (id == ID_MODE_REMOTE_PLAY_RADIO)
                    mode = AppMode::RemotePlay;
                else if (id == ID_MODE_NO_OPERATION_RADIO)
                    mode = AppMode::NoOperation;
                OnAppModeChanged(mode);
                return 0;
            }
            if (id == ID_LINES_COUNT_EDIT)
            {
                if (HIWORD(wParam) == EN_CHANGE)
                {
                    RequestAnalysisRestartDeferred(L"line count changed", false);
                    ScheduleMaybeStartEngineMove();
                    InvalidateRect(hwnd_, nullptr, FALSE);
                }
                return 0;
            }
            if (id == ID_MOVE_DELAY_EDIT)
            {
                if (HIWORD(wParam) == EN_CHANGE)
                {
                    UpdateGameStatus();
                    InvalidateRect(hwnd_, nullptr, FALSE);
                }
                return 0;
            }
            if (id == ID_RANDOMIZE_LINES_CHECK)
            {
                engineStatusText_ = IsRandomizeLinesEnabled()
                    ? L"Engine move randomization enabled: playing engines choose randomly from the Lines count."
                    : L"Engine move randomization disabled.";
                ScheduleMaybeStartEngineMove();
                UpdateControlEnabledState();
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
            if (id == ID_SHOW_LINES_CHECK)
            {
                return 0;
            }
            if (id == ID_EVALUATE_MOVES_CHECK)
            {
                if (IsMoveEvaluationEnabled())
                {
                    if (ShouldUseMoveReviewInsteadOfLivePositionAnalysis())
                        ++positionAnalysisToken_;
                    AnalyzeAllUnanalyzedMoves();
                }
                else
                {
                    CancelAllAnalysisTokens();
                    pgnMoveAnalysisActive_ = false;
                    pgnMoveAnalysisRestartPending_ = false;
                    pgnFirstPassActive_ = false;
                    pgnFirstPassDone_ = 0;
                    pgnFirstPassTotal_ = 0;
                    engineStatusText_ = L"PGN move analysis cancelled.";
                    RequestAnalysisRestartDeferred(L"move evaluation disabled", true);
                }
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
            if (id == ID_FULL_CONTINUOUS_ANALYSIS_CHECK)
            {
                RequestAnalysisRestartDeferred(IsFullContinuousAnalysisEnabled() ? L"full game analysis enabled" : L"focused move analysis enabled", true);
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
            if (id == ID_FIXED_DEPTH_ANALYSIS_CHECK)
            {
                pgnFirstPassActive_ = false;
                pgnFirstPassDone_ = 0;
                pgnFirstPassTotal_ = 0;
                fixedDepthLastPositionAnalysisKey_.clear();
                engineStatusText_ = IsFixedDepthAnalysisEnabled()
                    ? L"Fixed Depth analysis enabled: one max-strength fixed-depth search per position."
                    : L"Fixed Depth analysis disabled: progressive/deep analysis restored.";
                RequestAnalysisRestartDeferred(L"fixed-depth analysis setting changed", true);
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
            if (id == ID_REMOTE_EVAL_CHECK)
            {
                remoteEvalEnabled_ = remoteEvalCheck_ && SendMessageW(remoteEvalCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
                RequestAnalysisRestartDeferred(remoteEvalEnabled_ ? L"remote eval enabled" : L"remote eval disabled", false);
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
            if (id == ID_REMOTE_PLAY_AS_ENGINE_CHECK)
            {
                engineStatusText_ = IsRemotePlayAsEngineEnabled()
                    ? L"Remote Play: primary engine will play your side."
                    : L"Remote Play: manual client moves enabled.";
                ScheduleMaybeStartEngineMove();
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
            if (id == ID_CLOCK_EDIT)
            {
                if (HIWORD(wParam) == EN_CHANGE)
                    ResetGameClockFromInput(false);
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
            if (id == ID_HUMAN_MOVE_CHECK || id == ID_HUMAN_TIME_CHECK || id == ID_INSTANT_REPLY_CHECK)
            {
                if (id == ID_INSTANT_REPLY_CHECK)
                    engineStatusText_ = IsInstantReplyEnabled() ? L"Instant reply enabled: right-click for secondary depth-8 instant conditions." : L"Instant reply disabled.";
                else
                    engineStatusText_ = IsHumanMoveEnabled()
                    ? L"Human bot enabled for primary engine move choice."
                    : L"Human bot disabled; primary engine plays raw best move.";
                UpdateControlEnabledState();
                ScheduleMaybeStartEngineMove();
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
            if (id == ID_HUMAN_ELO_EDIT || id == ID_HUMAN_DEPTH_OFFSET_EDIT)
            {
                if (HIWORD(wParam) == EN_CHANGE)
                {
                    ScheduleMaybeStartEngineMove();
                    UpdateGameStatus();
                    InvalidateRect(hwnd_, nullptr, FALSE);
                }
                return 0;
            }
            if (id == ID_DRAWS_CHECK)
            {
                if (HIWORD(wParam) == BN_CLICKED)
                {
                    if (!DrawsEnabled())
                    {
                        ClearOptionalDrawState();
                        gameOver_ = false;
                        engineStatusText_ = L"Optional draws disabled.";
                    }
                    else
                    {
                        CheckEnabledDrawRulesAfterMove();
                        engineStatusText_ = L"Optional draws enabled: threefold repetition and lone-knight draw.";
                    }
                    ScheduleMaybeStartEngineMove();
                    UpdateGameStatus();
                    InvalidateRect(hwnd_, nullptr, FALSE);
                }
                return 0;
            }
            if (id == ID_ENGINE_TIMEOUT_EDIT || id == ID_ENGINE_THREADS_EDIT)
            {
                if (HIWORD(wParam) == EN_CHANGE)
                    RequestAnalysisRestartDeferred(L"engine analysis setting changed", false);
                UpdateGameStatus();
                return 0;
            }
            if (id == ID_UCI_CONFIG_SWITCH_BUTTON)
            {
                SwitchUciConfigEditorTarget();
                return 0;
            }
            if (id == ID_UCI_CONFIG_SAVE_BUTTON)
            {
                SaveUciConfigFiles(true);
                return 0;
            }
            if (id == ID_UCI_CONFIG_EDIT)
            {
                if (HIWORD(wParam) == EN_CHANGE && !suppressUciConfigEditChange_)
                    StoreCurrentUciConfigFromEditor();
                return 0;
            }
            int customOptionSlot = 0;
            if (IsCustomOptionEditId(id, &customOptionSlot))
            {
                if (HIWORD(wParam) == EN_CHANGE && !suppressControlChangeRestart_)
                    ApplyCustomOptionEditChange(customOptionSlot);
                return 0;
            }
            if (id == ID_DEPTH_DOWN_BUTTON || id == ID_DEPTH_UP_BUTTON ||
                id == ID_SECONDARY_DEPTH_DOWN_BUTTON || id == ID_SECONDARY_DEPTH_UP_BUTTON)
            {
                const bool secondary = id == ID_SECONDARY_DEPTH_DOWN_BUTTON || id == ID_SECONDARY_DEPTH_UP_BUTTON;
                const int delta = (id == ID_DEPTH_UP_BUTTON || id == ID_SECONDARY_DEPTH_UP_BUTTON) ? 1 : -1;
                AdjustDepthEdit(secondary ? secondaryDepthEdit_ : depthEdit_, delta);
                return 0;
            }
            if (id == ID_ENGINE_THREADS_DOWN_BUTTON || id == ID_ENGINE_THREADS_UP_BUTTON)
            {
                const int delta = id == ID_ENGINE_THREADS_UP_BUTTON ? 1 : -1;
                AdjustEngineThreads(delta);
                return 0;
            }
            if (id == ID_HUMAN_DEPTH_OFFSET_DOWN_BUTTON || id == ID_HUMAN_DEPTH_OFFSET_UP_BUTTON)
            {
                const int delta = id == ID_HUMAN_DEPTH_OFFSET_UP_BUTTON ? 1 : -1;
                AdjustHumanDepthOffset(delta);
                return 0;
            }
            if (id == ID_CANCEL_ANALYSIS_BUTTON)
            {
                CancelAnalysisNow(L"manual cancel analysis");
                return 0;
            }
            if (id == ID_CANCEL_PLAY_ENGINE_BUTTON)
            {
                CancelPlayEngineNow(L"manual cancel play engine");
                return 0;
            }
            if (id == ID_PLAY_WHITE_RADIO || id == ID_PLAY_BLACK_RADIO)
            {
                OnPlayerColorChanged(id == ID_PLAY_WHITE_RADIO ? PieceColor::White : PieceColor::Black);
                return 0;
            }
            if (id == ID_SWAP_ENGINE_SIDES_BUTTON)
            {
                SwapEngineSides();
                return 0;
            }
            if (id == ID_SOUND_TOGGLE_BUTTON)
            {
                ToggleSoundsEnabled();
                return 0;
            }
            if (id == ID_LOAD_PGN_BUTTON)
            {
                LoadPgnFromFileDialog();
                return 0;
            }
            if (id == ID_LOAD_GIF_BUTTON)
            {
                LoadGifFromFileDialog();
                return 0;
            }
            if (id == ID_PASTE_PGN_BUTTON)
            {
                PastePgnFromClipboard();
                return 0;
            }
            if (id == ID_COPY_PGN_BUTTON)
            {
                CopyPgnToClipboard();
                return 0;
            }
            if (id == ID_SAVE_PGN_BUTTON)
            {
                SavePgnToFileDialog();
                return 0;
            }
            if (id == ID_EXPORT_GIF_BUTTON)
            {
                ExportGifToFileDialog();
                return 0;
            }
            if (id == ID_FIRST_MOVE_BUTTON)
            {
                JumpMoveHistoryToStart();
                return 0;
            }
            if (id == ID_PREV_MOVE_BUTTON)
            {
                NavigateMoveHistory(-1);
                return 0;
            }
            if (id == ID_NEXT_MOVE_BUTTON)
            {
                NavigateMoveHistory(1);
                return 0;
            }
            if (id == ID_LAST_MOVE_BUTTON)
            {
                JumpMoveHistoryToEnd();
                return 0;
            }
            return 0;
        }

        case WM_LBUTTONDBLCLK:
        {
            CloseOptionsPopup();
            SetFocus(hwnd_);
            const int x = GET_X_LPARAM(lParam);
            const int y = GET_Y_LPARAM(lParam);
            if (appMode_ == AppMode::NoOperation)
                OnBoardEditDoubleClick(x, y);
            return 0;
        }

        case WM_LBUTTONDOWN:
        {
            CloseOptionsPopup();
            SetFocus(hwnd_);
            const int x = GET_X_LPARAM(lParam);
            const int y = GET_Y_LPARAM(lParam);
            if (appMode_ == AppMode::NoOperation)
            {
                OnBoardEditLeftDown(x, y);
            }
            else
            {
                if (HandleBrilliantWhyClick(static_cast<float>(x), static_cast<float>(y)))
                    return 0;
                if (HandleAnalysisLineClick(static_cast<float>(x), static_cast<float>(y)))
                    return 0;
                if (HandleQualityNavClick(static_cast<float>(x), static_cast<float>(y)))
                    return 0;
                if (HandleQualityStatClick(static_cast<float>(x), static_cast<float>(y)))
                    return 0;
                OnPlayableLeftDown(x, y);
            }
            return 0;
        }

        case WM_LBUTTONUP:
        {
            const int x = GET_X_LPARAM(lParam);
            const int y = GET_Y_LPARAM(lParam);
            if (appMode_ == AppMode::NoOperation)
                OnBoardEditLeftUp(x, y);
            else
                OnPlayableLeftUp(x, y);
            return 0;
        }

        case WM_RBUTTONDOWN:
        {
            CloseOptionsPopup();
            SetFocus(hwnd_);

            // In board-edit copy mode, right-click is a dedicated cancel action.
            // Consume the click so the normal board-edit context menu does not
            // open immediately after the floating copy piece is dismissed.
            if (appMode_ == AppMode::NoOperation && boardEditCopyActive_)
            {
                ClearBoardEditCopyMode(false);
                engineStatusText_ = L"Board-edit copy mode cancelled.";
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }

            const int x = GET_X_LPARAM(lParam);
            const int y = GET_Y_LPARAM(lParam);
            OnRightClick(x, y);
            return 0;
        }

        case WM_MOUSEMOVE:
        {
            const int x = GET_X_LPARAM(lParam);
            const int y = GET_Y_LPARAM(lParam);
            Square oldHover = hover_;
            hover_ = PointToSquare(static_cast<float>(x), static_cast<float>(y));
            if (playableDragging_)
                OnPlayableMouseMove(x, y);
            if (boardEditDragging_)
                OnBoardEditMouseMove(x, y);
            if (boardEditCopyActive_)
            {
                boardEditCopyX_ = static_cast<float>(x);
                boardEditCopyY_ = static_cast<float>(y);
            }
            if (hover_ != oldHover || boardEditDragging_ || playableDragging_ || boardEditCopyActive_)
                InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;
        }

        case WM_KEYDOWN:
            if (wParam == VK_ESCAPE)
            {
                DestroyWindow(hwnd_);
                return 0;
            }
            if (wParam == 'R')
            {
                ResetBoard();
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                if (appMode_ != AppMode::NoOperation)
                    StartPositionAnalysis(BuildFen());
                ScheduleMaybeStartEngineMove();
                return 0;
            }
            return 0;

        case WM_STOCKFISH_MOVE:
        {
            EngineReply* reply = reinterpret_cast<EngineReply*>(lParam);
            OnStockfishMove(reply);
            delete reply;
            return 0;
        }

        case WM_ANALYSIS_DONE:
        {
            AnalysisReply* reply = reinterpret_cast<AnalysisReply*>(lParam);
            OnAnalysisDone(reply);
            delete reply;
            return 0;
        }

        case WM_PGN_ANALYSIS_IDLE:
        {
            OnPgnMoveAnalysisWorkerIdle(static_cast<unsigned int>(wParam));
            return 0;
        }

        case WM_REMOTE_HTTP:
        {
            RemoteHttpRequest* request = reinterpret_cast<RemoteHttpRequest*>(lParam);
            if (request)
                request->response = HandleRemoteHttpRequest(request->method, request->path, request->body);
            return 0;
        }

        case WM_DEFER_ENGINE_START:
        {
            engineStartQueued_ = false;
            MaybeStartEngineMove();
            return 0;
        }

        case WM_PAINT:
            OnPaint();
            return 0;

        case WM_CLOSE:
            ForceTerminateEverythingNow();
            return 0;

        case WM_DESTROY:
            ForceTerminateEverythingNow();
            return 0;
        }

        return DefWindowProcW(hwnd_, message, wParam, lParam);
    }

    HRESULT CreateDeviceIndependentResources()
    {
        HR_CHECK(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, d2dFactory_.GetAddressOf()));

        HR_CHECK(DWriteCreateFactory(
            DWRITE_FACTORY_TYPE_SHARED,
            __uuidof(IDWriteFactory),
            reinterpret_cast<IUnknown**>(dwriteFactory_.GetAddressOf())
        ));

        HR_CHECK(CoCreateInstance(
            CLSID_WICImagingFactory,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(wicFactory_.GetAddressOf())
        ));

        return S_OK;
    }

    static std::wstring AssetPath(const std::wstring& relative)
    {
        wchar_t modulePath[MAX_PATH]{};
        GetModuleFileNameW(nullptr, modulePath, MAX_PATH);
        return DirectoryOf(modulePath) + L"\\assets\\" + relative;
    }

    HRESULT LoadBitmapFromFile(const std::wstring& path, ComPtr<ID2D1Bitmap>& outBitmap)
    {
        outBitmap.Reset();
        if (!wicFactory_ || !renderTarget_ || path.empty())
            return E_FAIL;
        if (!FileExists(path))
            return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);

        ComPtr<IWICBitmapDecoder> decoder;
        HRESULT hr = wicFactory_->CreateDecoderFromFilename(
            path.c_str(),
            nullptr,
            GENERIC_READ,
            WICDecodeMetadataCacheOnLoad,
            decoder.GetAddressOf()
        );
        if (FAILED(hr))
            return hr;

        ComPtr<IWICBitmapFrameDecode> frame;
        hr = decoder->GetFrame(0, frame.GetAddressOf());
        if (FAILED(hr))
            return hr;

        ComPtr<IWICFormatConverter> converter;
        hr = wicFactory_->CreateFormatConverter(converter.GetAddressOf());
        if (FAILED(hr))
            return hr;

        hr = converter->Initialize(
            frame.Get(),
            GUID_WICPixelFormat32bppPBGRA,
            WICBitmapDitherTypeNone,
            nullptr,
            0.0,
            WICBitmapPaletteTypeMedianCut
        );
        if (FAILED(hr))
            return hr;

        return renderTarget_->CreateBitmapFromWicBitmap(converter.Get(), nullptr, outBitmap.GetAddressOf());
    }

    bool LoadGifPieceSpriteFromFile(const std::wstring& path, GifPieceSprite& outSprite)
    {
        outSprite = {};
        if (!wicFactory_ || path.empty())
            return false;
        if (!FileExists(path))
            return false;

        ComPtr<IWICBitmapDecoder> decoder;
        HRESULT hr = wicFactory_->CreateDecoderFromFilename(
            path.c_str(),
            nullptr,
            GENERIC_READ,
            WICDecodeMetadataCacheOnLoad,
            decoder.GetAddressOf());
        if (FAILED(hr))
            return false;

        ComPtr<IWICBitmapFrameDecode> frame;
        hr = decoder->GetFrame(0, frame.GetAddressOf());
        if (FAILED(hr))
            return false;

        UINT width = 0;
        UINT height = 0;
        hr = frame->GetSize(&width, &height);
        if (FAILED(hr) || width == 0 || height == 0)
            return false;

        ComPtr<IWICFormatConverter> converter;
        hr = wicFactory_->CreateFormatConverter(converter.GetAddressOf());
        if (FAILED(hr))
            return false;

        hr = converter->Initialize(
            frame.Get(),
            GUID_WICPixelFormat32bppPBGRA,
            WICBitmapDitherTypeNone,
            nullptr,
            0.0,
            WICBitmapPaletteTypeMedianCut);
        if (FAILED(hr))
            return false;

        outSprite.width = width;
        outSprite.height = height;
        outSprite.pixels.resize(static_cast<size_t>(width) * static_cast<size_t>(height) * 4u);
        hr = converter->CopyPixels(nullptr, width * 4, static_cast<UINT>(outSprite.pixels.size()), outSprite.pixels.data());
        if (FAILED(hr))
        {
            outSprite = {};
            return false;
        }
        return true;
    }

    void LoadGifPieceSprites()
    {
        LoadGifPieceSpriteFromFile(AssetPath(L"pieces\\white_king.png"), whiteKingGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"pieces\\white_queen.png"), whiteQueenGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"pieces\\white_rook.png"), whiteRookGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"pieces\\white_bishop.png"), whiteBishopGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"pieces\\white_knight.png"), whiteKnightGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"pieces\\white_pawn.png"), whitePawnGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"pieces\\black_king.png"), blackKingGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"pieces\\black_queen.png"), blackQueenGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"pieces\\black_rook.png"), blackRookGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"pieces\\black_bishop.png"), blackBishopGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"pieces\\black_knight.png"), blackKnightGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"pieces\\black_pawn.png"), blackPawnGifSprite_);
    }

    void LoadGifQualitySprites()
    {
        LoadGifPieceSpriteFromFile(AssetPath(L"icons\\opening.png"), qualityBookGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"icons\\splendid.png"), qualityBrilliantGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"icons\\best.png"), qualityBestGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"icons\\excellent.png"), qualityExcellentGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"icons\\perfect.png"), qualityGreatGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"icons\\okay.png"), qualityGoodGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"icons\\inaccuracy.png"), qualityInaccuracyGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"icons\\mistake.png"), qualityMistakeGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"icons\\blunder.png"), qualityBlunderGifSprite_);
        LoadGifPieceSpriteFromFile(AssetPath(L"icons\\forced.png"), qualityUnavailableGifSprite_);
    }

    void LoadAssetBitmaps()
    {
        LoadBitmapFromFile(AssetPath(L"icons\\opening.png"), qualityIconBook_);
        LoadBitmapFromFile(AssetPath(L"icons\\splendid.png"), qualityIconBrilliant_);
        LoadBitmapFromFile(AssetPath(L"icons\\best.png"), qualityIconBest_);
        LoadBitmapFromFile(AssetPath(L"icons\\excellent.png"), qualityIconExcellent_);
        LoadBitmapFromFile(AssetPath(L"icons\\perfect.png"), qualityIconGreat_);
        LoadBitmapFromFile(AssetPath(L"icons\\okay.png"), qualityIconGood_);
        LoadBitmapFromFile(AssetPath(L"icons\\inaccuracy.png"), qualityIconInaccuracy_);
        LoadBitmapFromFile(AssetPath(L"icons\\mistake.png"), qualityIconMistake_);
        LoadBitmapFromFile(AssetPath(L"icons\\blunder.png"), qualityIconBlunder_);
        LoadBitmapFromFile(AssetPath(L"icons\\forced.png"), qualityIconUnavailable_);

        LoadBitmapFromFile(AssetPath(L"pieces\\white_king.png"), whiteKingIcon_);
        LoadBitmapFromFile(AssetPath(L"pieces\\white_queen.png"), whiteQueenIcon_);
        LoadBitmapFromFile(AssetPath(L"pieces\\white_rook.png"), whiteRookIcon_);
        LoadBitmapFromFile(AssetPath(L"pieces\\white_bishop.png"), whiteBishopIcon_);
        LoadBitmapFromFile(AssetPath(L"pieces\\white_knight.png"), whiteKnightIcon_);
        LoadBitmapFromFile(AssetPath(L"pieces\\white_pawn.png"), whitePawnIcon_);
        LoadBitmapFromFile(AssetPath(L"pieces\\black_king.png"), blackKingIcon_);
        LoadBitmapFromFile(AssetPath(L"pieces\\black_queen.png"), blackQueenIcon_);
        LoadBitmapFromFile(AssetPath(L"pieces\\black_rook.png"), blackRookIcon_);
        LoadBitmapFromFile(AssetPath(L"pieces\\black_bishop.png"), blackBishopIcon_);
        LoadBitmapFromFile(AssetPath(L"pieces\\black_knight.png"), blackKnightIcon_);
        LoadBitmapFromFile(AssetPath(L"pieces\\black_pawn.png"), blackPawnIcon_);

        // ID2D1Bitmap is tied to the window render target and cannot be read back
        // directly by the WIC/GDI GIF renderer. Load a CPU pixel copy from the
        // exact same assets/pieces PNG files used by the board so exported GIFs
        // use the identical piece set instead of falling back to Unicode glyphs.
        LoadGifPieceSprites();
        LoadGifQualitySprites();
    }

    ID2D1Bitmap* QualityIconForMoveQuality(MoveQualityKind kind, bool engineTopMove) const
    {
        if (kind == MoveQualityKind::ByTheBook)
            return qualityIconBook_.Get();
        if (engineTopMove && kind == MoveQualityKind::Best)
            return qualityIconBest_.Get();
        switch (kind)
        {
        case MoveQualityKind::ByTheBook: return qualityIconBook_.Get();
        case MoveQualityKind::Brilliant: return qualityIconBrilliant_.Get();
        case MoveQualityKind::Best: return qualityIconBest_.Get();
        case MoveQualityKind::Excellent: return qualityIconExcellent_.Get();
        case MoveQualityKind::Great: return qualityIconGreat_.Get();
        case MoveQualityKind::Good: return qualityIconGood_.Get();
        case MoveQualityKind::Inaccuracy: return qualityIconInaccuracy_.Get();
        case MoveQualityKind::Mistake: return qualityIconMistake_.Get();
        case MoveQualityKind::Blunder: return qualityIconBlunder_.Get();
        case MoveQualityKind::AnalysisUnavailable: return qualityIconUnavailable_.Get();
        default: return nullptr;
        }
    }

    ID2D1Bitmap* PieceIconForPiece(const Piece& piece) const
    {
        if (piece.color == PieceColor::White)
        {
            switch (piece.type)
            {
            case PieceType::King: return whiteKingIcon_.Get();
            case PieceType::Queen: return whiteQueenIcon_.Get();
            case PieceType::Rook: return whiteRookIcon_.Get();
            case PieceType::Bishop: return whiteBishopIcon_.Get();
            case PieceType::Knight: return whiteKnightIcon_.Get();
            case PieceType::Pawn: return whitePawnIcon_.Get();
            default: return nullptr;
            }
        }
        if (piece.color == PieceColor::Black)
        {
            switch (piece.type)
            {
            case PieceType::King: return blackKingIcon_.Get();
            case PieceType::Queen: return blackQueenIcon_.Get();
            case PieceType::Rook: return blackRookIcon_.Get();
            case PieceType::Bishop: return blackBishopIcon_.Get();
            case PieceType::Knight: return blackKnightIcon_.Get();
            case PieceType::Pawn: return blackPawnIcon_.Get();
            default: return nullptr;
            }
        }
        return nullptr;
    }

    bool InitializeDirectSound()
    {
        if (directSound_)
            return true;

        HRESULT hr = DirectSoundCreate8(nullptr, directSound_.GetAddressOf(), nullptr);
        if (FAILED(hr) || !directSound_)
        {
            engineStatusText_ = L"DirectSound init failed; move sounds disabled.";
            return false;
        }

        hr = directSound_->SetCooperativeLevel(hwnd_, DSSCL_PRIORITY);
        if (FAILED(hr))
            hr = directSound_->SetCooperativeLevel(hwnd_, DSSCL_NORMAL);

        if (FAILED(hr))
        {
            directSound_.Reset();
            engineStatusText_ = L"DirectSound cooperative level failed; move sounds disabled.";
            return false;
        }

        return true;
    }

    void LoadSoundAssets()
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

    void PlayMoveSound(bool capture)
    {
        if (!soundsEnabled_)
            return;

        if (capture)
            captureSound_.Play();
        else
            moveSound_.Play();
    }

    void PlayInvalidSound()
    {
        // Invalid/error-click sound intentionally disabled.
    }

    HRESULT CreateDeviceResources()
    {
        if (renderTarget_)
            return S_OK;

        RECT rc{};
        GetClientRect(hwnd_, &rc);
        const D2D1_SIZE_U size = D2D1::SizeU(
            static_cast<UINT>(rc.right - rc.left),
            static_cast<UINT>(rc.bottom - rc.top)
        );

        HR_CHECK(d2dFactory_->CreateHwndRenderTarget(
            D2D1::RenderTargetProperties(),
            D2D1::HwndRenderTargetProperties(hwnd_, size),
            renderTarget_.GetAddressOf()
        ));

        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0xF0D9B5), lightSquareBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0xB58863), darkSquareBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x7FB069, 0.78f), selectedBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x4A90E2, 0.28f), hoverBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x90CAF9, 0.36f), lastMoveHighlightBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0xBDBDBD, 0.46f), premoveHighlightBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0xFFFFFF), whitePieceBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x111111), blackPieceBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x202020), outlineBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0xF7F7F7), uiTextBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x1E1E1E), backgroundBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x212121, 0.34f), legalMoveBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0xFFD166, 0.62f), legalCaptureBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0xE63946, 0.55f), checkBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x101010, 0.94f), debugPanelBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0xC8E6C9), debugTextBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0xEEEEEE), evalWhiteBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x111111), evalBlackBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x2D2D2D), evalFrameBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x4A90E2, 0.88f), bestMoveArrowBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x000000, 0.82f), evalLabelBackgroundBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0xFFFFFF), evalLabelTextBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x4CAF50), badgeFillBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0xFFFFFF), badgeTextLightBrush_.GetAddressOf()));
        HR_CHECK(renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x111111), badgeTextDarkBrush_.GetAddressOf()));

        LoadAssetBitmaps();

        return S_OK;
    }

    void DiscardDeviceResources()
    {
        renderTarget_.Reset();
        lightSquareBrush_.Reset();
        darkSquareBrush_.Reset();
        selectedBrush_.Reset();
        hoverBrush_.Reset();
        premoveHighlightBrush_.Reset();
        whitePieceBrush_.Reset();
        blackPieceBrush_.Reset();
        outlineBrush_.Reset();
        uiTextBrush_.Reset();
        backgroundBrush_.Reset();
        legalMoveBrush_.Reset();
        legalCaptureBrush_.Reset();
        checkBrush_.Reset();
        debugPanelBrush_.Reset();
        debugTextBrush_.Reset();
        evalWhiteBrush_.Reset();
        evalBlackBrush_.Reset();
        evalFrameBrush_.Reset();
        bestMoveArrowBrush_.Reset();
        evalLabelBackgroundBrush_.Reset();
        evalLabelTextBrush_.Reset();
        badgeFillBrush_.Reset();
        badgeTextLightBrush_.Reset();
        badgeTextDarkBrush_.Reset();

        qualityIconBook_.Reset();
        qualityIconBrilliant_.Reset();
        qualityIconBest_.Reset();
        qualityIconExcellent_.Reset();
        qualityIconGreat_.Reset();
        qualityIconGood_.Reset();
        qualityIconInaccuracy_.Reset();
        qualityIconMistake_.Reset();
        qualityIconBlunder_.Reset();
        qualityIconUnavailable_.Reset();

        whiteKingIcon_.Reset();
        whiteQueenIcon_.Reset();
        whiteRookIcon_.Reset();
        whiteBishopIcon_.Reset();
        whiteKnightIcon_.Reset();
        whitePawnIcon_.Reset();
        blackKingIcon_.Reset();
        blackQueenIcon_.Reset();
        blackRookIcon_.Reset();
        blackBishopIcon_.Reset();
        blackKnightIcon_.Reset();
        blackPawnIcon_.Reset();
    }

    void CreateControls()
    {
        primaryEngineLabel_ = CreateWindowExW(0, L"STATIC", L"Primary Engine", WS_CHILD | WS_VISIBLE, 0, 0, 120, 24, hwnd_, nullptr, instance_, nullptr);
        primaryEngineCombo_ = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST, 0, 0, 260, 220, hwnd_, reinterpret_cast<HMENU>(ID_PRIMARY_ENGINE_COMBO), instance_, nullptr);
        eloLabel_ = CreateWindowExW(0, L"STATIC", L"Elo:", WS_CHILD | WS_VISIBLE, 0, 0, 35, 24, hwnd_, nullptr, instance_, nullptr);
        eloEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_NUMBER | ES_AUTOHSCROLL, 0, 0, 70, 24, hwnd_, reinterpret_cast<HMENU>(ID_ELO_EDIT), instance_, nullptr);
        maxStrengthCheck_ = CreateWindowExW(0, L"BUTTON", L"Max strength", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 120, 24, hwnd_, reinterpret_cast<HMENU>(ID_MAX_STRENGTH_CHECK), instance_, nullptr);
        depthLabel_ = CreateWindowExW(0, L"STATIC", L"Depth:", WS_CHILD | WS_VISIBLE, 0, 0, 52, 24, hwnd_, nullptr, instance_, nullptr);
        depthEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"14", WS_CHILD | WS_VISIBLE | ES_NUMBER | ES_AUTOHSCROLL, 0, 0, 55, 24, hwnd_, reinterpret_cast<HMENU>(ID_DEPTH_EDIT), instance_, nullptr);
        depthDownButton_ = CreateWindowExW(0, L"BUTTON", L"v", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 22, 24, hwnd_, reinterpret_cast<HMENU>(ID_DEPTH_DOWN_BUTTON), instance_, nullptr);
        depthUpButton_ = CreateWindowExW(0, L"BUTTON", L"^", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 22, 24, hwnd_, reinterpret_cast<HMENU>(ID_DEPTH_UP_BUTTON), instance_, nullptr);

        secondaryEngineLabel_ = CreateWindowExW(0, L"STATIC", L"Secondary Engine", WS_CHILD | WS_VISIBLE, 0, 0, 130, 24, hwnd_, nullptr, instance_, nullptr);
        secondaryEngineCombo_ = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST, 0, 0, 260, 220, hwnd_, reinterpret_cast<HMENU>(ID_SECONDARY_ENGINE_COMBO), instance_, nullptr);
        secondaryEloLabel_ = CreateWindowExW(0, L"STATIC", L"Elo:", WS_CHILD | WS_VISIBLE, 0, 0, 35, 24, hwnd_, nullptr, instance_, nullptr);
        secondaryEloEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_NUMBER | ES_AUTOHSCROLL, 0, 0, 70, 24, hwnd_, reinterpret_cast<HMENU>(ID_SECONDARY_ELO_EDIT), instance_, nullptr);
        secondaryMaxStrengthCheck_ = CreateWindowExW(0, L"BUTTON", L"Max strength", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 120, 24, hwnd_, reinterpret_cast<HMENU>(ID_SECONDARY_MAX_STRENGTH_CHECK), instance_, nullptr);
        secondaryDepthLabel_ = CreateWindowExW(0, L"STATIC", L"Depth:", WS_CHILD | WS_VISIBLE, 0, 0, 52, 24, hwnd_, nullptr, instance_, nullptr);
        secondaryDepthEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"14", WS_CHILD | WS_VISIBLE | ES_NUMBER | ES_AUTOHSCROLL, 0, 0, 55, 24, hwnd_, reinterpret_cast<HMENU>(ID_SECONDARY_DEPTH_EDIT), instance_, nullptr);
        secondaryDepthDownButton_ = CreateWindowExW(0, L"BUTTON", L"v", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 22, 24, hwnd_, reinterpret_cast<HMENU>(ID_SECONDARY_DEPTH_DOWN_BUTTON), instance_, nullptr);
        secondaryDepthUpButton_ = CreateWindowExW(0, L"BUTTON", L"^", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 22, 24, hwnd_, reinterpret_cast<HMENU>(ID_SECONDARY_DEPTH_UP_BUTTON), instance_, nullptr);
        secondaryUseForAnalysisCheck_ = CreateWindowExW(0, L"BUTTON", L"Use for analysis", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 140, 24, hwnd_, reinterpret_cast<HMENU>(ID_SECONDARY_USE_ANALYSIS_CHECK), instance_, nullptr);

        modePlayStockfishRadio_ = CreateWindowExW(0, L"BUTTON", L"Play Stockfish", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP, 0, 0, 125, 24, hwnd_, reinterpret_cast<HMENU>(ID_MODE_PLAY_STOCKFISH_RADIO), instance_, nullptr);
        modeAnalyzePositionRadio_ = CreateWindowExW(0, L"BUTTON", L"Evaluate position", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON, 0, 0, 140, 24, hwnd_, reinterpret_cast<HMENU>(ID_MODE_ANALYZE_POSITION_RADIO), instance_, nullptr);
        modeEngineVsEngineRadio_ = CreateWindowExW(0, L"BUTTON", L"Engine 1v1", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON, 0, 0, 110, 24, hwnd_, reinterpret_cast<HMENU>(ID_MODE_ENGINE_VS_ENGINE_RADIO), instance_, nullptr);
        modeRemotePlayRadio_ = CreateWindowExW(0, L"BUTTON", L"Remote Play", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON, 0, 0, 120, 24, hwnd_, reinterpret_cast<HMENU>(ID_MODE_REMOTE_PLAY_RADIO), instance_, nullptr);
        modeNoOperationRadio_ = CreateWindowExW(0, L"BUTTON", L"Board edit", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON, 0, 0, 118, 24, hwnd_, reinterpret_cast<HMENU>(ID_MODE_NO_OPERATION_RADIO), instance_, nullptr);
        showLinesCheck_ = CreateWindowExW(0, L"STATIC", L"Lines:", WS_CHILD | WS_VISIBLE, 0, 0, 46, 24, hwnd_, nullptr, instance_, nullptr);
        linesCountEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"1", WS_CHILD | WS_VISIBLE | ES_NUMBER | ES_AUTOHSCROLL, 0, 0, 42, 24, hwnd_, reinterpret_cast<HMENU>(ID_LINES_COUNT_EDIT), instance_, nullptr);
        randomizeLinesCheck_ = CreateWindowExW(0, L"BUTTON", L"Randomize", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 96, 24, hwnd_, reinterpret_cast<HMENU>(ID_RANDOMIZE_LINES_CHECK), instance_, nullptr);
        evaluateMovesCheck_ = CreateWindowExW(0, L"BUTTON", L"Evaluate position", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 145, 24, hwnd_, reinterpret_cast<HMENU>(ID_EVALUATE_MOVES_CHECK), instance_, nullptr);
        fullContinuousAnalysisCheck_ = CreateWindowExW(0, L"BUTTON", L"Full game deep", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 130, 24, hwnd_, reinterpret_cast<HMENU>(ID_FULL_CONTINUOUS_ANALYSIS_CHECK), instance_, nullptr);
        fixedDepthAnalysisCheck_ = CreateWindowExW(0, L"BUTTON", L"Fixed Depth", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 104, 24, hwnd_, reinterpret_cast<HMENU>(ID_FIXED_DEPTH_ANALYSIS_CHECK), instance_, nullptr);
        remoteEvalCheck_ = CreateWindowExW(0, L"BUTTON", L"Client Eval", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 120, 24, hwnd_, reinterpret_cast<HMENU>(ID_REMOTE_EVAL_CHECK), instance_, nullptr);
        remotePlayAsEngineCheck_ = CreateWindowExW(0, L"BUTTON", L"Play as Engine", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 132, 24, hwnd_, reinterpret_cast<HMENU>(ID_REMOTE_PLAY_AS_ENGINE_CHECK), instance_, nullptr);
        clockLabel_ = CreateWindowExW(0, L"STATIC", L"Clock:", WS_CHILD | WS_VISIBLE, 0, 0, 48, 24, hwnd_, nullptr, instance_, nullptr);
        clockEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_NUMBER | ES_AUTOHSCROLL, 0, 0, 50, 24, hwnd_, reinterpret_cast<HMENU>(ID_CLOCK_EDIT), instance_, nullptr);
        engineTimeoutLabel_ = CreateWindowExW(0, L"STATIC", L"Timeout(s):", WS_CHILD | WS_VISIBLE, 0, 0, 78, 24, hwnd_, nullptr, instance_, nullptr);
        engineTimeoutEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_NUMBER | ES_AUTOHSCROLL, 0, 0, 48, 24, hwnd_, reinterpret_cast<HMENU>(ID_ENGINE_TIMEOUT_EDIT), instance_, nullptr);
        engineThreadsLabel_ = CreateWindowExW(0, L"STATIC", L"Threads:", WS_CHILD | WS_VISIBLE, 0, 0, 128, 24, hwnd_, nullptr, instance_, nullptr);
        engineThreadsEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"4", WS_CHILD | WS_VISIBLE | ES_NUMBER | ES_AUTOHSCROLL, 0, 0, 42, 24, hwnd_, reinterpret_cast<HMENU>(ID_ENGINE_THREADS_EDIT), instance_, nullptr);
        engineThreadsDownButton_ = CreateWindowExW(0, L"BUTTON", L"v", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 22, 24, hwnd_, reinterpret_cast<HMENU>(ID_ENGINE_THREADS_DOWN_BUTTON), instance_, nullptr);
        engineThreadsUpButton_ = CreateWindowExW(0, L"BUTTON", L"^", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 22, 24, hwnd_, reinterpret_cast<HMENU>(ID_ENGINE_THREADS_UP_BUTTON), instance_, nullptr);
        humanDepthOffsetLabel_ = CreateWindowExW(0, L"STATIC", L"Move Depth +/-:", WS_CHILD | WS_VISIBLE, 0, 0, 118, 24, hwnd_, nullptr, instance_, nullptr);
        humanDepthOffsetEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 44, 24, hwnd_, reinterpret_cast<HMENU>(ID_HUMAN_DEPTH_OFFSET_EDIT), instance_, nullptr);
        humanDepthOffsetUpButton_ = CreateWindowExW(0, L"BUTTON", L"+", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 18, 12, hwnd_, reinterpret_cast<HMENU>(ID_HUMAN_DEPTH_OFFSET_UP_BUTTON), instance_, nullptr);
        humanDepthOffsetDownButton_ = CreateWindowExW(0, L"BUTTON", L"-", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 18, 12, hwnd_, reinterpret_cast<HMENU>(ID_HUMAN_DEPTH_OFFSET_DOWN_BUTTON), instance_, nullptr);
        drawsCheck_ = CreateWindowExW(0, L"BUTTON", L"Draws", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 95, 24, hwnd_, reinterpret_cast<HMENU>(ID_DRAWS_CHECK), instance_, nullptr);
        SendMessageW(drawsCheck_, BM_SETCHECK, BST_CHECKED, 0);
        uciConfigSwitchButton_ = CreateWindowExW(0, L"BUTTON", L"Switch to secondary", WS_CHILD | BS_PUSHBUTTON, 0, 0, 132, 24, hwnd_, reinterpret_cast<HMENU>(ID_UCI_CONFIG_SWITCH_BUTTON), instance_, nullptr);
        uciConfigSaveButton_ = CreateWindowExW(0, L"BUTTON", L"Save", WS_CHILD | BS_PUSHBUTTON, 0, 0, 58, 24, hwnd_, reinterpret_cast<HMENU>(ID_UCI_CONFIG_SAVE_BUTTON), instance_, nullptr);
        uciConfigEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_WANTRETURN, 0, 0, 330, 88, hwnd_, reinterpret_cast<HMENU>(ID_UCI_CONFIG_EDIT), instance_, nullptr);
        customPrimaryHeader_ = CreateWindowExW(0, L"STATIC", L"Primary custom", WS_CHILD | WS_VISIBLE, 0, 0, 68, 20, hwnd_, nullptr, instance_, nullptr);
        customSecondaryHeader_ = CreateWindowExW(0, L"STATIC", L"Secondary custom", WS_CHILD | WS_VISIBLE, 0, 0, 74, 20, hwnd_, nullptr, instance_, nullptr);
        customPrimaryPanel_ = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_ETCHEDFRAME, 0, 0, 100, 100, hwnd_, nullptr, instance_, nullptr);
        customSecondaryPanel_ = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_ETCHEDFRAME, 0, 0, 100, 100, hwnd_, nullptr, instance_, nullptr);
        customPrimaryScroll_ = CreateWindowExW(0, L"SCROLLBAR", L"", WS_CHILD | WS_VISIBLE | SBS_VERT, 0, 0, 14, 80, hwnd_, reinterpret_cast<HMENU>(ID_PRIMARY_CUSTOM_SCROLL), instance_, nullptr);
        customSecondaryScroll_ = CreateWindowExW(0, L"SCROLLBAR", L"", WS_CHILD | WS_VISIBLE | SBS_VERT, 0, 0, 14, 80, hwnd_, reinterpret_cast<HMENU>(ID_SECONDARY_CUSTOM_SCROLL), instance_, nullptr);
        customOptionsDivider_ = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_ETCHEDVERT, 0, 0, 2, 97, hwnd_, nullptr, instance_, nullptr);
        for (int i = 0; i < kMaxCustomOptionInputs; ++i)
        {
            primaryCustomOptionLabels_[static_cast<size_t>(i)] = CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 45, 20, hwnd_, nullptr, instance_, nullptr);
            primaryCustomOptionEdits_[static_cast<size_t>(i)] = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 35, 21, hwnd_, reinterpret_cast<HMENU>(ID_PRIMARY_CUSTOM_OPTION_EDIT_BASE + i), instance_, nullptr);
            secondaryCustomOptionLabels_[static_cast<size_t>(i)] = CreateWindowExW(0, L"STATIC", L"", WS_CHILD, 0, 0, 45, 20, hwnd_, nullptr, instance_, nullptr);
            secondaryCustomOptionEdits_[static_cast<size_t>(i)] = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 35, 21, hwnd_, reinterpret_cast<HMENU>(ID_SECONDARY_CUSTOM_OPTION_EDIT_BASE + i), instance_, nullptr);
        }
        cancelAnalysisButton_ = CreateWindowExW(0, L"BUTTON", L"Cancel analysis", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 112, 24, hwnd_, reinterpret_cast<HMENU>(ID_CANCEL_ANALYSIS_BUTTON), instance_, nullptr);
        cancelPlayEngineButton_ = CreateWindowExW(0, L"BUTTON", L"Cancel play engine", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 130, 24, hwnd_, reinterpret_cast<HMENU>(ID_CANCEL_PLAY_ENGINE_BUTTON), instance_, nullptr);

        playWhiteRadio_ = CreateWindowExW(0, L"BUTTON", L"Play White", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP, 0, 0, 96, 24, hwnd_, reinterpret_cast<HMENU>(ID_PLAY_WHITE_RADIO), instance_, nullptr);
        playBlackRadio_ = CreateWindowExW(0, L"BUTTON", L"Play Black", WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON, 0, 0, 96, 24, hwnd_, reinterpret_cast<HMENU>(ID_PLAY_BLACK_RADIO), instance_, nullptr);
        loadPgnButton_ = CreateWindowExW(0, L"BUTTON", L"Load PGN", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 84, 24, hwnd_, reinterpret_cast<HMENU>(ID_LOAD_PGN_BUTTON), instance_, nullptr);
        loadGifButton_ = CreateWindowExW(0, L"BUTTON", L"Load GIF", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 82, 24, hwnd_, reinterpret_cast<HMENU>(ID_LOAD_GIF_BUTTON), instance_, nullptr);
        pastePgnButton_ = CreateWindowExW(0, L"BUTTON", L"Paste PGN", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 88, 24, hwnd_, reinterpret_cast<HMENU>(ID_PASTE_PGN_BUTTON), instance_, nullptr);
        copyPgnButton_ = CreateWindowExW(0, L"BUTTON", L"Copy PGN", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 86, 24, hwnd_, reinterpret_cast<HMENU>(ID_COPY_PGN_BUTTON), instance_, nullptr);
        savePgnButton_ = CreateWindowExW(0, L"BUTTON", L"Save PGN", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 82, 24, hwnd_, reinterpret_cast<HMENU>(ID_SAVE_PGN_BUTTON), instance_, nullptr);
        exportGifButton_ = CreateWindowExW(0, L"BUTTON", L"Export GIF", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 88, 24, hwnd_, reinterpret_cast<HMENU>(ID_EXPORT_GIF_BUTTON), instance_, nullptr);
        // Legacy fixed extra move-delay controls are kept hidden for settings compatibility.
        // Human Time tuning now lives under the HT right-click dropdown.
        moveDelayLabel_ = CreateWindowExW(0, L"STATIC", L"Delay:", WS_CHILD, 0, 0, 44, 24, hwnd_, nullptr, instance_, nullptr);
        moveDelayEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 42, 24, hwnd_, reinterpret_cast<HMENU>(ID_MOVE_DELAY_EDIT), instance_, nullptr);
        swapEngineSidesButton_ = CreateWindowExW(0, L"BUTTON", L"Swap W/B", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 102, 24, hwnd_, reinterpret_cast<HMENU>(ID_SWAP_ENGINE_SIDES_BUTTON), instance_, nullptr);
        soundToggleButton_ = CreateWindowExW(0, L"BUTTON", L"Sound: On", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 96, 24, hwnd_, reinterpret_cast<HMENU>(ID_SOUND_TOGGLE_BUTTON), instance_, nullptr);
        humanMoveCheck_ = CreateWindowExW(0, L"BUTTON", L"Human", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 78, 24, hwnd_, reinterpret_cast<HMENU>(ID_HUMAN_MOVE_CHECK), instance_, nullptr);
        humanEloLabel_ = CreateWindowExW(0, L"STATIC", L"Elo:", WS_CHILD | WS_VISIBLE, 0, 0, 34, 24, hwnd_, nullptr, instance_, nullptr);
        humanEloEdit_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"2400", WS_CHILD | WS_VISIBLE | ES_NUMBER | ES_AUTOHSCROLL, 0, 0, 62, 24, hwnd_, reinterpret_cast<HMENU>(ID_HUMAN_ELO_EDIT), instance_, nullptr);
        humanTimeCheck_ = CreateWindowExW(0, L"BUTTON", L"HT", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 48, 24, hwnd_, reinterpret_cast<HMENU>(ID_HUMAN_TIME_CHECK), instance_, nullptr);
        instantReplyCheck_ = CreateWindowExW(0, L"BUTTON", L"Instant reply", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 112, 24, hwnd_, reinterpret_cast<HMENU>(ID_INSTANT_REPLY_CHECK), instance_, nullptr);
        firstMoveButton_ = CreateWindowExW(0, L"BUTTON", L"First", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 54, 26, hwnd_, reinterpret_cast<HMENU>(ID_FIRST_MOVE_BUTTON), instance_, nullptr);
        prevMoveButton_ = CreateWindowExW(0, L"BUTTON", L"<=", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 44, 26, hwnd_, reinterpret_cast<HMENU>(ID_PREV_MOVE_BUTTON), instance_, nullptr);
        nextMoveButton_ = CreateWindowExW(0, L"BUTTON", L"=>", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 44, 26, hwnd_, reinterpret_cast<HMENU>(ID_NEXT_MOVE_BUTTON), instance_, nullptr);
        lastMoveButton_ = CreateWindowExW(0, L"BUTTON", L"Last", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 54, 26, hwnd_, reinterpret_cast<HMENU>(ID_LAST_MOVE_BUTTON), instance_, nullptr);

        SendMessageW(maxStrengthCheck_, BM_SETCHECK, BST_CHECKED, 0);
        SendMessageW(secondaryMaxStrengthCheck_, BM_SETCHECK, BST_CHECKED, 0);
        SendMessageW(modePlayStockfishRadio_, BM_SETCHECK, BST_CHECKED, 0);
        SendMessageW(playWhiteRadio_, BM_SETCHECK, BST_CHECKED, 0);
        SendMessageW(fullContinuousAnalysisCheck_, BM_SETCHECK, BST_CHECKED, 0);
        LoadUciConfigFiles();
        LoadUciConfigEditorText();
        UpdateUciConfigSwitchButtonText();
        LoadHumanTimeInstantSettingsFile();
        ResetGameClockFromInput(false);
        UpdateControlEnabledState();

        RECT rc{};
        GetClientRect(hwnd_, &rc);
        LayoutControls(rc.right - rc.left);
    }

    void LayoutControls(UINT width)
    {
        if (!primaryEngineLabel_)
            return;

        const int margin = 18;
        const int gutter = 26;
        const int colW = std::max(360, (static_cast<int>(width) - margin * 2 - gutter) / 2);
        const int leftX = margin;
        const int rightX = margin + colW + gutter;

        // Compact rows, with the right-side header pocket reserved for UCI config text.
        const int row1 = 48;
        const int row2 = 78;
        const int row3 = 110;
        const int row4 = 140;
        const int row5 = 170;
        const int row6 = 200;

        SetWindowPos(primaryEngineLabel_, nullptr, leftX, row1 + 4, 158, 24, SWP_NOZORDER);
        SetWindowPos(primaryEngineCombo_, nullptr, leftX + 162, row1, colW - 162, 250, SWP_NOZORDER);

        SetWindowPos(secondaryEngineLabel_, nullptr, rightX, row1 + 4, 170, 24, SWP_NOZORDER);
        SetWindowPos(secondaryEngineCombo_, nullptr, rightX + 176, row1, colW - 176, 250, SWP_NOZORDER);

        int x = leftX;
        SetWindowPos(maxStrengthCheck_, nullptr, x, row2 + 1, 118, 24, SWP_NOZORDER);
        x += 122;
        SetWindowPos(eloLabel_, nullptr, x, row2 + 4, 30, 24, SWP_NOZORDER);
        x += 32;
        SetWindowPos(eloEdit_, nullptr, x, row2, 66, 24, SWP_NOZORDER);
        x += 74;
        SetWindowPos(depthLabel_, nullptr, x, row2 + 4, 48, 24, SWP_NOZORDER);
        x += 50;
        SetWindowPos(depthEdit_, nullptr, x, row2, 45, 24, SWP_NOZORDER);
        x += 49;
        SetWindowPos(depthDownButton_, nullptr, x, row2, 22, 24, SWP_NOZORDER);
        x += 24;
        SetWindowPos(depthUpButton_, nullptr, x, row2, 22, 24, SWP_NOZORDER);

        x = rightX;
        SetWindowPos(secondaryMaxStrengthCheck_, nullptr, x, row2 + 1, 118, 24, SWP_NOZORDER);
        x += 122;
        SetWindowPos(secondaryEloLabel_, nullptr, x, row2 + 4, 30, 24, SWP_NOZORDER);
        x += 32;
        SetWindowPos(secondaryEloEdit_, nullptr, x, row2, 66, 24, SWP_NOZORDER);
        x += 74;
        SetWindowPos(secondaryDepthLabel_, nullptr, x, row2 + 4, 48, 24, SWP_NOZORDER);
        x += 50;
        SetWindowPos(secondaryDepthEdit_, nullptr, x, row2, 45, 24, SWP_NOZORDER);
        x += 49;
        SetWindowPos(secondaryDepthDownButton_, nullptr, x, row2, 22, 24, SWP_NOZORDER);
        x += 24;
        SetWindowPos(secondaryDepthUpButton_, nullptr, x, row2, 22, 24, SWP_NOZORDER);
        x += 30;
        SetWindowPos(secondaryUseForAnalysisCheck_, nullptr, x, row2 + 1, 140, 24, SWP_NOZORDER);

        x = 14;
        SetWindowPos(modePlayStockfishRadio_, nullptr, x, row3 + 1, 125, 24, SWP_NOZORDER);
        x += 128;
        SetWindowPos(modeAnalyzePositionRadio_, nullptr, x, row3 + 1, 140, 24, SWP_NOZORDER);
        x += 143;
        SetWindowPos(modeEngineVsEngineRadio_, nullptr, x, row3 + 1, 110, 24, SWP_NOZORDER);
        x += 112;
        SetWindowPos(modeRemotePlayRadio_, nullptr, x, row3 + 1, 120, 24, SWP_NOZORDER);
        x += 122;
        SetWindowPos(modeNoOperationRadio_, nullptr, x, row3 + 1, 118, 24, SWP_NOZORDER);
        x += 120;
        SetWindowPos(showLinesCheck_, nullptr, x, row3 + 4, 42, 20, SWP_NOZORDER);
        x += 46;
        SetWindowPos(linesCountEdit_, nullptr, x, row3, 42, 24, SWP_NOZORDER);
        x += 48;
        SetWindowPos(randomizeLinesCheck_, nullptr, x, row3 + 1, 96, 24, SWP_NOZORDER);
        x += 100;
        SetWindowPos(evaluateMovesCheck_, nullptr, x, row3 + 1, 145, 24, SWP_NOZORDER);

        x = 14;
        SetWindowPos(remoteEvalCheck_, nullptr, x, row4 + 1, 110, 24, SWP_NOZORDER);
        x += 114;
        SetWindowPos(fixedDepthAnalysisCheck_, nullptr, x, row4 + 1, 104, 24, SWP_NOZORDER);
        x += 110;
        SetWindowPos(remotePlayAsEngineCheck_, nullptr, x, row4 + 1, 132, 24, SWP_NOZORDER);
        x += 136;
        SetWindowPos(playWhiteRadio_, nullptr, x, row4 + 1, 104, 24, SWP_NOZORDER);
        x += 108;
        SetWindowPos(playBlackRadio_, nullptr, x, row4 + 1, 104, 24, SWP_NOZORDER);
        x += 112;
        SetWindowPos(swapEngineSidesButton_, nullptr, x, row4, 102, 24, SWP_NOZORDER);
        x += 110;
        SetWindowPos(soundToggleButton_, nullptr, x, row4, 96, 24, SWP_NOZORDER);
        x += 108;
        SetWindowPos(fullContinuousAnalysisCheck_, nullptr, x, row4 + 1, 124, 24, SWP_NOZORDER);

        x = 14;
        SetWindowPos(clockLabel_, nullptr, x, row5 + 4, 48, 24, SWP_NOZORDER);
        x += 52;
        SetWindowPos(clockEdit_, nullptr, x, row5, 50, 24, SWP_NOZORDER);
        x += 60;
        SetWindowPos(drawsCheck_, nullptr, x, row5 + 1, 95, 24, SWP_NOZORDER);
        x += 103;
        SetWindowPos(engineTimeoutLabel_, nullptr, x, row5 + 4, 78, 24, SWP_NOZORDER);
        x += 82;
        SetWindowPos(engineTimeoutEdit_, nullptr, x, row5, 48, 24, SWP_NOZORDER);
        x += 58;
        SetWindowPos(humanMoveCheck_, nullptr, x, row5 + 1, 76, 24, SWP_NOZORDER);
        x += 80;
        SetWindowPos(humanEloLabel_, nullptr, x, row5 + 4, 30, 24, SWP_NOZORDER);
        x += 32;
        SetWindowPos(humanEloEdit_, nullptr, x, row5, 58, 24, SWP_NOZORDER);
        x += 64;
        SetWindowPos(humanTimeCheck_, nullptr, x, row5 + 1, 48, 24, SWP_NOZORDER);
        x += 54;
        SetWindowPos(instantReplyCheck_, nullptr, x, row5 + 1, 112, 24, SWP_NOZORDER);
        x += 118;
        SetWindowPos(engineThreadsLabel_, nullptr, x, row5 + 4, 58, 24, SWP_NOZORDER);
        x += 62;
        SetWindowPos(engineThreadsEdit_, nullptr, x, row5, 38, 24, SWP_NOZORDER);
        x += 42;
        SetWindowPos(engineThreadsDownButton_, nullptr, x, row5, 22, 24, SWP_NOZORDER);
        x += 24;
        SetWindowPos(engineThreadsUpButton_, nullptr, x, row5, 22, 24, SWP_NOZORDER);
        x += 30;
        SetWindowPos(loadGifButton_, nullptr, x, row5, 82, 24, SWP_NOZORDER);

        x = 14;
        SetWindowPos(humanDepthOffsetLabel_, nullptr, x, row6 + 4, 118, 24, SWP_NOZORDER);
        x += 122;
        SetWindowPos(humanDepthOffsetEdit_, nullptr, x, row6, 44, 24, SWP_NOZORDER);
        x += 48;
        SetWindowPos(humanDepthOffsetUpButton_, nullptr, x, row6, 18, 12, SWP_NOZORDER);
        SetWindowPos(humanDepthOffsetDownButton_, nullptr, x, row6 + 12, 18, 12, SWP_NOZORDER);
        x += 32;
        SetWindowPos(cancelAnalysisButton_, nullptr, x, row6, 112, 24, SWP_NOZORDER);
        x += 122;
        SetWindowPos(cancelPlayEngineButton_, nullptr, x, row6, 130, 24, SWP_NOZORDER);
        x += 150;
        SetWindowPos(loadPgnButton_, nullptr, x, row6, 84, 24, SWP_NOZORDER);
        x += 94;
        SetWindowPos(pastePgnButton_, nullptr, x, row6, 88, 24, SWP_NOZORDER);
        x += 98;
        SetWindowPos(copyPgnButton_, nullptr, x, row6, 86, 24, SWP_NOZORDER);
        x += 96;
        SetWindowPos(savePgnButton_, nullptr, x, row6, 82, 24, SWP_NOZORDER);
        x += 90;
        SetWindowPos(exportGifButton_, nullptr, x, row6, 88, 24, SWP_NOZORDER);
        x += 96;
        if (moveDelayLabel_)
            ShowWindow(moveDelayLabel_, SW_HIDE);
        if (moveDelayEdit_)
            ShowWindow(moveDelayEdit_, SW_HIDE);
        UpdateMoveNavButtons();

        ShowWindow(uciConfigSwitchButton_, SW_HIDE);
        ShowWindow(uciConfigSaveButton_, SW_HIDE);
        ShowWindow(uciConfigEdit_, SW_HIDE);

        // Scrollable custom-option lists.  Raised by one toggle-row height,
        // widened 50px from v57, and recentered around the previous midpoint.
        const int previousCustomRight = std::max(rightX + 203, static_cast<int>(width) - 18);
        const int previousCustomLeft = std::max(rightX, previousCustomRight - 242);
        const int previousCustomCenter = (previousCustomLeft + previousCustomRight) / 2;
        const int customWidth = 292;
        const int customLeft = std::max(rightX, previousCustomCenter - customWidth / 2);
        const int customRight = customLeft + customWidth;
        const int customTop = row3 + 4;
        const int customGap = 12;
        const int halfCustom = std::max(110, (customRight - customLeft - customGap) / 2);
        const int dividerX = customLeft + halfCustom + customGap / 2;
        const int headerH = 20;
        const int rowH = 22;
        const int listTop = customTop + headerH;
        const int listH = rowH * kVisibleCustomOptionRows + 4;
        const int scrollW = 12;
        const int editW = 42;
        const int secondaryLeft = dividerX + customGap / 2;

        SetWindowPos(customPrimaryHeader_, nullptr, customLeft, customTop, halfCustom, headerH, SWP_NOZORDER);
        SetWindowPos(customSecondaryHeader_, nullptr, secondaryLeft, customTop, halfCustom, headerH, SWP_NOZORDER);
        SetWindowPos(customPrimaryPanel_, nullptr, customLeft, listTop, halfCustom, listH, SWP_NOZORDER);
        SetWindowPos(customSecondaryPanel_, nullptr, secondaryLeft, listTop, halfCustom, listH, SWP_NOZORDER);
        SetWindowPos(customPrimaryScroll_, nullptr, customLeft + halfCustom - scrollW - 2, listTop + 2, scrollW, listH - 4, SWP_NOZORDER);
        SetWindowPos(customSecondaryScroll_, nullptr, secondaryLeft + halfCustom - scrollW - 2, listTop + 2, scrollW, listH - 4, SWP_NOZORDER);
        SetWindowPos(customOptionsDivider_, nullptr, dividerX, customTop, 2, headerH + listH, SWP_NOZORDER);

        primaryCustomScrollOffset_ = ClampInt(primaryCustomScrollOffset_, 0, std::max(0, primaryCustomOptionCount_ - kVisibleCustomOptionRows));
        secondaryCustomScrollOffset_ = ClampInt(secondaryCustomScrollOffset_, 0, std::max(0, secondaryCustomOptionCount_ - kVisibleCustomOptionRows));
        UpdateCustomOptionScrollbars();

        const int primaryStart = primaryCustomScrollOffset_;
        const int secondaryStart = secondaryCustomScrollOffset_;

        for (int i = 0; i < kMaxCustomOptionInputs; ++i)
        {
            const bool primaryVisible = i >= primaryStart && i < primaryStart + kVisibleCustomOptionRows && i < primaryCustomOptionCount_;
            const bool secondaryVisible = i >= secondaryStart && i < secondaryStart + kVisibleCustomOptionRows && i < secondaryCustomOptionCount_;
            const int primaryRow = i - primaryStart;
            const int secondaryRow = i - secondaryStart;
            const int primaryY = listTop + 3 + primaryRow * rowH;
            const int secondaryY = listTop + 3 + secondaryRow * rowH;

            const int customLabelW = std::max(12, halfCustom - editW - scrollW - 12);

            SetWindowPos(primaryCustomOptionLabels_[static_cast<size_t>(i)], nullptr, customLeft + 4, primaryY + 1, customLabelW, 20, SWP_NOZORDER);
            SetWindowPos(primaryCustomOptionEdits_[static_cast<size_t>(i)], nullptr, customLeft + halfCustom - editW - scrollW - 6, primaryY, editW, 21, SWP_NOZORDER);
            FitCustomOptionLabelFont(primaryCustomOptionLabels_[static_cast<size_t>(i)], customLabelW, 20);
            ShowWindow(primaryCustomOptionLabels_[static_cast<size_t>(i)], primaryVisible ? SW_SHOW : SW_HIDE);
            ShowWindow(primaryCustomOptionEdits_[static_cast<size_t>(i)], primaryVisible ? SW_SHOW : SW_HIDE);

            SetWindowPos(secondaryCustomOptionLabels_[static_cast<size_t>(i)], nullptr, secondaryLeft + 4, secondaryY + 1, customLabelW, 20, SWP_NOZORDER);
            SetWindowPos(secondaryCustomOptionEdits_[static_cast<size_t>(i)], nullptr, secondaryLeft + halfCustom - editW - scrollW - 6, secondaryY, editW, 21, SWP_NOZORDER);
            FitCustomOptionLabelFont(secondaryCustomOptionLabels_[static_cast<size_t>(i)], customLabelW, 20);
            ShowWindow(secondaryCustomOptionLabels_[static_cast<size_t>(i)], secondaryVisible ? SW_SHOW : SW_HIDE);
            ShowWindow(secondaryCustomOptionEdits_[static_cast<size_t>(i)], secondaryVisible ? SW_SHOW : SW_HIDE);
        }

        // Force all menu/header child windows to repaint after resize/layout.
        // This fixes controls appearing blank/disappearing until hovered.
        if (hwnd_)
            RedrawWindow(hwnd_, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
    }

    int EngineSlotForSide(PieceColor color) const
    {
        if (color == PieceColor::White)
            return primaryEnginePlaysWhite_ ? 1 : 2;
        if (color == PieceColor::Black)
            return primaryEnginePlaysWhite_ ? 2 : 1;
        return 1;
    }

    PieceColor EngineSideForSlot(int slot) const
    {
        if (slot == 1)
            return primaryEnginePlaysWhite_ ? PieceColor::White : PieceColor::Black;
        if (slot == 2)
            return primaryEnginePlaysWhite_ ? PieceColor::Black : PieceColor::White;
        return PieceColor::None;
    }

    const wchar_t* EngineSideNameForSlot(int slot) const
    {
        const PieceColor side = EngineSideForSlot(slot);
        if (side == PieceColor::White)
            return L"White";
        if (side == PieceColor::Black)
            return L"Black";
        return L"?";
    }

    std::wstring EngineSideAssignmentText() const
    {
        return primaryEnginePlaysWhite_
            ? L"Engine 1v1 sides: Primary=White, Secondary=Black."
            : L"Engine 1v1 sides: Primary=Black, Secondary=White.";
    }

    void UpdateEngineSideLabels()
    {
        if (primaryEngineLabel_)
        {
            std::wstring label = L"Primary Engine (";
            label += EngineSideNameForSlot(1);
            label += L")";
            SetWindowTextW(primaryEngineLabel_, label.c_str());
        }

        if (secondaryEngineLabel_)
        {
            std::wstring label = L"Secondary Engine (";
            label += EngineSideNameForSlot(2);
            label += L")";
            SetWindowTextW(secondaryEngineLabel_, label.c_str());
        }
    }

    void ScheduleMaybeStartEngineMove()
    {
        if (!hwnd_ || closing_.load())
            return;
        if (engineStartQueued_)
            return;

        engineStartQueued_ = true;
        PostMessageW(hwnd_, WM_DEFER_ENGINE_START, 0, 0);
    }

    void SwapEngineSides()
    {
        primaryEnginePlaysWhite_ = !primaryEnginePlaysWhite_;
        if (history_.empty())
            RefreshPgnPlayerNamesForNewGame();
        ++engineSearchToken_;
        engineThinking_ = false;

        engineStatusText_ = EngineSideAssignmentText();
        UpdateControlEnabledState();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);

        if (appMode_ == AppMode::EngineVsEngine)
            ScheduleMaybeStartEngineMove();
    }


    static std::string JsonStringValue(const std::string& body, const std::string& key, const std::string& fallback = std::string())
    {
        const std::string needle = "\"" + key + "\"";
        size_t pos = body.find(needle);
        if (pos == std::string::npos)
            return fallback;
        pos = body.find(':', pos + needle.size());
        if (pos == std::string::npos)
            return fallback;
        pos = body.find('"', pos);
        if (pos == std::string::npos)
            return fallback;

        std::string out;
        bool escape = false;
        for (size_t i = pos + 1; i < body.size(); ++i)
        {
            const char ch = body[i];

            if (escape)
            {
                switch (ch)
                {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                default:
                    // Keep unknown escapes literally enough for this local JSON.
                    out.push_back(ch);
                    break;
                }
                escape = false;
                continue;
            }

            if (ch == '\\')
            {
                escape = true;
                continue;
            }

            if (ch == '"')
                return out;

            out.push_back(ch);
        }

        return fallback;
    }

    static bool JsonBoolValue(const std::string& body, const std::string& key, bool fallback = false)
    {
        const std::string needle = "\"" + key + "\"";
        size_t pos = body.find(needle);
        if (pos == std::string::npos)
            return fallback;
        pos = body.find(':', pos + needle.size());
        if (pos == std::string::npos)
            return fallback;
        ++pos;
        while (pos < body.size() && std::isspace(static_cast<unsigned char>(body[pos])))
            ++pos;
        if (body.compare(pos, 4, "true") == 0)
            return true;
        if (body.compare(pos, 5, "false") == 0)
            return false;
        return fallback;
    }

    static unsigned long long JsonUnsignedLongLongValue(const std::string& body, const std::string& key, unsigned long long fallback = 0)
    {
        const std::string needle = "\"" + key + "\"";
        size_t pos = body.find(needle);
        if (pos == std::string::npos)
            return fallback;
        pos = body.find(':', pos + needle.size());
        if (pos == std::string::npos)
            return fallback;
        ++pos;
        while (pos < body.size() && std::isspace(static_cast<unsigned char>(body[pos])))
            ++pos;

        const char* start = body.c_str() + pos;
        char* end = nullptr;
        unsigned long long value = std::strtoull(start, &end, 10);
        if (end == start)
            return fallback;
        return value;
    }

    static std::string JsonEscape(const std::string& value)
    {
        std::string out;
        for (char ch : value)
        {
            if (ch == '"' || ch == '\\')
            {
                out.push_back('\\');
                out.push_back(ch);
            }
            else if (ch == '\n')
            {
                out += "\\n";
            }
            else
            {
                out.push_back(ch);
            }
        }
        return out;
    }

    static std::string HttpJson(const std::string& json, int code = 200, const char* status = "OK")
    {
        std::ostringstream out;
        out << "HTTP/1.1 " << code << " " << status << "\r\n"
            << "Content-Type: application/json\r\n"
            << "Access-Control-Allow-Origin: *\r\n"
            << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
            << "Access-Control-Allow-Headers: Content-Type\r\n"
            << "Content-Length: " << json.size() << "\r\n"
            << "Connection: close\r\n\r\n"
            << json;
        return out.str();
    }

    bool RemoteShouldEvaluate() const
    {
        return remoteEvalEnabled_ || (remoteEvalCheck_ && SendMessageW(remoteEvalCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED);
    }

    bool IsRemotePlayAsEngineEnabled() const
    {
        return remotePlayAsEngineCheck_ &&
            SendMessageW(remotePlayAsEngineCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
    }

    static const char* PieceColorJson(PieceColor color)
    {
        switch (color)
        {
        case PieceColor::White: return "white";
        case PieceColor::Black: return "black";
        default: return "none";
        }
    }

    bool ShouldReuseRemoteEngineMoveSearchForEval() const
    {
        return appMode_ == AppMode::RemotePlay &&
            RemoteShouldEvaluate() &&
            IsRemotePlayAsEngineEnabled() &&
            currentTurn_ == playerColor_;
    }

    bool IsRemoteExtensionReady() const
    {
        if (appMode_ != AppMode::RemotePlay || !remoteExtensionConnected_)
            return false;
        if (remoteLastPollTick_ == 0)
            return false;
        return GetTickCount() - remoteLastPollTick_ < 5000;
    }

    bool HasRemoteMoveInFlight() const
    {
        return remoteMoveInFlight_;
    }

    bool IsRemoteMoveInFlightStale(DWORD staleMs = 30000) const
    {
        return remoteMoveInFlight_ &&
            remoteMoveInFlightStartedTick_ != 0 &&
            GetTickCount() - remoteMoveInFlightStartedTick_ > staleMs;
    }

    void ClearRemoteMoveInFlight()
    {
        remoteMoveInFlight_ = false;
        remoteMoveDelivered_ = false;
        remoteMoveInFlightStartedTick_ = 0;
        remoteMoveInFlightId_ = 0;
        remoteMoveInFlightUci_.clear();
        remoteMoveBeforeFen_.clear();
        remoteMoveAfterFen_.clear();
    }

    bool BeginRemoteLocalMove(const std::string& uci, const std::string& beforeFen)
    {
        if (uci.empty() || !IsRemoteExtensionReady())
            return false;

        if (remoteMoveInFlight_)
        {
            if (!IsRemoteMoveInFlightStale())
                return false;

            // Never let an old missing /moveApplied or /moveFailed permanently
            // lock the player out when the client says it is their turn.
            ClearRemoteMoveInFlight();
        }

        remoteMoveInFlight_ = true;
        remoteMoveDelivered_ = false;
        remoteMoveInFlightStartedTick_ = GetTickCount();
        remoteMoveInFlightId_ = remoteNextMoveId_++;
        if (remoteNextMoveId_ == 0)
            remoteNextMoveId_ = 1;
        remoteMoveInFlightUci_ = uci;
        remoteMoveBeforeFen_ = beforeFen;
        remoteMoveAfterFen_.clear();
        return true;
    }

    void ClearStaleRemoteMoveIfPlayersTurn()
    {
        if (appMode_ == AppMode::RemotePlay &&
            currentTurn_ == playerColor_ &&
            IsRemoteMoveInFlightStale())
        {
            ClearRemoteMoveInFlight();
            engineStatusText_ = L"Remote Play: cleared stale pending browser confirmation on your turn.";
        }
    }

    void MarkRemoteLocalMoveAppliedLocally(const std::string& afterFen)
    {
        if (remoteMoveInFlight_)
            remoteMoveAfterFen_ = afterFen;
    }

    std::string RemoteMoveForPoll()
    {
        if (!remoteMoveInFlight_ || remoteMoveInFlightUci_.empty())
            return {};

        // Keep returning the pending move until /moveApplied or /moveFailed.
        // The extension deduplicates by moveId, so this makes delivery reliable
        // without causing duplicate website moves.
        remoteMoveDelivered_ = true;
        return remoteMoveInFlightUci_;
    }

    unsigned long long RemoteMoveIdForPoll() const
    {
        return remoteMoveInFlight_ ? remoteMoveInFlightId_ : 0;
    }

    std::string RemotePollDiagnosticJson()
    {
        std::string reason = "ready";

        if (appMode_ != AppMode::RemotePlay)
            reason = "not in Remote Play mode";
        else if (!IsRemotePlayAsEngineEnabled())
            reason = "Play as Engine is off";
        else if (gameOver_)
            reason = "game over";
        else if (engineThinking_)
            reason = "engine search already running";
        else if (currentTurn_ != playerColor_)
            reason = "not player/engine turn";
        else if (!IsRemoteExtensionReady())
            reason = "extension not ready/polling";
        else if (remoteMoveInFlight_)
            reason = IsRemoteMoveInFlightStale()
            ? "stale move in flight will be cleared on next engine attempt"
            : "move in flight awaiting browser confirmation";
        else if (!engineReady_ || !engine_.IsRunning())
            reason = "primary engine not ready";
        else if (remoteLastClickFailureBlocked_)
            reason = "last browser click failed; waiting for a new website move or restart";

        return std::string(",\"diagnostic\":{\"reason\":\"") + JsonEscape(reason) +
            "\",\"turn\":\"" + PieceColorJson(currentTurn_) +
            "\",\"playerColor\":\"" + PieceColorJson(playerColor_) +
            "\",\"playAsEngine\":" + (IsRemotePlayAsEngineEnabled() ? "true" : "false") +
            ",\"gameOver\":" + (gameOver_ ? "true" : "false") +
            ",\"engineThinking\":" + (engineThinking_ ? "true" : "false") +
            ",\"extensionReady\":" + (IsRemoteExtensionReady() ? "true" : "false") +
            ",\"primaryReady\":" + (engineReady_ ? "true" : "false") +
            ",\"primaryRunning\":" + (engine_.IsRunning() ? "true" : "false") +
            ",\"moveInFlight\":" + (remoteMoveInFlight_ ? "true" : "false") +
            ",\"moveInFlightUci\":\"" + JsonEscape(remoteMoveInFlightUci_) +
            "\",\"lastClickFailed\":" + (remoteLastClickFailureBlocked_ ? "true" : "false") +
            ",\"lastClickFailedMove\":\"" + JsonEscape(remoteLastClickFailureMove_) +
            "\",\"lastClickFailureReason\":\"" + JsonEscape(remoteLastClickFailureReason_) +
            "\"}";
    }

    bool CompleteRemoteMoveAck(const std::string& uci, unsigned long long moveId)
    {
        if (!remoteMoveInFlight_)
            return false;
        if (moveId != 0 && remoteMoveInFlightId_ != 0 && moveId != remoteMoveInFlightId_)
            return false;
        if (!uci.empty() && !remoteMoveInFlightUci_.empty() && uci != remoteMoveInFlightUci_)
            return false;

        if (pendingPremoveAwaitingConfirmation_ &&
            (uci.empty() || MoveToUci(pendingPremoveMove_) == uci))
        {
            ClearPendingPremove();
        }

        ClearRemoteMoveInFlight();
        return true;
    }

    bool RemoteMoveAckMatches(const std::string& uci, unsigned long long moveId) const
    {
        if (!remoteMoveInFlight_)
            return false;
        if (moveId != 0 && remoteMoveInFlightId_ != 0 && moveId != remoteMoveInFlightId_)
            return false;
        if (!uci.empty() && !remoteMoveInFlightUci_.empty() && uci != remoteMoveInFlightUci_)
            return false;
        return true;
    }

    bool TryApplyRemoteMoveFailedAsApplied(const std::string& uci, unsigned long long moveId, const std::string& browserFen, const std::string& body)
    {
        if (appMode_ != AppMode::RemotePlay || !RemoteMoveAckMatches(uci, moveId) || uci.empty() || browserFen.empty())
            return false;

        Move move;
        if (!TryTrustedWebsiteMoveFromUci(uci, browserFen, move))
            return false;

        const std::string beforeFen = BuildFen();
        const PieceColor mover = currentTurn_;
        const int materialBefore = MaterialScoreFor(mover);
        const bool wasCapture = move.enPassant || board_[move.to.row][move.to.col].type != PieceType::None;

        // The extension reported failure, but the browser FEN proves the move
        // already landed. Apply the queued move instead of clearing it; this
        // prevents one-ply desyncs such as Qxd4 being skipped while the website
        // already has the queen on d4.
        MakeMove(move);
        ApplyRemoteClockSyncFromJson(body, false);
        remoteLastClickFailureBlocked_ = false;
        remoteLastClickFailureMove_.clear();
        remoteLastClickFailureReason_.clear();
        PlayMoveSound(wasCapture);

        const std::string afterFen = BuildFen();
        const int materialAfter = MaterialScoreFor(mover);
        const int historyIndex = static_cast<int>(history_.size()) - 1;
        CompleteRemoteMoveAck(uci, moveId);

        if (RemoteShouldEvaluate())
        {
            StartMoveAnalysis(beforeFen, afterFen, mover, uci, materialBefore, materialAfter, historyIndex);
            if (!ShouldReuseRemoteEngineMoveSearchForEval())
                StartPositionAnalysis(afterFen);
        }

        engineStatusText_ = L"Remote Play recovered applied move from browser FEN after false failure: ";
        engineStatusText_ += Utf8ToWide(uci);

        MaybeStartEngineMove();
        return true;
    }

    void FailRemoteMoveAck(const std::string& uci, unsigned long long moveId, const std::string& reason, const std::string& browserFen)
    {
        const bool matches = remoteMoveInFlight_ &&
            (moveId == 0 || remoteMoveInFlightId_ == 0 || moveId == remoteMoveInFlightId_) &&
            (uci.empty() || remoteMoveInFlightUci_.empty() || uci == remoteMoveInFlightUci_);

        if (matches)
        {
            // Do not repair failed website clicks by loading browser FEN. That
            // deletes/rebases native history and hides the real click failure.
            // The extension now retries the click until it is actually applied.
            if (pendingPremoveAwaitingConfirmation_)
                ClearPendingPremove();
            ClearRemoteMoveInFlight();
        }

        engineStatusText_ = L"Remote Play move was not applied by extension";
        if (!reason.empty())
        {
            engineStatusText_ += L": ";
            engineStatusText_ += Utf8ToWide(reason);
        }
    }

    void ResetRemotePlayTransportState(const std::string& reason, bool clearTerminalState = false)
    {
        ClearRemoteMoveInFlight();
        ClearPendingPremove();
        remoteLastClickFailureBlocked_ = false;
        remoteLastClickFailureMove_.clear();
        remoteLastClickFailureReason_.clear();

        if (clearTerminalState)
            ClearRemoteTerminalStateForNewPosition(reason.empty() ? "transport reset" : reason);

        engineStatusText_ = L"Remote Play transport reset";
        if (!reason.empty())
        {
            engineStatusText_ += L": ";
            engineStatusText_ += Utf8ToWide(reason);
        }
    }

    std::string HandleRemoteHttpRequest(const std::string& method, const std::string& path, const std::string& body)
    {
        if (method == "OPTIONS")
            return HttpJson("{\"ok\":true}");

        if (path == "/status")
        {
            const bool ready = appMode_ == AppMode::RemotePlay;
            const bool polling = remoteLastPollTick_ != 0 && GetTickCount() - remoteLastPollTick_ < 5000;
            std::string json = std::string("{\"ok\":true,\"remoteMode\":") + (ready ? "true" : "false") +
                ",\"connected\":" + (remoteExtensionConnected_ ? "true" : "false") +
                ",\"polling\":" + (polling ? "true" : "false") +
                ",\"ready\":" + (IsRemoteExtensionReady() ? "true" : "false") +
                ",\"moveInFlight\":" + (remoteMoveInFlight_ ? "true" : "false") +
                ",\"eval\":" + (remoteEvalEnabled_ ? "true" : "false") +
                ",\"build\":\"" + JsonEscape(kRemotePlayBuild) + "\"}";
            return HttpJson(json);
        }

        if (path == "/setEval")
        {
            const bool eval = JsonBoolValue(body, "eval", false);
            remoteEvalEnabled_ = eval;
            if (remoteEvalCheck_)
                SendMessageW(remoteEvalCheck_, BM_SETCHECK, eval ? BST_CHECKED : BST_UNCHECKED, 0);

            engineStatusText_ = eval ? L"Remote Play client eval enabled." : L"Remote Play client eval disabled.";
            if (eval)
            {
                if (ShouldReuseRemoteEngineMoveSearchForEval())
                    MaybeStartEngineMove();
                else
                    StartPositionAnalysis(BuildFen());
            }
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return HttpJson("{\"ok\":true}");
        }

        if (path == "/pgnSync")
        {
            const std::string movesText = JsonStringValue(body, "movesText");
            const std::string reason = JsonStringValue(body, "reason");
            if (appMode_ != AppMode::RemotePlay)
                return HttpJson("{\"ok\":false,\"error\":\"not in Remote Play mode\"}", 409, "Conflict");

            if (movesText.empty())
                return HttpJson("{\"ok\":true,\"synced\":false,\"ignored\":true,\"reason\":\"empty move list\"}");

            const std::vector<std::string> syncTokens = TokenizePgnMoves(movesText);
            const int remotePlyCount = static_cast<int>(syncTokens.size());
            const int nativePlyCount = static_cast<int>(history_.size());

            // Normal live play should not replay same-length/shorter website
            // move lists over the native board. That was creating warning spam
            // and could fight the strict one-move transaction model.
            if (remotePlyCount <= nativePlyCount)
            {
                return HttpJson("{\"ok\":true,\"synced\":false,\"ignored\":true,\"reason\":\"stale or unchanged move list\",\"remotePly\":" +
                    std::to_string(remotePlyCount) + ",\"nativePly\":" + std::to_string(nativePlyCount) + "}");
            }

            int loaded = 0;
            std::wstring errorText;
            if (!LoadRemoteMoveListText(movesText, std::string(), loaded, errorText))
            {
                std::string detail = WideToUtf8(errorText);
                AddDebugLogLine("!! Remote Play ignored website move-list sync: " + detail);
                return HttpJson("{\"ok\":true,\"synced\":false,\"rejected\":true,\"detail\":\"" +
                    JsonEscape(detail) + "\",\"remotePly\":" + std::to_string(remotePlyCount) +
                    ",\"nativePly\":" + std::to_string(nativePlyCount) + "}");
            }

            engineStatusText_ = L"Remote Play synced from website move list";
            if (!reason.empty())
            {
                engineStatusText_ += L" (";
                engineStatusText_ += Utf8ToWide(reason);
                engineStatusText_ += L")";
            }
            engineStatusText_ += L": ";
            engineStatusText_ += std::to_wstring(loaded);
            engineStatusText_ += L" ply.";

            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return HttpJson("{\"ok\":true,\"synced\":true,\"source\":\"moves\",\"remotePly\":" +
                std::to_string(remotePlyCount) + ",\"nativePly\":" + std::to_string(nativePlyCount) + "}");
        }

        if (path == "/desyncRepair")
        {
            const std::string fen = JsonStringValue(body, "fen");
            const std::string reason = JsonStringValue(body, "reason");
            const std::string movesText = JsonStringValue(body, "movesText");
            if (appMode_ != AppMode::RemotePlay)
                return HttpJson("{\"ok\":false,\"error\":\"not in Remote Play mode\"}", 409, "Conflict");

            if (!movesText.empty())
            {
                int loaded = 0;
                std::wstring errorText;
                if (LoadRemoteMoveListText(movesText, fen, loaded, errorText))
                {
                    engineStatusText_ = L"Remote Play repaired from website move list: ";
                    engineStatusText_ += std::to_wstring(loaded);
                    engineStatusText_ += L" ply.";
                    if (!reason.empty())
                    {
                        engineStatusText_ += L" Reason: ";
                        engineStatusText_ += Utf8ToWide(reason);
                    }
                    UpdateGameStatus();
                    InvalidateRect(hwnd_, nullptr, FALSE);
                    return HttpJson("{\"ok\":true,\"repaired\":true,\"historyReset\":false,\"source\":\"moves\"}");
                }

                engineStatusText_ = L"Remote Play website move-list repair failed: ";
                engineStatusText_ += errorText;
            }

            // No FEN reset fallback here. If the website move list is unavailable
            // or invalid, report the problem instead of deleting/rebasing history.
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return HttpJson("{\"ok\":false,\"error\":\"move-list repair unavailable; FEN history reset disabled\"}", 409, "Conflict");
        }

        if (path == "/position")
        {
            const std::string fen = JsonStringValue(body, "fen");
            const std::string reason = JsonStringValue(body, "reason");
            if (appMode_ != AppMode::RemotePlay)
                return HttpJson("{\"ok\":false,\"error\":\"not in Remote Play mode\"}", 409, "Conflict");

            if (reason == "afterClientMoveApplied")
                return HttpJson("{\"ok\":false,\"error\":\"legacy afterClientMoveApplied position sync disabled; use /moveApplied\"}", 409, "Conflict");

            // Do not allow arbitrary FEN sync to rewrite an active Remote Play
            // game. That corrupts history/navigation when the website briefly
            // hides pieces during animations/captures. Active positions must
            // arrive as one legal /opponentMove or one verified /moveApplied.
            if (!history_.empty() || remoteMoveInFlight_)
            {
                engineStatusText_ = L"Remote Play ignored arbitrary active-game position sync to protect move history.";
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return HttpJson("{\"ok\":true,\"synced\":false,\"ignored\":true,\"reason\":\"active game requires move endpoints\"}");
            }

            if (fen.empty() || !SetCurrentBoardFromFen(fen, false))
                return HttpJson("{\"ok\":false,\"error\":\"invalid fen\"}", 400, "Bad Request");

            engineStatusText_ = L"Remote Play initial/idle position synced.";
            if (RemoteShouldEvaluate() && !ShouldReuseRemoteEngineMoveSearchForEval())
                StartPositionAnalysis(BuildFen());
            ScheduleMaybeStartEngineMove();
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return HttpJson("{\"ok\":true,\"synced\":true}");
        }

        if (path == "/init")
        {
            std::string color = JsonStringValue(body, "playerColor", "");
            if (color.empty())
                color = JsonStringValue(body, "evalPerspective", "");
            if (color.empty())
                color = JsonStringValue(body, "orientation", "white");
            const bool eval = JsonBoolValue(body, "eval", false);
            remoteEvalEnabled_ = eval;
            if (remoteEvalCheck_)
                SendMessageW(remoteEvalCheck_, BM_SETCHECK, eval ? BST_CHECKED : BST_UNCHECKED, 0);

            playerColor_ = color == "black" ? PieceColor::Black : PieceColor::White;
            engineColor_ = Opponent(playerColor_);

            appMode_ = AppMode::RemotePlay;
            if (modeRemotePlayRadio_)
                SendMessageW(modeRemotePlayRadio_, BM_SETCHECK, BST_CHECKED, 0);
            if (modePlayStockfishRadio_)
                SendMessageW(modePlayStockfishRadio_, BM_SETCHECK, BST_UNCHECKED, 0);
            if (modeAnalyzePositionRadio_)
                SendMessageW(modeAnalyzePositionRadio_, BM_SETCHECK, BST_UNCHECKED, 0);
            if (modeEngineVsEngineRadio_)
                SendMessageW(modeEngineVsEngineRadio_, BM_SETCHECK, BST_UNCHECKED, 0);
            if (modeNoOperationRadio_)
                SendMessageW(modeNoOperationRadio_, BM_SETCHECK, BST_UNCHECKED, 0);
            if (playWhiteRadio_)
                SendMessageW(playWhiteRadio_, BM_SETCHECK, playerColor_ == PieceColor::White ? BST_CHECKED : BST_UNCHECKED, 0);
            if (playBlackRadio_)
                SendMessageW(playBlackRadio_, BM_SETCHECK, playerColor_ == PieceColor::Black ? BST_CHECKED : BST_UNCHECKED, 0);

            const std::string startFen = JsonStringValue(body, "fen");
            const std::string baselineFen = JsonStringValue(body, "baselineFen");
            const std::string movesText = JsonStringValue(body, "movesText");
            ClearRemoteTerminalStateForNewPosition("remote init/reconnect");
            bool loadedRemoteMoves = false;
            bool loadedRemoteFen = false;
            bool usedCurrentPositionBaseline = false;
            std::wstring initReplayError;

            if (!movesText.empty())
            {
                int loaded = 0;
                std::wstring errorText;
                if (LoadRemoteMoveListText(movesText, startFen, loaded, errorText))
                {
                    loadedRemoteMoves = true;
                }
                else
                {
                    initReplayError = errorText;
                }
            }

            if (!loadedRemoteMoves)
            {
                const std::string fenToLoad = !baselineFen.empty() ? baselineFen : startFen;
                if (!fenToLoad.empty())
                    loadedRemoteFen = SetCurrentBoardFromFen(fenToLoad, true);

                if (loadedRemoteFen)
                    usedCurrentPositionBaseline = !movesText.empty() || !IsStandardStartingBoardPosition();
                else
                    ResetBoard();

                EnsureWhiteToMoveForStandardRemoteStart();
            }

            {
                std::lock_guard<std::mutex> lock(remoteOutMutex_);
                remoteOutboundMoves_.clear();
            }
            remoteExtensionConnected_ = true;
            remoteLastPollTick_ = 0;
            ResetRemotePlayTransportState("init/reconnect");
            ApplyRemoteClockSyncFromJson(body, true);

            if (loadedRemoteMoves)
            {
                const int ply = static_cast<int>(history_.size());
                engineStatusText_ = L"Remote Play connected from website move list: ";
                engineStatusText_ += std::to_wstring(ply);
                engineStatusText_ += L" ply.";
            }
            else if (usedCurrentPositionBaseline)
            {
                engineStatusText_ = L"Remote Play connected from current board baseline; recording future moves only.";
                if (!initReplayError.empty())
                {
                    engineStatusText_ += L" Replay issue: ";
                    engineStatusText_ += initReplayError;
                }
            }
            else
            {
                engineStatusText_ = loadedRemoteFen
                    ? L"Remote Play connected with current Chess.com position."
                    : L"Remote Play connected with default starting position.";
            }

            UpdateControlEnabledState();
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            if (RemoteShouldEvaluate() && !ShouldReuseRemoteEngineMoveSearchForEval())
                StartPositionAnalysis(BuildFen());
            ScheduleMaybeStartEngineMove();

            return HttpJson("{\"ok\":true,\"mode\":\"remote\",\"port\":3000,\"source\":\"" +
                std::string(loadedRemoteMoves ? "moves" : (usedCurrentPositionBaseline ? "baseline" : (loadedRemoteFen ? "fen" : "default"))) +
                "\",\"historyImported\":" + std::string(loadedRemoteMoves ? "true" : "false") +
                ",\"initNever409\":true" +
                ",\"build\":\"" + JsonEscape(kRemotePlayBuild) + "\"" +
                ",\"warning\":\"" + JsonEscape(WideToUtf8(initReplayError)) + "\"}");
        }

        if (path == "/opponentMove")
        {
            const std::string moveText = JsonStringValue(body, "move");
            const std::string browserAfterFen = JsonStringValue(body, "afterFen");
            Move move;
            bool trustedWebsiteCastle = false;
            bool trustedWebsiteMove = false;
            if (appMode_ != AppMode::RemotePlay)
                return HttpJson("{\"ok\":false,\"error\":\"not in Remote Play mode\"}", 409, "Conflict");

            if (moveText.empty() || !FindLegalMoveFromUci(moveText, move))
            {
                trustedWebsiteCastle = !moveText.empty() && TryTrustedWebsiteCastleMoveFromUci(moveText, browserAfterFen, move);
                trustedWebsiteMove = trustedWebsiteCastle || (!moveText.empty() && TryTrustedWebsiteMoveFromUci(moveText, browserAfterFen, move));
                if (!trustedWebsiteMove)
                {
                    // Never recover an active game by blindly setting afterFen here.
                    // A transient website board can be missing pieces for seconds,
                    // especially during captures. If accepted, that FEN rewrite
                    // desyncs native history and makes move navigation jump.
                    engineStatusText_ = L"Remote opponent move rejected: illegal/unknown move; FEN fallback disabled to protect history.";
                    UpdateGameStatus();
                    InvalidateRect(hwnd_, nullptr, FALSE);
                    return HttpJson("{\"ok\":false,\"error\":\"illegal or unknown move; fallback fen sync disabled\"}", 400, "Bad Request");
                }
            }

            const PieceColor mover = currentTurn_;
            const std::string beforeFen = BuildFen();
            const int materialBefore = MaterialScoreFor(mover);
            const bool wasCapture = move.enPassant || board_[move.to.row][move.to.col].type != PieceType::None;
            MakeMove(move);
            ApplyRemoteClockSyncFromJson(body, false);
            remoteLastClickFailureBlocked_ = false;
            remoteLastClickFailureMove_.clear();
            remoteLastClickFailureReason_.clear();
            PlayMoveSound(wasCapture);
            const std::string afterFen = BuildFen();
            if (appMode_ == AppMode::RemotePlay)
                MarkRemoteLocalMoveAppliedLocally(afterFen);
            const int materialAfter = MaterialScoreFor(mover);
            const int historyIndex = static_cast<int>(history_.size()) - 1;

            if (RemoteShouldEvaluate())
            {
                StartMoveAnalysis(beforeFen, afterFen, mover, moveText, materialBefore, materialAfter, historyIndex);

                // If Play as Engine is enabled and the opponent just handed the turn
                // to our side, the primary engine's move search will provide the
                // current-position eval/arrows/lines. Do not start a second live
                // position analysis for the same FEN.
                if (!ShouldReuseRemoteEngineMoveSearchForEval())
                    StartPositionAnalysis(afterFen);
            }

            engineStatusText_ = trustedWebsiteMove
                ? L"Remote opponent move accepted from website board: "
                : L"Remote opponent move received: ";
            engineStatusText_ += Utf8ToWide(moveText);
            const bool premoveApplied = TryApplyPendingPremove();
            if (!premoveApplied)
                MaybeStartEngineMove();
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return HttpJson(std::string("{\"ok\":true") +
                (trustedWebsiteCastle ? ",\"trustedWebsiteCastle\":true" : "") +
                (trustedWebsiteMove ? ",\"trustedWebsiteMove\":true" : "") +
                "}");

        }

        if (path == "/poll")
        {
            remoteLastPollTick_ = GetTickCount();
            MaybeStartEngineMove();

            const std::string move = RemoteMoveForPoll();
            if (move.empty())
                return HttpJson("{\"ok\":true,\"move\":null,\"moveId\":0,\"moveInFlight\":" +
                    std::string(remoteMoveInFlight_ ? "true" : "false") + RemotePollDiagnosticJson() + "}");

            std::string promotionJson;
            if (move.size() >= 5)
            {
                const char promo = static_cast<char>(std::tolower(static_cast<unsigned char>(move[4])));
                if (promo == 'q' || promo == 'n' || promo == 'r' || promo == 'b')
                {
                    promotionJson = std::string(",\"promotion\":\"") + promo + "\"";
                    promotionJson += ",\"promotionSquare\":\"" + JsonEscape(move.substr(2, 2)) + "\"";
                }
            }

            return HttpJson("{\"ok\":true,\"move\":\"" + JsonEscape(move) +
                "\",\"moveId\":" + std::to_string(RemoteMoveIdForPoll()) +
                promotionJson +
                ",\"moveInFlight\":true" + RemotePollDiagnosticJson() + "}");
        }

        if (path == "/moveApplied")
        {
            const std::string moveText = JsonStringValue(body, "move");
            const unsigned long long moveId = JsonUnsignedLongLongValue(body, "moveId", 0);
            const std::string fen = JsonStringValue(body, "fen");
            if (appMode_ != AppMode::RemotePlay)
                return HttpJson("{\"ok\":false,\"error\":\"not in Remote Play mode\"}", 409, "Conflict");

            if (!RemoteMoveAckMatches(moveText, moveId))
            {
                return HttpJson("{\"ok\":false,\"error\":\"stale or mismatched move ack\",\"ignored\":true}", 409, "Conflict");
            }

            bool appliedAsMove = false;
            std::string beforeFen;
            std::string afterFen;
            PieceColor mover = currentTurn_;
            int materialBefore = 0;
            int materialAfter = 0;
            int historyIndex = -1;

            Move move;
            if (!moveText.empty() && FindLegalMoveFromUci(moveText, move))
            {
                beforeFen = BuildFen();
                mover = currentTurn_;
                materialBefore = MaterialScoreFor(mover);
                const bool wasCapture = move.enPassant || board_[move.to.row][move.to.col].type != PieceType::None;

                // This is the only place Remote Play applies a local/client move.
                // The browser already confirmed it, so currentTurn_ flips once.
                MakeMove(move);
                ApplyRemoteClockSyncFromJson(body, false);
                remoteLastClickFailureBlocked_ = false;
                remoteLastClickFailureMove_.clear();
                remoteLastClickFailureReason_.clear();
                PlayMoveSound(wasCapture);

                afterFen = BuildFen();
                materialAfter = MaterialScoreFor(mover);
                historyIndex = static_cast<int>(history_.size()) - 1;
                appliedAsMove = true;
            }

            if (!appliedAsMove)
            {
                // A /moveApplied ACK is allowed to confirm exactly one pending
                // native move, not repair the game by setting FEN. If the move is
                // not legal in the native client's current state, applying the
                // ACK FEN would desync board history/navigation.
                engineStatusText_ = L"Remote Play rejected moveApplied ACK because the move is not legal in native state.";
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return HttpJson("{\"ok\":false,\"error\":\"moveApplied move is illegal in native state; fen overwrite disabled\"}", 409, "Conflict");
            }
            else if (!fen.empty() && BuildFen() != fen)
            {
                // Important: do NOT SetCurrentBoardFromFen here. The ACK may have
                // raced with an opponent reply. Keep native history correct by
                // recording exactly one move; the extension must send any opponent
                // reply separately through /opponentMove.
                engineStatusText_ = L"Remote Play confirmed move; ignored mismatched ACK FEN to preserve one-ply history.";
            }

            CompleteRemoteMoveAck(moveText, moveId);

            if (appliedAsMove && RemoteShouldEvaluate())
            {
                if (!beforeFen.empty() && !afterFen.empty())
                    StartMoveAnalysis(beforeFen, afterFen, mover, moveText, materialBefore, materialAfter, historyIndex);
                if (!ShouldReuseRemoteEngineMoveSearchForEval())
                    StartPositionAnalysis(BuildFen());
            }
            else if (RemoteShouldEvaluate() && !ShouldReuseRemoteEngineMoveSearchForEval())
            {
                StartPositionAnalysis(BuildFen());
            }

            engineStatusText_ = L"Remote Play extension confirmed browser move.";
            MaybeStartEngineMove();
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return HttpJson("{\"ok\":true,\"acked\":true}");
        }

        if (path == "/resetRemote")
        {
            const std::string reason = JsonStringValue(body, "reason");
            ResetRemotePlayTransportState(reason, true);
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return HttpJson("{\"ok\":true,\"reset\":true,\"reason\":\"" + JsonEscape(reason) + "\"}");
        }

        if (path == "/moveFailed")
        {
            const std::string moveText = JsonStringValue(body, "move");
            const unsigned long long moveId = JsonUnsignedLongLongValue(body, "moveId", 0);
            const std::string reason = JsonStringValue(body, "reason");
            const std::string fen = JsonStringValue(body, "fen");

            if (TryApplyRemoteMoveFailedAsApplied(moveText, moveId, fen, body))
            {
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return HttpJson("{\"ok\":true,\"acked\":true,\"recoveredAppliedFromMoveFailed\":true,\"move\":\"" +
                    JsonEscape(moveText) + "\"}");
            }

            FailRemoteMoveAck(moveText, moveId, reason, fen);
            remoteLastClickFailureBlocked_ = true;
            remoteLastClickFailureMove_ = moveText;
            remoteLastClickFailureReason_ = reason;
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return HttpJson("{\"ok\":true,\"cleared\":true,\"blockedUntilOpponentMoveOrRestart\":true,\"move\":\"" +
                JsonEscape(moveText) + "\",\"reason\":\"" + JsonEscape(reason) + "\"}");
        }

        return HttpJson("{\"ok\":false,\"error\":\"unknown endpoint\"}", 404, "Not Found");
    }

    void HandleRemoteClient(SOCKET client)
    {
        std::string request;
        char buffer[4096];
        int received = 0;
        while ((received = recv(client, buffer, sizeof(buffer), 0)) > 0)
        {
            request.append(buffer, buffer + received);
            size_t headerEnd = request.find("\r\n\r\n");
            if (headerEnd != std::string::npos)
            {
                size_t contentLength = 0;
                std::string headers = request.substr(0, headerEnd);
                std::string lower = headers;
                std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                size_t cl = lower.find("content-length:");
                if (cl != std::string::npos)
                {
                    cl += 15;
                    while (cl < lower.size() && std::isspace(static_cast<unsigned char>(lower[cl])))
                        ++cl;
                    contentLength = static_cast<size_t>(std::strtoul(lower.c_str() + cl, nullptr, 10));
                }
                if (request.size() >= headerEnd + 4 + contentLength)
                    break;
            }
        }

        if (request.empty())
        {
            closesocket(client);
            return;
        }

        std::istringstream firstLine(request);
        std::string method;
        std::string path;
        firstLine >> method >> path;
        const size_t query = path.find('?');
        if (query != std::string::npos)
            path = path.substr(0, query);

        std::string body;
        const size_t headerEnd = request.find("\r\n\r\n");
        if (headerEnd != std::string::npos)
            body = request.substr(headerEnd + 4);

        std::string response;
        HWND targetHwnd = hwnd_;
        if (targetHwnd && !closing_.load())
        {
            RemoteHttpRequest remoteRequest{};
            remoteRequest.method = method;
            remoteRequest.path = path;
            remoteRequest.body = body;

            // This must be synchronous.  The request object is stack-owned by this
            // client thread.  Posting it lets the stack object expire if the UI thread
            // is busy during engine switching/restarts, and then WM_REMOTE_HTTP can
            // crash when assigning request->response.
            SendMessageW(targetHwnd, WM_REMOTE_HTTP, 0, reinterpret_cast<LPARAM>(&remoteRequest));
            response = remoteRequest.response.empty()
                ? HttpJson("{\"ok\":false,\"error\":\"empty response\"}", 500, "Internal Server Error")
                : remoteRequest.response;
        }
        else
        {
            response = HttpJson("{\"ok\":false,\"error\":\"server unavailable\"}", 503, "Unavailable");
        }

        send(client, response.c_str(), static_cast<int>(response.size()), 0);
        closesocket(client);
    }

    void StartRemoteServer()
    {
        if (remoteServerRunning_.load())
            return;

        remoteServerRunning_ = true;
        remoteServerThread_ = std::thread([this]() {
            WSADATA data{};
            if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
            {
                remoteServerRunning_ = false;
                return;
            }

            SOCKET listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
            remoteListenSocket_ = listenSocket;
            if (listenSocket == INVALID_SOCKET)
            {
                WSACleanup();
                remoteServerRunning_ = false;
                return;
            }

            BOOL opt = TRUE;
            setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

            sockaddr_in addr{};
            addr.sin_family = AF_INET;
            addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            addr.sin_port = htons(3000);

            if (bind(listenSocket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR ||
                listen(listenSocket, SOMAXCONN) == SOCKET_ERROR)
            {
                closesocket(listenSocket);
                remoteListenSocket_ = INVALID_SOCKET;
                WSACleanup();
                remoteServerRunning_ = false;
                return;
            }

            AddDebugLogLine("!! Remote Play server listening on http://localhost:3000");

            while (remoteServerRunning_.load())
            {
                SOCKET client = accept(listenSocket, nullptr, nullptr);
                if (client == INVALID_SOCKET)
                    break;
                std::thread(&ChessApp::HandleRemoteClient, this, client).detach();
            }

            closesocket(listenSocket);
            remoteListenSocket_ = INVALID_SOCKET;
            WSACleanup();
            remoteServerRunning_ = false;
            });
    }

    void StopRemoteServer()
    {
        remoteServerRunning_ = false;
        if (remoteListenSocket_ != INVALID_SOCKET)
        {
            closesocket(remoteListenSocket_);
            remoteListenSocket_ = INVALID_SOCKET;
        }
        if (remoteServerThread_.joinable())
            remoteServerThread_.join();
    }

    void UpdateSoundToggleButton()
    {
        if (soundToggleButton_)
            SetWindowTextW(soundToggleButton_, soundsEnabled_ ? L"Sound: On" : L"Sound: Off");
    }

    void ToggleSoundsEnabled()
    {
        soundsEnabled_ = !soundsEnabled_;
        UpdateSoundToggleButton();
        engineStatusText_ = soundsEnabled_ ? L"Move sounds enabled." : L"Move sounds muted.";
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    static std::string NormalizeOpeningSan(std::string san)
    {
        san.erase(std::remove(san.begin(), san.end(), '+'), san.end());
        san.erase(std::remove(san.begin(), san.end(), '#'), san.end());
        san.erase(std::remove(san.begin(), san.end(), '!'), san.end());
        san.erase(std::remove(san.begin(), san.end(), '?'), san.end());
        return san;
    }

    void LoadOpeningBook()
    {
        openingBook_.clear();

        const std::wstring path = AssetPath(L"openings\\openings.tsv");
        std::ifstream file(path);
        if (!file)
        {
            AddDebugLogLine("!! openings database not found: assets/openings/openings.tsv");
            return;
        }

        std::string line;
        while (std::getline(file, line))
        {
            line = TrimAscii(line);
            if (line.empty() || line[0] == '#')
                continue;

            const size_t tab = line.find('\t');
            if (tab == std::string::npos)
                continue;

            const std::string name = TrimAscii(line.substr(0, tab));
            const std::string movesText = TrimAscii(line.substr(tab + 1));
            if (name.empty() || movesText.empty())
                continue;

            OpeningEntry entry;
            entry.name = Utf8ToWide(name);

            std::istringstream stream(movesText);
            std::string token;
            while (stream >> token)
            {
                token = NormalizeOpeningSan(token);
                if (!token.empty())
                    entry.moves.push_back(token);
            }

            if (!entry.moves.empty())
                openingBook_.push_back(entry);
        }

        std::ostringstream status;
        status << "!! openings loaded: " << openingBook_.size();
        AddDebugLogLine(status.str());
    }

    bool OpeningEntryMatchesThroughPly(const OpeningEntry& entry, int plyCount) const
    {
        if (plyCount <= 0 || static_cast<size_t>(plyCount) > entry.moves.size() || plyCount > static_cast<int>(history_.size()))
            return false;

        for (int i = 0; i < plyCount; ++i)
        {
            if (NormalizeOpeningSan(history_[static_cast<size_t>(i)].san) != entry.moves[static_cast<size_t>(i)])
                return false;
        }

        return true;
    }

    bool IsMoveByBookIndex(int historyIndex) const
    {
        const int plyCount = historyIndex + 1;
        if (plyCount <= 0)
            return false;

        for (const OpeningEntry& entry : openingBook_)
        {
            if (OpeningEntryMatchesThroughPly(entry, plyCount))
                return true;
        }

        return false;
    }

    std::wstring CurrentOpeningText() const
    {
        if (openingBook_.empty())
            return L"";

        int limit = IsViewingHistory() ? viewedPly_ : static_cast<int>(history_.size());
        if (limit <= 0)
            return L"";
        limit = ClampInt(limit, 0, static_cast<int>(history_.size()));

        const OpeningEntry* best = nullptr;
        int bestLen = 0;
        bool exact = false;

        for (const OpeningEntry& entry : openingBook_)
        {
            const int compareCount = std::min(limit, static_cast<int>(entry.moves.size()));
            if (compareCount <= 0)
                continue;

            if (!OpeningEntryMatchesThroughPly(entry, compareCount))
                continue;

            const bool entryComplete = static_cast<int>(entry.moves.size()) <= limit;
            if (compareCount > bestLen || (compareCount == bestLen && entryComplete && !exact))
            {
                best = &entry;
                bestLen = compareCount;
                exact = entryComplete;
            }
        }

        if (!best)
            return L"";

        std::wstring out = L"Opening: ";
        out += best->name;
        if (!exact)
            out += L" (developing)";
        return out;
    }

    void UpdateControlEnabledState()
    {
        const bool haveEngines = HaveReadyEngines();
        const bool primaryHasElo = haveEngines && SelectedEngineSupportsElo(primaryEngineCombo_);
        const bool secondaryHasElo = haveEngines && SelectedEngineSupportsElo(secondaryEngineCombo_);

        if (haveEngines && !primaryHasElo && maxStrengthCheck_)
            SendMessageW(maxStrengthCheck_, BM_SETCHECK, BST_CHECKED, 0);
        if (haveEngines && !secondaryHasElo && secondaryMaxStrengthCheck_)
            SendMessageW(secondaryMaxStrengthCheck_, BM_SETCHECK, BST_CHECKED, 0);

        const bool primaryMax = maxStrengthCheck_ && SendMessageW(maxStrengthCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
        const bool secondaryMax = secondaryMaxStrengthCheck_ && SendMessageW(secondaryMaxStrengthCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
        const BOOL engineConfigEnabled = haveEngines ? TRUE : FALSE;

        if (primaryEngineCombo_)
            EnableWindow(primaryEngineCombo_, TRUE);
        if (secondaryEngineCombo_)
            EnableWindow(secondaryEngineCombo_, TRUE);

        if (maxStrengthCheck_)
            EnableWindow(maxStrengthCheck_, engineConfigEnabled);
        if (secondaryMaxStrengthCheck_)
            EnableWindow(secondaryMaxStrengthCheck_, engineConfigEnabled);
        if (depthEdit_)
            EnableWindow(depthEdit_, engineConfigEnabled);
        if (depthDownButton_)
            EnableWindow(depthDownButton_, engineConfigEnabled);
        if (depthUpButton_)
            EnableWindow(depthUpButton_, engineConfigEnabled);
        if (eloEdit_)
            EnableWindow(eloEdit_, (haveEngines && !primaryMax && primaryHasElo) ? TRUE : FALSE);
        if (secondaryDepthEdit_)
            EnableWindow(secondaryDepthEdit_, engineConfigEnabled);
        if (secondaryDepthDownButton_)
            EnableWindow(secondaryDepthDownButton_, engineConfigEnabled);
        if (secondaryDepthUpButton_)
            EnableWindow(secondaryDepthUpButton_, engineConfigEnabled);
        if (secondaryEloEdit_)
            EnableWindow(secondaryEloEdit_, (haveEngines && !secondaryMax && secondaryHasElo) ? TRUE : FALSE);

        if (engineTimeoutEdit_)
            EnableWindow(engineTimeoutEdit_, engineConfigEnabled);
        if (engineThreadsEdit_)
            EnableWindow(engineThreadsEdit_, engineConfigEnabled);
        if (engineThreadsDownButton_)
            EnableWindow(engineThreadsDownButton_, engineConfigEnabled);
        if (engineThreadsUpButton_)
            EnableWindow(engineThreadsUpButton_, engineConfigEnabled);
        if (drawsCheck_)
            EnableWindow(drawsCheck_, appMode_ == AppMode::NoOperation ? FALSE : TRUE);
        if (fixedDepthAnalysisCheck_)
            EnableWindow(fixedDepthAnalysisCheck_, (haveEngines && appMode_ == AppMode::AnalyzePosition) ? TRUE : FALSE);

        if (uciConfigSwitchButton_)
            EnableWindow(uciConfigSwitchButton_, engineConfigEnabled);
        if (uciConfigSaveButton_)
            EnableWindow(uciConfigSaveButton_, engineConfigEnabled);
        if (uciConfigEdit_)
            EnableWindow(uciConfigEdit_, engineConfigEnabled);

        for (HWND edit : primaryCustomOptionEdits_)
            if (edit)
                EnableWindow(edit, engineConfigEnabled);
        for (HWND edit : secondaryCustomOptionEdits_)
            if (edit)
                EnableWindow(edit, engineConfigEnabled);

        EnableWindow(showLinesCheck_, (haveEngines && appMode_ == AppMode::AnalyzePosition) ? TRUE : FALSE);
        if (linesCountEdit_)
            EnableWindow(linesCountEdit_, (haveEngines && (appMode_ == AppMode::AnalyzePosition || IsRandomizeLinesEnabled())) ? TRUE : FALSE);
        if (randomizeLinesCheck_)
            EnableWindow(randomizeLinesCheck_, engineConfigEnabled);
        if (fullContinuousAnalysisCheck_)
            EnableWindow(fullContinuousAnalysisCheck_, (haveEngines && appMode_ == AppMode::AnalyzePosition) ? TRUE : FALSE);
        if (remoteEvalCheck_)
            EnableWindow(remoteEvalCheck_, (haveEngines && appMode_ == AppMode::RemotePlay) ? TRUE : FALSE);
        if (remotePlayAsEngineCheck_)
            EnableWindow(remotePlayAsEngineCheck_, (haveEngines && appMode_ == AppMode::RemotePlay) ? TRUE : FALSE);
        EnableWindow(secondaryUseForAnalysisCheck_, (haveEngines && secondaryEngineReady_) ? TRUE : FALSE);
        if (swapEngineSidesButton_)
            EnableWindow(swapEngineSidesButton_, haveEngines ? TRUE : FALSE);
        if (soundToggleButton_)
            EnableWindow(soundToggleButton_, TRUE);
        if (humanMoveCheck_)
            EnableWindow(humanMoveCheck_, engineConfigEnabled);
        if (humanEloEdit_)
            EnableWindow(humanEloEdit_, (haveEngines && (IsHumanMoveEnabled() || IsHumanTimeEnabled())) ? TRUE : FALSE);
        if (humanEloLabel_)
            EnableWindow(humanEloLabel_, (haveEngines && (IsHumanMoveEnabled() || IsHumanTimeEnabled())) ? TRUE : FALSE);
        if (humanTimeCheck_)
            EnableWindow(humanTimeCheck_, engineConfigEnabled);
        if (instantReplyCheck_)
            EnableWindow(instantReplyCheck_, engineConfigEnabled);
        const bool humanDepthOffsetEnabled = haveEngines && (IsHumanMoveEnabled() || IsHumanTimeEnabled());
        if (humanDepthOffsetLabel_)
            EnableWindow(humanDepthOffsetLabel_, humanDepthOffsetEnabled ? TRUE : FALSE);
        if (humanDepthOffsetEdit_)
            EnableWindow(humanDepthOffsetEdit_, humanDepthOffsetEnabled ? TRUE : FALSE);
        if (humanDepthOffsetUpButton_)
            EnableWindow(humanDepthOffsetUpButton_, humanDepthOffsetEnabled ? TRUE : FALSE);
        if (humanDepthOffsetDownButton_)
            EnableWindow(humanDepthOffsetDownButton_, humanDepthOffsetEnabled ? TRUE : FALSE);

        UpdateEngineSideLabels();
        UpdateSoundToggleButton();

        if (playWhiteRadio_)
            SetWindowTextW(playWhiteRadio_, (appMode_ == AppMode::PlayStockfish || appMode_ == AppMode::RemotePlay) ? L"Play White" : L"View White");
        if (playBlackRadio_)
            SetWindowTextW(playBlackRadio_, (appMode_ == AppMode::PlayStockfish || appMode_ == AppMode::RemotePlay) ? L"Play Black" : L"View Black");
    }

    int ReadIntEdit(HWND edit, int fallback, int minValue, int maxValue)
    {
        if (!edit)
            return fallback;

        wchar_t original[64]{};
        GetWindowTextW(edit, original, 64);
        wchar_t* end = nullptr;
        long value = wcstol(original, &end, 10);
        if (end == original)
            value = fallback;

        if (minValue <= maxValue)
            value = ClampInt(static_cast<int>(value), minValue, maxValue);

        wchar_t normalized[64]{};
        swprintf_s(normalized, L"%ld", value);
        if (wcscmp(original, normalized) != 0)
        {
            const bool wasSuppressing = suppressControlChangeRestart_;
            suppressControlChangeRestart_ = true;
            SetWindowTextW(edit, normalized);
            suppressControlChangeRestart_ = wasSuppressing;
        }

        return static_cast<int>(value);
    }

    int ReadIntEditNoWrite(HWND edit, int fallback, int minValue, int maxValue) const
    {
        if (!edit)
            return fallback;

        wchar_t buffer[64]{};
        GetWindowTextW(edit, buffer, 64);
        wchar_t* end = nullptr;
        long value = wcstol(buffer, &end, 10);
        if (end == buffer)
            value = fallback;

        if (minValue <= maxValue)
            return ClampInt(static_cast<int>(value), minValue, maxValue);
        return static_cast<int>(value);
    }

    double ReadDoubleEditNoWrite(HWND edit, double fallback, double minValue, double maxValue) const
    {
        if (!edit)
            return fallback;

        wchar_t buffer[64]{};
        GetWindowTextW(edit, buffer, 64);
        wchar_t* end = nullptr;
        double value = wcstod(buffer, &end);
        if (end == buffer || !std::isfinite(value))
            value = fallback;

        if (minValue <= maxValue)
            value = std::max(minValue, std::min(maxValue, value));
        return value;
    }

    static std::wstring FormatPopupDouble(double value)
    {
        std::wostringstream out;
        out.setf(std::ios::fixed);
        out << std::setprecision(2) << value;
        std::wstring text = out.str();
        while (!text.empty() && text.back() == L'0')
            text.pop_back();
        if (!text.empty() && text.back() == L'.')
            text.pop_back();
        if (text.empty())
            text = L"0";
        return text;
    }

    bool TryReadDoubleEditNoWrite(HWND edit, double& value, double minValue, double maxValue) const
    {
        if (!edit)
            return false;

        wchar_t buffer[64]{};
        GetWindowTextW(edit, buffer, 64);
        wchar_t* p = buffer;
        while (*p && iswspace(*p))
            ++p;
        if (!*p)
            return false;

        wchar_t* end = nullptr;
        double parsed = wcstod(p, &end);
        if (end == p || !std::isfinite(parsed))
            return false;

        if (minValue <= maxValue)
            parsed = std::max(minValue, std::min(maxValue, parsed));
        value = parsed;
        return true;
    }

    static std::wstring FormatMultiplierText(double value)
    {
        value = std::max(0.0, std::min(10.0, value));
        wchar_t buffer[32]{};
        swprintf_s(buffer, L"%.2f", value);
        std::wstring text = buffer;
        while (text.size() > 1 && text.back() == L'0')
            text.pop_back();
        if (!text.empty() && text.back() == L'.')
            text.pop_back();
        return text;
    }

    static std::wstring FormatOptionalMultiplierText(double value)
    {
        if (value <= 0.0 || !std::isfinite(value))
            return L"";
        return FormatMultiplierText(value);
    }

    void ResetEngineSettingsToDefaults()
    {
        if (maxStrengthCheck_)
            SendMessageW(maxStrengthCheck_, BM_SETCHECK, BST_CHECKED, 0);
        if (secondaryMaxStrengthCheck_)
            SendMessageW(secondaryMaxStrengthCheck_, BM_SETCHECK, BST_CHECKED, 0);
        SetEloEditToSelectedEngineMax(eloEdit_, primaryEngineCombo_);
        SetEloEditToSelectedEngineMax(secondaryEloEdit_, secondaryEngineCombo_);
        if (depthEdit_)
            SetWindowTextW(depthEdit_, L"14");
        if (secondaryDepthEdit_)
            SetWindowTextW(secondaryDepthEdit_, L"14");
        if (linesCountEdit_)
            SetWindowTextW(linesCountEdit_, L"1");
        if (moveDelayEdit_)
            SetWindowTextW(moveDelayEdit_, L"0");
        if (randomizeLinesCheck_)
            SendMessageW(randomizeLinesCheck_, BM_SETCHECK, BST_UNCHECKED, 0);
        if (engineTimeoutEdit_)
            SetWindowTextW(engineTimeoutEdit_, L"0");
        if (engineThreadsEdit_)
            SetWindowTextW(engineThreadsEdit_, L"4");
        if (humanMoveCheck_)
            SendMessageW(humanMoveCheck_, BM_SETCHECK, BST_UNCHECKED, 0);
        if (humanTimeCheck_)
            SendMessageW(humanTimeCheck_, BM_SETCHECK, BST_UNCHECKED, 0);
        if (instantReplyCheck_)
            SendMessageW(instantReplyCheck_, BM_SETCHECK, BST_CHECKED, 0);
        if (humanEloEdit_)
            SetWindowTextW(humanEloEdit_, L"2400");
        if (humanDepthOffsetEdit_)
            SetWindowTextW(humanDepthOffsetEdit_, L"0");
        if (fullContinuousAnalysisCheck_)
            SendMessageW(fullContinuousAnalysisCheck_, BM_SETCHECK, BST_CHECKED, 0);
        if (secondaryUseForAnalysisCheck_)
            SendMessageW(secondaryUseForAnalysisCheck_, BM_SETCHECK, BST_UNCHECKED, 0);
        humanTimeBucketMultipliers_ = { 1.0, 1.0, 1.0, 1.0, 1.0 };
        humanTimeBucketMultiplierMaxes_ = { 0.0, 0.0, 0.0, 0.0, 0.0 };
        humanTimeOpeningHalfMoveLimit_ = 6;
        humanTimePieceCountSkipThreshold_ = 14;
        humanTimeOwnClockSkipSeconds_ = 15;
        humanTimeOpponentClockSkipSeconds_ = 15;
        humanTimeSkipChecks_ = { true, true, true, true, true, true, true };
        instantReplyConditions_ = { true, true, true, true, true };

        ApplyEngineEloRangesToEdits();
        UpdateControlEnabledState();
    }

    std::wstring UciConfigFilePath(bool primary) const
    {
        wchar_t modulePath[MAX_PATH]{};
        GetModuleFileNameW(nullptr, modulePath, MAX_PATH);
        const std::wstring dir = DirectoryOf(modulePath);
        return dir + (primary ? L"\\primary_config.txt" : L"\\secondary_config.txt");
    }

    std::wstring HumanTimeInstantSettingsFilePath() const
    {
        wchar_t modulePath[MAX_PATH]{};
        GetModuleFileNameW(nullptr, modulePath, MAX_PATH);
        return DirectoryOf(modulePath) + L"\\ht_instant_settings.txt";
    }

    void FlushHumanTimeInstantPopupControls()
    {
        for (int i = 0; i < kHumanTimeBucketMultiplierCount; ++i)
        {
            const size_t index = static_cast<size_t>(i);
            if (humanTimeMultiplierEdits_[index])
            {
                humanTimeBucketMultipliers_[index] = ReadDoubleEditNoWrite(
                    humanTimeMultiplierEdits_[index],
                    humanTimeBucketMultipliers_[index],
                    0.0,
                    10.0);
            }
            if (humanTimeMultiplierMaxEdits_[index])
            {
                double parsed = 0.0;
                humanTimeBucketMultiplierMaxes_[index] = TryReadDoubleEditNoWrite(
                    humanTimeMultiplierMaxEdits_[index],
                    parsed,
                    0.0,
                    10.0) ? parsed : 0.0;
            }
        }

        if (humanTimeThresholdEdits_[kHtThresholdOpeningHalfMoves])
        {
            humanTimeOpeningHalfMoveLimit_ = ReadIntEditNoWrite(
                humanTimeThresholdEdits_[kHtThresholdOpeningHalfMoves],
                humanTimeOpeningHalfMoveLimit_,
                0,
                80);
        }
        if (humanTimeThresholdEdits_[kHtThresholdPieceCount])
        {
            humanTimePieceCountSkipThreshold_ = ReadIntEditNoWrite(
                humanTimeThresholdEdits_[kHtThresholdPieceCount],
                humanTimePieceCountSkipThreshold_,
                0,
                32);
        }
        if (humanTimeThresholdEdits_[kHtThresholdOwnClockSeconds])
        {
            humanTimeOwnClockSkipSeconds_ = ReadIntEditNoWrite(
                humanTimeThresholdEdits_[kHtThresholdOwnClockSeconds],
                humanTimeOwnClockSkipSeconds_,
                0,
                3600);
        }
        if (humanTimeThresholdEdits_[kHtThresholdOpponentClockSeconds])
        {
            humanTimeOpponentClockSkipSeconds_ = ReadIntEditNoWrite(
                humanTimeThresholdEdits_[kHtThresholdOpponentClockSeconds],
                humanTimeOpponentClockSkipSeconds_,
                0,
                3600);
        }

        for (int i = 0; i < kHumanTimeSkipCheckCount; ++i)
        {
            HWND check = humanTimeSkipChecksControls_[static_cast<size_t>(i)];
            if (check)
                humanTimeSkipChecks_[static_cast<size_t>(i)] = SendMessageW(check, BM_GETCHECK, 0, 0) == BST_CHECKED;
        }

        for (int i = 0; i < kInstantReplyConditionCount; ++i)
        {
            HWND check = instantReplyConditionChecks_[static_cast<size_t>(i)];
            if (check)
                instantReplyConditions_[static_cast<size_t>(i)] = SendMessageW(check, BM_GETCHECK, 0, 0) == BST_CHECKED;
        }
    }

    void SaveHumanTimeInstantSettingsFile()
    {
        FlushHumanTimeInstantPopupControls();

        std::ostringstream out;
        out << "# DirectXChess Human Time / Instant Reply settings\n";
        out << "ht_enabled=" << (IsHumanTimeEnabled() ? 1 : 0) << '\n';
        out << "instant_reply_enabled=" << (IsInstantReplyEnabled() ? 1 : 0) << '\n';

        for (int i = 0; i < kHumanTimeBucketMultiplierCount; ++i)
        {
            out << "ht_multiplier_min_" << i << '=' << humanTimeBucketMultipliers_[static_cast<size_t>(i)] << '\n';
            out << "ht_multiplier_max_" << i << '=' << humanTimeBucketMultiplierMaxes_[static_cast<size_t>(i)] << '\n';
        }

        out << "ht_opening_half_moves=" << humanTimeOpeningHalfMoveLimit_ << '\n';
        out << "ht_piece_count_threshold=" << humanTimePieceCountSkipThreshold_ << '\n';
        out << "ht_own_clock_min_seconds=" << humanTimeOwnClockSkipSeconds_ << '\n';
        out << "ht_opponent_clock_min_seconds=" << humanTimeOpponentClockSkipSeconds_ << '\n';

        for (int i = 0; i < kHumanTimeSkipCheckCount; ++i)
            out << "ht_skip_" << i << '=' << (humanTimeSkipChecks_[static_cast<size_t>(i)] ? 1 : 0) << '\n';

        for (int i = 0; i < kInstantReplyConditionCount; ++i)
            out << "instant_condition_" << i << '=' << (instantReplyConditions_[static_cast<size_t>(i)] ? 1 : 0) << '\n';

        WriteUtf8TextFile(HumanTimeInstantSettingsFilePath(), out.str());
    }

    void LoadHumanTimeInstantSettingsFile()
    {
        const std::string text = ReadUtf8TextFile(HumanTimeInstantSettingsFilePath());
        if (text.empty())
            return;

        auto parseBool = [](const std::string& value, bool fallback) -> bool {
            std::string lower = TrimAscii(value);
            std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) {
                return static_cast<char>(std::tolower(ch));
                });
            if (lower == "1" || lower == "true" || lower == "yes" || lower == "on")
                return true;
            if (lower == "0" || lower == "false" || lower == "no" || lower == "off")
                return false;
            return fallback;
            };

        auto parseInt = [](const std::string& value, int fallback, int low, int high) -> int {
            char* end = nullptr;
            long parsed = strtol(value.c_str(), &end, 10);
            if (end == value.c_str())
                return fallback;
            return ClampInt(static_cast<int>(parsed), low, high);
            };

        auto parseDouble = [](const std::string& value, double fallback, double low, double high) -> double {
            char* end = nullptr;
            double parsed = strtod(value.c_str(), &end);
            if (end == value.c_str() || !std::isfinite(parsed))
                return fallback;
            return std::max(low, std::min(high, parsed));
            };

        std::istringstream input(text);
        std::string line;
        while (std::getline(input, line))
        {
            if (!line.empty() && line.back() == '\r')
                line.pop_back();
            line = TrimAscii(line);
            if (line.empty() || line[0] == '#' || line.rfind("//", 0) == 0)
                continue;

            const size_t equals = line.find('=');
            if (equals == std::string::npos)
                continue;

            const std::string key = TrimAscii(line.substr(0, equals));
            const std::string value = TrimAscii(line.substr(equals + 1));

            if (key == "ht_enabled")
            {
                if (humanTimeCheck_)
                    SendMessageW(humanTimeCheck_, BM_SETCHECK, parseBool(value, IsHumanTimeEnabled()) ? BST_CHECKED : BST_UNCHECKED, 0);
            }
            else if (key == "instant_reply_enabled")
            {
                if (instantReplyCheck_)
                    SendMessageW(instantReplyCheck_, BM_SETCHECK, parseBool(value, IsInstantReplyEnabled()) ? BST_CHECKED : BST_UNCHECKED, 0);
            }
            else if (key == "ht_opening_half_moves")
            {
                humanTimeOpeningHalfMoveLimit_ = parseInt(value, humanTimeOpeningHalfMoveLimit_, 0, 80);
            }
            else if (key == "ht_piece_count_threshold")
            {
                humanTimePieceCountSkipThreshold_ = parseInt(value, humanTimePieceCountSkipThreshold_, 0, 32);
            }
            else if (key == "ht_own_clock_min_seconds")
            {
                humanTimeOwnClockSkipSeconds_ = parseInt(value, humanTimeOwnClockSkipSeconds_, 0, 3600);
            }
            else if (key == "ht_opponent_clock_min_seconds")
            {
                humanTimeOpponentClockSkipSeconds_ = parseInt(value, humanTimeOpponentClockSkipSeconds_, 0, 3600);
            }
            else if (key.rfind("ht_multiplier_min_", 0) == 0)
            {
                const int index = parseInt(key.substr(18), -1, -1, kHumanTimeBucketMultiplierCount - 1);
                if (index >= 0)
                    humanTimeBucketMultipliers_[static_cast<size_t>(index)] = parseDouble(value, humanTimeBucketMultipliers_[static_cast<size_t>(index)], 0.0, 10.0);
            }
            else if (key.rfind("ht_multiplier_max_", 0) == 0)
            {
                const int index = parseInt(key.substr(18), -1, -1, kHumanTimeBucketMultiplierCount - 1);
                if (index >= 0)
                    humanTimeBucketMultiplierMaxes_[static_cast<size_t>(index)] = parseDouble(value, humanTimeBucketMultiplierMaxes_[static_cast<size_t>(index)], 0.0, 10.0);
            }
            else if (key.rfind("ht_skip_", 0) == 0)
            {
                const int index = parseInt(key.substr(8), -1, -1, kHumanTimeSkipCheckCount - 1);
                if (index >= 0)
                    humanTimeSkipChecks_[static_cast<size_t>(index)] = parseBool(value, humanTimeSkipChecks_[static_cast<size_t>(index)]);
            }
            else if (key.rfind("instant_condition_", 0) == 0)
            {
                const int index = parseInt(key.substr(18), -1, -1, kInstantReplyConditionCount - 1);
                if (index >= 0)
                    instantReplyConditions_[static_cast<size_t>(index)] = parseBool(value, instantReplyConditions_[static_cast<size_t>(index)]);
            }
        }
    }

    void LoadUciConfigFiles()
    {
        primaryUciConfigText_ = ReadUtf8TextFile(UciConfigFilePath(true));
        secondaryUciConfigText_ = ReadUtf8TextFile(UciConfigFilePath(false));
    }

    void StoreCurrentUciConfigFromEditor()
    {
        if (!uciConfigEdit_)
            return;

        const int len = GetWindowTextLengthW(uciConfigEdit_);
        std::wstring text(static_cast<size_t>(std::max(0, len)) + 1, L'\0');
        if (len > 0)
        {
            GetWindowTextW(uciConfigEdit_, text.data(), len + 1);
            text.resize(wcslen(text.c_str()));
        }
        else
        {
            text.clear();
        }

        if (uciConfigEditingPrimary_)
            primaryUciConfigText_ = WideToUtf8(text);
        else
            secondaryUciConfigText_ = WideToUtf8(text);
    }

    void LoadUciConfigEditorText()
    {
        if (!uciConfigEdit_)
            return;

        suppressUciConfigEditChange_ = true;
        const std::string& source = uciConfigEditingPrimary_ ? primaryUciConfigText_ : secondaryUciConfigText_;
        const std::wstring wide = Utf8ToWide(source);
        SetWindowTextW(uciConfigEdit_, wide.c_str());
        suppressUciConfigEditChange_ = false;
    }

    void UpdateUciConfigSwitchButtonText()
    {
        if (!uciConfigSwitchButton_)
            return;

        SetWindowTextW(uciConfigSwitchButton_, uciConfigEditingPrimary_ ? L"Switch to secondary" : L"Switch to primary");
    }

    void SwitchUciConfigEditorTarget()
    {
        StoreCurrentUciConfigFromEditor();

        // Re-read the target file on switch so external edits are picked up
        // without overwriting the text the user was just editing.
        if (uciConfigEditingPrimary_)
            secondaryUciConfigText_ = ReadUtf8TextFile(UciConfigFilePath(false));
        else
            primaryUciConfigText_ = ReadUtf8TextFile(UciConfigFilePath(true));

        uciConfigEditingPrimary_ = !uciConfigEditingPrimary_;
        LoadUciConfigEditorText();
        UpdateUciConfigSwitchButtonText();

        engineStatusText_ = uciConfigEditingPrimary_ ? L"Editing primary_config.txt UCI options." : L"Editing secondary_config.txt UCI options.";
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    bool IsCustomOptionEditId(int id, int* outSlot = nullptr) const
    {
        if (id >= ID_PRIMARY_CUSTOM_OPTION_EDIT_BASE && id < ID_PRIMARY_CUSTOM_OPTION_EDIT_BASE + kMaxCustomOptionInputs)
        {
            if (outSlot)
                *outSlot = 1;
            return true;
        }
        if (id >= ID_SECONDARY_CUSTOM_OPTION_EDIT_BASE && id < ID_SECONDARY_CUSTOM_OPTION_EDIT_BASE + kMaxCustomOptionInputs)
        {
            if (outSlot)
                *outSlot = 2;
            return true;
        }
        return false;
    }

    const EngineCandidate* SelectedEngineCandidateForSlot(int slot) const
    {
        return SelectedEngineCandidate(slot == 2 ? secondaryEngineCombo_ : primaryEngineCombo_);
    }

    static std::wstring CompactCustomOptionLabel(const CustomUciOption& option)
    {
        return Utf8ToWide(option.name);
    }

    HFONT CustomOptionLabelFontForPx(int pixelHeight)
    {
        pixelHeight = ClampInt(pixelHeight, kCustomOptionLabelFontMinPx, kCustomOptionLabelFontMaxPx);
        const size_t index = static_cast<size_t>(pixelHeight - kCustomOptionLabelFontMinPx);
        if (customOptionLabelFonts_[index])
            return customOptionLabelFonts_[index];

        LOGFONTW lf{};
        HFONT baseFont = reinterpret_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
        if (baseFont)
            GetObjectW(baseFont, sizeof(lf), &lf);
        else
            wcscpy_s(lf.lfFaceName, L"Segoe UI");

        lf.lfHeight = -pixelHeight;
        lf.lfWidth = 0;
        lf.lfWeight = FW_NORMAL;
        customOptionLabelFonts_[index] = CreateFontIndirectW(&lf);
        return customOptionLabelFonts_[index] ? customOptionLabelFonts_[index] : baseFont;
    }

    void FitCustomOptionLabelFont(HWND label, int width, int height)
    {
        if (!label || width <= 0 || height <= 0)
            return;

        wchar_t text[512]{};
        GetWindowTextW(label, text, static_cast<int>(_countof(text)));
        if (text[0] == L'\0')
        {
            SendMessageW(label, WM_SETFONT, reinterpret_cast<WPARAM>(CustomOptionLabelFontForPx(kCustomOptionLabelFontMaxPx)), TRUE);
            return;
        }

        HDC dc = GetDC(label);
        if (!dc)
            return;

        const int paddedWidth = std::max(1, width - 2);
        const int paddedHeight = std::max(1, height - 2);
        int chosenPx = kCustomOptionLabelFontMinPx;

        for (int px = kCustomOptionLabelFontMaxPx; px >= kCustomOptionLabelFontMinPx; --px)
        {
            HFONT font = CustomOptionLabelFontForPx(px);
            HGDIOBJ oldFont = font ? SelectObject(dc, font) : nullptr;

            SIZE textSize{};
            const BOOL measured = GetTextExtentPoint32W(dc, text, static_cast<int>(wcslen(text)), &textSize);

            if (oldFont)
                SelectObject(dc, oldFont);

            if (measured && textSize.cx <= paddedWidth && textSize.cy <= paddedHeight)
            {
                chosenPx = px;
                break;
            }
        }

        ReleaseDC(label, dc);
        SendMessageW(label, WM_SETFONT, reinterpret_cast<WPARAM>(CustomOptionLabelFontForPx(chosenPx)), TRUE);
    }

    void FitCustomOptionLabelFontToCurrentRect(HWND label)
    {
        if (!label)
            return;

        RECT rect{};
        if (GetClientRect(label, &rect))
            FitCustomOptionLabelFont(label, rect.right - rect.left, rect.bottom - rect.top);
    }

    void DestroyCustomOptionLabelFonts()
    {
        for (HFONT& font : customOptionLabelFonts_)
        {
            if (font)
            {
                DeleteObject(font);
                font = nullptr;
            }
        }
    }

    void EnsureOptionsPopupClass()
    {
        static ATOM popupClassAtom = 0;
        if (popupClassAtom != 0)
            return;

        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = ChessApp::OptionsPopupWndProc;
        wc.hInstance = instance_;
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        wc.lpszClassName = L"DirectXChessOptionsPopupClass";

        popupClassAtom = RegisterClassExW(&wc);
        if (popupClassAtom == 0 && GetLastError() == ERROR_CLASS_ALREADY_EXISTS)
            popupClassAtom = 1;
    }

    POINT ClampPopupToWorkArea(POINT screenPoint, int width, int height) const
    {
        HMONITOR monitor = MonitorFromPoint(screenPoint, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);
        if (monitor && GetMonitorInfoW(monitor, &mi))
        {
            screenPoint.x = std::max(mi.rcWork.left, std::min(screenPoint.x, mi.rcWork.right - width));
            screenPoint.y = std::max(mi.rcWork.top, std::min(screenPoint.y, mi.rcWork.bottom - height));
        }
        return screenPoint;
    }

    void ApplyPopupFont(HWND child)
    {
        if (child)
            SendMessageW(child, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    }

    HWND CreatePopupLabel(const wchar_t* text, int x, int y, int w, int h)
    {
        HWND child = CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE, x, y, w, h, optionsPopup_, nullptr, instance_, nullptr);
        ApplyPopupFont(child);
        return child;
    }

    HWND CreatePopupEdit(const std::wstring& text, int id, int x, int y, int w, int h)
    {
        HWND child = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", text.c_str(), WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, x, y, w, h, optionsPopup_, reinterpret_cast<HMENU>(id), instance_, nullptr);
        ApplyPopupFont(child);
        return child;
    }

    HWND CreatePopupCheck(const wchar_t* text, int id, bool checked, int x, int y, int w, int h)
    {
        HWND child = CreateWindowExW(0, L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, x, y, w, h, optionsPopup_, reinterpret_cast<HMENU>(id), instance_, nullptr);
        ApplyPopupFont(child);
        SendMessageW(child, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
        return child;
    }

    void CommitGifExportPopupState(bool updateStatus)
    {
        if (gifExportSettingEdits_[kGifSettingWidth])
            gifExportWidth_ = ReadIntEditNoWrite(gifExportSettingEdits_[kGifSettingWidth], gifExportWidth_, 160, 2048);
        if (gifExportSettingEdits_[kGifSettingHeight])
            gifExportHeight_ = ReadIntEditNoWrite(gifExportSettingEdits_[kGifSettingHeight], gifExportHeight_, 180, 2048);
        if (gifExportSettingEdits_[kGifSettingMoveDelayMs])
            gifExportMoveDelayMs_ = ReadIntEditNoWrite(gifExportSettingEdits_[kGifSettingMoveDelayMs], gifExportMoveDelayMs_, 10, 60000);
        if (gifExportSettingEdits_[kGifSettingStartDelayMs])
            gifExportStartDelayMs_ = ReadIntEditNoWrite(gifExportSettingEdits_[kGifSettingStartDelayMs], gifExportStartDelayMs_, 10, 60000);
        if (gifExportSettingEdits_[kGifSettingFinalDelayMs])
            gifExportFinalDelayMs_ = ReadIntEditNoWrite(gifExportSettingEdits_[kGifSettingFinalDelayMs], gifExportFinalDelayMs_, 10, 60000);
        if (gifExportSettingEdits_[kGifSettingBrilliantPauseMultiplier])
            gifExportBrilliantPauseMultiplier_ = ReadDoubleEditNoWrite(gifExportSettingEdits_[kGifSettingBrilliantPauseMultiplier], gifExportBrilliantPauseMultiplier_, 0.0, 10.0);
        if (gifExportSettingEdits_[kGifSettingBlunderPauseMultiplier])
            gifExportBlunderPauseMultiplier_ = ReadDoubleEditNoWrite(gifExportSettingEdits_[kGifSettingBlunderPauseMultiplier], gifExportBlunderPauseMultiplier_, 0.0, 10.0);
        if (gifExportUseAssetPiecesCheck_)
            gifExportUseAssetPieces_ = SendMessageW(gifExportUseAssetPiecesCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
        if (gifExportEvaluatePositionCheck_)
            gifExportEvaluatePosition_ = SendMessageW(gifExportEvaluatePositionCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
        if (gifExportShowLinesCheck_)
            gifExportShowLines_ = SendMessageW(gifExportShowLinesCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
        if (gifExportEmbedPgnCheck_)
            gifExportEmbedPgn_ = SendMessageW(gifExportEmbedPgnCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
        if (gifExportShowEloAccuracyCheck_)
            gifExportShowEloAccuracy_ = SendMessageW(gifExportShowEloAccuracyCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;

        if (updateStatus)
        {
            engineStatusText_ = L"GIF export settings updated.";
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
        }
    }

    void CloseOptionsPopup()
    {
        if (optionsPopup_ && IsWindow(optionsPopup_))
        {
            // Commit any text still sitting in the popup edit boxes before the
            // click-away auto-close destroys those HWNDs.
            if (optionsPopupKind_ == OptionsPopupKind::GifExport)
                CommitGifExportPopupState(false);
            else
                SaveHumanTimeInstantSettingsFile();

            HWND popup = optionsPopup_;
            optionsPopup_ = nullptr;
            DestroyWindow(popup);
        }
        OnOptionsPopupDestroyed(nullptr);
    }

    void OnOptionsPopupDestroyed(HWND destroyed)
    {
        if (destroyed && optionsPopup_ && destroyed != optionsPopup_)
            return;

        if (!destroyed || destroyed == optionsPopup_)
            optionsPopup_ = nullptr;
        optionsPopupKind_ = OptionsPopupKind::None;
        humanTimeMultiplierEdits_.fill(nullptr);
        humanTimeMultiplierMaxEdits_.fill(nullptr);
        humanTimeThresholdEdits_.fill(nullptr);
        humanTimeSkipChecksControls_.fill(nullptr);
        instantReplyConditionChecks_.fill(nullptr);
        gifExportSettingEdits_.fill(nullptr);
        gifExportUseAssetPiecesCheck_ = nullptr;
        gifExportEvaluatePositionCheck_ = nullptr;
        gifExportShowLinesCheck_ = nullptr;
        gifExportEmbedPgnCheck_ = nullptr;
        gifExportShowEloAccuracyCheck_ = nullptr;
    }

    void ShowHumanTimeOptionsPopup(POINT screenPoint)
    {
        CloseOptionsPopup();
        EnsureOptionsPopupClass();

        const int popupW = 370;
        const int popupH = 458;
        screenPoint = ClampPopupToWorkArea(screenPoint, popupW, popupH);
        optionsPopupKind_ = OptionsPopupKind::HumanTime;
        optionsPopup_ = CreateWindowExW(
            WS_EX_TOOLWINDOW,
            L"DirectXChessOptionsPopupClass",
            L"",
            WS_POPUP | WS_BORDER | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
            screenPoint.x,
            screenPoint.y,
            popupW,
            popupH,
            hwnd_,
            nullptr,
            instance_,
            this);
        if (!optionsPopup_)
            return;

        CreatePopupLabel(L"Human Time multipliers", 10, 8, 180, 18);
        static const wchar_t* multiplierLabels[kHumanTimeBucketMultiplierCount] = {
            L"Obvious", L"Routine", L"Trade", L"Tactical", L"Critical"
        };
        for (int i = 0; i < kHumanTimeBucketMultiplierCount; ++i)
        {
            const int y = 32 + i * 26;
            HWND label = CreatePopupLabel(multiplierLabels[i], 12, y + 3, 74, 20);
            FitCustomOptionLabelFont(label, 74, 20);
            humanTimeMultiplierEdits_[static_cast<size_t>(i)] = CreatePopupEdit(
                FormatMultiplierText(humanTimeBucketMultipliers_[static_cast<size_t>(i)]),
                ID_HUMAN_TIME_MULTIPLIER_EDIT_BASE + i,
                88, y, 50, 22);
            CreatePopupLabel(L"-> max", 146, y + 3, 52, 20);
            humanTimeMultiplierMaxEdits_[static_cast<size_t>(i)] = CreatePopupEdit(
                FormatOptionalMultiplierText(humanTimeBucketMultiplierMaxes_[static_cast<size_t>(i)]),
                ID_HUMAN_TIME_MULTIPLIER_MAX_EDIT_BASE + i,
                204, y, 50, 22);
        }

        CreatePopupLabel(L"Skip HT thresholds", 10, 166, 180, 18);
        CreatePopupLabel(L"Opening half-moves", 12, 190, 148, 20);
        humanTimeThresholdEdits_[kHtThresholdOpeningHalfMoves] = CreatePopupEdit(
            std::to_wstring(humanTimeOpeningHalfMoveLimit_),
            ID_HUMAN_TIME_THRESHOLD_EDIT_BASE + kHtThresholdOpeningHalfMoves,
            178, 188, 54, 22);

        CreatePopupLabel(L"Piece count ignore below", 12, 216, 162, 20);
        humanTimeThresholdEdits_[kHtThresholdPieceCount] = CreatePopupEdit(
            std::to_wstring(humanTimePieceCountSkipThreshold_),
            ID_HUMAN_TIME_THRESHOLD_EDIT_BASE + kHtThresholdPieceCount,
            178, 214, 54, 22);

        CreatePopupLabel(L"Our clock min sec", 12, 242, 148, 20);
        humanTimeThresholdEdits_[kHtThresholdOwnClockSeconds] = CreatePopupEdit(
            std::to_wstring(humanTimeOwnClockSkipSeconds_),
            ID_HUMAN_TIME_THRESHOLD_EDIT_BASE + kHtThresholdOwnClockSeconds,
            178, 240, 54, 22);

        CreatePopupLabel(L"Opponent clock min sec", 12, 268, 160, 20);
        humanTimeThresholdEdits_[kHtThresholdOpponentClockSeconds] = CreatePopupEdit(
            std::to_wstring(humanTimeOpponentClockSkipSeconds_),
            ID_HUMAN_TIME_THRESHOLD_EDIT_BASE + kHtThresholdOpponentClockSeconds,
            178, 266, 54, 22);

        CreatePopupLabel(L"Skip HT when", 10, 300, 160, 18);
        static const wchar_t* skipLabels[kHumanTimeSkipCheckCount] = {
            L"Piece count below threshold",
            L"Side to move is in check",
            L"Before opening half-move limit",
            L"Chosen move captures",
            L"Move escapes piece danger",
            L"Our clock below min",
            L"Opponent clock below min"
        };
        for (int i = 0; i < kHumanTimeSkipCheckCount; ++i)
        {
            humanTimeSkipChecksControls_[static_cast<size_t>(i)] = CreatePopupCheck(
                skipLabels[i],
                ID_HUMAN_TIME_SKIP_CHECK_BASE + i,
                humanTimeSkipChecks_[static_cast<size_t>(i)],
                12, 324 + i * 17, 330, 18);
        }

        ShowWindow(optionsPopup_, SW_SHOWNORMAL);
        SetWindowPos(optionsPopup_, HWND_TOP, screenPoint.x, screenPoint.y, popupW, popupH, SWP_SHOWWINDOW);
        if (humanTimeMultiplierEdits_[0])
            SetFocus(humanTimeMultiplierEdits_[0]);
    }

    void ShowInstantReplyOptionsPopup(POINT screenPoint)
    {
        CloseOptionsPopup();
        EnsureOptionsPopupClass();

        const int popupW = 318;
        const int popupH = 142;
        screenPoint = ClampPopupToWorkArea(screenPoint, popupW, popupH);
        optionsPopupKind_ = OptionsPopupKind::InstantReply;
        optionsPopup_ = CreateWindowExW(
            WS_EX_TOOLWINDOW,
            L"DirectXChessOptionsPopupClass",
            L"",
            WS_POPUP | WS_BORDER | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
            screenPoint.x,
            screenPoint.y,
            popupW,
            popupH,
            hwnd_,
            nullptr,
            instance_,
            this);
        if (!optionsPopup_)
            return;

        CreatePopupLabel(L"Instant Reply checks", 10, 8, 180, 18);
        static const wchar_t* conditionLabels[kInstantReplyConditionCount] = {
            L"Use secondary depth-8 recapture",
            L"Skip HT on depth-8 mate line",
            L"Skip HT on depth-8 promotion line",
            L"Block recapture while in check",
            L"Block recapture if it gives check"
        };
        for (int i = 0; i < kInstantReplyConditionCount; ++i)
        {
            instantReplyConditionChecks_[static_cast<size_t>(i)] = CreatePopupCheck(
                conditionLabels[i],
                ID_INSTANT_REPLY_CONDITION_CHECK_BASE + i,
                instantReplyConditions_[static_cast<size_t>(i)],
                12, 32 + i * 20, 288, 20);
        }

        ShowWindow(optionsPopup_, SW_SHOWNORMAL);
        SetWindowPos(optionsPopup_, HWND_TOP, screenPoint.x, screenPoint.y, popupW, popupH, SWP_SHOWWINDOW);
        if (instantReplyConditionChecks_[0])
            SetFocus(instantReplyConditionChecks_[0]);
    }

    void ShowGifExportOptionsPopup(POINT screenPoint)
    {
        CloseOptionsPopup();
        EnsureOptionsPopupClass();

        const int popupW = 286;
        const int popupH = 364;
        screenPoint = ClampPopupToWorkArea(screenPoint, popupW, popupH);
        optionsPopupKind_ = OptionsPopupKind::GifExport;
        optionsPopup_ = CreateWindowExW(
            WS_EX_TOOLWINDOW,
            L"DirectXChessOptionsPopupClass",
            L"",
            WS_POPUP | WS_BORDER | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
            screenPoint.x,
            screenPoint.y,
            popupW,
            popupH,
            hwnd_,
            nullptr,
            instance_,
            this);
        if (!optionsPopup_)
            return;

        CreatePopupLabel(L"GIF export settings", 10, 8, 180, 18);
        CreatePopupLabel(L"Lower width/height = smaller GIF", 12, 28, 220, 18);

        CreatePopupLabel(L"Width", 12, 54, 90, 20);
        gifExportSettingEdits_[kGifSettingWidth] = CreatePopupEdit(
            std::to_wstring(gifExportWidth_),
            ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifSettingWidth,
            116, 52, 64, 22);

        CreatePopupLabel(L"Height", 12, 80, 90, 20);
        gifExportSettingEdits_[kGifSettingHeight] = CreatePopupEdit(
            std::to_wstring(gifExportHeight_),
            ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifSettingHeight,
            116, 78, 64, 22);

        CreatePopupLabel(L"Move delay ms", 12, 106, 100, 20);
        gifExportSettingEdits_[kGifSettingMoveDelayMs] = CreatePopupEdit(
            std::to_wstring(gifExportMoveDelayMs_),
            ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifSettingMoveDelayMs,
            116, 104, 64, 22);

        CreatePopupLabel(L"Start pause ms", 12, 132, 100, 20);
        gifExportSettingEdits_[kGifSettingStartDelayMs] = CreatePopupEdit(
            std::to_wstring(gifExportStartDelayMs_),
            ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifSettingStartDelayMs,
            116, 130, 64, 22);

        CreatePopupLabel(L"Final pause ms", 12, 158, 100, 20);
        gifExportSettingEdits_[kGifSettingFinalDelayMs] = CreatePopupEdit(
            std::to_wstring(gifExportFinalDelayMs_),
            ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifSettingFinalDelayMs,
            116, 156, 64, 22);

        gifExportUseAssetPiecesCheck_ = CreatePopupCheck(
            L"Use assets/pieces icons",
            ID_GIF_EXPORT_USE_ASSET_PIECES_CHECK,
            gifExportUseAssetPieces_,
            12, 184, 220, 18);

        gifExportEvaluatePositionCheck_ = CreatePopupCheck(
            L"Evaluate position",
            ID_GIF_EXPORT_EVALUATE_POSITION_CHECK,
            gifExportEvaluatePosition_,
            12, 206, 220, 18);

        gifExportShowLinesCheck_ = CreatePopupCheck(
            L"Show saved lines / brilliant why",
            ID_GIF_EXPORT_SHOW_LINES_CHECK,
            gifExportShowLines_,
            12, 228, 240, 18);

        gifExportEmbedPgnCheck_ = CreatePopupCheck(
            L"Embed PGN metadata",
            ID_GIF_EXPORT_EMBED_PGN_CHECK,
            gifExportEmbedPgn_,
            12, 250, 220, 18);

        gifExportShowEloAccuracyCheck_ = CreatePopupCheck(
            L"Show Elo / accuracy",
            ID_GIF_EXPORT_SHOW_ELO_ACCURACY_CHECK,
            gifExportShowEloAccuracy_,
            12, 272, 220, 18);

        CreatePopupLabel(L"Brilliant pause x", 12, 298, 108, 20);
        gifExportSettingEdits_[kGifSettingBrilliantPauseMultiplier] = CreatePopupEdit(
            FormatPopupDouble(gifExportBrilliantPauseMultiplier_),
            ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifSettingBrilliantPauseMultiplier,
            126, 296, 54, 22);

        CreatePopupLabel(L"Blunder pause x", 12, 324, 108, 20);
        gifExportSettingEdits_[kGifSettingBlunderPauseMultiplier] = CreatePopupEdit(
            FormatPopupDouble(gifExportBlunderPauseMultiplier_),
            ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifSettingBlunderPauseMultiplier,
            126, 322, 54, 22);

        ShowWindow(optionsPopup_, SW_SHOWNORMAL);
        SetWindowPos(optionsPopup_, HWND_TOP, screenPoint.x, screenPoint.y, popupW, popupH, SWP_SHOWWINDOW);
        if (gifExportSettingEdits_[0])
            SetFocus(gifExportSettingEdits_[0]);
    }

    bool HandleOptionsPopupCommand(int id, int code)
    {
        if (id >= ID_HUMAN_TIME_MULTIPLIER_EDIT_BASE && id < ID_HUMAN_TIME_MULTIPLIER_EDIT_BASE + kHumanTimeBucketMultiplierCount)
        {
            const int index = id - ID_HUMAN_TIME_MULTIPLIER_EDIT_BASE;
            if (code == EN_CHANGE || code == EN_KILLFOCUS)
            {
                humanTimeBucketMultipliers_[static_cast<size_t>(index)] = ReadDoubleEditNoWrite(
                    humanTimeMultiplierEdits_[static_cast<size_t>(index)],
                    humanTimeBucketMultipliers_[static_cast<size_t>(index)],
                    0.0,
                    10.0);
                engineStatusText_ = L"Human Time multiplier min updated.";
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
            return true;
        }

        if (id >= ID_HUMAN_TIME_MULTIPLIER_MAX_EDIT_BASE && id < ID_HUMAN_TIME_MULTIPLIER_MAX_EDIT_BASE + kHumanTimeBucketMultiplierCount)
        {
            const int index = id - ID_HUMAN_TIME_MULTIPLIER_MAX_EDIT_BASE;
            if (code == EN_CHANGE || code == EN_KILLFOCUS)
            {
                double parsed = 0.0;
                humanTimeBucketMultiplierMaxes_[static_cast<size_t>(index)] = TryReadDoubleEditNoWrite(
                    humanTimeMultiplierMaxEdits_[static_cast<size_t>(index)],
                    parsed,
                    0.0,
                    10.0) ? parsed : 0.0;
                engineStatusText_ = L"Human Time multiplier max updated.";
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
            return true;
        }

        if (id >= ID_HUMAN_TIME_THRESHOLD_EDIT_BASE && id < ID_HUMAN_TIME_THRESHOLD_EDIT_BASE + kHumanTimeThresholdEditCount)
        {
            const int index = id - ID_HUMAN_TIME_THRESHOLD_EDIT_BASE;
            if (code == EN_CHANGE || code == EN_KILLFOCUS)
            {
                if (index == kHtThresholdOpeningHalfMoves)
                {
                    humanTimeOpeningHalfMoveLimit_ = ReadIntEditNoWrite(
                        humanTimeThresholdEdits_[kHtThresholdOpeningHalfMoves],
                        humanTimeOpeningHalfMoveLimit_,
                        0,
                        80);
                }
                else if (index == kHtThresholdPieceCount)
                {
                    humanTimePieceCountSkipThreshold_ = ReadIntEditNoWrite(
                        humanTimeThresholdEdits_[kHtThresholdPieceCount],
                        humanTimePieceCountSkipThreshold_,
                        0,
                        32);
                }
                else if (index == kHtThresholdOwnClockSeconds)
                {
                    humanTimeOwnClockSkipSeconds_ = ReadIntEditNoWrite(
                        humanTimeThresholdEdits_[kHtThresholdOwnClockSeconds],
                        humanTimeOwnClockSkipSeconds_,
                        0,
                        3600);
                }
                else if (index == kHtThresholdOpponentClockSeconds)
                {
                    humanTimeOpponentClockSkipSeconds_ = ReadIntEditNoWrite(
                        humanTimeThresholdEdits_[kHtThresholdOpponentClockSeconds],
                        humanTimeOpponentClockSkipSeconds_,
                        0,
                        3600);
                }
                engineStatusText_ = L"Human Time threshold updated.";
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
            return true;
        }

        if (id >= ID_HUMAN_TIME_SKIP_CHECK_BASE && id < ID_HUMAN_TIME_SKIP_CHECK_BASE + kHumanTimeSkipCheckCount)
        {
            const int index = id - ID_HUMAN_TIME_SKIP_CHECK_BASE;
            if (code == BN_CLICKED)
            {
                HWND check = humanTimeSkipChecksControls_[static_cast<size_t>(index)];
                humanTimeSkipChecks_[static_cast<size_t>(index)] = check && SendMessageW(check, BM_GETCHECK, 0, 0) == BST_CHECKED;
                engineStatusText_ = L"Human Time skip rule updated.";
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
            return true;
        }

        if (id >= ID_INSTANT_REPLY_CONDITION_CHECK_BASE && id < ID_INSTANT_REPLY_CONDITION_CHECK_BASE + kInstantReplyConditionCount)
        {
            const int index = id - ID_INSTANT_REPLY_CONDITION_CHECK_BASE;
            if (code == BN_CLICKED)
            {
                HWND check = instantReplyConditionChecks_[static_cast<size_t>(index)];
                instantReplyConditions_[static_cast<size_t>(index)] = check && SendMessageW(check, BM_GETCHECK, 0, 0) == BST_CHECKED;
                engineStatusText_ = L"Instant Reply condition updated.";
                ScheduleMaybeStartEngineMove();
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
            return true;
        }

        if (id >= ID_GIF_EXPORT_SETTING_EDIT_BASE && id < ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifExportSettingEditCount)
        {
            if (code == EN_CHANGE || code == EN_KILLFOCUS)
                CommitGifExportPopupState(true);
            return true;
        }

        if (id == ID_GIF_EXPORT_USE_ASSET_PIECES_CHECK ||
            id == ID_GIF_EXPORT_EVALUATE_POSITION_CHECK ||
            id == ID_GIF_EXPORT_SHOW_LINES_CHECK ||
            id == ID_GIF_EXPORT_EMBED_PGN_CHECK ||
            id == ID_GIF_EXPORT_SHOW_ELO_ACCURACY_CHECK)
        {
            if (code == BN_CLICKED)
                CommitGifExportPopupState(true);
            return true;
        }

        return false;
    }

    std::vector<std::pair<std::string, std::string>> UciConfigOptionsForSlot(int slot) const
    {
        std::vector<std::pair<std::string, std::string>> options;
        const EngineCandidate* candidate = SelectedEngineCandidateForSlot(slot);
        if (!candidate)
            return options;

        const auto& edits = slot == 2 ? secondaryCustomOptionEdits_ : primaryCustomOptionEdits_;
        const int count = std::min(static_cast<int>(candidate->customOptions.size()), kMaxCustomOptionInputs);
        wchar_t buffer[256]{};

        for (int i = 0; i < count; ++i)
        {
            const HWND edit = edits[static_cast<size_t>(i)];
            if (!edit)
                continue;

            buffer[0] = L'\0';
            GetWindowTextW(edit, buffer, static_cast<int>(_countof(buffer)));
            std::string value = TrimAscii(WideToUtf8(buffer));
            if (value.empty())
                value = candidate->customOptions[static_cast<size_t>(i)].defaultValue;

            options.push_back({ candidate->customOptions[static_cast<size_t>(i)].name, value });
        }

        return options;
    }

    void UpdateCustomOptionScrollbar(HWND scrollbar, int count, int offset)
    {
        if (!scrollbar)
            return;

        const bool needsScroll = count > kVisibleCustomOptionRows;
        ShowWindow(scrollbar, needsScroll ? SW_SHOW : SW_HIDE);
        EnableWindow(scrollbar, needsScroll ? TRUE : FALSE);

        SCROLLINFO si{};
        si.cbSize = sizeof(si);
        si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
        si.nMin = 0;
        si.nMax = std::max(0, count - 1);
        si.nPage = static_cast<UINT>(std::max(1, kVisibleCustomOptionRows));
        si.nPos = ClampInt(offset, 0, std::max(0, count - kVisibleCustomOptionRows));
        SetScrollInfo(scrollbar, SB_CTL, &si, TRUE);
    }

    void UpdateCustomOptionScrollbars()
    {
        primaryCustomScrollOffset_ = ClampInt(primaryCustomScrollOffset_, 0, std::max(0, primaryCustomOptionCount_ - kVisibleCustomOptionRows));
        secondaryCustomScrollOffset_ = ClampInt(secondaryCustomScrollOffset_, 0, std::max(0, secondaryCustomOptionCount_ - kVisibleCustomOptionRows));

        UpdateCustomOptionScrollbar(customPrimaryScroll_, primaryCustomOptionCount_, primaryCustomScrollOffset_);
        UpdateCustomOptionScrollbar(customSecondaryScroll_, secondaryCustomOptionCount_, secondaryCustomScrollOffset_);
    }

    bool WindowContainsScreenPoint(HWND window, POINT screenPoint) const
    {
        if (!window || !IsWindowVisible(window))
            return false;

        RECT rect{};
        if (!GetWindowRect(window, &rect))
            return false;

        return PtInRect(&rect, screenPoint) != FALSE;
    }

    int CustomOptionSlotFromScreenPoint(POINT screenPoint) const
    {
        if (WindowContainsScreenPoint(customPrimaryHeader_, screenPoint) ||
            WindowContainsScreenPoint(customPrimaryPanel_, screenPoint) ||
            WindowContainsScreenPoint(customPrimaryScroll_, screenPoint))
            return 1;

        if (WindowContainsScreenPoint(customSecondaryHeader_, screenPoint) ||
            WindowContainsScreenPoint(customSecondaryPanel_, screenPoint) ||
            WindowContainsScreenPoint(customSecondaryScroll_, screenPoint))
            return 2;

        for (int i = 0; i < kMaxCustomOptionInputs; ++i)
        {
            if (WindowContainsScreenPoint(primaryCustomOptionLabels_[static_cast<size_t>(i)], screenPoint) ||
                WindowContainsScreenPoint(primaryCustomOptionEdits_[static_cast<size_t>(i)], screenPoint))
                return 1;
            if (WindowContainsScreenPoint(secondaryCustomOptionLabels_[static_cast<size_t>(i)], screenPoint) ||
                WindowContainsScreenPoint(secondaryCustomOptionEdits_[static_cast<size_t>(i)], screenPoint))
                return 2;
        }

        return 0;
    }

    bool SetCustomOptionScrollOffset(int slot, int next)
    {
        int* offset = nullptr;
        int count = 0;
        if (slot == 1)
        {
            offset = &primaryCustomScrollOffset_;
            count = primaryCustomOptionCount_;
        }
        else if (slot == 2)
        {
            offset = &secondaryCustomScrollOffset_;
            count = secondaryCustomOptionCount_;
        }
        else
        {
            return false;
        }

        const int maxOffset = std::max(0, count - kVisibleCustomOptionRows);
        next = ClampInt(next, 0, maxOffset);
        if (!offset || *offset == next)
        {
            UpdateCustomOptionScrollbars();
            return true;
        }

        *offset = next;
        UpdateCustomOptionScrollbars();

        RECT rc{};
        GetClientRect(hwnd_, &rc);
        LayoutControls(static_cast<UINT>(std::max(1L, rc.right - rc.left)));
        InvalidateRect(hwnd_, nullptr, FALSE);
        return true;
    }

    bool ScrollCustomOptionSlotBy(int slot, int deltaRows)
    {
        if (slot == 1)
            return SetCustomOptionScrollOffset(1, primaryCustomScrollOffset_ + deltaRows);
        if (slot == 2)
            return SetCustomOptionScrollOffset(2, secondaryCustomScrollOffset_ + deltaRows);
        return false;
    }

    bool HandleCustomOptionMouseWheel(POINT screenPoint, int wheelDelta)
    {
        const int slot = CustomOptionSlotFromScreenPoint(screenPoint);
        if (slot == 0)
            return false;

        int steps = std::max(1, std::abs(wheelDelta) / WHEEL_DELTA);
        // Wheel up should reveal earlier options; wheel down should reveal later options.
        const int deltaRows = wheelDelta > 0 ? -steps : steps;
        ScrollCustomOptionSlotBy(slot, deltaRows);
        return true;
    }

    bool HandleCustomOptionScroll(HWND scrollbar, int request)
    {
        int slot = 0;
        int current = 0;
        int count = 0;

        if (scrollbar == customPrimaryScroll_)
        {
            slot = 1;
            current = primaryCustomScrollOffset_;
            count = primaryCustomOptionCount_;
        }
        else if (scrollbar == customSecondaryScroll_)
        {
            slot = 2;
            current = secondaryCustomScrollOffset_;
            count = secondaryCustomOptionCount_;
        }
        else
        {
            return false;
        }

        const int maxOffset = std::max(0, count - kVisibleCustomOptionRows);
        int next = current;

        switch (request)
        {
        case SB_LINEUP: next -= 1; break;
        case SB_LINEDOWN: next += 1; break;
        case SB_PAGEUP: next -= kVisibleCustomOptionRows; break;
        case SB_PAGEDOWN: next += kVisibleCustomOptionRows; break;
        case SB_THUMBPOSITION:
        case SB_THUMBTRACK:
        {
            SCROLLINFO si{};
            si.cbSize = sizeof(si);
            si.fMask = SIF_TRACKPOS | SIF_POS;
            if (GetScrollInfo(scrollbar, SB_CTL, &si))
                next = si.nTrackPos >= 0 ? si.nTrackPos : si.nPos;
            break;
        }
        case SB_TOP: next = 0; break;
        case SB_BOTTOM: next = maxOffset; break;
        default:
            return true;
        }

        SetCustomOptionScrollOffset(slot, next);
        return true;
    }

    void RefreshCustomOptionControls()
    {
        suppressControlChangeRestart_ = true;

        const auto refreshSide = [&](int slot)
            {
                const EngineCandidate* candidate = SelectedEngineCandidateForSlot(slot);
                const auto& labels = slot == 2 ? secondaryCustomOptionLabels_ : primaryCustomOptionLabels_;
                const auto& edits = slot == 2 ? secondaryCustomOptionEdits_ : primaryCustomOptionEdits_;
                int& countOut = slot == 2 ? secondaryCustomOptionCount_ : primaryCustomOptionCount_;
                int& offsetOut = slot == 2 ? secondaryCustomScrollOffset_ : primaryCustomScrollOffset_;
                countOut = candidate ? std::min(static_cast<int>(candidate->customOptions.size()), kMaxCustomOptionInputs) : 0;
                offsetOut = ClampInt(offsetOut, 0, std::max(0, countOut - kVisibleCustomOptionRows));

                for (int i = 0; i < kMaxCustomOptionInputs; ++i)
                {
                    const HWND label = labels[static_cast<size_t>(i)];
                    const HWND edit = edits[static_cast<size_t>(i)];
                    if (!label || !edit)
                        continue;

                    if (i < countOut)
                    {
                        const CustomUciOption& option = candidate->customOptions[static_cast<size_t>(i)];
                        const std::wstring labelText = CompactCustomOptionLabel(option);
                        SetWindowTextW(label, labelText.c_str());
                        FitCustomOptionLabelFontToCurrentRect(label);
                        const std::wstring valueText = Utf8ToWide(option.defaultValue);
                        SetWindowTextW(edit, valueText.c_str());
                    }
                    else
                    {
                        SetWindowTextW(label, L"");
                        FitCustomOptionLabelFontToCurrentRect(label);
                        SetWindowTextW(edit, L"");
                    }

                    ShowWindow(label, SW_HIDE);
                    ShowWindow(edit, SW_HIDE);
                }
            };

        refreshSide(1);
        refreshSide(2);
        UpdateCustomOptionScrollbars();

        const bool anyPrimary = primaryCustomOptionCount_ > 0;
        const bool anySecondary = secondaryCustomOptionCount_ > 0;
        ShowWindow(customPrimaryHeader_, anyPrimary ? SW_SHOW : SW_HIDE);
        ShowWindow(customPrimaryPanel_, anyPrimary ? SW_SHOW : SW_HIDE);
        ShowWindow(customSecondaryHeader_, anySecondary ? SW_SHOW : SW_HIDE);
        ShowWindow(customSecondaryPanel_, anySecondary ? SW_SHOW : SW_HIDE);
        ShowWindow(customOptionsDivider_, (anyPrimary || anySecondary) ? SW_SHOW : SW_HIDE);

        suppressControlChangeRestart_ = false;

        if (hwnd_)
        {
            RECT rc{};
            GetClientRect(hwnd_, &rc);
            LayoutControls(static_cast<UINT>(std::max(1L, rc.right - rc.left)));
        }
    }

    void ApplyCustomOptionEditChange(int slot)
    {
        ApplyUciConfigToEngineSlot(slot);
        if ((slot == 2 && UseSecondaryForAnalysisSelection()) || (slot == 1 && !UseSecondaryForAnalysisSelection()))
            ApplyUciConfigToAnalysisEngine();
        UpdateGameStatus();
    }

    void ApplyUciConfigToEngineSlot(int slot)
    {
        StockfishEngine* target = slot == 2 ? &secondaryEngine_ : &engine_;
        if (!target || !target->IsRunning())
            return;

        const auto options = UciConfigOptionsForSlot(slot);
        if (options.empty())
            return;

        target->ApplyUciOptions(options);
    }

    void ApplyUciConfigToAnalysisEngine()
    {
        if (!analysisEngine_.IsRunning())
            return;

        const int slot = UseSecondaryForAnalysisSelection() ? 2 : 1;
        const auto options = UciConfigOptionsForSlot(slot);
        if (options.empty())
            return;

        analysisEngine_.ApplyUciOptions(options);
    }

    void ApplyUciConfigsToRunningEngines()
    {
        StoreCurrentUciConfigFromEditor();
        ApplyUciConfigToEngineSlot(1);
        ApplyUciConfigToEngineSlot(2);
        ApplyUciConfigToAnalysisEngine();
    }

    void SaveUciConfigFiles(bool applyNow)
    {
        StoreCurrentUciConfigFromEditor();

        const bool primaryOk = WriteUtf8TextFile(UciConfigFilePath(true), primaryUciConfigText_);
        const bool secondaryOk = WriteUtf8TextFile(UciConfigFilePath(false), secondaryUciConfigText_);

        if (applyNow)
        {
            ApplyUciConfigToEngineSlot(1);
            ApplyUciConfigToEngineSlot(2);
            ApplyUciConfigToAnalysisEngine();
            RestartPositionAnalysisForCurrentMode();
            ScheduleMaybeStartEngineMove();
        }

        if (primaryOk && secondaryOk)
            engineStatusText_ = applyNow ? L"Saved and applied UCI config files." : L"Saved UCI config files.";
        else
            engineStatusText_ = L"Failed to save one or both UCI config files.";

        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void RestartEnginesAfterEngineProblemKeepingBoard(const std::wstring& message)
    {
        ++engineSearchToken_;
        ++positionAnalysisToken_;
        ++moveAnalysisToken_;
        ++pgnMoveAnalysisToken_;
        pgnFirstPassActive_ = false;
        pgnFirstPassDone_ = 0;
        pgnFirstPassTotal_ = 0;

        engineThinking_ = false;
        analysisThinking_ = false;

        // Keep the edited board exactly as-is. If Stockfish rejects a fantasy/illegal
        // FEN, just restart the selected engine process so the app can continue.
        if (detectedEngines_.empty())
            detectedEngines_ = FindStockfishExecutables();

        ApplyEngineEloRangesToEdits();

        const bool primaryOk = StartEngineSlot(1);
        const bool secondaryOk = StartEngineSlot(2);
        StartAnalysisEngine();

        engineStatusText_ = message;
        if (primaryOk && secondaryOk)
        {
            engineStatusText_ += L" Engines restarted. Board kept unchanged.";
        }
        else if (primaryOk)
        {
            engineStatusText_ += L" Primary engine restarted; secondary unavailable. Board kept unchanged.";
        }
        else
        {
            engineStatusText_ += L" Engine restart failed; board kept unchanged. Reselect an engine from the dropdown.";
        }

        UpdateControlEnabledState();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    EngineSettings ReadPrimaryEngineSettings()
    {
        EngineSettings settings;
        settings.maximumStrength = SendMessageW(maxStrengthCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED || !SelectedEngineSupportsElo(primaryEngineCombo_);
        settings.elo = ReadEloEditForEngine(eloEdit_, primaryEngineCombo_);
        settings.depth = ReadDepthEditForEngine(depthEdit_);
        settings.timeoutMs = ReadEngineTimeoutMs();
        settings.threads = ReadEngineThreads();
        FillClockSettings(settings);
        settings.retryLowerDepth = false;
        settings.eloOptionName = SelectedEngineEloOptionName(primaryEngineCombo_);
        settings.randomizeLines = IsRandomizeLinesEnabled();
        settings.randomizeLineCount = AnalysisLineCount();
        settings.humanMove = IsHumanMoveEnabled();
        settings.humanTime = IsHumanTimeEnabled();
        settings.instantReply = IsInstantReplyEnabled();
        settings.moveDelayMs = ReadMoveDelayMs();
        settings.humanElo = ReadHumanElo();
        settings.humanDepthOffset = ReadHumanDepthOffset();
        FillHumanTimingAndInstantSettings(settings);
        return settings;
    }

    EngineSettings ReadSecondaryEngineSettings()
    {
        EngineSettings settings;
        settings.maximumStrength = SendMessageW(secondaryMaxStrengthCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED || !SelectedEngineSupportsElo(secondaryEngineCombo_);
        settings.elo = ReadEloEditForEngine(secondaryEloEdit_, secondaryEngineCombo_);
        settings.depth = ReadDepthEditForEngine(secondaryDepthEdit_);
        settings.timeoutMs = ReadEngineTimeoutMs();
        settings.threads = ReadEngineThreads();
        FillClockSettings(settings);
        settings.retryLowerDepth = false;
        settings.eloOptionName = SelectedEngineEloOptionName(secondaryEngineCombo_);
        settings.moveDelayMs = ReadMoveDelayMs();
        settings.randomizeLines = IsRandomizeLinesEnabled();
        settings.randomizeLineCount = AnalysisLineCount();
        settings.instantReply = IsInstantReplyEnabled();
        FillHumanTimingAndInstantSettings(settings);
        return settings;
    }

    EngineSettings ReadEngineSettings()
    {
        return ReadPrimaryEngineSettings();
    }

    bool UseSecondaryForAnalysisSelection() const
    {
        return secondaryUseForAnalysisCheck_ &&
            SendMessageW(secondaryUseForAnalysisCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
    }

    bool UseSecondaryForAnalysis() const
    {
        return UseSecondaryForAnalysisSelection();
    }

    StockfishEngine* AnalysisEngine()
    {
        return &analysisEngine_;
    }

    bool AnalysisEngineReady() const
    {
        return analysisEngineReady_ && analysisEngine_.IsRunning();
    }

    EngineSettings ReadAnalysisEngineSettings()
    {
        EngineSettings settings = UseSecondaryForAnalysisSelection() ? ReadSecondaryEngineSettings() : ReadPrimaryEngineSettings();
        return ApplyFixedDepthAnalysisSettings(settings);
    }

    std::wstring SelectedAnalysisEnginePath() const
    {
        return SelectedEnginePath(UseSecondaryForAnalysisSelection() ? secondaryEngineCombo_ : primaryEngineCombo_);
    }

    bool StartAnalysisEngine()
    {
        analysisEngine_.EmergencyKillForExit();
        analysisEngineReady_ = false;
        analysisStockfishPath_ = SelectedAnalysisEnginePath();
        if (analysisStockfishPath_.empty())
            return false;

        analysisEngineReady_ = analysisEngine_.Start(analysisStockfishPath_);
        if (analysisEngineReady_)
            ApplyUciConfigToAnalysisEngine();
        return analysisEngineReady_;
    }

    void StopActiveAnalysisSearches()
    {
        analysisEngine_.RequestStopSearch();
    }

    void CancelAllAnalysisTokens()
    {
        ++positionAnalysisToken_;
        ++moveAnalysisToken_;
        ++pgnMoveAnalysisToken_;
        ++variationAnalysisToken_;
        StopActiveAnalysisSearches();
    }

    void InterruptMoveReviewAnalysisForViewChange(const char* reason)
    {
        // Full-game deep analysis is move-history owned, not current-view owned.
        // Browsing to another move or entering what-if/gray-board mode should not
        // cancel it; it should keep walking the whole game in the background.
        // Focused/single-position analysis is current-view owned, so that path is
        // still interrupted and checkpointed when the viewed move changes.
        if (IsFullContinuousAnalysisEnabled())
        {
            if (pgnMoveAnalysisActive_ && pgnMoveAnalysisActiveFullContinuous_ && reason && *reason)
            {
                std::string message = "!! full-game PGN analysis preserved across view change: ";
                message += reason;
                AddDebugLogLine(message);
            }
            return;
        }

        if (!pgnMoveAnalysisActive_ && analysisJobCount_.load(std::memory_order_relaxed) <= 0)
            return;

        ++pgnMoveAnalysisToken_;
        ++positionAnalysisToken_;
        ++moveAnalysisToken_;
        ++variationAnalysisToken_;
        StopActiveAnalysisSearches();

        pgnMoveAnalysisRestartPending_ = false;
        if (reason && *reason)
        {
            std::string message = "!! focused PGN move analysis interrupted for view change; partial progress will be saved when the worker reports: ";
            message += reason;
            AddDebugLogLine(message);
        }
    }

    void RequestAnalysisEngineRestartDeferred(const std::wstring& reason)
    {
        CancelAllAnalysisTokens();
        analysisEngine_.EmergencyKillForExit();
        analysisEngineReady_ = false;
        analysisThinking_ = false;
        pgnMoveAnalysisActive_ = false;
        pgnMoveAnalysisRestartPending_ = false;
        pgnFirstPassActive_ = false;
        pgnFirstPassDone_ = 0;
        pgnFirstPassTotal_ = 0;
        fixedDepthLastPositionAnalysisKey_.clear();
        analysisEngineRestartPending_ = true;
        analysisRestartPending_ = false;

        engineStatusText_ = L"Analysis engine switch queued";
        if (!reason.empty())
        {
            engineStatusText_ += L": ";
            engineStatusText_ += reason;
        }

        TryApplyPendingAnalysisEngineRestart();
    }

    void TryApplyPendingAnalysisEngineRestart()
    {
        if (!analysisEngineRestartPending_ || closing_.load())
            return;

        analysisEngineRestartPending_ = false;
        const bool ready = StartAnalysisEngine();
        analysisEngine_.ClearStopSearchRequest();

        engineStatusText_ = ready
            ? L"Analysis engine switched safely."
            : L"Analysis engine switch failed; selected engine unavailable.";

        RestartPositionAnalysisForCurrentMode();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void RequestAnalysisRestartDeferred(const std::wstring& reason, bool clearProgressUi = false)
    {
        CancelAllAnalysisTokens();
        fixedDepthLastPositionAnalysisKey_.clear();
        analysisThinking_ = false;
        pgnMoveAnalysisActive_ = false;
        pgnMoveAnalysisRestartPending_ = false;
        if (clearProgressUi)
        {
            pgnFirstPassActive_ = false;
            pgnFirstPassDone_ = 0;
            pgnFirstPassTotal_ = 0;
        }

        analysisRestartPending_ = true;
        analysisRestartReason_ = reason;

        engineStatusText_ = L"Analysis restart queued";
        if (!reason.empty())
        {
            engineStatusText_ += L": ";
            engineStatusText_ += reason;
        }

        QueueAnalysisRestartApply();
    }

    void QueueAnalysisRestartApply()
    {
        if (closing_.load() || !hwnd_)
            return;
        if (analysisRestartMessageQueued_)
            return;
        analysisRestartMessageQueued_ = true;
        PostMessageW(hwnd_, WM_DEFER_ANALYSIS_RESTART, 0, 0);
    }

    void TryApplyPendingAnalysisRestart()
    {
        if (!analysisRestartPending_ || closing_.load())
            return;
        if (analysisRestartApplying_)
            return;
        if (analysisEngineRestartPending_)
            return;
        if (analysisJobCount_.load(std::memory_order_relaxed) > 0 || pgnMoveAnalysisActive_)
            return;

        analysisRestartApplying_ = true;
        analysisRestartPending_ = false;
        analysisEngine_.ClearStopSearchRequest();

        const std::wstring reason = analysisRestartReason_;
        analysisRestartReason_.clear();
        if (!reason.empty())
            AddDebugLogLine("!! applying queued analysis restart: " + WideToUtf8(reason));

        RestartPositionAnalysisForCurrentMode();
        analysisRestartApplying_ = false;
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    int ComboSelectedIndex(HWND combo) const
    {
        if (!combo)
            return 0;
        LRESULT selected = SendMessageW(combo, CB_GETCURSEL, 0, 0);
        if (selected == CB_ERR)
            return 0;
        return ClampInt(static_cast<int>(selected), 0, std::max(0, static_cast<int>(detectedEngines_.size()) - 1));
    }

    int EngineIndexForPath(const std::wstring& path) const
    {
        if (path.empty())
            return -1;

        for (int i = 0; i < static_cast<int>(detectedEngines_.size()); ++i)
        {
            if (SamePathNoCase(detectedEngines_[static_cast<size_t>(i)].path, path))
                return i;
        }

        return -1;
    }

    int FirstReadyEngineIndex() const
    {
        for (int i = 0; i < static_cast<int>(detectedEngines_.size()); ++i)
        {
            if (detectedEngines_[static_cast<size_t>(i)].startupReady)
                return i;
        }
        return -1;
    }

    int ReadyEngineCount() const
    {
        int count = 0;
        for (const EngineCandidate& engine : detectedEngines_)
            if (engine.startupReady)
                ++count;
        return count;
    }

    bool HaveReadyEngines() const
    {
        return ReadyEngineCount() > 0;
    }

    const EngineCandidate* SelectedEngineCandidateIncludingLoading(HWND combo) const
    {
        if (detectedEngines_.empty())
            return nullptr;

        const int index = ComboSelectedIndex(combo);
        if (index < 0 || index >= static_cast<int>(detectedEngines_.size()))
            return nullptr;

        return &detectedEngines_[static_cast<size_t>(index)];
    }

    std::wstring SelectedEnginePathIncludingLoading(HWND combo) const
    {
        const EngineCandidate* candidate = SelectedEngineCandidateIncludingLoading(combo);
        return candidate ? candidate->path : std::wstring{};
    }

    bool SelectedEngineIsStartupLoading(HWND combo) const
    {
        const EngineCandidate* candidate = SelectedEngineCandidateIncludingLoading(combo);
        return candidate && !candidate->startupReady;
    }

    std::wstring SelectedEnginePath(HWND combo) const
    {
        const EngineCandidate* candidate = SelectedEngineCandidate(combo);
        return candidate ? candidate->path : std::wstring{};
    }

    std::wstring SelectedEngineDisplayName(int slot) const
    {
        HWND combo = slot == 2 ? secondaryEngineCombo_ : primaryEngineCombo_;
        const EngineCandidate* candidate = SelectedEngineCandidateIncludingLoading(combo);
        if (!candidate)
            return L"none";
        return candidate->displayName;
    }

    const EngineCandidate* SelectedEngineCandidate(HWND combo) const
    {
        const EngineCandidate* candidate = SelectedEngineCandidateIncludingLoading(combo);
        if (!candidate || !candidate->startupReady)
            return nullptr;
        return candidate;
    }

    bool SelectedEngineSupportsElo(HWND combo) const
    {
        const EngineCandidate* candidate = SelectedEngineCandidate(combo);
        return candidate && candidate->hasEloRange && candidate->eloMin <= candidate->eloMax;
    }

    int SelectedEngineMaxElo(HWND combo) const
    {
        const EngineCandidate* candidate = SelectedEngineCandidate(combo);
        return SelectedEngineSupportsElo(combo) ? candidate->eloMax : 0;
    }

    std::string SelectedEngineEloOptionName(HWND combo) const
    {
        const EngineCandidate* candidate = SelectedEngineCandidate(combo);
        if (!candidate || candidate->eloOptionName.empty())
            return "UCI_Elo";
        return candidate->eloOptionName;
    }

    void SetEloEditToSelectedEngineMax(HWND edit, HWND combo)
    {
        if (!edit)
            return;

        const EngineCandidate* candidate = SelectedEngineCandidate(combo);
        if (candidate && candidate->hasEloRange && candidate->eloMin <= candidate->eloMax)
        {
            const int maxElo = candidate->eloMax;
            std::wstring text = std::to_wstring(maxElo);
            SetWindowTextW(edit, text.c_str());
        }
        else
        {
            SetWindowTextW(edit, L"");
        }
    }

    int ReadEloEditForEngine(HWND edit, HWND combo) const
    {
        const EngineCandidate* candidate = SelectedEngineCandidate(combo);
        if (!candidate || !candidate->hasEloRange || candidate->eloMin > candidate->eloMax)
            return 0;

        return ReadIntEditNoWrite(edit, candidate->eloMax, candidate->eloMin, candidate->eloMax);
    }

    bool EnforceMaxStrengthForEnginesWithoutElo(bool updateStatus)
    {
        bool changed = false;

        if (maxStrengthCheck_ && !SelectedEngineSupportsElo(primaryEngineCombo_))
        {
            if (SendMessageW(maxStrengthCheck_, BM_GETCHECK, 0, 0) != BST_CHECKED)
                changed = true;
            SendMessageW(maxStrengthCheck_, BM_SETCHECK, BST_CHECKED, 0);
            SetEloEditToSelectedEngineMax(eloEdit_, primaryEngineCombo_);
        }

        if (secondaryMaxStrengthCheck_ && !SelectedEngineSupportsElo(secondaryEngineCombo_))
        {
            if (SendMessageW(secondaryMaxStrengthCheck_, BM_GETCHECK, 0, 0) != BST_CHECKED)
                changed = true;
            SendMessageW(secondaryMaxStrengthCheck_, BM_SETCHECK, BST_CHECKED, 0);
            SetEloEditToSelectedEngineMax(secondaryEloEdit_, secondaryEngineCombo_);
        }

        if (changed && updateStatus)
            engineStatusText_ = L"Selected engine does not expose UCI_Elo/Elo strength control; Maximum strength is required.";

        return changed;
    }

    int ReadDepthEditForEngine(HWND edit) const
    {
        // No artificial lower/upper depth clamp. If the box is empty, keep 14.
        // Before sending UCI "go depth", we only normalize <=0 to 1 so engines
        // are not sent an invalid non-positive depth.
        return ReadIntEditNoWrite(edit, 14, 1, 0);
    }

    void AdjustDepthEdit(HWND edit, int delta)
    {
        if (!edit)
            return;

        int value = ReadDepthEditForEngine(edit);
        value = std::max(1, value + delta);

        std::wstring text = std::to_wstring(value);
        SetWindowTextW(edit, text.c_str());

        engineStatusText_ = L"Move count/depth adjusted to ";
        engineStatusText_ += text;

        RequestAnalysisRestartDeferred(L"move count/depth changed", false);
        ScheduleMaybeStartEngineMove();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    int ReadEngineTimeoutMs() const
    {
        const int seconds = ReadIntEditNoWrite(engineTimeoutEdit_, 0, 0, 3600);
        return seconds <= 0 ? 0 : seconds * 1000;
    }

    int ReadEngineThreads() const
    {
        return ReadIntEditNoWrite(engineThreadsEdit_, 4, 1, 512);
    }

    int ReadMoveDelayMs() const
    {
        if (!moveDelayEdit_)
            return 0;

        wchar_t buffer[64]{};
        GetWindowTextW(moveDelayEdit_, buffer, 64);
        wchar_t* end = nullptr;
        const double seconds = wcstod(buffer, &end);
        if (end == buffer || seconds < 0.5)
            return 0;

        const double clampedSeconds = std::min(120.0, std::max(0.5, seconds));
        return static_cast<int>(clampedSeconds * 1000.0);
    }

    bool IsHumanMoveEnabled() const
    {
        return humanMoveCheck_ && SendMessageW(humanMoveCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
    }

    bool IsHumanTimeEnabled() const
    {
        return humanTimeCheck_ && SendMessageW(humanTimeCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
    }

    bool IsInstantReplyEnabled() const
    {
        return instantReplyCheck_ && SendMessageW(instantReplyCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
    }

    void FillHumanTimingAndInstantSettings(EngineSettings& settings) const
    {
        settings.humanTimeBucketMultipliers = humanTimeBucketMultipliers_;
        settings.humanTimeBucketMultiplierMaxes = humanTimeBucketMultiplierMaxes_;
        settings.humanTimeSkipChecks = humanTimeSkipChecks_;
        settings.humanTimeOpeningHalfMoveLimit = humanTimeOpeningHalfMoveLimit_;
        settings.humanTimePieceCountSkipThreshold = humanTimePieceCountSkipThreshold_;
        settings.humanTimeOwnClockSkipMs = std::max(0, humanTimeOwnClockSkipSeconds_) * 1000;
        settings.humanTimeOpponentClockSkipMs = std::max(0, humanTimeOpponentClockSkipSeconds_) * 1000;
        settings.instantReplyConditions = instantReplyConditions_;
    }

    bool IsRandomizeLinesEnabled() const
    {
        return randomizeLinesCheck_ && SendMessageW(randomizeLinesCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
    }

    int ReadHumanElo() const
    {
        return ReadIntEditNoWrite(humanEloEdit_, 2400, 600, 3600);
    }

    int ReadHumanDepthOffset() const
    {
        return ReadIntEditNoWrite(humanDepthOffsetEdit_, 0, -12, 12);
    }

    void AdjustHumanDepthOffset(int delta)
    {
        int value = ReadHumanDepthOffset();
        value = ClampInt(value + delta, -12, 12);

        std::wstring text = std::to_wstring(value);
        SetWindowTextW(humanDepthOffsetEdit_, text.c_str());

        engineStatusText_ = L"Human move depth offset adjusted to ";
        if (value > 0)
            engineStatusText_ += L"+";
        engineStatusText_ += text;
        engineStatusText_ += L" ply.";

        ScheduleMaybeStartEngineMove();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void AdjustEngineThreads(int delta)
    {
        int value = ReadEngineThreads();
        value = ClampInt(value + delta, 1, 512);

        std::wstring text = std::to_wstring(value);
        SetWindowTextW(engineThreadsEdit_, text.c_str());

        engineStatusText_ = L"Threads adjusted to ";
        engineStatusText_ += text;

        RequestAnalysisRestartDeferred(L"engine thread count changed", false);
        ScheduleMaybeStartEngineMove();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    int ClockInputSecondsNoWrite() const
    {
        return ReadIntEditNoWrite(clockEdit_, 0, 0, 86400);
    }

    int ClockInputMsNoWrite() const
    {
        return ClockInputSecondsNoWrite() * 1000;
    }

    bool IsClockEnabled() const
    {
        return ClockInputSecondsNoWrite() > 0;
    }

    int ClockRemainingMsFor(PieceColor color) const
    {
        if (!IsClockEnabled())
            return 0;
        if (color == PieceColor::Black)
            return std::max(0, blackClockMs_);
        return std::max(0, whiteClockMs_);
    }

    bool IsGameClockExpired() const
    {
        return IsClockEnabled() &&
            ((whiteClockMs_ <= 0 && currentTurn_ == PieceColor::White) ||
                (blackClockMs_ <= 0 && currentTurn_ == PieceColor::Black));
    }

    void ResetGameClockFromInput(bool clearStatus)
    {
        const int initialMs = ClockInputMsNoWrite();
        whiteClockMs_ = initialMs;
        blackClockMs_ = initialMs;
        gameClockStarted_ = false;
        gameClockLastTick_ = 0;
        gameClockExpired_ = false;

        if (initialMs <= 0)
        {
            if (clearStatus)
                engineStatusText_ = L"Clock off.";
            return;
        }

        if (clearStatus)
        {
            engineStatusText_ = L"Clock reset to ";
            engineStatusText_ += std::to_wstring(initialMs / 1000);
            engineStatusText_ += L" seconds.";
        }
    }

    void StartGameClockIfNeeded()
    {
        if (!IsClockEnabled() || gameClockStarted_ || gameOver_)
            return;

        if (whiteClockMs_ <= 0 || blackClockMs_ <= 0)
            ResetGameClockFromInput(false);

        gameClockStarted_ = true;
        gameClockLastTick_ = GetTickCount();
    }

    void ApplyRemoteClockSyncFromJson(const std::string& body, bool resetAndStartIfMissing)
    {
        if (!IsClockEnabled())
            return;

        const unsigned long long missing = ~0ULL;
        const unsigned long long whiteRaw = JsonUnsignedLongLongValue(body, "whiteTimeMs", missing);
        const unsigned long long blackRaw = JsonUnsignedLongLongValue(body, "blackTimeMs", missing);

        const bool hasWhite = whiteRaw != missing;
        const bool hasBlack = blackRaw != missing;
        if (hasWhite && hasBlack)
        {
            constexpr unsigned long long kMaxClockMs = 86400ULL * 1000ULL;
            whiteClockMs_ = static_cast<int>(std::min(whiteRaw, kMaxClockMs));
            blackClockMs_ = static_cast<int>(std::min(blackRaw, kMaxClockMs));
            gameClockStarted_ = true;
            gameClockLastTick_ = GetTickCount();
            gameClockExpired_ = false;
            return;
        }

        if (resetAndStartIfMissing)
        {
            ResetGameClockFromInput(false);
            if (ClockInputMsNoWrite() > 0)
            {
                gameClockStarted_ = true;
                gameClockLastTick_ = GetTickCount();
                gameClockExpired_ = false;
            }
        }
    }

    void UpdateGameClockFromTick()
    {
        if (!IsClockEnabled())
        {
            if (whiteClockMs_ != 0 || blackClockMs_ != 0 || gameClockStarted_)
                ResetGameClockFromInput(false);
            return;
        }

        if (!gameClockStarted_ || gameOver_ || gameClockExpired_)
            return;

        const DWORD now = GetTickCount();
        if (gameClockLastTick_ == 0)
        {
            gameClockLastTick_ = now;
            return;
        }

        const DWORD elapsed = now - gameClockLastTick_;
        gameClockLastTick_ = now;
        if (elapsed == 0)
            return;

        int* activeClock = currentTurn_ == PieceColor::Black ? &blackClockMs_ : &whiteClockMs_;
        *activeClock = std::max(0, *activeClock - static_cast<int>(elapsed));

        if (*activeClock == 0)
        {
            gameClockExpired_ = true;
            ++engineSearchToken_;
            engineThinking_ = false;
            engineStatusText_ = currentTurn_ == PieceColor::White
                ? L"White ran out of time."
                : L"Black ran out of time.";
        }
    }

    void FillClockSettings(EngineSettings& settings)
    {
        UpdateGameClockFromTick();

        const int initialMs = ClockInputMsNoWrite();
        settings.clockEnabled = initialMs > 0;
        if (!settings.clockEnabled)
        {
            settings.whiteTimeMs = 0;
            settings.blackTimeMs = 0;
            return;
        }

        if (whiteClockMs_ <= 0 && blackClockMs_ <= 0)
        {
            whiteClockMs_ = initialMs;
            blackClockMs_ = initialMs;
        }

        settings.whiteTimeMs = std::max(1, whiteClockMs_);
        settings.blackTimeMs = std::max(1, blackClockMs_);
    }

    std::wstring ClockDisplayText() const
    {
        if (!IsClockEnabled())
            return L"";

        const int initialMs = ClockInputMsNoWrite();
        const int remainingMs = gameClockStarted_
            ? ClockRemainingMsFor(currentTurn_)
            : initialMs;

        wchar_t buffer[64]{};
        swprintf_s(buffer, L"Time: %.2f", static_cast<double>(std::max(0, remainingMs)) / 1000.0);
        return buffer;
    }

    bool DrawsEnabled() const
    {
        return drawsCheck_ &&
            SendMessageW(drawsCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
    }

    void ApplyEngineEloRangesToEdits()
    {
        SetEloEditToSelectedEngineMax(eloEdit_, primaryEngineCombo_);
        SetEloEditToSelectedEngineMax(secondaryEloEdit_, secondaryEngineCombo_);
        EnforceMaxStrengthForEnginesWithoutElo(false);
        RefreshCustomOptionControls();
    }

    void PopulateEngineCombosSelectingPaths(const std::wstring& primaryPath, const std::wstring& secondaryPath)
    {
        if (!primaryEngineCombo_ || !secondaryEngineCombo_)
            return;

        SendMessageW(primaryEngineCombo_, CB_RESETCONTENT, 0, 0);
        SendMessageW(secondaryEngineCombo_, CB_RESETCONTENT, 0, 0);

        for (const EngineCandidate& engine : detectedEngines_)
        {
            SendMessageW(primaryEngineCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(engine.displayName.c_str()));
            SendMessageW(secondaryEngineCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(engine.displayName.c_str()));
        }

        if (!detectedEngines_.empty())
        {
            int primaryIndex = EngineIndexForPath(primaryPath);
            if (primaryIndex < 0)
                primaryIndex = FirstReadyEngineIndex();
            if (primaryIndex < 0)
                primaryIndex = 0;

            int secondaryIndex = EngineIndexForPath(secondaryPath);
            if (secondaryIndex < 0)
                secondaryIndex = primaryIndex;

            SendMessageW(primaryEngineCombo_, CB_SETCURSEL, primaryIndex, 0);
            SendMessageW(secondaryEngineCombo_, CB_SETCURSEL, secondaryIndex, 0);
            ApplyEngineEloRangesToEdits();
            RefreshCustomOptionControls();
        }
    }

    void PopulateEngineCombos()
    {
        if (detectedEngines_.empty())
        {
            PopulateEngineCombosNoEnginePlaceholder();
            return;
        }

        int primaryIndex = FirstReadyEngineIndex();
        if (primaryIndex < 0)
            primaryIndex = 0;

        int secondaryIndex = primaryIndex;
        for (int i = 0; i < static_cast<int>(detectedEngines_.size()); ++i)
        {
            if (i != primaryIndex && detectedEngines_[static_cast<size_t>(i)].startupReady)
            {
                secondaryIndex = i;
                break;
            }
        }

        PopulateEngineCombosSelectingPaths(
            detectedEngines_[static_cast<size_t>(primaryIndex)].path,
            detectedEngines_[static_cast<size_t>(secondaryIndex)].path);
    }

    void PopulateEngineCombosLoadingPlaceholdersForPaths(const std::vector<std::wstring>& paths)
    {
        detectedEngines_.clear();
        detectedEngines_.reserve(paths.size());

        for (const std::wstring& path : paths)
        {
            EngineCandidate loading{};
            loading.path = path;
            loading.displayName = L"(loading...)";
            loading.startupReady = false;
            detectedEngines_.push_back(std::move(loading));
        }

        const std::wstring firstPath = paths.empty() ? std::wstring{} : paths.front();
        PopulateEngineCombosSelectingPaths(firstPath, firstPath);
    }

    void PopulateEngineCombosLoadingPlaceholder()
    {
        if (!primaryEngineCombo_ || !secondaryEngineCombo_)
            return;

        SendMessageW(primaryEngineCombo_, CB_RESETCONTENT, 0, 0);
        SendMessageW(secondaryEngineCombo_, CB_RESETCONTENT, 0, 0);
        SendMessageW(primaryEngineCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"(loading...)"));
        SendMessageW(secondaryEngineCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"(loading...)"));
        SendMessageW(primaryEngineCombo_, CB_SETCURSEL, 0, 0);
        SendMessageW(secondaryEngineCombo_, CB_SETCURSEL, 0, 0);
    }

    void PopulateEngineCombosNoEnginePlaceholder()
    {
        if (!primaryEngineCombo_ || !secondaryEngineCombo_)
            return;

        SendMessageW(primaryEngineCombo_, CB_RESETCONTENT, 0, 0);
        SendMessageW(secondaryEngineCombo_, CB_RESETCONTENT, 0, 0);
        SendMessageW(primaryEngineCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"(none)"));
        SendMessageW(secondaryEngineCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"(none)"));
        SendMessageW(primaryEngineCombo_, CB_SETCURSEL, 0, 0);
        SendMessageW(secondaryEngineCombo_, CB_SETCURSEL, 0, 0);
    }

    void ReplaceEngineComboString(HWND combo, int index, const std::wstring& text)
    {
        if (!combo || index < 0)
            return;

        const int selected = static_cast<int>(SendMessageW(combo, CB_GETCURSEL, 0, 0));
        const int count = static_cast<int>(SendMessageW(combo, CB_GETCOUNT, 0, 0));
        if (index >= count)
            return;

        SendMessageW(combo, CB_DELETESTRING, index, 0);
        SendMessageW(combo, CB_INSERTSTRING, index, reinterpret_cast<LPARAM>(text.c_str()));

        const int newCount = static_cast<int>(SendMessageW(combo, CB_GETCOUNT, 0, 0));
        if (newCount > 0)
        {
            const int nextSelected = selected == CB_ERR ? 0 : ClampInt(selected, 0, newCount - 1);
            SendMessageW(combo, CB_SETCURSEL, nextSelected, 0);
        }
    }

    void RemoveUnreadyStartupEngineRows()
    {
        const std::wstring primarySelection = SelectedEnginePathIncludingLoading(primaryEngineCombo_);
        const std::wstring secondarySelection = SelectedEnginePathIncludingLoading(secondaryEngineCombo_);

        detectedEngines_.erase(
            std::remove_if(detectedEngines_.begin(), detectedEngines_.end(), [](const EngineCandidate& engine) {
                return !engine.startupReady;
                }),
            detectedEngines_.end());

        if (!startupPendingPrimarySelectionPath_.empty() && EngineIndexForPath(startupPendingPrimarySelectionPath_) < 0)
            startupPendingPrimarySelectionPath_.clear();
        if (!startupPendingSecondarySelectionPath_.empty() && EngineIndexForPath(startupPendingSecondarySelectionPath_) < 0)
            startupPendingSecondarySelectionPath_.clear();

        if (!detectedEngines_.empty())
            PopulateEngineCombosSelectingPaths(primarySelection, secondarySelection);
    }

    bool EngineCandidateAlreadyLoaded(const std::wstring& path) const
    {
        for (const EngineCandidate& existing : detectedEngines_)
        {
            if (existing.startupReady && SamePathNoCase(existing.path, path))
                return true;
        }
        return false;
    }

    void StartStartupEngineSlotAsync(int slot, const std::wstring& path, unsigned int token)
    {
        std::thread([this, slot, path, token]() {
            StockfishEngine* target = nullptr;
            if (slot == 1)
                target = &engine_;
            else if (slot == 2)
                target = &secondaryEngine_;
            else
                target = &analysisEngine_;

            bool ok = false;
            if (target && !closing_.load())
            {
                // Startup load uses no UCI startup timeout. Manual switching still
                // uses the normal hard-restart path and normal load timeout.
                ok = target->Start(path, 0);
            }

            if (!closing_.load() && hwnd_)
            {
                StartupEngineSlotResult* result = new StartupEngineSlotResult{};
                result->slot = slot;
                result->ok = ok;
                result->path = path;
                PostMessageW(hwnd_, WM_STARTUP_SLOT_READY, static_cast<WPARAM>(token), reinterpret_cast<LPARAM>(result));
            }
            }).detach();
    }

    void StartStartupDefaultEnginesAsync(const std::wstring& path)
    {
        if (startupDefaultEnginesStarted_ || path.empty())
            return;

        startupDefaultEnginesStarted_ = true;
        engineReady_ = false;
        secondaryEngineReady_ = false;
        analysisEngineReady_ = false;
        engineStatusText_ = L"First engine ready; starting primary, secondary, and analysis engines...";

        const unsigned int token = startupEngineSlotToken_.fetch_add(1, std::memory_order_acq_rel) + 1;
        StartStartupEngineSlotAsync(1, path, token);
        StartStartupEngineSlotAsync(2, path, token);
        StartStartupEngineSlotAsync(3, path, token);
        UpdateControlEnabledState();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void OnStartupEngineCandidateReady(const EngineCandidate& candidate)
    {
        if (candidate.path.empty())
            return;

        const bool hadReadyEngine = HaveReadyEngines();
        int index = EngineIndexForPath(candidate.path);
        if (index >= 0 && detectedEngines_[static_cast<size_t>(index)].startupReady)
            return;

        EngineCandidate readyCandidate = candidate;
        readyCandidate.startupReady = true;

        if (index < 0)
        {
            detectedEngines_.push_back(readyCandidate);
            index = static_cast<int>(detectedEngines_.size()) - 1;
            SendMessageW(primaryEngineCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(readyCandidate.displayName.c_str()));
            SendMessageW(secondaryEngineCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(readyCandidate.displayName.c_str()));
        }
        else
        {
            detectedEngines_[static_cast<size_t>(index)] = readyCandidate;
            ReplaceEngineComboString(primaryEngineCombo_, index, readyCandidate.displayName);
            ReplaceEngineComboString(secondaryEngineCombo_, index, readyCandidate.displayName);
        }

        bool completedRequestedLoadingSelection = false;
        if (!startupPendingPrimarySelectionPath_.empty() && SamePathNoCase(startupPendingPrimarySelectionPath_, readyCandidate.path))
        {
            SendMessageW(primaryEngineCombo_, CB_SETCURSEL, index, 0);
            startupPendingPrimarySelectionPath_.clear();
            completedRequestedLoadingSelection = true;
        }
        if (!startupPendingSecondarySelectionPath_.empty() && SamePathNoCase(startupPendingSecondarySelectionPath_, readyCandidate.path))
        {
            SendMessageW(secondaryEngineCombo_, CB_SETCURSEL, index, 0);
            startupPendingSecondarySelectionPath_.clear();
            completedRequestedLoadingSelection = true;
        }

        if (!hadReadyEngine)
        {
            // Unless the user explicitly clicked a still-loading row, the first
            // engine to finish the full uci + isready handshake becomes the
            // default for both selectors.
            if (startupPendingPrimarySelectionPath_.empty())
                SendMessageW(primaryEngineCombo_, CB_SETCURSEL, index, 0);
            if (startupPendingSecondarySelectionPath_.empty())
                SendMessageW(secondaryEngineCombo_, CB_SETCURSEL, index, 0);

            startupLoadingSelectionRequested_ = false;
            ApplyEngineEloRangesToEdits();
            RefreshCustomOptionControls();
            StartStartupDefaultEnginesAsync(readyCandidate.path);
        }
        else if (completedRequestedLoadingSelection &&
            !SelectedEngineIsStartupLoading(primaryEngineCombo_) &&
            !SelectedEngineIsStartupLoading(secondaryEngineCombo_))
        {
            ApplyEngineEloRangesToEdits();
            RefreshCustomOptionControls();
            RestartSelectedEngines(false);
            if (history_.empty())
                RefreshPgnPlayerNamesForNewGame();
            return;
        }

        engineStatusText_ = L"Engine ready: ";
        engineStatusText_ += readyCandidate.displayName;
        if (engineStartupLoading_)
            engineStatusText_ += L" | still ready-checking other engines...";
        UpdateControlEnabledState();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void OnStartupEngineDiscoveryDone()
    {
        engineStartupLoading_ = false;
        startupPendingEngineLoads_.store(0, std::memory_order_release);
        RemoveUnreadyStartupEngineRows();

        if (!HaveReadyEngines())
        {
            engineReady_ = false;
            secondaryEngineReady_ = false;
            analysisEngineReady_ = false;
            PopulateEngineCombosNoEnginePlaceholder();
            engineStatusText_ = L"No UCI chess engine EXE found. Put any UCI engine .exe beside DirectXChess.exe.";
        }
        else
        {
            engineStatusText_ = L"Startup engine scan finished. Loaded ";
            engineStatusText_ += std::to_wstring(ReadyEngineCount());
            engineStatusText_ += L" engine";
            if (ReadyEngineCount() != 1)
                engineStatusText_ += L"s";
            engineStatusText_ += L".";
        }

        UpdateControlEnabledState();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void OnStartupEngineSlotReady(const StartupEngineSlotResult& result)
    {
        if (result.slot == 1)
        {
            stockfishPath_ = result.path;
            engineReady_ = result.ok && engine_.IsRunning();
            if (engineReady_)
                ApplyUciConfigToEngineSlot(1);
        }
        else if (result.slot == 2)
        {
            secondaryStockfishPath_ = result.path;
            secondaryEngineReady_ = result.ok && secondaryEngine_.IsRunning();
            if (secondaryEngineReady_)
                ApplyUciConfigToEngineSlot(2);
        }
        else if (result.slot == 3)
        {
            analysisStockfishPath_ = result.path;
            analysisEngineReady_ = result.ok && analysisEngine_.IsRunning();
            if (analysisEngineReady_)
                ApplyUciConfigToAnalysisEngine();
        }

        if (engineReady_ || secondaryEngineReady_ || analysisEngineReady_)
        {
            engineStatusText_ = L"Startup engine process ready";
            if (engineReady_)
                engineStatusText_ += L" | primary";
            if (secondaryEngineReady_)
                engineStatusText_ += L" | secondary";
            if (analysisEngineReady_)
                engineStatusText_ += L" | analysis";
        }
        else
        {
            engineStatusText_ = L"Startup engine process is still loading...";
        }

        UpdateControlEnabledState();
        RestartPositionAnalysisForCurrentMode();
        ScheduleMaybeStartEngineMove();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void StartAsyncEngineStartup()
    {
        const unsigned int token = startupEngineLoadToken_.fetch_add(1, std::memory_order_acq_rel) + 1;
        startupEngineSlotToken_.fetch_add(1, std::memory_order_acq_rel);
        engineStartupLoading_ = true;
        startupDefaultEnginesStarted_ = false;
        startupLoadingSelectionRequested_ = false;
        startupPendingPrimarySelectionPath_.clear();
        startupPendingSecondarySelectionPath_.clear();
        startupPendingEngineLoads_.store(0, std::memory_order_release);

        detectedEngines_.clear();
        engineReady_ = false;
        secondaryEngineReady_ = false;
        analysisEngineReady_ = false;

        std::vector<std::wstring> paths = FindUciEngineExecutablePaths();
        if (paths.empty())
        {
            OnStartupEngineDiscoveryDone();
            return;
        }

        PopulateEngineCombosLoadingPlaceholdersForPaths(paths);
        RefreshCustomOptionControls();

        startupPendingEngineLoads_.store(static_cast<int>(paths.size()), std::memory_order_release);
        engineStatusText_ = L"Loading UCI engines...";
        UpdateControlEnabledState();
        InvalidateRect(hwnd_, nullptr, FALSE);

        for (const std::wstring& path : paths)
        {
            std::thread([this, token, path]() {
                std::wstring displayName;
                bool hasEloRange = false;
                int eloMin = 0;
                int eloMax = 0;
                std::string eloOptionName = "UCI_Elo";
                std::vector<CustomUciOption> customOptions;

                // A startup row stays named "(loading...)" until the engine has
                // completed both UCI discovery and the final isready/readyok gate.
                const bool ok = TryProbeUciEngine(path, displayName, hasEloRange, eloMin, eloMax, eloOptionName, customOptions, 0);
                if (ok && !closing_.load() && hwnd_)
                {
                    EngineCandidate* candidate = new EngineCandidate{ path, displayName, hasEloRange, eloMin, eloMax, eloOptionName, customOptions };
                    candidate->startupReady = true;
                    PostMessageW(hwnd_, WM_STARTUP_ENGINE_READY, static_cast<WPARAM>(token), reinterpret_cast<LPARAM>(candidate));
                }

                if (startupPendingEngineLoads_.fetch_sub(1, std::memory_order_acq_rel) == 1)
                {
                    if (!closing_.load() && hwnd_)
                        PostMessageW(hwnd_, WM_STARTUP_ENGINE_DONE, static_cast<WPARAM>(token), 0);
                }
                }).detach();
        }
    }

    void InitializeStockfish()
    {
        StartAsyncEngineStartup();
    }

    bool StartEngineSlot(int slot)
    {
        StockfishEngine* target = slot == 2 ? &secondaryEngine_ : &engine_;
        bool* ready = slot == 2 ? &secondaryEngineReady_ : &engineReady_;
        std::wstring* path = slot == 2 ? &secondaryStockfishPath_ : &stockfishPath_;

        target->EmergencyKillForExit();
        *ready = false;
        *path = SelectedEnginePath(slot == 2 ? secondaryEngineCombo_ : primaryEngineCombo_);
        if (path->empty())
            return false;

        if (target->Start(*path))
        {
            *ready = true;
            ApplyUciConfigToEngineSlot(slot);
            return true;
        }

        return false;
    }

    void OnEngineSelectionCommitted(int comboId)
    {
        HWND changedCombo = comboId == ID_SECONDARY_ENGINE_COMBO ? secondaryEngineCombo_ : primaryEngineCombo_;

        if (SelectedEngineIsStartupLoading(changedCombo))
        {
            const std::wstring selectedPath = SelectedEnginePathIncludingLoading(changedCombo);
            if (comboId == ID_SECONDARY_ENGINE_COMBO)
                startupPendingSecondarySelectionPath_ = selectedPath;
            else
                startupPendingPrimarySelectionPath_ = selectedPath;

            startupLoadingSelectionRequested_ = true;
            engineStatusText_ = L"Selected engine is still loading. It will switch automatically after readyok.";
            UpdateControlEnabledState();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        if (comboId == ID_SECONDARY_ENGINE_COMBO)
            startupPendingSecondarySelectionPath_.clear();
        else
            startupPendingPrimarySelectionPath_.clear();

        if (SelectedEngineIsStartupLoading(primaryEngineCombo_) || SelectedEngineIsStartupLoading(secondaryEngineCombo_))
        {
            engineStatusText_ = L"One selected engine is still loading. Engine switch will wait for readyok.";
            UpdateControlEnabledState();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        if (!HaveReadyEngines())
        {
            if (engineStartupLoading_)
            {
                startupLoadingSelectionRequested_ = true;
                engineStatusText_ = L"Engine selector is still loading. The first ready engine will be selected automatically.";
                UpdateControlEnabledState();
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
            return;
        }

        const DWORD now = GetTickCount();
        if (lastEngineSelectionRestartTick_ != 0 && now - lastEngineSelectionRestartTick_ < 150)
            return;
        lastEngineSelectionRestartTick_ = now;

        ApplyEngineEloRangesToEdits();
        RefreshCustomOptionControls();
        RestartSelectedEngines();
        if (history_.empty())
            RefreshPgnPlayerNamesForNewGame();
    }

    void HardCancelAndTerminateEnginesForSwitch(bool cancelStartupDiscovery = true)
    {
        // Manual engine switching/reselecting keeps the old hard-restart protocol.
        // Invalidate any startup background probe/start messages so they cannot
        // overwrite the user's selected engine after a manual switch.
        if (cancelStartupDiscovery)
        {
            startupEngineLoadToken_.fetch_add(1, std::memory_order_acq_rel);
            startupPendingEngineLoads_.store(0, std::memory_order_release);
            engineStartupLoading_ = false;
            startupLoadingSelectionRequested_ = false;
            startupPendingPrimarySelectionPath_.clear();
            startupPendingSecondarySelectionPath_.clear();
        }
        startupEngineSlotToken_.fetch_add(1, std::memory_order_acq_rel);
        startupDefaultEnginesStarted_ = false;

        ++engineSearchToken_;
        ++positionAnalysisToken_;
        ++moveAnalysisToken_;
        ++pgnMoveAnalysisToken_;
        ++variationAnalysisToken_;

        engineThinking_ = false;
        analysisThinking_ = false;
        pgnMoveAnalysisActive_ = false;
        pgnMoveAnalysisRestartPending_ = false;
        analysisRestartPending_ = false;
        analysisEngineRestartPending_ = false;
        pgnFirstPassActive_ = false;
        pgnFirstPassDone_ = 0;
        pgnFirstPassTotal_ = 0;
        fixedDepthLastPositionAnalysisKey_.clear();
        ClearRemoteMoveInFlight();

        engine_.EmergencyKillForExit();
        secondaryEngine_.EmergencyKillForExit();
        analysisEngine_.EmergencyKillForExit();

        engineReady_ = false;
        secondaryEngineReady_ = false;
        analysisEngineReady_ = false;
    }

    void RestartSelectedEngines(bool cancelStartupDiscovery = true)
    {
        HardCancelAndTerminateEnginesForSwitch(cancelStartupDiscovery);

        if (detectedEngines_.empty())
            detectedEngines_ = FindStockfishExecutables();

        RefreshCustomOptionControls();

        const bool primaryOk = StartEngineSlot(1);
        const bool secondaryOk = StartEngineSlot(2);
        const bool analysisOk = StartAnalysisEngine();

        if (primaryOk && secondaryOk)
        {
            engineStatusText_ = L"Engines switched: primary ";
            engineStatusText_ += SelectedEngineDisplayName(1);
            engineStatusText_ += L", secondary ";
            engineStatusText_ += SelectedEngineDisplayName(2);
            engineStatusText_ += L" | ";
            engineStatusText_ += EngineSideAssignmentText();
            engineStatusText_ += analysisOk ? L" | dedicated analysis ready" : L" | dedicated analysis unavailable";
        }
        else if (primaryOk)
        {
            engineStatusText_ = L"Primary engine ready. Secondary unavailable.";
        }
        else
        {
            engineStatusText_ = L"Selected primary engine could not start.";
        }

        ClearSelection();
        UpdateControlEnabledState();
        RestartPositionAnalysisForCurrentMode();
        ScheduleMaybeStartEngineMove();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void OnPaint()
    {
        PAINTSTRUCT ps{};
        BeginPaint(hwnd_, &ps);

        if (SUCCEEDED(CreateDeviceResources()))
        {
            renderTarget_->BeginDraw();
            renderTarget_->Clear(D2D1::ColorF(0x1E1E1E));

            UpdateBoardMetrics();
            DrawHeader();
            DrawClockText();
            DrawMaterialComparison();
            DrawEvalBar();
            DrawBoard();
            DrawLastMoveHighlights();
            DrawPremoveHighlights();
            DrawBoardCoordinates();
            DrawBestMoveArrow();
            DrawMoveHints();
            DrawPieces();
            DrawDraggedPiece();
            DrawPromotionPicker();
            DrawLastMoveBadge();
            DrawAnalysisLinesPanel();
            DrawBrilliantWhyPanel();
            DrawDebugLog();

            HRESULT hr = renderTarget_->EndDraw();
            if (hr == D2DERR_RECREATE_TARGET || FAILED(hr))
            {
                DiscardDeviceResources();
                InvalidateRect(hwnd_, nullptr, FALSE);
            }
        }

        EndPaint(hwnd_, &ps);
    }

    void UpdateBoardMetrics()
    {
        D2D1_SIZE_F size = renderTarget_->GetSize();

        const float padding = 24.0f;
        const float headerHeight = 286.0f;
        const float gap = 22.0f;
        const float evalGap = 8.0f;
        // Keep the eval label bubble fully to the left of the board.
        // Extra left shift keeps the eval bar well away from the board/menu area.
        const float evalBarLeftShift = 588.0f;
        const float navButtonReserve = 64.0f;
        const float analysisGap = 8.0f;
        const bool showAnalysisPanel =
            AnalysisLineCount() > 0 &&
            (appMode_ == AppMode::AnalyzePosition ||
                (appMode_ == AppMode::RemotePlay && RemoteShouldEvaluate()) ||
                variationActive_ ||
                (IsViewingHistory() &&
                    viewedPly_ > 0 &&
                    viewedPly_ <= static_cast<int>(history_.size()) &&
                    history_[static_cast<size_t>(viewedPly_ - 1)].hasTopLines));
        const int visibleLineCount = std::min(AnalysisLineCount(), 12);
        analysisLinesPanelHeight_ = showAnalysisPanel ? std::max(56.0f, 36.0f + static_cast<float>(visibleLineCount) * 19.0f) : 0.0f;
        const bool showBrilliantWhyPanel = showAnalysisPanel && !FocusedBrilliantWhyText().empty();
        brilliantWhyPanelHeight_ = showBrilliantWhyPanel ? 25.0f : 0.0f;
        evalBarWidth_ = 22.0f;
        const float contentTop = headerHeight + padding * 0.45f;
        const float contentHeight = std::max(1.0f, size.height - contentTop - padding);
        const float boardContentHeight = std::max(1.0f, contentHeight - navButtonReserve);

        const bool sideBySide = size.width >= 1040.0f;
        if (sideBySide)
        {
            // Keep the board on the left and the full analysis/debug/move-quality
            // panel on the right. The panel is wider than the old layout, but its
            // right edge stays inside the window so text remains inside the black box.
            logPanelWidth_ = std::min(560.0f, std::max(460.0f, size.width * 0.40f));
            logPanelLeft_ = size.width - padding - logPanelWidth_;
            analysisLinesPanelLeft_ = logPanelLeft_;
            analysisLinesPanelTop_ = contentTop;
            analysisLinesPanelWidth_ = logPanelWidth_;
            brilliantWhyPanelLeft_ = logPanelLeft_;
            brilliantWhyPanelWidth_ = logPanelWidth_;
            brilliantWhyPanelTop_ = showBrilliantWhyPanel ? analysisLinesPanelTop_ + analysisLinesPanelHeight_ + analysisGap : 0.0f;

            if (showAnalysisPanel)
                logPanelTop_ = contentTop + analysisLinesPanelHeight_ + analysisGap + (showBrilliantWhyPanel ? brilliantWhyPanelHeight_ + analysisGap : 0.0f);
            else
                logPanelTop_ = contentTop;
            logPanelHeight_ = std::max(80.0f, contentTop + contentHeight - logPanelTop_);

            const float boardAvailableWidth = std::max(1.0f, logPanelLeft_ - gap - padding - evalBarWidth_ - evalGap);
            boardSize_ = std::floor(std::min(boardAvailableWidth, boardContentHeight));
            squareSize_ = boardSize_ / 8.0f;
            boardLeft_ = std::floor(padding + evalBarWidth_ + evalGap + (boardAvailableWidth - boardSize_) * 0.5f);
            boardTop_ = std::floor(contentTop + (boardContentHeight - boardSize_) * 0.5f);
            evalBarLeft_ = std::max(padding + 48.0f, boardLeft_ - evalGap - evalBarWidth_ - evalBarLeftShift);
            evalBarTop_ = boardTop_;
            evalBarHeight_ = boardSize_;
        }
        else
        {
            logPanelWidth_ = std::max(1.0f, size.width - padding * 2.0f);
            logPanelHeight_ = 150.0f;
            logPanelLeft_ = padding;
            logPanelTop_ = size.height - padding - logPanelHeight_;

            analysisLinesPanelLeft_ = logPanelLeft_;
            analysisLinesPanelWidth_ = logPanelWidth_;
            brilliantWhyPanelLeft_ = logPanelLeft_;
            brilliantWhyPanelWidth_ = logPanelWidth_;
            brilliantWhyPanelTop_ = showBrilliantWhyPanel ? logPanelTop_ - analysisGap - brilliantWhyPanelHeight_ : 0.0f;
            analysisLinesPanelTop_ = showAnalysisPanel
                ? (showBrilliantWhyPanel
                    ? brilliantWhyPanelTop_ - analysisGap - analysisLinesPanelHeight_
                    : logPanelTop_ - analysisGap - analysisLinesPanelHeight_)
                : 0.0f;

            const float bottomPanelTop = showAnalysisPanel ? analysisLinesPanelTop_ : logPanelTop_;
            const float boardAvailableHeight = std::max(1.0f, bottomPanelTop - gap - contentTop - navButtonReserve);
            const float boardAvailableWidth = std::max(1.0f, size.width - padding * 2.0f - evalBarWidth_ - evalGap);
            boardSize_ = std::floor(std::min(boardAvailableWidth, boardAvailableHeight));
            squareSize_ = boardSize_ / 8.0f;
            boardLeft_ = std::floor(padding + evalBarWidth_ + evalGap + (boardAvailableWidth - boardSize_) * 0.5f);
            boardTop_ = std::floor(contentTop + (boardAvailableHeight - boardSize_) * 0.5f);
            evalBarLeft_ = std::max(padding + 48.0f, boardLeft_ - evalGap - evalBarWidth_ - evalBarLeftShift);
            evalBarTop_ = boardTop_;
            evalBarHeight_ = boardSize_;
        }

        LayoutMoveNavButtons();
    }

    void DrawHeader()
    {
        ComPtr<IDWriteTextFormat> titleFormat;
        if (FAILED(dwriteFactory_->CreateTextFormat(
            L"Segoe UI",
            nullptr,
            DWRITE_FONT_WEIGHT_SEMI_BOLD,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            23.0f,
            L"en-us",
            titleFormat.GetAddressOf()
        )))
        {
            return;
        }

        titleFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        titleFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

        D2D1_SIZE_F size = renderTarget_->GetSize();
        D2D1_RECT_F titleRect = D2D1::RectF(0.0f, 0.0f, size.width, 44.0f);
        renderTarget_->DrawTextW(statusText_.c_str(), static_cast<UINT32>(statusText_.size()), titleFormat.Get(), titleRect, uiTextBrush_.Get());

        ComPtr<IDWriteTextFormat> subFormat;
        if (SUCCEEDED(dwriteFactory_->CreateTextFormat(
            L"Segoe UI",
            nullptr,
            DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            13.0f,
            L"en-us",
            subFormat.GetAddressOf()
        )))
        {
            subFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
            subFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
            subFormat->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
            std::wstring sub;
            if (appMode_ == AppMode::AnalyzePosition)
                sub = L"Evaluate position mode. ";
            else if (appMode_ == AppMode::EngineVsEngine)
                sub = L"Engine 1v1 mode. ";
            else if (appMode_ == AppMode::RemotePlay)
                sub = L"Remote Play mode. ";
            else if (appMode_ == AppMode::NoOperation)
                sub = L"Board edit mode. ";
            else
                sub = L"Play Stockfish mode. ";
            sub += L"Board oriented to ";
            sub += playerColor_ == PieceColor::White ? L"White" : L"Black";
            sub += L". R = reset, Esc = quit.";
            if (IsViewingHistory())
            {
                sub += L"  Viewing move ";
                sub += std::to_wstring(viewedPly_);
                sub += L"/";
                sub += std::to_wstring(history_.size());
                sub += L" (read-only).";
            }
            const std::wstring openingText = CurrentOpeningText();
            if (!openingText.empty())
                sub += L"  " + openingText + L".";
            if (!lastMoveQualityText_.empty() && !IsViewingHistory())
                sub += L"  Last move: " + lastMoveQualityText_;
            if (!engineStatusText_.empty())
                sub += L"  " + engineStatusText_;
            const float statusTop = 232.0f;
            const float statusBottom = 270.0f;
            D2D1_RECT_F statusBackground = D2D1::RectF(14.0f, statusTop - 5.0f, size.width - 14.0f, statusBottom);
            renderTarget_->FillRectangle(statusBackground, evalLabelBackgroundBrush_.Get());
            D2D1_RECT_F subRect = D2D1::RectF(22.0f, statusTop, size.width - 22.0f, statusBottom);
            renderTarget_->DrawTextW(sub.c_str(), static_cast<UINT32>(sub.size()), subFormat.Get(), subRect, uiTextBrush_.Get());
        }
    }

    void DrawClockText()
    {
        const std::wstring text = ClockDisplayText();
        if (text.empty() || boardSize_ <= 0.0f)
            return;

        ComPtr<IDWriteTextFormat> clockFormat;
        if (FAILED(dwriteFactory_->CreateTextFormat(
            L"Segoe UI",
            nullptr,
            DWRITE_FONT_WEIGHT_SEMI_BOLD,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            17.0f,
            L"en-us",
            clockFormat.GetAddressOf()
        )))
        {
            return;
        }

        clockFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        clockFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

        const float top = std::max(270.0f, boardTop_ - 28.0f);
        const float bottom = std::max(top + 22.0f, boardTop_ - 4.0f);
        D2D1_RECT_F rect = D2D1::RectF(boardLeft_, top, boardLeft_ + boardSize_, bottom);
        renderTarget_->DrawTextW(text.c_str(), static_cast<UINT32>(text.size()), clockFormat.Get(), rect, uiTextBrush_.Get());
    }

    static int StandardPieceCount(PieceType type)
    {
        switch (type)
        {
        case PieceType::Queen: return 1;
        case PieceType::Rook: return 2;
        case PieceType::Bishop: return 2;
        case PieceType::Knight: return 2;
        case PieceType::Pawn: return 8;
        default: return 0;
        }
    }

    static int MaterialDisplayValue(PieceType type)
    {
        switch (type)
        {
        case PieceType::Queen: return 9;
        case PieceType::Rook: return 5;
        case PieceType::Bishop: return 3;
        case PieceType::Knight: return 3;
        case PieceType::Pawn: return 1;
        default: return 0;
        }
    }

    int DisplayedPieceCount(PieceColor color, PieceType type) const
    {
        const Board& board = DisplayBoardForDrawing();
        int count = 0;
        for (const auto& row : board)
        {
            for (const Piece& piece : row)
            {
                if (piece.color == color && piece.type == type)
                    ++count;
            }
        }
        return count;
    }

    int CapturedPieceCountForColor(PieceColor color, PieceType type) const
    {
        return std::max(0, StandardPieceCount(type) - DisplayedPieceCount(color, type));
    }

    int CapturedMaterialValueForColor(PieceColor color) const
    {
        int value = 0;
        const PieceType types[] = { PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight, PieceType::Pawn };
        for (PieceType type : types)
            value += CapturedPieceCountForColor(color, type) * MaterialDisplayValue(type);
        return value;
    }

    void DrawCapturedMaterialRow(PieceColor capturedColor, float rowY, bool topRow, int materialAdvantage)
    {
        if (boardSize_ <= 0.0f)
            return;

        ComPtr<ID2D1SolidColorBrush> chipBrush;
        ComPtr<ID2D1SolidColorBrush> chipOutlineBrush;
        renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0xFFFFFF, 0.92f), chipBrush.GetAddressOf());
        renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x111111, 0.75f), chipOutlineBrush.GetAddressOf());

        ComPtr<IDWriteTextFormat> countFormat;
        if (FAILED(dwriteFactory_->CreateTextFormat(
            L"Consolas",
            nullptr,
            DWRITE_FONT_WEIGHT_SEMI_BOLD,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            std::max(9.0f, squareSize_ * 0.13f),
            L"en-us",
            countFormat.GetAddressOf()
        )))
        {
            return;
        }

        countFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        countFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        countFormat->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);

        const float chipH = std::max(18.0f, std::min(24.0f, squareSize_ * 0.28f));
        const float icon = chipH - 4.0f;
        const float chipGap = 5.0f;
        float x = boardLeft_;
        const float y = rowY;

        const PieceType types[] = { PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight, PieceType::Pawn };
        bool drewAny = false;
        for (PieceType type : types)
        {
            const int count = CapturedPieceCountForColor(capturedColor, type);
            if (count <= 0)
                continue;

            drewAny = true;
            const bool showCount = count > 1;
            const float chipW = icon + (showCount ? 24.0f : 8.0f);
            const float reservedAdvW = topRow ? 0.0f : 72.0f;
            if (x + chipW > boardLeft_ + boardSize_ - reservedAdvW)
                break;

            D2D1_RECT_F chipRect = D2D1::RectF(x, y, x + chipW, y + chipH);
            D2D1_ROUNDED_RECT rounded = D2D1::RoundedRect(chipRect, 5.0f, 5.0f);
            if (chipBrush.Get())
                renderTarget_->FillRoundedRectangle(&rounded, chipBrush.Get());
            if (chipOutlineBrush.Get())
                renderTarget_->DrawRoundedRectangle(&rounded, chipOutlineBrush.Get(), 0.9f);

            const Piece displayPiece{ type, capturedColor };
            D2D1_RECT_F iconRect = D2D1::RectF(x + 2.0f, y + 2.0f, x + 2.0f + icon, y + 2.0f + icon);
            if (ID2D1Bitmap* bitmap = PieceIconForPiece(displayPiece))
                renderTarget_->DrawBitmap(bitmap, iconRect, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);

            if (showCount)
            {
                const std::wstring countText = L"x" + std::to_wstring(count);
                D2D1_RECT_F countRect = D2D1::RectF(x + icon + 5.0f, y, x + chipW - 2.0f, y + chipH);
                renderTarget_->DrawTextW(countText.c_str(), static_cast<UINT32>(countText.size()), countFormat.Get(), countRect, badgeTextDarkBrush_.Get());
            }

            x += chipW + chipGap;
        }

        if (!drewAny)
        {
            D2D1_RECT_F emptyRect = D2D1::RectF(x, y, x + 76.0f, y + chipH);
            D2D1_ROUNDED_RECT rounded = D2D1::RoundedRect(emptyRect, 5.0f, 5.0f);
            if (chipBrush.Get())
                renderTarget_->FillRoundedRectangle(&rounded, chipBrush.Get());
            if (chipOutlineBrush.Get())
                renderTarget_->DrawRoundedRectangle(&rounded, chipOutlineBrush.Get(), 0.9f);

            const std::wstring none = topRow ? L"none lost" : L"none won";
            renderTarget_->DrawTextW(none.c_str(), static_cast<UINT32>(none.size()), countFormat.Get(), emptyRect, badgeTextDarkBrush_.Get());
            x += 82.0f;
        }

        // Only show the overall material advantage once. The top row already
        // shows the opponent's captured material, so drawing the same "You +X"
        // badge there made it look duplicated above the board.
        if (!topRow)
        {
            std::wstring advText;
            if (materialAdvantage > 0)
                advText = L"You +" + std::to_wstring(materialAdvantage);
            else if (materialAdvantage < 0)
                advText = L"Opp +" + std::to_wstring(-materialAdvantage);
            else
                advText = L"Material =";

            const float advW = 86.0f;
            const float advLeft = std::min(boardLeft_ + boardSize_ - advW, std::max(x + 6.0f, boardLeft_ + boardSize_ - advW));
            D2D1_RECT_F advRect = D2D1::RectF(advLeft, y, boardLeft_ + boardSize_, y + chipH);
            D2D1_ROUNDED_RECT advRounded = D2D1::RoundedRect(advRect, 5.0f, 5.0f);
            if (chipBrush.Get())
                renderTarget_->FillRoundedRectangle(&advRounded, chipBrush.Get());
            if (chipOutlineBrush.Get())
                renderTarget_->DrawRoundedRectangle(&advRounded, chipOutlineBrush.Get(), 0.9f);
            renderTarget_->DrawTextW(advText.c_str(), static_cast<UINT32>(advText.size()), countFormat.Get(), advRect, badgeTextDarkBrush_.Get());
        }
    }

    void DrawMaterialComparison()
    {
        if (boardSize_ <= 0.0f)
            return;

        const PieceColor us = playerColor_;
        const PieceColor opponent = Opponent(us);
        const int opponentCapturedFromUs = CapturedMaterialValueForColor(us);
        const int ourCapturedFromOpponent = CapturedMaterialValueForColor(opponent);
        const int materialAdvantage = ourCapturedFromOpponent - opponentCapturedFromUs;

        const float chipH = std::max(18.0f, std::min(24.0f, squareSize_ * 0.28f));
        const float topY = std::max(272.0f, boardTop_ - chipH - 5.0f);
        const float bottomY = boardTop_ + boardSize_ + 5.0f;

        DrawCapturedMaterialRow(us, topY, true, materialAdvantage);
        DrawCapturedMaterialRow(opponent, bottomY, false, materialAdvantage);
    }

    void DrawEvalBar()
    {
        D2D1_RECT_F bar = D2D1::RectF(evalBarLeft_, evalBarTop_, evalBarLeft_ + evalBarWidth_, evalBarTop_ + evalBarHeight_);
        renderTarget_->FillRectangle(bar, evalBlackBrush_.Get());

        bool displayEvalValid = evalValid_;
        int displayWhiteCp = evalWhiteCp_;
        bool displayHasMate = evalHasMate_;
        int displayWhiteMate = evalWhiteMate_;
        std::wstring displayEvalText = evalText_;

        if (IsViewingHistory())
        {
            displayEvalValid = false;
            displayWhiteCp = 0;
            displayHasMate = false;
            displayWhiteMate = 0;
            displayEvalText.clear();

            if (viewedPly_ > 0 && viewedPly_ <= static_cast<int>(history_.size()))
            {
                const MoveRecord& record = history_[static_cast<size_t>(viewedPly_ - 1)];
                if (record.hasEval)
                {
                    displayEvalValid = true;
                    displayWhiteCp = record.evalWhiteCp;
                    displayHasMate = record.evalHasMate;
                    displayWhiteMate = record.evalWhiteMate;
                    displayEvalText = record.evalText;
                    if (record.evalDepth > 0)
                    {
                        const int shownDepth = FocusedRunningTargetDepthForRecord(viewedPly_ - 1, record);
                        displayEvalText += L" d";
                        displayEvalText += std::to_wstring(shownDepth > 0 ? shownDepth : record.evalDepth);
                    }
                }
            }
        }

        float whiteFraction = 0.5f;
        if (displayEvalValid)
        {
            const int cp = displayHasMate ? (displayWhiteMate >= 0 ? 6000 : -6000) : ClampInt(displayWhiteCp, -3000, 3000);
            whiteFraction = static_cast<float>(1.0 / (1.0 + std::exp(-static_cast<double>(cp) / 520.0)));
            whiteFraction = std::max(0.02f, std::min(0.98f, whiteFraction));
        }

        const float whiteHeight = evalBarHeight_ * whiteFraction;
        D2D1_RECT_F whiteRect = D2D1::RectF(bar.left, bar.bottom - whiteHeight, bar.right, bar.bottom);
        renderTarget_->FillRectangle(whiteRect, evalWhiteBrush_.Get());
        renderTarget_->DrawRectangle(bar, outlineBrush_.Get(), 1.0f);

        ComPtr<IDWriteTextFormat> small;
        if (SUCCEEDED(dwriteFactory_->CreateTextFormat(
            L"Segoe UI",
            nullptr,
            DWRITE_FONT_WEIGHT_SEMI_BOLD,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            11.0f,
            L"en-us",
            small.GetAddressOf()
        )))
        {
            small->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            small->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            D2D1_RECT_F topLabel = D2D1::RectF(bar.left - 14.0f, bar.top - 20.0f, bar.right + 14.0f, bar.top - 2.0f);
            D2D1_RECT_F bottomLabel = D2D1::RectF(bar.left - 14.0f, bar.bottom + 2.0f, bar.right + 14.0f, bar.bottom + 20.0f);
            renderTarget_->DrawTextW(L"B", 1, small.Get(), topLabel, uiTextBrush_.Get());
            renderTarget_->DrawTextW(L"W", 1, small.Get(), bottomLabel, uiTextBrush_.Get());
        }

        if (!displayEvalText.empty())
        {
            ComPtr<IDWriteTextFormat> evalFormat;
            if (SUCCEEDED(dwriteFactory_->CreateTextFormat(
                L"Segoe UI",
                nullptr,
                DWRITE_FONT_WEIGHT_SEMI_BOLD,
                DWRITE_FONT_STYLE_NORMAL,
                DWRITE_FONT_STRETCH_NORMAL,
                12.0f,
                L"en-us",
                evalFormat.GetAddressOf()
            )))
            {
                evalFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
                evalFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

                const float centerY = bar.top + evalBarHeight_ * 0.5f;
                D2D1_RECT_F labelRect = D2D1::RectF(
                    bar.left - 48.0f,
                    centerY - 16.0f,
                    bar.right + 48.0f,
                    centerY + 16.0f
                );

                D2D1_ROUNDED_RECT labelBack = D2D1::RoundedRect(labelRect, 6.0f, 6.0f);
                renderTarget_->FillRoundedRectangle(&labelBack, evalLabelBackgroundBrush_.Get());
                renderTarget_->DrawRoundedRectangle(&labelBack, outlineBrush_.Get(), 1.0f);

                renderTarget_->DrawTextW(
                    displayEvalText.c_str(),
                    static_cast<UINT32>(displayEvalText.size()),
                    evalFormat.Get(),
                    labelRect,
                    evalLabelTextBrush_.Get()
                );
            }
        }
    }

    int FocusedBrilliantHistoryIndex() const
    {
        int index = -1;
        if (IsViewingHistory())
        {
            if (viewedPly_ > 0 && viewedPly_ <= static_cast<int>(history_.size()))
                index = viewedPly_ - 1;
        }
        else if (!history_.empty())
        {
            index = static_cast<int>(history_.size()) - 1;
        }

        if (index < 0 || index >= static_cast<int>(history_.size()))
            return -1;

        const MoveRecord& record = history_[static_cast<size_t>(index)];
        if (record.qualityKind != MoveQualityKind::Brilliant || record.brilliantWhyText.empty())
            return -1;
        return index;
    }

    std::wstring FocusedBrilliantWhyText() const
    {
        const int index = FocusedBrilliantHistoryIndex();
        if (index < 0)
            return L"";
        return history_[static_cast<size_t>(index)].brilliantWhyText;
    }

    void DrawBrilliantWhyPanel()
    {
        brilliantWhyMoveHits_.clear();

        if (brilliantWhyPanelHeight_ <= 0.0f || brilliantWhyPanelWidth_ <= 0.0f)
            return;

        std::wstring why = FocusedBrilliantWhyText();
        if (why.empty())
            return;

        why = StripLeadingSeparatorForUi(why);
        std::wstring text = L"Why? " + why;
        if (text.size() > 170)
            text = text.substr(0, 167) + L"...";

        D2D1_RECT_F panel = D2D1::RectF(
            brilliantWhyPanelLeft_,
            brilliantWhyPanelTop_,
            brilliantWhyPanelLeft_ + brilliantWhyPanelWidth_,
            brilliantWhyPanelTop_ + brilliantWhyPanelHeight_
        );

        ComPtr<ID2D1SolidColorBrush> whyFillBrush;
        ComPtr<ID2D1SolidColorBrush> whyTextBrush;
        renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0xFFFFFF, 0.96f), whyFillBrush.GetAddressOf());
        renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x111111, 0.96f), whyTextBrush.GetAddressOf());

        const D2D1_ROUNDED_RECT rounded = D2D1::RoundedRect(panel, 7.0f, 7.0f);
        renderTarget_->FillRoundedRectangle(&rounded, whyFillBrush.Get());
        renderTarget_->DrawRoundedRectangle(&rounded, outlineBrush_.Get(), 1.0f);

        const float iconSize = std::min(17.0f, brilliantWhyPanelHeight_ - 7.0f);
        const float iconLeft = panel.left + 8.0f;
        const float iconTop = panel.top + (brilliantWhyPanelHeight_ - iconSize) * 0.5f;
        if (qualityIconBrilliant_)
        {
            renderTarget_->DrawBitmap(
                qualityIconBrilliant_.Get(),
                D2D1::RectF(iconLeft, iconTop, iconLeft + iconSize, iconTop + iconSize),
                1.0f,
                D2D1_BITMAP_INTERPOLATION_MODE_LINEAR
            );
        }

        ComPtr<IDWriteTextFormat> whyFormat;
        if (FAILED(dwriteFactory_->CreateTextFormat(
            L"Consolas",
            nullptr,
            DWRITE_FONT_WEIGHT_SEMI_BOLD,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            11.0f,
            L"en-us",
            whyFormat.GetAddressOf()
        )))
        {
            return;
        }

        whyFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        whyFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        whyFormat->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);

        const float textLeft = panel.left + 31.0f;
        D2D1_RECT_F textRect = D2D1::RectF(textLeft, panel.top + 1.0f, panel.right - 8.0f, panel.bottom - 1.0f);
        renderTarget_->DrawTextW(text.c_str(), static_cast<UINT32>(text.size()), whyFormat.Get(), textRect, whyTextBrush.Get());

        const int focusedIndex = FocusedBrilliantHistoryIndex();
        if (focusedIndex >= 0 && focusedIndex < static_cast<int>(history_.size()))
        {
            const MoveRecord& record = history_[static_cast<size_t>(focusedIndex)];
            const float charW = 6.7f;
            const float y = panel.top + 2.0f;
            bool addedLineHits = false;

            size_t linePos = 0;
            while ((linePos = text.find(L"line ", linePos)) != std::wstring::npos)
            {
                const size_t segmentStart = linePos + 5;
                size_t segmentEnd = text.find(L",", segmentStart);
                if (segmentEnd == std::wstring::npos)
                    segmentEnd = text.size();

                const std::wstring segment = text.substr(segmentStart, segmentEnd - segmentStart);
                const std::vector<std::string> whyMoves = ExtractUciMoveTokens(WideToUtf8(segment));
                if (!whyMoves.empty() && !record.uci.empty())
                {
                    std::string pv = record.uci;
                    for (const std::string& move : whyMoves)
                        pv += " " + move;

                    size_t searchPos = segmentStart;
                    for (size_t i = 0; i < whyMoves.size(); ++i)
                    {
                        const std::wstring wideMove = Utf8ToWide(whyMoves[i]);
                        const size_t tokenPos = text.find(wideMove, searchPos);
                        if (tokenPos == std::wstring::npos || tokenPos >= segmentEnd)
                            continue;
                        searchPos = tokenPos + wideMove.size();

                        const float left = textLeft + static_cast<float>(tokenPos) * charW;
                        AnalysisLineMoveHit hit{};
                        hit.rect = D2D1::RectF(left - 3.0f, y - 2.0f, left + static_cast<float>(wideMove.size()) * charW + 6.0f, panel.bottom + 2.0f);
                        hit.pv = pv;
                        hit.moveCount = static_cast<int>(i) + 2;
                        brilliantWhyMoveHits_.push_back(hit);
                        addedLineHits = true;
                    }
                }

                linePos = segmentEnd;
            }

            if (!addedLineHits)
            {
                const std::vector<std::string> whyMoves = ExtractUciMoveTokens(WideToUtf8(text));
                if (!whyMoves.empty() && !record.uci.empty())
                {
                    std::string pv = record.uci;
                    for (const std::string& move : whyMoves)
                        pv += " " + move;

                    size_t searchPos = 0;
                    for (size_t i = 0; i < whyMoves.size(); ++i)
                    {
                        const std::wstring wideMove = Utf8ToWide(whyMoves[i]);
                        const size_t tokenPos = text.find(wideMove, searchPos);
                        if (tokenPos == std::wstring::npos)
                            continue;
                        searchPos = tokenPos + wideMove.size();

                        const float left = textLeft + static_cast<float>(tokenPos) * charW;
                        AnalysisLineMoveHit hit{};
                        hit.rect = D2D1::RectF(left - 3.0f, y - 2.0f, left + static_cast<float>(wideMove.size()) * charW + 6.0f, panel.bottom + 2.0f);
                        hit.pv = pv;
                        hit.moveCount = static_cast<int>(i) + 2;
                        brilliantWhyMoveHits_.push_back(hit);
                    }
                }
            }
        }
    }

    void DrawAnalysisLinesPanel()
    {
        analysisLineMoveHits_.clear();

        if (analysisLinesPanelHeight_ <= 0.0f)
            return;

        std::vector<std::wstring> lines;
        std::vector<std::string> pvs;
        std::wstring title = variationActive_ ? L"What-if line - click moves to branch" : L"Lines - click a move to view that position";

        if (IsViewingHistory())
        {
            if (viewedPly_ <= 0 || viewedPly_ > static_cast<int>(history_.size()))
                return;

            const MoveRecord& record = history_[static_cast<size_t>(viewedPly_ - 1)];
            if (!record.hasTopLines)
                return;

            lines = record.topLineTexts;
            pvs = record.topLinePvs;
            std::wostringstream titleOut;
            titleOut << L"Saved lines before move " << viewedPly_;
            if (record.topLinesDepth > 0)
            {
                const int shownDepth = FocusedRunningTargetDepthForRecord(viewedPly_ - 1, record);
                titleOut << L"  depth " << (shownDepth > 0 ? shownDepth : record.topLinesDepth);
            }
            title = titleOut.str();
        }
        else
        {
            if (appMode_ != AppMode::AnalyzePosition && !(appMode_ == AppMode::RemotePlay && RemoteShouldEvaluate()))
                return;
            lines = analysisLineTexts_;
            pvs = analysisLinePvs_;
        }

        const int requestedLines = AnalysisLineCount();

        D2D1_RECT_F panel = D2D1::RectF(
            analysisLinesPanelLeft_,
            analysisLinesPanelTop_,
            analysisLinesPanelLeft_ + analysisLinesPanelWidth_,
            analysisLinesPanelTop_ + analysisLinesPanelHeight_
        );

        renderTarget_->FillRectangle(panel, debugPanelBrush_.Get());
        renderTarget_->DrawRectangle(panel, outlineBrush_.Get(), 1.0f);

        ComPtr<IDWriteTextFormat> titleFormat;
        if (FAILED(dwriteFactory_->CreateTextFormat(
            L"Consolas",
            nullptr,
            DWRITE_FONT_WEIGHT_SEMI_BOLD,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            13.0f,
            L"en-us",
            titleFormat.GetAddressOf()
        )))
        {
            return;
        }

        titleFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        titleFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

        D2D1_RECT_F titleRect = D2D1::RectF(panel.left + 10.0f, panel.top + 7.0f, panel.right - 10.0f, panel.top + 25.0f);
        renderTarget_->DrawTextW(title.c_str(), static_cast<UINT32>(title.size()), titleFormat.Get(), titleRect, uiTextBrush_.Get());

        ComPtr<IDWriteTextFormat> lineFormat;
        if (FAILED(dwriteFactory_->CreateTextFormat(
            L"Consolas",
            nullptr,
            DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            11.0f,
            L"en-us",
            lineFormat.GetAddressOf()
        )))
        {
            return;
        }

        lineFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        lineFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
        lineFormat->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);

        const float lineHeight = 19.0f;
        const int maxVisible = std::max(1, static_cast<int>((panel.bottom - panel.top - 32.0f) / lineHeight));
        const int drawCount = std::min(requestedLines, maxVisible);
        const float charW = 6.7f;

        for (int i = 0; i < drawCount; ++i)
        {
            std::wstring line;
            std::string pv;
            if (i < static_cast<int>(lines.size()))
            {
                line = lines[static_cast<size_t>(i)];
                if (i < static_cast<int>(pvs.size()))
                    pv = pvs[static_cast<size_t>(i)];
            }
            else
            {
                line = std::to_wstring(i + 1) + L") calculating...";
            }

            if (line.size() > 170)
                line = line.substr(0, 167) + L"...";

            const float y = panel.top + 29.0f + static_cast<float>(i) * lineHeight;
            D2D1_RECT_F lineRect = D2D1::RectF(panel.left + 10.0f, y, panel.right - 10.0f, y + 18.0f);
            renderTarget_->DrawTextW(line.c_str(), static_cast<UINT32>(line.size()), lineFormat.Get(), lineRect, debugTextBrush_.Get());

            if (pv.empty())
                continue;

            const std::vector<std::string> moves = SplitPvMoves(pv);
            const int visibleMoves = std::min(static_cast<int>(moves.size()), 30);

            // Fixed UCI slots: Stockfish PV moves are 4 chars most of the time
            // (5 for promotion). Wide slots make clicking directly on the text reliable.
            const float moveStartX = panel.left + 86.0f;
            const float moveSlotW = 38.0f;
            for (int m = 0; m < visibleMoves; ++m)
            {
                const float left = moveStartX + static_cast<float>(m) * moveSlotW;
                AnalysisLineMoveHit hit{};
                hit.rect = D2D1::RectF(left - 3.0f, y - 2.0f, left + moveSlotW + 5.0f, y + 19.0f);
                hit.pv = pv;
                hit.moveCount = m + 1;
                analysisLineMoveHits_.push_back(hit);
            }
        }
    }

    std::wstring MoveRecordPgnLabel(int historyIndex) const
    {
        if (historyIndex < 0 || historyIndex >= static_cast<int>(history_.size()))
            return L"";

        const MoveRecord& record = history_[static_cast<size_t>(historyIndex)];
        const int ply = historyIndex + 1;
        const int moveNumber = (ply + 1) / 2;

        std::wostringstream out;
        out << moveNumber;
        out << (record.mover == PieceColor::Black ? L"... " : L". ");

        if (!record.san.empty())
            out << Utf8ToWide(record.san);
        else if (!record.uci.empty())
            out << Utf8ToWide(record.uci);
        else
            out << L"(unknown)";

        return out.str();
    }

    std::wstring CurrentDisplayedMovePgnText() const
    {
        if (variationActive_)
        {
            std::wostringstream out;
            if (variationPly_ <= 0)
            {
                out << L"What-if: original position";
                return out.str();
            }

            out << L"What-if move " << variationPly_ << L": ";
            if (variationPly_ <= static_cast<int>(variationMoves_.size()))
                out << Utf8ToWide(variationMoves_[static_cast<size_t>(variationPly_ - 1)]);
            else
                out << L"(unknown)";
            return out.str();
        }

        if (IsViewingHistory())
        {
            if (viewedPly_ <= 0)
                return L"Move: start position";
            if (viewedPly_ <= static_cast<int>(history_.size()))
                return L"Move: " + MoveRecordPgnLabel(viewedPly_ - 1);
            return L"Move: live position";
        }

        if (!history_.empty())
            return L"Move: " + MoveRecordPgnLabel(static_cast<int>(history_.size()) - 1);

        return L"Move: start position";
    }

    static std::vector<MoveQualityKind> MoveQualityNavigationKinds()
    {
        return {
            MoveQualityKind::Brilliant,
            MoveQualityKind::Great,
            MoveQualityKind::Best,
            MoveQualityKind::Excellent,
            MoveQualityKind::Good,
            MoveQualityKind::ByTheBook,
            MoveQualityKind::Inaccuracy,
            MoveQualityKind::Mistake,
            MoveQualityKind::Blunder
        };
    }

    void DrawMoveQualityNavigator(D2D1_RECT_F panel, float& y, IDWriteTextFormat* lineFormat)
    {
        qualityNavHits_.clear();

        const float arrowW = 25.0f;
        const float arrowH = 22.0f;
        const float iconSize = 22.0f;
        const float gap = 6.0f;
        const float rowH = 26.0f;
        float x = panel.left + 10.0f;

        ComPtr<IDWriteTextFormat> arrowFormat;
        if (SUCCEEDED(dwriteFactory_->CreateTextFormat(
            L"Consolas",
            nullptr,
            DWRITE_FONT_WEIGHT_SEMI_BOLD,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            10.0f,
            L"en-us",
            arrowFormat.GetAddressOf()
        )))
        {
            arrowFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            arrowFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }

        auto drawArrow = [&](const wchar_t* text, int direction) {
            const float top = y + (rowH - arrowH) * 0.5f;
            D2D1_RECT_F rect = D2D1::RectF(x, top, x + arrowW, top + arrowH);
            D2D1_ROUNDED_RECT rounded = D2D1::RoundedRect(rect, 4.0f, 4.0f);
            renderTarget_->FillRoundedRectangle(&rounded, evalFrameBrush_.Get());
            renderTarget_->DrawRoundedRectangle(&rounded, outlineBrush_.Get(), 1.0f);
            renderTarget_->DrawTextW(text, static_cast<UINT32>(wcslen(text)), arrowFormat.Get() ? arrowFormat.Get() : lineFormat, rect, uiTextBrush_.Get());

            QualityNavHit hit{};
            hit.rect = rect;
            hit.kind = selectedMoveQualityKind_;
            hit.direction = direction;
            qualityNavHits_.push_back(hit);
            x += arrowW + gap;
            };

        drawArrow(L"<=", -1);
        drawArrow(L"=>", 1);

        x += 3.0f;
        for (MoveQualityKind kind : MoveQualityNavigationKinds())
        {
            D2D1_RECT_F backRect = D2D1::RectF(x - 2.0f, y + 1.0f, x + iconSize + 2.0f, y + rowH - 1.0f);
            if (selectedMoveQualityKind_ == kind)
            {
                D2D1_ROUNDED_RECT selected = D2D1::RoundedRect(backRect, 5.0f, 5.0f);
                renderTarget_->FillRoundedRectangle(&selected, bestMoveArrowBrush_.Get());
                renderTarget_->DrawRoundedRectangle(&selected, outlineBrush_.Get(), 1.4f);
            }
            else
            {
                renderTarget_->DrawRectangle(backRect, outlineBrush_.Get(), 0.6f);
            }

            D2D1_RECT_F iconRect = D2D1::RectF(x, y + 2.0f, x + iconSize, y + 2.0f + iconSize);
            if (ID2D1Bitmap* icon = QualityIconForMoveQuality(kind, false))
            {
                renderTarget_->DrawBitmap(icon, iconRect, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
            }
            else
            {
                const std::wstring marker = MarkerTextForMoveQuality(kind, false);
                renderTarget_->DrawTextW(marker.c_str(), static_cast<UINT32>(marker.size()), lineFormat, iconRect, uiTextBrush_.Get());
            }

            QualityNavHit hit{};
            hit.rect = backRect;
            hit.kind = kind;
            hit.direction = 0;
            qualityNavHits_.push_back(hit);

            x += iconSize + gap;
            if (x + iconSize > panel.right - 10.0f)
                break;
        }

        y += rowH + 7.0f;
    }

    void DrawMoveQualityStats(D2D1_RECT_F panel, float& y)
    {
        qualityStatHits_.clear();
        qualityNavHits_.clear();
        ComPtr<IDWriteTextFormat> titleFormat;
        if (FAILED(dwriteFactory_->CreateTextFormat(
            L"Consolas",
            nullptr,
            DWRITE_FONT_WEIGHT_SEMI_BOLD,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            13.0f,
            L"en-us",
            titleFormat.GetAddressOf()
        )))
        {
            return;
        }

        titleFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        titleFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

        ComPtr<IDWriteTextFormat> lineFormat;
        if (FAILED(dwriteFactory_->CreateTextFormat(
            L"Consolas",
            nullptr,
            DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            11.0f,
            L"en-us",
            lineFormat.GetAddressOf()
        )))
        {
            return;
        }

        lineFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        lineFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
        lineFormat->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);

        const std::wstring title = L"Move quality totals";
        D2D1_RECT_F titleRect = D2D1::RectF(panel.left + 10.0f, y, panel.right - 10.0f, y + 18.0f);
        renderTarget_->DrawTextW(title.c_str(), static_cast<UINT32>(title.size()), titleFormat.Get(), titleRect, uiTextBrush_.Get());
        y += 19.0f;

        const std::wstring currentMoveText = CurrentDisplayedMovePgnText();
        D2D1_RECT_F moveRect = D2D1::RectF(panel.left + 10.0f, y, panel.right - 10.0f, y + 17.0f);
        renderTarget_->DrawTextW(currentMoveText.c_str(), static_cast<UINT32>(currentMoveText.size()), lineFormat.Get(), moveRect, uiTextBrush_.Get());
        y += 18.0f;

        DrawMoveQualityNavigator(panel, y, lineFormat.Get());

        if (pgnFirstPassActive_ && pgnFirstPassTotal_ > 0)
        {
            std::wostringstream progressStream;
            if (pgnMoveAnalysisActive_ && !pgnMoveAnalysisActiveFullContinuous_)
                progressStream << L"Focused analysis: ";
            else
                progressStream << L"First pass labels: ";
            progressStream << pgnFirstPassDone_ << L"/" << pgnFirstPassTotal_;
            const std::wstring progressText = progressStream.str();

            D2D1_RECT_F progressTextRect = D2D1::RectF(panel.left + 10.0f, y, panel.right - 10.0f, y + 16.0f);
            renderTarget_->DrawTextW(progressText.c_str(), static_cast<UINT32>(progressText.size()), lineFormat.Get(), progressTextRect, debugTextBrush_.Get());
            y += 17.0f;

            const float barW = std::max(1.0f, panel.right - panel.left - 20.0f);
            const float fraction = std::max(0.0f, std::min(1.0f, static_cast<float>(pgnFirstPassDone_) / static_cast<float>(pgnFirstPassTotal_)));
            D2D1_RECT_F back = D2D1::RectF(panel.left + 10.0f, y, panel.left + 10.0f + barW, y + 10.0f);
            D2D1_RECT_F fill = D2D1::RectF(back.left, back.top, back.left + barW * fraction, back.bottom);
            renderTarget_->FillRectangle(back, evalFrameBrush_.Get());
            renderTarget_->FillRectangle(fill, bestMoveArrowBrush_.Get());
            renderTarget_->DrawRectangle(back, outlineBrush_.Get(), 1.0f);
            y += 16.0f;
        }

        auto buildLine = [&](const wchar_t* side, const int* counts) {
            std::wostringstream out;
            out << side
                << L": Br " << counts[0]
                << L"  Perf " << counts[1]
                << L"  Best " << counts[2]
                << L"  Ex " << counts[3]
                << L"  Ok " << counts[4]
                << L"  Op " << counts[5]
                << L"  ?! " << counts[6]
                << L"  ?? " << counts[7]
                << L"  ??? " << counts[8];
            return out.str();
            };

        auto addQualityHitsForLine = [&](const std::wstring& line, PieceColor side, float lineY) {
            struct LabelKind { const wchar_t* text; MoveQualityKind kind; };
            const LabelKind labels[] = {
                { L"Br", MoveQualityKind::Brilliant },
                { L"Perf", MoveQualityKind::Great },
                { L"Best", MoveQualityKind::Best },
                { L"Ex", MoveQualityKind::Excellent },
                { L"Ok", MoveQualityKind::Good },
                { L"Op", MoveQualityKind::ByTheBook },
                { L"?!", MoveQualityKind::Inaccuracy },
                { L" ???", MoveQualityKind::Blunder },
                { L" ??", MoveQualityKind::Mistake }
            };

            const float charW = 6.7f;
            for (const LabelKind& label : labels)
            {
                std::wstring needle(label.text);
                size_t at = line.find(needle);
                if (at == std::wstring::npos)
                    continue;

                if (!needle.empty() && needle[0] == L' ')
                    ++at;

                const float left = panel.left + 10.0f + static_cast<float>(at) * charW - 5.0f;
                const float right = left + std::max(22.0f, static_cast<float>(wcslen(label.text)) * charW + 10.0f);
                QualityStatHit hit{};
                hit.rect = D2D1::RectF(left, lineY, right, lineY + 16.0f);
                hit.kind = label.kind;
                hit.side = side;
                qualityStatHits_.push_back(hit);
            }
            };

        const std::wstring whiteLine = buildLine(L"White", whiteQualityCounts_);
        D2D1_RECT_F whiteRect = D2D1::RectF(panel.left + 10.0f, y, panel.right - 10.0f, y + 16.0f);
        renderTarget_->DrawTextW(whiteLine.c_str(), static_cast<UINT32>(whiteLine.size()), lineFormat.Get(), whiteRect, debugTextBrush_.Get());
        addQualityHitsForLine(whiteLine, PieceColor::White, y);
        y += 17.0f;

        const std::wstring blackLine = buildLine(L"Black", blackQualityCounts_);
        D2D1_RECT_F blackRect = D2D1::RectF(panel.left + 10.0f, y, panel.right - 10.0f, y + 16.0f);
        renderTarget_->DrawTextW(blackLine.c_str(), static_cast<UINT32>(blackLine.size()), lineFormat.Get(), blackRect, debugTextBrush_.Get());
        addQualityHitsForLine(blackLine, PieceColor::Black, y);
        y += 18.0f;

        if (gameAccuracyReady_ || HasAnyAccuracyLossData())
        {
            auto buildAccuracyLine = [&](const wchar_t* side, double accuracy, int elo, double avgLoss) {
                std::wostringstream out;
                out << side << L" acc "
                    << std::fixed << std::setprecision(1) << accuracy
                    << L"%  loss "
                    << std::fixed << std::setprecision(1) << avgLoss
                    << L"cp  Elo~" << elo;
                return out.str();
                };

            const std::wstring accuracyTitle = gameAccuracyReady_
                ? L"Accuracy / estimated Elo"
                : L"Accuracy / estimated Elo (calculating)";
            D2D1_RECT_F accTitleRect = D2D1::RectF(panel.left + 10.0f, y, panel.right - 10.0f, y + 16.0f);
            renderTarget_->DrawTextW(accuracyTitle.c_str(), static_cast<UINT32>(accuracyTitle.size()), lineFormat.Get(), accTitleRect, uiTextBrush_.Get());
            y += 17.0f;

            const std::wstring whiteAccuracy = buildAccuracyLine(L"White", whiteAccuracyPercent_, whiteEstimatedElo_, whiteAverageLossCp_);
            D2D1_RECT_F whiteAccRect = D2D1::RectF(panel.left + 10.0f, y, panel.right - 10.0f, y + 16.0f);
            renderTarget_->DrawTextW(whiteAccuracy.c_str(), static_cast<UINT32>(whiteAccuracy.size()), lineFormat.Get(), whiteAccRect, debugTextBrush_.Get());
            y += 17.0f;

            const std::wstring blackAccuracy = buildAccuracyLine(L"Black", blackAccuracyPercent_, blackEstimatedElo_, blackAverageLossCp_);
            D2D1_RECT_F blackAccRect = D2D1::RectF(panel.left + 10.0f, y, panel.right - 10.0f, y + 16.0f);
            renderTarget_->DrawTextW(blackAccuracy.c_str(), static_cast<UINT32>(blackAccuracy.size()), lineFormat.Get(), blackAccRect, debugTextBrush_.Get());
            y += 22.0f;
        }
        else
        {
            const std::wstring waiting = L"Accuracy/Elo: run full move evaluation";
            D2D1_RECT_F waitRect = D2D1::RectF(panel.left + 10.0f, y, panel.right - 10.0f, y + 16.0f);
            renderTarget_->DrawTextW(waiting.c_str(), static_cast<UINT32>(waiting.size()), lineFormat.Get(), waitRect, debugTextBrush_.Get());
            y += 21.0f;
        }
    }

    void DrawDebugLog()
    {
        D2D1_RECT_F panel = D2D1::RectF(logPanelLeft_, logPanelTop_, logPanelLeft_ + logPanelWidth_, logPanelTop_ + logPanelHeight_);
        renderTarget_->FillRectangle(panel, debugPanelBrush_.Get());
        renderTarget_->DrawRectangle(panel, outlineBrush_.Get(), 1.0f);

        ComPtr<IDWriteTextFormat> titleFormat;
        if (FAILED(dwriteFactory_->CreateTextFormat(
            L"Consolas",
            nullptr,
            DWRITE_FONT_WEIGHT_SEMI_BOLD,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            13.0f,
            L"en-us",
            titleFormat.GetAddressOf()
        )))
        {
            return;
        }

        titleFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        titleFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);

        float yCursor = panel.top + 8.0f;
        DrawMoveQualityStats(panel, yCursor);

        const std::wstring title = L"Stockfish UCI debug log  (>> app, << engine)";
        D2D1_RECT_F titleRect = D2D1::RectF(panel.left + 10.0f, yCursor, panel.right - 10.0f, yCursor + 22.0f);
        renderTarget_->DrawTextW(title.c_str(), static_cast<UINT32>(title.size()), titleFormat.Get(), titleRect, uiTextBrush_.Get());

        ComPtr<IDWriteTextFormat> lineFormat;
        if (FAILED(dwriteFactory_->CreateTextFormat(
            L"Consolas",
            nullptr,
            DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            11.0f,
            L"en-us",
            lineFormat.GetAddressOf()
        )))
        {
            return;
        }

        lineFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
        lineFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
        lineFormat->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);

        float logStartY = yCursor + 26.0f;

        const std::vector<std::string> lines = g_debugLog.Snapshot();
        const float lineHeight = 15.0f;
        const int maxVisible = std::max(1, static_cast<int>((panel.bottom - logStartY - 8.0f) / lineHeight));
        const int start = std::max(0, static_cast<int>(lines.size()) - maxVisible);

        float y = logStartY;
        for (int i = start; i < static_cast<int>(lines.size()); ++i)
        {
            std::string clipped = lines[i];
            const size_t maxChars = static_cast<size_t>(std::max(24.0f, (panel.right - panel.left - 20.0f) / 6.7f));
            if (clipped.size() > maxChars)
                clipped = clipped.substr(0, maxChars > 3 ? maxChars - 3 : maxChars) + "...";

            std::wstring wide(clipped.begin(), clipped.end());
            D2D1_RECT_F lineRect = D2D1::RectF(panel.left + 10.0f, y, panel.right - 10.0f, y + lineHeight + 2.0f);
            renderTarget_->DrawTextW(wide.c_str(), static_cast<UINT32>(wide.size()), lineFormat.Get(), lineRect, debugTextBrush_.Get());
            y += lineHeight;
        }
    }

    void DrawBoard()
    {
        const Board& drawBoard = DisplayBoardForDrawing();
        const PieceColor drawTurn = DisplayTurnForDrawing();
        Square checkedKing{};
        if (IsKingInCheck(drawBoard, drawTurn))
            checkedKing = FindKing(drawBoard, drawTurn);

        ComPtr<ID2D1SolidColorBrush> variationLightBrush;
        ComPtr<ID2D1SolidColorBrush> variationDarkBrush;
        if (variationActive_)
        {
            renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x777777), variationLightBrush.GetAddressOf());
            renderTarget_->CreateSolidColorBrush(D2D1::ColorF(0x565656), variationDarkBrush.GetAddressOf());
        }

        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                const bool light = ((row + col) % 2) == 0;
                D2D1_RECT_F rect = SquareRect(row, col);
                ID2D1Brush* squareBrush = nullptr;
                if (variationActive_ && variationLightBrush.Get() && variationDarkBrush.Get())
                    squareBrush = light ? static_cast<ID2D1Brush*>(variationLightBrush.Get()) : static_cast<ID2D1Brush*>(variationDarkBrush.Get());
                else
                    squareBrush = light ? static_cast<ID2D1Brush*>(lightSquareBrush_.Get()) : static_cast<ID2D1Brush*>(darkSquareBrush_.Get());
                renderTarget_->FillRectangle(rect, squareBrush);

                Square square{ row, col };

                if (checkedKing.valid() && checkedKing == square)
                    renderTarget_->FillRectangle(rect, checkBrush_.Get());

                if (hover_.valid() && hover_ == square)
                    renderTarget_->FillRectangle(rect, hoverBrush_.Get());

                if (selected_.valid() && selected_ == square)
                    renderTarget_->FillRectangle(rect, selectedBrush_.Get());

                if (appMode_ == AppMode::NoOperation && boardEditDragging_ && boardEditDragFrom_.valid() && boardEditDragFrom_ == square)
                    renderTarget_->FillRectangle(rect, selectedBrush_.Get());

                if (appMode_ == AppMode::NoOperation && boardEditCopyActive_ && boardEditCopySource_.valid() && boardEditCopySource_ == square)
                    renderTarget_->FillRectangle(rect, selectedBrush_.Get());
            }
        }

        D2D1_RECT_F border = D2D1::RectF(boardLeft_, boardTop_, boardLeft_ + boardSize_, boardTop_ + boardSize_);
        renderTarget_->DrawRectangle(border, outlineBrush_.Get(), 2.0f);
    }

    void DrawBoardCoordinates()
    {
        ComPtr<IDWriteTextFormat> coordFormat;
        if (FAILED(dwriteFactory_->CreateTextFormat(
            L"Segoe UI",
            nullptr,
            DWRITE_FONT_WEIGHT_BOLD,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            std::max(10.0f, squareSize_ * 0.17f),
            L"en-us",
            coordFormat.GetAddressOf()
        )))
        {
            return;
        }

        coordFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        coordFormat->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

        const float oldOpacity = uiTextBrush_ ? uiTextBrush_->GetOpacity() : 1.0f;
        if (uiTextBrush_)
            uiTextBrush_->SetOpacity(0.78f);

        for (int displayCol = 0; displayCol < 8; ++displayCol)
        {
            const int boardCol = DisplayToBoardCol(displayCol);
            const wchar_t file = static_cast<wchar_t>(L'a' + boardCol);
            const float left = boardLeft_ + static_cast<float>(displayCol) * squareSize_;
            D2D1_RECT_F rect = D2D1::RectF(
                left,
                boardTop_ + boardSize_ - squareSize_ * 0.24f,
                left + squareSize_,
                boardTop_ + boardSize_
            );

            DrawTextOffset(&file, coordFormat.Get(), rect, outlineBrush_.Get(), -1.0f, 0.0f);
            DrawTextOffset(&file, coordFormat.Get(), rect, outlineBrush_.Get(), 1.0f, 0.0f);
            DrawTextOffset(&file, coordFormat.Get(), rect, outlineBrush_.Get(), 0.0f, -1.0f);
            DrawTextOffset(&file, coordFormat.Get(), rect, outlineBrush_.Get(), 0.0f, 1.0f);
            renderTarget_->DrawTextW(&file, 1, coordFormat.Get(), rect, uiTextBrush_.Get());
        }

        coordFormat->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);

        for (int displayRow = 0; displayRow < 8; ++displayRow)
        {
            const int boardRow = DisplayToBoardRow(displayRow);
            const wchar_t rank = static_cast<wchar_t>(L'8' - boardRow);
            const float top = boardTop_ + static_cast<float>(displayRow) * squareSize_;
            D2D1_RECT_F rect = D2D1::RectF(
                boardLeft_ + squareSize_ * 0.06f,
                top,
                boardLeft_ + squareSize_ * 0.28f,
                top + squareSize_ * 0.26f
            );

            DrawTextOffset(&rank, coordFormat.Get(), rect, outlineBrush_.Get(), -1.0f, 0.0f);
            DrawTextOffset(&rank, coordFormat.Get(), rect, outlineBrush_.Get(), 1.0f, 0.0f);
            DrawTextOffset(&rank, coordFormat.Get(), rect, outlineBrush_.Get(), 0.0f, -1.0f);
            DrawTextOffset(&rank, coordFormat.Get(), rect, outlineBrush_.Get(), 0.0f, 1.0f);
            renderTarget_->DrawTextW(&rank, 1, coordFormat.Get(), rect, uiTextBrush_.Get());
        }

        if (uiTextBrush_)
            uiTextBrush_->SetOpacity(oldOpacity);
    }

    bool GetDisplayedLastMoveSquares(Square& from, Square& to) const
    {
        if (variationActive_)
        {
            if (!variationLastMoveFromSquare_.valid() || !variationLastMoveSquare_.valid())
                return false;
            from = variationLastMoveFromSquare_;
            to = variationLastMoveSquare_;
            return true;
        }

        if (IsViewingHistory())
        {
            if (viewedPly_ <= 0 || viewedPly_ > static_cast<int>(history_.size()))
                return false;

            const MoveRecord& record = history_[static_cast<size_t>(viewedPly_ - 1)];
            if (!record.from.valid() || !record.to.valid())
                return false;

            from = record.from;
            to = record.to;
            return true;
        }

        if (!lastMoveFromSquare_.valid() || !lastMoveToSquare_.valid())
            return false;

        from = lastMoveFromSquare_;
        to = lastMoveToSquare_;
        return true;
    }

    void DrawLastMoveHighlights()
    {
        Square from{};
        Square to{};
        if (!GetDisplayedLastMoveSquares(from, to))
            return;

        renderTarget_->FillRectangle(SquareRect(from.row, from.col), lastMoveHighlightBrush_.Get());
        renderTarget_->FillRectangle(SquareRect(to.row, to.col), lastMoveHighlightBrush_.Get());
    }

    void DrawPremoveHighlights()
    {
        if (!pendingPremoveActive_ || !pendingPremoveMove_.from.valid() || !pendingPremoveMove_.to.valid())
            return;

        renderTarget_->FillRectangle(SquareRect(pendingPremoveMove_.from.row, pendingPremoveMove_.from.col), premoveHighlightBrush_.Get());
        renderTarget_->FillRectangle(SquareRect(pendingPremoveMove_.to.row, pendingPremoveMove_.to.col), premoveHighlightBrush_.Get());
    }

    void DrawMoveHints()
    {
        for (const Move& move : selectedMoves_)
        {
            D2D1_RECT_F rect = SquareRect(move.to.row, move.to.col);
            const float cx = (rect.left + rect.right) * 0.5f;
            const float cy = (rect.top + rect.bottom) * 0.5f;
            const bool capture = move.enPassant || DisplayBoardForDrawing()[move.to.row][move.to.col].type != PieceType::None;

            if (capture)
            {
                const float margin = squareSize_ * 0.10f;
                D2D1_ELLIPSE ring = D2D1::Ellipse(D2D1::Point2F(cx, cy), squareSize_ * 0.5f - margin, squareSize_ * 0.5f - margin);
                renderTarget_->DrawEllipse(ring, legalCaptureBrush_.Get(), std::max(3.0f, squareSize_ * 0.045f));
            }
            else
            {
                D2D1_ELLIPSE dot = D2D1::Ellipse(D2D1::Point2F(cx, cy), squareSize_ * 0.13f, squareSize_ * 0.13f);
                renderTarget_->FillEllipse(dot, legalMoveBrush_.Get());
            }
        }
    }

    void DrawBestMoveArrow()
    {
        if (IsViewingHistory())
        {
            if (viewedPly_ <= 0 || viewedPly_ > static_cast<int>(history_.size()))
                return;

            const MoveRecord& record = history_[static_cast<size_t>(viewedPly_ - 1)];
            if (record.hasSuggestedArrow && record.suggestedArrowFrom.valid() && record.suggestedArrowTo.valid())
                DrawSingleBestMoveArrow(record.suggestedArrowFrom, record.suggestedArrowTo, D2D1::ColorF(0xFFB300, 0.88f));
            return;
        }

        if (!history_.empty())
        {
            const MoveRecord& latest = history_.back();
            if (latest.hasSuggestedArrow && latest.suggestedArrowFrom.valid() && latest.suggestedArrowTo.valid())
                DrawSingleBestMoveArrow(latest.suggestedArrowFrom, latest.suggestedArrowTo, D2D1::ColorF(0xFFB300, 0.88f));
        }

        if (appMode_ != AppMode::AnalyzePosition && appMode_ != AppMode::RemotePlay)
            return;

        // In analysis/remote-eval mode we calculate the real side-to-move best arrow.
        if (analysisWhiteArrowFrom_.valid() && analysisWhiteArrowTo_.valid())
            DrawSingleBestMoveArrow(analysisWhiteArrowFrom_, analysisWhiteArrowTo_, D2D1::ColorF(0x2ECC71, 0.84f));

        if (analysisBlackArrowFrom_.valid() && analysisBlackArrowTo_.valid())
            DrawSingleBestMoveArrow(analysisBlackArrowFrom_, analysisBlackArrowTo_, D2D1::ColorF(0x9C27B0, 0.84f));
    }

    void DrawSingleBestMoveArrow(Square fromSquare, Square toSquare, D2D1_COLOR_F color)
    {
        D2D1_RECT_F fromRect = SquareRect(fromSquare.row, fromSquare.col);
        D2D1_RECT_F toRect = SquareRect(toSquare.row, toSquare.col);
        const D2D1_POINT_2F from = D2D1::Point2F((fromRect.left + fromRect.right) * 0.5f, (fromRect.top + fromRect.bottom) * 0.5f);
        const D2D1_POINT_2F to = D2D1::Point2F((toRect.left + toRect.right) * 0.5f, (toRect.top + toRect.bottom) * 0.5f);

        const float dx = to.x - from.x;
        const float dy = to.y - from.y;
        const float len = std::sqrt(dx * dx + dy * dy);
        if (len < 1.0f)
            return;

        const float ux = dx / len;
        const float uy = dy / len;
        const float shrink = squareSize_ * 0.12f;
        const D2D1_POINT_2F start = D2D1::Point2F(from.x + ux * shrink, from.y + uy * shrink);
        const D2D1_POINT_2F tip = D2D1::Point2F(to.x - ux * shrink, to.y - uy * shrink);

        const float stroke = std::max(5.0f, squareSize_ * 0.085f);
        const float head = std::max(17.0f, squareSize_ * 0.24f);
        const float wing = std::max(10.0f, squareSize_ * 0.13f);
        const float px = -uy;
        const float py = ux;

        // Stop the rectangle/shaft before the triangle's base so the arrowhead sits farther
        // forward instead of being swallowed by the shaft.
        const D2D1_POINT_2F shaftEnd = D2D1::Point2F(tip.x - ux * head * 0.72f, tip.y - uy * head * 0.72f);

        bestMoveArrowBrush_->SetColor(color);
        renderTarget_->DrawLine(start, shaftEnd, bestMoveArrowBrush_.Get(), stroke);

        D2D1_POINT_2F p1 = tip;
        D2D1_POINT_2F p2 = D2D1::Point2F(tip.x - ux * head + px * wing, tip.y - uy * head + py * wing);
        D2D1_POINT_2F p3 = D2D1::Point2F(tip.x - ux * head - px * wing, tip.y - uy * head - py * wing);

        ComPtr<ID2D1PathGeometry> geometry;
        if (FAILED(d2dFactory_->CreatePathGeometry(geometry.GetAddressOf())))
            return;

        ComPtr<ID2D1GeometrySink> sink;
        if (FAILED(geometry->Open(sink.GetAddressOf())))
            return;

        sink->BeginFigure(p1, D2D1_FIGURE_BEGIN_FILLED);
        sink->AddLine(p2);
        sink->AddLine(p3);
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        sink->Close();

        renderTarget_->FillGeometry(geometry.Get(), bestMoveArrowBrush_.Get());
    }

    void DrawLastMoveBadge()
    {
        Square badgeSquare{};
        MoveQualityKind badgeKind = MoveQualityKind::None;
        bool badgeTopMove = false;
        if (!GetDisplayedMoveBadge(badgeSquare, badgeKind, badgeTopMove))
            return;

        D2D1_RECT_F squareRect = SquareRect(badgeSquare.row, badgeSquare.col);
        const float size = std::max(18.0f, squareSize_ * 0.32f);
        const float margin = std::max(4.0f, squareSize_ * 0.05f);
        const float left = squareRect.right - margin - size;
        const float top = squareRect.top + margin;
        D2D1_RECT_F iconRect = D2D1::RectF(left, top, left + size, top + size);

        if (ID2D1Bitmap* icon = QualityIconForMoveQuality(badgeKind, badgeTopMove))
        {
            renderTarget_->DrawBitmap(icon, iconRect, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
            return;
        }

        // Fallback to text markers if an icon is missing.
        const std::wstring marker = MarkerTextForMoveQuality(badgeKind, badgeTopMove);
        if (marker.empty())
            return;

        const float rx = size * 0.50f;
        const float ry = size * 0.50f;
        const float cx = left + rx;
        const float cy = top + ry;

        badgeFillBrush_->SetColor(BadgeColorForMoveQuality(badgeKind, badgeTopMove));
        D2D1_ELLIPSE bubble = D2D1::Ellipse(D2D1::Point2F(cx, cy), rx, ry);
        renderTarget_->FillEllipse(bubble, badgeFillBrush_.Get());
        renderTarget_->DrawEllipse(bubble, outlineBrush_.Get(), 1.0f);

        ID2D1Brush* textBrush = UseDarkBadgeText(badgeKind) ? static_cast<ID2D1Brush*>(badgeTextDarkBrush_.Get()) : static_cast<ID2D1Brush*>(badgeTextLightBrush_.Get());
        const float fontSize = std::max(9.0f, size * 0.42f);
        ComPtr<IDWriteTextFormat> format;
        if (FAILED(dwriteFactory_->CreateTextFormat(
            L"Segoe UI",
            nullptr,
            DWRITE_FONT_WEIGHT_BOLD,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            fontSize,
            L"en-us",
            format.GetAddressOf()
        )))
        {
            return;
        }

        format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        renderTarget_->DrawTextW(marker.c_str(), static_cast<UINT32>(marker.size()), format.Get(), iconRect, textBrush);
    }

    void DrawPieces()
    {
        const float fontSize = squareSize_ * 0.74f;

        ComPtr<IDWriteTextFormat> format;
        if (FAILED(dwriteFactory_->CreateTextFormat(
            L"Segoe UI Symbol",
            nullptr,
            DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            fontSize,
            L"en-us",
            format.GetAddressOf()
        )))
        {
            return;
        }

        format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                if (!IsViewingHistory())
                {
                    if (playableDragging_ && playableDragFrom_.valid() && playableDragFrom_ == Square{ row, col })
                        continue;
                    if (boardEditDragging_ && boardEditDragFrom_.valid() && boardEditDragFrom_ == Square{ row, col })
                        continue;
                }

                const Piece& piece = DisplayBoardForDrawing()[row][col];
                if (piece.type == PieceType::None)
                    continue;

                D2D1_RECT_F rect = SquareRect(row, col);

                if (ID2D1Bitmap* icon = PieceIconForPiece(piece))
                {
                    const float pad = squareSize_ * 0.09f;
                    D2D1_RECT_F iconRect = D2D1::RectF(rect.left + pad, rect.top + pad, rect.right - pad, rect.bottom - pad);
                    renderTarget_->DrawBitmap(icon, iconRect, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
                    continue;
                }

                const wchar_t* glyph = PieceGlyph(piece);
                if (!glyph)
                    continue;

                DrawTextOffset(glyph, format.Get(), rect, outlineBrush_.Get(), -1.5f, 0.0f);
                DrawTextOffset(glyph, format.Get(), rect, outlineBrush_.Get(), 1.5f, 0.0f);
                DrawTextOffset(glyph, format.Get(), rect, outlineBrush_.Get(), 0.0f, -1.5f);
                DrawTextOffset(glyph, format.Get(), rect, outlineBrush_.Get(), 0.0f, 1.5f);

                renderTarget_->DrawTextW(glyph, 1, format.Get(), rect, piece.color == PieceColor::White ? whitePieceBrush_.Get() : blackPieceBrush_.Get());
            }
        }
    }

    void DrawDraggedPiece()
    {
        if (IsViewingHistory())
            return;

        Piece piece{};
        float centerX = 0.0f;
        float centerY = 0.0f;

        if (boardEditCopyActive_ && boardEditCopyPiece_.type != PieceType::None)
        {
            piece = boardEditCopyPiece_;
            centerX = boardEditCopyX_;
            centerY = boardEditCopyY_;
        }
        else if (playableDragging_ && playableDragFrom_.valid())
        {
            piece = playableDragPiece_;
            centerX = playableDragX_;
            centerY = playableDragY_;
        }
        else if (boardEditDragging_ && boardEditDragFrom_.valid())
        {
            piece = boardEditDragPiece_;
            centerX = boardEditDragX_;
            centerY = boardEditDragY_;
        }
        else
        {
            return;
        }

        if (piece.type == PieceType::None)
            return;

        const float half = squareSize_ * 0.5f;
        D2D1_RECT_F rect = D2D1::RectF(
            centerX - half,
            centerY - half,
            centerX + half,
            centerY + half
        );

        constexpr float dragOpacity = 0.70f;

        if (ID2D1Bitmap* icon = PieceIconForPiece(piece))
        {
            const float pad = squareSize_ * 0.09f;
            D2D1_RECT_F iconRect = D2D1::RectF(rect.left + pad, rect.top + pad, rect.right - pad, rect.bottom - pad);
            renderTarget_->DrawBitmap(icon, iconRect, dragOpacity, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
            return;
        }

        ComPtr<IDWriteTextFormat> format;
        if (FAILED(dwriteFactory_->CreateTextFormat(
            L"Segoe UI Symbol",
            nullptr,
            DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            squareSize_ * 0.74f,
            L"en-us",
            format.GetAddressOf()
        )))
        {
            return;
        }

        format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

        const wchar_t* glyph = PieceGlyph(piece);
        if (!glyph)
            return;

        ID2D1SolidColorBrush* pieceBrush = piece.color == PieceColor::White ? whitePieceBrush_.Get() : blackPieceBrush_.Get();
        const float oldPieceOpacity = pieceBrush ? pieceBrush->GetOpacity() : 1.0f;
        const float oldOutlineOpacity = outlineBrush_ ? outlineBrush_->GetOpacity() : 1.0f;

        if (pieceBrush)
            pieceBrush->SetOpacity(dragOpacity);
        if (outlineBrush_)
            outlineBrush_->SetOpacity(dragOpacity);

        DrawTextOffset(glyph, format.Get(), rect, outlineBrush_.Get(), -1.5f, 0.0f);
        DrawTextOffset(glyph, format.Get(), rect, outlineBrush_.Get(), 1.5f, 0.0f);
        DrawTextOffset(glyph, format.Get(), rect, outlineBrush_.Get(), 0.0f, -1.5f);
        DrawTextOffset(glyph, format.Get(), rect, outlineBrush_.Get(), 0.0f, 1.5f);
        renderTarget_->DrawTextW(glyph, 1, format.Get(), rect, pieceBrush);

        if (pieceBrush)
            pieceBrush->SetOpacity(oldPieceOpacity);
        if (outlineBrush_)
            outlineBrush_->SetOpacity(oldOutlineOpacity);
    }

    void DrawTextOffset(const wchar_t* text, IDWriteTextFormat* format, D2D1_RECT_F rect, ID2D1Brush* brush, float dx, float dy)
    {
        rect.left += dx;
        rect.right += dx;
        rect.top += dy;
        rect.bottom += dy;
        renderTarget_->DrawTextW(text, 1, format, rect, brush);
    }

    int BoardToDisplayRow(int row) const
    {
        return playerColor_ == PieceColor::Black ? 7 - row : row;
    }

    int BoardToDisplayCol(int col) const
    {
        return playerColor_ == PieceColor::Black ? 7 - col : col;
    }

    int DisplayToBoardRow(int row) const
    {
        return playerColor_ == PieceColor::Black ? 7 - row : row;
    }

    int DisplayToBoardCol(int col) const
    {
        return playerColor_ == PieceColor::Black ? 7 - col : col;
    }

    D2D1_RECT_F SquareRect(int row, int col) const
    {
        const int displayRow = BoardToDisplayRow(row);
        const int displayCol = BoardToDisplayCol(col);
        const float x = boardLeft_ + static_cast<float>(displayCol) * squareSize_;
        const float y = boardTop_ + static_cast<float>(displayRow) * squareSize_;
        return D2D1::RectF(x, y, x + squareSize_, y + squareSize_);
    }

    Square PointToSquare(float x, float y) const
    {
        if (x < boardLeft_ || y < boardTop_ || x >= boardLeft_ + boardSize_ || y >= boardTop_ + boardSize_)
            return {};

        int displayCol = static_cast<int>((x - boardLeft_) / squareSize_);
        int displayRow = static_cast<int>((y - boardTop_) / squareSize_);
        return Square{ DisplayToBoardRow(displayRow), DisplayToBoardCol(displayCol) };
    }

    static bool PointInD2DRect(float x, float y, const D2D1_RECT_F& rect)
    {
        return x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom;
    }

    static PieceType PromotionPieceForPickerIndex(int index)
    {
        switch (index)
        {
        case 0: return PieceType::Queen;
        case 1: return PieceType::Knight;
        case 2: return PieceType::Rook;
        case 3: return PieceType::Bishop;
        default: return PieceType::None;
        }
    }

    bool IsHumanPromotionChoiceMove(const Move& move) const
    {
        if (move.promotion == PieceType::None)
            return false;

        if (!move.from.valid() || !move.to.valid())
            return false;

        const Piece& moving = board_[move.from.row][move.from.col];
        return moving.type == PieceType::Pawn &&
            moving.color == currentTurn_ &&
            (move.to.row == 0 || move.to.row == 7);
    }

    D2D1_RECT_F PromotionPickerRectForIndex(int index) const
    {
        if (!pendingPromotionActive_ || !pendingPromotionMove_.to.valid())
            return D2D1::RectF(0.0f, 0.0f, 0.0f, 0.0f);

        const D2D1_RECT_F dest = SquareRect(pendingPromotionMove_.to.row, pendingPromotionMove_.to.col);
        const float top = dest.top + static_cast<float>(index) * squareSize_;
        return D2D1::RectF(dest.left, top, dest.right, top + squareSize_);
    }

    void BeginPromotionChoice(const Move& move)
    {
        pendingPromotionActive_ = true;
        pendingPromotionMove_ = move;
        pendingPromotionMove_.promotion = PieceType::None;

        const Piece& moving = board_[move.from.row][move.from.col];
        pendingPromotionColor_ = moving.color;

        selected_ = move.from;
        selectedMoves_.clear();

        engineStatusText_ = L"Select promotion piece: queen, knight, rook, or bishop.";
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void ClearPendingPromotionChoice()
    {
        pendingPromotionActive_ = false;
        pendingPromotionMove_ = Move{};
        pendingPromotionColor_ = PieceColor::None;
    }

    void ApplyHumanChosenMove(const Move& chosen)
    {
        const std::string beforeFen = BuildFen();
        const PieceColor mover = currentTurn_;
        const int materialBefore = MaterialScoreFor(mover);
        const std::string uci = MoveToUci(chosen);
        const bool wasCapture = chosen.enPassant || board_[chosen.to.row][chosen.to.col].type != PieceType::None;

        if (appMode_ == AppMode::RemotePlay)
        {
            if (!BeginRemoteLocalMove(uci, beforeFen))
            {
                PlayInvalidSound();
                engineStatusText_ = HasRemoteMoveInFlight()
                    ? L"Remote Play: waiting for extension to apply the previous move."
                    : L"Remote Play: waiting for extension connection.";
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }

            // Do not mutate the DirectX board yet. The browser is the source
            // of truth in Remote Play. /moveApplied will apply the confirmed
            // promotion/move and flip currentTurn_ exactly once.
            ClearSelection();
            engineStatusText_ = L"Remote Play move sent to extension; waiting for browser confirmation.";
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        MakeMove(chosen);
        PlayMoveSound(wasCapture);
        const std::string afterFen = BuildFen();
        const int materialAfter = MaterialScoreFor(mover);
        ClearSelection();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
        const int historyIndex = static_cast<int>(history_.size()) - 1;

        const bool wantsMoveReview = WantsMoveReviewAnalysis();
        if (wantsMoveReview)
            StartMoveAnalysis(beforeFen, afterFen, mover, uci, materialBefore, materialAfter, historyIndex);

        if (appMode_ == AppMode::AnalyzePosition && !wantsMoveReview)
        {
            // A manual move changes the live position. If move review is off, launch one
            // live current-position analysis. If move review is on, StartMoveAnalysis()
            // already evaluates the after-position and updates the eval bar/arrow.
            analysisLineTexts_.clear();
            analysisLinePvs_.clear();
            analysisArrowFrom_ = {};
            analysisArrowTo_ = {};
            analysisWhiteArrowFrom_ = {};
            analysisWhiteArrowTo_ = {};
            analysisBlackArrowFrom_ = {};
            analysisBlackArrowTo_ = {};
            StartPositionAnalysis(afterFen);
        }

        MaybeStartEngineMove();
    }

    bool HandlePromotionPickerClick(float x, float y)
    {
        if (!pendingPromotionActive_)
            return false;

        for (int i = 0; i < 4; ++i)
        {
            const D2D1_RECT_F rect = PromotionPickerRectForIndex(i);
            if (!PointInD2DRect(x, y, rect))
                continue;

            Move move = pendingPromotionMove_;
            move.promotion = PromotionPieceForPickerIndex(i);
            ClearPendingPromotionChoice();
            ClearSelection();

            if (move.promotion == PieceType::None)
            {
                PlayInvalidSound();
                return true;
            }

            if (variationActive_)
                ApplyVariationChosenMove(move);
            else
                ApplyHumanChosenMove(move);
            return true;
        }

        PlayInvalidSound();
        engineStatusText_ = L"Choose a promotion piece from the promotion popup.";
        InvalidateRect(hwnd_, nullptr, FALSE);
        return true;
    }

    void DrawPromotionPicker()
    {
        if (!pendingPromotionActive_ || !pendingPromotionMove_.to.valid())
            return;

        ComPtr<IDWriteTextFormat> format;
        if (FAILED(dwriteFactory_->CreateTextFormat(
            L"Segoe UI Symbol",
            nullptr,
            DWRITE_FONT_WEIGHT_NORMAL,
            DWRITE_FONT_STYLE_NORMAL,
            DWRITE_FONT_STRETCH_NORMAL,
            std::max(22.0f, squareSize_ * 0.62f),
            L"en-us",
            format.GetAddressOf()
        )))
        {
            return;
        }

        format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
        format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

        for (int i = 0; i < 4; ++i)
        {
            const PieceType type = PromotionPieceForPickerIndex(i);
            if (type == PieceType::None)
                continue;

            const Piece piece{ type, pendingPromotionColor_ == PieceColor::Black ? PieceColor::Black : PieceColor::White };
            const D2D1_RECT_F rect = PromotionPickerRectForIndex(i);

            renderTarget_->FillRectangle(rect, evalLabelBackgroundBrush_.Get());
            renderTarget_->DrawRectangle(rect, outlineBrush_.Get(), std::max(1.5f, squareSize_ * 0.025f));

            if (ID2D1Bitmap* icon = PieceIconForPiece(piece))
            {
                const float pad = squareSize_ * 0.09f;
                D2D1_RECT_F iconRect = D2D1::RectF(rect.left + pad, rect.top + pad, rect.right - pad, rect.bottom - pad);
                renderTarget_->DrawBitmap(icon, iconRect, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
                continue;
            }

            const wchar_t* glyph = PieceGlyph(piece);
            if (!glyph)
                continue;

            DrawTextOffset(glyph, format.Get(), rect, outlineBrush_.Get(), -1.5f, 0.0f);
            DrawTextOffset(glyph, format.Get(), rect, outlineBrush_.Get(), 1.5f, 0.0f);
            DrawTextOffset(glyph, format.Get(), rect, outlineBrush_.Get(), 0.0f, -1.5f);
            DrawTextOffset(glyph, format.Get(), rect, outlineBrush_.Get(), 0.0f, 1.5f);
            renderTarget_->DrawTextW(glyph, 1, format.Get(), rect, piece.color == PieceColor::White ? whitePieceBrush_.Get() : blackPieceBrush_.Get());
        }
    }

    bool IsPremoveInputWindow() const
    {
        if (gameOver_ || variationActive_ || IsViewingHistory())
            return false;

        if (appMode_ == AppMode::PlayStockfish)
            return currentTurn_ != playerColor_;

        if (appMode_ == AppMode::RemotePlay)
            return currentTurn_ != playerColor_ && !IsRemotePlayAsEngineEnabled();

        return false;
    }

    bool IsPremoveSourcePiece(Square square) const
    {
        if (!square.valid())
            return false;

        const Piece& piece = board_[square.row][square.col];
        return piece.type != PieceType::None && piece.color == playerColor_;
    }

    bool FindLegalPremoveMove(Square from, Square to, Move& outMove) const
    {
        if (!from.valid() || !to.valid())
            return false;

        const Piece& piece = board_[from.row][from.col];
        if (piece.type == PieceType::None || piece.color != playerColor_)
            return false;

        const std::vector<Move> legal = GenerateLegalMovesFrom(from);
        for (const Move& move : legal)
        {
            if (move.to == to)
            {
                outMove = move;
                return true;
            }
        }

        return false;
    }

    void ClearPendingPremove()
    {
        pendingPremoveActive_ = false;
        pendingPremoveAwaitingConfirmation_ = false;
        pendingPremoveMove_ = Move{};
        pendingPremoveColor_ = PieceColor::None;
    }

    void SetPendingPremove(const Move& move)
    {
        pendingPremoveActive_ = true;
        pendingPremoveAwaitingConfirmation_ = false;
        pendingPremoveMove_ = move;
        pendingPremoveColor_ = playerColor_;
        selected_ = move.from;
        selectedMoves_.clear();
        engineStatusText_ = L"Premove queued.";
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void BeginPremoveSelection(Square from)
    {
        if (!IsPremoveInputWindow() || !IsPremoveSourcePiece(from))
            return;

        selected_ = from;
        selectedMoves_ = GenerateLegalMovesFrom(from);
        engineStatusText_ = L"Premove source selected. Click or drag to the target square.";
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    bool HandlePremoveClick(Square clicked)
    {
        if (!IsPremoveInputWindow() || !clicked.valid())
            return false;

        if (selected_.valid() && IsPremoveSourcePiece(selected_))
        {
            Move move{};
            if (FindLegalPremoveMove(selected_, clicked, move))
            {
                SetPendingPremove(move);
                return true;
            }
        }

        if (IsPremoveSourcePiece(clicked))
        {
            BeginPremoveSelection(clicked);
            return true;
        }

        if (selected_.valid())
        {
            ClearSelection();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return true;
        }

        return false;
    }

    bool QueuePremoveFromDrag(Square destination)
    {
        if (!IsPremoveInputWindow() || !destination.valid())
            return false;

        Move move{};
        if (!FindLegalPremoveMove(playableDragFrom_, destination, move))
            return false;

        SetPendingPremove(move);
        return true;
    }

    bool TryApplyPendingPremove()
    {
        if (!pendingPremoveActive_ || pendingPremoveAwaitingConfirmation_)
            return false;

        if (currentTurn_ != playerColor_)
            return false;

        Move legalMove{};
        if (!FindLegalPremoveMove(pendingPremoveMove_.from, pendingPremoveMove_.to, legalMove))
        {
            ClearPendingPremove();
            ClearSelection();
            engineStatusText_ = L"Premove cancelled: no longer legal.";
            InvalidateRect(hwnd_, nullptr, FALSE);
            return false;
        }

        // Keep the original promotion selection if the queued move was a promotion.
        if (pendingPremoveMove_.promotion != PieceType::None)
            legalMove.promotion = pendingPremoveMove_.promotion;

        if (appMode_ == AppMode::RemotePlay)
        {
            if (!IsRemoteExtensionReady() || HasRemoteMoveInFlight())
                return false;

            const std::string beforeFen = BuildFen();
            const std::string uci = MoveToUci(legalMove);
            if (!BeginRemoteLocalMove(uci, beforeFen))
                return false;

            pendingPremoveMove_ = legalMove;
            pendingPremoveAwaitingConfirmation_ = true;
            ClearSelection();

            engineStatusText_ = L"Remote Play premove sent to extension; waiting for browser confirmation.";
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return true;
        }

        ClearPendingPremove();
        ClearSelection();
        ApplyHumanChosenMove(legalMove);
        return true;
    }

    void ClearPlayableDrag()
    {
        playableDragging_ = false;
        playableDragMoved_ = false;
        playableDragStartedWaitingForTurn_ = false;
        playableDragFrom_ = {};
        playableDragPiece_ = Piece{};
        playableDragStartX_ = 0.0f;
        playableDragStartY_ = 0.0f;
        playableDragX_ = 0.0f;
        playableDragY_ = 0.0f;
    }

    bool CanStartPlayableDragFrom(Square square) const
    {
        if (!square.valid() || appMode_ == AppMode::NoOperation || appMode_ == AppMode::EngineVsEngine || gameOver_)
            return false;
        if (pendingPromotionActive_)
            return false;
        if (IsViewingHistory() && !variationActive_)
            return false;

        const Piece& piece = board_[square.row][square.col];
        if (piece.type == PieceType::None)
            return false;

        if (appMode_ == AppMode::AnalyzePosition && variationActive_)
            return piece.color == currentTurn_;

        if (variationActive_)
            return false;

        if (appMode_ == AppMode::PlayStockfish)
            return piece.color == playerColor_;

        if (appMode_ == AppMode::RemotePlay)
            return piece.color == playerColor_ && !IsRemotePlayAsEngineEnabled();

        if (appMode_ == AppMode::AnalyzePosition)
            return piece.color == currentTurn_;

        return false;
    }

    void OnPlayableLeftDown(int x, int y)
    {
        UpdateBoardMetrics();

        if (pendingPromotionActive_)
        {
            OnLeftClick(x, y);
            return;
        }

        const Square clicked = PointToSquare(static_cast<float>(x), static_cast<float>(y));
        if (appMode_ == AppMode::AnalyzePosition && IsViewingHistory() && !variationActive_ && clicked.valid())
        {
            const Board& displayBoard = DisplayBoardForDrawing();
            const PieceColor displayTurn = DisplayTurnForDrawing();
            const Piece& displayPiece = displayBoard[clicked.row][clicked.col];
            if (displayPiece.type != PieceType::None && displayPiece.color == displayTurn)
            {
                // History review should not enter the gray what-if board just because
                // the user clicked a piece.  Start a drag using the displayed
                // historical piece, and only create the variation if a real legal
                // move is released on mouse-up.
                playableDragging_ = true;
                playableDragMoved_ = false;
                playableDragStartedWaitingForTurn_ = false;
                playableDragFrom_ = clicked;
                playableDragPiece_ = displayPiece;
                playableDragStartX_ = static_cast<float>(x);
                playableDragStartY_ = static_cast<float>(y);
                playableDragX_ = playableDragStartX_;
                playableDragY_ = playableDragStartY_;
                SetCapture(hwnd_);
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }
        }

        if (CanStartPlayableDragFrom(clicked))
        {
            playableDragging_ = true;
            playableDragMoved_ = false;
            playableDragStartedWaitingForTurn_ = board_[clicked.row][clicked.col].color != currentTurn_;
            playableDragFrom_ = clicked;
            playableDragPiece_ = board_[clicked.row][clicked.col];
            playableDragStartX_ = static_cast<float>(x);
            playableDragStartY_ = static_cast<float>(y);
            playableDragX_ = playableDragStartX_;
            playableDragY_ = playableDragStartY_;
            SetCapture(hwnd_);
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        if (HandlePremoveClick(clicked))
            return;

        OnLeftClick(x, y);
    }

    void OnPlayableMouseMove(int x, int y)
    {
        if (!playableDragging_)
            return;

        playableDragX_ = static_cast<float>(x);
        playableDragY_ = static_cast<float>(y);

        const float dx = playableDragX_ - playableDragStartX_;
        const float dy = playableDragY_ - playableDragStartY_;
        if (std::sqrt(dx * dx + dy * dy) >= std::max(4.0f, squareSize_ * 0.08f))
            playableDragMoved_ = true;
    }

    bool DragSourceStillHeld() const
    {
        if (!playableDragFrom_.valid())
            return false;

        const Piece& current = board_[playableDragFrom_.row][playableDragFrom_.col];
        return current.type == playableDragPiece_.type && current.color == playableDragPiece_.color;
    }

    bool CanCommitPlayableDrag(std::wstring& reason)
    {
        if (!DragSourceStillHeld())
        {
            reason = L"Dragged piece was captured or moved before release.";
            return false;
        }

        if (appMode_ == AppMode::PlayStockfish)
        {
            if (engineThinking_ || currentTurn_ != playerColor_)
            {
                reason = L"Release after Stockfish finishes and it is your turn.";
                return false;
            }
            return true;
        }

        if (appMode_ == AppMode::RemotePlay)
        {
            if (IsRemotePlayAsEngineEnabled())
            {
                reason = L"Remote Play: Play as Engine is enabled.";
                return false;
            }

            ClearStaleRemoteMoveIfPlayersTurn();

            if (currentTurn_ != playerColor_)
            {
                reason = L"Remote Play: keep holding and release after the opponent move is received.";
                return false;
            }

            if (!IsRemoteExtensionReady())
            {
                reason = L"Remote Play: waiting for extension init and /poll connection.";
                return false;
            }

            if (HasRemoteMoveInFlight())
            {
                reason = L"Remote Play: waiting for extension to apply the previous move.";
                return false;
            }

            return true;
        }

        if (appMode_ == AppMode::AnalyzePosition)
        {
            if (playableDragPiece_.color != currentTurn_)
            {
                reason = L"Dragged piece is not the side to move.";
                return false;
            }
            return true;
        }

        reason = L"Drag move is not allowed in this mode.";
        return false;
    }

    bool ApplyPlayableDragMove(Square destination)
    {
        if (!destination.valid())
            return false;

        if (variationActive_)
        {
            selected_ = playableDragFrom_;
            selectedMoves_ = GenerateLegalMovesFrom(playableDragFrom_);

            const Move* chosen = FindSelectedMove(destination);
            if (!chosen)
                return false;

            if (IsHumanPromotionChoiceMove(*chosen))
            {
                BeginPromotionChoice(*chosen);
                return true;
            }

            ApplyVariationChosenMove(*chosen);
            return true;
        }

        if (appMode_ == AppMode::AnalyzePosition && IsViewingHistory() && !variationActive_)
        {
            if (!BeginVariationFromViewedHistory())
                return false;

            selected_ = playableDragFrom_;
            selectedMoves_ = GenerateLegalMovesFrom(playableDragFrom_);

            const Move* chosen = FindSelectedMove(destination);
            if (!chosen)
            {
                // The user dragged a historical piece, but did not release it on a
                // legal destination.  Restore normal history review immediately so
                // an invalid drag does not leave the board gray.
                CancelVariationViewSilently();
                ClearSelection();
                PlayInvalidSound();
                return false;
            }

            if (IsHumanPromotionChoiceMove(*chosen))
            {
                BeginPromotionChoice(*chosen);
                return true;
            }

            ApplyVariationChosenMove(*chosen);
            return true;
        }

        if (IsPremoveInputWindow())
            return QueuePremoveFromDrag(destination);

        std::wstring reason;
        if (!CanCommitPlayableDrag(reason))
            return false;

        selected_ = playableDragFrom_;
        selectedMoves_ = GenerateLegalMovesFrom(playableDragFrom_);

        const Move* chosen = FindSelectedMove(destination);
        if (!chosen)
            return false;

        if (IsHumanPromotionChoiceMove(*chosen))
        {
            BeginPromotionChoice(*chosen);
            return true;
        }

        ApplyHumanChosenMove(*chosen);
        return true;
    }

    void OnPlayableLeftUp(int x, int y)
    {
        if (!playableDragging_)
            return;

        const Square source = playableDragFrom_;
        const float downX = playableDragStartX_;
        const float downY = playableDragStartY_;
        const bool moved = playableDragMoved_;
        const bool startedWaitingForTurn = playableDragStartedWaitingForTurn_;
        ReleaseCapture();

        UpdateBoardMetrics();
        const Square destination = PointToSquare(static_cast<float>(x), static_cast<float>(y));

        if (!moved || !destination.valid() || destination == source)
        {
            ClearPlayableDrag();

            // Preserve normal click-to-select behavior when this was just a click.
            // If this click happened while waiting for the opponent, use it as a
            // premove source selection instead of treating it as invalid.
            if (!startedWaitingForTurn)
                OnLeftClick(static_cast<int>(downX), static_cast<int>(downY));
            else
                BeginPremoveSelection(source);
            return;
        }

        ApplyPlayableDragMove(destination);
        ClearPlayableDrag();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void ApplyVariationChosenMove(const Move& chosen)
    {
        if (!variationActive_)
            return;

        const std::string beforeFen = BuildFen();
        const PieceColor mover = currentTurn_;
        const int materialBefore = MaterialScoreFor(mover);
        const std::string uci = MoveToUci(chosen);
        const bool wasCapture = chosen.enPassant || board_[chosen.to.row][chosen.to.col].type != PieceType::None;

        MakeMove(chosen, false);
        const std::string afterFen = BuildFen();
        const int materialAfter = MaterialScoreFor(mover);

        if (variationPly_ < static_cast<int>(variationMoves_.size()))
            variationMoves_.resize(static_cast<size_t>(std::max(0, variationPly_)));

        variationMoves_.push_back(uci);
        variationPly_ = static_cast<int>(variationMoves_.size());

        PlayMoveSound(wasCapture);
        ClearSelection();
        ApplyVariationToCurrentPly();
        StartVariationMoveAnalysis(beforeFen, afterFen, mover, uci, materialBefore, materialAfter);
    }

    void OnVariationLeftClick(int x, int y)
    {
        if (appMode_ != AppMode::AnalyzePosition)
            return;

        if (!variationActive_ && IsViewingHistory())
        {
            // A plain click while reviewing history should only select/inspect in
            // normal review mode.  Enter the gray what-if board only when the user
            // completes a real move attempt, either by drag-release or by clicking
            // a selected piece's destination.
            UpdateBoardMetrics();
            Square clicked = PointToSquare(static_cast<float>(x), static_cast<float>(y));
            if (!clicked.valid())
            {
                ClearSelection();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }

            const Board& displayBoard = DisplayBoardForDrawing();
            const PieceColor displayTurn = DisplayTurnForDrawing();
            const Piece& clickedPiece = displayBoard[clicked.row][clicked.col];

            if (!selected_.valid())
            {
                if (clickedPiece.type != PieceType::None && clickedPiece.color == displayTurn)
                {
                    selected_ = clicked;
                    selectedMoves_.clear();
                }
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }

            if (clicked == selected_)
            {
                ClearSelection();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }

            if (clickedPiece.type != PieceType::None && clickedPiece.color == displayTurn)
            {
                selected_ = clicked;
                selectedMoves_.clear();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }

            const Square source = selected_;
            if (!BeginVariationFromViewedHistory())
            {
                ClearSelection();
                PlayInvalidSound();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }

            selected_ = source;
            selectedMoves_ = GenerateLegalMovesFrom(source);
            const Move* chosen = FindSelectedMove(clicked);
            if (!chosen)
            {
                CancelVariationViewSilently();
                ClearSelection();
                PlayInvalidSound();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }

            if (IsHumanPromotionChoiceMove(*chosen))
            {
                BeginPromotionChoice(*chosen);
                return;
            }

            ApplyVariationChosenMove(*chosen);
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        if (!variationActive_)
            return;

        UpdateBoardMetrics();
        if (pendingPromotionActive_ && HandlePromotionPickerClick(static_cast<float>(x), static_cast<float>(y)))
            return;

        Square clicked = PointToSquare(static_cast<float>(x), static_cast<float>(y));
        if (!clicked.valid())
        {
            PlayInvalidSound();
            ClearSelection();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        const Piece& clickedPiece = board_[clicked.row][clicked.col];

        if (!selected_.valid())
        {
            TrySelect(clicked);
            if (!selected_.valid())
                PlayInvalidSound();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        if (clicked == selected_)
        {
            ClearSelection();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        if (clickedPiece.type != PieceType::None && clickedPiece.color == currentTurn_)
        {
            TrySelect(clicked);
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        const Move* chosen = FindSelectedMove(clicked);
        if (chosen)
        {
            if (IsHumanPromotionChoiceMove(*chosen))
            {
                BeginPromotionChoice(*chosen);
                return;
            }

            ApplyVariationChosenMove(*chosen);
            return;
        }

        if (selected_.valid())
            PlayInvalidSound();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void OnLeftClick(int x, int y)
    {
        if (appMode_ == AppMode::AnalyzePosition && (variationActive_ || IsViewingHistory()))
        {
            OnVariationLeftClick(x, y);
            return;
        }
        if (variationActive_)
            return;
        if (IsViewingHistory())
            return;
        if (appMode_ == AppMode::NoOperation)
            return;
        if (appMode_ == AppMode::EngineVsEngine)
        {
            PlayInvalidSound();
            return;
        }
        if (appMode_ == AppMode::PlayStockfish && (engineThinking_ || currentTurn_ == engineColor_))
        {
            PlayInvalidSound();
            return;
        }
        if (appMode_ == AppMode::RemotePlay && currentTurn_ != playerColor_)
        {
            PlayInvalidSound();
            engineStatusText_ = L"Remote Play: waiting for remote opponent.";
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }
        if (appMode_ == AppMode::RemotePlay)
            ClearStaleRemoteMoveIfPlayersTurn();

        if (appMode_ == AppMode::RemotePlay && !IsRemoteExtensionReady())
        {
            PlayInvalidSound();
            engineStatusText_ = L"Remote Play: waiting for extension init and /poll connection.";
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }
        if (appMode_ == AppMode::RemotePlay && HasRemoteMoveInFlight())
        {
            if (IsRemoteMoveInFlightStale())
            {
                ClearRemoteMoveInFlight();
                engineStatusText_ = L"Remote Play: stale pending move cleared; your turn is unlocked.";
            }
            else
            {
                PlayInvalidSound();
                engineStatusText_ = L"Remote Play: waiting for extension to apply the previous move.";
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }
        }
        if (appMode_ == AppMode::RemotePlay && IsRemotePlayAsEngineEnabled())
        {
            PlayInvalidSound();
            engineStatusText_ = L"Remote Play: Play as Engine is enabled.";
            MaybeStartEngineMove();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        UpdateBoardMetrics();
        if (pendingPromotionActive_ && HandlePromotionPickerClick(static_cast<float>(x), static_cast<float>(y)))
            return;

        Square clicked = PointToSquare(static_cast<float>(x), static_cast<float>(y));
        if (!clicked.valid())
        {
            PlayInvalidSound();
            ClearSelection();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        if (gameOver_)
        {
            PlayInvalidSound();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        const Piece& clickedPiece = board_[clicked.row][clicked.col];

        if (!selected_.valid())
        {
            TrySelect(clicked);
            if (!selected_.valid())
                PlayInvalidSound();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        if (clicked == selected_)
        {
            ClearSelection();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        if (clickedPiece.type != PieceType::None && clickedPiece.color == currentTurn_)
        {
            if (appMode_ == AppMode::RemotePlay && currentTurn_ != playerColor_)
            {
                engineStatusText_ = L"Remote Play: waiting for remote opponent.";
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }

            TrySelect(clicked);
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        const Move* chosen = FindSelectedMove(clicked);
        if (chosen)
        {
            if (IsHumanPromotionChoiceMove(*chosen))
            {
                BeginPromotionChoice(*chosen);
                return;
            }

            ApplyHumanChosenMove(*chosen);
            return;
        }

        if (selected_.valid())
            PlayInvalidSound();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    static Piece EditorPieceFromMenuId(int id)
    {
        switch (id)
        {
        case ID_EDIT_WHITE_KING:   return Piece{ PieceType::King, PieceColor::White };
        case ID_EDIT_WHITE_QUEEN:  return Piece{ PieceType::Queen, PieceColor::White };
        case ID_EDIT_WHITE_ROOK:   return Piece{ PieceType::Rook, PieceColor::White };
        case ID_EDIT_WHITE_BISHOP: return Piece{ PieceType::Bishop, PieceColor::White };
        case ID_EDIT_WHITE_KNIGHT: return Piece{ PieceType::Knight, PieceColor::White };
        case ID_EDIT_WHITE_PAWN:   return Piece{ PieceType::Pawn, PieceColor::White };
        case ID_EDIT_BLACK_KING:   return Piece{ PieceType::King, PieceColor::Black };
        case ID_EDIT_BLACK_QUEEN:  return Piece{ PieceType::Queen, PieceColor::Black };
        case ID_EDIT_BLACK_ROOK:   return Piece{ PieceType::Rook, PieceColor::Black };
        case ID_EDIT_BLACK_BISHOP: return Piece{ PieceType::Bishop, PieceColor::Black };
        case ID_EDIT_BLACK_KNIGHT: return Piece{ PieceType::Knight, PieceColor::Black };
        case ID_EDIT_BLACK_PAWN:   return Piece{ PieceType::Pawn, PieceColor::Black };
        default:                   return Piece{};
        }
    }

    void MarkBoardEdited(const std::wstring& message)
    {
        ++engineSearchToken_;
        ++positionAnalysisToken_;
        ++moveAnalysisToken_;
        ++pgnMoveAnalysisToken_;
        pgnFirstPassActive_ = false;
        pgnFirstPassDone_ = 0;
        pgnFirstPassTotal_ = 0;
        boardEditedPosition_ = true;
        engineThinking_ = false;
        analysisThinking_ = false;
        ClearPlayableDrag();
        ClearPendingPremove();
        currentTurn_ = PieceColor::White;
        castlingRights_ = CastlingRights{};
        enPassantTarget_ = {};
        halfmoveClock_ = 0;
        fullmoveNumber_ = 1;
        history_.clear();
        RefreshPgnPlayerNamesForNewGame();
        pgnFirstPassActive_ = false;
        pgnFirstPassDone_ = 0;
        pgnFirstPassTotal_ = 0;
        initialBoard_ = board_;
        viewedBoard_ = board_;
        viewedPly_ = -1;
        ClearSelection();
        ClearLiveMoveBadge();
        lastMoveFromSquare_ = {};
        lastMoveToSquare_ = {};
        evalText_ = L"0.00";
        evalWhiteCp_ = 0;
        evalHasMate_ = false;
        evalWhiteMate_ = 0;
        evalValid_ = false;
        analysisLineTexts_.clear();
        analysisLinePvs_.clear();
        analysisArrowFrom_ = {};
        analysisArrowTo_ = {};
        analysisWhiteArrowFrom_ = {};
        analysisWhiteArrowTo_ = {};
        analysisBlackArrowFrom_ = {};
        analysisBlackArrowTo_ = {};
        ClearMoveQualityStats();
        engineStatusText_ = message;
        UpdateMoveNavButtons();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void ClearBoardEditCopyMode(bool redraw = true)
    {
        boardEditCopyActive_ = false;
        boardEditCopySource_ = {};
        boardEditCopyPiece_ = Piece{};
        boardEditCopyX_ = 0.0f;
        boardEditCopyY_ = 0.0f;
        if (redraw && hwnd_)
            InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void OnBoardEditDoubleClick(int x, int y)
    {
        if (appMode_ != AppMode::NoOperation || IsViewingHistory())
            return;

        UpdateBoardMetrics();
        const Square clicked = PointToSquare(static_cast<float>(x), static_cast<float>(y));
        if (!clicked.valid())
            return;

        const Piece clickedPiece = board_[clicked.row][clicked.col];
        if (clickedPiece.type == PieceType::None)
            return;

        ReleaseCapture();
        boardEditDragging_ = false;
        boardEditDragFrom_ = {};
        boardEditDragPiece_ = Piece{};

        if (boardEditCopyActive_ && clicked == boardEditCopySource_ &&
            clickedPiece.type == boardEditCopyPiece_.type && clickedPiece.color == boardEditCopyPiece_.color)
        {
            ClearBoardEditCopyMode();
            engineStatusText_ = L"Board-edit copy mode cancelled.";
            UpdateGameStatus();
            return;
        }

        boardEditCopyActive_ = true;
        boardEditCopySource_ = clicked;
        boardEditCopyPiece_ = clickedPiece;
        boardEditCopyX_ = static_cast<float>(x);
        boardEditCopyY_ = static_cast<float>(y);
        engineStatusText_ = L"Board-edit copy mode active. Click squares to copy the selected piece; click the highlighted source piece to cancel.";
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void OnBoardEditLeftDown(int x, int y)
    {
        if (appMode_ != AppMode::NoOperation || IsViewingHistory())
            return;

        UpdateBoardMetrics();
        Square clicked = PointToSquare(static_cast<float>(x), static_cast<float>(y));

        if (boardEditCopyActive_)
        {
            boardEditCopyX_ = static_cast<float>(x);
            boardEditCopyY_ = static_cast<float>(y);

            if (!clicked.valid())
                return;

            const Piece clickedPiece = board_[clicked.row][clicked.col];
            if (clicked == boardEditCopySource_ &&
                clickedPiece.type == boardEditCopyPiece_.type && clickedPiece.color == boardEditCopyPiece_.color)
            {
                ClearBoardEditCopyMode(false);
                engineStatusText_ = L"Board-edit copy mode cancelled.";
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }

            const bool wasOccupied = clickedPiece.type != PieceType::None;
            board_[clicked.row][clicked.col] = boardEditCopyPiece_;
            PlayMoveSound(wasOccupied);
            MarkBoardEdited(L"Board edited by piece copy. Copy mode is still active; click the highlighted source piece to cancel.");
            return;
        }

        if (!clicked.valid() || board_[clicked.row][clicked.col].type == PieceType::None)
        {
            boardEditDragging_ = false;
            boardEditDragFrom_ = {};
            return;
        }

        boardEditDragging_ = true;
        boardEditDragFrom_ = clicked;
        boardEditDragPiece_ = board_[clicked.row][clicked.col];
        boardEditDragX_ = static_cast<float>(x);
        boardEditDragY_ = static_cast<float>(y);
        SetCapture(hwnd_);
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void OnBoardEditMouseMove(int x, int y)
    {
        if (!boardEditDragging_)
            return;

        boardEditDragX_ = static_cast<float>(x);
        boardEditDragY_ = static_cast<float>(y);
    }

    void OnBoardEditLeftUp(int x, int y)
    {
        if (!boardEditDragging_)
            return;

        ReleaseCapture();
        boardEditDragging_ = false;

        if (appMode_ != AppMode::NoOperation || IsViewingHistory())
        {
            boardEditDragFrom_ = {};
            boardEditDragPiece_ = Piece{};
            return;
        }

        UpdateBoardMetrics();
        Square destination = PointToSquare(static_cast<float>(x), static_cast<float>(y));
        Square source = boardEditDragFrom_;
        boardEditDragFrom_ = {};
        boardEditDragPiece_ = Piece{};

        if (!source.valid() || !destination.valid() || source == destination)
        {
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        const bool wasCaptureOrSwap = board_[destination.row][destination.col].type != PieceType::None;
        std::swap(board_[source.row][source.col], board_[destination.row][destination.col]);
        PlayMoveSound(wasCaptureOrSwap);
        MarkBoardEdited(L"Board edited by drag-swap. Any layout is allowed. Stockfish may reject unsupported fantasy positions, but the board will be kept.");
    }

    void OnRightClick(int x, int y)
    {
        if (appMode_ != AppMode::NoOperation || IsViewingHistory())
            return;

        ClearBoardEditCopyMode(false);
        UpdateBoardMetrics();
        Square clicked = PointToSquare(static_cast<float>(x), static_cast<float>(y));
        if (!clicked.valid())
        {
            PlayInvalidSound();
            return;
        }

        HMENU root = CreatePopupMenu();
        HMENU whiteMenu = CreatePopupMenu();
        HMENU blackMenu = CreatePopupMenu();
        if (!root || !whiteMenu || !blackMenu)
        {
            if (whiteMenu) DestroyMenu(whiteMenu);
            if (blackMenu) DestroyMenu(blackMenu);
            if (root) DestroyMenu(root);
            return;
        }

        AppendMenuW(root, MF_STRING, ID_EDIT_EMPTY, L"Delete / empty square");
        AppendMenuW(root, MF_STRING, ID_EDIT_CLEAR_BOARD, L"Clear board");
        AppendMenuW(root, MF_SEPARATOR, 0, nullptr);

        AppendMenuW(whiteMenu, MF_STRING, ID_EDIT_WHITE_KING, L"King");
        AppendMenuW(whiteMenu, MF_STRING, ID_EDIT_WHITE_QUEEN, L"Queen");
        AppendMenuW(whiteMenu, MF_STRING, ID_EDIT_WHITE_ROOK, L"Rook");
        AppendMenuW(whiteMenu, MF_STRING, ID_EDIT_WHITE_BISHOP, L"Bishop");
        AppendMenuW(whiteMenu, MF_STRING, ID_EDIT_WHITE_KNIGHT, L"Knight");
        AppendMenuW(whiteMenu, MF_STRING, ID_EDIT_WHITE_PAWN, L"Pawn");

        AppendMenuW(blackMenu, MF_STRING, ID_EDIT_BLACK_KING, L"King");
        AppendMenuW(blackMenu, MF_STRING, ID_EDIT_BLACK_QUEEN, L"Queen");
        AppendMenuW(blackMenu, MF_STRING, ID_EDIT_BLACK_ROOK, L"Rook");
        AppendMenuW(blackMenu, MF_STRING, ID_EDIT_BLACK_BISHOP, L"Bishop");
        AppendMenuW(blackMenu, MF_STRING, ID_EDIT_BLACK_KNIGHT, L"Knight");
        AppendMenuW(blackMenu, MF_STRING, ID_EDIT_BLACK_PAWN, L"Pawn");

        AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(whiteMenu), L"White piece");
        AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(blackMenu), L"Black piece");

        POINT screen{ x, y };
        ClientToScreen(hwnd_, &screen);
        const int command = TrackPopupMenu(root, TPM_RETURNCMD | TPM_RIGHTBUTTON, screen.x, screen.y, 0, hwnd_, nullptr);
        DestroyMenu(root);

        if (command == 0)
            return;

        if (command == ID_EDIT_CLEAR_BOARD)
        {
            bool hadAnyPiece = false;
            for (auto& row : board_)
            {
                for (Piece& piece : row)
                {
                    if (piece.type != PieceType::None)
                        hadAnyPiece = true;
                    piece = Piece{};
                }
            }
            PlayMoveSound(hadAnyPiece);
            MarkBoardEdited(L"Board cleared. Add pieces with right-click before playing/exporting custom PGN.");
            return;
        }

        const bool squareHadPiece = board_[clicked.row][clicked.col].type != PieceType::None;
        if (command == ID_EDIT_EMPTY)
        {
            board_[clicked.row][clicked.col] = Piece{};
            PlayMoveSound(squareHadPiece);
        }
        else
        {
            board_[clicked.row][clicked.col] = EditorPieceFromMenuId(command);
            PlayMoveSound(squareHadPiece);
        }

        MarkBoardEdited(L"Board edited. Any layout is allowed. Stockfish may reject unsupported fantasy positions, but the board will be kept.");
    }

    void TrySelect(Square square)
    {
        if (!square.valid())
            return;

        const Piece& piece = board_[square.row][square.col];
        if (piece.type == PieceType::None || piece.color != currentTurn_)
            return;

        selected_ = square;
        selectedMoves_ = GenerateLegalMovesFrom(square);
    }

    void ClearSelection()
    {
        selected_ = {};
        selectedMoves_.clear();
        ClearPendingPromotionChoice();
    }

    const Move* FindSelectedMove(Square destination) const
    {
        for (const Move& move : selectedMoves_)
        {
            if (move.to == destination)
                return &move;
        }
        return nullptr;
    }

    void ResetBoard()
    {
        ClearBoardEditCopyMode(false);
        for (auto& row : board_)
            for (auto& piece : row)
                piece = Piece{};

        board_[0][0] = { PieceType::Rook, PieceColor::Black };
        board_[0][1] = { PieceType::Knight, PieceColor::Black };
        board_[0][2] = { PieceType::Bishop, PieceColor::Black };
        board_[0][3] = { PieceType::Queen, PieceColor::Black };
        board_[0][4] = { PieceType::King, PieceColor::Black };
        board_[0][5] = { PieceType::Bishop, PieceColor::Black };
        board_[0][6] = { PieceType::Knight, PieceColor::Black };
        board_[0][7] = { PieceType::Rook, PieceColor::Black };

        for (int col = 0; col < 8; ++col)
            board_[1][col] = { PieceType::Pawn, PieceColor::Black };

        board_[7][0] = { PieceType::Rook, PieceColor::White };
        board_[7][1] = { PieceType::Knight, PieceColor::White };
        board_[7][2] = { PieceType::Bishop, PieceColor::White };
        board_[7][3] = { PieceType::Queen, PieceColor::White };
        board_[7][4] = { PieceType::King, PieceColor::White };
        board_[7][5] = { PieceType::Bishop, PieceColor::White };
        board_[7][6] = { PieceType::Knight, PieceColor::White };
        board_[7][7] = { PieceType::Rook, PieceColor::White };

        for (int col = 0; col < 8; ++col)
            board_[6][col] = { PieceType::Pawn, PieceColor::White };

        initialBoard_ = board_;
        viewedBoard_ = board_;
        viewedPly_ = -1;

        currentTurn_ = PieceColor::White;
        initialBoard_ = board_;
        viewedBoard_ = board_;
        viewedPly_ = -1;
        castlingRights_ = CastlingRights{};
        enPassantTarget_ = {};
        halfmoveClock_ = 0;
        fullmoveNumber_ = 1;
        ++pgnMoveAnalysisToken_;
        gameOver_ = false;
        ClearOptionalDrawState();
        boardEditedPosition_ = false;
        engineThinking_ = false;
        analysisThinking_ = false;
        ClearPlayableDrag();
        ClearPendingPremove();
        history_.clear();
        pgnFirstPassActive_ = false;
        pgnFirstPassDone_ = 0;
        pgnFirstPassTotal_ = 0;
        lastMoveQualityText_.clear();
        lastMoveFromSquare_ = {};
        lastMoveToSquare_ = {};
        lastMoveBadgeSquare_ = {};
        lastMoveQualityKind_ = MoveQualityKind::None;
        lastMoveWasEngineTopChoice_ = false;
        evalText_ = L"0.00";
        evalWhiteCp_ = 0;
        evalHasMate_ = false;
        evalWhiteMate_ = 0;
        evalValid_ = false;
        analysisLineTexts_.clear();
        analysisLinePvs_.clear();
        analysisArrowFrom_ = {};
        analysisArrowTo_ = {};
        analysisWhiteArrowFrom_ = {};
        analysisWhiteArrowTo_ = {};
        analysisBlackArrowFrom_ = {};
        analysisBlackArrowTo_ = {};
        ClearMoveQualityStats();
        ResetGameClockFromInput(false);
        ClearSelection();
        hover_ = {};
        UpdateMoveNavButtons();
    }

    bool IsStandardStartingBoardPosition() const
    {
        auto isPiece = [this](int row, int col, PieceType type, PieceColor color) {
            const Piece& piece = board_[row][col];
            return piece.type == type && piece.color == color;
            };

        const PieceType backRank[8] = {
            PieceType::Rook,
            PieceType::Knight,
            PieceType::Bishop,
            PieceType::Queen,
            PieceType::King,
            PieceType::Bishop,
            PieceType::Knight,
            PieceType::Rook,
        };

        for (int col = 0; col < 8; ++col)
        {
            if (!isPiece(0, col, backRank[col], PieceColor::Black))
                return false;
            if (!isPiece(1, col, PieceType::Pawn, PieceColor::Black))
                return false;
            if (!isPiece(6, col, PieceType::Pawn, PieceColor::White))
                return false;
            if (!isPiece(7, col, backRank[col], PieceColor::White))
                return false;
        }

        for (int row = 2; row <= 5; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                if (board_[row][col].type != PieceType::None ||
                    board_[row][col].color != PieceColor::None)
                    return false;
            }
        }

        return true;
    }

    void EnsureWhiteToMoveForStandardRemoteStart()
    {
        if (appMode_ == AppMode::RemotePlay &&
            history_.empty() &&
            IsStandardStartingBoardPosition() &&
            currentTurn_ != PieceColor::White)
        {
            currentTurn_ = PieceColor::White;
            enPassantTarget_ = {};
            halfmoveClock_ = 0;
            fullmoveNumber_ = 1;
            castlingRights_ = CastlingRights{};
            engineStatusText_ = L"Remote Play corrected standard starting position to White to move.";
        }
    }

    void MakeMove(const Move& move, bool recordHistory = true)
    {
        const PieceColor mover = currentTurn_;
        const Piece moving = board_[move.from.row][move.from.col];
        const Piece captured = move.enPassant ? board_[move.from.row][move.to.col] : board_[move.to.row][move.to.col];
        std::string sanPrefix;
        std::string uci;
        std::string beforeFen;
        int materialBefore = 0;
        if (recordHistory)
        {
            sanPrefix = BuildSanPrefix(move);
            uci = MoveToUci(move);
            beforeFen = BuildFen();
            materialBefore = MaterialScoreFor(mover);
        }

        ApplyMoveToBoard(board_, move);
        UpdateCastlingRightsAfterMove(move, moving, captured);

        if (moving.type == PieceType::Pawn || captured.type != PieceType::None)
            halfmoveClock_ = 0;
        else
            ++halfmoveClock_;

        enPassantTarget_ = {};
        if (moving.type == PieceType::Pawn && std::abs(move.to.row - move.from.row) == 2)
            enPassantTarget_ = Square{ (move.from.row + move.to.row) / 2, move.from.col };

        if (currentTurn_ == PieceColor::Black)
            ++fullmoveNumber_;

        currentTurn_ = Opponent(currentTurn_);

        if (recordHistory)
        {
            std::string suffix;
            const bool inCheck = IsKingInCheck(board_, currentTurn_);
            if (inCheck)
                suffix = HasAnyLegalMoves(currentTurn_) ? "+" : "#";
            MoveRecord record{};
            record.san = sanPrefix + suffix;
            record.uci = uci;
            record.mover = mover;
            record.from = move.from;
            record.to = move.to;
            lastMoveFromSquare_ = move.from;
            lastMoveToSquare_ = move.to;
            record.boardAfter = board_;
            record.turnAfter = currentTurn_;
            record.beforeFen = beforeFen;
            record.afterFen = BuildFen();
            record.materialBefore = materialBefore;
            record.materialAfter = MaterialScoreFor(mover);
            history_.push_back(record);
            const int newHistoryIndex = static_cast<int>(history_.size()) - 1;
            if (IsMoveByBookIndex(newHistoryIndex))
            {
                MoveRecord& stored = history_.back();
                stored.qualityKind = MoveQualityKind::ByTheBook;
                stored.engineTopMove = false;
                stored.hasQualityMarker = true;
                stored.qualityText = L"Opening";
            }
            RebuildMoveQualityStats();
            UpdateMoveNavButtons();
            StartGameClockIfNeeded();
            CheckEnabledDrawRulesAfterMove();
        }
    }

    void ApplyMoveToBoard(Board& board, const Move& move) const
    {
        Piece moving = board[move.from.row][move.from.col];
        board[move.from.row][move.from.col] = Piece{};

        if (move.enPassant)
            board[move.from.row][move.to.col] = Piece{};

        if (move.castleKingSide)
        {
            const int row = move.from.row;
            board[row][5] = board[row][7];
            board[row][7] = Piece{};
        }
        else if (move.castleQueenSide)
        {
            const int row = move.from.row;
            board[row][3] = board[row][0];
            board[row][0] = Piece{};
        }

        if (move.promotion != PieceType::None)
            moving.type = move.promotion;

        board[move.to.row][move.to.col] = moving;
    }

    void UpdateCastlingRightsAfterMove(const Move& move, const Piece& moving, const Piece& captured)
    {
        if (moving.type == PieceType::King)
        {
            if (moving.color == PieceColor::White)
            {
                castlingRights_.whiteKingSide = false;
                castlingRights_.whiteQueenSide = false;
            }
            else
            {
                castlingRights_.blackKingSide = false;
                castlingRights_.blackQueenSide = false;
            }
        }

        if (moving.type == PieceType::Rook)
            DisableRookCastlingRight(moving.color, move.from);

        if (captured.type == PieceType::Rook)
            DisableRookCastlingRight(captured.color, move.to);
    }

    void DisableRookCastlingRight(PieceColor color, Square rookSquare)
    {
        if (color == PieceColor::White)
        {
            if (rookSquare.row == 7 && rookSquare.col == 0)
                castlingRights_.whiteQueenSide = false;
            if (rookSquare.row == 7 && rookSquare.col == 7)
                castlingRights_.whiteKingSide = false;
        }
        else if (color == PieceColor::Black)
        {
            if (rookSquare.row == 0 && rookSquare.col == 0)
                castlingRights_.blackQueenSide = false;
            if (rookSquare.row == 0 && rookSquare.col == 7)
                castlingRights_.blackKingSide = false;
        }
    }

    void UpdateGameStatus()
    {
        if (updateGameStatusActive_)
            return;

        struct StatusGuard
        {
            bool& flag;
            explicit StatusGuard(bool& f) : flag(f) { flag = true; }
            ~StatusGuard() { flag = false; }
        } guard(updateGameStatusActive_);

        if (appMode_ == AppMode::NoOperation)
        {
            gameOver_ = false;
            statusText_ = L"Board edit: right-click to place/delete pieces, or drag pieces to swap squares. No engine/rule validation is running.";
            return;
        }

        if (!DrawsEnabled())
            ClearOptionalDrawState();
        else if (RepetitionDrawModeApplies() && !drawByRepetition_ && !drawByLoneKnight_)
            CheckEnabledDrawRulesAfterMove();

        if (drawByRepetition_)
        {
            gameOver_ = true;
            statusText_ = L"Draw by threefold repetition";
            if (repetitionDrawCount_ >= 3)
            {
                statusText_ += L" (";
                statusText_ += std::to_wstring(repetitionDrawCount_);
                statusText_ += L" repetitions)";
            }
            return;
        }

        if (drawByLoneKnight_)
        {
            gameOver_ = true;
            statusText_ = L"Draw: one side has only a king and knight";
            return;
        }

        const bool inCheck = IsKingInCheck(board_, currentTurn_);
        const bool hasMoves = HasAnyLegalMoves(currentTurn_);

        if (!hasMoves && inCheck)
        {
            gameOver_ = true;
            statusText_ = L"Checkmate: ";
            statusText_ += currentTurn_ == PieceColor::White ? L"Black wins" : L"White wins";
            return;
        }

        if (!hasMoves && !inCheck)
        {
            gameOver_ = true;
            statusText_ = L"Stalemate: draw";
            return;
        }

        gameOver_ = false;

        if (engineThinking_)
        {
            const int thinkingSlot = appMode_ == AppMode::EngineVsEngine ? EngineSlotForSide(currentTurn_) : 1;
            const bool secondaryTurn = thinkingSlot == 2;
            EngineSettings settings = secondaryTurn ? ReadSecondaryEngineSettings() : ReadPrimaryEngineSettings();
            statusText_ = secondaryTurn ? L"Secondary engine thinking" : L"Primary engine thinking";
            if (appMode_ == AppMode::EngineVsEngine)
            {
                statusText_ += L" as ";
                statusText_ += EngineSideNameForSlot(thinkingSlot);
            }
            if (settings.maximumStrength)
            {
                statusText_ += L" to depth ";
                statusText_ += std::to_wstring(settings.depth);
            }
            else
            {
                statusText_ += L" at Elo ";
                statusText_ += std::to_wstring(settings.elo);
            }
            statusText_ += L"...";
            return;
        }

        statusText_ = currentTurn_ == PieceColor::White ? L"White to move" : L"Black to move";
        if (inCheck)
            statusText_ += L" - check";

        if (appMode_ == AppMode::EngineVsEngine)
            statusText_ += L" | " + EngineSideAssignmentText();
        else if (appMode_ == AppMode::PlayStockfish)
            statusText_ += L" | Primary engine opponent";
        else if (appMode_ == AppMode::RemotePlay)
        {
            statusText_ += L" | Remote Play localhost:3000";
            statusText_ += remoteEvalEnabled_ ? L" | Client eval on" : L" | Client eval off";
        }
        else if (UseSecondaryForAnalysis())
            statusText_ += L" | Analysis: secondary engine";
        else
            statusText_ += L" | Analysis: primary engine";

        if (!engineReady_)
            statusText_ += L" | Primary not ready";
        if (!secondaryEngineReady_)
            statusText_ += L" | Secondary not ready";
    }

    std::vector<Move> GenerateLegalMovesFrom(Square from) const
    {
        thread_local int legalMoveGenerationDepth = 0;
        if (legalMoveGenerationDepth > 32)
        {
            AddDebugLogLine("!! GenerateLegalMovesFrom recursion guard tripped");
            return {};
        }

        struct LegalMoveGenerationGuard
        {
            int& depth;
            explicit LegalMoveGenerationGuard(int& d) : depth(d) { ++depth; }
            ~LegalMoveGenerationGuard() { --depth; }
        } legalGuard(legalMoveGenerationDepth);

        std::vector<Move> legal;
        if (!from.valid())
            return legal;

        const Piece piece = board_[from.row][from.col];
        if (piece.type == PieceType::None)
            return legal;

        std::vector<Move> pseudo = GeneratePseudoMovesFrom(from);
        legal.reserve(pseudo.size());

        for (const Move& move : pseudo)
        {
            Board testBoard = board_;
            ApplyMoveToBoard(testBoard, move);
            if (!IsKingInCheck(testBoard, piece.color))
                legal.push_back(move);
        }

        return legal;
    }

    bool HasAnyLegalMoves(PieceColor color) const
    {
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                if (board_[row][col].type != PieceType::None && board_[row][col].color == color)
                {
                    if (!GenerateLegalMovesFrom(Square{ row, col }).empty())
                        return true;
                }
            }
        }
        return false;
    }

    std::vector<Move> GeneratePseudoMovesFrom(Square from) const
    {
        std::vector<Move> moves;
        const Piece piece = board_[from.row][from.col];

        switch (piece.type)
        {
        case PieceType::Pawn:
            AddPawnMoves(moves, from, piece.color);
            break;
        case PieceType::Knight:
            AddKnightMoves(moves, from, piece.color);
            break;
        case PieceType::Bishop:
            AddSlidingMoves(moves, from, piece.color, bishopDirections_, 4);
            break;
        case PieceType::Rook:
            AddSlidingMoves(moves, from, piece.color, rookDirections_, 4);
            break;
        case PieceType::Queen:
            AddSlidingMoves(moves, from, piece.color, queenDirections_, 8);
            break;
        case PieceType::King:
            AddKingMoves(moves, from, piece.color);
            break;
        default:
            break;
        }

        return moves;
    }

    void AddPawnMoves(std::vector<Move>& moves, Square from, PieceColor color) const
    {
        const int dir = color == PieceColor::White ? -1 : 1;
        const int startRow = color == PieceColor::White ? 6 : 1;
        const int promotionRow = color == PieceColor::White ? 0 : 7;

        const int oneRow = from.row + dir;
        if (InBounds(oneRow, from.col) && board_[oneRow][from.col].type == PieceType::None)
        {
            AddPawnMoveWithPromotion(moves, from, Square{ oneRow, from.col }, promotionRow);

            const int twoRow = from.row + dir * 2;
            if (from.row == startRow && InBounds(twoRow, from.col) && board_[twoRow][from.col].type == PieceType::None)
                moves.push_back(Move{ from, Square{ twoRow, from.col } });
        }

        for (int dc : { -1, 1 })
        {
            const int targetRow = from.row + dir;
            const int targetCol = from.col + dc;
            if (!InBounds(targetRow, targetCol))
                continue;

            const Piece& target = board_[targetRow][targetCol];
            if (target.type != PieceType::None && target.color == Opponent(color) && target.type != PieceType::King)
                AddPawnMoveWithPromotion(moves, from, Square{ targetRow, targetCol }, promotionRow);

            if (enPassantTarget_.valid() && enPassantTarget_.row == targetRow && enPassantTarget_.col == targetCol)
            {
                const Piece& capturedPawn = board_[from.row][targetCol];
                if (capturedPawn.type == PieceType::Pawn && capturedPawn.color == Opponent(color))
                {
                    Move move{ from, Square{ targetRow, targetCol } };
                    move.enPassant = true;
                    moves.push_back(move);
                }
            }
        }
    }

    void AddPawnMoveWithPromotion(std::vector<Move>& moves, Square from, Square to, int promotionRow) const
    {
        if (to.row != promotionRow)
        {
            moves.push_back(Move{ from, to });
            return;
        }

        // Queen first, so a normal user click auto-queens. UCI parsing can still accept underpromotions from Stockfish.
        for (PieceType promotion : { PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight })
        {
            Move move{ from, to };
            move.promotion = promotion;
            moves.push_back(move);
        }
    }

    void AddKnightMoves(std::vector<Move>& moves, Square from, PieceColor color) const
    {
        static const int offsets[8][2] = {
            { -2, -1 }, { -2, 1 }, { -1, -2 }, { -1, 2 },
            { 1, -2 }, { 1, 2 }, { 2, -1 }, { 2, 1 }
        };

        for (const auto& offset : offsets)
        {
            const int row = from.row + offset[0];
            const int col = from.col + offset[1];
            if (CanMoveTo(row, col, color))
                moves.push_back(Move{ from, Square{ row, col } });
        }
    }

    void AddSlidingMoves(std::vector<Move>& moves, Square from, PieceColor color, const int directions[][2], int count) const
    {
        for (int i = 0; i < count; ++i)
        {
            int row = from.row + directions[i][0];
            int col = from.col + directions[i][1];

            while (InBounds(row, col))
            {
                const Piece& target = board_[row][col];
                if (target.type == PieceType::None)
                {
                    moves.push_back(Move{ from, Square{ row, col } });
                }
                else
                {
                    if (target.color != color && target.type != PieceType::King)
                        moves.push_back(Move{ from, Square{ row, col } });
                    break;
                }

                row += directions[i][0];
                col += directions[i][1];
            }
        }
    }

    void AddKingMoves(std::vector<Move>& moves, Square from, PieceColor color) const
    {
        for (int dr = -1; dr <= 1; ++dr)
        {
            for (int dc = -1; dc <= 1; ++dc)
            {
                if (dr == 0 && dc == 0)
                    continue;

                const int row = from.row + dr;
                const int col = from.col + dc;
                if (CanMoveTo(row, col, color))
                    moves.push_back(Move{ from, Square{ row, col } });
            }
        }

        AddCastlingMoves(moves, from, color);
    }

    void AddCastlingMoves(std::vector<Move>& moves, Square from, PieceColor color) const
    {
        const int row = color == PieceColor::White ? 7 : 0;
        if (from.row != row || from.col != 4)
            return;

        if (IsKingInCheck(board_, color))
            return;

        const PieceColor enemy = Opponent(color);

        const bool canKingSide = color == PieceColor::White ? castlingRights_.whiteKingSide : castlingRights_.blackKingSide;
        if (canKingSide &&
            board_[row][7].type == PieceType::Rook && board_[row][7].color == color &&
            board_[row][5].type == PieceType::None && board_[row][6].type == PieceType::None &&
            !IsSquareAttacked(board_, Square{ row, 5 }, enemy) &&
            !IsSquareAttacked(board_, Square{ row, 6 }, enemy))
        {
            Move move{ from, Square{ row, 6 } };
            move.castleKingSide = true;
            moves.push_back(move);
        }

        const bool canQueenSide = color == PieceColor::White ? castlingRights_.whiteQueenSide : castlingRights_.blackQueenSide;
        if (canQueenSide &&
            board_[row][0].type == PieceType::Rook && board_[row][0].color == color &&
            board_[row][1].type == PieceType::None && board_[row][2].type == PieceType::None && board_[row][3].type == PieceType::None &&
            !IsSquareAttacked(board_, Square{ row, 3 }, enemy) &&
            !IsSquareAttacked(board_, Square{ row, 2 }, enemy))
        {
            Move move{ from, Square{ row, 2 } };
            move.castleQueenSide = true;
            moves.push_back(move);
        }
    }

    bool IsKingInCheck(const Board& board, PieceColor color) const
    {
        Square king = FindKing(board, color);
        if (!king.valid())
            return true;

        return IsSquareAttacked(board, king, Opponent(color));
    }

    bool IsLegalSideToMoveForEngine(const Board& board, char sideToMove, bool strictEditedBoard) const
    {
        (void)board;
        (void)sideToMove;
        (void)strictEditedBoard;

        // Board edit mode is intentionally unrestricted. Let the editor create
        // any board state; Stockfish may still reject unsupported FENs, but the
        // app will preserve the board and restart the engine process if that happens.
        return true;
    }

    Square FindKing(const Board& board, PieceColor color) const
    {
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                const Piece& piece = board[row][col];
                if (piece.type == PieceType::King && piece.color == color)
                    return Square{ row, col };
            }
        }
        return {};
    }

    bool IsSquareAttacked(const Board& board, Square square, PieceColor byColor) const
    {
        if (!square.valid() || byColor == PieceColor::None)
            return false;

        const int pawnDir = byColor == PieceColor::White ? -1 : 1;
        const int pawnSourceRow = square.row - pawnDir;
        for (int dc : { -1, 1 })
        {
            const int pawnSourceCol = square.col + dc;
            if (InBounds(pawnSourceRow, pawnSourceCol))
            {
                const Piece& p = board[pawnSourceRow][pawnSourceCol];
                if (p.type == PieceType::Pawn && p.color == byColor)
                    return true;
            }
        }

        static const int knightOffsets[8][2] = {
            { -2, -1 }, { -2, 1 }, { -1, -2 }, { -1, 2 },
            { 1, -2 }, { 1, 2 }, { 2, -1 }, { 2, 1 }
        };
        for (const auto& offset : knightOffsets)
        {
            const int row = square.row + offset[0];
            const int col = square.col + offset[1];
            if (InBounds(row, col))
            {
                const Piece& p = board[row][col];
                if (p.type == PieceType::Knight && p.color == byColor)
                    return true;
            }
        }

        if (IsAttackedBySlider(board, square, byColor, bishopDirections_, 4, PieceType::Bishop, PieceType::Queen))
            return true;

        if (IsAttackedBySlider(board, square, byColor, rookDirections_, 4, PieceType::Rook, PieceType::Queen))
            return true;

        for (int dr = -1; dr <= 1; ++dr)
        {
            for (int dc = -1; dc <= 1; ++dc)
            {
                if (dr == 0 && dc == 0)
                    continue;

                const int row = square.row + dr;
                const int col = square.col + dc;
                if (InBounds(row, col))
                {
                    const Piece& p = board[row][col];
                    if (p.type == PieceType::King && p.color == byColor)
                        return true;
                }
            }
        }

        return false;
    }

    bool IsAttackedBySlider(const Board& board, Square square, PieceColor byColor, const int directions[][2], int count, PieceType sliderA, PieceType sliderB) const
    {
        for (int i = 0; i < count; ++i)
        {
            int row = square.row + directions[i][0];
            int col = square.col + directions[i][1];

            while (InBounds(row, col))
            {
                const Piece& p = board[row][col];
                if (p.type != PieceType::None)
                {
                    if (p.color == byColor && (p.type == sliderA || p.type == sliderB))
                        return true;
                    break;
                }

                row += directions[i][0];
                col += directions[i][1];
            }
        }
        return false;
    }

    bool CanMoveTo(int row, int col, PieceColor movingColor) const
    {
        if (!InBounds(row, col))
            return false;

        const Piece& target = board_[row][col];
        if (target.type == PieceType::King)
            return false;
        return target.type == PieceType::None || target.color != movingColor;
    }

    static char PieceLetter(PieceType type)
    {
        switch (type)
        {
        case PieceType::Knight: return 'N';
        case PieceType::Bishop: return 'B';
        case PieceType::Rook: return 'R';
        case PieceType::Queen: return 'Q';
        case PieceType::King: return 'K';
        default: return '\0';
        }
    }

    static int PieceValue(PieceType type)
    {
        switch (type)
        {
        case PieceType::Pawn: return 100;
        case PieceType::Knight: return 320;
        case PieceType::Bishop: return 330;
        case PieceType::Rook: return 500;
        case PieceType::Queen: return 900;
        default: return 0;
        }
    }

    int MaterialScoreFor(PieceColor color) const
    {
        int mine = 0;
        int theirs = 0;
        for (const auto& row : board_)
        {
            for (const Piece& piece : row)
            {
                if (piece.type == PieceType::None)
                    continue;
                if (piece.color == color)
                    mine += PieceValue(piece.type);
                else
                    theirs += PieceValue(piece.type);
            }
        }
        return mine - theirs;
    }

    std::string MoveToUci(const Move& move) const
    {
        std::string text = SquareToUci(move.from) + SquareToUci(move.to);
        if (move.promotion != PieceType::None)
        {
            char ch = PieceFenChar(move.promotion);
            text.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
        }
        return text;
    }

    std::string BuildSanPrefix(const Move& move) const
    {
        const Piece moving = board_[move.from.row][move.from.col];
        const Piece target = board_[move.to.row][move.to.col];
        const bool capture = move.enPassant || target.type != PieceType::None;

        if (move.castleKingSide)
            return "O-O";
        if (move.castleQueenSide)
            return "O-O-O";

        std::string san;
        if (moving.type != PieceType::Pawn)
        {
            const char letter = PieceLetter(moving.type);
            if (letter)
                san.push_back(letter);

            bool sameFile = false;
            bool sameRank = false;
            bool anyOther = false;
            for (int row = 0; row < 8; ++row)
            {
                for (int col = 0; col < 8; ++col)
                {
                    if (row == move.from.row && col == move.from.col)
                        continue;

                    const Piece& p = board_[row][col];
                    if (p.type != moving.type || p.color != moving.color)
                        continue;

                    const std::vector<Move> legal = GenerateLegalMovesFrom(Square{ row, col });
                    for (const Move& other : legal)
                    {
                        if (other.to == move.to)
                        {
                            anyOther = true;
                            if (col == move.from.col)
                                sameFile = true;
                            if (row == move.from.row)
                                sameRank = true;
                        }
                    }
                }
            }

            if (anyOther)
            {
                if (!sameFile)
                    san.push_back(static_cast<char>('a' + move.from.col));
                else if (!sameRank)
                    san.push_back(static_cast<char>('8' - move.from.row));
                else
                {
                    san.push_back(static_cast<char>('a' + move.from.col));
                    san.push_back(static_cast<char>('8' - move.from.row));
                }
            }
        }
        else if (capture)
        {
            san.push_back(static_cast<char>('a' + move.from.col));
        }

        if (capture)
            san.push_back('x');

        san += SquareToUci(move.to);

        if (move.promotion != PieceType::None)
        {
            san.push_back('=');
            san.push_back(PieceLetter(move.promotion));
        }

        return san;
    }

    static std::string NormalizeSanToken(std::string token)
    {
        token = TrimAscii(token);
        while (!token.empty() && (token.back() == '+' || token.back() == '#' || token.back() == '!' || token.back() == '?' || token.back() == '\r' || token.back() == '\n'))
            token.pop_back();
        if (token == "0-0") token = "O-O";
        if (token == "0-0-0") token = "O-O-O";
        return token;
    }

    bool FindLegalMoveFromSan(const std::string& sanToken, Move& outMove) const
    {
        const std::string wanted = NormalizeSanToken(sanToken);
        if (wanted.empty())
            return false;

        if (wanted.size() >= 4)
        {
            Move uciMove;
            if (FindLegalMoveFromUci(wanted, uciMove))
            {
                outMove = uciMove;
                return true;
            }
        }

        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                if (board_[row][col].type == PieceType::None || board_[row][col].color != currentTurn_)
                    continue;

                const std::vector<Move> legal = GenerateLegalMovesFrom(Square{ row, col });
                for (const Move& move : legal)
                {
                    if (NormalizeSanToken(BuildSanPrefix(move)) == wanted)
                    {
                        outMove = move;
                        return true;
                    }
                }
            }
        }

        // Chess.com's visible move-list text can sometimes lose the pawn's
        // source file and yield tokens like "xd5" instead of "exd5". Do not
        // reject the whole website move-list for that. If exactly one legal
        // capture to the target square exists, recover it transactionally.
        if (wanted.size() >= 3 && wanted[0] == 'x')
        {
            const size_t eq = wanted.find('=');
            const std::string targetText = wanted.substr(1, 2);
            const Square target = UciToSquare(targetText, 0);
            if (target.valid())
            {
                const PieceType requestedPromotion =
                    eq != std::string::npos && eq + 1 < wanted.size()
                    ? PromotionFromUciChar(wanted[eq + 1])
                    : PieceType::None;

                bool found = false;
                Move candidate{};
                for (int row = 0; row < 8; ++row)
                {
                    for (int col = 0; col < 8; ++col)
                    {
                        if (board_[row][col].type == PieceType::None || board_[row][col].color != currentTurn_)
                            continue;

                        const std::vector<Move> legal = GenerateLegalMovesFrom(Square{ row, col });
                        for (const Move& move : legal)
                        {
                            if (move.to != target)
                                continue;
                            if (move.promotion != PieceType::None || requestedPromotion != PieceType::None)
                            {
                                if (move.promotion != requestedPromotion)
                                    continue;
                            }

                            if (found)
                                return false; // Ambiguous missing-file capture; reject safely.

                            candidate = move;
                            found = true;
                        }
                    }
                }

                if (found)
                {
                    outMove = candidate;
                    return true;
                }
            }
        }

        return false;
    }

    std::string BuildFen() const
    {
        std::ostringstream fen;

        for (int row = 0; row < 8; ++row)
        {
            int empty = 0;
            for (int col = 0; col < 8; ++col)
            {
                const Piece& piece = board_[row][col];
                if (piece.type == PieceType::None)
                {
                    ++empty;
                    continue;
                }

                if (empty > 0)
                {
                    fen << empty;
                    empty = 0;
                }

                char ch = PieceFenChar(piece.type);
                if (piece.color == PieceColor::White)
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                fen << ch;
            }

            if (empty > 0)
                fen << empty;
            if (row != 7)
                fen << '/';
        }

        fen << ' ' << (currentTurn_ == PieceColor::White ? 'w' : 'b') << ' ';

        std::string castling;
        if (castlingRights_.whiteKingSide) castling += 'K';
        if (castlingRights_.whiteQueenSide) castling += 'Q';
        if (castlingRights_.blackKingSide) castling += 'k';
        if (castlingRights_.blackQueenSide) castling += 'q';
        fen << (castling.empty() ? "-" : castling) << ' ';

        fen << (enPassantTarget_.valid() ? SquareToUci(enPassantTarget_) : "-") << ' ';
        fen << halfmoveClock_ << ' ' << fullmoveNumber_;
        return fen.str();
    }

    static std::string RepetitionKeyFromFen(const std::string& fen)
    {
        std::istringstream input(fen);
        std::string placement;
        std::string side;
        std::string castling;
        std::string enPassant;

        if (!(input >> placement >> side >> castling >> enPassant))
            return fen;

        return placement + " " + side + " " + castling + " " + enPassant;
    }

    bool RepetitionDrawModeApplies() const
    {
        return appMode_ == AppMode::PlayStockfish ||
            appMode_ == AppMode::EngineVsEngine ||
            appMode_ == AppMode::RemotePlay;
    }

    int CountPositionRepetitions(const std::string& key) const
    {
        if (key.empty())
            return 0;

        int count = 0;

        if (!history_.empty())
        {
            const std::string initialKey = RepetitionKeyFromFen(history_.front().beforeFen);
            if (initialKey == key)
                ++count;
        }
        else if (RepetitionKeyFromFen(BuildFen()) == key)
        {
            ++count;
        }

        for (const MoveRecord& record : history_)
        {
            if (RepetitionKeyFromFen(record.afterFen) == key)
                ++count;
        }

        return count;
    }

    int CurrentPositionRepetitionCount() const
    {
        return CountPositionRepetitions(RepetitionKeyFromFen(BuildFen()));
    }

    void ClearOptionalDrawState()
    {
        drawByRepetition_ = false;
        drawByLoneKnight_ = false;
        repetitionDrawCount_ = 0;
    }

    bool SideHasOnlyKingAndSingleKnight(PieceColor color) const
    {
        int kingCount = 0;
        int knightCount = 0;
        int otherPieceCount = 0;

        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                const Piece& piece = board_[row][col];
                if (piece.color != color || piece.type == PieceType::None)
                    continue;

                if (piece.type == PieceType::King)
                    ++kingCount;
                else if (piece.type == PieceType::Knight)
                    ++knightCount;
                else
                    ++otherPieceCount;
            }
        }

        return kingCount == 1 && knightCount == 1 && otherPieceCount == 0;
    }

    bool IsLoneKnightDrawPosition() const
    {
        return SideHasOnlyKingAndSingleKnight(PieceColor::White) ||
            SideHasOnlyKingAndSingleKnight(PieceColor::Black);
    }

    void ClearRemoteTerminalStateForNewPosition(const std::string& reason = "")
    {
        const bool hadTerminalState = gameOver_ || drawByRepetition_ || drawByLoneKnight_ || repetitionDrawCount_ != 0;
        ClearOptionalDrawState();
        gameOver_ = false;

        if (hadTerminalState)
        {
            ++engineSearchToken_;
            engineThinking_ = false;
            ClearRemoteMoveInFlight();
            if (!reason.empty())
            {
                engineStatusText_ = L"Remote Play cleared previous draw/game-over state: ";
                engineStatusText_ += Utf8ToWide(reason);
            }
        }
    }

    bool CheckEnabledDrawRulesAfterMove()
    {
        if (!DrawsEnabled() || !RepetitionDrawModeApplies())
        {
            ClearOptionalDrawState();
            return false;
        }

        const int count = CurrentPositionRepetitionCount();
        if (count >= 3)
        {
            drawByRepetition_ = true;
            drawByLoneKnight_ = false;
            repetitionDrawCount_ = count;
            gameOver_ = true;
            engineThinking_ = false;
            ++engineSearchToken_;
            ClearRemoteMoveInFlight();

            engineStatusText_ = L"Draw by threefold repetition";
            engineStatusText_ += L" (position repeated ";
            engineStatusText_ += std::to_wstring(count);
            engineStatusText_ += L" times).";
            return true;
        }

        if (IsLoneKnightDrawPosition())
        {
            drawByRepetition_ = false;
            drawByLoneKnight_ = true;
            repetitionDrawCount_ = 0;
            gameOver_ = true;
            engineThinking_ = false;
            ++engineSearchToken_;
            ClearRemoteMoveInFlight();
            engineStatusText_ = L"Draw: one side has only a king and knight.";
            return true;
        }

        ClearOptionalDrawState();
        return false;
    }

    static char PieceFenChar(PieceType type)
    {
        switch (type)
        {
        case PieceType::Pawn: return 'p';
        case PieceType::Knight: return 'n';
        case PieceType::Bishop: return 'b';
        case PieceType::Rook: return 'r';
        case PieceType::Queen: return 'q';
        case PieceType::King: return 'k';
        default: return '1';
        }
    }

    static std::string SquareToUci(Square square)
    {
        std::string s;
        s.push_back(static_cast<char>('a' + square.col));
        s.push_back(static_cast<char>('8' - square.row));
        return s;
    }

    static Square UciToSquare(const std::string& move, size_t offset)
    {
        if (move.size() < offset + 2)
            return {};

        const char file = static_cast<char>(std::tolower(static_cast<unsigned char>(move[offset])));
        const char rank = move[offset + 1];
        if (file < 'a' || file > 'h' || rank < '1' || rank > '8')
            return {};

        return Square{ '8' - rank, file - 'a' };
    }

    static PieceType PromotionFromUciChar(char ch)
    {
        switch (static_cast<char>(std::tolower(static_cast<unsigned char>(ch))))
        {
        case 'q': return PieceType::Queen;
        case 'r': return PieceType::Rook;
        case 'b': return PieceType::Bishop;
        case 'n': return PieceType::Knight;
        default: return PieceType::None;
        }
    }

    bool FindLegalMoveFromUci(const std::string& uci, Move& outMove) const
    {
        if (uci.size() < 4)
            return false;

        const Square from = UciToSquare(uci, 0);
        const Square to = UciToSquare(uci, 2);
        if (!from.valid() || !to.valid())
            return false;

        const PieceType promotion = uci.size() >= 5 ? PromotionFromUciChar(uci[4]) : PieceType::None;
        const std::vector<Move> legal = GenerateLegalMovesFrom(from);

        for (const Move& move : legal)
        {
            if (move.to != to)
                continue;

            if (move.promotion != PieceType::None || promotion != PieceType::None)
            {
                if (move.promotion == promotion)
                {
                    outMove = move;
                    return true;
                }
                continue;
            }

            outMove = move;
            return true;
        }

        return false;
    }

    std::string BoardPlacementFen(const Board& board) const
    {
        std::ostringstream fen;

        for (int row = 0; row < 8; ++row)
        {
            int empty = 0;
            for (int col = 0; col < 8; ++col)
            {
                const Piece& piece = board[row][col];
                if (piece.type == PieceType::None)
                {
                    ++empty;
                    continue;
                }

                if (empty > 0)
                {
                    fen << empty;
                    empty = 0;
                }

                char ch = PieceFenChar(piece.type);
                if (piece.color == PieceColor::White)
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                fen << ch;
            }

            if (empty > 0)
                fen << empty;
            if (row != 7)
                fen << '/';
        }

        return fen.str();
    }

    bool TryTrustedWebsiteCastleMoveFromUci(const std::string& uci, const std::string& browserAfterFen, Move& outMove) const
    {
        if (uci != "e1g1" && uci != "e1c1" && uci != "e8g8" && uci != "e8c8")
            return false;

        const Square from = UciToSquare(uci, 0);
        const Square to = UciToSquare(uci, 2);
        if (!from.valid() || !to.valid())
            return false;

        const Piece king = board_[from.row][from.col];
        if (king.type != PieceType::King || king.color != currentTurn_)
            return false;

        const bool kingSide = to.col == 6;
        const int rookCol = kingSide ? 7 : 0;
        const Piece rook = board_[from.row][rookCol];
        if (rook.type != PieceType::Rook || rook.color != king.color)
            return false;

        const int firstEmptyCol = kingSide ? 5 : 1;
        const int lastEmptyCol = kingSide ? 6 : 3;
        for (int col = firstEmptyCol; col <= lastEmptyCol; ++col)
        {
            if (col == from.col)
                continue;
            if (board_[from.row][col].type != PieceType::None)
                return false;
        }

        Move trusted{ from, to };
        trusted.castleKingSide = kingSide;
        trusted.castleQueenSide = !kingSide;

        if (!browserAfterFen.empty())
        {
            Board simulated = board_;
            ApplyMoveToBoard(simulated, trusted);
            const std::string expectedBoard = FenBoardKey(browserAfterFen);
            const std::string actualBoard = BoardPlacementFen(simulated);
            if (!expectedBoard.empty() && expectedBoard != actualBoard)
                return false;
        }

        outMove = trusted;
        return true;
    }

    bool TryTrustedWebsiteMoveFromUci(const std::string& uci, const std::string& browserAfterFen, Move& outMove) const
    {
        if (uci.size() < 4 || browserAfterFen.empty())
            return false;

        const Square from = UciToSquare(uci, 0);
        const Square to = UciToSquare(uci, 2);
        if (!from.valid() || !to.valid())
            return false;

        const Piece moving = board_[from.row][from.col];
        if (moving.type == PieceType::None || moving.color != currentTurn_)
            return false;

        Move trusted{ from, to };
        trusted.promotion = uci.size() >= 5 ? PromotionFromUciChar(uci[4]) : PieceType::None;

        if (moving.type == PieceType::King && from.col == 4 && std::abs(to.col - from.col) == 2)
        {
            trusted.castleKingSide = to.col == 6;
            trusted.castleQueenSide = to.col == 2;
        }

        // Baseline startup cannot know en-passant target history. If Chess.com
        // shows a diagonal pawn move to an empty square and the simulated board
        // matches the website after-FEN, trust it as en-passant.
        if (moving.type == PieceType::Pawn && from.col != to.col && board_[to.row][to.col].type == PieceType::None)
            trusted.enPassant = true;

        Board simulated = board_;
        ApplyMoveToBoard(simulated, trusted);

        const std::string expectedBoard = FenBoardKey(browserAfterFen);
        const std::string actualBoard = BoardPlacementFen(simulated);
        if (expectedBoard.empty() || expectedBoard != actualBoard)
            return false;

        outMove = trusted;
        return true;
    }

    static std::wstring FormatEvalText(const StockfishAnalysisResult& result)
    {
        if (!result.ok)
            return L"...";
        if (result.hasMate)
        {
            std::wstring out = result.whiteMate >= 0 ? L"W M" : L"B M";
            out += std::to_wstring(std::abs(result.whiteMate));
            return out;
        }

        const int cp = result.whiteScoreCp;
        std::wostringstream out;
        if (cp > 0)
            out << L"W +" << std::fixed << std::setprecision(2) << (static_cast<double>(cp) / 100.0);
        else if (cp < 0)
            out << L"B +" << std::fixed << std::setprecision(2) << (static_cast<double>(-cp) / 100.0);
        else
            out << L"0.00";
        return out.str();
    }

    static std::wstring FormatAnalysisLineText(const StockfishAnalysisLine& line)
    {
        std::wostringstream out;
        out << line.multipv << L") ";
        if (line.hasMate)
        {
            out << (line.whiteMate >= 0 ? L"W M" : L"B M") << std::abs(line.whiteMate);
        }
        else
        {
            const double pawns = static_cast<double>(std::abs(line.whiteScoreCp)) / 100.0;
            out << (line.whiteScoreCp >= 0 ? L"W +" : L"B +") << std::fixed << std::setprecision(2) << pawns;
        }
        out << L"   " << Utf8ToWide(line.pv);
        return out.str();
    }

    static void FillTopLineReplyFields(AnalysisReply* reply, const StockfishAnalysisResult& result, int multiPv)
    {
        if (!reply || multiPv <= 0)
            return;

        for (const StockfishAnalysisLine& line : result.lines)
        {
            if (line.pv.empty())
                continue;

            reply->lineTexts.push_back(FormatAnalysisLineText(line));
            reply->linePvs.push_back(line.pv);
            if (static_cast<int>(reply->lineTexts.size()) >= multiPv)
                break;
        }
    }


    static std::wstring FormatAnalysisLineText(const StockfishSearchLine& line)
    {
        std::wostringstream out;
        out << line.multipv << L") ";
        if (line.hasMate)
        {
            out << (line.whiteMate >= 0 ? L"W M" : L"B M") << std::abs(line.whiteMate);
        }
        else
        {
            const double pawns = static_cast<double>(std::abs(line.whiteScoreCp)) / 100.0;
            out << (line.whiteScoreCp >= 0 ? L"W +" : L"B +") << std::fixed << std::setprecision(2) << pawns;
        }
        out << L"   " << Utf8ToWide(line.pv);
        return out.str();
    }

    static std::string FirstMoveFromPv(const std::string& pv)
    {
        std::istringstream stream(pv);
        std::string first;
        stream >> first;
        return first;
    }

    static int ScoreForComparison(bool hasMate, int whiteMate, int whiteScoreCp)
    {
        if (!hasMate)
            return whiteScoreCp;

        const int sign = whiteMate >= 0 ? 1 : -1;
        const int distance = std::min(80, std::abs(whiteMate));
        return sign * (100000 - distance * 1000);
    }

    static MoveQualityKind ChesskitBasicClassification(double winPercentageDiffForMover)
    {
        // Ported from Chesskit getMoveBasicClassification:
        // diff < -20 blunder, < -10 mistake, < -5 inaccuracy,
        // < -2 okay, otherwise excellent.
        if (winPercentageDiffForMover < -20.0)
            return MoveQualityKind::Blunder;
        if (winPercentageDiffForMover < -10.0)
            return MoveQualityKind::Mistake;
        if (winPercentageDiffForMover < -5.0)
            return MoveQualityKind::Inaccuracy;
        if (winPercentageDiffForMover < -2.0)
            return MoveQualityKind::Good; // Chesskit Okay
        return MoveQualityKind::Excellent;
    }

    static std::wstring FormatSearchEvalText(bool hasScore, bool hasMate, int whiteMate, int whiteScoreCp)
    {
        if (!hasScore)
            return L"...";

        if (hasMate)
        {
            std::wstring out = whiteMate >= 0 ? L"W M" : L"B M";
            out += std::to_wstring(std::abs(whiteMate));
            return out;
        }

        std::wostringstream out;
        if (whiteScoreCp > 0)
            out << L"W +" << std::fixed << std::setprecision(2) << (static_cast<double>(whiteScoreCp) / 100.0);
        else if (whiteScoreCp < 0)
            out << L"B +" << std::fixed << std::setprecision(2) << (static_cast<double>(-whiteScoreCp) / 100.0);
        else
            out << L"0.00";
        return out.str();
    }

    static double ChesskitWinPercentageFromCp(int cp)
    {
        const int clamped = ClampInt(cp, -1000, 1000);
        constexpr double kMultiplier = -0.00368208;
        const double winChances = 2.0 / (1.0 + std::exp(kMultiplier * static_cast<double>(clamped))) - 1.0;
        return 50.0 + 50.0 * winChances;
    }

    static double ChesskitApproxWinPercentageLossFromCpLoss(int lossCp)
    {
        const int clampedLoss = ClampInt(std::max(0, lossCp), 0, 1000);
        return std::max(0.0, ChesskitWinPercentageFromCp(0) - ChesskitWinPercentageFromCp(-clampedLoss));
    }

    static MoveQualityKind MoveQualityKindFromLoss(int lossCp, bool engineTopMove)
    {
        // Compatibility path for places that can only compare raw engine-search
        // line loss, not a full before/after position pair. Keep it Chesskit-like
        // by converting the centipawn loss into the same win-percentage-loss
        // thresholds used by ChesskitBasicClassification.
        if (engineTopMove)
            return MoveQualityKind::Best;

        const double winPercentageLoss = ChesskitApproxWinPercentageLossFromCpLoss(lossCp);
        return ChesskitBasicClassification(-winPercentageLoss);
    }

    static double ChesskitLineWinPercentage(bool hasMate, int whiteMate, int whiteScoreCp)
    {
        if (hasMate)
            return whiteMate > 0 ? 100.0 : 0.0;
        return ChesskitWinPercentageFromCp(whiteScoreCp);
    }

    static double ChesskitLineWinPercentage(const StockfishAnalysisLine& line)
    {
        return ChesskitLineWinPercentage(line.hasMate, line.whiteMate, line.whiteScoreCp);
    }

    static double ChesskitPositionWinPercentage(const StockfishAnalysisResult& position)
    {
        if (!position.lines.empty() && !position.lines[0].pv.empty())
            return ChesskitLineWinPercentage(position.lines[0]);
        return ChesskitLineWinPercentage(position.hasMate, position.whiteMate, position.whiteScoreCp);
    }

    static int AvailableAnalysisLineCount(const StockfishAnalysisResult& position)
    {
        int count = 0;
        for (const StockfishAnalysisLine& line : position.lines)
        {
            if (!line.pv.empty())
                ++count;
        }
        return count;
    }

    static bool TryGetChesskitAlternativeLineWinPercentage(const StockfishAnalysisResult& before, const std::string& playedUci, double& outWinPercentage)
    {
        for (const StockfishAnalysisLine& line : before.lines)
        {
            if (line.pv.empty())
                continue;
            if (FirstMoveFromPv(line.pv) == playedUci)
                continue;
            outWinPercentage = ChesskitLineWinPercentage(line);
            return true;
        }
        return false;
    }

    static bool TryGetChesskitAlternativeLineMoverScoreCp(const StockfishAnalysisResult& before, const std::string& playedUci, PieceColor mover, int& outMoverScore)
    {
        for (const StockfishAnalysisLine& line : before.lines)
        {
            if (line.pv.empty())
                continue;
            if (FirstMoveFromPv(line.pv) == playedUci)
                continue;

            const int whiteScore = ScoreForComparison(line.hasMate, line.whiteMate, line.whiteScoreCp);
            outMoverScore = mover == PieceColor::White ? whiteScore : -whiteScore;
            return true;
        }
        return false;
    }

    static int ChesskitMoveAccuracyLossCp(const StockfishAnalysisResult& before, const StockfishAnalysisResult& after, PieceColor mover)
    {
        const int beforeWhite = before.ScoreForComparisons();
        const int afterWhite = after.ScoreForComparisons();
        const int beforeMover = mover == PieceColor::White ? beforeWhite : -beforeWhite;
        const int afterMover = mover == PieceColor::White ? afterWhite : -afterWhite;
        return std::max(0, beforeMover - afterMover);
    }

    static int ChesskitMoveEvalGainCp(const StockfishAnalysisResult& before, const StockfishAnalysisResult& after, PieceColor mover)
    {
        const int beforeWhite = before.ScoreForComparisons();
        const int afterWhite = after.ScoreForComparisons();
        const int beforeMover = mover == PieceColor::White ? beforeWhite : -beforeWhite;
        const int afterMover = mover == PieceColor::White ? afterWhite : -afterWhite;
        return afterMover - beforeMover;
    }

    static constexpr int kPerfectTopEngineMoveEvalGainCp = 125;

    static bool ChesskitTopEngineMoveIsPerfectByEvalGain(const StockfishAnalysisResult& before, const StockfishAnalysisResult& after, PieceColor mover, bool engineTopMove)
    {
        if (!engineTopMove)
            return false;

        return ChesskitMoveEvalGainCp(before, after, mover) >= kPerfectTopEngineMoveEvalGainCp;
    }

    static bool ChesskitTopEngineMoveIsPerfectBySinglePassEvalGap(const StockfishAnalysisResult& before, PieceColor mover, const std::string& playedUci, bool engineTopMove)
    {
        if (!engineTopMove || before.lines.empty() || before.lines[0].pv.empty())
            return false;
        if (FirstMoveFromPv(before.lines[0].pv) != playedUci)
            return false;

        const StockfishAnalysisLine& topLine = before.lines[0];
        const int topWhiteScore = ScoreForComparison(topLine.hasMate, topLine.whiteMate, topLine.whiteScoreCp);
        const int topMoverScore = mover == PieceColor::White ? topWhiteScore : -topWhiteScore;

        int alternativeMoverScore = 0;
        if (!TryGetChesskitAlternativeLineMoverScoreCp(before, playedUci, mover, alternativeMoverScore))
            return false;

        return topMoverScore - alternativeMoverScore >= kPerfectTopEngineMoveEvalGainCp;
    }

    static int ChesskitPieceUnitValue(PieceType type)
    {
        switch (type)
        {
        case PieceType::Pawn: return 1;
        case PieceType::Knight: return 3;
        case PieceType::Bishop: return 3;
        case PieceType::Rook: return 5;
        case PieceType::Queen: return 9;
        default: return 0;
        }
    }

    static PieceType ChesskitPieceTypeFromFenChar(char ch)
    {
        switch (static_cast<char>(std::tolower(static_cast<unsigned char>(ch))))
        {
        case 'p': return PieceType::Pawn;
        case 'n': return PieceType::Knight;
        case 'b': return PieceType::Bishop;
        case 'r': return PieceType::Rook;
        case 'q': return PieceType::Queen;
        case 'k': return PieceType::King;
        default: return PieceType::None;
        }
    }

    static bool ChesskitParseFenBoard(const std::string& fen, Board& outBoard, PieceColor& outTurn, Square& outEnPassant)
    {
        std::istringstream stream(fen);
        std::string placement;
        std::string side;
        std::string castling;
        std::string ep;
        int halfmove = 0;
        int fullmove = 1;

        if (!(stream >> placement >> side >> castling >> ep >> halfmove >> fullmove))
            return false;

        Board parsed{};
        int row = 0;
        int col = 0;
        for (char ch : placement)
        {
            if (ch == '/')
            {
                if (col != 8)
                    return false;
                ++row;
                col = 0;
                continue;
            }

            if (row < 0 || row >= 8)
                return false;

            if (std::isdigit(static_cast<unsigned char>(ch)))
            {
                const int empty = ch - '0';
                if (empty <= 0 || col + empty > 8)
                    return false;
                col += empty;
                continue;
            }

            if (col < 0 || col >= 8)
                return false;

            const PieceType type = ChesskitPieceTypeFromFenChar(ch);
            if (type == PieceType::None)
                return false;

            parsed[row][col] = Piece{ type, std::isupper(static_cast<unsigned char>(ch)) ? PieceColor::White : PieceColor::Black };
            ++col;
        }

        if (row != 7 || col != 8)
            return false;

        outBoard = parsed;
        outTurn = (!side.empty() && side[0] == 'b') ? PieceColor::Black : PieceColor::White;
        outEnPassant = ep == "-" ? Square{} : UciToSquare(ep, 0);
        return true;
    }

    static int ChesskitMaterialDifference(const Board& board)
    {
        int total = 0;
        for (const auto& row : board)
        {
            for (const Piece& piece : row)
            {
                const int value = ChesskitPieceUnitValue(piece.type);
                if (piece.color == PieceColor::White)
                    total += value;
                else if (piece.color == PieceColor::Black)
                    total -= value;
            }
        }
        return total;
    }

    static void ChesskitApplyUciMoveToBoard(Board& board, const std::string& uci, Square& enPassant)
    {
        if (uci.size() < 4)
            return;

        const Square from = UciToSquare(uci, 0);
        const Square to = UciToSquare(uci, 2);
        if (!from.valid() || !to.valid())
            return;

        Piece moving = board[from.row][from.col];
        if (moving.type == PieceType::None)
            return;

        board[from.row][from.col] = Piece{};

        if (moving.type == PieceType::Pawn && to == enPassant && from.col != to.col && board[to.row][to.col].type == PieceType::None)
            board[from.row][to.col] = Piece{};

        if (moving.type == PieceType::King && std::abs(to.col - from.col) == 2)
        {
            if (to.col == 6)
            {
                board[from.row][5] = board[from.row][7];
                board[from.row][7] = Piece{};
            }
            else if (to.col == 2)
            {
                board[from.row][3] = board[from.row][0];
                board[from.row][0] = Piece{};
            }
        }

        if (uci.size() >= 5)
        {
            const char promo = static_cast<char>(std::tolower(static_cast<unsigned char>(uci[4])));
            if (promo == 'q')
                moving.type = PieceType::Queen;
            else if (promo == 'r')
                moving.type = PieceType::Rook;
            else if (promo == 'b')
                moving.type = PieceType::Bishop;
            else if (promo == 'n')
                moving.type = PieceType::Knight;
        }

        board[to.row][to.col] = moving;

        enPassant = {};
        if (moving.type == PieceType::Pawn && std::abs(to.row - from.row) == 2)
            enPassant = Square{ (from.row + to.row) / 2, from.col };
    }

    static bool ChesskitMoveCaptures(Board& board, const std::string& uci, Square enPassant, PieceColor& outCapturingColor, PieceType& outCapturedType)
    {
        outCapturingColor = PieceColor::None;
        outCapturedType = PieceType::None;
        if (uci.size() < 4)
            return false;

        const Square from = UciToSquare(uci, 0);
        const Square to = UciToSquare(uci, 2);
        if (!from.valid() || !to.valid())
            return false;

        const Piece moving = board[from.row][from.col];
        if (moving.type == PieceType::None)
            return false;

        Piece captured = board[to.row][to.col];
        if (moving.type == PieceType::Pawn && to == enPassant && from.col != to.col && captured.type == PieceType::None)
            captured = board[from.row][to.col];

        if (captured.type == PieceType::None)
            return false;

        outCapturingColor = moving.color;
        outCapturedType = captured.type;
        return true;
    }

    static bool IsUciMoveTokenText(const std::string& token)
    {
        if (token.size() != 4 && token.size() != 5)
            return false;
        const auto fileOk = [](char ch) { return ch >= 'a' && ch <= 'h'; };
        const auto rankOk = [](char ch) { return ch >= '1' && ch <= '8'; };
        if (!fileOk(token[0]) || !rankOk(token[1]) || !fileOk(token[2]) || !rankOk(token[3]))
            return false;
        if (token.size() == 5)
        {
            const char promo = static_cast<char>(std::tolower(static_cast<unsigned char>(token[4])));
            return promo == 'q' || promo == 'r' || promo == 'b' || promo == 'n';
        }
        return true;
    }

    static std::vector<std::string> ExtractUciMoveTokens(const std::string& text)
    {
        std::vector<std::string> moves;
        std::string token;
        const auto flushToken = [&]()
            {
                if (IsUciMoveTokenText(token))
                    moves.push_back(token);
                token.clear();
            };

        for (char ch : text)
        {
            const unsigned char uch = static_cast<unsigned char>(ch);
            if (std::isalnum(uch))
                token.push_back(static_cast<char>(std::tolower(uch)));
            else
                flushToken();
        }
        flushToken();
        return moves;
    }

    static std::vector<std::string> SplitUciPvMoves(const std::string& pv)
    {
        std::vector<std::string> moves;
        std::istringstream stream(pv);
        std::string move;
        while (stream >> move)
        {
            if (move.size() >= 4)
                moves.push_back(move);
        }
        return moves;
    }

    static bool ChesskitSquareIsOnBoard(int row, int col)
    {
        return row >= 0 && row < 8 && col >= 0 && col < 8;
    }

    static bool ChesskitSlidingPathClear(const Board& board, Square from, Square to)
    {
        const int dr = (to.row > from.row) ? 1 : (to.row < from.row ? -1 : 0);
        const int dc = (to.col > from.col) ? 1 : (to.col < from.col ? -1 : 0);

        int row = from.row + dr;
        int col = from.col + dc;
        while (row != to.row || col != to.col)
        {
            if (!ChesskitSquareIsOnBoard(row, col))
                return false;
            if (board[row][col].type != PieceType::None)
                return false;
            row += dr;
            col += dc;
        }

        return true;
    }

    static bool ChesskitPieceAttacksSquare(const Board& board, Square from, Square target)
    {
        if (!from.valid() || !target.valid() || from == target)
            return false;

        const Piece piece = board[from.row][from.col];
        if (piece.type == PieceType::None)
            return false;

        const int dr = target.row - from.row;
        const int dc = target.col - from.col;
        const int adr = std::abs(dr);
        const int adc = std::abs(dc);

        switch (piece.type)
        {
        case PieceType::Pawn:
        {
            const int dir = piece.color == PieceColor::White ? -1 : 1;
            return dr == dir && adc == 1;
        }
        case PieceType::Knight:
            return (adr == 2 && adc == 1) || (adr == 1 && adc == 2);
        case PieceType::Bishop:
            return adr == adc && adr > 0 && ChesskitSlidingPathClear(board, from, target);
        case PieceType::Rook:
            return (dr == 0 || dc == 0) && (adr + adc > 0) && ChesskitSlidingPathClear(board, from, target);
        case PieceType::Queen:
            return ((adr == adc && adr > 0) || ((dr == 0 || dc == 0) && (adr + adc > 0))) &&
                ChesskitSlidingPathClear(board, from, target);
        case PieceType::King:
            return std::max(adr, adc) == 1;
        default:
            return false;
        }
    }

    static int ChesskitCountAttackers(const Board& board, Square target, PieceColor attackerColor, Square ignoredSquare = {})
    {
        if (!target.valid())
            return 0;

        int count = 0;
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                const Square from{ row, col };
                if (ignoredSquare.valid() && from == ignoredSquare)
                    continue;

                const Piece piece = board[row][col];
                if (piece.type == PieceType::None || piece.color != attackerColor)
                    continue;

                if (ChesskitPieceAttacksSquare(board, from, target))
                    ++count;
            }
        }

        return count;
    }

    static int ChesskitMaterialForMover(const Board& board, PieceColor mover)
    {
        const int whiteMinusBlack = ChesskitMaterialDifference(board);
        return mover == PieceColor::White ? whiteMinusBlack : -whiteMinusBlack;
    }

    static bool ChesskitMoveCapturesTargetSquare(const Board& board, const std::string& uci, Square enPassant, Square target, PieceColor expectedCapturer, PieceType& outCapturedType)
    {
        outCapturedType = PieceType::None;
        if (uci.size() < 4 || !target.valid())
            return false;

        const Square from = UciToSquare(uci, 0);
        const Square to = UciToSquare(uci, 2);
        if (!from.valid() || !to.valid() || to != target)
            return false;

        const Piece moving = board[from.row][from.col];
        if (moving.type == PieceType::None || moving.color != expectedCapturer)
            return false;

        Piece captured = board[to.row][to.col];
        if (moving.type == PieceType::Pawn && to == enPassant && from.col != to.col && captured.type == PieceType::None)
            captured = board[from.row][to.col];

        if (captured.type == PieceType::None)
            return false;

        outCapturedType = captured.type;
        return true;
    }

    static std::string ChesskitBuildFenFromBoard(const Board& board, PieceColor sideToMove, Square enPassant = {}, int halfmove = 0, int fullmove = 1)
    {
        std::ostringstream fen;
        for (int row = 0; row < 8; ++row)
        {
            int empty = 0;
            for (int col = 0; col < 8; ++col)
            {
                const Piece& piece = board[row][col];
                if (piece.type == PieceType::None)
                {
                    ++empty;
                    continue;
                }

                if (empty > 0)
                {
                    fen << empty;
                    empty = 0;
                }

                char ch = PieceFenChar(piece.type);
                if (piece.color == PieceColor::White)
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                fen << ch;
            }

            if (empty > 0)
                fen << empty;
            if (row != 7)
                fen << '/';
        }

        fen << ' ' << (sideToMove == PieceColor::Black ? 'b' : 'w') << " - ";
        fen << (enPassant.valid() ? SquareToUci(enPassant) : "-") << ' ';
        fen << std::max(0, halfmove) << ' ' << std::max(1, fullmove);
        return fen.str();
    }

    static std::vector<std::string> ChesskitPossibleCapturesOfTarget(const Board& board, Square target, PieceColor capturer, Square enPassant = {})
    {
        std::vector<std::string> captures;
        if (!target.valid())
            return captures;

        const Piece targetPiece = board[target.row][target.col];
        if (targetPiece.type == PieceType::None || targetPiece.color == capturer)
            return captures;

        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                const Square from{ row, col };
                const Piece piece = board[row][col];
                if (piece.type == PieceType::None || piece.color != capturer)
                    continue;

                if (!ChesskitPieceAttacksSquare(board, from, target))
                    continue;

                std::string uci = SquareToUci(from) + SquareToUci(target);
                if (piece.type == PieceType::Pawn && (target.row == 0 || target.row == 7))
                    uci.push_back('q');

                captures.push_back(uci);
            }
        }

        // De-duplicate in case a malformed position creates repeated candidates.
        std::sort(captures.begin(), captures.end());
        captures.erase(std::unique(captures.begin(), captures.end()), captures.end());
        return captures;
    }


    static bool ChesskitTopEngineSacrificeMainLineKeepsMoverBehindMaterial(
        const std::string& afterFen,
        const StockfishAnalysisResult& afterAnalysis,
        PieceColor mover,
        std::wstring* reason = nullptr)
    {
        if (reason)
            reason->clear();

        if (!afterAnalysis.ok || afterAnalysis.engineError || afterAnalysis.timedOut)
        {
            if (reason)
                *reason = L"top-engine material-deficit check has no usable after-position analysis";
            return false;
        }

        std::vector<std::string> pvMoves;
        if (!afterAnalysis.lines.empty() && !afterAnalysis.lines[0].pv.empty())
            pvMoves = SplitUciPvMoves(afterAnalysis.lines[0].pv);
        else if (!afterAnalysis.bestMove.empty())
            pvMoves.push_back(afterAnalysis.bestMove);

        if (pvMoves.empty())
        {
            if (reason)
                *reason = L"top-engine material-deficit check has no main-line moves";
            return false;
        }

        Board lineBoard{};
        PieceColor turn = PieceColor::White;
        Square lineEnPassant{};
        if (!ChesskitParseFenBoard(afterFen, lineBoard, turn, lineEnPassant))
        {
            if (reason)
                *reason = L"top-engine material-deficit check could not parse after-position FEN";
            return false;
        }

        int plyAfterSacrifice = 0;
        for (const std::string& move : pvMoves)
        {
            const Square from = UciToSquare(move, 0);
            const Square to = UciToSquare(move, 2);
            if (!from.valid() || !to.valid() || lineBoard[from.row][from.col].type == PieceType::None)
            {
                if (reason)
                    *reason = L"top-engine material-deficit check hit an invalid PV move " + Utf8ToWide(move);
                return false;
            }

            ChesskitApplyUciMoveToBoard(lineBoard, move, lineEnPassant);
            ++plyAfterSacrifice;

            const int moverMaterial = ChesskitMaterialForMover(lineBoard, mover);
            if (moverMaterial >= 0)
            {
                if (reason)
                {
                    *reason = L"top-engine shortcut skipped: material is ";
                    if (moverMaterial == 0)
                        *reason += L"equal";
                    else
                        *reason += L"+" + std::to_wstring(moverMaterial);
                    *reason += L" for mover at ply ";
                    *reason += std::to_wstring(plyAfterSacrifice);
                    *reason += L" of the main line";
                }
                return false;
            }
        }

        if (reason)
            *reason = L"top-engine main line keeps opponent at least +1 material";
        return true;
    }

    static bool ChesskitAnalyzedCaptureContinuationHasBrilliantOutcome(
        const std::string& afterCaptureFen,
        const StockfishAnalysisResult& captureAnalysis,
        PieceColor mover,
        int materialBeforeOpponentCapture,
        int minimumPlyForMaterialGoal = 0,
        std::wstring* outcomeNote = nullptr)
    {
        if (outcomeNote)
            outcomeNote->clear();
        if (!captureAnalysis.ok || captureAnalysis.engineError || captureAnalysis.timedOut)
            return false;

        const bool mateForMover =
            captureAnalysis.hasMate &&
            ((mover == PieceColor::White && captureAnalysis.whiteMate > 0) ||
                (mover == PieceColor::Black && captureAnalysis.whiteMate < 0));

        Board lineBoard{};
        PieceColor turn = PieceColor::White;
        Square lineEnPassant{};
        if (!ChesskitParseFenBoard(afterCaptureFen, lineBoard, turn, lineEnPassant))
        {
            if (mateForMover && outcomeNote)
                *outcomeNote = L"mate in " + std::to_wstring(std::abs(captureAnalysis.whiteMate));
            return mateForMover;
        }

        bool queenCapturedByMover = false;
        int firstMaterialGoalPly = 0;
        int firstMaterialGoalGain = 0;
        bool firstMaterialGoalWasQueen = false;
        std::vector<std::string> pvMoves;
        if (!captureAnalysis.lines.empty() && !captureAnalysis.lines[0].pv.empty())
            pvMoves = SplitUciPvMoves(captureAnalysis.lines[0].pv);
        else if (!captureAnalysis.bestMove.empty())
            pvMoves.push_back(captureAnalysis.bestMove);

        auto rememberMaterialGoal = [&](int plyAfterSacrifice)
            {
                const int currentMaterial = ChesskitMaterialForMover(lineBoard, mover);
                const int currentGain = currentMaterial - materialBeforeOpponentCapture;
                const bool significant = currentGain >= 5;
                const bool queenEnough = queenCapturedByMover && currentGain >= 2;
                if (firstMaterialGoalPly == 0 && (significant || queenEnough))
                {
                    firstMaterialGoalPly = plyAfterSacrifice;
                    firstMaterialGoalGain = currentGain;
                    firstMaterialGoalWasQueen = queenEnough;
                }
            };

        // afterCaptureFen is already one half-move after the sacrifice: the opponent
        // has accepted the bait. Track this so non-check traps cannot be called
        // Brilliant just because the bait exposed an already-pinned high-value piece.
        rememberMaterialGoal(1);

        int plyAfterSacrifice = 1;
        for (const std::string& move : pvMoves)
        {
            PieceColor capturingColor = PieceColor::None;
            PieceType capturedType = PieceType::None;
            if (ChesskitMoveCaptures(lineBoard, move, lineEnPassant, capturingColor, capturedType))
            {
                if (capturingColor == mover && capturedType == PieceType::Queen)
                    queenCapturedByMover = true;
            }

            ChesskitApplyUciMoveToBoard(lineBoard, move, lineEnPassant);
            ++plyAfterSacrifice;
            rememberMaterialGoal(plyAfterSacrifice);
        }

        const int finalMaterial = ChesskitMaterialForMover(lineBoard, mover);
        const int materialGain = finalMaterial - materialBeforeOpponentCapture;
        const bool winsSignificantMaterial = materialGain >= 5;
        const bool winsQueenAndEnoughMaterial = queenCapturedByMover && materialGain >= 2;

        if (mateForMover)
        {
            if (outcomeNote)
                *outcomeNote = L"mate in " + std::to_wstring(std::abs(captureAnalysis.whiteMate));
            return true;
        }

        if ((winsSignificantMaterial || winsQueenAndEnoughMaterial) &&
            minimumPlyForMaterialGoal > 0 &&
            firstMaterialGoalPly > 0 &&
            firstMaterialGoalPly < minimumPlyForMaterialGoal)
        {
            if (outcomeNote)
            {
                *outcomeNote = firstMaterialGoalWasQueen
                    ? (L"queen +" + std::to_wstring(firstMaterialGoalGain) + L" material too early at ply " + std::to_wstring(firstMaterialGoalPly))
                    : (L"+" + std::to_wstring(firstMaterialGoalGain) + L" material too early at ply " + std::to_wstring(firstMaterialGoalPly));
            }
            return false;
        }

        if (winsSignificantMaterial)
        {
            if (outcomeNote)
                *outcomeNote = L"+" + std::to_wstring(materialGain) + L" material";
            return true;
        }

        if (winsQueenAndEnoughMaterial)
        {
            if (outcomeNote)
                *outcomeNote = L"queen +" + std::to_wstring(materialGain) + L" material";
            return true;
        }

        if (outcomeNote)
        {
            if (queenCapturedByMover)
                *outcomeNote = L"queen only +" + std::to_wstring(materialGain) + L" material";
            else
                *outcomeNote = L"only +" + std::to_wstring(materialGain) + L" material";
        }
        return false;
    }


    static bool ChesskitInitialMoveCaptureInfo(
        const std::string& beforeFen,
        const std::string& playedUci,
        PieceColor mover,
        bool* outCapturedOpponentPiece = nullptr,
        int* outMovingValue = nullptr,
        int* outCapturedValue = nullptr,
        PieceType* outCapturedType = nullptr)
    {
        if (outCapturedOpponentPiece)
            *outCapturedOpponentPiece = false;
        if (outMovingValue)
            *outMovingValue = 0;
        if (outCapturedValue)
            *outCapturedValue = 0;
        if (outCapturedType)
            *outCapturedType = PieceType::None;

        if (playedUci.size() < 4)
            return false;

        Board beforeBoard{};
        PieceColor beforeTurn = PieceColor::White;
        Square beforeEnPassant{};
        if (!ChesskitParseFenBoard(beforeFen, beforeBoard, beforeTurn, beforeEnPassant))
            return false;

        const Square from = UciToSquare(playedUci, 0);
        const Square to = UciToSquare(playedUci, 2);
        if (!from.valid() || !to.valid())
            return false;

        const Piece moving = beforeBoard[from.row][from.col];
        if (moving.type == PieceType::None || moving.color != mover)
            return false;

        Piece captured = beforeBoard[to.row][to.col];
        if (moving.type == PieceType::Pawn && to == beforeEnPassant && from.col != to.col && captured.type == PieceType::None)
            captured = beforeBoard[from.row][to.col];

        const PieceColor opponent = mover == PieceColor::White ? PieceColor::Black : PieceColor::White;
        const int movingValue = ChesskitPieceUnitValue(moving.type);
        const int capturedValue = ChesskitPieceUnitValue(captured.type);
        const bool capturedOpponentPiece = captured.type != PieceType::None && captured.color == opponent;

        if (outCapturedOpponentPiece)
            *outCapturedOpponentPiece = capturedOpponentPiece;
        if (outMovingValue)
            *outMovingValue = movingValue;
        if (outCapturedValue)
            *outCapturedValue = capturedValue;
        if (outCapturedType)
            *outCapturedType = captured.type;
        return true;
    }

    static bool ChesskitMoveMatchesAnyByFromTo(const std::string& move, const std::vector<std::string>& moves)
    {
        if (move.size() < 4)
            return false;

        const std::string moveFromTo = move.substr(0, 4);
        for (const std::string& candidate : moves)
        {
            if (candidate.size() >= 4 && candidate.substr(0, 4) == moveFromTo)
                return true;
        }
        return false;
    }

    static int ChesskitCaptureAttackerValue(const Board& board, const std::string& captureUci)
    {
        if (captureUci.size() < 4)
            return 0;

        const Square from = UciToSquare(captureUci, 0);
        if (!from.valid())
            return 0;

        const Piece attacker = board[from.row][from.col];
        return ChesskitPieceUnitValue(attacker.type);
    }

    static bool ChesskitSliderCanAttackAlongDelta(PieceType type, int dr, int dc)
    {
        dr = (dr > 0) ? 1 : (dr < 0 ? -1 : 0);
        dc = (dc > 0) ? 1 : (dc < 0 ? -1 : 0);
        const bool diagonal = dr != 0 && dc != 0;
        const bool orthogonal = (dr == 0) != (dc == 0);
        if (type == PieceType::Queen)
            return diagonal || orthogonal;
        if (type == PieceType::Bishop)
            return diagonal;
        if (type == PieceType::Rook)
            return orthogonal;
        return false;
    }

    static bool ChesskitFindFirstPieceInDirection(const Board& board, Square origin, int dr, int dc, Square& outSquare, Piece& outPiece)
    {
        int row = origin.row + dr;
        int col = origin.col + dc;
        while (ChesskitSquareIsOnBoard(row, col))
        {
            const Piece piece = board[row][col];
            if (piece.type != PieceType::None)
            {
                outSquare = Square{ row, col };
                outPiece = piece;
                return true;
            }
            row += dr;
            col += dc;
        }
        outSquare = {};
        outPiece = Piece{};
        return false;
    }

    static bool ChesskitCaptureWouldUnpinHigherValuePiece(const Board& board, const std::string& captureUci, PieceColor mover, std::string* why = nullptr)
    {
        if (why)
            why->clear();
        if (captureUci.size() < 4)
            return false;

        const Square from = UciToSquare(captureUci, 0);
        if (!from.valid())
            return false;

        const Piece pinned = board[from.row][from.col];
        if (pinned.type == PieceType::None || pinned.color == mover)
            return false;

        const int pinnedValue = ChesskitPieceUnitValue(pinned.type);
        if (pinnedValue <= 0)
            return false;

        static constexpr int dirs[8][2] = {
            { -1, -1 }, { -1, 0 }, { -1, 1 },
            { 0, -1 },             { 0, 1 },
            { 1, -1 },  { 1, 0 },  { 1, 1 }
        };

        for (const auto& dir : dirs)
        {
            const int dr = dir[0];
            const int dc = dir[1];

            Square aSq{};
            Piece aPiece{};
            Square bSq{};
            Piece bPiece{};
            if (!ChesskitFindFirstPieceInDirection(board, from, dr, dc, aSq, aPiece))
                continue;
            if (!ChesskitFindFirstPieceInDirection(board, from, -dr, -dc, bSq, bPiece))
                continue;

            const auto checkPair = [&](Square sliderSq, Piece slider, Square victimSq, Piece victim) -> bool
                {
                    if (slider.color != mover || victim.color == mover)
                        return false;
                    if (!ChesskitSliderCanAttackAlongDelta(slider.type, from.row - sliderSq.row, from.col - sliderSq.col))
                        return false;
                    const int victimValue = ChesskitPieceUnitValue(victim.type);
                    if (victimValue <= pinnedValue || victim.type == PieceType::King)
                        return false;
                    if (why)
                    {
                        std::ostringstream out;
                        out << captureUci << " unpins " << ChesskitPieceTypeDebugName(victim.type)
                            << " behind " << ChesskitPieceTypeDebugName(pinned.type);
                        *why = out.str();
                    }
                    return true;
                };

            if (checkPair(aSq, aPiece, bSq, bPiece) || checkPair(bSq, bPiece, aSq, aPiece))
                return true;
        }

        return false;
    }

    std::vector<std::string> ChesskitLegalUciMovesFromBoard(const Board& board, PieceColor turn, Square enPassant) const
    {
        std::vector<std::string> moves;
        if (turn == PieceColor::None)
            return moves;

        const auto addIfLegal = [&](const std::string& uci)
            {
                if (uci.size() < 4)
                    return;
                Board after = board;
                Square ep = enPassant;
                ChesskitApplyUciMoveToBoard(after, uci, ep);
                if (!IsKingInCheck(after, turn))
                    moves.push_back(uci);
            };

        const auto addPromotionsOrMove = [&](Square from, Square to, Piece piece)
            {
                std::string base = SquareToUci(from) + SquareToUci(to);
                const bool promotes = piece.type == PieceType::Pawn && (to.row == 0 || to.row == 7);
                if (!promotes)
                {
                    addIfLegal(base);
                    return;
                }
                for (char promo : { 'q', 'r', 'b', 'n' })
                    addIfLegal(base + promo);
            };

        const auto canMoveTo = [&](int row, int col, PieceColor color) -> bool
            {
                if (!ChesskitSquareIsOnBoard(row, col))
                    return false;
                const Piece target = board[row][col];
                return target.type == PieceType::None || (target.color != color && target.type != PieceType::King);
            };

        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                const Square from{ row, col };
                const Piece piece = board[row][col];
                if (piece.type == PieceType::None || piece.color != turn)
                    continue;

                if (piece.type == PieceType::Pawn)
                {
                    const int dir = turn == PieceColor::White ? -1 : 1;
                    const int startRow = turn == PieceColor::White ? 6 : 1;
                    const int oneRow = row + dir;
                    if (ChesskitSquareIsOnBoard(oneRow, col) && board[oneRow][col].type == PieceType::None)
                    {
                        addPromotionsOrMove(from, Square{ oneRow, col }, piece);
                        const int twoRow = row + dir * 2;
                        if (row == startRow && ChesskitSquareIsOnBoard(twoRow, col) && board[twoRow][col].type == PieceType::None)
                            addIfLegal(SquareToUci(from) + SquareToUci(Square{ twoRow, col }));
                    }

                    for (int dc : { -1, 1 })
                    {
                        const int targetRow = row + dir;
                        const int targetCol = col + dc;
                        if (!ChesskitSquareIsOnBoard(targetRow, targetCol))
                            continue;
                        const Square to{ targetRow, targetCol };
                        const Piece target = board[targetRow][targetCol];
                        if (target.type != PieceType::None && target.color != turn && target.type != PieceType::King)
                            addPromotionsOrMove(from, to, piece);
                        else if (enPassant.valid() && to == enPassant)
                            addIfLegal(SquareToUci(from) + SquareToUci(to));
                    }
                    continue;
                }

                if (piece.type == PieceType::Knight)
                {
                    static constexpr int offsets[8][2] = {
                        { -2, -1 }, { -2, 1 }, { -1, -2 }, { -1, 2 },
                        { 1, -2 }, { 1, 2 }, { 2, -1 }, { 2, 1 }
                    };
                    for (const auto& offset : offsets)
                    {
                        const int tr = row + offset[0];
                        const int tc = col + offset[1];
                        if (canMoveTo(tr, tc, turn))
                            addIfLegal(SquareToUci(from) + SquareToUci(Square{ tr, tc }));
                    }
                    continue;
                }

                if (piece.type == PieceType::King)
                {
                    for (int dr = -1; dr <= 1; ++dr)
                    {
                        for (int dc = -1; dc <= 1; ++dc)
                        {
                            if (dr == 0 && dc == 0)
                                continue;
                            const int tr = row + dr;
                            const int tc = col + dc;
                            if (canMoveTo(tr, tc, turn))
                                addIfLegal(SquareToUci(from) + SquareToUci(Square{ tr, tc }));
                        }
                    }
                    continue;
                }

                const int(*dirs)[2] = nullptr;
                int dirCount = 0;
                if (piece.type == PieceType::Bishop)
                {
                    dirs = bishopDirections_;
                    dirCount = 4;
                }
                else if (piece.type == PieceType::Rook)
                {
                    dirs = rookDirections_;
                    dirCount = 4;
                }
                else if (piece.type == PieceType::Queen)
                {
                    dirs = queenDirections_;
                    dirCount = 8;
                }

                if (!dirs)
                    continue;

                for (int i = 0; i < dirCount; ++i)
                {
                    int tr = row + dirs[i][0];
                    int tc = col + dirs[i][1];
                    while (ChesskitSquareIsOnBoard(tr, tc))
                    {
                        const Piece target = board[tr][tc];
                        if (target.type == PieceType::None)
                        {
                            addIfLegal(SquareToUci(from) + SquareToUci(Square{ tr, tc }));
                        }
                        else
                        {
                            if (target.color != turn && target.type != PieceType::King)
                                addIfLegal(SquareToUci(from) + SquareToUci(Square{ tr, tc }));
                            break;
                        }
                        tr += dirs[i][0];
                        tc += dirs[i][1];
                    }
                }
            }
        }

        std::sort(moves.begin(), moves.end());
        moves.erase(std::unique(moves.begin(), moves.end()), moves.end());
        return moves;
    }

    static bool ChesskitAnalyzedDeclinedLowerValueCaptureHasBrilliantOutcome(
        const std::string& afterFen,
        const StockfishAnalysisResult& afterAnalysis,
        PieceColor mover,
        int materialBeforeInitialMove,
        const std::vector<std::string>& legalCaptureUcis,
        int minimumPlyForMaterialGoal = 0,
        std::wstring* outcomeNote = nullptr,
        std::string* outDeclineMove = nullptr,
        std::string* outPv = nullptr)
    {
        if (outcomeNote)
            outcomeNote->clear();
        if (outDeclineMove)
            outDeclineMove->clear();
        if (outPv)
            outPv->clear();

        if (!afterAnalysis.ok || afterAnalysis.engineError || afterAnalysis.timedOut)
            return false;

        std::string topPv;
        if (!afterAnalysis.lines.empty() && !afterAnalysis.lines[0].pv.empty())
            topPv = afterAnalysis.lines[0].pv;

        std::string firstMove = FirstMoveFromPv(topPv);
        if (firstMove.empty())
            firstMove = afterAnalysis.bestMove;
        if (firstMove.empty())
            return false;

        // This narrow branch only applies when the engine's best reply declines
        // the recapture of the sacrificed piece. If the top move takes it, the
        // regular capture-path verification owns the Brilliant decision.
        if (ChesskitMoveMatchesAnyByFromTo(firstMove, legalCaptureUcis))
            return false;

        Board lineBoard{};
        PieceColor turn = PieceColor::White;
        Square lineEnPassant{};
        if (!ChesskitParseFenBoard(afterFen, lineBoard, turn, lineEnPassant))
            return false;

        std::vector<std::string> pvMoves = SplitUciPvMoves(topPv);
        if (pvMoves.empty())
            pvMoves.push_back(firstMove);

        bool queenCapturedByMover = false;
        int firstMaterialGoalPly = 0;
        int firstMaterialGoalGain = 0;
        bool firstMaterialGoalWasQueen = false;
        int plyAfterSacrifice = 0;
        for (const std::string& move : pvMoves)
        {
            PieceColor capturingColor = PieceColor::None;
            PieceType capturedType = PieceType::None;
            if (ChesskitMoveCaptures(lineBoard, move, lineEnPassant, capturingColor, capturedType))
            {
                if (capturingColor == mover && capturedType == PieceType::Queen)
                    queenCapturedByMover = true;
            }

            ChesskitApplyUciMoveToBoard(lineBoard, move, lineEnPassant);
            ++plyAfterSacrifice;

            const int currentMaterial = ChesskitMaterialForMover(lineBoard, mover);
            const int currentGain = currentMaterial - materialBeforeInitialMove;
            const bool significant = currentGain >= 5;
            const bool queenEnough = queenCapturedByMover && currentGain >= 2;
            if (firstMaterialGoalPly == 0 && (significant || queenEnough))
            {
                firstMaterialGoalPly = plyAfterSacrifice;
                firstMaterialGoalGain = currentGain;
                firstMaterialGoalWasQueen = queenEnough;
            }
        }

        const bool mateForMover =
            afterAnalysis.hasMate &&
            ((mover == PieceColor::White && afterAnalysis.whiteMate > 0) ||
                (mover == PieceColor::Black && afterAnalysis.whiteMate < 0));

        const int finalMaterial = ChesskitMaterialForMover(lineBoard, mover);
        const int materialGain = finalMaterial - materialBeforeInitialMove;
        const bool winsSignificantMaterial = materialGain >= 5;
        const bool winsQueenAndEnoughMaterial = queenCapturedByMover && materialGain >= 2;

        if ((winsSignificantMaterial || winsQueenAndEnoughMaterial) &&
            !mateForMover &&
            minimumPlyForMaterialGoal > 0 &&
            firstMaterialGoalPly > 0 &&
            firstMaterialGoalPly < minimumPlyForMaterialGoal)
        {
            if (outcomeNote)
            {
                *outcomeNote = L"decline " + Utf8ToWide(firstMove) + L" -> ";
                *outcomeNote += firstMaterialGoalWasQueen
                    ? (L"queen +" + std::to_wstring(firstMaterialGoalGain) + L" material too early at ply " + std::to_wstring(firstMaterialGoalPly))
                    : (L"+" + std::to_wstring(firstMaterialGoalGain) + L" material too early at ply " + std::to_wstring(firstMaterialGoalPly));
            }
            return false;
        }

        if (!(mateForMover || winsSignificantMaterial || winsQueenAndEnoughMaterial))
        {
            if (outcomeNote)
            {
                if (queenCapturedByMover)
                    *outcomeNote = L"decline " + Utf8ToWide(firstMove) + L" -> queen only +" + std::to_wstring(materialGain) + L" material";
                else
                    *outcomeNote = L"decline " + Utf8ToWide(firstMove) + L" -> only +" + std::to_wstring(materialGain) + L" material";
            }
            return false;
        }

        if (outDeclineMove)
            *outDeclineMove = firstMove;
        if (outPv)
            *outPv = topPv;
        if (outcomeNote)
        {
            *outcomeNote = L"decline " + Utf8ToWide(firstMove) + L" -> ";
            if (mateForMover)
                *outcomeNote += L"mate in " + std::to_wstring(std::abs(afterAnalysis.whiteMate));
            else if (winsQueenAndEnoughMaterial)
                *outcomeNote += L"queen +" + std::to_wstring(materialGain) + L" material";
            else
                *outcomeNote += L"+" + std::to_wstring(materialGain) + L" material";
        }
        return true;
    }

    static bool ChesskitSacrificeBaitCandidate(
        const std::string& beforeFen,
        const std::string& afterFen,
        const std::string& playedUci,
        PieceColor mover,
        bool* outLowerValueCapture = nullptr,
        bool* outHangingAfterMove = nullptr,
        bool* outHigherValueCapturableByLower = nullptr)
    {
        if (outLowerValueCapture)
            *outLowerValueCapture = false;
        if (outHangingAfterMove)
            *outHangingAfterMove = false;
        if (outHigherValueCapturableByLower)
            *outHigherValueCapturableByLower = false;

        if (playedUci.size() < 4)
            return false;

        Board beforeBoard{};
        PieceColor beforeTurn = PieceColor::White;
        Square beforeEnPassant{};
        if (!ChesskitParseFenBoard(beforeFen, beforeBoard, beforeTurn, beforeEnPassant))
            return false;

        Board afterBoard{};
        PieceColor afterTurn = PieceColor::White;
        Square afterEnPassant{};
        if (!ChesskitParseFenBoard(afterFen, afterBoard, afterTurn, afterEnPassant))
            return false;

        const Square from = UciToSquare(playedUci, 0);
        const Square to = UciToSquare(playedUci, 2);
        if (!from.valid() || !to.valid())
            return false;

        const Piece moving = beforeBoard[from.row][from.col];
        if (moving.type == PieceType::None || moving.color != mover)
            return false;

        const Piece landed = afterBoard[to.row][to.col];
        if (landed.type == PieceType::None || landed.color != mover)
            return false;

        const PieceColor opponent = mover == PieceColor::White ? PieceColor::Black : PieceColor::White;
        const int opponentAttackers = ChesskitCountAttackers(afterBoard, to, opponent);
        if (opponentAttackers <= 0)
            return false;

        const int defendersAfterMove = ChesskitCountAttackers(afterBoard, to, mover, to);
        const bool hangingAfterMove = defendersAfterMove == 0;

        const int movedValue = ChesskitPieceUnitValue(landed.type);
        bool higherValueCapturableByLower = false;
        if (movedValue > 0)
        {
            for (int row = 0; row < 8 && !higherValueCapturableByLower; ++row)
            {
                for (int col = 0; col < 8; ++col)
                {
                    const Square attackerFrom{ row, col };
                    const Piece attacker = afterBoard[row][col];
                    if (attacker.type == PieceType::None || attacker.color != opponent)
                        continue;

                    const int attackerValue = ChesskitPieceUnitValue(attacker.type);
                    if (attackerValue <= 0 || attackerValue >= movedValue)
                        continue;

                    if (ChesskitPieceAttacksSquare(afterBoard, attackerFrom, to))
                    {
                        higherValueCapturableByLower = true;
                        break;
                    }
                }
            }
        }

        Piece captured = beforeBoard[to.row][to.col];
        if (moving.type == PieceType::Pawn && to == beforeEnPassant && from.col != to.col && captured.type == PieceType::None)
            captured = beforeBoard[from.row][to.col];

        bool lowerValueCapture = false;
        if (captured.type != PieceType::None && captured.color == opponent)
        {
            const int movingValue = ChesskitPieceUnitValue(moving.type);
            const int capturedValue = ChesskitPieceUnitValue(captured.type);
            // Full Brilliant sacrifice definition:
            // a higher-value piece intentionally takes lower material, whether
            // the moved piece is defended or hanging afterward. Opponent
            // recaptures are engine-tested before classifying.
            lowerValueCapture = movingValue > 0 && capturedValue > 0 && movingValue > capturedValue;
        }

        if (outLowerValueCapture)
            *outLowerValueCapture = lowerValueCapture;
        if (outHangingAfterMove)
            *outHangingAfterMove = hangingAfterMove;
        if (outHigherValueCapturableByLower)
            *outHigherValueCapturableByLower = higherValueCapturableByLower;

        return lowerValueCapture || hangingAfterMove || higherValueCapturableByLower;
    }


    static bool ChesskitTrapContinuationWinsQueenOrMate(const std::string& beforeFen, const std::string& playedUci, const StockfishAnalysisResult& after, PieceColor mover)
    {
        if (playedUci.size() < 4 || after.lines.empty() || after.lines[0].pv.empty())
            return false;

        Board board{};
        PieceColor turn = PieceColor::White;
        Square enPassant{};
        if (!ChesskitParseFenBoard(beforeFen, board, turn, enPassant))
            return false;

        const Square from = UciToSquare(playedUci, 0);
        const Square target = UciToSquare(playedUci, 2);
        if (!from.valid() || !target.valid())
            return false;

        const Piece movedPieceBefore = board[from.row][from.col];
        if (movedPieceBefore.type == PieceType::None || movedPieceBefore.color != mover)
            return false;

        ChesskitApplyUciMoveToBoard(board, playedUci, enPassant);
        const Piece movedPieceAfter = board[target.row][target.col];
        if (movedPieceAfter.type == PieceType::None || movedPieceAfter.color != mover)
            return false;

        const PieceColor opponent = mover == PieceColor::White ? PieceColor::Black : PieceColor::White;
        bool lowerValueCapture = false;
        bool hangingAfterMove = false;
        const std::string afterMoveFen = ChesskitBuildFenFromBoard(board, opponent, enPassant, 0, 1);
        if (!ChesskitSacrificeBaitCandidate(beforeFen, afterMoveFen, playedUci, mover, &lowerValueCapture, &hangingAfterMove))
            return false;

        const std::vector<std::string> pvMoves = SplitUciPvMoves(after.lines[0].pv);
        if (pvMoves.empty())
            return false;

        PieceType firstCapturedType = PieceType::None;
        if (!ChesskitMoveCapturesTargetSquare(board, pvMoves[0], enPassant, target, opponent, firstCapturedType))
            return false;

        const int startingMaterial = ChesskitMaterialForMover(board, mover);

        Board lineBoard = board;
        Square lineEnPassant = enPassant;
        ChesskitApplyUciMoveToBoard(lineBoard, pvMoves[0], lineEnPassant);

        const bool mateForMover =
            after.hasMate &&
            ((mover == PieceColor::White && after.whiteMate > 0) ||
                (mover == PieceColor::Black && after.whiteMate < 0));

        bool queenCapturedByMover = false;
        for (size_t i = 1; i < pvMoves.size(); ++i)
        {
            PieceColor capturingColor = PieceColor::None;
            PieceType capturedType = PieceType::None;
            if (ChesskitMoveCaptures(lineBoard, pvMoves[i], lineEnPassant, capturingColor, capturedType))
            {
                if (capturingColor == mover && capturedType == PieceType::Queen)
                    queenCapturedByMover = true;
            }

            ChesskitApplyUciMoveToBoard(lineBoard, pvMoves[i], lineEnPassant);
        }

        const int finalMaterial = ChesskitMaterialForMover(lineBoard, mover);
        const int materialGain = finalMaterial - startingMaterial;
        const bool winsSignificantMaterial = materialGain >= 5;
        const bool winsQueenAndEnoughMaterial = queenCapturedByMover && materialGain >= 2;

        return mateForMover || winsSignificantMaterial || winsQueenAndEnoughMaterial;
    }

    static bool ChesskitIsSimplePieceRecapture(const std::string& fenTwoMovesAgo, const std::string& previousUci, const std::string& currentUci)
    {
        if (fenTwoMovesAgo.empty() || previousUci.size() < 4 || currentUci.size() < 4)
            return false;

        const Square previousTo = UciToSquare(previousUci, 2);
        const Square currentTo = UciToSquare(currentUci, 2);
        if (!previousTo.valid() || !currentTo.valid() || previousTo != currentTo)
            return false;

        Board board{};
        PieceColor turn = PieceColor::White;
        Square ep{};
        if (!ChesskitParseFenBoard(fenTwoMovesAgo, board, turn, ep))
            return false;

        return board[previousTo.row][previousTo.col].type != PieceType::None;
    }

    static bool ChesskitIsPieceSacrifice(const std::string& fen, const std::string& playedMove, const StockfishAnalysisResult& after)
    {
        std::string bestLinePvToPlay;
        if (!after.lines.empty())
            bestLinePvToPlay = after.lines[0].pv;
        if (bestLinePvToPlay.empty())
            return false;

        Board board{};
        PieceColor turn = PieceColor::White;
        Square enPassant{};
        if (!ChesskitParseFenBoard(fen, board, turn, enPassant))
            return false;

        const bool whiteToPlay = turn == PieceColor::White;
        const int startingMaterialDifference = ChesskitMaterialDifference(board);

        std::vector<std::string> moves;
        moves.push_back(playedMove);
        const std::vector<std::string> pvMoves = SplitUciPvMoves(bestLinePvToPlay);
        moves.insert(moves.end(), pvMoves.begin(), pvMoves.end());

        if (moves.size() % 2 == 1)
            moves.pop_back();

        int nonCapturingMovesTemp = 1;
        std::vector<PieceType> capturedByWhite;
        std::vector<PieceType> capturedByBlack;

        for (const std::string& move : moves)
        {
            PieceColor capturingColor = PieceColor::None;
            PieceType capturedType = PieceType::None;
            if (ChesskitMoveCaptures(board, move, enPassant, capturingColor, capturedType))
            {
                if (capturingColor == PieceColor::White)
                    capturedByWhite.push_back(capturedType);
                else if (capturingColor == PieceColor::Black)
                    capturedByBlack.push_back(capturedType);
                nonCapturingMovesTemp = 1;
            }
            else
            {
                --nonCapturingMovesTemp;
                if (nonCapturingMovesTemp < 0)
                    break;
            }

            ChesskitApplyUciMoveToBoard(board, move, enPassant);
        }

        for (size_t i = 0; i < capturedByWhite.size();)
        {
            auto found = std::find(capturedByBlack.begin(), capturedByBlack.end(), capturedByWhite[i]);
            if (found != capturedByBlack.end())
            {
                capturedByBlack.erase(found);
                capturedByWhite.erase(capturedByWhite.begin() + static_cast<std::ptrdiff_t>(i));
            }
            else
            {
                ++i;
            }
        }

        std::vector<PieceType> remaining = capturedByWhite;
        remaining.insert(remaining.end(), capturedByBlack.begin(), capturedByBlack.end());

        if (std::abs(static_cast<int>(capturedByWhite.size()) - static_cast<int>(capturedByBlack.size())) <= 1 &&
            std::all_of(remaining.begin(), remaining.end(), [](PieceType type) { return type == PieceType::Pawn; }))
        {
            return false;
        }

        const int endingMaterialDifference = ChesskitMaterialDifference(board);
        const int materialDiff = endingMaterialDifference - startingMaterialDifference;
        const int materialDiffPlayerRelative = whiteToPlay ? materialDiff : -materialDiff;
        return materialDiffPlayerRelative < 0;
    }

    static bool ChesskitIsLosingOrAlternateCompletelyWinning(double positionWinPercentage, double alternativeWinPercentage, bool isWhiteMove)
    {
        const bool isLosing = isWhiteMove
            ? positionWinPercentage < 50.0
            : positionWinPercentage > 50.0;
        const bool alternateCompletelyWinning = isWhiteMove
            ? alternativeWinPercentage > 97.0
            : alternativeWinPercentage < 3.0;
        return isLosing || alternateCompletelyWinning;
    }

    static bool ChesskitHasChangedGameOutcome(double lastWinPercentage, double positionWinPercentage, bool isWhiteMove)
    {
        const double diff = (positionWinPercentage - lastWinPercentage) * (isWhiteMove ? 1.0 : -1.0);
        return diff > 10.0 &&
            ((lastWinPercentage < 50.0 && positionWinPercentage > 50.0) ||
                (lastWinPercentage > 50.0 && positionWinPercentage < 50.0));
    }

    static bool ChesskitIsOnlyGoodMove(double positionWinPercentage, double alternativeWinPercentage, bool isWhiteMove)
    {
        const double diff = (positionWinPercentage - alternativeWinPercentage) * (isWhiteMove ? 1.0 : -1.0);
        return diff > 10.0;
    }


    static bool ChesskitIsPerfectMove(double lastWinPercentage, double positionWinPercentage, bool isWhiteMove, bool hasAlternative, double alternativeWinPercentage, const std::string& fenTwoMovesAgo, const std::string& previousUci, const std::string& currentUci)
    {
        if (!hasAlternative)
            return false;

        const double diff = (positionWinPercentage - lastWinPercentage) * (isWhiteMove ? 1.0 : -1.0);
        if (diff < -2.0)
            return false;

        if (!fenTwoMovesAgo.empty() && !previousUci.empty() &&
            ChesskitIsSimplePieceRecapture(fenTwoMovesAgo, previousUci, currentUci))
        {
            return false;
        }

        if (ChesskitIsLosingOrAlternateCompletelyWinning(positionWinPercentage, alternativeWinPercentage, isWhiteMove))
            return false;

        return ChesskitHasChangedGameOutcome(lastWinPercentage, positionWinPercentage, isWhiteMove) ||
            ChesskitIsOnlyGoodMove(positionWinPercentage, alternativeWinPercentage, isWhiteMove);
    }

    static MoveQualityResult EvaluateMoveQuality(const StockfishAnalysisResult& before, const StockfishAnalysisResult& after, PieceColor mover, const std::string& playedUci, const std::string& beforeFen, const std::string& fenTwoMovesAgo, const std::string& previousUci)
    {
        MoveQualityResult result{};
        if (!before.ok || !after.ok)
        {
            result.kind = MoveQualityKind::AnalysisUnavailable;
            return result;
        }

        result.lossCp = ChesskitMoveAccuracyLossCp(before, after, mover);
        result.engineTopMove = (!before.bestMove.empty() && before.bestMove == playedUci) ||
            (!before.lines.empty() && FirstMoveFromPv(before.lines[0].pv) == playedUci);

        const double lastPositionWinPercentage = ChesskitPositionWinPercentage(before);
        const double positionWinPercentage = ChesskitPositionWinPercentage(after);
        const bool isWhiteMove = mover == PieceColor::White;
        const double winPercentageDiff = (positionWinPercentage - lastPositionWinPercentage) * (isWhiteMove ? 1.0 : -1.0);

        result.beforeWinPercentage = lastPositionWinPercentage;
        result.afterWinPercentage = positionWinPercentage;
        result.winPercentageLoss = std::max(0.0, -winPercentageDiff);

        double alternativeWinPercentage = 0.0;
        result.hasAlternative = TryGetChesskitAlternativeLineWinPercentage(before, playedUci, alternativeWinPercentage);
        result.alternativeWinPercentage = result.hasAlternative ? alternativeWinPercentage : 50.0;

        if (ChesskitTopEngineMoveIsPerfectByEvalGain(before, after, mover, result.engineTopMove))
        {
            result.kind = MoveQualityKind::Great; // Perfect: top engine move improves eval by >= 125 cp
            return result;
        }

        if (ChesskitIsPerfectMove(
            lastPositionWinPercentage,
            positionWinPercentage,
            isWhiteMove,
            result.hasAlternative,
            alternativeWinPercentage,
            fenTwoMovesAgo,
            previousUci,
            playedUci))
        {
            result.kind = MoveQualityKind::Great; // Chesskit Perfect
            return result;
        }

        if (result.engineTopMove)
        {
            result.kind = MoveQualityKind::Best;
            return result;
        }

        result.kind = ChesskitBasicClassification(winPercentageDiff);
        return result;
    }

    static bool TryGetPlayedMoveLineFromSinglePass(const StockfishAnalysisResult& before, const std::string& playedUci, StockfishAnalysisLine& outLine)
    {
        for (const StockfishAnalysisLine& line : before.lines)
        {
            if (line.pv.empty())
                continue;
            if (FirstMoveFromPv(line.pv) != playedUci)
                continue;
            outLine = line;
            return true;
        }
        return false;
    }

    static StockfishAnalysisResult BuildSinglePassPlayedMoveResult(const StockfishAnalysisResult& before, const std::string& playedUci)
    {
        StockfishAnalysisResult result = before;
        StockfishAnalysisLine playedLine{};
        if (TryGetPlayedMoveLineFromSinglePass(before, playedUci, playedLine))
        {
            result.whiteScoreCp = playedLine.whiteScoreCp;
            result.hasMate = playedLine.hasMate;
            result.whiteMate = playedLine.whiteMate;
            result.reachedDepth = playedLine.reachedDepth > 0 ? playedLine.reachedDepth : before.reachedDepth;
            result.bestMove = playedUci;
            result.lines.clear();
            result.lines.push_back(playedLine);
        }
        return result;
    }

    static MoveQualityResult EvaluateMoveQualityFromSinglePositionAnalysis(const StockfishAnalysisResult& before, PieceColor mover, const std::string& playedUci, const std::string& beforeFen, const std::string& fenTwoMovesAgo, const std::string& previousUci)
    {
        MoveQualityResult result{};
        if (!before.ok)
        {
            result.kind = MoveQualityKind::AnalysisUnavailable;
            return result;
        }

        const bool isWhiteMove = mover == PieceColor::White;
        result.engineTopMove = (!before.bestMove.empty() && before.bestMove == playedUci) ||
            (!before.lines.empty() && FirstMoveFromPv(before.lines[0].pv) == playedUci);

        const double lastPositionWinPercentage = ChesskitPositionWinPercentage(before);
        double positionWinPercentage = lastPositionWinPercentage;
        int bestWhiteScore = before.ScoreForComparisons();
        int playedWhiteScore = bestWhiteScore;
        bool foundPlayedLine = false;

        if (!before.lines.empty() && !before.lines[0].pv.empty())
            bestWhiteScore = ScoreForComparison(before.lines[0].hasMate, before.lines[0].whiteMate, before.lines[0].whiteScoreCp);

        StockfishAnalysisLine playedLine{};
        if (TryGetPlayedMoveLineFromSinglePass(before, playedUci, playedLine))
        {
            foundPlayedLine = true;
            playedWhiteScore = ScoreForComparison(playedLine.hasMate, playedLine.whiteMate, playedLine.whiteScoreCp);
            positionWinPercentage = ChesskitLineWinPercentage(playedLine);
        }
        else if (result.engineTopMove)
        {
            foundPlayedLine = true;
            playedWhiteScore = bestWhiteScore;
            positionWinPercentage = lastPositionWinPercentage;
        }
        else if (!before.lines.empty())
        {
            // Single-pass fallback: if the played move is not in the requested MultiPV,
            // do not start a second engine search. Treat the loss as at least slightly
            // worse than the worst visible line so the UI can still show a marker while
            // making it clear that it came from the one original search only.
            const StockfishAnalysisLine& worstLine = before.lines.back();
            const int worstWhiteScore = ScoreForComparison(worstLine.hasMate, worstLine.whiteMate, worstLine.whiteScoreCp);
            const int bestMoverScore = mover == PieceColor::White ? bestWhiteScore : -bestWhiteScore;
            const int worstMoverScore = mover == PieceColor::White ? worstWhiteScore : -worstWhiteScore;
            const int lowerBoundLoss = std::max(80, bestMoverScore - worstMoverScore + 25);
            playedWhiteScore = mover == PieceColor::White ? (bestWhiteScore - lowerBoundLoss) : (bestWhiteScore + lowerBoundLoss);
            positionWinPercentage = ChesskitLineWinPercentage(false, 0, playedWhiteScore);
        }

        const int bestMoverScore = mover == PieceColor::White ? bestWhiteScore : -bestWhiteScore;
        const int playedMoverScore = mover == PieceColor::White ? playedWhiteScore : -playedWhiteScore;
        result.lossCp = std::max(0, bestMoverScore - playedMoverScore);

        const double winPercentageDiff = (positionWinPercentage - lastPositionWinPercentage) * (isWhiteMove ? 1.0 : -1.0);
        result.beforeWinPercentage = lastPositionWinPercentage;
        result.afterWinPercentage = positionWinPercentage;
        result.winPercentageLoss = std::max(0.0, -winPercentageDiff);

        double alternativeWinPercentage = 0.0;
        result.hasAlternative = TryGetChesskitAlternativeLineWinPercentage(before, playedUci, alternativeWinPercentage);
        result.alternativeWinPercentage = result.hasAlternative ? alternativeWinPercentage : 50.0;

        if (ChesskitTopEngineMoveIsPerfectBySinglePassEvalGap(before, mover, playedUci, result.engineTopMove))
        {
            result.kind = MoveQualityKind::Great; // Perfect: top engine move is >= 125 cp better than the next line
            return result;
        }

        if (foundPlayedLine && ChesskitIsPerfectMove(
            lastPositionWinPercentage,
            positionWinPercentage,
            isWhiteMove,
            result.hasAlternative,
            alternativeWinPercentage,
            fenTwoMovesAgo,
            previousUci,
            playedUci))
        {
            result.kind = MoveQualityKind::Great; // Chesskit Perfect
            return result;
        }

        if (result.engineTopMove)
        {
            result.kind = MoveQualityKind::Best;
            return result;
        }

        if (foundPlayedLine)
            result.kind = ChesskitBasicClassification(winPercentageDiff);
        else
            result.kind = MoveQualityKindFromLoss(result.lossCp, false);
        return result;
    }

    static bool IsPotentialBrilliantCandidateFromBoardOnly(const std::string& beforeFen, const std::string& afterFen, const std::string& playedUci, PieceColor mover)
    {
        return ChesskitSacrificeBaitCandidate(beforeFen, afterFen, playedUci, mover);
    }

    static std::wstring MoveQualityKindText(MoveQualityKind kind)
    {
        switch (kind)
        {
        case MoveQualityKind::ByTheBook: return L"Opening";
        case MoveQualityKind::Brilliant: return L"Brilliant";
        case MoveQualityKind::Best: return L"Best";
        case MoveQualityKind::Excellent: return L"Excellent";
        case MoveQualityKind::Great: return L"Perfect";
        case MoveQualityKind::Good: return L"Okay";
        case MoveQualityKind::Inaccuracy: return L"Inaccuracy";
        case MoveQualityKind::Mistake: return L"Mistake";
        case MoveQualityKind::Blunder: return L"Blunder";
        case MoveQualityKind::AnalysisUnavailable: return L"Analysis unavailable";
        default: return L"";
        }
    }

    static std::wstring FormatMoveQualityText(const MoveQualityResult& result)
    {
        std::wstring label = MoveQualityKindText(result.kind);
        if (result.kind == MoveQualityKind::AnalysisUnavailable ||
            result.kind == MoveQualityKind::ByTheBook)
        {
            return label;
        }

        std::wostringstream out;
        out << label
            << L" (lost "
            << std::fixed << std::setprecision(2) << result.winPercentageLoss
            << L"% win chance, "
            << result.lossCp << L" cp";
        if (result.engineTopMove)
            out << L", engine top move";
        if (result.trapSacrifice)
            out << L", trap sacrifice";
        out << L")";
        return out.str();
    }

    static std::wstring MarkerTextForMoveQuality(MoveQualityKind kind, bool engineTopMove)
    {
        if (engineTopMove && kind == MoveQualityKind::Best)
            return L"*";

        switch (kind)
        {
        case MoveQualityKind::ByTheBook: return L"op";
        case MoveQualityKind::Brilliant: return L"!!";
        case MoveQualityKind::Best: return L"*";
        case MoveQualityKind::Excellent: return L"++";
        case MoveQualityKind::Great: return L"!";
        case MoveQualityKind::Good: return L"ok";
        case MoveQualityKind::Inaccuracy: return L"?!";
        case MoveQualityKind::Mistake: return L"??";
        case MoveQualityKind::Blunder: return L"???";
        case MoveQualityKind::AnalysisUnavailable: return L"?";
        default: return L"";
        }
    }

    static D2D1_COLOR_F BadgeColorForMoveQuality(MoveQualityKind kind, bool engineTopMove)
    {
        if (kind == MoveQualityKind::ByTheBook)
            return D2D1::ColorF(0x8D6E63);
        if ((engineTopMove && kind == MoveQualityKind::Best) || kind == MoveQualityKind::Best)
            return D2D1::ColorF(0x2ECC71); // Chesskit best = green

        switch (kind)
        {
        case MoveQualityKind::ByTheBook: return D2D1::ColorF(0x8D6E63);
        case MoveQualityKind::Brilliant: return D2D1::ColorF(0x00E5FF); // Chesskit splendid
        case MoveQualityKind::Excellent: return D2D1::ColorF(0x8BC34A); // light green
        case MoveQualityKind::Great: return D2D1::ColorF(0x2196F3); // Chesskit perfect
        case MoveQualityKind::Good: return D2D1::ColorF(0x4CAF50); // Chesskit okay
        case MoveQualityKind::Inaccuracy: return D2D1::ColorF(0xFFB74D);
        case MoveQualityKind::Mistake: return D2D1::ColorF(0xFB8C00);
        case MoveQualityKind::Blunder: return D2D1::ColorF(0xE53935);
        case MoveQualityKind::AnalysisUnavailable: return D2D1::ColorF(0x90A4AE);
        default: return D2D1::ColorF(0x607D8B);
        }
    }

    static bool UseDarkBadgeText(MoveQualityKind kind)
    {
        return kind == MoveQualityKind::ByTheBook ||
            kind == MoveQualityKind::Best ||
            kind == MoveQualityKind::Brilliant ||
            kind == MoveQualityKind::Excellent ||
            kind == MoveQualityKind::Inaccuracy;
    }

    static char FenSideToMove(const std::string& fen)
    {
        const size_t firstSpace = fen.find(' ');
        if (firstSpace == std::string::npos || firstSpace + 1 >= fen.size())
            return 'w';
        return fen[firstSpace + 1] == 'b' ? 'b' : 'w';
    }

    static std::string FenBoardAndSideKey(const std::string& fen)
    {
        std::istringstream input(fen);
        std::string board;
        std::string side;
        input >> board >> side;
        if (board.empty())
            return {};
        if (side.empty())
            side = "w";
        return board + " " + side;
    }

    static std::string FenBoardKey(const std::string& fen)
    {
        std::istringstream input(fen);
        std::string board;
        input >> board;
        return board;
    }

    static std::string FenWithSideToMove(const std::string& fen, char side)
    {
        std::istringstream input(fen);
        std::vector<std::string> fields;
        std::string field;
        while (input >> field)
            fields.push_back(field);

        if (fields.size() < 2)
            return fen;

        const bool changedSide = fields[1] != std::string(1, side);
        fields[1] = std::string(1, side);

        // If we force the opposite side to move, the previous en-passant target may no longer
        // be legal for that synthetic side-to-move position, so disable it for engine analysis.
        if (changedSide && fields.size() >= 4)
            fields[3] = "-";

        std::ostringstream out;
        for (size_t i = 0; i < fields.size(); ++i)
        {
            if (i > 0)
                out << ' ';
            out << fields[i];
        }
        return out.str();
    }


    struct HumanEloSpec
    {
        int elo = 2400;
        int multiPv = 12;
        int baseDepth = 14;
        int allowedLossCp = 120;
        double temperatureCp = 32.0;
        int strictRank = 8;
        int softLossCp = 90;
        double softLossMultiplier = 0.45;
        int hardLossCp = 180;
        double hardLossMultiplier = 0.12;
    };

    static HumanEloSpec HumanSpecForElo(int elo)
    {
        elo = ClampInt(elo, 600, 3600);

        // Fast selector spec:
        // - depth controls candidate quality
        // - MultiPV controls how many human alternatives exist
        // - allowedLoss/temperature still stay per Elo so every band has a distinct style
        if (elo >= 3200) return HumanEloSpec{ elo, 3, 18, 24, 5.5, 2, 30, 0.10, 55, 0.015 };
        if (elo >= 3000) return HumanEloSpec{ elo, 4, 16, 32, 7.0, 3, 40, 0.13, 70, 0.025 };
        if (elo >= 2800) return HumanEloSpec{ elo, 5, 16, 38, 8.5, 3, 48, 0.15, 82, 0.030 };
        if (elo >= 2600) return HumanEloSpec{ elo, 6, 14, 45, 10.0, 4, 55, 0.18, 95, 0.035 };
        if (elo >= 2400) return HumanEloSpec{ elo, 7, 14, 60, 14.0, 4, 70, 0.22, 120, 0.050 };
        if (elo >= 2200) return HumanEloSpec{ elo, 8, 12, 78, 19.0, 5, 90, 0.28, 150, 0.070 };
        if (elo >= 2000) return HumanEloSpec{ elo, 9, 12, 100, 26.0, 5, 115, 0.34, 185, 0.090 };
        if (elo >= 1800) return HumanEloSpec{ elo, 10, 10, 135, 36.0, 6, 150, 0.42, 230, 0.120 };
        if (elo >= 1600) return HumanEloSpec{ elo, 11, 10, 185, 52.0, 7, 205, 0.52, 310, 0.160 };
        if (elo >= 1400) return HumanEloSpec{ elo, 12, 8, 255, 74.0, 8, 280, 0.62, 430, 0.220 };
        if (elo >= 1200) return HumanEloSpec{ elo, 13, 8, 360, 105.0, 9, 390, 0.72, 590, 0.300 };
        if (elo >= 1000) return HumanEloSpec{ elo, 14, 6, 510, 150.0, 10, 550, 0.82, 820, 0.390 };
        return HumanEloSpec{ elo, 15, 6, 720, 215.0, 12, 770, 0.90, 1120, 0.500 };
    }

    static int HumanMultiPvForElo(int elo)
    {
        return HumanSpecForElo(elo).multiPv;
    }

    static int HumanBaseDepthForElo(int elo)
    {
        return HumanSpecForElo(elo).baseDepth;
    }

    static int HumanDepthForElo(int elo, int offset)
    {
        return ClampInt(HumanBaseDepthForElo(elo) + offset, 1, 64);
    }

    static int HumanAllowedLossCpForElo(int elo)
    {
        return HumanSpecForElo(elo).allowedLossCp;
    }

    static double HumanTemperatureCpForElo(int elo)
    {
        return HumanSpecForElo(elo).temperatureCp;
    }

    static int FullmoveNumberFromFen(const std::string& fen)
    {
        std::istringstream stream(fen);
        std::string field;
        int fullmove = 1;
        for (int i = 0; i < 5; ++i)
        {
            if (!(stream >> field))
                return fullmove;
        }
        if (stream >> fullmove)
            return std::max(1, fullmove);
        return 1;
    }

    static double HumanNaturalMoveBiasCp(const Board& board, PieceColor turn, const std::string& uci, int elo, int fullmove)
    {
        if (uci.size() < 4)
            return 0.0;
        elo = ClampInt(elo, 600, 3600);
        const bool openingish = fullmove <= 10;

        const Square from = UciToSquare(uci, 0);
        const Square to = UciToSquare(uci, 2);
        if (!from.valid() || !to.valid())
            return 0.0;

        const Piece moving = board[from.row][from.col];
        if (moving.type == PieceType::None || moving.color != turn)
            return 0.0;

        const Piece target = board[to.row][to.col];
        const bool isCapture = target.type != PieceType::None && target.color != moving.color;
        const int movingValue = PieceValue(moving.type);
        const int targetValue = isCapture ? PieceValue(target.type) : 0;
        double bias = 0.0;

        if (isCapture)
        {
            bias += 8.0;
            if (targetValue > movingValue)
                bias += 30.0;
            else if (targetValue == movingValue)
                bias += 10.0;
            else if (movingValue > targetValue + 250)
                bias -= 5.0;
        }

        const bool centralTo = (to.row >= 2 && to.row <= 5 && to.col >= 2 && to.col <= 5);
        if (centralTo)
            bias += 5.0;

        if (moving.type == PieceType::Pawn)
        {
            const bool fromHomePawn = (moving.color == PieceColor::White && from.row == 6) ||
                (moving.color == PieceColor::Black && from.row == 1);
            const bool centerFile = from.col == 3 || from.col == 4;
            const bool nearCenterFile = from.col == 2 || from.col == 5;
            const bool flankFile = from.col == 0 || from.col == 7;
            const bool knightFile = from.col == 1 || from.col == 6;
            if (!isCapture)
            {
                bias += 5.0;
                if (to.col >= 2 && to.col <= 5)
                    bias += 8.0;
                if (std::abs(to.row - from.row) == 2)
                    bias += 4.0;

                if (openingish && fromHomePawn)
                {
                    if (centerFile)
                        bias += elo >= 2200 ? 95.0 : 58.0;
                    else if (nearCenterFile)
                        bias += elo >= 2200 ? 38.0 : 24.0;
                    else if (flankFile)
                        bias -= elo >= 2000 ? 58.0 : 32.0;
                    else if (knightFile)
                        bias -= elo >= 2200 ? 26.0 : 14.0;
                }
            }
            if (to.row == 0 || to.row == 7)
                bias += 45.0;
        }
        else if (moving.type == PieceType::Knight || moving.type == PieceType::Bishop)
        {
            const bool fromBackRank = (moving.color == PieceColor::White && from.row == 7) ||
                (moving.color == PieceColor::Black && from.row == 0);
            const bool toBackRank = (moving.color == PieceColor::White && to.row == 7) ||
                (moving.color == PieceColor::Black && to.row == 0);
            if (fromBackRank && !toBackRank)
            {
                bias += 13.0;
                if (openingish)
                {
                    bias += elo >= 2200 ? 58.0 : 32.0;
                    if (to.col >= 2 && to.col <= 5)
                        bias += 22.0;
                }
            }
        }
        else if (moving.type == PieceType::King)
        {
            if (std::abs(to.col - from.col) == 2)
                bias += openingish ? 90.0 : 35.0; // Castling is a very human/normal move.
            else
                bias -= openingish && elo >= 1800 ? 42.0 : 12.0;
        }
        else if (moving.type == PieceType::Queen)
        {
            // Avoid making the bot look like it found a computer-only early queen sortie unless the eval likes it.
            const bool fromHome = (moving.color == PieceColor::White && from.row == 7 && from.col == 3) ||
                (moving.color == PieceColor::Black && from.row == 0 && from.col == 3);
            if (fromHome)
                bias -= openingish ? (elo >= 2000 ? 62.0 : 32.0) : 8.0;
        }
        else if (moving.type == PieceType::Rook)
        {
            const bool fromBackRank = (moving.color == PieceColor::White && from.row == 7) ||
                (moving.color == PieceColor::Black && from.row == 0);
            if (openingish && fromBackRank && !isCapture)
                bias -= elo >= 2000 ? 35.0 : 18.0;
        }

        // Lower-rated players are more likely to choose simple natural moves over the objectively best computer move.
        if (elo < 1800)
            bias *= 1.28;
        else if (elo < 2400)
            bias *= 1.10;
        else if (elo >= 3000)
            bias *= 0.52;
        else if (elo >= 2700)
            bias *= 0.68;

        return bias;
    }


    bool HumanApplyUciMoveToBoard(Board& board, PieceColor mover, const std::string& uci) const
    {
        if (uci.size() < 4)
            return false;

        const Square from = UciToSquare(uci, 0);
        const Square to = UciToSquare(uci, 2);
        if (!from.valid() || !to.valid())
            return false;

        Piece moving = board[from.row][from.col];
        if (moving.type == PieceType::None || moving.color != mover)
            return false;

        board[from.row][from.col] = Piece{};

        // Minimal board-only handling is enough here because candidates come from
        // engine-legal UCI moves.  This function is used for static human safety
        // checks, not for recording game state/castling rights.
        if (moving.type == PieceType::Pawn &&
            from.col != to.col &&
            board[to.row][to.col].type == PieceType::None &&
            InBounds(from.row, to.col))
        {
            board[from.row][to.col] = Piece{};
        }

        if (moving.type == PieceType::King && std::abs(to.col - from.col) == 2)
        {
            const int row = from.row;
            if (to.col == 6)
            {
                board[row][5] = board[row][7];
                board[row][7] = Piece{};
            }
            else if (to.col == 2)
            {
                board[row][3] = board[row][0];
                board[row][0] = Piece{};
            }
        }

        if (uci.size() >= 5)
        {
            const PieceType promotion = PromotionFromUciChar(uci[4]);
            if (promotion != PieceType::None)
                moving.type = promotion;
        }

        board[to.row][to.col] = moving;
        return true;
    }

    std::vector<Square> HumanCaptureTargetsForPiece(const Board& board, Square from, Piece piece, PieceColor victimColor) const
    {
        std::vector<Square> targets;
        if (!from.valid() || piece.type == PieceType::None || victimColor == PieceColor::None)
            return targets;

        const auto maybeAdd = [&](int row, int col)
            {
                if (!InBounds(row, col))
                    return;
                const Piece& target = board[row][col];
                if (target.type != PieceType::None &&
                    target.color == victimColor &&
                    target.type != PieceType::King)
                {
                    targets.push_back(Square{ row, col });
                }
            };

        if (piece.type == PieceType::Pawn)
        {
            const int dir = piece.color == PieceColor::White ? -1 : 1;
            maybeAdd(from.row + dir, from.col - 1);
            maybeAdd(from.row + dir, from.col + 1);
            return targets;
        }

        if (piece.type == PieceType::Knight)
        {
            static const int offsets[8][2] = {
                { -2, -1 }, { -2, 1 }, { -1, -2 }, { -1, 2 },
                { 1, -2 }, { 1, 2 }, { 2, -1 }, { 2, 1 }
            };
            for (const auto& offset : offsets)
                maybeAdd(from.row + offset[0], from.col + offset[1]);
            return targets;
        }

        if (piece.type == PieceType::King)
        {
            for (int dr = -1; dr <= 1; ++dr)
                for (int dc = -1; dc <= 1; ++dc)
                    if (dr != 0 || dc != 0)
                        maybeAdd(from.row + dr, from.col + dc);
            return targets;
        }

        const int(*dirs)[2] = nullptr;
        int dirCount = 0;
        if (piece.type == PieceType::Bishop)
        {
            dirs = bishopDirections_;
            dirCount = 4;
        }
        else if (piece.type == PieceType::Rook)
        {
            dirs = rookDirections_;
            dirCount = 4;
        }
        else if (piece.type == PieceType::Queen)
        {
            dirs = queenDirections_;
            dirCount = 8;
        }

        if (!dirs)
            return targets;

        for (int i = 0; i < dirCount; ++i)
        {
            int row = from.row + dirs[i][0];
            int col = from.col + dirs[i][1];
            while (InBounds(row, col))
            {
                const Piece& target = board[row][col];
                if (target.type != PieceType::None)
                {
                    if (target.color == victimColor && target.type != PieceType::King)
                        targets.push_back(Square{ row, col });
                    break;
                }
                row += dirs[i][0];
                col += dirs[i][1];
            }
        }

        return targets;
    }

    int HumanHighestThreatenedPieceValueFrom(const Board& board, Square from, Piece piece, PieceColor victimColor) const
    {
        int best = 0;
        for (Square target : HumanCaptureTargetsForPiece(board, from, piece, victimColor))
            best = std::max(best, PieceValue(board[target.row][target.col].type));
        return best;
    }

    int HumanImmediateTacticalRiskAfterMove(const Board& before, PieceColor mover, const std::string& uci) const
    {
        Board after = before;
        if (!HumanApplyUciMoveToBoard(after, mover, uci))
            return 0;

        const PieceColor opponent = Opponent(mover);
        int worstRisk = 0;

        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                const Piece attacker = after[row][col];
                if (attacker.type == PieceType::None || attacker.color != opponent)
                    continue;

                const Square from{ row, col };
                for (Square target : HumanCaptureTargetsForPiece(after, from, attacker, mover))
                {
                    const Piece captured = after[target.row][target.col];
                    const int capturedValue = PieceValue(captured.type);
                    if (capturedValue <= 0)
                        continue;

                    Board reply = after;
                    reply[row][col] = Piece{};
                    reply[target.row][target.col] = attacker;

                    const bool capturerCanBeCaptured = IsSquareAttacked(reply, target, mover);
                    const int followUpThreat = HumanHighestThreatenedPieceValueFrom(reply, target, attacker, mover);

                    int risk = capturedValue;
                    if (followUpThreat > 0)
                    {
                        int addedThreat = followUpThreat;
                        if (capturerCanBeCaptured)
                            addedThreat = std::max(0, followUpThreat - PieceValue(attacker.type));
                        risk += addedThreat;
                    }

                    // A low-value piece immediately taking high-value material is already
                    // a tactical red flag even without a discovered follow-up threat.
                    if (capturedValue >= PieceValue(attacker.type) + 250)
                        risk += capturedValue - PieceValue(attacker.type);

                    worstRisk = std::max(worstRisk, risk);
                }
            }
        }

        return worstRisk;
    }

    static int HumanLineScoreForMover(const StockfishSearchLine& line, PieceColor mover)
    {
        const int whiteScore = ScoreForComparison(line.hasMate, line.whiteMate, line.whiteScoreCp);
        return mover == PieceColor::White ? whiteScore : -whiteScore;
    }

    static DWORD HumanRandomSeed()
    {
        return GetTickCount() ^ (GetCurrentThreadId() * 2654435761u) ^ static_cast<DWORD>(std::chrono::high_resolution_clock::now().time_since_epoch().count());
    }

    static double HumanMajorLineChanceForCount(int lineCount)
    {
        lineCount = std::max(1, lineCount);
        if (lineCount <= 3)
            return 1.0 / static_cast<double>(lineCount);

        // 1-5 lines: median line gets 1/3.
        // 6-10 lines: median line gets 1/4.
        // 11-15 lines: median line gets 3/16, etc.
        const int reductions = std::max(0, (lineCount - 1) / 5);
        return (1.0 / 3.0) * std::pow(0.75, reductions);
    }

    static void HumanShiftLineWeightsWhenLosing(std::vector<double>& weights, int bestMoverScoreCp)
    {
        const int lineCount = static_cast<int>(weights.size());
        if (lineCount <= 1 || bestMoverScoreCp >= 0)
            return;

        const int losingCp = ClampInt(-bestMoverScoreCp, 0, 200);
        if (losingCp <= 0)
            return;

        // Losing pressure shifts up to 10 percentage points of the pie toward
        // the better half of the lines.  For 3 lines this boosts lines 1-2;
        // for 4 lines this boosts lines 1-2; for 5 lines this boosts lines 1-3.
        const double requestedShift = (static_cast<double>(losingCp) / 200.0) * 0.10;
        const int topCount = (lineCount + 1) / 2;
        const int bottomCount = lineCount - topCount;
        if (topCount <= 0 || bottomCount <= 0)
            return;

        double bottomMass = 0.0;
        for (int i = topCount; i < lineCount; ++i)
            bottomMass += std::max(0.0, weights[static_cast<size_t>(i)]);

        const double floorPerBottomLine = 0.0025;
        const double movableMass = std::max(0.0, bottomMass - floorPerBottomLine * bottomCount);
        const double actualShift = std::min(requestedShift, movableMass);
        if (actualShift <= 0.0)
            return;

        const double addEachTop = actualShift / static_cast<double>(topCount);
        for (int i = 0; i < topCount; ++i)
            weights[static_cast<size_t>(i)] += addEachTop;

        if (bottomMass > 0.0)
        {
            for (int i = topCount; i < lineCount; ++i)
            {
                const size_t idx = static_cast<size_t>(i);
                const double share = std::max(0.0, weights[idx]) / bottomMass;
                weights[idx] = std::max(floorPerBottomLine, weights[idx] - actualShift * share);
            }
        }

        double total = 0.0;
        for (double w : weights)
            total += std::max(0.0, w);

        if (total > 0.0)
        {
            for (double& w : weights)
                w = std::max(0.0, w) / total;
        }
    }

    enum class HumanDelayBucket
    {
        Obvious,
        Routine,
        Trade,
        Tactical,
        Critical
    };

    static const char* HumanDelayBucketName(HumanDelayBucket bucket)
    {
        switch (bucket)
        {
        case HumanDelayBucket::Obvious: return "B obvious";
        case HumanDelayBucket::Routine: return "C routine";
        case HumanDelayBucket::Trade: return "D trade";
        case HumanDelayBucket::Tactical: return "D tactical";
        case HumanDelayBucket::Critical: return "E critical";
        default: return "C routine";
        }
    }

    static int HumanDelayBucketIndex(HumanDelayBucket bucket)
    {
        switch (bucket)
        {
        case HumanDelayBucket::Obvious: return 0;
        case HumanDelayBucket::Routine: return 1;
        case HumanDelayBucket::Trade: return 2;
        case HumanDelayBucket::Tactical: return 3;
        case HumanDelayBucket::Critical: return 4;
        default: return 1;
        }
    }

    static double HumanDelayEloMultiplier(int elo, HumanDelayBucket bucket)
    {
        elo = ClampInt(elo, 600, 3600);

        switch (bucket)
        {
        case HumanDelayBucket::Obvious:
            if (elo >= 3200) return 0.45;
            if (elo >= 2800) return 0.55;
            if (elo >= 2200) return 0.70;
            if (elo >= 1600) return 0.90;
            return 1.10;

        case HumanDelayBucket::Routine:
            if (elo >= 3200) return 0.65;
            if (elo >= 2800) return 0.75;
            if (elo >= 2200) return 0.95;
            if (elo >= 1600) return 1.15;
            return 1.30;

        case HumanDelayBucket::Trade:
            if (elo >= 3200) return 0.70;
            if (elo >= 2800) return 0.85;
            if (elo >= 2200) return 1.05;
            if (elo >= 1600) return 1.25;
            return 1.45;

        case HumanDelayBucket::Tactical:
            if (elo >= 3200) return 0.90;
            if (elo >= 2800) return 1.00;
            if (elo >= 2200) return 1.20;
            if (elo >= 1600) return 1.45;
            return 1.70;

        case HumanDelayBucket::Critical:
            if (elo >= 3200) return 1.10;
            if (elo >= 2800) return 1.20;
            if (elo >= 2200) return 1.40;
            if (elo >= 1600) return 1.70;
            return 2.00;

        default:
            return 1.0;
        }
    }

    static double HumanDelaySkew(std::mt19937& rng)
    {
        std::uniform_real_distribution<double> rollDist(0.0, 1.0);
        const double roll = rollDist(rng);

        if (roll < 0.70)
        {
            std::uniform_real_distribution<double> d(0.75, 1.25);
            return d(rng);
        }
        if (roll < 0.90)
        {
            std::uniform_real_distribution<double> d(1.25, 2.20);
            return d(rng);
        }
        if (roll < 0.98)
        {
            std::uniform_real_distribution<double> d(2.20, 4.00);
            return d(rng);
        }

        std::uniform_real_distribution<double> d(0.25, 0.60);
        return d(rng);
    }

    bool HumanBestMoveIsObviousCapture(const Board& board, PieceColor turn, const std::string& uci) const
    {
        if (uci.size() < 4)
            return false;

        const Square from = UciToSquare(uci, 0);
        const Square to = UciToSquare(uci, 2);
        if (!from.valid() || !to.valid())
            return false;

        const Piece moving = board[from.row][from.col];
        const Piece target = board[to.row][to.col];
        if (moving.type == PieceType::None ||
            moving.color != turn ||
            target.type == PieceType::None ||
            target.color == turn ||
            target.type == PieceType::King)
        {
            return false;
        }

        const int movingValue = PieceValue(moving.type);
        const int targetValue = PieceValue(target.type);
        if (targetValue >= movingValue - 80)
            return true;
        if (targetValue >= PieceValue(PieceType::Rook))
            return true;
        if (moving.type == PieceType::Pawn && targetValue >= PieceValue(PieceType::Knight))
            return true;
        return false;
    }

    bool HumanUciCapturesPiece(const Board& board, Square enPassant, PieceColor turn, const std::string& uci, int* capturedValue = nullptr) const
    {
        if (capturedValue)
            *capturedValue = 0;
        if (uci.size() < 4)
            return false;

        const Square from = UciToSquare(uci, 0);
        const Square to = UciToSquare(uci, 2);
        if (!from.valid() || !to.valid())
            return false;

        const Piece moving = board[from.row][from.col];
        if (moving.type == PieceType::None || moving.color != turn)
            return false;

        Piece captured = board[to.row][to.col];
        if (moving.type == PieceType::Pawn && to == enPassant && from.col != to.col && captured.type == PieceType::None)
            captured = board[from.row][to.col];

        if (captured.type == PieceType::None || captured.color == turn)
            return false;

        if (capturedValue)
            *capturedValue = PieceValue(captured.type);
        return true;
    }

    int HumanPseudoCaptureCount(const Board& board, PieceColor turn) const
    {
        if (turn == PieceColor::None)
            return 0;

        int count = 0;
        const PieceColor opponent = Opponent(turn);
        for (int fromRow = 0; fromRow < 8; ++fromRow)
        {
            for (int fromCol = 0; fromCol < 8; ++fromCol)
            {
                const Piece moving = board[fromRow][fromCol];
                if (moving.type == PieceType::None || moving.color != turn)
                    continue;

                const Square from{ fromRow, fromCol };
                for (int toRow = 0; toRow < 8; ++toRow)
                {
                    for (int toCol = 0; toCol < 8; ++toCol)
                    {
                        const Piece target = board[toRow][toCol];
                        if (target.type == PieceType::None || target.color != opponent || target.type == PieceType::King)
                            continue;

                        if (ChesskitPieceAttacksSquare(board, from, Square{ toRow, toCol }))
                            ++count;
                    }
                }
            }
        }

        return count;
    }

    bool HumanMoveGivesCheckCheap(const Board& board, PieceColor turn, const std::string& uci) const
    {
        Board after = board;
        if (!HumanApplyUciMoveToBoard(after, turn, uci))
            return false;

        return IsKingInCheck(after, Opponent(turn));
    }

    bool HumanMoveEscapesPieceDanger(const Board& board, PieceColor turn, const std::string& uci) const
    {
        if (uci.size() < 4 || turn == PieceColor::None)
            return false;

        const Square from = UciToSquare(uci, 0);
        const Square to = UciToSquare(uci, 2);
        if (!from.valid() || !to.valid())
            return false;

        const Piece moving = board[from.row][from.col];
        if (moving.type == PieceType::None || moving.color != turn)
            return false;

        const PieceColor opponent = Opponent(turn);
        if (!IsSquareAttacked(board, from, opponent))
            return false;

        Board after = board;
        if (!HumanApplyUciMoveToBoard(after, turn, uci))
            return false;

        return !IsSquareAttacked(after, to, opponent);
    }

    int HumanLowestAttackerValueToSquare(const Board& board, Square square, PieceColor byColor) const
    {
        if (!square.valid() || byColor == PieceColor::None)
            return 0;

        int best = 0;
        const auto consider = [&](int row, int col, PieceType requiredA, PieceType requiredB = PieceType::None)
            {
                if (!InBounds(row, col))
                    return;
                const Piece& piece = board[row][col];
                if (piece.color != byColor)
                    return;
                if (piece.type == requiredA || (requiredB != PieceType::None && piece.type == requiredB))
                {
                    const int value = PieceValue(piece.type);
                    if (value > 0 && (best == 0 || value < best))
                        best = value;
                }
            };

        const int pawnDir = byColor == PieceColor::White ? -1 : 1;
        const int pawnSourceRow = square.row - pawnDir;
        consider(pawnSourceRow, square.col - 1, PieceType::Pawn);
        consider(pawnSourceRow, square.col + 1, PieceType::Pawn);

        static const int knightOffsets[8][2] = {
            { -2, -1 }, { -2, 1 }, { -1, -2 }, { -1, 2 },
            { 1, -2 }, { 1, 2 }, { 2, -1 }, { 2, 1 }
        };
        for (const auto& offset : knightOffsets)
            consider(square.row + offset[0], square.col + offset[1], PieceType::Knight);

        const auto scanSlider = [&](const int directions[][2], int count, PieceType sliderA, PieceType sliderB)
            {
                for (int i = 0; i < count; ++i)
                {
                    int row = square.row + directions[i][0];
                    int col = square.col + directions[i][1];
                    while (InBounds(row, col))
                    {
                        const Piece& piece = board[row][col];
                        if (piece.type != PieceType::None)
                        {
                            if (piece.color == byColor && (piece.type == sliderA || piece.type == sliderB))
                            {
                                const int value = PieceValue(piece.type);
                                if (value > 0 && (best == 0 || value < best))
                                    best = value;
                            }
                            break;
                        }
                        row += directions[i][0];
                        col += directions[i][1];
                    }
                }
            };

        scanSlider(bishopDirections_, 4, PieceType::Bishop, PieceType::Queen);
        scanSlider(rookDirections_, 4, PieceType::Rook, PieceType::Queen);

        for (int dr = -1; dr <= 1; ++dr)
        {
            for (int dc = -1; dc <= 1; ++dc)
            {
                if (dr == 0 && dc == 0)
                    continue;
                if (!InBounds(square.row + dr, square.col + dc))
                    continue;
                const Piece& piece = board[square.row + dr][square.col + dc];
                if (piece.type == PieceType::King && piece.color == byColor && best == 0)
                    best = 10000;
            }
        }

        return best;
    }

    bool HumanPieceLooksLooseOrHanging(const Board& board, Square square, PieceColor owner) const
    {
        if (!square.valid() || owner == PieceColor::None)
            return false;

        const Piece& piece = board[square.row][square.col];
        if (piece.type == PieceType::None || piece.color != owner || piece.type == PieceType::King)
            return false;

        const int value = PieceValue(piece.type);
        if (value < PieceValue(PieceType::Knight))
            return false; // Do not force main line just to save or win ordinary pawns.

        const int lowestEnemyAttacker = HumanLowestAttackerValueToSquare(board, square, Opponent(owner));
        if (lowestEnemyAttacker <= 0)
            return false;

        const int lowestOwnDefender = HumanLowestAttackerValueToSquare(board, square, owner);
        if (lowestOwnDefender <= 0)
            return true;

        // Even if defended, a high-value piece attacked by a much cheaper piece is
        // practically loose because a human should usually address it.
        return lowestEnemyAttacker + 80 < value;
    }

    bool HumanMainLineTakesHangingPiece(const Board& board, PieceColor turn, const std::string& uci) const
    {
        if (uci.size() < 4)
            return false;

        const Square from = UciToSquare(uci, 0);
        const Square to = UciToSquare(uci, 2);
        if (!from.valid() || !to.valid())
            return false;

        const Piece moving = board[from.row][from.col];
        const Piece target = board[to.row][to.col];
        if (moving.type == PieceType::None ||
            moving.color != turn ||
            target.type == PieceType::None ||
            target.color == turn ||
            target.type == PieceType::King)
        {
            return false;
        }

        const int targetValue = PieceValue(target.type);
        if (targetValue < PieceValue(PieceType::Knight))
            return false;

        const int lowestDefender = HumanLowestAttackerValueToSquare(board, to, target.color);
        if (lowestDefender <= 0)
            return true;

        const int movingValue = PieceValue(moving.type);
        return movingValue <= targetValue && lowestDefender > movingValue + 80;
    }

    bool HumanMainLinePreventsOwnPieceLoss(const Board& board, PieceColor turn, const std::string& uci) const
    {
        if (uci.size() < 4)
            return false;

        const Square from = UciToSquare(uci, 0);
        const Square to = UciToSquare(uci, 2);
        if (!from.valid() || !to.valid())
            return false;

        struct LoosePiece
        {
            Square square{};
            PieceType type = PieceType::None;
            int value = 0;
        };

        std::vector<LoosePiece> loosePieces;
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                const Piece& piece = board[row][col];
                if (piece.color != turn || piece.type == PieceType::None || piece.type == PieceType::King)
                    continue;

                const Square square{ row, col };
                if (HumanPieceLooksLooseOrHanging(board, square, turn))
                    loosePieces.push_back(LoosePiece{ square, piece.type, PieceValue(piece.type) });
            }
        }

        if (loosePieces.empty())
            return false;

        Board after = board;
        if (!HumanApplyUciMoveToBoard(after, turn, uci))
            return false;

        for (const LoosePiece& loose : loosePieces)
        {
            if (loose.square == from)
            {
                const Piece& movedPiece = after[to.row][to.col];
                if (movedPiece.color == turn &&
                    movedPiece.type == loose.type &&
                    !HumanPieceLooksLooseOrHanging(after, to, turn))
                {
                    return true;
                }
                continue;
            }

            const Piece& sameSquarePiece = after[loose.square.row][loose.square.col];
            if (sameSquarePiece.color == turn &&
                sameSquarePiece.type == loose.type &&
                !HumanPieceLooksLooseOrHanging(after, loose.square, turn))
            {
                return true;
            }
        }

        return false;
    }

    static int HumanBoardPieceCount(const Board& board)
    {
        int count = 0;
        for (const auto& row : board)
        {
            for (const Piece& piece : row)
            {
                if (piece.type != PieceType::None && piece.color != PieceColor::None)
                    ++count;
            }
        }
        return count;
    }

    static int HumanMateForceLimitForElo(int elo)
    {
        elo = ClampInt(elo, 600, 3600);

        // Lower ratings can miss longer mating nets, but should still take immediate mates.
        // 3200+ treats any mate score as decisive and always follows the main line.
        if (elo >= 3200) return 1000000; // Any mate found.
        if (elo >= 3000) return 20;
        if (elo >= 2800) return 14;
        if (elo >= 2600) return 10;
        if (elo >= 2400) return 8;
        if (elo >= 2200) return 6;
        if (elo >= 2000) return 5;
        if (elo >= 1800) return 4;
        if (elo >= 1600) return 3;
        if (elo >= 1200) return 2;
        return 1;
    }

    static bool HumanMainLineMateWithinEloLimit(const StockfishSearchLine& line, int elo)
    {
        if (!line.hasMate)
            return false;

        const int limit = HumanMateForceLimitForElo(elo);
        if (limit >= 1000000)
            return true;

        return std::abs(line.whiteMate) <= limit;
    }

    StockfishSearchResult ApplyHumanMoveSelection(const std::string& fen, StockfishSearchResult result, int humanElo, bool selectHumanMove, bool humanTime, const EngineSettings& settings) const
    {
        result.humanTargetElo = ClampInt(humanElo, 600, 3600);
        const HumanEloSpec spec = HumanSpecForElo(result.humanTargetElo);
        result.humanMultiPv = spec.multiPv;
        result.engineRawBestMove = result.bestMove;

        Board parsed{};
        PieceColor turn = PieceColor::White;
        Square ep{};
        if (result.lines.empty() || !ChesskitParseFenBoard(fen, parsed, turn, ep))
            return result;

        struct HumanCandidate
        {
            std::string move;
            int multipv = 1;
            int moverScore = 0;
            int lossCp = 0;
        };

        std::vector<HumanCandidate> candidates;
        candidates.reserve(result.lines.size());
        int bestMoverScore = std::numeric_limits<int>::min();

        for (const StockfishSearchLine& line : result.lines)
        {
            std::string move = FirstMoveFromPv(line.pv);
            if (move.empty() && line.multipv == 1)
                move = result.bestMove;
            if (move.empty())
                continue;

            bool duplicate = false;
            for (const HumanCandidate& existing : candidates)
            {
                if (existing.move == move)
                {
                    duplicate = true;
                    break;
                }
            }
            if (duplicate)
                continue;

            const int moverScore = HumanLineScoreForMover(line, turn);
            bestMoverScore = std::max(bestMoverScore, moverScore);
            candidates.push_back(HumanCandidate{ move, line.multipv, moverScore, 0 });
        }

        if (candidates.empty() || bestMoverScore == std::numeric_limits<int>::min())
            return result;

        std::sort(candidates.begin(), candidates.end(), [](const HumanCandidate& a, const HumanCandidate& b) {
            return a.multipv < b.multipv;
            });

        for (HumanCandidate& c : candidates)
            c.lossCp = std::max(0, bestMoverScore - c.moverScore);

        std::string mainLineMove = result.bestMove;
        if (!result.lines.empty())
        {
            std::string pvMove = FirstMoveFromPv(result.lines.front().pv);
            if (!pvMove.empty())
                mainLineMove = pvMove;
        }

        bool forceMainLineMate = false;
        std::string forcedMainLineMove;
        if (!result.lines.empty() && HumanMainLineMateWithinEloLimit(result.lines.front(), result.humanTargetElo))
        {
            forcedMainLineMove = mainLineMove;
            forceMainLineMate = !forcedMainLineMove.empty();
        }

        if (selectHumanMove && forceMainLineMate)
        {
            result.bestMove = forcedMainLineMove;
            result.humanMoveSelected = true;
        }
        else if (selectHumanMove && HumanBestMoveIsObviousCapture(parsed, turn, mainLineMove))
        {
            result.bestMove = mainLineMove;
            result.humanMoveSelected = true;
        }
        else if (selectHumanMove && HumanMainLineTakesHangingPiece(parsed, turn, mainLineMove))
        {
            result.bestMove = mainLineMove;
            result.humanMoveSelected = true;
        }
        else if (selectHumanMove && HumanMainLinePreventsOwnPieceLoss(parsed, turn, mainLineMove))
        {
            result.bestMove = mainLineMove;
            result.humanMoveSelected = true;
        }
        else if (selectHumanMove)
        {
            std::vector<HumanCandidate> usable;
            usable.reserve(candidates.size());
            const int maxLines = std::max(1, spec.multiPv);
            for (const HumanCandidate& c : candidates)
            {
                if (static_cast<int>(usable.size()) >= maxLines)
                    break;
                if (c.lossCp <= spec.allowedLossCp || usable.empty())
                    usable.push_back(c);
            }

            if (usable.empty())
            {
                result.bestMove = candidates.front().move;
            }
            else if (usable.size() == 1)
            {
                result.bestMove = usable.front().move;
            }
            else
            {
                const int lineCount = static_cast<int>(usable.size());
                std::vector<double> weights(static_cast<size_t>(lineCount), 0.0);

                if (lineCount <= 3)
                {
                    for (double& w : weights)
                        w = 1.0 / static_cast<double>(lineCount);
                }
                else
                {
                    const double majorLineChance = std::min(0.90, std::max(0.01, HumanMajorLineChanceForCount(lineCount)));
                    const double splitter = (1.0 - majorLineChance) / static_cast<double>(lineCount - 1);
                    const int medianIndex = (lineCount - 1) / 2; // 4 lines -> line 2, 5 lines -> line 3.

                    for (double& w : weights)
                        w = splitter;
                    weights[static_cast<size_t>(medianIndex)] = majorLineChance;
                }

                HumanShiftLineWeightsWhenLosing(weights, bestMoverScore);

                std::mt19937 rng(HumanRandomSeed() ^ 0xA341316Cu);
                std::uniform_real_distribution<double> dist(0.0, 1.0);
                double pick = dist(rng);
                int chosenIndex = lineCount - 1;
                for (int i = 0; i < lineCount; ++i)
                {
                    pick -= weights[static_cast<size_t>(i)];
                    if (pick <= 0.0)
                    {
                        chosenIndex = i;
                        break;
                    }
                }

                result.bestMove = usable[static_cast<size_t>(chosenIndex)].move;
            }

            result.humanMoveSelected = true;
        }

        if (humanTime)
        {
            int closeMoveCount = 0;
            int decentMoveCount = 0;
            int lineSpreadCp = 0;
            for (const HumanCandidate& c : candidates)
            {
                if (c.lossCp <= 60)
                    ++closeMoveCount;
                if (c.lossCp <= 160)
                    ++decentMoveCount;
                lineSpreadCp = std::max(lineSpreadCp, c.lossCp);
            }

            const int fullmove = FullmoveNumberFromFen(fen);
            const bool openingish = fullmove <= 8;
            const bool humanClockActive = settings.humanClockEnabled || settings.clockEnabled;
            const int preservedWhiteTimeMs = settings.humanClockEnabled ? settings.humanWhiteTimeMs : settings.whiteTimeMs;
            const int preservedBlackTimeMs = settings.humanClockEnabled ? settings.humanBlackTimeMs : settings.blackTimeMs;
            const int remainingMs = turn == PieceColor::White ? preservedWhiteTimeMs : preservedBlackTimeMs;
            const int opponentRemainingMs = turn == PieceColor::White ? preservedBlackTimeMs : preservedWhiteTimeMs;

            int chosenCapturedValue = 0;
            const bool chosenCaptures = HumanUciCapturesPiece(parsed, ep, turn, result.bestMove, &chosenCapturedValue);
            const bool chosenGivesCheck = HumanMoveGivesCheckCheap(parsed, turn, result.bestMove);
            const bool sideInCheck = IsKingInCheck(parsed, turn);
            const bool firstConfiguredPgnHalfMoves = settings.humanTimeOpeningHalfMoveLimit > 0 &&
                history_.size() < static_cast<size_t>(settings.humanTimeOpeningHalfMoveLimit);
            const bool escapesPieceDanger = HumanMoveEscapesPieceDanger(parsed, turn, result.bestMove);
            const bool ownClockUnderMin = humanClockActive && settings.humanTimeOwnClockSkipMs > 0 &&
                remainingMs > 0 && remainingMs < settings.humanTimeOwnClockSkipMs;
            const bool opponentClockUnderMin = humanClockActive && settings.humanTimeOpponentClockSkipMs > 0 &&
                opponentRemainingMs > 0 && opponentRemainingMs < settings.humanTimeOpponentClockSkipMs;
            const int totalPiecesOnBoard = HumanBoardPieceCount(parsed);
            const bool lowPieceCount = settings.humanTimePieceCountSkipThreshold > 0 &&
                totalPiecesOnBoard < settings.humanTimePieceCountSkipThreshold;
            const bool skipLowPieceCount = settings.humanTimeSkipChecks[kHtSkipLowPieceCount] && lowPieceCount;
            const bool skipSideInCheck = settings.humanTimeSkipChecks[kHtSkipInCheck] && sideInCheck;
            const bool skipOpeningPgn = settings.humanTimeSkipChecks[kHtSkipOpeningPgn] && firstConfiguredPgnHalfMoves;
            const bool skipChosenCaptures = settings.humanTimeSkipChecks[kHtSkipCapture] && chosenCaptures;
            const bool skipSafetyMove = settings.humanTimeSkipChecks[kHtSkipSafety] && escapesPieceDanger;
            const bool skipOwnClock = settings.humanTimeSkipChecks[kHtSkipOwnClock] && ownClockUnderMin;
            const bool skipOpponentClock = settings.humanTimeSkipChecks[kHtSkipOpponentClock] && opponentClockUnderMin;
            if (skipLowPieceCount || skipSideInCheck || skipOpeningPgn || skipChosenCaptures || skipSafetyMove || skipOwnClock || skipOpponentClock)
            {
                result.humanDelayTargetMs = 0;
                result.humanDelayMs = 0;
                if (skipLowPieceCount)
                    result.humanDelayBucket = "HT skipped piece count <" + std::to_string(settings.humanTimePieceCountSkipThreshold);
                else if (skipSideInCheck)
                    result.humanDelayBucket = "HT skipped check";
                else if (skipOpeningPgn)
                    result.humanDelayBucket = "HT skipped opening PGN";
                else if (skipChosenCaptures)
                    result.humanDelayBucket = "HT skipped capture";
                else if (skipSafetyMove)
                    result.humanDelayBucket = "HT skipped safety";
                else if (skipOwnClock)
                    result.humanDelayBucket = "HT skipped own clock";
                else
                    result.humanDelayBucket = "HT skipped opponent clock";
                return result;
            }

            const int captureOptions = HumanPseudoCaptureCount(parsed, turn);
            const bool losing = bestMoverScore < -100;
            const bool badlyLosing = bestMoverScore < -300;

            const bool mainLineForcedOrObvious =
                forceMainLineMate ||
                HumanBestMoveIsObviousCapture(parsed, turn, mainLineMove) ||
                HumanMainLineTakesHangingPiece(parsed, turn, mainLineMove) ||
                HumanMainLinePreventsOwnPieceLoss(parsed, turn, mainLineMove);

            HumanDelayBucket bucket = HumanDelayBucket::Routine;
            const bool openingForcesRealThink = chosenGivesCheck || chosenCaptures || mainLineForcedOrObvious || (!result.lines.empty() && result.lines.front().hasMate);

            if (openingish && !openingForcesRealThink)
            {
                // Early opening positions should not randomly become 5-20 second
                // thinks just because MultiPV spread/capture noise looks tactical.
                bucket = HumanDelayBucket::Routine;
            }
            else if (mainLineForcedOrObvious || closeMoveCount <= 1)
            {
                bucket = HumanDelayBucket::Obvious;
            }
            else if (badlyLosing ||
                lineSpreadCp >= 420 ||
                (!result.lines.empty() && result.lines.front().hasMate) ||
                (closeMoveCount >= 4 && decentMoveCount >= 7))
            {
                bucket = HumanDelayBucket::Critical;
            }
            else if (chosenGivesCheck ||
                captureOptions >= 4 ||
                closeMoveCount >= 3 ||
                lineSpreadCp >= 220 ||
                (losing && decentMoveCount >= 4))
            {
                bucket = HumanDelayBucket::Tactical;
            }
            else if (chosenCaptures || captureOptions > 0)
            {
                bucket = HumanDelayBucket::Trade;
            }

            double complexity = 1.0;
            complexity += std::min(5, closeMoveCount) * 0.10;
            complexity += std::min(8, decentMoveCount) * 0.045;
            complexity += std::min(6, captureOptions) * 0.055;
            complexity += std::min(500, lineSpreadCp) / 900.0;
            if (chosenCaptures)
                complexity += chosenCapturedValue >= PieceValue(PieceType::Rook) ? 0.20 : 0.10;
            if (chosenGivesCheck)
                complexity += 0.20;
            if (losing)
                complexity += badlyLosing ? 0.35 : 0.15;
            if (openingish && bucket == HumanDelayBucket::Routine)
                complexity *= 0.72;
            complexity = std::max(0.35, std::min(1.55, complexity));

            std::mt19937 rng(HumanRandomSeed() ^ 0xB5297A4Du);
            auto sampleRange = [&](double low, double high) -> double {
                std::uniform_real_distribution<double> d(low, high);
                return d(rng);
                };

            double baseDelayMs = 900.0;
            switch (bucket)
            {
            case HumanDelayBucket::Obvious:
                if (settings.instantReply)
                    baseDelayMs = sampleRange(40.0, 180.0);
                else
                    baseDelayMs = sampleRange(90.0, 420.0);
                break;
            case HumanDelayBucket::Routine:
                baseDelayMs = sampleRange(220.0, 850.0);
                break;
            case HumanDelayBucket::Trade:
                baseDelayMs = sampleRange(300.0, 1100.0);
                break;
            case HumanDelayBucket::Tactical:
                baseDelayMs = sampleRange(550.0, 1900.0);
                break;
            case HumanDelayBucket::Critical:
                baseDelayMs = sampleRange(900.0, 3600.0);
                break;
            }

            const double eloMultiplier = HumanDelayEloMultiplier(result.humanTargetElo, bucket);
            const double skew = bucket == HumanDelayBucket::Obvious ? sampleRange(0.75, 1.25) : HumanDelaySkew(rng);
            const int bucketIndex = HumanDelayBucketIndex(bucket);
            double bucketMultiplier = 1.0;
            if (bucketIndex >= 0 && bucketIndex < kHumanTimeBucketMultiplierCount)
            {
                const size_t multiplierIndex = static_cast<size_t>(bucketIndex);
                const double minMultiplier = std::max(0.0, std::min(10.0, settings.humanTimeBucketMultipliers[multiplierIndex]));
                const double maxMultiplier = std::max(0.0, std::min(10.0, settings.humanTimeBucketMultiplierMaxes[multiplierIndex]));
                bucketMultiplier = minMultiplier;

                if (maxMultiplier > 0.0 && std::fabs(maxMultiplier - minMultiplier) > 0.0001)
                {
                    const double low = std::min(minMultiplier, maxMultiplier);
                    const double high = std::max(minMultiplier, maxMultiplier);
                    bucketMultiplier = sampleRange(low, high);
                }
            }
            int delay = static_cast<int>(baseDelayMs * complexity * eloMultiplier * skew * bucketMultiplier);

            if (openingish)
            {
                if (bucket == HumanDelayBucket::Obvious)
                    delay = std::min(delay, settings.instantReply ? 220 : 420);
                else if (bucket == HumanDelayBucket::Trade)
                    delay = std::min(delay, 550);
                else if (bucket == HumanDelayBucket::Tactical)
                    delay = std::min(delay, 800);
                else if (bucket == HumanDelayBucket::Critical)
                    delay = std::min(delay, 1200);
                else
                    delay = std::min(delay, 650);
            }
            else if (bucket == HumanDelayBucket::Obvious)
            {
                delay = std::min(delay, settings.instantReply ? 360 : 700);
            }

            delay = static_cast<int>(delay * 0.85);

            bool clockScaledDelay = false;
            if (humanClockActive && remainingMs > 0 && remainingMs < 30000)
            {
                // If own clock is below 30s but above the configured skip threshold, scale HT by:
                // remaining_seconds / 45.
                // Below the configured threshold is handled above by skipping HT entirely.
                const double scale = std::max(0.0, static_cast<double>(remainingMs) / 45000.0);
                delay = static_cast<int>(delay * scale);
                clockScaledDelay = true;
            }

            delay = clockScaledDelay ? ClampInt(delay, 0, 4500) : ClampInt(delay, 20, 4500);
            result.humanDelayTargetMs = delay;
            result.humanDelayMs = delay;
            result.humanDelayBucket = HumanDelayBucketName(bucket);
            if (clockScaledDelay)
                result.humanDelayBucket += " clock scaled";
        }

        return result;
    }

    StockfishSearchResult SearchBestMoveWithPolicy(StockfishEngine* searchEngine, const std::string& fen, EngineSettings settings, int multiPv)
    {
        StockfishSearchResult finalResult;
        const bool randomizeMoveMode = settings.randomizeLines && settings.randomizeLineCount > 1;
        const bool humanMoveMode = settings.humanMove && !randomizeMoveMode;
        const bool humanInfoMode = settings.humanMove || settings.humanTime;
        if (humanMoveMode)
            settings.maximumStrength = true;
        if (humanInfoMode)
        {
            // Preserve the real game clock for HT delay rules before disabling
            // clock-managed engine search for stable human-style fixed-depth input.
            settings.humanClockEnabled = settings.clockEnabled;
            settings.humanWhiteTimeMs = settings.whiteTimeMs;
            settings.humanBlackTimeMs = settings.blackTimeMs;

            if (!randomizeMoveMode)
                multiPv = HumanMultiPvForElo(settings.humanElo);
            settings.depth = HumanDepthForElo(settings.humanElo, settings.humanDepthOffset);
            settings.clockEnabled = false; // Human mode uses Elo-driven fixed depth for stable human-style input.
        }
        if (randomizeMoveMode)
            multiPv = ClampInt(settings.randomizeLineCount, 1, 256);

        const int timeoutMs = settings.timeoutMs <= 0 ? 0 : std::max(1000, settings.timeoutMs);
        const bool allowRetry = settings.maximumStrength && settings.retryLowerDepth && !settings.clockEnabled;

        int depth = PositiveSearchDepth(settings.depth);
        int attempts = 0;

        for (;;)
        {
            ++attempts;
            StockfishSearchResult result = searchEngine->GetBestMove(
                fen,
                settings.maximumStrength,
                settings.elo,
                depth,
                multiPv,
                timeoutMs,
                settings.threads,
                settings.clockEnabled,
                settings.whiteTimeMs,
                settings.blackTimeMs,
                settings.eloOptionName
            );
            result.retryAttempts = attempts - 1;

            if (randomizeMoveMode && !result.timedOut && !result.engineError && !result.abandoned)
            {
                std::vector<std::pair<int, std::string>> randomMoves;
                randomMoves.reserve(result.lines.size());
                const int lineLimit = ClampInt(settings.randomizeLineCount, 1, 256);
                for (const StockfishSearchLine& line : result.lines)
                {
                    if (line.multipv > lineLimit)
                        continue;
                    std::string move = FirstMoveFromPv(line.pv);
                    if (move.empty() && line.multipv == 1)
                        move = result.bestMove;
                    if (move.empty())
                        continue;

                    bool duplicate = false;
                    for (const auto& existing : randomMoves)
                    {
                        if (existing.second == move)
                        {
                            duplicate = true;
                            break;
                        }
                    }
                    if (!duplicate)
                        randomMoves.push_back({ line.multipv, move });
                }

                if (!randomMoves.empty())
                {
                    std::mt19937 rng(HumanRandomSeed() ^ 0xC64A9B35u);
                    std::uniform_int_distribution<int> dist(0, static_cast<int>(randomMoves.size()) - 1);
                    const auto& selected = randomMoves[static_cast<size_t>(dist(rng))];
                    result.bestMove = selected.second;
                    result.randomizeMoveSelected = true;
                    result.randomizeChosenLine = selected.first;
                }
            }

            if (humanInfoMode && !result.timedOut && !result.engineError && !result.abandoned)
                result = ApplyHumanMoveSelection(fen, result, settings.humanElo, settings.humanMove && !randomizeMoveMode, settings.humanTime, settings);
            finalResult = result;

            if (!result.timedOut || !allowRetry || depth <= 1)
                return finalResult;

            const int nextDepth = std::max(1, depth - 2);
            AddDebugLogLine("!! Engine timed out at depth " + std::to_string(depth) +
                "; retrying move search at depth " + std::to_string(nextDepth));
            depth = nextDepth;
        }
    }

    StockfishAnalysisResult AnalyzePositionWithPolicy(StockfishEngine* analysisEngine, const std::string& fen, EngineSettings settings, int multiPv, bool ignoreRetry)
    {
        StockfishAnalysisResult finalResult;
        const int timeoutMs = settings.timeoutMs <= 0 ? 0 : std::max(1000, settings.timeoutMs);
        const bool allowRetry = settings.maximumStrength && settings.retryLowerDepth && !ignoreRetry;

        int depth = PositiveSearchDepth(settings.depth);
        int attempts = 0;

        for (;;)
        {
            ++attempts;
            settings.depth = depth;
            StockfishAnalysisResult result = analysisEngine->AnalyzePosition(fen, settings, multiPv, timeoutMs);
            result.retryAttempts = attempts - 1;
            finalResult = result;

            if (!result.timedOut || !allowRetry || depth <= 1)
                return finalResult;

            const int nextDepth = std::max(1, depth - 2);
            AddDebugLogLine("!! Analysis timed out at depth " + std::to_string(depth) +
                "; retrying analysis at depth " + std::to_string(nextDepth));
            depth = nextDepth;
        }
    }

    void CancelAnalysisNow(const std::wstring& reason)
    {
        CancelAllAnalysisTokens();
        analysisRestartPending_ = false;
        analysisEngineRestartPending_ = false;
        pgnMoveAnalysisActive_ = false;
        pgnMoveAnalysisRestartPending_ = false;
        analysisThinking_ = false;
        pgnFirstPassActive_ = false;
        pgnFirstPassDone_ = 0;
        pgnFirstPassTotal_ = 0;
        fixedDepthLastPositionAnalysisKey_.clear();

        if (evaluateMovesCheck_)
            SendMessageW(evaluateMovesCheck_, BM_SETCHECK, BST_UNCHECKED, 0);
        if (remoteEvalCheck_)
        {
            SendMessageW(remoteEvalCheck_, BM_SETCHECK, BST_UNCHECKED, 0);
            remoteEvalEnabled_ = false;
        }

        engineStatusText_ = L"Analysis cancelled/abandoned";
        if (!reason.empty())
        {
            engineStatusText_ += L": ";
            engineStatusText_ += reason;
        }
        engineStatusText_ += L" | running searches were told to stop; analysis stays disabled until re-enabled.";

        AddDebugLogLine("!! analysis cancel requested without blocking UI thread");
        UpdateControlEnabledState();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void DisableAnalysisAfterTimeout(const std::wstring& reason)
    {
        CancelAllAnalysisTokens();
        analysisRestartPending_ = false;
        analysisEngineRestartPending_ = true;
        pgnMoveAnalysisActive_ = false;
        pgnMoveAnalysisRestartPending_ = false;
        analysisThinking_ = false;
        pgnFirstPassActive_ = false;
        pgnFirstPassDone_ = 0;
        pgnFirstPassTotal_ = 0;

        if (evaluateMovesCheck_)
            SendMessageW(evaluateMovesCheck_, BM_SETCHECK, BST_UNCHECKED, 0);
        if (remoteEvalCheck_)
        {
            SendMessageW(remoteEvalCheck_, BM_SETCHECK, BST_UNCHECKED, 0);
            remoteEvalEnabled_ = false;
        }

        engineStatusText_ = L"Analysis timed out";
        if (!reason.empty())
        {
            engineStatusText_ += L": ";
            engineStatusText_ += reason;
        }
        engineStatusText_ += L" | analysis feature disabled until re-enabled.";

        UpdateControlEnabledState();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void CancelPlayEngineNow(const std::wstring& reason)
    {
        ++engineSearchToken_;
        engineThinking_ = false;
        ClearRemoteMoveInFlight();
        engine_.EmergencyKillForExit();
        secondaryEngine_.EmergencyKillForExit();
        StartEngineSlot(1);
        StartEngineSlot(2);

        if (remotePlayAsEngineCheck_)
            SendMessageW(remotePlayAsEngineCheck_, BM_SETCHECK, BST_UNCHECKED, 0);

        if (appMode_ != AppMode::RemotePlay)
            OnAppModeChanged(AppMode::NoOperation);

        engineStatusText_ = L"engine timed out";
        if (!reason.empty())
        {
            engineStatusText_ += L": ";
            engineStatusText_ += reason;
        }

        UpdateControlEnabledState();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void StartPositionAnalysis(const std::string& fen)
    {
        if (appMode_ == AppMode::NoOperation)
            return;
        if (!AnalysisEngineReady() || closing_.load())
            return;

        if (analysisJobCount_.load(std::memory_order_relaxed) > 0 && !analysisRestartPending_)
        {
            RequestAnalysisRestartDeferred(L"live analysis requested while previous analysis is stopping", false);
            return;
        }
        if (analysisRestartPending_)
            return;
        analysisEngine_.ClearStopSearchRequest();

        // Move-review mode owns analysis while the PGN evaluator is enabled.
        // Several UI paths still call StartPositionAnalysis(BuildFen()) directly
        // after a PGN load, navigation click, mode switch, or final-position update.
        // If we let those through while focused move review is enabled, a live
        // current-position search can run on top of the focused PGN search. That
        // is what caused the final checkmate FEN to be searched over and over
        // while the focused move worker was also posting results.
        if (ShouldUseMoveReviewInsteadOfLivePositionAnalysis())
        {
            ++positionAnalysisToken_;
            AddDebugLogLine("!! live position analysis redirected to PGN move-review analysis");
            AnalyzeAllUnanalyzedMoves();
            return;
        }

        StockfishEngine* analysisEngine = AnalysisEngine();
        const EngineSettings baseSettings = ReadAnalysisEngineSettings();
        const int multiPv = AnalysisMultiPvCount();
        const bool analyzeModeAtStart = appMode_ == AppMode::AnalyzePosition ||
            (appMode_ == AppMode::RemotePlay && RemoteShouldEvaluate());
        const bool fixedDepth = IsFixedDepthAnalysisEnabled();
        if (fixedDepth)
        {
            const std::string fixedKey = fen + "|depth=" + std::to_string(PositiveSearchDepth(baseSettings.depth)) +
                "|mpv=" + std::to_string(multiPv) +
                "|slot=" + std::to_string(UseSecondaryForAnalysisSelection() ? 2 : 1);
            if (fixedDepthLastPositionAnalysisKey_ == fixedKey)
                return;
            fixedDepthLastPositionAnalysisKey_ = fixedKey;
        }
        const unsigned int token = ++positionAnalysisToken_;
        analysisThinking_ = true;

        std::thread([this, fen, baseSettings, multiPv, token, analysisEngine, analyzeModeAtStart, fixedDepth]() {
            AnalysisJobGuard analysisJob(analysisJobCount_);
            const char sideToMove = FenSideToMove(fen);
            const bool progressive = !fixedDepth &&
                analyzeModeAtStart &&
                baseSettings.maximumStrength &&
                baseSettings.depth < 60;

            const int startDepth = PositiveSearchDepth(baseSettings.depth);
            const int endDepth = progressive ? 60 : startDepth;

            auto postPositionReply = [&](const StockfishAnalysisResult& result,
                const StockfishAnalysisResult& whiteResult,
                const StockfishAnalysisResult& blackResult,
                const EngineSettings& settingsForDepth,
                bool complete) -> bool
                {
                    AnalysisReply* reply = new AnalysisReply{};
                    reply->token = token;
                    reply->isMoveAnalysis = false;
                    // The main real side-to-move result controls whether analysis succeeded.
                    // Opposite-side synthetic analysis is disabled because it can produce
                    // Stockfish "King can be captured" CRITICAL ERRORs.
                    reply->ok = result.ok && !result.engineError;
                    reply->engineError = result.engineError;
                    reply->engineRecovered = result.recoveredAfterError;
                    reply->timedOut = result.timedOut;
                    reply->abandoned = result.abandoned;
                    reply->retryAttempts = result.retryAttempts;
                    if (result.engineError || result.timedOut)
                        reply->engineErrorText = Utf8ToWide(result.errorLine);
                    reply->whiteScoreCp = result.whiteScoreCp;
                    reply->hasMate = result.hasMate;
                    reply->whiteMate = result.whiteMate;
                    reply->reachedDepth = result.reachedDepth;
                    reply->requestedDepth = settingsForDepth.depth;
                    reply->progressiveEndDepth = endDepth;
                    reply->terminalPosition = IsTerminalNoBestMoveResult(result);
                    reply->progressiveComplete = complete || reply->terminalPosition;
                    reply->elapsedMs = result.elapsedMs + whiteResult.elapsedMs + blackResult.elapsedMs;
                    reply->evalText = FormatEvalText(result);
                    reply->bestMoveUci = result.bestMove;

                    if (!result.bestMove.empty())
                    {
                        reply->arrowFrom = UciToSquare(result.bestMove, 0);
                        reply->arrowTo = UciToSquare(result.bestMove, 2);
                    }

                    if (analyzeModeAtStart)
                    {
                        if (!whiteResult.bestMove.empty())
                        {
                            reply->whiteArrowFrom = UciToSquare(whiteResult.bestMove, 0);
                            reply->whiteArrowTo = UciToSquare(whiteResult.bestMove, 2);
                        }
                        if (!blackResult.bestMove.empty())
                        {
                            reply->blackArrowFrom = UciToSquare(blackResult.bestMove, 0);
                            reply->blackArrowTo = UciToSquare(blackResult.bestMove, 2);
                        }
                    }

                    FillTopLineReplyFields(reply, result, multiPv);

                    if (closing_.load() || token != positionAnalysisToken_.load())
                    {
                        delete reply;
                        return false;
                    }

                    PostMessageW(hwnd_, WM_ANALYSIS_DONE, 0, reinterpret_cast<LPARAM>(reply));
                    return true;
                };

            const int progressiveDepthStep = progressive ? 2 : 1;
            for (int depth = startDepth; depth <= endDepth; depth += progressiveDepthStep)
            {
                if (closing_.load() || token != positionAnalysisToken_.load())
                    break;

                EngineSettings settingsForDepth = baseSettings;
                settingsForDepth.depth = depth;

                StockfishAnalysisResult result = AnalyzePositionWithPolicy(analysisEngine, fen, settingsForDepth, multiPv, fixedDepth);
                if (closing_.load() || token != positionAnalysisToken_.load())
                    break;

                StockfishAnalysisResult whiteResult;
                StockfishAnalysisResult blackResult;

                if (analyzeModeAtStart)
                {
                    // Only analyze the real side-to-move. Flipping the FEN side-to-move
                    // for the opposite arrow can create positions Stockfish rejects with
                    // "King can be captured", which can poison the engine process.
                    if (sideToMove == 'w')
                        whiteResult = result;
                    else
                        blackResult = result;
                }

                const bool terminalPosition = IsTerminalNoBestMoveResult(result);
                const bool complete = terminalPosition || depth >= endDepth;
                if (!postPositionReply(result, whiteResult, blackResult, settingsForDepth, complete))
                    break;
                if (terminalPosition)
                    break;
            }
            }).detach();
    }

    void StartMoveAnalysis(const std::string& beforeFen, const std::string& afterFen, PieceColor mover, const std::string& playedUci, int materialBefore, int materialAfter, int historyIndex, bool batchMode = false)
    {
        if (!AnalysisEngineReady() || closing_.load())
            return;

        StockfishEngine* analysisEngine = AnalysisEngine();
        const EngineSettings settings = ReadAnalysisEngineSettings();
        const bool fixedDepth = IsFixedDepthAnalysisEnabled();
        const int moveMultiPv = AnalysisLineCount();
        const unsigned int token = batchMode ? 0 : ++moveAnalysisToken_;
        if (!batchMode)
        {
            analysisThinking_ = true;
            lastMoveQualityText_ = L"analyzing...";
        }
        std::string fenTwoMovesAgo;
        std::string previousUci;
        if (historyIndex > 0 && historyIndex < static_cast<int>(history_.size()))
        {
            const MoveRecord& previousRecord = history_[static_cast<size_t>(historyIndex - 1)];
            fenTwoMovesAgo = previousRecord.beforeFen;
            previousUci = previousRecord.uci;
        }

        if (historyIndex >= 0 && historyIndex < static_cast<int>(history_.size()))
            history_[static_cast<size_t>(historyIndex)].analysisRequested = true;
        InvalidateRect(hwnd_, nullptr, FALSE);

        std::thread([this, beforeFen, afterFen, mover, playedUci, materialBefore, materialAfter, fenTwoMovesAgo, previousUci, settings, fixedDepth, token, historyIndex, analysisEngine, batchMode, moveMultiPv]() {
            AnalysisJobGuard analysisJob(analysisJobCount_);
            StockfishAnalysisResult before = AnalyzePositionWithPolicy(analysisEngine, beforeFen, settings, moveMultiPv, fixedDepth);
            StockfishAnalysisResult after = AnalyzePositionWithPolicy(analysisEngine, afterFen, settings, 1, fixedDepth);
            StockfishAnalysisResult singlePassPlayed = BuildSinglePassPlayedMoveResult(before, playedUci);
            const bool afterUsableForQuality = after.ok && !after.engineError && !after.timedOut;
            bool ranAfterForQuality = afterUsableForQuality;

            AnalysisReply* reply = new AnalysisReply{};
            reply->token = token;
            reply->isMoveAnalysis = true;
            reply->batchMoveAnalysis = batchMode;
            reply->ok = before.ok && afterUsableForQuality;
            reply->engineError = before.engineError || after.engineError;
            reply->engineRecovered = before.recoveredAfterError || after.recoveredAfterError;
            reply->timedOut = before.timedOut || after.timedOut;
            reply->abandoned = before.abandoned || after.abandoned;
            reply->retryAttempts = std::max(before.retryAttempts, after.retryAttempts);
            if (before.engineError || before.timedOut)
                reply->engineErrorText = Utf8ToWide(before.errorLine);
            else if (after.engineError || after.timedOut)
                reply->engineErrorText = Utf8ToWide(after.errorLine);
            reply->whiteScoreCp = afterUsableForQuality ? after.whiteScoreCp : singlePassPlayed.whiteScoreCp;
            reply->hasMate = afterUsableForQuality ? after.hasMate : singlePassPlayed.hasMate;
            reply->whiteMate = afterUsableForQuality ? after.whiteMate : singlePassPlayed.whiteMate;
            reply->reachedDepth = std::max(before.reachedDepth, after.reachedDepth);
            reply->requestedDepth = settings.depth;
            reply->terminalPosition = IsTerminalNoBestMoveResult(before) || IsTerminalNoBestMoveResult(after);
            reply->elapsedMs = before.elapsedMs + after.elapsedMs;
            reply->evalText = afterUsableForQuality ? FormatEvalText(after) : FormatEvalText(singlePassPlayed);
            reply->moveTo = UciToSquare(playedUci, 2);
            reply->historyIndex = historyIndex;
            reply->bestMoveUci = before.bestMove;
            if (!before.bestMove.empty())
            {
                reply->arrowFrom = UciToSquare(before.bestMove, 0);
                reply->arrowTo = UciToSquare(before.bestMove, 2);
            }
            FillTopLineReplyFields(reply, before, moveMultiPv);

            if (reply->engineError || reply->timedOut)
            {
                reply->qualityKind = MoveQualityKind::AnalysisUnavailable;
                reply->engineTopMove = false;
                reply->qualityText = reply->timedOut ? (L"Engine timed out: " + reply->engineErrorText) : (L"Stockfish error: " + reply->engineErrorText);
            }
            else
            {
                MoveQualityResult quality = afterUsableForQuality
                    ? EvaluateMoveQuality(before, after, mover, playedUci, beforeFen, fenTwoMovesAgo, previousUci)
                    : EvaluateMoveQualityFromSinglePositionAnalysis(before, mover, playedUci, beforeFen, fenTwoMovesAgo, previousUci);
                std::wstring captureTrapNote;
                std::wstring brilliantWhyText;
                if (afterUsableForQuality && IsPotentialBrilliantCandidateFromBoardOnly(beforeFen, afterFen, playedUci, mover))
                {
                    TryClassifyHangingAllCaptureTrapBrilliant(analysisEngine, before, after, beforeFen, afterFen, mover, playedUci, settings, fixedDepth, quality, &captureTrapNote, &brilliantWhyText);
                }
                reply->qualityKind = quality.kind;
                reply->brilliantWhyText = brilliantWhyText;
                reply->engineTopMove = quality.engineTopMove;
                reply->qualityLossCp = quality.lossCp;
                reply->qualityText = FormatMoveQualityText(quality);
                reply->qualityText += ranAfterForQuality ? L" | before/after eval" : L" | reused single search";
                if (!captureTrapNote.empty())
                    reply->qualityText += captureTrapNote;
            }

            if (!closing_.load())
                PostMessageW(hwnd_, WM_ANALYSIS_DONE, 0, reinterpret_cast<LPARAM>(reply));
            else
                delete reply;
            }).detach();
    }

    void OnAnalysisDone(const AnalysisReply* reply)
    {
        if (!reply)
            return;
        bool stalePgnProgressOnly = false;
        if (reply->variationAnalysis || reply->variationMoveAnalysis)
        {
            if (reply->token != variationAnalysisToken_)
                return;
        }
        else if (reply->isMoveAnalysis)
        {
            if (reply->batchMoveAnalysis)
            {
                if (reply->token != 0 && reply->token != pgnMoveAnalysisToken_)
                {
                    const bool matchingRecord =
                        reply->historyIndex >= 0 &&
                        reply->historyIndex < static_cast<int>(history_.size()) &&
                        !reply->analyzedBeforeFen.empty() &&
                        !reply->analyzedUci.empty() &&
                        history_[static_cast<size_t>(reply->historyIndex)].beforeFen == reply->analyzedBeforeFen &&
                        history_[static_cast<size_t>(reply->historyIndex)].uci == reply->analyzedUci;
                    if (!matchingRecord)
                        return;

                    // A focused/full move-review reply can become stale simply
                    // because the user browsed to another ply or toggled full-game
                    // analysis while Stockfish was still finishing the already
                    // completed search.  Do not throw that work away.  Save any
                    // matching batch move-analysis reply into its MoveRecord, but
                    // keep it record-only so it cannot overwrite the current view's
                    // live status/lines unless the user is viewing that same move.
                    stalePgnProgressOnly = true;
                }
            }
            else if (reply->token != moveAnalysisToken_)
            {
                return;
            }
        }
        else
        {
            if (reply->token != positionAnalysisToken_)
                return;
        }

        if (!stalePgnProgressOnly)
        {
            if (reply->isMoveAnalysis)
                analysisThinking_ = false;
            else
                analysisThinking_ = !reply->progressiveComplete;
        }

        if (reply->timedOut)
        {
            DisableAnalysisAfterTimeout(reply->engineErrorText.empty() ? L"engine timed out" : reply->engineErrorText);
            return;
        }

        if (reply->engineError)
        {
            std::wstring message = L"Stockfish error detected";
            if (!reply->engineErrorText.empty())
                message += L": " + reply->engineErrorText;
            message += L" | Stockfish rejected this position/command.";
            message += L" Engine process will be restarted and the board will be kept unchanged.";
            RestartEnginesAfterEngineProblemKeepingBoard(message);
            return;
        }

        if (!reply->ok && !reply->isMoveAnalysis)
        {
            analysisThinking_ = false;
            engineStatusText_ = L"Analysis did not return a result yet. Board kept unchanged.";
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        if (reply->variationMoveAnalysis)
        {
            if (!reply->ok)
            {
                engineStatusText_ = L"What-if move analysis did not return a result.";
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }

            evalValid_ = true;
            evalWhiteCp_ = reply->whiteScoreCp;
            evalHasMate_ = reply->hasMate;
            evalWhiteMate_ = reply->whiteMate;
            evalText_ = reply->evalText;

            variationLastMoveKind_ = reply->qualityKind;
            variationLastMoveTop_ = reply->engineTopMove;
            variationLastMoveText_ = reply->qualityText;
            if (reply->moveTo.valid())
                variationLastMoveSquare_ = reply->moveTo;

            lastMoveBadgeSquare_ = variationLastMoveSquare_;
            lastMoveQualityKind_ = variationLastMoveKind_;
            lastMoveWasEngineTopChoice_ = variationLastMoveTop_;
            lastMoveQualityText_ = variationLastMoveText_;

            std::wstring status = L"What-if move: ";
            status += variationLastMoveText_;
            engineStatusText_ = status;

            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        if (reply->variationAnalysis)
        {
            if (!reply->ok)
            {
                analysisThinking_ = false;
                engineStatusText_ = L"What-if line analysis did not return a result.";
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }

            evalValid_ = true;
            evalWhiteCp_ = reply->whiteScoreCp;
            evalHasMate_ = reply->hasMate;
            evalWhiteMate_ = reply->whiteMate;
            evalText_ = reply->evalText;

            analysisLineTexts_ = reply->lineTexts;
            analysisLinePvs_ = reply->linePvs;
            analysisArrowFrom_ = reply->arrowFrom;
            analysisArrowTo_ = reply->arrowTo;
            analysisWhiteArrowFrom_ = reply->arrowFrom;
            analysisWhiteArrowTo_ = reply->arrowTo;
            analysisBlackArrowFrom_ = {};
            analysisBlackArrowTo_ = {};

            variationBestMoveUci_ = reply->bestMoveUci;

            if (reply->terminalPosition)
            {
                engineStatusText_ = L"What-if line is terminal: no legal moves to analyze.";
            }
            else
            {
                std::wostringstream status;
                status << L"What-if line depth ";
                if (reply->reachedDepth > 0)
                    status << reply->reachedDepth;
                else
                    status << reply->requestedDepth;
                if (reply->progressiveEndDepth > reply->requestedDepth)
                {
                    status << L"/" << reply->progressiveEndDepth;
                    status << (reply->progressiveComplete ? L" complete" : L" continuing...");
                }
                engineStatusText_ = status.str();
            }

            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        if (reply->ok && !stalePgnProgressOnly)
        {
            const bool latestMoveReply =
                reply->isMoveAnalysis &&
                reply->historyIndex == static_cast<int>(history_.size()) - 1 &&
                !IsViewingHistory() &&
                !variationActive_;

            if (!reply->isMoveAnalysis || latestMoveReply)
            {
                evalValid_ = true;
                evalWhiteCp_ = reply->whiteScoreCp;
                evalHasMate_ = reply->hasMate;
                evalWhiteMate_ = reply->whiteMate;
                evalText_ = reply->evalText;
            }

            if (!reply->isMoveAnalysis)
            {
                analysisLineTexts_ = reply->lineTexts;
                analysisLinePvs_ = reply->linePvs;
                if (appMode_ == AppMode::AnalyzePosition || appMode_ == AppMode::RemotePlay)
                {
                    analysisArrowFrom_ = reply->arrowFrom;
                    analysisArrowTo_ = reply->arrowTo;
                    analysisWhiteArrowFrom_ = reply->whiteArrowFrom;
                    analysisWhiteArrowTo_ = reply->whiteArrowTo;
                    analysisBlackArrowFrom_ = reply->blackArrowFrom;
                    analysisBlackArrowTo_ = reply->blackArrowTo;
                }
                else
                {
                    analysisArrowFrom_ = {};
                    analysisArrowTo_ = {};
                    analysisWhiteArrowFrom_ = {};
                    analysisWhiteArrowTo_ = {};
                    analysisBlackArrowFrom_ = {};
                    analysisBlackArrowTo_ = {};
                }

                if (reply->terminalPosition)
                {
                    engineStatusText_ = L"Terminal position: no legal moves to analyze.";
                }
                else
                {
                    std::wostringstream status;
                    status << L"Analysis depth ";
                    if (reply->reachedDepth > 0)
                        status << reply->reachedDepth;
                    else
                        status << reply->requestedDepth;

                    if (reply->progressiveEndDepth > reply->requestedDepth)
                    {
                        status << L"/" << reply->progressiveEndDepth;
                        if (!reply->progressiveComplete)
                            status << L" continuing...";
                        else
                            status << L" complete";
                    }

                    engineStatusText_ = status.str();
                }
            }
        }

        if (reply->isMoveAnalysis && !reply->qualityText.empty())
        {
            if (reply->pgnFirstPass)
            {
                pgnFirstPassActive_ = true;
                pgnFirstPassDone_ = reply->pgnFirstPassDone;
                pgnFirstPassTotal_ = reply->pgnFirstPassTotal;
                // In focused mode the first-pass total is 1/1, so hiding the row as
                // soon as the first reply arrives makes both progress displays look
                // frozen/blank while deeper focused searches continue. Keep the row
                // visible for focused analysis until the focused worker finishes.
                if (!reply->focusedMoveOnly && pgnFirstPassTotal_ > 0 && pgnFirstPassDone_ >= pgnFirstPassTotal_)
                    pgnFirstPassActive_ = false;
            }

            if (reply->historyIndex >= 0 && reply->historyIndex < static_cast<int>(history_.size()))
            {
                MoveRecord& record = history_[static_cast<size_t>(reply->historyIndex)];
                const int replyDepth = std::max(reply->requestedDepth, reply->reachedDepth);
                const int savedReplyDepth = replyDepth > 0 ? replyDepth : reply->requestedDepth;
                const int recordSavedDepth = std::max(record.evalDepth, std::max(record.topLinesDepth, record.suggestedArrowDepth));
                MoveQualityKind storedKind = reply->qualityKind;
                bool storedTopMove = reply->engineTopMove;
                std::wstring storedQualityText = reply->qualityText;

                if (IsMoveByBookIndex(reply->historyIndex))
                {
                    storedKind = MoveQualityKind::ByTheBook;
                    storedTopMove = false;
                    storedQualityText = L"Opening";
                }

                const bool storedKindIsReal = storedKind != MoveQualityKind::None && storedKind != MoveQualityKind::AnalysisUnavailable;
                const bool existingKindIsReal = record.hasQualityMarker &&
                    record.qualityKind != MoveQualityKind::None &&
                    record.qualityKind != MoveQualityKind::AnalysisUnavailable;
                const bool replyIsLowerDepthThanSaved = savedReplyDepth > 0 && recordSavedDepth > 0 && savedReplyDepth < recordSavedDepth;
                const bool preserveExistingQuality = existingKindIsReal && (!storedKindIsReal || replyIsLowerDepthThanSaved);

                // Focused/single-move searches can be interrupted by browsing to another
                // ply.  A stopped or older-depth reply must never erase a real saved
                // quality badge/counter.  This was why every non-opening label vanished
                // after back/forward navigation: openings were protected by the book
                // override above, while interrupted focused replies could overwrite the
                // record with None/AnalysisUnavailable or an older depth.
                if (!preserveExistingQuality)
                {
                    record.qualityKind = storedKind;
                    record.engineTopMove = storedTopMove;
                    record.hasQualityMarker = storedKindIsReal;
                    record.hasAccuracyLoss = reply->ok && storedKindIsReal;
                    record.accuracyLossCp = storedKind == MoveQualityKind::ByTheBook
                        ? 0
                        : AccuracySummaryLossCp(reply->qualityLossCp);
                    record.qualityText = storedQualityText;
                    record.brilliantWhyText = storedKind == MoveQualityKind::Brilliant ? reply->brilliantWhyText : L"";
                    if (reply->moveTo.valid())
                        record.to = reply->moveTo;
                }
                else if (!record.to.valid() && reply->moveTo.valid())
                {
                    record.to = reply->moveTo;
                }

                if (reply->batchMoveAnalysis && reply->ok)
                {
                    record.analysisTargetDepth = std::max(record.analysisTargetDepth, reply->progressiveEndDepth);
                    if (reply->terminalPosition)
                    {
                        record.analysisTerminal = true;
                        record.nextAnalysisDepth = std::max(record.nextAnalysisDepth, reply->progressiveEndDepth + 1);
                        record.analysisTargetDepth = std::max(record.analysisTargetDepth, reply->progressiveEndDepth);
                        record.analysisDepthComplete = true;
                    }
                    else
                    {
                        record.analysisTerminal = false;
                        if (reply->pgnMoveNextDepth > 0)
                            record.nextAnalysisDepth = std::max(record.nextAnalysisDepth, reply->pgnMoveNextDepth);
                        else if (savedReplyDepth > 0)
                            record.nextAnalysisDepth = std::max(record.nextAnalysisDepth, savedReplyDepth + 2);
                        record.analysisDepthComplete = reply->progressiveComplete;
                    }
                }

                if (reply->ok && savedReplyDepth >= record.evalDepth)
                {
                    record.hasEval = true;
                    record.evalWhiteCp = reply->whiteScoreCp;
                    record.evalHasMate = reply->hasMate;
                    record.evalWhiteMate = reply->whiteMate;
                    record.evalDepth = savedReplyDepth;
                    record.evalText = reply->evalText;
                }

                if (reply->ok && !reply->bestMoveUci.empty() && savedReplyDepth >= record.suggestedArrowDepth)
                {
                    record.bestMoveUci = reply->bestMoveUci;
                    record.suggestedArrowDepth = savedReplyDepth;

                    if (reply->bestMoveUci != record.uci && reply->arrowFrom.valid() && reply->arrowTo.valid())
                    {
                        record.hasSuggestedArrow = true;
                        record.suggestedArrowFrom = reply->arrowFrom;
                        record.suggestedArrowTo = reply->arrowTo;
                    }
                    else if (savedReplyDepth >= record.suggestedArrowDepth)
                    {
                        record.hasSuggestedArrow = false;
                        record.suggestedArrowFrom = {};
                        record.suggestedArrowTo = {};
                    }
                }

                if (reply->ok && !reply->lineTexts.empty() && savedReplyDepth >= record.topLinesDepth)
                {
                    record.hasTopLines = true;
                    record.topLinesDepth = savedReplyDepth;
                    record.topLineTexts = reply->lineTexts;
                    record.topLinePvs = reply->linePvs;
                    if (!reply->bestMoveUci.empty())
                        record.bestMoveUci = reply->bestMoveUci;
                }

                RebuildMoveQualityStats();
                if (reply->batchMoveAnalysis)
                    RecalculateGameAccuracySummary();

                if (IsViewingHistory() && viewedPly_ == reply->historyIndex + 1)
                {
                    ApplySavedMoveAnalysisToVisibleUi(record, stalePgnProgressOnly ? "stale focused reply now visible" : "focused reply now visible");
                }
            }

            if (stalePgnProgressOnly)
            {
                const bool viewingSameMove =
                    IsViewingHistory() &&
                    viewedPly_ == reply->historyIndex + 1;
                if (viewingSameMove)
                {
                    std::wostringstream restored;
                    restored << L"Restored saved move analysis result at depth "
                        << std::max(reply->requestedDepth, reply->reachedDepth) << L".";
                    engineStatusText_ = restored.str();
                    AddDebugLogLine("!! stale PGN move-analysis reply saved and rehydrated for the currently viewed move");
                }
                else
                {
                    AddDebugLogLine("!! stale PGN move-analysis reply saved to matching move record without changing current UI");
                }
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }

            if (!IsViewingHistory() && reply->historyIndex == static_cast<int>(history_.size()) - 1)
            {
                const MoveRecord& record = history_.back();
                lastMoveQualityText_ = record.qualityText;
                lastMoveBadgeSquare_ = record.to;
                lastMoveQualityKind_ = record.qualityKind;
                lastMoveWasEngineTopChoice_ = record.engineTopMove;
            }

            if (reply->batchMoveAnalysis && reply->pgnFullAnalysisComplete)
            {
                RecalculateGameAccuracySummary();
                pgnFirstPassActive_ = reply->focusedMoveOnly;
                pgnFirstPassDone_ = reply->focusedMoveOnly ? 1 : 0;
                pgnFirstPassTotal_ = reply->focusedMoveOnly ? 1 : 0;

                if (reply->focusedMoveOnly)
                {
                    std::wostringstream summary;
                    const int displayDepth = std::max(reply->requestedDepth, reply->reachedDepth);
                    summary << L"Focused move evaluation complete at depth "
                        << displayDepth << L".";
                    engineStatusText_ = summary.str();

                    std::ostringstream debug;
                    debug << "!! focused move analysis complete: depth=" << displayDepth
                        << " historyIndex=" << reply->historyIndex;
                    AddDebugLogLine(debug.str());
                }
                else
                {
                    std::wostringstream summary;
                    summary << L"Full evaluation complete. White accuracy "
                        << std::fixed << std::setprecision(1) << whiteAccuracyPercent_
                        << L"% (est. " << whiteEstimatedElo_ << L" Elo), Black accuracy "
                        << std::fixed << std::setprecision(1) << blackAccuracyPercent_
                        << L"% (est. " << blackEstimatedElo_ << L" Elo).";
                    engineStatusText_ = summary.str();

                    std::ostringstream debug;
                    debug << "!! accuracy summary: white=" << std::fixed << std::setprecision(1) << whiteAccuracyPercent_
                        << "% avgLoss=" << whiteAverageLossCp_ << " elo~" << whiteEstimatedElo_
                        << " black=" << blackAccuracyPercent_
                        << "% avgLoss=" << blackAverageLossCp_ << " elo~" << blackEstimatedElo_;
                    AddDebugLogLine(debug.str());
                }
            }
            else if (reply->batchMoveAnalysis && reply->token != 0)
            {
                if (reply->terminalPosition)
                {
                    engineStatusText_ = reply->focusedMoveOnly
                        ? L"Focused move analysis: terminal position, no legal moves; saved as complete."
                        : L"Full game analysis: terminal move saved as complete; continuing other moves...";
                }
                else
                {
                    const int completedDepth = std::max(reply->requestedDepth, reply->reachedDepth);
                    int displayDepth = completedDepth;
                    if (reply->focusedMoveOnly && !reply->progressiveComplete && reply->pgnMoveNextDepth > 0)
                    {
                        const int maxDisplayDepth = reply->progressiveEndDepth > 0 ? reply->progressiveEndDepth : reply->pgnMoveNextDepth;
                        displayDepth = std::max(displayDepth, ClampInt(reply->pgnMoveNextDepth, 1, maxDisplayDepth));
                    }
                    engineStatusText_ = reply->focusedMoveOnly ? L"Focused move analysis depth " : L"Full game analysis depth ";
                    engineStatusText_ += std::to_wstring(displayDepth);
                    engineStatusText_ += L"/";
                    engineStatusText_ += std::to_wstring(reply->progressiveEndDepth);
                    if (reply->focusedMoveOnly)
                        engineStatusText_ += L" (1/1 move)";
                    else if (pgnFirstPassTotal_ > 0)
                    {
                        engineStatusText_ += L" (first pass ";
                        engineStatusText_ += std::to_wstring(pgnFirstPassDone_);
                        engineStatusText_ += L"/";
                        engineStatusText_ += std::to_wstring(pgnFirstPassTotal_);
                        engineStatusText_ += L")";
                    }
                    if (reply->progressiveComplete)
                        engineStatusText_ += L" complete.";
                    else
                        engineStatusText_ += L" running...";
                }
            }
        }

        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    bool IsViewingHistory() const
    {
        return viewedPly_ >= 0;
    }

    const Board& DisplayBoardForDrawing() const
    {
        if (variationActive_)
            return board_;
        return IsViewingHistory() ? viewedBoard_ : board_;
    }

    PieceColor DisplayTurnForDrawing() const
    {
        if (variationActive_)
            return currentTurn_;
        if (!IsViewingHistory())
            return currentTurn_;
        if (viewedPly_ <= 0)
            return PieceColor::White;
        if (viewedPly_ <= static_cast<int>(history_.size()))
            return history_[static_cast<size_t>(viewedPly_ - 1)].turnAfter;
        return currentTurn_;
    }

    void ClearLiveMoveBadge()
    {
        lastMoveQualityText_.clear();
        lastMoveBadgeSquare_ = {};
        lastMoveQualityKind_ = MoveQualityKind::None;
        lastMoveWasEngineTopChoice_ = false;
    }

    bool GetDisplayedMoveBadge(Square& square, MoveQualityKind& kind, bool& topMove) const
    {
        if (variationActive_)
        {
            if (!variationLastMoveSquare_.valid() || variationLastMoveKind_ == MoveQualityKind::None)
                return false;

            square = variationLastMoveSquare_;
            kind = variationLastMoveKind_;
            topMove = variationLastMoveTop_;
            return true;
        }

        if (IsViewingHistory())
        {
            if (viewedPly_ <= 0 || viewedPly_ > static_cast<int>(history_.size()))
                return false;

            const MoveRecord& record = history_[static_cast<size_t>(viewedPly_ - 1)];
            if (!record.hasQualityMarker || !record.to.valid())
                return false;

            square = record.to;
            kind = record.qualityKind;
            topMove = record.engineTopMove;
            return kind != MoveQualityKind::None;
        }

        if (!lastMoveBadgeSquare_.valid() || lastMoveQualityKind_ == MoveQualityKind::None)
            return false;

        square = lastMoveBadgeSquare_;
        kind = lastMoveQualityKind_;
        topMove = lastMoveWasEngineTopChoice_;
        return true;
    }

    void RefreshViewedBoard()
    {
        if (!IsViewingHistory())
        {
            viewedBoard_ = board_;
            return;
        }

        if (viewedPly_ <= 0)
        {
            viewedBoard_ = initialBoard_;
        }
        else if (viewedPly_ <= static_cast<int>(history_.size()))
        {
            viewedBoard_ = history_[static_cast<size_t>(viewedPly_ - 1)].boardAfter;
        }
        else
        {
            viewedPly_ = -1;
            viewedBoard_ = board_;
        }

        ClearSelection();
    }

    void CheckpointVisibleViewedMoveAnalysisBeforeLeaving(const char* reason = nullptr)
    {
        if (!IsViewingHistory() || viewedPly_ <= 0 || viewedPly_ > static_cast<int>(history_.size()))
            return;

        MoveRecord& record = history_[static_cast<size_t>(viewedPly_ - 1)];
        bool changed = false;

        // If the currently viewed move has visible analysis that has not yet been
        // copied into the per-move record, checkpoint it before navigation changes
        // viewedPly_.  This covers the race where the UI has already been updated
        // but the focused PGN reply is interrupted/stale before the record is
        // rehydrated on back/forward.
        if (!record.hasEval && evalValid_)
        {
            record.hasEval = true;
            record.evalWhiteCp = evalWhiteCp_;
            record.evalHasMate = evalHasMate_;
            record.evalWhiteMate = evalWhiteMate_;
            record.evalText = evalText_;
            record.evalDepth = std::max(record.evalDepth, pgnMoveAnalysisActiveStartDepth_ > 0 ? pgnMoveAnalysisActiveStartDepth_ : std::max(record.evalDepth, std::max(record.topLinesDepth, record.suggestedArrowDepth)));
            changed = true;
        }

        if (!record.hasTopLines && !analysisLineTexts_.empty())
        {
            record.hasTopLines = true;
            record.topLineTexts = analysisLineTexts_;
            record.topLinePvs = analysisLinePvs_;
            record.topLinesDepth = std::max(record.topLinesDepth, pgnMoveAnalysisActiveStartDepth_ > 0 ? pgnMoveAnalysisActiveStartDepth_ : std::max(record.evalDepth, std::max(record.topLinesDepth, record.suggestedArrowDepth)));
            changed = true;
        }

        const bool hasLiveArrow = analysisArrowFrom_.valid() && analysisArrowTo_.valid();
        const bool hasWhiteArrow = analysisWhiteArrowFrom_.valid() && analysisWhiteArrowTo_.valid();
        const bool hasBlackArrow = analysisBlackArrowFrom_.valid() && analysisBlackArrowTo_.valid();
        if (!record.hasSuggestedArrow && (hasLiveArrow || hasWhiteArrow || hasBlackArrow))
        {
            record.hasSuggestedArrow = true;
            record.suggestedArrowDepth = std::max(record.suggestedArrowDepth, pgnMoveAnalysisActiveStartDepth_ > 0 ? pgnMoveAnalysisActiveStartDepth_ : std::max(record.evalDepth, std::max(record.topLinesDepth, record.suggestedArrowDepth)));
            if (hasLiveArrow)
            {
                record.suggestedArrowFrom = analysisArrowFrom_;
                record.suggestedArrowTo = analysisArrowTo_;
            }
            else if (hasWhiteArrow)
            {
                record.suggestedArrowFrom = analysisWhiteArrowFrom_;
                record.suggestedArrowTo = analysisWhiteArrowTo_;
            }
            else
            {
                record.suggestedArrowFrom = analysisBlackArrowFrom_;
                record.suggestedArrowTo = analysisBlackArrowTo_;
            }
            changed = true;
        }

        if (!record.hasQualityMarker && lastMoveQualityKind_ != MoveQualityKind::None && lastMoveQualityKind_ != MoveQualityKind::AnalysisUnavailable)
        {
            record.qualityKind = lastMoveQualityKind_;
            record.engineTopMove = lastMoveWasEngineTopChoice_;
            record.hasQualityMarker = true;
            record.qualityText = lastMoveQualityText_;
            if (!record.to.valid())
                record.to = lastMoveBadgeSquare_.valid() ? lastMoveBadgeSquare_ : UciToSquare(record.uci, 2);
            changed = true;
        }

        if (changed)
        {
            RebuildMoveQualityStats();
            std::ostringstream debug;
            debug << "!! checkpointed visible analysis into MoveRecord before navigation";
            if (reason && *reason)
                debug << ": " << reason;
            debug << " historyIndex=" << (viewedPly_ - 1)
                << " evalDepth=" << record.evalDepth
                << " topLinesDepth=" << record.topLinesDepth
                << " hasQuality=" << (record.hasQualityMarker ? "yes" : "no")
                << " hasArrow=" << (record.hasSuggestedArrow ? "yes" : "no");
            AddDebugLogLine(debug.str());
        }
    }

    int FocusedRunningTargetDepthForRecord(int historyIndex, const MoveRecord& record) const
    {
        const int savedDepth = std::max(record.evalDepth, std::max(record.topLinesDepth, record.suggestedArrowDepth));
        if (!pgnMoveAnalysisActive_ ||
            pgnMoveAnalysisActiveFullContinuous_ ||
            pgnMoveAnalysisActiveFocusedIndex_ != historyIndex)
        {
            return savedDepth;
        }

        int targetDepth = record.nextAnalysisDepth;
        if (targetDepth <= 0)
            targetDepth = pgnMoveAnalysisActiveStartDepth_;

        if (targetDepth <= 0)
            return savedDepth;

        const int minDepth = pgnMoveAnalysisActiveStartDepth_ > 0 ? pgnMoveAnalysisActiveStartDepth_ : targetDepth;
        const int maxDepth = pgnMoveAnalysisActiveMaxDepth_ > 0 ? pgnMoveAnalysisActiveMaxDepth_ : targetDepth;
        targetDepth = ClampInt(targetDepth, minDepth, maxDepth);

        return std::max(savedDepth, targetDepth);
    }

    void ApplySavedMoveAnalysisToVisibleUi(const MoveRecord& record, const char* reason = nullptr)
    {
        if (record.hasEval)
        {
            evalValid_ = true;
            evalWhiteCp_ = record.evalWhiteCp;
            evalHasMate_ = record.evalHasMate;
            evalWhiteMate_ = record.evalWhiteMate;
            evalText_ = record.evalText;
        }

        if (record.hasTopLines)
        {
            analysisLineTexts_ = record.topLineTexts;
            analysisLinePvs_ = record.topLinePvs;
        }
        else if (IsViewingHistory())
        {
            // Do not let stale live-position lines remain on top of a viewed
            // history move that has no saved lines yet.
            analysisLineTexts_.clear();
            analysisLinePvs_.clear();
        }

        analysisArrowFrom_ = {};
        analysisArrowTo_ = {};
        analysisWhiteArrowFrom_ = {};
        analysisWhiteArrowTo_ = {};
        analysisBlackArrowFrom_ = {};
        analysisBlackArrowTo_ = {};

        if (record.hasSuggestedArrow && record.suggestedArrowFrom.valid() && record.suggestedArrowTo.valid())
        {
            analysisArrowFrom_ = record.suggestedArrowFrom;
            analysisArrowTo_ = record.suggestedArrowTo;

            // History drawing reads the MoveRecord directly, but also mirror the
            // saved arrow into the live arrow fields.  Some redraw paths clear the
            // globals when switching ply/full-game mode, and this keeps the board
            // from looking like the saved result disappeared until the next paint.
            if (record.mover == PieceColor::White)
            {
                analysisWhiteArrowFrom_ = record.suggestedArrowFrom;
                analysisWhiteArrowTo_ = record.suggestedArrowTo;
            }
            else if (record.mover == PieceColor::Black)
            {
                analysisBlackArrowFrom_ = record.suggestedArrowFrom;
                analysisBlackArrowTo_ = record.suggestedArrowTo;
            }
        }

        if (record.hasQualityMarker)
        {
            lastMoveBadgeSquare_ = record.to.valid() ? record.to : UciToSquare(record.uci, 2);
            lastMoveQualityKind_ = record.qualityKind;
            lastMoveWasEngineTopChoice_ = record.engineTopMove;
            lastMoveQualityText_ = record.qualityText;
        }
        else if (IsViewingHistory())
        {
            ClearLiveMoveBadge();
        }

        if (record.hasEval || record.hasTopLines || record.hasQualityMarker || record.hasSuggestedArrow)
        {
            std::wostringstream restored;
            restored << L"Saved move analysis";
            if (record.evalDepth > 0 || record.topLinesDepth > 0 || record.suggestedArrowDepth > 0)
            {
                restored << L" depth ";
                restored << std::max(record.evalDepth, std::max(record.topLinesDepth, record.suggestedArrowDepth));
            }
            if (!record.qualityText.empty())
                restored << L": " << StripLeadingSeparatorForUi(record.qualityText);
            engineStatusText_ = restored.str();
        }

        if (reason && *reason)
        {
            std::ostringstream debug;
            debug << "!! applied saved MoveRecord analysis to visible UI: "
                << reason
                << " evalDepth=" << record.evalDepth
                << " topLinesDepth=" << record.topLinesDepth
                << " hasQuality=" << (record.hasQualityMarker ? "yes" : "no")
                << " hasArrow=" << (record.hasSuggestedArrow ? "yes" : "no");
            AddDebugLogLine(debug.str());
        }
    }

    void RehydrateViewedMoveAnalysisUiFromRecord(const char* reason = nullptr)
    {
        if (!IsViewingHistory() || viewedPly_ <= 0 || viewedPly_ > static_cast<int>(history_.size()))
            return;

        RebuildMoveQualityStats();
        const MoveRecord& record = history_[static_cast<size_t>(viewedPly_ - 1)];
        if (!record.hasEval && !record.hasTopLines && !record.hasQualityMarker && !record.hasSuggestedArrow)
        {
            // Important: browsing away/back must not show stale analysis from the
            // previously viewed move.  Clear only the visible mirrors; the actual
            // saved per-move records remain untouched.
            analysisLineTexts_.clear();
            analysisLinePvs_.clear();
            analysisArrowFrom_ = {};
            analysisArrowTo_ = {};
            analysisWhiteArrowFrom_ = {};
            analysisWhiteArrowTo_ = {};
            analysisBlackArrowFrom_ = {};
            analysisBlackArrowTo_ = {};
            ClearLiveMoveBadge();
            return;
        }

        ApplySavedMoveAnalysisToVisibleUi(record, reason);
    }

    void NavigateMoveHistory(int direction)
    {
        if (variationActive_)
        {
            if (direction < 0)
                HandleVariationBack();
            else if (direction > 0)
                HandleVariationForward();
            return;
        }

        CheckpointVisibleViewedMoveAnalysisBeforeLeaving("move history navigation");
        InterruptMoveReviewAnalysisForViewChange("move history navigation");

        if (direction < 0)
        {
            if (history_.empty())
                return;

            if (!IsViewingHistory())
                viewedPly_ = static_cast<int>(history_.size());
            else if (viewedPly_ > 0)
                --viewedPly_;
        }
        else if (direction > 0)
        {
            if (!IsViewingHistory())
                return;

            if (viewedPly_ < static_cast<int>(history_.size()))
                ++viewedPly_;
            else
                viewedPly_ = -1;
        }

        RefreshViewedBoard();
        RehydrateViewedMoveAnalysisUiFromRecord("move history navigation");
        UpdateMoveNavButtons();
        UpdateGameStatus();

        if (appMode_ == AppMode::AnalyzePosition && IsMoveEvaluationEnabled() && !IsFullContinuousAnalysisEnabled())
            AnalyzeAllUnanalyzedMoves();

        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void JumpMoveHistoryToStart()
    {
        if (variationActive_)
        {
            // In the gray what-if board, the history navigation buttons should
            // walk the variation line itself.  The first/back-to-start button
            // should show the original real-board position as ply 0 instead of
            // immediately exiting the gray board.
            variationPly_ = 0;
            ApplyVariationToCurrentPly();
            return;
        }

        if (history_.empty())
            return;

        CheckpointVisibleViewedMoveAnalysisBeforeLeaving("jump to first move");
        InterruptMoveReviewAnalysisForViewChange("jump to first move");
        viewedPly_ = 0;
        RefreshViewedBoard();
        RehydrateViewedMoveAnalysisUiFromRecord("jump to first move");
        UpdateMoveNavButtons();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void JumpMoveHistoryToEnd()
    {
        if (variationActive_)
        {
            // Last/end while in the gray board means the end of the what-if
            // variation, not the end of the real PGN history.  If there are no
            // what-if moves yet, stay on the base position at ply 0.
            variationPly_ = static_cast<int>(variationMoves_.size());
            ApplyVariationToCurrentPly();
            return;
        }

        if (history_.empty())
            return;

        CheckpointVisibleViewedMoveAnalysisBeforeLeaving("jump to live board/end");
        InterruptMoveReviewAnalysisForViewChange("jump to live board/end");
        viewedPly_ = -1;
        RefreshViewedBoard();
        RehydrateViewedMoveAnalysisUiFromRecord("jump to live board/end");
        UpdateMoveNavButtons();
        UpdateGameStatus();

        if (appMode_ == AppMode::AnalyzePosition && IsMoveEvaluationEnabled() && !IsFullContinuousAnalysisEnabled())
            AnalyzeAllUnanalyzedMoves();

        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void LayoutMoveNavButtons()
    {
        if (!firstMoveButton_ || !prevMoveButton_ || !nextMoveButton_ || !lastMoveButton_ || boardSize_ <= 0.0f)
            return;

        const int edgeButtonW = 54;
        const int stepButtonW = 46;
        const int buttonH = 26;
        const int gap = 8;
        const int totalW = edgeButtonW * 2 + stepButtonW * 2 + gap * 3;
        const int y = static_cast<int>(std::floor(boardTop_ + boardSize_ + 33.0f));
        const int startX = static_cast<int>(std::floor(boardLeft_ + boardSize_ * 0.5f - totalW * 0.5f));

        int x = startX;
        SetWindowPos(firstMoveButton_, nullptr, x, y, edgeButtonW, buttonH, SWP_NOZORDER);
        x += edgeButtonW + gap;
        SetWindowPos(prevMoveButton_, nullptr, x, y, stepButtonW, buttonH, SWP_NOZORDER);
        x += stepButtonW + gap;
        SetWindowPos(nextMoveButton_, nullptr, x, y, stepButtonW, buttonH, SWP_NOZORDER);
        x += stepButtonW + gap;
        SetWindowPos(lastMoveButton_, nullptr, x, y, edgeButtonW, buttonH, SWP_NOZORDER);

        UpdateMoveNavButtons();
    }


    static std::vector<std::string> SplitPvMoves(const std::string& pv)
    {
        std::vector<std::string> moves;
        std::istringstream stream(pv);
        std::string move;
        while (stream >> move)
        {
            if (!move.empty())
                moves.push_back(move);
        }
        return moves;
    }

    static bool PointInRect(float x, float y, const D2D1_RECT_F& rect)
    {
        return x >= rect.left && x <= rect.right && y >= rect.top && y <= rect.bottom;
    }

    static PieceType PieceTypeFromFenChar(char ch)
    {
        switch (static_cast<char>(std::tolower(static_cast<unsigned char>(ch))))
        {
        case 'p': return PieceType::Pawn;
        case 'n': return PieceType::Knight;
        case 'b': return PieceType::Bishop;
        case 'r': return PieceType::Rook;
        case 'q': return PieceType::Queen;
        case 'k': return PieceType::King;
        default: return PieceType::None;
        }
    }

    bool SetVariationBaseFromFen(const std::string& fen)
    {
        std::istringstream stream(fen);
        std::string placement;
        std::string side;
        std::string castling;
        std::string ep;
        int halfmove = 0;
        int fullmove = 1;

        if (!(stream >> placement >> side >> castling >> ep >> halfmove >> fullmove))
            return false;

        Board parsed{};
        int row = 0;
        int col = 0;
        for (char ch : placement)
        {
            if (ch == '/')
            {
                if (col != 8)
                    return false;
                ++row;
                col = 0;
                continue;
            }

            if (row < 0 || row >= 8)
                return false;

            if (std::isdigit(static_cast<unsigned char>(ch)))
            {
                const int empty = ch - '0';
                if (empty <= 0 || col + empty > 8)
                    return false;
                col += empty;
                continue;
            }

            if (col < 0 || col >= 8)
                return false;

            const PieceType type = PieceTypeFromFenChar(ch);
            if (type == PieceType::None)
                return false;

            parsed[row][col] = Piece{ type, std::isupper(static_cast<unsigned char>(ch)) ? PieceColor::White : PieceColor::Black };
            ++col;
        }

        if (row != 7 || col != 8)
            return false;

        CastlingRights rights{};
        rights.whiteKingSide = castling.find('K') != std::string::npos;
        rights.whiteQueenSide = castling.find('Q') != std::string::npos;
        rights.blackKingSide = castling.find('k') != std::string::npos;
        rights.blackQueenSide = castling.find('q') != std::string::npos;

        Square epSquare{};
        if (ep != "-")
            epSquare = UciToSquare(ep, 0);

        variationBaseBoard_ = parsed;
        variationBaseTurn_ = (!side.empty() && side[0] == 'b') ? PieceColor::Black : PieceColor::White;
        variationBaseCastling_ = rights;
        variationBaseEnPassant_ = epSquare;
        variationBaseHalfmove_ = std::max(0, halfmove);
        variationBaseFullmove_ = std::max(1, fullmove);
        return true;
    }

    void SaveVariationBaseFromCurrent()
    {
        variationBaseBoard_ = board_;
        variationBaseTurn_ = currentTurn_;
        variationBaseCastling_ = castlingRights_;
        variationBaseEnPassant_ = enPassantTarget_;
        variationBaseHalfmove_ = halfmoveClock_;
        variationBaseFullmove_ = fullmoveNumber_;
    }

    void RestoreVariationBase()
    {
        board_ = variationBaseBoard_;
        currentTurn_ = variationBaseTurn_;
        castlingRights_ = variationBaseCastling_;
        enPassantTarget_ = variationBaseEnPassant_;
        halfmoveClock_ = variationBaseHalfmove_;
        fullmoveNumber_ = variationBaseFullmove_;
        gameOver_ = false;
        viewedPly_ = -1;
        viewedBoard_ = board_;
    }

    bool SetCurrentBoardFromFen(const std::string& fen, bool resetHistory)
    {
        if (!SetVariationBaseFromFen(fen))
            return false;

        RestoreVariationBase();
        ClearRemoteTerminalStateForNewPosition(resetHistory ? "loaded new FEN/current position" : "synced current position");
        ClearSelection();
        ClearLiveMoveBadge();

        if (resetHistory)
        {
            initialBoard_ = board_;
            history_.clear();
            lastMoveFromSquare_ = {};
            lastMoveToSquare_ = {};
            ClearMoveQualityStats();
        }

        UpdateMoveNavButtons();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
        return true;
    }

    void ClearVariationUiOnly()
    {
        variationBestMoveUci_.clear();
        variationLastMoveFromSquare_ = {};
        variationLastMoveFromSquare_ = {};
        variationLastMoveSquare_ = {};
        variationLastMoveKind_ = MoveQualityKind::None;
        variationLastMoveTop_ = false;
        variationLastMoveText_.clear();
        analysisLineTexts_.clear();
        analysisLinePvs_.clear();
        analysisArrowFrom_ = {};
        analysisArrowTo_ = {};
        analysisWhiteArrowFrom_ = {};
        analysisWhiteArrowTo_ = {};
        analysisBlackArrowFrom_ = {};
        analysisBlackArrowTo_ = {};
    }

    void SaveVariationReturnState()
    {
        variationReturnBoard_ = board_;
        variationReturnTurn_ = currentTurn_;
        variationReturnCastling_ = castlingRights_;
        variationReturnEnPassant_ = enPassantTarget_;
        variationReturnHalfmove_ = halfmoveClock_;
        variationReturnFullmove_ = fullmoveNumber_;
        variationReturnViewedPly_ = viewedPly_;
        variationReturnWasHistory_ = IsViewingHistory();
    }

    void RestoreVariationReturnState()
    {
        board_ = variationReturnBoard_;
        currentTurn_ = variationReturnTurn_;
        castlingRights_ = variationReturnCastling_;
        enPassantTarget_ = variationReturnEnPassant_;
        halfmoveClock_ = variationReturnHalfmove_;
        fullmoveNumber_ = variationReturnFullmove_;

        if (variationReturnWasHistory_)
        {
            viewedPly_ = variationReturnViewedPly_;
            RefreshViewedBoard();
        }
        else
        {
            viewedPly_ = -1;
            viewedBoard_ = board_;
        }
    }

    bool BeginVariationFromViewedHistory()
    {
        if (appMode_ != AppMode::AnalyzePosition || variationActive_ || !IsViewingHistory() || history_.empty())
            return false;

        std::string baseFen;
        if (viewedPly_ <= 0)
            baseFen = history_.front().beforeFen;
        else if (viewedPly_ <= static_cast<int>(history_.size()))
            baseFen = history_[static_cast<size_t>(viewedPly_ - 1)].afterFen;

        if (baseFen.empty())
            return false;

        const bool preserveFullGamePgnAnalysis = IsFullContinuousAnalysisEnabled();
        CheckpointVisibleViewedMoveAnalysisBeforeLeaving("enter gray-board/variation mode");
        InterruptMoveReviewAnalysisForViewChange("enter gray-board/variation mode");

        ++positionAnalysisToken_;
        ++moveAnalysisToken_;
        ++variationAnalysisToken_;
        if (!preserveFullGamePgnAnalysis)
        {
            ++pgnMoveAnalysisToken_;
            pgnFirstPassActive_ = false;
            pgnFirstPassDone_ = 0;
            pgnFirstPassTotal_ = 0;
        }

        SaveVariationReturnState();
        if (!SetVariationBaseFromFen(baseFen))
            return false;

        variationActive_ = true;
        variationMoves_.clear();
        variationPly_ = 0;
        return ApplyVariationToCurrentPly();
    }

    void CancelVariationViewSilently()
    {
        if (!variationActive_)
            return;

        const bool preserveFullGamePgnAnalysis = IsFullContinuousAnalysisEnabled();
        ++variationAnalysisToken_;
        ++positionAnalysisToken_;
        ++moveAnalysisToken_;
        if (!preserveFullGamePgnAnalysis)
        {
            ++pgnMoveAnalysisToken_;
            pgnFirstPassActive_ = false;
            pgnFirstPassDone_ = 0;
            pgnFirstPassTotal_ = 0;
        }
        RestoreVariationReturnState();
        variationActive_ = false;
        variationMoves_.clear();
        variationPly_ = 0;
        ClearVariationUiOnly();
        ClearLiveMoveBadge();
    }

    void ExitVariationView()
    {
        if (!variationActive_)
            return;

        CancelVariationViewSilently();

        engineStatusText_ = L"Exited what-if line view.";
        UpdateMoveNavButtons();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);

        if (appMode_ == AppMode::AnalyzePosition)
            RestartPositionAnalysisForCurrentMode();
    }

    static bool ChesskitMateIsForMover(bool hasMate, int whiteMate, PieceColor mover)
    {
        return hasMate &&
            ((mover == PieceColor::White && whiteMate > 0) ||
                (mover == PieceColor::Black && whiteMate < 0));
    }

    static bool ChesskitQualityTooWeakForBrilliant(const MoveQualityResult& quality)
    {
        // Allow ?! / Inaccuracy moves to become Brilliant when the capture-path
        // sacrifice verification proves the tactic. Anything below ?! is still
        // too weak and cannot be upgraded.
        return quality.kind == MoveQualityKind::Mistake ||
            quality.kind == MoveQualityKind::Blunder ||
            quality.kind == MoveQualityKind::AnalysisUnavailable;
    }

    static std::string ChesskitPieceTypeDebugName(PieceType type)
    {
        switch (type)
        {
        case PieceType::King: return "King";
        case PieceType::Queen: return "Queen";
        case PieceType::Rook: return "Rook";
        case PieceType::Bishop: return "Bishop";
        case PieceType::Knight: return "Knight";
        case PieceType::Pawn: return "Pawn";
        default: return "Piece";
        }
    }

    static std::string ChesskitColorDebugName(PieceColor color)
    {
        switch (color)
        {
        case PieceColor::White: return "White";
        case PieceColor::Black: return "Black";
        default: return "Unknown";
        }
    }

    static int ChesskitFullmoveNumberFromFen(const std::string& fen)
    {
        std::istringstream stream(fen);
        std::string placement;
        std::string side;
        std::string castling;
        std::string ep;
        int halfmove = 0;
        int fullmove = 1;
        if (stream >> placement >> side >> castling >> ep >> halfmove >> fullmove)
            return std::max(1, fullmove);
        return 1;
    }

    static std::string ChesskitBrilliantMoveLogContext(const std::string& beforeFen, const std::string& playedUci, PieceColor mover)
    {
        const int fullmove = ChesskitFullmoveNumberFromFen(beforeFen);
        std::ostringstream out;
        out << "[Brilliant] move " << fullmove << (mover == PieceColor::Black ? "... " : ". ");

        Board beforeBoard{};
        PieceColor turn = PieceColor::White;
        Square enPassant{};
        const Square from = UciToSquare(playedUci, 0);
        if (from.valid() && ChesskitParseFenBoard(beforeFen, beforeBoard, turn, enPassant))
        {
            const Piece moving = beforeBoard[from.row][from.col];
            out << ChesskitColorDebugName(mover) << ' ' << ChesskitPieceTypeDebugName(moving.type) << ' ';
        }
        else
        {
            out << ChesskitColorDebugName(mover) << " move ";
        }

        out << (playedUci.empty() ? "(none)" : playedUci);
        return out.str();
    }

    static std::string ChesskitAnalysisPvForDebug(const StockfishAnalysisResult& result)
    {
        if (!result.lines.empty() && !result.lines[0].pv.empty())
            return result.lines[0].pv;
        return result.bestMove;
    }

    static std::string ChesskitCompactMoveSequenceForWhy(const std::string& firstMove, const std::string& pv, int maxMoves = 8)
    {
        std::vector<std::string> moves;
        if (!firstMove.empty())
            moves.push_back(firstMove);

        const std::vector<std::string> pvMoves = SplitUciPvMoves(pv);
        for (const std::string& move : pvMoves)
        {
            if (static_cast<int>(moves.size()) >= maxMoves)
                break;
            if (move.empty())
                continue;
            moves.push_back(move);
        }

        std::ostringstream out;
        for (size_t i = 0; i < moves.size(); ++i)
        {
            if (i > 0)
                out << ' ';
            out << moves[i];
        }
        if (static_cast<int>(pvMoves.size()) + (firstMove.empty() ? 0 : 1) > maxMoves)
            out << " ...";
        return out.str();
    }

    static std::wstring StripLeadingSeparatorForUi(std::wstring text)
    {
        while (!text.empty() && (text.front() == L' ' || text.front() == L'|' || text.front() == L'-'))
            text.erase(text.begin());
        while (!text.empty() && text.front() == L' ')
            text.erase(text.begin());
        return text;
    }

    static std::string ChesskitBoolFlagText(bool value)
    {
        return value ? "yes" : "no";
    }

    static int ChesskitLineScoreForComparison(const StockfishAnalysisLine& line)
    {
        return ScoreForComparison(line.hasMate, line.whiteMate, line.whiteScoreCp);
    }

    static int ChesskitScoreForMover(int whiteScore, PieceColor mover)
    {
        return mover == PieceColor::White ? whiteScore : -whiteScore;
    }

    static bool ChesskitBrilliantBlockedByBetterEngineMove(
        const StockfishAnalysisResult& before,
        const StockfishAnalysisResult& after,
        PieceColor mover,
        const std::string& playedUci,
        std::wstring* note = nullptr)
    {
        if (!before.ok || !after.ok || playedUci.size() < 4)
            return false;

        std::string bestMove = before.bestMove;
        bool bestHasMate = before.hasMate;
        int bestWhiteMate = before.whiteMate;
        int bestWhiteScore = before.ScoreForComparisons();

        if (!before.lines.empty() && !before.lines[0].pv.empty())
        {
            bestMove = FirstMoveFromPv(before.lines[0].pv);
            bestHasMate = before.lines[0].hasMate;
            bestWhiteMate = before.lines[0].whiteMate;
            bestWhiteScore = ChesskitLineScoreForComparison(before.lines[0]);
        }

        if (bestMove.empty() || bestMove == playedUci)
            return false;

        const int playedWhiteScore = after.ScoreForComparisons();
        const int bestMoverScore = ChesskitScoreForMover(bestWhiteScore, mover);
        const int playedMoverScore = ChesskitScoreForMover(playedWhiteScore, mover);
        const int betterByCp = bestMoverScore - playedMoverScore;

        const bool bestIsMateForMover = ChesskitMateIsForMover(bestHasMate, bestWhiteMate, mover);
        const bool playedIsMateForMover = ChesskitMateIsForMover(after.hasMate, after.whiteMate, mover);

        // Stockfish can report nearly equal lines a few centipawns apart. Do not
        // let noise block a sacrifice/trap brilliant, but reject it when the
        // engine has a clearly better move or a forced mate that this move misses.
        constexpr int kBrilliantBetterMoveToleranceCp = 25;
        const bool missedForcedMate = bestIsMateForMover && !playedIsMateForMover;
        if (!missedForcedMate && betterByCp <= kBrilliantBetterMoveToleranceCp)
            return false;

        if (note)
        {
            *note += L" | brilliant blocked: engine prefers ";
            *note += Utf8ToWide(bestMove);
            if (missedForcedMate)
            {
                *note += L" with mate";
                if (bestWhiteMate != 0)
                {
                    *note += L" in ";
                    *note += std::to_wstring(std::abs(bestWhiteMate));
                }
            }
            else
            {
                *note += L" by ";
                *note += std::to_wstring(betterByCp);
                *note += L" cp";
            }
        }

        return true;
    }

    bool TryClassifyHangingAllCaptureTrapBrilliant(
        StockfishEngine* analysisEngine,
        const StockfishAnalysisResult& before,
        const StockfishAnalysisResult& after,
        const std::string& beforeFen,
        const std::string& afterFen,
        PieceColor mover,
        const std::string& playedUci,
        const EngineSettings& settings,
        bool fixedDepth,
        MoveQualityResult& quality,
        std::wstring* note = nullptr,
        std::wstring* whyText = nullptr)
    {
        if (whyText)
            whyText->clear();

        const std::string logContext = ChesskitBrilliantMoveLogContext(beforeFen, playedUci, mover);
        auto logBrilliant = [&](const std::string& message) {
            AddDebugLogLine(logContext + " | " + message);
            };
        auto failBrilliant = [&](const std::string& reason) -> bool {
            logBrilliant("FAIL: " + reason);
            return false;
            };

        logBrilliant("checking brilliant candidate");

        if (!analysisEngine)
            return failBrilliant("analysis engine is not available");
        if (playedUci.size() < 4)
            return failBrilliant("played move UCI is invalid");
        if (quality.kind == MoveQualityKind::Brilliant)
            return failBrilliant("move is already marked Brilliant");

        Board afterBoard{};
        PieceColor sideToMove = PieceColor::White;
        Square enPassant{};
        if (!ChesskitParseFenBoard(afterFen, afterBoard, sideToMove, enPassant))
            return failBrilliant("could not parse after-move FEN");

        const Square target = UciToSquare(playedUci, 2);
        if (!target.valid())
            return failBrilliant("sacrificed target square is invalid");

        const Piece movedPiece = afterBoard[target.row][target.col];
        if (movedPiece.type == PieceType::None || movedPiece.color != mover)
            return failBrilliant("played piece is not on the target square after the move");

        const PieceColor opponent = mover == PieceColor::White ? PieceColor::Black : PieceColor::White;
        if (sideToMove != opponent)
            return failBrilliant("opponent is not side to move after the sacrifice");

        const bool sacrificeGivesCheck = IsKingInCheck(afterBoard, opponent);
        std::vector<std::string> legalRepliesAfterSacrifice;
        bool checkSacrificeOnlyLegalCapture = false;
        if (sacrificeGivesCheck)
        {
            legalRepliesAfterSacrifice = ChesskitLegalUciMovesFromBoard(afterBoard, opponent, enPassant);
            checkSacrificeOnlyLegalCapture =
                legalRepliesAfterSacrifice.size() == 1 &&
                UciMoveEndsOnSquare(legalRepliesAfterSacrifice.front(), target);

            std::ostringstream checkGate;
            checkGate << "check sacrifice gate: legal replies=" << legalRepliesAfterSacrifice.size()
                << ", only-capture=" << ChesskitBoolFlagText(checkSacrificeOnlyLegalCapture);
            if (!legalRepliesAfterSacrifice.empty())
                checkGate << ", reply=" << legalRepliesAfterSacrifice.front();
            logBrilliant(checkGate.str());
        }

        Board beforeBoard{};
        PieceColor beforeTurn = PieceColor::White;
        Square beforeEnPassant{};
        if (!ChesskitParseFenBoard(beforeFen, beforeBoard, beforeTurn, beforeEnPassant))
            return failBrilliant("could not parse before-move FEN");

        const Square source = UciToSquare(playedUci, 0);
        if (!source.valid())
            return failBrilliant("sacrificed source square is invalid");

        const Piece sacrificedSourcePiece = beforeBoard[source.row][source.col];
        if (sacrificedSourcePiece.type == PieceType::None || sacrificedSourcePiece.color != mover)
            return failBrilliant("could not identify sacrificed piece before the move");

        const int sacrificedSourceValue = ChesskitPieceUnitValue(sacrificedSourcePiece.type);
        if (sacrificedSourceValue <= 1)
        {
            std::ostringstream pawnSacrificeReason;
            pawnSacrificeReason << "sacrificed piece value must be greater than 1; "
                << ChesskitPieceTypeDebugName(sacrificedSourcePiece.type)
                << " value=" << sacrificedSourceValue;
            return failBrilliant(pawnSacrificeReason.str());
        }

        bool initialCapturedOpponentPiece = false;
        int initialMovingValue = 0;
        int initialCapturedValue = 0;
        PieceType initialCapturedType = PieceType::None;
        if (!ChesskitInitialMoveCaptureInfo(beforeFen, playedUci, mover, &initialCapturedOpponentPiece, &initialMovingValue, &initialCapturedValue, &initialCapturedType))
            return failBrilliant("could not inspect initial capture material");

        // Any move that captures enemy material is only a Brilliant sacrifice if
        // the moved/sacrificed piece is worth MORE than the piece it captured.
        // Equal or lower-value captures are trades/wins, not sacrifice brilliants.
        if (!checkSacrificeOnlyLegalCapture && initialCapturedOpponentPiece && initialMovingValue <= initialCapturedValue)
        {
            std::ostringstream tradeReason;
            tradeReason << "initial capture is not a sacrifice: moved value "
                << initialMovingValue << " <= captured value " << initialCapturedValue;
            return failBrilliant(tradeReason.str());
        }

        bool lowerValueCaptureSacrifice = false;
        bool pureHangingPiece = false;
        bool higherValueCapturableByLower = false;
        const bool normalSacrificeBait = ChesskitSacrificeBaitCandidate(beforeFen, afterFen, playedUci, mover, &lowerValueCaptureSacrifice, &pureHangingPiece, &higherValueCapturableByLower);
        if (!normalSacrificeBait && !checkSacrificeOnlyLegalCapture)
            return failBrilliant("move is not a lower-value sacrifice, undefended hanging-piece bait, higher-value piece capturable by lower material, or forced check capture sacrifice");

        {
            std::ostringstream flags;
            flags << "sacrifice flags: lower-value=" << ChesskitBoolFlagText(lowerValueCaptureSacrifice)
                << ", hanging=" << ChesskitBoolFlagText(pureHangingPiece)
                << ", higher-value-capturable-by-lower=" << ChesskitBoolFlagText(higherValueCapturableByLower)
                << ", forced-check-capture=" << ChesskitBoolFlagText(checkSacrificeOnlyLegalCapture);
            logBrilliant(flags.str());
        }

        const std::vector<std::string> captures = ChesskitPossibleCapturesOfTarget(afterBoard, target, opponent, enPassant);
        if (captures.empty())
            return failBrilliant("no opponent piece can capture the sacrificed piece");

        {
            std::ostringstream listedCaptures;
            listedCaptures << "candidate capture paths:";
            for (const std::string& captureUci : captures)
                listedCaptures << ' ' << captureUci;
            logBrilliant(listedCaptures.str());
        }

        std::vector<std::string> legalCaptures;
        for (const std::string& captureUci : captures)
        {
            Board captureBoard = afterBoard;
            Square captureEnPassant = enPassant;
            ChesskitApplyUciMoveToBoard(captureBoard, captureUci, captureEnPassant);
            if (IsKingInCheck(captureBoard, opponent))
            {
                logBrilliant("skip illegal capture path " + captureUci + ": capturer king would be in check");
                continue;
            }
            legalCaptures.push_back(captureUci);
        }

        if (legalCaptures.empty())
            return failBrilliant("all capture candidates were illegal; no legal capture path was checked");

        const bool topEngineSimpleSacrifice =
            quality.engineTopMove &&
            (lowerValueCaptureSacrifice || pureHangingPiece);

        if (topEngineSimpleSacrifice)
        {
            std::vector<std::string> topEngineLegalCaptures = legalCaptures;
            if (!checkSacrificeOnlyLegalCapture)
            {
                std::vector<std::string> unpinnedTopEngineCaptures;
                for (const std::string& captureUci : topEngineLegalCaptures)
                {
                    std::string pinReason;
                    if (ChesskitCaptureWouldUnpinHigherValuePiece(afterBoard, captureUci, mover, &pinReason))
                    {
                        logBrilliant("skip top-engine sacrifice capture path " + captureUci + ": capturer is pinned to higher material" + (pinReason.empty() ? std::string{} : (" | " + pinReason)));
                        continue;
                    }
                    unpinnedTopEngineCaptures.push_back(captureUci);
                }
                topEngineLegalCaptures = unpinnedTopEngineCaptures;
            }

            if (topEngineLegalCaptures.empty())
                return failBrilliant("top-engine sacrifice relies only on capturers pinned to higher material");

            std::wstring materialDeficitReason;
            if (!ChesskitTopEngineSacrificeMainLineKeepsMoverBehindMaterial(afterFen, after, mover, &materialDeficitReason))
            {
                logBrilliant("skip top-engine sacrifice shortcut: " + WideToUtf8(materialDeficitReason));
            }
            else
            {
                std::wstring sacrificeKind;
                if (lowerValueCaptureSacrifice && pureHangingPiece)
                    sacrificeKind = L"lower-value/hanging";
                else if (lowerValueCaptureSacrifice)
                    sacrificeKind = L"lower-value";
                else
                    sacrificeKind = L"hanging";

                std::wstring captureSummary = L"top engine move " + sacrificeKind + L" sacrifice";
                captureSummary += L" | ";
                captureSummary += materialDeficitReason;

                std::string topEnginePv;
                if (!after.lines.empty() && !after.lines[0].pv.empty())
                    topEnginePv = after.lines[0].pv;
                const std::string compactSequence = ChesskitCompactMoveSequenceForWhy(
                    topEnginePv.empty() ? after.bestMove : std::string{},
                    topEnginePv,
                    8);
                if (!compactSequence.empty())
                {
                    captureSummary += L" | line ";
                    captureSummary += Utf8ToWide(compactSequence);
                }

                quality.kind = MoveQualityKind::Brilliant;
                quality.trapSacrifice = true;

                if (note)
                {
                    *note = L" | top-engine ";
                    *note += sacrificeKind;
                    *note += L" sacrifice verified ";
                    *note += captureSummary;
                }
                if (whyText)
                    *whyText = StripLeadingSeparatorForUi(captureSummary);

                logBrilliant("PASS: top engine move simple sacrifice classified as Brilliant | " + WideToUtf8(captureSummary));
                return true;
            }
        }

        std::vector<std::string> brilliantCaptures = legalCaptures;
        const int sacrificedValue = ChesskitPieceUnitValue(movedPiece.type);
        if (checkSacrificeOnlyLegalCapture)
        {
            brilliantCaptures.clear();
            brilliantCaptures.push_back(legalRepliesAfterSacrifice.front());
        }
        else if (!pureHangingPiece)
        {
            brilliantCaptures.clear();
            for (const std::string& captureUci : legalCaptures)
            {
                const int attackerValue = ChesskitCaptureAttackerValue(afterBoard, captureUci);
                if (attackerValue > 0 && attackerValue < sacrificedValue)
                {
                    brilliantCaptures.push_back(captureUci);
                }
                else
                {
                    std::ostringstream skipCapture;
                    skipCapture << "skip defended-bait capture path " << captureUci
                        << ": attacker value " << attackerValue
                        << " is not lower than bait value " << sacrificedValue;
                    logBrilliant(skipCapture.str());
                }
            }

            if (brilliantCaptures.empty())
                return failBrilliant("defended bait has no legal lower-value capturer; equal/higher-value captures are not Brilliant bait");
        }

        if (!checkSacrificeOnlyLegalCapture)
        {
            std::vector<std::string> unpinnedCaptures;
            for (const std::string& captureUci : brilliantCaptures)
            {
                std::string pinReason;
                if (ChesskitCaptureWouldUnpinHigherValuePiece(afterBoard, captureUci, mover, &pinReason))
                {
                    logBrilliant("skip capture path " + captureUci + ": capturer is pinned to higher material" + (pinReason.empty() ? std::string{} : (" | " + pinReason)));
                    continue;
                }
                unpinnedCaptures.push_back(captureUci);
            }
            brilliantCaptures = unpinnedCaptures;
            if (brilliantCaptures.empty())
                return failBrilliant("all capture paths rely on a capturer pinned to higher material");
        }

        {
            std::ostringstream verifiedCaptures;
            verifiedCaptures << "verified brilliant capture paths:";
            for (const std::string& captureUci : brilliantCaptures)
                verifiedCaptures << ' ' << captureUci;
            logBrilliant(verifiedCaptures.str());
        }

        const int materialBeforeInitialMove = ChesskitMaterialForMover(beforeBoard, mover);
        const int materialBeforeOpponentCapture = ChesskitMaterialForMover(afterBoard, mover);
        std::wstring captureSummary;
        bool verifiedByDeclinedLowerValueCapture = false;

        // Narrow declined-sacrifice branch: only for an actual higher-value piece
        // taking lower material. If the engine's best reply does NOT recapture
        // the sacrificed piece, the already-computed after-position PV may still
        // prove that declining loses forced mate, queen +2, or 5+ total material
        // including the initially captured piece. This intentionally does not
        // reintroduce the old generic decline check.
        if (lowerValueCaptureSacrifice && initialCapturedOpponentPiece && initialMovingValue > initialCapturedValue)
        {
            std::wstring declineOutcome;
            std::string declineMove;
            std::string declinePv;
            if (ChesskitAnalyzedDeclinedLowerValueCaptureHasBrilliantOutcome(
                afterFen,
                after,
                mover,
                materialBeforeInitialMove,
                brilliantCaptures,
                checkSacrificeOnlyLegalCapture ? 0 : 3,
                &declineOutcome,
                &declineMove,
                &declinePv))
            {
                verifiedByDeclinedLowerValueCapture = true;
                captureSummary = declineOutcome;
                const std::string declinedCompactSequence = ChesskitCompactMoveSequenceForWhy(
                    declinePv.empty() ? declineMove : std::string{},
                    declinePv,
                    8);
                if (!declinedCompactSequence.empty())
                {
                    captureSummary += L" | line ";
                    captureSummary += Utf8ToWide(declinedCompactSequence);
                }

                std::ostringstream declinePass;
                declinePass << "PASS declined lower-value capture sacrifice";
                if (!declineOutcome.empty())
                    declinePass << " | " << WideToUtf8(declineOutcome);
                if (!declinePv.empty())
                    declinePass << " | pv " << declinePv;
                logBrilliant(declinePass.str());
            }
            else if (!declineOutcome.empty())
            {
                logBrilliant("declined lower-value capture branch did not pass: " + WideToUtf8(declineOutcome));
            }
        }

        if (!verifiedByDeclinedLowerValueCapture)
        {
            for (const std::string& captureUci : brilliantCaptures)
            {
                Board captureBoard = afterBoard;
                Square captureEnPassant = enPassant;
                ChesskitApplyUciMoveToBoard(captureBoard, captureUci, captureEnPassant);

                const std::string captureFen = ChesskitBuildFenFromBoard(captureBoard, mover, captureEnPassant, 0, 1);
                logBrilliant("checking capture path " + captureUci + " | fen " + captureFen);

                StockfishAnalysisResult captureAnalysis = AnalyzePositionWithPolicy(analysisEngine, captureFen, settings, 1, fixedDepth);
                const std::string capturePv = ChesskitAnalysisPvForDebug(captureAnalysis);
                if (captureAnalysis.engineError || captureAnalysis.timedOut || !captureAnalysis.ok)
                {
                    if (note)
                    {
                        *note += L" | brilliant blocked: could not verify capture ";
                        *note += Utf8ToWide(captureUci);
                    }
                    std::string reason = "capture path " + captureUci + " could not be verified by Stockfish";
                    if (!captureAnalysis.errorLine.empty())
                        reason += " | engine: " + captureAnalysis.errorLine;
                    return failBrilliant(reason);
                }

                std::wstring outcomeNote;
                if (!ChesskitAnalyzedCaptureContinuationHasBrilliantOutcome(
                    captureFen,
                    captureAnalysis,
                    mover,
                    materialBeforeOpponentCapture,
                    checkSacrificeOnlyLegalCapture ? 0 : 3,
                    &outcomeNote))
                {
                    if (note)
                    {
                        *note += L" | brilliant blocked: capture ";
                        *note += Utf8ToWide(captureUci);
                        if (!outcomeNote.empty())
                        {
                            *note += L" -> ";
                            *note += outcomeNote;
                        }
                    }

                    std::string reason = "capture path " + captureUci + " failed outcome check";
                    if (!outcomeNote.empty())
                        reason += ": " + WideToUtf8(outcomeNote);
                    if (!capturePv.empty())
                        reason += " | pv " + capturePv;
                    return failBrilliant(reason);
                }

                std::ostringstream pathPass;
                pathPass << "PASS capture path " << captureUci;
                if (!outcomeNote.empty())
                    pathPass << " -> " << WideToUtf8(outcomeNote);
                if (!capturePv.empty())
                    pathPass << " | pv " << capturePv;
                logBrilliant(pathPass.str());

                if (!captureSummary.empty())
                    captureSummary += L", ";
                captureSummary += Utf8ToWide(captureUci);
                if (!outcomeNote.empty())
                {
                    captureSummary += L" -> ";
                    captureSummary += outcomeNote;
                }
                const std::string compactSequence = ChesskitCompactMoveSequenceForWhy(captureUci, capturePv, 8);
                if (!compactSequence.empty())
                {
                    captureSummary += L" | line ";
                    captureSummary += Utf8ToWide(compactSequence);
                }
            }
        }

        if (ChesskitQualityTooWeakForBrilliant(quality))
        {
            if (note)
                *note += L" | brilliant blocked: move quality too low";
            return failBrilliant("base move quality is too low for Brilliant");
        }
        logBrilliant("PASS base move quality check");

        std::wstring betterMoveNote;
        if (!verifiedByDeclinedLowerValueCapture &&
            quality.kind != MoveQualityKind::Inaccuracy &&
            ChesskitBrilliantBlockedByBetterEngineMove(before, after, mover, playedUci, &betterMoveNote))
        {
            if (note && !betterMoveNote.empty())
                *note += betterMoveNote;
            std::string reason = "engine had a clearly better move";
            if (!betterMoveNote.empty())
                reason += ": " + WideToUtf8(betterMoveNote);
            return failBrilliant(reason);
        }
        if (verifiedByDeclinedLowerValueCapture)
            logBrilliant("PASS better-engine-move check skipped for verified declined lower-value capture sacrifice");
        else if (quality.kind == MoveQualityKind::Inaccuracy)
            logBrilliant("PASS better-engine-move check skipped for allowed ?! base quality");
        else
            logBrilliant("PASS better-engine-move check");

        quality.kind = MoveQualityKind::Brilliant;
        quality.trapSacrifice = true;
        if (note)
        {
            if (checkSacrificeOnlyLegalCapture)
                *note = L" | forced-check capture sacrifice verified ";
            else if (verifiedByDeclinedLowerValueCapture)
                *note = L" | declined lower-value capture sacrifice verified ";
            else if (lowerValueCaptureSacrifice && pureHangingPiece && higherValueCapturableByLower)
                *note = L" | lower-value/hanging/lower-capturer sacrifice verified ";
            else if (lowerValueCaptureSacrifice && pureHangingPiece)
                *note = L" | sacrifice/hanging captures verified ";
            else if (lowerValueCaptureSacrifice && higherValueCapturableByLower)
                *note = L" | lower-value/lower-capturer sacrifice verified ";
            else if (pureHangingPiece && higherValueCapturableByLower)
                *note = L" | hanging/lower-capturer sacrifice verified ";
            else if (lowerValueCaptureSacrifice)
                *note = L" | lower-value sacrifice captures verified ";
            else if (higherValueCapturableByLower)
                *note = L" | lower-value capturer sacrifice verified ";
            else
                *note = L" | hanging captures verified ";
            *note += captureSummary;
        }
        if (whyText)
        {
            *whyText = captureSummary;
            *whyText = StripLeadingSeparatorForUi(*whyText);
        }

        logBrilliant("PASS: classified as Brilliant | " + WideToUtf8(captureSummary));
        return true;
    }

    void StartVariationMoveAnalysis(const std::string& beforeFen, const std::string& afterFen, PieceColor mover, const std::string& playedUci, int materialBefore, int materialAfter)
    {
        if (!AnalysisEngineReady() || closing_.load() || !variationActive_)
            return;

        StockfishEngine* analysisEngine = AnalysisEngine();
        const EngineSettings settings = ReadAnalysisEngineSettings();
        const bool fixedDepth = IsFixedDepthAnalysisEnabled();
        const int moveMultiPv = AnalysisLineCount();
        const unsigned int token = variationAnalysisToken_.load();

        std::thread([this, beforeFen, afterFen, mover, playedUci, materialBefore, materialAfter, settings, fixedDepth, token, analysisEngine, moveMultiPv]() {
            AnalysisJobGuard analysisJob(analysisJobCount_);
            StockfishAnalysisResult before = AnalyzePositionWithPolicy(analysisEngine, beforeFen, settings, moveMultiPv, fixedDepth);
            StockfishAnalysisResult after = AnalyzePositionWithPolicy(analysisEngine, afterFen, settings, 1, fixedDepth);

            AnalysisReply* reply = new AnalysisReply{};
            reply->token = token;
            reply->variationMoveAnalysis = true;
            reply->isMoveAnalysis = true;
            reply->ok = after.ok && !before.engineError && !after.engineError && !before.timedOut && !after.timedOut;
            reply->engineError = before.engineError || after.engineError;
            reply->engineRecovered = before.recoveredAfterError || after.recoveredAfterError;
            reply->timedOut = before.timedOut || after.timedOut;
            reply->abandoned = before.abandoned || after.abandoned;
            reply->retryAttempts = std::max(before.retryAttempts, after.retryAttempts);
            if (before.engineError || before.timedOut)
                reply->engineErrorText = Utf8ToWide(before.errorLine);
            else if (after.engineError || after.timedOut)
                reply->engineErrorText = Utf8ToWide(after.errorLine);

            reply->whiteScoreCp = after.whiteScoreCp;
            reply->hasMate = after.hasMate;
            reply->whiteMate = after.whiteMate;
            reply->reachedDepth = std::max(before.reachedDepth, after.reachedDepth);
            reply->requestedDepth = settings.depth;
            reply->terminalPosition = IsTerminalNoBestMoveResult(before) || IsTerminalNoBestMoveResult(after);
            reply->elapsedMs = before.elapsedMs + after.elapsedMs;
            reply->evalText = FormatEvalText(after);
            reply->moveTo = UciToSquare(playedUci, 2);
            reply->bestMoveUci = before.bestMove;
            if (!before.bestMove.empty())
            {
                reply->arrowFrom = UciToSquare(before.bestMove, 0);
                reply->arrowTo = UciToSquare(before.bestMove, 2);
            }
            FillTopLineReplyFields(reply, before, moveMultiPv);

            if (reply->engineError || reply->timedOut)
            {
                reply->qualityKind = MoveQualityKind::AnalysisUnavailable;
                reply->engineTopMove = false;
                reply->qualityText = reply->timedOut ? (L"Engine timed out: " + reply->engineErrorText) : (L"Stockfish error: " + reply->engineErrorText);
            }
            else
            {
                MoveQualityResult quality = EvaluateMoveQuality(before, after, mover, playedUci, beforeFen, std::string(), std::string());
                std::wstring captureTrapNote;
                std::wstring brilliantWhyText;
                TryClassifyHangingAllCaptureTrapBrilliant(analysisEngine, before, after, beforeFen, afterFen, mover, playedUci, settings, fixedDepth, quality, &captureTrapNote, &brilliantWhyText);
                reply->qualityKind = quality.kind;
                reply->brilliantWhyText = brilliantWhyText;
                reply->engineTopMove = quality.engineTopMove;
                reply->qualityLossCp = quality.lossCp;
                reply->qualityText = FormatMoveQualityText(quality);
                if (!captureTrapNote.empty())
                    reply->qualityText += captureTrapNote;
                if (!before.bestMove.empty() && before.bestMove != playedUci)
                {
                    reply->qualityText += L" | best ";
                    reply->qualityText += Utf8ToWide(before.bestMove);
                }
                reply->qualityText += L" | what-if";
            }

            if (!closing_.load() && token == variationAnalysisToken_.load())
                PostMessageW(hwnd_, WM_ANALYSIS_DONE, 0, reinterpret_cast<LPARAM>(reply));
            else
                delete reply;
            }).detach();
    }

    void StartVariationAnalysis(const std::string& fen)
    {
        if (!AnalysisEngineReady() || closing_.load())
            return;

        // In focused/single-analysis mode, entering gray-board mode first stops
        // the focused PGN worker so its partial result can be checkpointed.  Do
        // not immediately clear that stop request and start a variation search on
        // the same engine while the old worker is still unwinding; otherwise the
        // new gray-board analysis is abandoned and nothing runs until Evaluate
        // Position is toggled.  Queue the normal deferred restart instead, which
        // will come back through RestartPositionAnalysisForCurrentMode() and start
        // this variation search after the previous worker is fully idle.
        if (!IsFullContinuousAnalysisEnabled() &&
            (analysisJobCount_.load(std::memory_order_relaxed) > 0 || pgnMoveAnalysisActive_))
        {
            RequestAnalysisRestartDeferred(L"what-if position analysis requested while focused analysis is stopping", false);
            return;
        }
        if (!IsFullContinuousAnalysisEnabled() && analysisRestartPending_)
            return;

        analysisEngine_.ClearStopSearchRequest();

        StockfishEngine* analysisEngine = AnalysisEngine();
        EngineSettings baseSettings = ReadAnalysisEngineSettings();
        const bool fixedDepth = IsFixedDepthAnalysisEnabled();
        const int multiPv = AnalysisLineCount();
        const unsigned int token = ++variationAnalysisToken_;
        analysisThinking_ = true;

        std::thread([this, fen, baseSettings, fixedDepth, multiPv, token, analysisEngine]() {
            AnalysisJobGuard analysisJob(analysisJobCount_);
            const bool progressive = !fixedDepth && baseSettings.maximumStrength && baseSettings.depth < 60;
            const int startDepth = PositiveSearchDepth(baseSettings.depth);
            const int endDepth = progressive ? 60 : startDepth;

            const int progressiveDepthStep = progressive ? 2 : 1;
            for (int depth = startDepth; depth <= endDepth; depth += progressiveDepthStep)
            {
                if (closing_.load() || token != variationAnalysisToken_.load())
                    return;

                EngineSettings settingsForDepth = baseSettings;
                settingsForDepth.depth = depth;

                StockfishAnalysisResult result = AnalyzePositionWithPolicy(analysisEngine, fen, settingsForDepth, multiPv, fixedDepth);
                if (closing_.load() || token != variationAnalysisToken_.load())
                    return;

                AnalysisReply* reply = new AnalysisReply{};
                reply->token = token;
                reply->variationAnalysis = true;
                reply->ok = result.ok && !result.engineError;
                reply->engineError = result.engineError;
                reply->engineRecovered = result.recoveredAfterError;
                reply->timedOut = result.timedOut;
                reply->abandoned = result.abandoned;
                reply->retryAttempts = result.retryAttempts;
                if (result.engineError || result.timedOut)
                    reply->engineErrorText = Utf8ToWide(result.errorLine);
                reply->whiteScoreCp = result.whiteScoreCp;
                reply->hasMate = result.hasMate;
                reply->whiteMate = result.whiteMate;
                reply->reachedDepth = result.reachedDepth;
                reply->requestedDepth = settingsForDepth.depth;
                reply->progressiveEndDepth = endDepth;
                reply->terminalPosition = IsTerminalNoBestMoveResult(result);
                reply->progressiveComplete = reply->terminalPosition || depth >= endDepth;
                reply->elapsedMs = result.elapsedMs;
                reply->evalText = FormatEvalText(result);
                reply->bestMoveUci = result.bestMove;
                if (!result.bestMove.empty())
                {
                    reply->arrowFrom = UciToSquare(result.bestMove, 0);
                    reply->arrowTo = UciToSquare(result.bestMove, 2);
                }
                FillTopLineReplyFields(reply, result, multiPv);

                const bool terminalPosition = reply->terminalPosition;
                if (!closing_.load() && token == variationAnalysisToken_.load())
                    PostMessageW(hwnd_, WM_ANALYSIS_DONE, 0, reinterpret_cast<LPARAM>(reply));
                else
                    delete reply;
                if (terminalPosition)
                    break;
            }
            }).detach();
    }

    bool ApplyVariationToCurrentPly()
    {
        if (!variationActive_)
            return false;

        RestoreVariationBase();
        variationLastMoveSquare_ = {};
        variationLastMoveKind_ = MoveQualityKind::None;
        variationLastMoveTop_ = false;
        variationLastMoveText_.clear();

        const int target = ClampInt(variationPly_, 0, static_cast<int>(variationMoves_.size()));
        variationPly_ = target;

        for (int i = 0; i < target; ++i)
        {
            Move move;
            if (!FindLegalMoveFromUci(variationMoves_[static_cast<size_t>(i)], move))
            {
                variationMoves_.resize(static_cast<size_t>(i));
                variationPly_ = i;
                break;
            }

            const Square to = move.to;
            MakeMove(move, false);

            if (i == variationPly_ - 1)
            {
                variationLastMoveFromSquare_ = move.from;
                variationLastMoveSquare_ = to;
                variationLastMoveKind_ = MoveQualityKind::Best;
                variationLastMoveTop_ = true;
                variationLastMoveText_ = L"What-if move";
            }
        }

        if (variationLastMoveSquare_.valid())
        {
            lastMoveBadgeSquare_ = variationLastMoveSquare_;
            lastMoveQualityKind_ = variationLastMoveKind_;
            lastMoveWasEngineTopChoice_ = variationLastMoveTop_;
            lastMoveQualityText_ = variationLastMoveText_;
        }
        else
        {
            ClearLiveMoveBadge();
        }

        ClearSelection();
        analysisLineTexts_.clear();
        analysisLinePvs_.clear();
        analysisArrowFrom_ = {};
        analysisArrowTo_ = {};
        analysisWhiteArrowFrom_ = {};
        analysisWhiteArrowTo_ = {};
        analysisBlackArrowFrom_ = {};
        analysisBlackArrowTo_ = {};
        variationBestMoveUci_.clear();

        if (variationPly_ <= 0)
        {
            engineStatusText_ = L"What-if line view: original position. Board is gray; press Back again to return to the real board.";
        }
        else
        {
            engineStatusText_ = L"What-if line view: ";
            engineStatusText_ += std::to_wstring(variationPly_);
            engineStatusText_ += L" move";
            if (variationPly_ != 1)
                engineStatusText_ += L"s";
            engineStatusText_ += L" from original position. Board is gray; Back steps through the what-if line first.";
        }

        UpdateMoveNavButtons();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
        StartVariationAnalysis(BuildFen());
        return true;
    }

    void EnterVariationFromPv(const std::string& pv, int moveCount, const std::string& baseFen = std::string())
    {
        const bool preserveFullGamePgnAnalysis = IsFullContinuousAnalysisEnabled();
        ++positionAnalysisToken_;
        ++moveAnalysisToken_;
        ++variationAnalysisToken_;
        if (!preserveFullGamePgnAnalysis)
        {
            ++pgnMoveAnalysisToken_;
            pgnFirstPassActive_ = false;
            pgnFirstPassDone_ = 0;
            pgnFirstPassTotal_ = 0;
        }
        const std::vector<std::string> moves = SplitPvMoves(pv);
        if (moves.empty())
            return;

        if (!variationActive_)
            SaveVariationReturnState();

        if (!baseFen.empty())
        {
            if (!SetVariationBaseFromFen(baseFen))
                return;
        }
        else
        {
            SaveVariationBaseFromCurrent();
        }

        variationActive_ = true;
        variationMoves_ = moves;
        variationPly_ = ClampInt(moveCount, 1, static_cast<int>(variationMoves_.size()));
        ApplyVariationToCurrentPly();
    }

    bool HandleVariationForward()
    {
        if (!variationActive_)
            return false;

        if (variationPly_ < static_cast<int>(variationMoves_.size()))
        {
            ++variationPly_;
            return ApplyVariationToCurrentPly();
        }

        if (!variationBestMoveUci_.empty())
        {
            variationMoves_.push_back(variationBestMoveUci_);
            ++variationPly_;
            return ApplyVariationToCurrentPly();
        }

        return true;
    }

    bool HandleVariationBack()
    {
        if (!variationActive_)
            return false;

        // Back should step through the gray-board move list first.  The old
        // behavior exited as soon as variationPly_ was 1, which made a one-move
        // what-if line disappear immediately.  Now ply 0 is the original
        // real-board position inside the gray board; pressing Back again from
        // ply 0 exits to normal review.
        if (variationPly_ > 0)
        {
            --variationPly_;
            return ApplyVariationToCurrentPly();
        }

        ExitVariationView();
        return true;
    }

    bool HandleBrilliantWhyClick(float x, float y)
    {
        if (brilliantWhyMoveHits_.empty())
            return false;

        const int focusedIndex = FocusedBrilliantHistoryIndex();
        if (focusedIndex < 0 || focusedIndex >= static_cast<int>(history_.size()))
            return false;

        const std::string baseFen = history_[static_cast<size_t>(focusedIndex)].beforeFen;
        if (baseFen.empty())
            return false;

        for (const AnalysisLineMoveHit& hit : brilliantWhyMoveHits_)
        {
            if (!PointInRect(x, y, hit.rect))
                continue;

            EnterVariationFromPv(hit.pv, hit.moveCount, baseFen);
            return true;
        }

        return false;
    }

    bool HandleAnalysisLineClick(float x, float y)
    {
        if (appMode_ != AppMode::AnalyzePosition)
            return false;

        std::string savedBaseFen;
        const bool savedHistoryLine =
            IsViewingHistory() &&
            viewedPly_ > 0 &&
            viewedPly_ <= static_cast<int>(history_.size());

        if (savedHistoryLine)
            savedBaseFen = history_[static_cast<size_t>(viewedPly_ - 1)].beforeFen;

        for (const AnalysisLineMoveHit& hit : analysisLineMoveHits_)
        {
            if (!PointInRect(x, y, hit.rect))
                continue;

            EnterVariationFromPv(hit.pv, hit.moveCount, savedBaseFen);
            return true;
        }

        // Fallback: calculate the clicked PV move from fixed rows/columns.
        // This still works if the old hit list is stale or if text metrics differ.
        if (analysisLinesPanelHeight_ > 0.0f &&
            x >= analysisLinesPanelLeft_ + 78.0f &&
            x <= analysisLinesPanelLeft_ + analysisLinesPanelWidth_ - 8.0f &&
            y >= analysisLinesPanelTop_ + 27.0f &&
            y <= analysisLinesPanelTop_ + analysisLinesPanelHeight_)
        {
            const float lineHeight = 19.0f;
            const int lineIndex = static_cast<int>((y - (analysisLinesPanelTop_ + 29.0f)) / lineHeight);
            const float moveStartX = analysisLinesPanelLeft_ + 86.0f;
            const float moveSlotW = 38.0f;
            const int moveIndex = static_cast<int>((x - moveStartX) / moveSlotW);

            if (lineIndex >= 0 && moveIndex >= 0)
            {
                std::vector<std::string> pvs = analysisLinePvs_;

                if (savedHistoryLine)
                    pvs = history_[static_cast<size_t>(viewedPly_ - 1)].topLinePvs;

                if (lineIndex < static_cast<int>(pvs.size()))
                {
                    const std::vector<std::string> moves = SplitPvMoves(pvs[static_cast<size_t>(lineIndex)]);
                    if (moveIndex < static_cast<int>(moves.size()))
                    {
                        EnterVariationFromPv(pvs[static_cast<size_t>(lineIndex)], moveIndex + 1, savedBaseFen);
                        return true;
                    }
                }
            }
        }

        return false;
    }

    bool ViewMoveQualityHistoryIndex(int historyIndex)
    {
        if (historyIndex < 0 || historyIndex >= static_cast<int>(history_.size()))
            return false;

        if (variationActive_)
            ExitVariationView();

        CheckpointVisibleViewedMoveAnalysisBeforeLeaving("jump to move quality marker");
        InterruptMoveReviewAnalysisForViewChange("jump to move quality marker");
        viewedPly_ = historyIndex + 1;
        RefreshViewedBoard();
        UpdateMoveNavButtons();
        UpdateGameStatus();

        if (appMode_ == AppMode::AnalyzePosition && IsMoveEvaluationEnabled() && !IsFullContinuousAnalysisEnabled())
            AnalyzeAllUnanalyzedMoves();

        InvalidateRect(hwnd_, nullptr, FALSE);
        return true;
    }

    bool JumpToFirstMoveWithQuality(MoveQualityKind kind, PieceColor side)
    {
        if (kind == MoveQualityKind::None)
            return false;

        selectedMoveQualityKind_ = kind;

        for (int i = 0; i < static_cast<int>(history_.size()); ++i)
        {
            const MoveRecord& record = history_[static_cast<size_t>(i)];
            if (record.qualityKind != kind)
                continue;
            if (side != PieceColor::None && record.mover != side)
                continue;

            return ViewMoveQualityHistoryIndex(i);
        }

        InvalidateRect(hwnd_, nullptr, FALSE);
        return true;
    }

    bool NavigateSelectedMoveQuality(int direction)
    {
        if (selectedMoveQualityKind_ == MoveQualityKind::None || history_.empty())
            return false;

        const int total = static_cast<int>(history_.size());
        int current = IsViewingHistory() && viewedPly_ > 0
            ? ClampInt(viewedPly_ - 1, 0, total - 1)
            : total - 1;

        const int step = direction < 0 ? -1 : 1;
        for (int scanned = 1; scanned <= total; ++scanned)
        {
            int index = (current + step * scanned) % total;
            if (index < 0)
                index += total;

            if (history_[static_cast<size_t>(index)].qualityKind == selectedMoveQualityKind_)
                return ViewMoveQualityHistoryIndex(index);
        }

        return false;
    }

    bool HandleQualityNavClick(float x, float y)
    {
        for (const QualityNavHit& hit : qualityNavHits_)
        {
            if (!PointInRect(x, y, hit.rect))
                continue;

            if (hit.direction != 0)
                return NavigateSelectedMoveQuality(hit.direction);

            if (hit.kind != MoveQualityKind::None)
            {
                selectedMoveQualityKind_ = hit.kind;
                JumpToFirstMoveWithQuality(hit.kind, PieceColor::None);
                InvalidateRect(hwnd_, nullptr, FALSE);
                return true;
            }
        }

        return false;
    }

    bool HandleQualityStatClick(float x, float y)
    {
        for (const QualityStatHit& hit : qualityStatHits_)
        {
            if (!PointInRect(x, y, hit.rect))
                continue;

            return JumpToFirstMoveWithQuality(hit.kind, hit.side);
        }

        return false;
    }

    void UpdateMoveNavButtons()
    {
        if (!firstMoveButton_ || !prevMoveButton_ || !nextMoveButton_ || !lastMoveButton_)
            return;

        if (variationActive_)
        {
            const BOOL canStepForwardInVariation =
                variationPly_ < static_cast<int>(variationMoves_.size()) ||
                !variationBestMoveUci_.empty();
            const BOOL canJumpVariationStart = variationPly_ > 0;
            const BOOL canJumpVariationEnd = variationPly_ < static_cast<int>(variationMoves_.size());

            EnableWindow(firstMoveButton_, canJumpVariationStart);
            // Keep Prev enabled at ply 0 too, because one more Back exits the
            // gray board and returns to normal real-board review.
            EnableWindow(prevMoveButton_, TRUE);
            EnableWindow(nextMoveButton_, canStepForwardInVariation);
            EnableWindow(lastMoveButton_, canJumpVariationEnd);
            return;
        }

        const BOOL hasHistory = !history_.empty();
        const BOOL canPrev = hasHistory && (!IsViewingHistory() || viewedPly_ > 0);
        const BOOL canNext = IsViewingHistory();
        const BOOL canFirst = hasHistory && (!IsViewingHistory() || viewedPly_ > 0);
        const BOOL canLast = IsViewingHistory();

        EnableWindow(firstMoveButton_, canFirst);
        EnableWindow(prevMoveButton_, canPrev);
        EnableWindow(nextMoveButton_, canNext);
        EnableWindow(lastMoveButton_, canLast);
    }

    int AnalysisLineCount() const
    {
        return ReadIntEditNoWrite(linesCountEdit_, 1, 1, 256);
    }

    bool IsShowLinesEnabled() const
    {
        return AnalysisLineCount() > 0;
    }

    bool IsMoveEvaluationEnabled() const
    {
        return evaluateMovesCheck_ && SendMessageW(evaluateMovesCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
    }

    bool IsFullContinuousAnalysisEnabled() const
    {
        return fullContinuousAnalysisCheck_ &&
            SendMessageW(fullContinuousAnalysisCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
    }

    bool IsFixedDepthAnalysisEnabled() const
    {
        return fixedDepthAnalysisCheck_ &&
            SendMessageW(fixedDepthAnalysisCheck_, BM_GETCHECK, 0, 0) == BST_CHECKED;
    }

    EngineSettings ApplyFixedDepthAnalysisSettings(EngineSettings settings) const
    {
        if (IsFixedDepthAnalysisEnabled())
        {
            settings.maximumStrength = true;
            settings.retryLowerDepth = false;
        }
        return settings;
    }

    int FocusedMoveAnalysisIndexFromHistorySize(int historySize) const
    {
        if (historySize <= 0)
            return -1;

        if (IsViewingHistory())
        {
            if (viewedPly_ <= 0)
                return -1;
            return ClampInt(viewedPly_ - 1, 0, historySize - 1);
        }

        return historySize - 1;
    }

    int FocusedMoveAnalysisIndex() const
    {
        return FocusedMoveAnalysisIndexFromHistorySize(static_cast<int>(history_.size()));
    }

    bool WantsMoveReviewAnalysis() const
    {
        return IsMoveEvaluationEnabled();
    }

    bool ShouldUseMoveReviewInsteadOfLivePositionAnalysis() const
    {
        return appMode_ == AppMode::AnalyzePosition && !history_.empty() && WantsMoveReviewAnalysis();
    }

    static int AccuracySummaryLossCp(int lossCp)
    {
        // Mate scores are represented near +/-100000 cp for ordering and move
        // classification. Feeding that artificial scale into average centipawn
        // loss makes a single mate transition collapse the Elo estimate to 400.
        // Keep the original score for classification, but cap only the summary
        // metric to a severe-yet-finite blunder value.
        return ClampInt(lossCp, 0, 600);
    }

    static double MoveAccuracyFromLossCp(int lossCp)
    {
        if (lossCp <= 0)
            return 100.0;

        // Smooth human-readable estimate: small eval losses stay high,
        // major swings fall off quickly.
        const double value = 100.0 * std::exp(-static_cast<double>(lossCp) / 240.0);
        return std::max(0.0, std::min(100.0, value));
    }

    static int EstimateEloFromAverageLoss(double averageLossCp, int moveCount)
    {
        if (moveCount <= 0)
            return 0;

        double elo = 0.0;
        if (averageLossCp <= 10.0)
            elo = 2800.0 + (10.0 - averageLossCp) * 40.0;
        else if (averageLossCp <= 25.0)
            elo = 2400.0 + (25.0 - averageLossCp) * (400.0 / 15.0);
        else if (averageLossCp <= 50.0)
            elo = 2000.0 + (50.0 - averageLossCp) * 16.0;
        else if (averageLossCp <= 80.0)
            elo = 1600.0 + (80.0 - averageLossCp) * (400.0 / 30.0);
        else if (averageLossCp <= 120.0)
            elo = 1200.0 + (120.0 - averageLossCp) * 10.0;
        else if (averageLossCp <= 180.0)
            elo = 800.0 + (180.0 - averageLossCp) * (400.0 / 60.0);
        else
            elo = 400.0 + std::max(0.0, 220.0 - averageLossCp) * 10.0;

        // Very short samples are noisy, so pull them toward the middle.
        const double confidence = std::min(1.0, static_cast<double>(moveCount) / 20.0);
        elo = 1500.0 * (1.0 - confidence) + elo * confidence;

        return ClampInt(static_cast<int>(std::round(elo / 25.0) * 25.0), 100, 3200);
    }

    void ClearGameAccuracySummary()
    {
        gameAccuracyReady_ = false;
        whiteAccuracyPercent_ = 0.0;
        blackAccuracyPercent_ = 0.0;
        whiteEstimatedElo_ = 0;
        blackEstimatedElo_ = 0;
        whiteAverageLossCp_ = 0.0;
        blackAverageLossCp_ = 0.0;
    }

    bool HasAnyAccuracyLossData() const
    {
        for (const MoveRecord& record : history_)
        {
            if (record.hasAccuracyLoss)
                return true;
        }
        return false;
    }

    void RecalculateGameAccuracySummary()
    {
        double whiteAccuracySum = 0.0;
        double blackAccuracySum = 0.0;
        int whiteCount = 0;
        int blackCount = 0;
        long long whiteLossSum = 0;
        long long blackLossSum = 0;

        for (const MoveRecord& record : history_)
        {
            if (!record.hasAccuracyLoss)
                continue;

            const int loss = AccuracySummaryLossCp(record.accuracyLossCp);
            const double moveAccuracy = MoveAccuracyFromLossCp(loss);

            if (record.mover == PieceColor::White)
            {
                whiteAccuracySum += moveAccuracy;
                whiteLossSum += loss;
                ++whiteCount;
            }
            else if (record.mover == PieceColor::Black)
            {
                blackAccuracySum += moveAccuracy;
                blackLossSum += loss;
                ++blackCount;
            }
        }

        if (whiteCount <= 0 && blackCount <= 0)
        {
            ClearGameAccuracySummary();
            return;
        }

        whiteAccuracyPercent_ = whiteCount > 0 ? whiteAccuracySum / static_cast<double>(whiteCount) : 0.0;
        blackAccuracyPercent_ = blackCount > 0 ? blackAccuracySum / static_cast<double>(blackCount) : 0.0;
        whiteAverageLossCp_ = whiteCount > 0 ? static_cast<double>(whiteLossSum) / static_cast<double>(whiteCount) : 0.0;
        blackAverageLossCp_ = blackCount > 0 ? static_cast<double>(blackLossSum) / static_cast<double>(blackCount) : 0.0;
        whiteEstimatedElo_ = EstimateEloFromAverageLoss(whiteAverageLossCp_, whiteCount);
        blackEstimatedElo_ = EstimateEloFromAverageLoss(blackAverageLossCp_, blackCount);
        gameAccuracyReady_ = true;
    }

    void ClearMoveQualityStats()
    {
        std::fill(std::begin(whiteQualityCounts_), std::end(whiteQualityCounts_), 0);
        std::fill(std::begin(blackQualityCounts_), std::end(blackQualityCounts_), 0);
        ClearGameAccuracySummary();
    }

    void RebuildMoveQualityStats()
    {
        ClearMoveQualityStats();
        for (const MoveRecord& record : history_)
        {
            const int index = QualityStatsIndex(record.qualityKind);
            if (index < 0)
                continue;
            if (record.mover == PieceColor::White)
                ++whiteQualityCounts_[index];
            else if (record.mover == PieceColor::Black)
                ++blackQualityCounts_[index];
        }
    }

    void ClearPgnMoveAnalysisProgressUi(const std::wstring& status = std::wstring())
    {
        pgnFirstPassActive_ = false;
        pgnFirstPassDone_ = 0;
        pgnFirstPassTotal_ = 0;
        if (!status.empty())
            engineStatusText_ = status;
    }

    void CancelPgnMoveAnalysis(const std::wstring& status = std::wstring())
    {
        ++pgnMoveAnalysisToken_;
        StopActiveAnalysisSearches();
        pgnMoveAnalysisActive_ = false;
        pgnMoveAnalysisRestartPending_ = false;
        ClearPgnMoveAnalysisProgressUi(status);
    }

    void OnPgnMoveAnalysisWorkerIdle(unsigned int token)
    {
        if (token != 0 && token == pgnMoveAnalysisActiveToken_)
        {
            pgnMoveAnalysisActive_ = false;
            pgnMoveAnalysisActiveToken_ = 0;
            pgnMoveAnalysisActiveFullContinuous_ = false;
            pgnMoveAnalysisActiveFocusedIndex_ = -1;
            pgnMoveAnalysisActiveStartDepth_ = 0;
            pgnMoveAnalysisActiveMaxDepth_ = 0;
        }

        if (pgnMoveAnalysisRestartPending_)
        {
            std::ostringstream debug;
            debug << "!! PGN move analysis pending restart now starting after previous worker went idle: "
                << (pgnMoveAnalysisPendingFullContinuous_ ? "full" : "focused")
                << " focusedIndex=" << pgnMoveAnalysisPendingFocusedIndex_
                << " startDepth=" << pgnMoveAnalysisPendingStartDepth_
                << " maxDepth=" << pgnMoveAnalysisPendingMaxDepth_;
            AddDebugLogLine(debug.str());
            pgnMoveAnalysisRestartPending_ = false;
            analysisEngine_.ClearStopSearchRequest();
            AnalyzeAllUnanalyzedMoves();
        }

        TryApplyPendingAnalysisRestart();
    }

    void AnalyzeAllUnanalyzedMoves()
    {
        if (!IsMoveEvaluationEnabled() || !AnalysisEngineReady() || history_.empty())
            return;

        if (analysisRestartPending_)
            return;
        if (analysisJobCount_.load(std::memory_order_relaxed) > 0 && !pgnMoveAnalysisActive_)
        {
            RequestAnalysisRestartDeferred(L"move-review analysis requested while previous analysis is stopping", false);
            return;
        }

        const std::vector<MoveRecord> snapshot = history_;
        StockfishEngine* analysisEngine = AnalysisEngine();
        EngineSettings baseSettings = ReadAnalysisEngineSettings();
        const bool fixedDepth = IsFixedDepthAnalysisEnabled();
        const int moveMultiPv = AnalysisLineCount();

        const int baseStartDepth = fixedDepth ? PositiveSearchDepth(baseSettings.depth) : ClampInt(baseSettings.depth, 10, 60);
        const int maxDepth = fixedDepth ? baseStartDepth : 60;
        constexpr int kProgressiveDepthStep = 2;
        const bool fullContinuous = IsFullContinuousAnalysisEnabled();
        const int focusedIndex = FocusedMoveAnalysisIndexFromHistorySize(static_cast<int>(snapshot.size()));
        baseSettings.depth = baseStartDepth;

        if (!fullContinuous && focusedIndex < 0)
        {
            engineStatusText_ = L"Focused move analysis needs a move to focus.";
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        // Keep exactly one PGN/move-review worker alive. Re-entering this function
        // from navigation, checkbox changes, depth edits, or stale UI refreshes used
        // to spawn another worker on the same Stockfish instance. That produced the
        // duplicated UCI output and stale full-game workers continuing after the UI
        // was switched into focused mode.
        if (pgnMoveAnalysisActive_)
        {
            const bool sameActiveRequest =
                pgnMoveAnalysisActiveFullContinuous_ == fullContinuous &&
                pgnMoveAnalysisActiveFocusedIndex_ == focusedIndex &&
                pgnMoveAnalysisActiveStartDepth_ == baseStartDepth &&
                pgnMoveAnalysisActiveMaxDepth_ == maxDepth;
            const bool activeTokenStillCurrent =
                pgnMoveAnalysisActiveToken_ != 0 &&
                pgnMoveAnalysisActiveToken_ == pgnMoveAnalysisToken_.load(std::memory_order_relaxed);

            if (sameActiveRequest && activeTokenStillCurrent)
            {
                std::ostringstream debug;
                debug << "!! PGN move analysis duplicate start suppressed: "
                    << (fullContinuous ? "full" : "focused")
                    << " activeToken=" << pgnMoveAnalysisActiveToken_
                    << " focusedIndex=" << focusedIndex
                    << " startDepth=" << baseStartDepth
                    << " maxDepth=" << maxDepth;
                AddDebugLogLine(debug.str());

                if (pgnFirstPassTotal_ <= 0)
                {
                    pgnFirstPassActive_ = true;
                    pgnFirstPassDone_ = 0;
                    pgnFirstPassTotal_ = fullContinuous ? static_cast<int>(snapshot.size()) : 1;
                }
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }

            const bool samePendingRequest =
                pgnMoveAnalysisRestartPending_ &&
                pgnMoveAnalysisPendingFullContinuous_ == fullContinuous &&
                pgnMoveAnalysisPendingFocusedIndex_ == focusedIndex &&
                pgnMoveAnalysisPendingStartDepth_ == baseStartDepth &&
                pgnMoveAnalysisPendingMaxDepth_ == maxDepth;

            if (samePendingRequest)
            {
                std::ostringstream debug;
                debug << "!! PGN move analysis duplicate pending restart suppressed: "
                    << (fullContinuous ? "full" : "focused")
                    << " focusedIndex=" << focusedIndex
                    << " startDepth=" << baseStartDepth
                    << " maxDepth=" << maxDepth;
                AddDebugLogLine(debug.str());

                pgnFirstPassActive_ = true;
                pgnFirstPassDone_ = 0;
                pgnFirstPassTotal_ = fullContinuous ? static_cast<int>(snapshot.size()) : 1;
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }

            pgnMoveAnalysisRestartPending_ = true;
            pgnMoveAnalysisPendingFullContinuous_ = fullContinuous;
            pgnMoveAnalysisPendingFocusedIndex_ = focusedIndex;
            pgnMoveAnalysisPendingStartDepth_ = baseStartDepth;
            pgnMoveAnalysisPendingMaxDepth_ = maxDepth;

            // Only invalidate the active token if it is still current.  If a view
            // change already cancelled this focused worker, repeated back/forward
            // navigation should merely replace the single pending target instead of
            // bumping tokens again and creating the illusion of multiple queued runs.
            if (activeTokenStillCurrent)
            {
                ++pgnMoveAnalysisToken_;
                ++positionAnalysisToken_;
                ++moveAnalysisToken_;
                ++variationAnalysisToken_;
            }
            StopActiveAnalysisSearches();

            std::ostringstream debug;
            debug << "!! PGN move analysis restart queued: active="
                << (pgnMoveAnalysisActiveFullContinuous_ ? "full" : "focused")
                << " requested=" << (fullContinuous ? "full" : "focused")
                << " activeToken=" << pgnMoveAnalysisActiveToken_
                << " activeTokenCurrent=" << (activeTokenStillCurrent ? "yes" : "no")
                << " focusedIndex=" << focusedIndex;
            AddDebugLogLine(debug.str());

            engineStatusText_ = fullContinuous
                ? L"Full game analysis waiting for previous move-review worker to stop..."
                : L"Focused move analysis waiting for previous move-review worker to stop...";
            pgnFirstPassActive_ = true;
            pgnFirstPassDone_ = 0;
            pgnFirstPassTotal_ = fullContinuous ? static_cast<int>(snapshot.size()) : 1;
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        // Move-review analysis must be the only active analysis lane. Cancel stale
        // live, single-move, and variation workers before starting either focused
        // or full-game PGN analysis.
        ++positionAnalysisToken_;
        ++moveAnalysisToken_;
        ++variationAnalysisToken_;

        analysisEngine_.ClearStopSearchRequest();
        pgnMoveAnalysisRestartPending_ = false;
        pgnMoveAnalysisPendingFullContinuous_ = false;
        pgnMoveAnalysisPendingFocusedIndex_ = -1;
        pgnMoveAnalysisPendingStartDepth_ = 0;
        pgnMoveAnalysisPendingMaxDepth_ = 0;
        const unsigned int token = ++pgnMoveAnalysisToken_;
        pgnMoveAnalysisActive_ = true;
        pgnMoveAnalysisActiveToken_ = token;
        pgnMoveAnalysisActiveFullContinuous_ = fullContinuous;
        pgnMoveAnalysisActiveFocusedIndex_ = focusedIndex;
        pgnMoveAnalysisActiveStartDepth_ = baseStartDepth;
        pgnMoveAnalysisActiveMaxDepth_ = maxDepth;

        {
            std::ostringstream debug;
            debug << "!! PGN move analysis start: "
                << (fullContinuous ? "full" : "focused")
                << " viewedPly=" << viewedPly_
                << " focusedIndex=" << focusedIndex
                << " historySize=" << snapshot.size()
                << " startDepth=" << baseStartDepth
                << " maxDepth=" << maxDepth
                << " token=" << token;
            AddDebugLogLine(debug.str());
        }

        struct MoveDepthWorkItem
        {
            int historyIndex = -1;
            int startDepth = 0;
        };

        auto nextDepthForRecord = [&](const MoveRecord& record) -> int {
            if (record.beforeFen.empty() || record.afterFen.empty() || record.uci.empty())
                return maxDepth + 1;
            if (record.analysisTerminal)
                return maxDepth + 1;

            if (fixedDepth)
            {
                const bool alreadyHasFixedResult =
                    record.hasQualityMarker &&
                    record.evalDepth >= baseStartDepth &&
                    record.topLinesDepth >= baseStartDepth;
                return alreadyHasFixedResult ? maxDepth + 1 : baseStartDepth;
            }

            int nextDepth = record.nextAnalysisDepth;
            if (nextDepth <= 0)
            {
                if (record.evalDepth > 0 || record.topLinesDepth > 0 || record.hasQualityMarker)
                    nextDepth = std::max(record.evalDepth, record.topLinesDepth) + kProgressiveDepthStep;
                else
                    nextDepth = baseStartDepth;
            }

            if (record.analysisTargetDepth > 0 && record.analysisDepthComplete && nextDepth <= record.analysisTargetDepth)
                nextDepth = record.analysisTargetDepth + kProgressiveDepthStep;

            return ClampInt(nextDepth, baseStartDepth, maxDepth + 1);
            };

        std::vector<MoveDepthWorkItem> workItems;
        workItems.reserve(snapshot.size());
        int minQueuedDepth = maxDepth + 1;
        long long totalSearches = 0;
        for (int i = 0; i < static_cast<int>(snapshot.size()); ++i)
        {
            if (!fullContinuous && i != focusedIndex)
                continue;

            const MoveRecord& record = snapshot[static_cast<size_t>(i)];
            const int startDepth = nextDepthForRecord(record);
            if (startDepth > maxDepth)
                continue;

            workItems.push_back(MoveDepthWorkItem{ i, startDepth });
            minQueuedDepth = std::min(minQueuedDepth, startDepth);
            if (fixedDepth)
            {
                totalSearches += 1;
            }
            else
            {
                long long searchesForMove = 1; // first queued depth for this move
                for (int depth = baseStartDepth + kProgressiveDepthStep; depth <= maxDepth; depth += kProgressiveDepthStep)
                {
                    if (depth > startDepth)
                        ++searchesForMove;
                }
                totalSearches += searchesForMove;
            }
        }

        if (!fullContinuous && workItems.size() > 1)
        {
            std::ostringstream debug;
            debug << "!! focused PGN analysis corrected oversized work queue: "
                << workItems.size() << " items -> 1 focused item";
            AddDebugLogLine(debug.str());
            MoveDepthWorkItem keep{};
            bool foundFocused = false;
            for (const MoveDepthWorkItem& item : workItems)
            {
                if (item.historyIndex == focusedIndex)
                {
                    keep = item;
                    foundFocused = true;
                    break;
                }
            }
            workItems.clear();
            if (foundFocused)
                workItems.push_back(keep);
            minQueuedDepth = foundFocused ? keep.startDepth : maxDepth + 1;
            if (!fixedDepth && foundFocused)
            {
                totalSearches = 1;
                for (int depth = baseStartDepth + kProgressiveDepthStep; depth <= maxDepth; depth += kProgressiveDepthStep)
                {
                    if (depth > keep.startDepth)
                        ++totalSearches;
                }
            }
            else
            {
                totalSearches = foundFocused ? 1 : 0;
            }
        }

        const int validMoves = static_cast<int>(workItems.size());
        if (validMoves <= 0)
        {
            pgnMoveAnalysisActive_ = false;
            pgnMoveAnalysisActiveToken_ = 0;
            pgnMoveAnalysisActiveFullContinuous_ = false;
            pgnMoveAnalysisActiveFocusedIndex_ = -1;
            pgnMoveAnalysisActiveStartDepth_ = 0;
            pgnMoveAnalysisActiveMaxDepth_ = 0;
            engineStatusText_ = fullContinuous
                ? L"All valid moves already have saved analysis progress at the current target depth."
                : L"Focused move already has saved analysis progress at the current target depth.";
            pgnFirstPassActive_ = !fullContinuous;
            pgnFirstPassDone_ = fullContinuous ? 0 : 1;
            pgnFirstPassTotal_ = fullContinuous ? 0 : 1;
            RebuildMoveQualityStats();
            if (!fullContinuous && IsViewingHistory() && focusedIndex >= 0 && focusedIndex < static_cast<int>(history_.size()) && viewedPly_ == focusedIndex + 1)
                ApplySavedMoveAnalysisToVisibleUi(history_[static_cast<size_t>(focusedIndex)], "focused already saved");
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        ClearGameAccuracySummary();
        pgnFirstPassActive_ = true;
        pgnFirstPassDone_ = 0;
        pgnFirstPassTotal_ = validMoves;

        engineStatusText_ = fixedDepth
            ? L"Fixed Depth move analysis: depth "
            : (fullContinuous
                ? L"Full game analysis resume: next depth "
                : L"Focused move analysis resume: next depth ");
        engineStatusText_ += std::to_wstring(minQueuedDepth);
        engineStatusText_ += L" queued for ";
        engineStatusText_ += std::to_wstring(validMoves);
        engineStatusText_ += validMoves == 1 ? L" move." : L" moves.";
        InvalidateRect(hwnd_, nullptr, FALSE);

        std::thread([this, token, snapshot, analysisEngine, baseSettings, fixedDepth, baseStartDepth, maxDepth, kProgressiveDepthStep, moveMultiPv, fullContinuous, focusedIndex, validMoves, totalSearches, workItems]() {
            AnalysisJobGuard analysisJob(analysisJobCount_);
            struct PgnIdlePost
            {
                HWND hwnd = nullptr;
                unsigned int token = 0;
                ~PgnIdlePost()
                {
                    if (hwnd)
                        PostMessageW(hwnd, WM_PGN_ANALYSIS_IDLE, static_cast<WPARAM>(token), 0);
                }
            } pgnIdlePost{ hwnd_, token };

            auto cancelled = [&]() -> bool {
                return closing_.load() || token != pgnMoveAnalysisToken_.load();
                };

            std::unordered_map<std::string, int> requiredMultiPvByFen;
            for (const MoveDepthWorkItem& item : workItems)
            {
                if (item.historyIndex < 0 || item.historyIndex >= static_cast<int>(snapshot.size()))
                    continue;

                const MoveRecord& record = snapshot[static_cast<size_t>(item.historyIndex)];
                if (!record.beforeFen.empty())
                    requiredMultiPvByFen[record.beforeFen] = std::max(requiredMultiPvByFen[record.beforeFen], moveMultiPv);
            }

            std::unordered_map<std::string, StockfishAnalysisResult> analysisCache;
            int cacheHits = 0;
            int cacheMisses = 0;
            long long completedSearches = 0;
            std::vector<bool> stopFurtherDepthForMove(snapshot.size(), false);

            auto cacheKeyFor = [](const std::string& fen, int depth, int multiPv) -> std::string {
                return std::to_string(depth) + "|" + std::to_string(multiPv) + "|" + fen;
                };

            auto requiredMultiPvForFen = [&](const std::string& fen, int requestedMultiPv) -> int {
                auto it = requiredMultiPvByFen.find(fen);
                if (it == requiredMultiPvByFen.end())
                    return requestedMultiPv;
                return std::max(requestedMultiPv, it->second);
                };

            auto analyzeCached = [&](const std::string& fen, const EngineSettings& settings, int requestedMultiPv) -> StockfishAnalysisResult {
                const int actualMultiPv = requiredMultiPvForFen(fen, requestedMultiPv);
                const std::string exactKey = cacheKeyFor(fen, settings.depth, actualMultiPv);
                auto exact = analysisCache.find(exactKey);
                if (exact != analysisCache.end())
                {
                    ++cacheHits;
                    return exact->second;
                }

                for (const auto& cached : analysisCache)
                {
                    const StockfishAnalysisResult& result = cached.second;
                    if (result.requestedDepth == settings.depth &&
                        static_cast<int>(result.lines.size()) >= actualMultiPv &&
                        cached.first.size() > fen.size() &&
                        cached.first.compare(cached.first.size() - fen.size(), fen.size(), fen) == 0)
                    {
                        ++cacheHits;
                        return result;
                    }
                }

                ++cacheMisses;
                StockfishAnalysisResult result = AnalyzePositionWithPolicy(analysisEngine, fen, settings, actualMultiPv, fixedDepth);
                analysisCache[exactKey] = result;
                return result;
                };

            auto postMoveAnalysis = [&](int historyIndex, const MoveRecord& record, int depth, bool firstPass, int firstPassDone, int firstPassTotal, bool fullAnalysisComplete) -> bool {
                if (cancelled())
                    return false;
                if (record.beforeFen.empty() || record.afterFen.empty() || record.uci.empty())
                    return true;

                EngineSettings settings = baseSettings;
                settings.depth = depth;

                StockfishAnalysisResult before = analyzeCached(record.beforeFen, settings, moveMultiPv);
                const bool interruptedAfterMainSearch = cancelled() || before.abandoned;
                bool usablePartialProgress = interruptedAfterMainSearch &&
                    before.reachedDepth > 0 &&
                    !before.engineError &&
                    !before.timedOut;
                if (interruptedAfterMainSearch && !usablePartialProgress)
                    return false;

                const int savedDepthForThisReply = usablePartialProgress
                    ? ClampInt(before.reachedDepth, baseStartDepth, maxDepth)
                    : depth;

                StockfishAnalysisResult singlePassPlayed = BuildSinglePassPlayedMoveResult(before, record.uci);
                StockfishAnalysisResult after{};
                bool afterUsableForQuality = false;
                bool ranAfterForQuality = false;
                if (!usablePartialProgress && !cancelled())
                {
                    after = analyzeCached(record.afterFen, settings, 1);
                    ranAfterForQuality = true;
                    afterUsableForQuality = after.ok && !after.engineError && !after.timedOut;
                }

                AnalysisReply* reply = new AnalysisReply{};
                reply->token = token;
                reply->isMoveAnalysis = true;
                reply->batchMoveAnalysis = true;
                reply->pgnPartialProgress = usablePartialProgress;
                reply->analyzedBeforeFen = record.beforeFen;
                reply->analyzedUci = record.uci;
                reply->ok = (before.ok || usablePartialProgress) &&
                    !before.engineError && !before.timedOut &&
                    (usablePartialProgress || afterUsableForQuality);
                reply->engineError = before.engineError || (!usablePartialProgress && after.engineError);
                reply->engineRecovered = before.recoveredAfterError || after.recoveredAfterError;
                reply->timedOut = before.timedOut || (!usablePartialProgress && after.timedOut);
                reply->abandoned = before.abandoned || after.abandoned;
                reply->retryAttempts = std::max(before.retryAttempts, after.retryAttempts);
                if (before.engineError || before.timedOut)
                    reply->engineErrorText = Utf8ToWide(before.errorLine);
                else if (!usablePartialProgress && (after.engineError || after.timedOut))
                    reply->engineErrorText = Utf8ToWide(after.errorLine);

                const bool terminalPosition = IsTerminalNoBestMoveResult(before);
                if (terminalPosition && historyIndex >= 0 && historyIndex < static_cast<int>(stopFurtherDepthForMove.size()))
                {
                    stopFurtherDepthForMove[static_cast<size_t>(historyIndex)] = true;
                    if (!fixedDepth && depth < maxDepth)
                    {
                        long long skippedSearches = 0;
                        for (int skippedDepth = baseStartDepth + kProgressiveDepthStep; skippedDepth <= maxDepth; skippedDepth += kProgressiveDepthStep)
                        {
                            if (skippedDepth > depth)
                                ++skippedSearches;
                        }
                        completedSearches += skippedSearches;
                    }

                    std::ostringstream terminalDebug;
                    terminalDebug << "!! PGN analysis terminal/no-bestmove: historyIndex=" << historyIndex
                        << " move=" << record.uci
                        << " depth=" << depth
                        << " beforeTerminal=" << (IsTerminalNoBestMoveResult(before) ? "yes" : "no");
                    AddDebugLogLine(terminalDebug.str());
                }

                reply->whiteScoreCp = afterUsableForQuality ? after.whiteScoreCp : singlePassPlayed.whiteScoreCp;
                reply->hasMate = afterUsableForQuality ? after.hasMate : singlePassPlayed.hasMate;
                reply->whiteMate = afterUsableForQuality ? after.whiteMate : singlePassPlayed.whiteMate;
                reply->reachedDepth = std::max(before.reachedDepth, after.reachedDepth);
                reply->requestedDepth = savedDepthForThisReply;
                if (fixedDepth || terminalPosition)
                    reply->pgnMoveNextDepth = maxDepth + 1;
                else if (usablePartialProgress)
                    reply->pgnMoveNextDepth = ClampInt(savedDepthForThisReply + 1, baseStartDepth, maxDepth + 1);
                else
                    reply->pgnMoveNextDepth = depth + kProgressiveDepthStep;
                reply->progressiveEndDepth = maxDepth;
                reply->progressiveComplete = !usablePartialProgress && (terminalPosition || depth >= maxDepth);
                reply->terminalPosition = terminalPosition || IsTerminalNoBestMoveResult(after);
                reply->pgnFullAnalysisComplete = completedSearches >= totalSearches;
                reply->elapsedMs = before.elapsedMs + after.elapsedMs;
                reply->evalText = afterUsableForQuality ? FormatEvalText(after) : FormatEvalText(singlePassPlayed);
                reply->moveTo = record.to.valid() ? record.to : UciToSquare(record.uci, 2);
                reply->historyIndex = historyIndex;
                reply->bestMoveUci = before.bestMove;
                if (!before.bestMove.empty())
                {
                    reply->arrowFrom = UciToSquare(before.bestMove, 0);
                    reply->arrowTo = UciToSquare(before.bestMove, 2);
                }
                FillTopLineReplyFields(reply, before, moveMultiPv);
                reply->pgnFirstPass = firstPass;
                reply->pgnFirstPassDone = firstPassDone;
                reply->pgnFirstPassTotal = firstPassTotal;
                reply->pgnFullAnalysisComplete = reply->pgnFullAnalysisComplete || fullAnalysisComplete;
                reply->focusedMoveOnly = !fullContinuous;

                if (reply->engineError || reply->timedOut)
                {
                    reply->qualityKind = MoveQualityKind::AnalysisUnavailable;
                    reply->engineTopMove = false;
                    reply->qualityText = reply->timedOut ? (L"Engine timed out: " + reply->engineErrorText) : (L"Stockfish error: " + reply->engineErrorText);
                }
                else
                {
                    std::string fenTwoMovesAgo;
                    std::string previousUci;
                    if (historyIndex > 0 && historyIndex < static_cast<int>(snapshot.size()))
                    {
                        const MoveRecord& previousRecord = snapshot[static_cast<size_t>(historyIndex - 1)];
                        fenTwoMovesAgo = previousRecord.beforeFen;
                        previousUci = previousRecord.uci;
                    }

                    MoveQualityResult quality = afterUsableForQuality
                        ? EvaluateMoveQuality(before, after, record.mover, record.uci, record.beforeFen, fenTwoMovesAgo, previousUci)
                        : EvaluateMoveQualityFromSinglePositionAnalysis(before, record.mover, record.uci, record.beforeFen, fenTwoMovesAgo, previousUci);
                    std::wstring captureTrapNote;
                    std::wstring brilliantWhyText;
                    const bool brilliantCandidate = IsPotentialBrilliantCandidateFromBoardOnly(record.beforeFen, record.afterFen, record.uci, record.mover);
                    bool brilliantVerificationFinished = false;
                    if (afterUsableForQuality && brilliantCandidate && !cancelled())
                    {
                        TryClassifyHangingAllCaptureTrapBrilliant(analysisEngine, before, after, record.beforeFen, record.afterFen, record.mover, record.uci, settings, fixedDepth, quality, &captureTrapNote, &brilliantWhyText);
                        brilliantVerificationFinished = true;
                    }

                    // If the user navigates away after the main one-pass move search
                    // has completed but while optional Brilliant verification is still
                    // running/stopping, do not throw away the normal result.  Store it
                    // as a checkpoint on the move record so coming back to the move can
                    // immediately redraw the quality badge, eval, saved lines, and arrow.
                    if (cancelled() && before.reachedDepth > 0 && !before.engineError && !before.timedOut)
                    {
                        usablePartialProgress = true;
                        reply->pgnPartialProgress = true;
                        reply->pgnFullAnalysisComplete = false;
                        reply->progressiveComplete = false;
                        reply->abandoned = true;
                        if (!fixedDepth && !terminalPosition)
                        {
                            if (brilliantCandidate && !brilliantVerificationFinished)
                                reply->pgnMoveNextDepth = savedDepthForThisReply;
                            else
                                reply->pgnMoveNextDepth = std::max(reply->pgnMoveNextDepth, savedDepthForThisReply + kProgressiveDepthStep);
                        }
                    }

                    reply->qualityKind = quality.kind;
                    reply->brilliantWhyText = brilliantWhyText;
                    reply->engineTopMove = quality.engineTopMove;
                    reply->qualityLossCp = quality.lossCp;
                    reply->qualityText = FormatMoveQualityText(quality);
                    reply->qualityText += ranAfterForQuality ? L" | before/after eval" : L" | reused single search";
                    if (usablePartialProgress)
                        reply->qualityText += L" | interrupted checkpoint";
                    if (!captureTrapNote.empty())
                        reply->qualityText += captureTrapNote;
                    reply->qualityText += L" | depth ";
                    reply->qualityText += std::to_wstring(savedDepthForThisReply);
                }

                if (cancelled() && !usablePartialProgress)
                {
                    delete reply;
                    return false;
                }

                if (usablePartialProgress)
                {
                    std::ostringstream partialDebug;
                    partialDebug << "!! PGN partial progress checkpoint: historyIndex=" << historyIndex
                        << " move=" << record.uci
                        << " reachedDepth=" << savedDepthForThisReply
                        << "/" << depth
                        << " next=" << reply->pgnMoveNextDepth;
                    AddDebugLogLine(partialDebug.str());
                }

                PostMessageW(hwnd_, WM_ANALYSIS_DONE, 0, reinterpret_cast<LPARAM>(reply));
                return true;
                };

            int firstPassDone = 0;
            for (const MoveDepthWorkItem& item : workItems)
            {
                if (cancelled())
                    return;
                if (item.historyIndex < 0 || item.historyIndex >= static_cast<int>(snapshot.size()))
                    continue;

                const MoveRecord& record = snapshot[static_cast<size_t>(item.historyIndex)];
                ++firstPassDone;
                ++completedSearches;
                const bool completeHere = completedSearches >= totalSearches;
                if (!postMoveAnalysis(item.historyIndex, record, item.startDepth, true, firstPassDone, validMoves, completeHere))
                    return;
            }

            if (!fixedDepth)
            {
                for (int depth = baseStartDepth + kProgressiveDepthStep; depth <= maxDepth; depth += kProgressiveDepthStep)
                {
                    if (cancelled())
                        return;

                    for (const MoveDepthWorkItem& item : workItems)
                    {
                        if (depth <= item.startDepth)
                            continue;
                        if (item.historyIndex < 0 || item.historyIndex >= static_cast<int>(snapshot.size()))
                            continue;
                        if (item.historyIndex < static_cast<int>(stopFurtherDepthForMove.size()) &&
                            stopFurtherDepthForMove[static_cast<size_t>(item.historyIndex)])
                            continue;

                        const MoveRecord& record = snapshot[static_cast<size_t>(item.historyIndex)];
                        ++completedSearches;
                        const bool completeHere = completedSearches >= totalSearches;
                        if (!postMoveAnalysis(item.historyIndex, record, depth, false, 0, validMoves, completeHere))
                            return;
                    }
                }
            }

            std::ostringstream cacheStatus;
            cacheStatus << "!! PGN analysis cache: hits=" << cacheHits
                << " misses=" << cacheMisses
                << " unique=" << analysisCache.size()
                << " progressiveWork=" << completedSearches << "/" << totalSearches;
            AddDebugLogLine(cacheStatus.str());
            }).detach();
    }

    int AnalysisMultiPvCount() const
    {
        return (appMode_ == AppMode::AnalyzePosition || (appMode_ == AppMode::RemotePlay && RemoteShouldEvaluate()))
            ? AnalysisLineCount()
            : 1;
    }

    void RestartPositionAnalysisForCurrentMode()
    {
        if (variationActive_)
        {
            StartVariationAnalysis(BuildFen());
            return;
        }

        analysisLineTexts_.clear();
        analysisLinePvs_.clear();
        analysisArrowFrom_ = {};
        analysisArrowTo_ = {};
        analysisWhiteArrowFrom_ = {};
        analysisWhiteArrowTo_ = {};
        analysisBlackArrowFrom_ = {};
        analysisBlackArrowTo_ = {};

        if (ShouldUseMoveReviewInsteadOfLivePositionAnalysis())
        {
            ++positionAnalysisToken_;
            AnalyzeAllUnanalyzedMoves();
            return;
        }

        StartPositionAnalysis(BuildFen());
    }

    void OnAppModeChanged(AppMode mode)
    {
        if (appMode_ == mode)
            return;

        if (variationActive_)
        {
            ++variationAnalysisToken_;
            ++positionAnalysisToken_;
            ++moveAnalysisToken_;
            ++pgnMoveAnalysisToken_;
            pgnFirstPassActive_ = false;
            pgnFirstPassDone_ = 0;
            pgnFirstPassTotal_ = 0;
            RestoreVariationReturnState();
            variationActive_ = false;
            variationMoves_.clear();
            variationPly_ = 0;
            ClearVariationUiOnly();
            ClearLiveMoveBadge();
        }

        appMode_ = mode;
        if (history_.empty())
            RefreshPgnPlayerNamesForNewGame();

        if (appMode_ == AppMode::RemotePlay)
        {
            remoteExtensionConnected_ = false;
            remoteLastPollTick_ = 0;
            ClearRemoteMoveInFlight();
        }
        else
        {
            remoteExtensionConnected_ = false;
            remoteLastPollTick_ = 0;
            ClearRemoteMoveInFlight();
        }
        ++engineSearchToken_;
        ++pgnMoveAnalysisToken_;
        pgnFirstPassActive_ = false;
        pgnFirstPassDone_ = 0;
        pgnFirstPassTotal_ = 0;
        engineThinking_ = false;
        boardEditDragging_ = false;
        boardEditDragFrom_ = {};
        boardEditDragPiece_ = Piece{};
        boardEditDragX_ = 0.0f;
        boardEditDragY_ = 0.0f;
        ClearBoardEditCopyMode(false);
        playableDragging_ = false;
        playableDragMoved_ = false;
        playableDragFrom_ = {};
        playableDragPiece_ = Piece{};
        ClearPendingPremove();
        ReleaseCapture();

        SendMessageW(modePlayStockfishRadio_, BM_SETCHECK, appMode_ == AppMode::PlayStockfish ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(modeAnalyzePositionRadio_, BM_SETCHECK, appMode_ == AppMode::AnalyzePosition ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(modeEngineVsEngineRadio_, BM_SETCHECK, appMode_ == AppMode::EngineVsEngine ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(modeRemotePlayRadio_, BM_SETCHECK, appMode_ == AppMode::RemotePlay ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(modeNoOperationRadio_, BM_SETCHECK, appMode_ == AppMode::NoOperation ? BST_CHECKED : BST_UNCHECKED, 0);
        UpdateControlEnabledState();

        if (appMode_ == AppMode::AnalyzePosition)
        {
            engineStatusText_ = UseSecondaryForAnalysis()
                ? L"Evaluation mode: secondary engine is used for analysis."
                : L"Evaluation mode: primary engine is used for analysis.";
            ClearSelection();
        }
        else if (appMode_ == AppMode::EngineVsEngine)
        {
            engineStatusText_ = L"Engine 1v1 mode. " + EngineSideAssignmentText();
            ClearSelection();
        }
        else if (appMode_ == AppMode::RemotePlay)
        {
            engineStatusText_ = L"Remote Play mode: waiting for extension on localhost:3000.";
            ClearSelection();
        }
        else if (appMode_ == AppMode::NoOperation)
        {
            ++positionAnalysisToken_;
            ++moveAnalysisToken_;
            analysisThinking_ = false;
            analysisLineTexts_.clear();
            analysisLinePvs_.clear();
            analysisArrowFrom_ = {};
            analysisArrowTo_ = {};
            analysisWhiteArrowFrom_ = {};
            analysisWhiteArrowTo_ = {};
            analysisBlackArrowFrom_ = {};
            analysisBlackArrowTo_ = {};
            engineStatusText_ = L"Board edit mode: right-click to place/delete pieces, or drag pieces to swap squares.";
            ClearSelection();
        }
        else
        {
            engineStatusText_ = L"Play Stockfish mode: primary engine is the opponent.";
        }

        if (appMode_ != AppMode::NoOperation)
            RestartPositionAnalysisForCurrentMode();
        MaybeStartEngineMove();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void OnPlayerColorChanged(PieceColor color)
    {
        if (color == PieceColor::None || color == playerColor_)
            return;

        playerColor_ = color;
        engineColor_ = Opponent(playerColor_);
        if (history_.empty())
            RefreshPgnPlayerNamesForNewGame();

        SendMessageW(playWhiteRadio_, BM_SETCHECK, playerColor_ == PieceColor::White ? BST_CHECKED : BST_UNCHECKED, 0);
        SendMessageW(playBlackRadio_, BM_SETCHECK, playerColor_ == PieceColor::Black ? BST_CHECKED : BST_UNCHECKED, 0);

        if (appMode_ == AppMode::PlayStockfish)
        {
            ResetBoard();
            StartPositionAnalysis(BuildFen());
            MaybeStartEngineMove();
        }
        else
        {
            if (appMode_ == AppMode::RemotePlay)
                ClearRemoteTerminalStateForNewPosition("player color/orientation changed");
            engineStatusText_ = L"Board orientation changed.";
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            MaybeStartEngineMove();
        }
    }

    std::string DynamicPgnPlayerName(PieceColor side) const
    {
        if (appMode_ == AppMode::EngineVsEngine)
        {
            return WideToUtf8(SelectedEngineDisplayName(EngineSlotForSide(side)));
        }

        if (appMode_ == AppMode::PlayStockfish)
        {
            if (side == playerColor_)
                return "Human";
            return WideToUtf8(SelectedEngineDisplayName(1));
        }

        if (appMode_ == AppMode::RemotePlay)
        {
            if (side == playerColor_)
            {
                if (IsRemotePlayAsEngineEnabled())
                    return WideToUtf8(SelectedEngineDisplayName(1));
                return "Human";
            }
            return "Remote Opponent";
        }

        if (appMode_ == AppMode::AnalyzePosition || appMode_ == AppMode::NoOperation)
            return side == PieceColor::White ? "White" : "Black";

        return side == PieceColor::White ? "White" : "Black";
    }

    void RefreshPgnPlayerNamesForNewGame()
    {
        pgnWhiteName_ = DynamicPgnPlayerName(PieceColor::White);
        pgnBlackName_ = DynamicPgnPlayerName(PieceColor::Black);
    }

    std::string PgnHeaderName(PieceColor side) const
    {
        if (side == PieceColor::White && !pgnWhiteName_.empty())
            return pgnWhiteName_;
        if (side == PieceColor::Black && !pgnBlackName_.empty())
            return pgnBlackName_;
        return DynamicPgnPlayerName(side);
    }

    static std::string PgnEscapeTagValue(const std::string& value)
    {
        std::string out;
        out.reserve(value.size());
        for (char ch : value)
        {
            if (ch == '\\' || ch == '"')
                out.push_back('\\');
            out.push_back(ch);
        }
        return out;
    }

    static bool PgnTagNameEquals(const std::string& a, const std::string& b)
    {
        return _stricmp(a.c_str(), b.c_str()) == 0;
    }

    static std::string PgnTagValue(const std::string& pgn, const std::string& tagName)
    {
        size_t pos = 0;
        while ((pos = pgn.find('[', pos)) != std::string::npos)
        {
            ++pos;
            while (pos < pgn.size() && std::isspace(static_cast<unsigned char>(pgn[pos])))
                ++pos;

            size_t nameStart = pos;
            while (pos < pgn.size() && !std::isspace(static_cast<unsigned char>(pgn[pos])) && pgn[pos] != ']' && pgn[pos] != '"')
                ++pos;
            const std::string name = pgn.substr(nameStart, pos - nameStart);
            while (pos < pgn.size() && std::isspace(static_cast<unsigned char>(pgn[pos])))
                ++pos;
            if (pos >= pgn.size() || pgn[pos] != '"')
                continue;
            ++pos;

            std::string value;
            bool escaped = false;
            for (; pos < pgn.size(); ++pos)
            {
                const char ch = pgn[pos];
                if (escaped)
                {
                    value.push_back(ch);
                    escaped = false;
                    continue;
                }
                if (ch == '\\')
                {
                    escaped = true;
                    continue;
                }
                if (ch == '"')
                    break;
                value.push_back(ch);
            }

            if (PgnTagNameEquals(name, tagName))
                return value;
        }
        return {};
    }

    static std::string BuildFenFromBoardFields(const Board& board, const std::string& side, const std::string& castling, const std::string& ep, int halfmove, int fullmove)
    {
        std::ostringstream fen;
        for (int row = 0; row < 8; ++row)
        {
            int empty = 0;
            for (int col = 0; col < 8; ++col)
            {
                const Piece& piece = board[row][col];
                if (piece.type == PieceType::None)
                {
                    ++empty;
                    continue;
                }

                if (empty > 0)
                {
                    fen << empty;
                    empty = 0;
                }

                char ch = PieceFenChar(piece.type);
                if (piece.color == PieceColor::White)
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                fen << ch;
            }
            if (empty > 0)
                fen << empty;
            if (row != 7)
                fen << '/';
        }

        const std::string safeSide = (!side.empty() && side[0] == 'b') ? "b" : "w";
        const std::string safeCastling = castling.empty() ? "-" : castling;
        const std::string safeEp = ep.empty() ? "-" : ep;
        fen << ' ' << safeSide << ' ' << safeCastling << ' ' << safeEp << ' ';
        fen << std::max(0, halfmove) << ' ' << std::max(1, fullmove);
        return fen.str();
    }

    static bool IsNormalPgnStartFen(const std::string& fen)
    {
        std::istringstream stream(fen);
        std::string placement;
        std::string side;
        std::string castling;
        std::string ep;
        int halfmove = 0;
        int fullmove = 1;
        if (!(stream >> placement >> side >> castling >> ep >> halfmove >> fullmove))
            return true;

        return placement == "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR" &&
            side == "w" &&
            castling == "KQkq" &&
            ep == "-";
    }

    std::string PgnStartingFen() const
    {
        if (!history_.empty() && !history_.front().beforeFen.empty())
            return history_.front().beforeFen;
        return BuildFen();
    }

    static std::string BuildCompressedCustomStartFromFen(const std::string& fen)
    {
        std::istringstream stream(fen);
        std::string placement;
        std::string side;
        std::string castling;
        std::string ep;
        int halfmove = 0;
        int fullmove = 1;
        if (!(stream >> placement >> side >> castling >> ep >> halfmove >> fullmove))
            return {};

        Board board{};
        PieceColor unusedTurn = PieceColor::White;
        Square unusedEp{};
        if (!ChesskitParseFenBoard(fen, board, unusedTurn, unusedEp))
            return {};

        std::ostringstream custom;
        bool first = true;
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                const Piece& piece = board[row][col];
                if (piece.type == PieceType::None)
                    continue;

                if (!first)
                    custom << ',';
                first = false;

                char ch = PieceFenChar(piece.type);
                if (piece.color == PieceColor::White)
                    ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
                custom << ch << '@' << SquareToUci(Square{ row, col });
            }
        }

        custom << ";turn=" << ((!side.empty() && side[0] == 'b') ? "b" : "w");
        custom << ";castle=" << (castling.empty() ? "-" : castling);
        custom << ";ep=" << (ep.empty() ? "-" : ep);
        custom << ";hm=" << std::max(0, halfmove);
        custom << ";fm=" << std::max(1, fullmove);
        return custom.str();
    }

    static bool ParseCompressedCustomStartToFen(const std::string& custom, std::string& outFen)
    {
        outFen.clear();
        if (TrimAscii(custom).empty())
            return false;

        Board board{};
        std::string side = "w";
        std::string castling = "-";
        std::string ep = "-";
        int halfmove = 0;
        int fullmove = 1;

        std::vector<std::string> sections;
        std::string section;
        std::istringstream customStream(custom);
        while (std::getline(customStream, section, ';'))
            sections.push_back(TrimAscii(section));
        if (sections.empty())
            return false;

        std::istringstream pieces(sections[0]);
        std::string token;
        while (std::getline(pieces, token, ','))
        {
            token = TrimAscii(token);
            if (token.empty())
                continue;

            char pieceChar = 0;
            std::string squareText;
            const size_t at = token.find('@');
            if (at != std::string::npos)
            {
                if (at != 1 || token.size() < at + 3)
                    return false;
                pieceChar = token[0];
                squareText = token.substr(at + 1, 2);
            }
            else if (token.size() >= 3)
            {
                // Also accept the compact a2P/a7p style if old hand-written PGNs use it.
                squareText = token.substr(0, 2);
                pieceChar = token[2];
            }
            else
            {
                return false;
            }

            const PieceType type = PieceTypeFromFenChar(pieceChar);
            const Square sq = UciToSquare(squareText, 0);
            if (type == PieceType::None || !sq.valid())
                return false;

            board[sq.row][sq.col] = Piece{ type, std::isupper(static_cast<unsigned char>(pieceChar)) ? PieceColor::White : PieceColor::Black };
        }

        for (size_t i = 1; i < sections.size(); ++i)
        {
            const std::string& item = sections[i];
            const size_t equals = item.find('=');
            if (equals == std::string::npos)
                continue;
            const std::string key = TrimAscii(item.substr(0, equals));
            const std::string value = TrimAscii(item.substr(equals + 1));
            if (_stricmp(key.c_str(), "turn") == 0)
                side = (!value.empty() && value[0] == 'b') ? "b" : "w";
            else if (_stricmp(key.c_str(), "castle") == 0)
                castling = value.empty() ? "-" : value;
            else if (_stricmp(key.c_str(), "ep") == 0)
                ep = value.empty() ? "-" : value;
            else if (_stricmp(key.c_str(), "hm") == 0)
                halfmove = std::max(0, atoi(value.c_str()));
            else if (_stricmp(key.c_str(), "fm") == 0)
                fullmove = std::max(1, atoi(value.c_str()));
        }

        outFen = BuildFenFromBoardFields(board, side, castling, ep, halfmove, fullmove);
        return true;
    }

    std::string PgnCustomStartFen(const std::string& pgn) const
    {
        const std::string setup = PgnTagValue(pgn, "SetUp");
        const std::string fen = PgnTagValue(pgn, "FEN");
        if (!fen.empty() && (setup.empty() || setup == "1"))
        {
            Board parsed{};
            PieceColor turn = PieceColor::White;
            Square ep{};
            if (ChesskitParseFenBoard(fen, parsed, turn, ep))
                return fen;
        }

        std::string customFen;
        const std::string custom = PgnTagValue(pgn, "Custom");
        if (!custom.empty() && ParseCompressedCustomStartToFen(custom, customFen))
            return customFen;

        return {};
    }

    std::string BuildPgnText() const
    {
        std::ostringstream pgn;

        std::time_t now = std::time(nullptr);
        std::tm local{};
        localtime_s(&local, &now);
        char date[32]{};
        std::strftime(date, sizeof(date), "%Y.%m.%d", &local);

        const std::string result = CurrentPgnResult();
        pgn << "[Event \"DirectXChess game\"]\n";
        pgn << "[Site \"Local\"]\n";
        pgn << "[Date \"" << date << "\"]\n";
        pgn << "[Round \"-\"]\n";
        pgn << "[White \"" << PgnHeaderName(PieceColor::White) << "\"]\n";
        pgn << "[Black \"" << PgnHeaderName(PieceColor::Black) << "\"]\n";
        pgn << "[Result \"" << result << "\"]\n";

        const std::string startFen = PgnStartingFen();
        if (!IsNormalPgnStartFen(startFen))
        {
            pgn << "[SetUp \"1\"]\n";
            pgn << "[FEN \"" << PgnEscapeTagValue(startFen) << "\"]\n";
            const std::string custom = BuildCompressedCustomStartFromFen(startFen);
            if (!custom.empty())
                pgn << "[Custom \"" << PgnEscapeTagValue(custom) << "\"]\n";
        }

        pgn << "\n";

        for (size_t i = 0; i < history_.size(); ++i)
        {
            if (i % 2 == 0)
                pgn << (i / 2 + 1) << ". ";
            pgn << history_[i].san << ' ';
        }
        pgn << result << "\n";
        return pgn.str();
    }

    std::string CurrentPgnResult() const
    {
        if (!gameOver_)
            return "*";
        if (drawByRepetition_ || drawByLoneKnight_)
            return "1/2-1/2";

        const bool inCheck = IsKingInCheck(board_, currentTurn_);
        const bool hasMoves = HasAnyLegalMoves(currentTurn_);
        if (!hasMoves && inCheck)
            return currentTurn_ == PieceColor::White ? "0-1" : "1-0";
        if (!hasMoves && !inCheck)
            return "1/2-1/2";
        return "*";
    }

    void CopyPgnToClipboard()
    {
        const std::string pgn = BuildPgnText();
        const std::wstring wide = Utf8ToWide(pgn);
        if (!OpenClipboard(hwnd_))
            return;

        EmptyClipboard();
        const size_t bytes = (wide.size() + 1) * sizeof(wchar_t);
        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (memory)
        {
            void* data = GlobalLock(memory);
            if (data)
            {
                memcpy(data, wide.c_str(), bytes);
                GlobalUnlock(memory);
                SetClipboardData(CF_UNICODETEXT, memory);
                memory = nullptr;
                engineStatusText_ = L"PGN copied to clipboard";
            }
        }
        if (memory)
            GlobalFree(memory);
        CloseClipboard();
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void SavePgnToFileDialog()
    {
        wchar_t path[MAX_PATH] = L"game.pgn";
        OPENFILENAMEW ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd_;
        ofn.lpstrFilter = L"PGN files (*.pgn)\0*.pgn\0All files (*.*)\0*.*\0";
        ofn.lpstrFile = path;
        ofn.nMaxFile = MAX_PATH;
        ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
        ofn.lpstrDefExt = L"pgn";

        if (!GetSaveFileNameW(&ofn))
            return;

        const std::string pgn = BuildPgnText();
        FILE* file = nullptr;
        _wfopen_s(&file, path, L"wb");
        if (!file)
        {
            engineStatusText_ = L"Could not save PGN";
        }
        else
        {
            fwrite(pgn.data(), 1, pgn.size(), file);
            fclose(file);
            engineStatusText_ = L"PGN saved";
        }
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    static int GifStartingFullmoveNumber(const std::string& fen)
    {
        std::istringstream stream(fen);
        std::string placement;
        std::string side;
        std::string castling;
        std::string ep;
        int halfmove = 0;
        int fullmove = 1;
        if (stream >> placement >> side >> castling >> ep >> halfmove >> fullmove)
            return std::max(1, fullmove);
        return 1;
    }

    std::vector<GifExportFrame> BuildGifExportFrames()
    {
        std::vector<GifExportFrame> frames;
        const std::string startFen = PgnStartingFen();

        Board initialBoard{};
        PieceColor initialTurn = PieceColor::White;
        Square initialEp{};
        if (!ChesskitParseFenBoard(startFen, initialBoard, initialTurn, initialEp))
        {
            initialBoard = board_;
            initialTurn = currentTurn_;
        }

        GifExportFrame initial;
        initial.board = initialBoard;
        initial.turn = initialTurn;
        initial.fen = startFen;
        initial.caption = IsNormalPgnStartFen(startFen) ? L"Start position" : L"[Custom] start position";
        frames.push_back(initial);

        int fullmove = GifStartingFullmoveNumber(startFen);
        for (const MoveRecord& record : history_)
        {
            GifExportFrame frame;
            frame.board = record.boardAfter;
            frame.from = record.from;
            frame.to = record.to;
            frame.turn = record.turnAfter;
            frame.fen = record.afterFen;
            frame.historyIndex = static_cast<int>(&record - history_.data());
            frame.mover = record.mover;
            frame.playedUci = record.uci;
            frame.beforeFen = record.beforeFen;
            frame.fenTwoMovesAgo = frame.historyIndex > 1 ? history_[static_cast<size_t>(frame.historyIndex - 2)].afterFen : std::string{};
            frame.previousUci = frame.historyIndex > 0 ? history_[static_cast<size_t>(frame.historyIndex - 1)].uci : std::string{};
            frame.hasEval = record.hasEval;
            frame.evalWhiteCp = record.evalWhiteCp;
            frame.evalHasMate = record.evalHasMate;
            frame.evalWhiteMate = record.evalWhiteMate;
            frame.evalDepth = record.evalDepth;
            frame.evalText = record.evalText;
            frame.hasSuggestedArrow = record.hasSuggestedArrow;
            frame.suggestedArrowFrom = record.suggestedArrowFrom;
            frame.suggestedArrowTo = record.suggestedArrowTo;
            frame.qualityKind = record.qualityKind;
            frame.engineTopMove = record.engineTopMove;
            frame.hasQualityMarker = record.hasQualityMarker;
            frame.hasAccuracyLoss = record.hasAccuracyLoss;
            frame.accuracyLossCp = AccuracySummaryLossCp(record.accuracyLossCp);
            frame.topLineTexts = record.topLineTexts;
            frame.brilliantWhyText = record.brilliantWhyText;

            std::wstring prefix;
            if (record.mover == PieceColor::White)
                prefix = std::to_wstring(fullmove) + L". ";
            else
                prefix = std::to_wstring(fullmove) + L"... ";

            frame.caption = prefix + Utf8ToWide(record.san);
            frames.push_back(std::move(frame));

            if (record.mover == PieceColor::Black)
                ++fullmove;
        }

        return frames;
    }

    EngineSettings GifExportAnalysisSettings()
    {
        EngineSettings settings = ReadAnalysisEngineSettings();
        settings.maximumStrength = true;
        settings.retryLowerDepth = false;
        settings.clockEnabled = false;
        settings.humanMove = false;
        settings.humanTime = false;
        settings.instantReply = false;
        settings.moveDelayMs = 0;
        return settings;
    }

    bool PopulateGifFrameFromAnalysisResult(GifExportFrame& frame, const StockfishAnalysisResult& result) const
    {
        if (!result.ok)
            return false;

        frame.hasEval = true;
        frame.evalWhiteCp = result.whiteScoreCp;
        frame.evalHasMate = result.hasMate;
        frame.evalWhiteMate = result.whiteMate;
        frame.evalDepth = result.reachedDepth > 0 ? result.reachedDepth : result.requestedDepth;
        frame.evalText = FormatEvalText(result);

        frame.hasSuggestedArrow = false;
        if (!result.bestMove.empty() && result.bestMove != "(none)")
        {
            Square from = UciToSquare(result.bestMove, 0);
            Square to = UciToSquare(result.bestMove, 2);
            if (from.valid() && to.valid())
            {
                frame.hasSuggestedArrow = true;
                frame.suggestedArrowFrom = from;
                frame.suggestedArrowTo = to;
            }
        }
        else if (!result.lines.empty() && !result.lines[0].pv.empty())
        {
            const std::string topMove = FirstMoveFromPv(result.lines[0].pv);
            Square from = UciToSquare(topMove, 0);
            Square to = UciToSquare(topMove, 2);
            if (from.valid() && to.valid())
            {
                frame.hasSuggestedArrow = true;
                frame.suggestedArrowFrom = from;
                frame.suggestedArrowTo = to;
            }
        }
        return true;
    }

    bool EnsureGifFrameEvaluationData(std::vector<GifExportFrame>& frames)
    {
        if (!gifExportEvaluatePosition_ || frames.empty())
            return true;

        bool needsAnyAnalysis = false;
        for (const GifExportFrame& frame : frames)
        {
            if ((!frame.hasEval || !frame.hasQualityMarker) && !frame.fen.empty())
            {
                needsAnyAnalysis = true;
                break;
            }
        }
        if (!needsAnyAnalysis)
            return true;

        const std::wstring enginePath = SelectedAnalysisEnginePath();
        if (enginePath.empty())
            return false;

        const int slot = UseSecondaryForAnalysisSelection() ? 2 : 1;
        const auto extraOptions = UciConfigOptionsForSlot(slot);
        const EngineSettings settings = GifExportAnalysisSettings();
        const bool fixedDepth = IsFixedDepthAnalysisEnabled();
        const int moveMultiPv = AnalysisLineCount();

        StockfishEngine tempEngine;
        if (!tempEngine.Start(enginePath))
            return false;
        tempEngine.ClearStopSearchRequest();
        if (!extraOptions.empty())
            tempEngine.ApplyUciOptions(extraOptions);

        std::unordered_map<std::string, StockfishAnalysisResult> cache1;
        auto analyzeCached = [&](const std::string& fen, int multiPv) -> const StockfishAnalysisResult& {
            const std::string key = fen + "\nmpv=" + std::to_string(multiPv);
            auto it = cache1.find(key);
            if (it == cache1.end())
            {
                StockfishAnalysisResult analyzed = tempEngine.AnalyzePosition(fen, settings, multiPv, 0);
                it = cache1.emplace(key, std::move(analyzed)).first;
            }
            return it->second;
            };

        for (GifExportFrame& frame : frames)
        {
            if (frame.fen.empty())
                continue;

            bool anyFilled = false;
            if (!frame.hasEval)
            {
                const StockfishAnalysisResult& analyzed = analyzeCached(frame.fen, 1);
                anyFilled = PopulateGifFrameFromAnalysisResult(frame, analyzed) || anyFilled;
            }

            const bool canInventQuality = frame.historyIndex >= 0 && !frame.beforeFen.empty() && !frame.playedUci.empty() && frame.mover != PieceColor::None;
            if (!frame.hasQualityMarker && canInventQuality)
            {
                const StockfishAnalysisResult& before = analyzeCached(frame.beforeFen, std::max(1, moveMultiPv));
                const StockfishAnalysisResult& after = analyzeCached(frame.fen, 1);
                const bool afterUsableForQuality = after.ok && !after.engineError && !after.timedOut && !after.abandoned;

                if ((before.ok && !before.engineError && !before.timedOut && !before.abandoned) && afterUsableForQuality)
                {
                    MoveQualityResult quality = EvaluateMoveQuality(before, after, frame.mover, frame.playedUci, frame.beforeFen, frame.fenTwoMovesAgo, frame.previousUci);
                    std::wstring captureTrapNote;
                    std::wstring brilliantWhyText;
                    if (IsPotentialBrilliantCandidateFromBoardOnly(frame.beforeFen, frame.fen, frame.playedUci, frame.mover))
                    {
                        TryClassifyHangingAllCaptureTrapBrilliant(&tempEngine, before, after, frame.beforeFen, frame.fen, frame.mover, frame.playedUci, settings, fixedDepth, quality, &captureTrapNote, &brilliantWhyText);
                    }

                    MoveQualityKind storedKind = quality.kind;
                    bool storedTopMove = quality.engineTopMove;
                    if (IsMoveByBookIndex(frame.historyIndex))
                    {
                        storedKind = MoveQualityKind::ByTheBook;
                        storedTopMove = false;
                    }

                    const bool realKind = storedKind != MoveQualityKind::None && storedKind != MoveQualityKind::AnalysisUnavailable;
                    frame.qualityKind = storedKind;
                    frame.engineTopMove = storedTopMove;
                    frame.hasQualityMarker = realKind;
                    frame.hasAccuracyLoss = realKind;
                    frame.accuracyLossCp = storedKind == MoveQualityKind::ByTheBook
                        ? 0
                        : AccuracySummaryLossCp(quality.lossCp);
                    anyFilled = anyFilled || realKind;
                }
                else if (before.ok && !before.engineError && !before.timedOut && !before.abandoned)
                {
                    MoveQualityResult quality = EvaluateMoveQualityFromSinglePositionAnalysis(before, frame.mover, frame.playedUci, frame.beforeFen, frame.fenTwoMovesAgo, frame.previousUci);
                    MoveQualityKind storedKind = quality.kind;
                    bool storedTopMove = quality.engineTopMove;
                    if (IsMoveByBookIndex(frame.historyIndex))
                    {
                        storedKind = MoveQualityKind::ByTheBook;
                        storedTopMove = false;
                    }
                    const bool realKind = storedKind != MoveQualityKind::None && storedKind != MoveQualityKind::AnalysisUnavailable;
                    frame.qualityKind = storedKind;
                    frame.engineTopMove = storedTopMove;
                    frame.hasQualityMarker = realKind;
                    frame.hasAccuracyLoss = realKind;
                    frame.accuracyLossCp = storedKind == MoveQualityKind::ByTheBook
                        ? 0
                        : AccuracySummaryLossCp(quality.lossCp);
                    anyFilled = anyFilled || realKind;
                }
            }

            (void)anyFilled;
        }

        tempEngine.Stop();
        return true;
    }

    void PopulateGifFrameAccuracySummaries(std::vector<GifExportFrame>& frames) const
    {
        double whiteAccuracySum = 0.0;
        double blackAccuracySum = 0.0;
        long long whiteLossSum = 0;
        long long blackLossSum = 0;
        int whiteCount = 0;
        int blackCount = 0;

        for (GifExportFrame& frame : frames)
        {
            if (frame.historyIndex >= 0 && frame.hasAccuracyLoss)
            {
                const int loss = AccuracySummaryLossCp(frame.accuracyLossCp);
                const double moveAccuracy = MoveAccuracyFromLossCp(loss);
                if (frame.mover == PieceColor::White)
                {
                    whiteAccuracySum += moveAccuracy;
                    whiteLossSum += loss;
                    ++whiteCount;
                }
                else if (frame.mover == PieceColor::Black)
                {
                    blackAccuracySum += moveAccuracy;
                    blackLossSum += loss;
                    ++blackCount;
                }
            }

            frame.whiteAccuracyMoveCount = whiteCount;
            frame.blackAccuracyMoveCount = blackCount;
            frame.hasAccuracySummary = whiteCount > 0 || blackCount > 0;
            frame.whiteAccuracyPercent = whiteCount > 0
                ? whiteAccuracySum / static_cast<double>(whiteCount)
                : 0.0;
            frame.blackAccuracyPercent = blackCount > 0
                ? blackAccuracySum / static_cast<double>(blackCount)
                : 0.0;

            const double whiteAverageLoss = whiteCount > 0
                ? static_cast<double>(whiteLossSum) / static_cast<double>(whiteCount)
                : 0.0;
            const double blackAverageLoss = blackCount > 0
                ? static_cast<double>(blackLossSum) / static_cast<double>(blackCount)
                : 0.0;
            frame.whiteEstimatedElo = EstimateEloFromAverageLoss(whiteAverageLoss, whiteCount);
            frame.blackEstimatedElo = EstimateEloFromAverageLoss(blackAverageLoss, blackCount);
        }
    }

    static std::wstring GifAccuracyPlayerText(
        const std::wstring& name,
        int moveCount,
        double accuracy,
        int estimatedElo)
    {
        std::wostringstream out;
        out << name << L": ";
        if (moveCount <= 0)
        {
            out << L"--";
        }
        else
        {
            out << std::fixed << std::setprecision(1) << accuracy
                << L"%  Elo~" << estimatedElo;
        }
        return out.str();
    }

    static void GifFillRect(HDC dc, int left, int top, int right, int bottom, COLORREF color)
    {
        RECT rect{ left, top, right, bottom };
        HBRUSH brush = CreateSolidBrush(color);
        if (brush)
        {
            FillRect(dc, &rect, brush);
            DeleteObject(brush);
        }
    }

    static void GifDrawCenteredText(HDC dc, const std::wstring& text, const RECT& rect, HFONT font, COLORREF color, UINT format)
    {
        if (text.empty() || !font)
            return;

        HGDIOBJ previousFont = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, color);
        RECT drawRect = rect;
        DrawTextW(dc, text.c_str(), static_cast<int>(text.size()), &drawRect, format | DT_NOPREFIX);
        SelectObject(dc, previousFont);
    }

    const GifPieceSprite* GifSpriteForPiece(const Piece& piece) const
    {
        if (piece.color == PieceColor::White)
        {
            switch (piece.type)
            {
            case PieceType::King: return &whiteKingGifSprite_;
            case PieceType::Queen: return &whiteQueenGifSprite_;
            case PieceType::Rook: return &whiteRookGifSprite_;
            case PieceType::Bishop: return &whiteBishopGifSprite_;
            case PieceType::Knight: return &whiteKnightGifSprite_;
            case PieceType::Pawn: return &whitePawnGifSprite_;
            default: return nullptr;
            }
        }
        if (piece.color == PieceColor::Black)
        {
            switch (piece.type)
            {
            case PieceType::King: return &blackKingGifSprite_;
            case PieceType::Queen: return &blackQueenGifSprite_;
            case PieceType::Rook: return &blackRookGifSprite_;
            case PieceType::Bishop: return &blackBishopGifSprite_;
            case PieceType::Knight: return &blackKnightGifSprite_;
            case PieceType::Pawn: return &blackPawnGifSprite_;
            default: return nullptr;
            }
        }
        return nullptr;
    }

    const GifPieceSprite* GifQualitySpriteForMoveQuality(MoveQualityKind kind, bool engineTopMove) const
    {
        if (engineTopMove && kind == MoveQualityKind::Best)
            return &qualityBestGifSprite_;
        switch (kind)
        {
        case MoveQualityKind::ByTheBook: return &qualityBookGifSprite_;
        case MoveQualityKind::Brilliant: return &qualityBrilliantGifSprite_;
        case MoveQualityKind::Best: return &qualityBestGifSprite_;
        case MoveQualityKind::Excellent: return &qualityExcellentGifSprite_;
        case MoveQualityKind::Great: return &qualityGreatGifSprite_;
        case MoveQualityKind::Good: return &qualityGoodGifSprite_;
        case MoveQualityKind::Inaccuracy: return &qualityInaccuracyGifSprite_;
        case MoveQualityKind::Mistake: return &qualityMistakeGifSprite_;
        case MoveQualityKind::Blunder: return &qualityBlunderGifSprite_;
        case MoveQualityKind::AnalysisUnavailable: return &qualityUnavailableGifSprite_;
        default: return nullptr;
        }
    }

    static COLORREF GifColorRefFromBadgeColor(MoveQualityKind kind, bool engineTopMove)
    {
        const D2D1_COLOR_F c = BadgeColorForMoveQuality(kind, engineTopMove);
        const BYTE r = static_cast<BYTE>(std::max(0.0f, std::min(1.0f, c.r)) * 255.0f + 0.5f);
        const BYTE g = static_cast<BYTE>(std::max(0.0f, std::min(1.0f, c.g)) * 255.0f + 0.5f);
        const BYTE b = static_cast<BYTE>(std::max(0.0f, std::min(1.0f, c.b)) * 255.0f + 0.5f);
        return RGB(r, g, b);
    }

    void GifDrawSpriteRect(HDC dc, const GifPieceSprite& sprite, const RECT& targetRect, int insetPx) const
    {
        if (!dc || !sprite.valid())
            return;

        BITMAPINFO bitmapInfo{};
        bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bitmapInfo.bmiHeader.biWidth = static_cast<LONG>(sprite.width);
        bitmapInfo.bmiHeader.biHeight = -static_cast<LONG>(sprite.height);
        bitmapInfo.bmiHeader.biPlanes = 1;
        bitmapInfo.bmiHeader.biBitCount = 32;
        bitmapInfo.bmiHeader.biCompression = BI_RGB;

        void* bitmapBits = nullptr;
        HBITMAP bitmap = CreateDIBSection(dc, &bitmapInfo, DIB_RGB_COLORS, &bitmapBits, nullptr, 0);
        HDC memDc = CreateCompatibleDC(dc);
        if (!bitmap || !memDc || !bitmapBits)
        {
            if (memDc)
                DeleteDC(memDc);
            if (bitmap)
                DeleteObject(bitmap);
            return;
        }

        memcpy(bitmapBits, sprite.pixels.data(), sprite.pixels.size());
        HGDIOBJ previousBitmap = SelectObject(memDc, bitmap);

        RECT drawRect = targetRect;
        InflateRect(&drawRect, -insetPx, -insetPx);
        const int drawW = std::max(1, static_cast<int>(drawRect.right - drawRect.left));
        const int drawH = std::max(1, static_cast<int>(drawRect.bottom - drawRect.top));

        BLENDFUNCTION blend{};
        blend.BlendOp = AC_SRC_OVER;
        blend.SourceConstantAlpha = 255;
        blend.AlphaFormat = AC_SRC_ALPHA;
        AlphaBlend(dc, drawRect.left, drawRect.top, drawW, drawH, memDc, 0, 0,
            static_cast<int>(sprite.width), static_cast<int>(sprite.height), blend);

        SelectObject(memDc, previousBitmap);
        DeleteDC(memDc);
        DeleteObject(bitmap);
    }

    void GifDrawPieceSprite(HDC dc, const GifPieceSprite& sprite, const RECT& squareRect) const
    {
        const int squareW = squareRect.right - squareRect.left;
        GifDrawSpriteRect(dc, sprite, squareRect, std::max(2, squareW / 10));
    }

    void GifDrawPiece(HDC dc, const Piece& piece, const RECT& squareRect, HFONT pieceFont) const
    {
        if (gifExportUseAssetPieces_)
        {
            const GifPieceSprite* sprite = GifSpriteForPiece(piece);
            if (sprite && sprite->valid())
            {
                GifDrawPieceSprite(dc, *sprite, squareRect);
                return;
            }
        }

        const wchar_t* glyph = PieceGlyph(piece);
        if (!glyph || !pieceFont)
            return;

        const COLORREF fill = piece.color == PieceColor::White ? RGB(248, 248, 248) : RGB(28, 28, 28);
        const COLORREF outline = piece.color == PieceColor::White ? RGB(30, 30, 30) : RGB(235, 235, 235);
        const int offsets[][2] = {
            { -1, -1 }, { 0, -1 }, { 1, -1 },
            { -1,  0 },            { 1,  0 },
            { -1,  1 }, { 0,  1 }, { 1,  1 }
        };

        for (const auto& offset : offsets)
        {
            RECT shifted = squareRect;
            OffsetRect(&shifted, offset[0], offset[1]);
            GifDrawCenteredText(dc, glyph, shifted, pieceFont, outline, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }

        GifDrawCenteredText(dc, glyph, squareRect, pieceFont, fill, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    void GifDrawEvalBar(HDC dc, const GifExportFrame& frame, const RECT& barRect) const
    {
        GifFillRect(dc, barRect.left, barRect.top, barRect.right, barRect.bottom, RGB(25, 25, 25));

        float whiteFraction = 0.5f;
        if (frame.hasEval)
        {
            const int cp = frame.evalHasMate ? (frame.evalWhiteMate >= 0 ? 6000 : -6000) : ClampInt(frame.evalWhiteCp, -3000, 3000);
            whiteFraction = static_cast<float>(1.0 / (1.0 + std::exp(-static_cast<double>(cp) / 520.0)));
            whiteFraction = std::max(0.02f, std::min(0.98f, whiteFraction));
        }

        const int barHeight = std::max(1, static_cast<int>(barRect.bottom - barRect.top));
        const int whiteHeight = static_cast<int>(barHeight * whiteFraction + 0.5f);
        GifFillRect(dc, barRect.left, barRect.bottom - whiteHeight, barRect.right, barRect.bottom, RGB(240, 240, 240));
        FrameRect(dc, const_cast<RECT*>(&barRect), static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));

        HFONT smallFont = CreateFontW(-12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        HFONT evalFont = CreateFontW(-12, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

        RECT topRect{ barRect.left - 10, barRect.top - 20, barRect.right + 10, barRect.top - 2 };
        RECT bottomRect{ barRect.left - 10, barRect.bottom + 2, barRect.right + 10, barRect.bottom + 20 };
        GifDrawCenteredText(dc, L"B", topRect, smallFont, RGB(245, 245, 245), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        GifDrawCenteredText(dc, L"W", bottomRect, smallFont, RGB(245, 245, 245), DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        if (frame.hasEval)
        {
            std::wstring evalText = frame.evalText;
            if (evalText.empty())
            {
                if (frame.evalHasMate)
                    evalText = L"M" + std::to_wstring(std::abs(frame.evalWhiteMate));
                else
                {
                    std::wostringstream oss;
                    oss.setf(std::ios::fixed);
                    oss << std::setprecision(2) << (static_cast<double>(frame.evalWhiteCp) / 100.0);
                    evalText = oss.str();
                }
            }
            if (frame.evalDepth > 0 && evalText.find(L" d") == std::wstring::npos)
                evalText += L" d" + std::to_wstring(frame.evalDepth);

            RECT labelRect{ barRect.left - 34, barRect.top + (barHeight / 2) - 16, barRect.right + 34, barRect.top + (barHeight / 2) + 16 };
            HBRUSH back = CreateSolidBrush(RGB(10, 10, 10));
            FillRect(dc, &labelRect, back);
            DeleteObject(back);
            FrameRect(dc, &labelRect, static_cast<HBRUSH>(GetStockObject(GRAY_BRUSH)));
            GifDrawCenteredText(dc, evalText, labelRect, evalFont, RGB(255, 255, 255), DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }

        if (evalFont) DeleteObject(evalFont);
        if (smallFont) DeleteObject(smallFont);
    }

    void GifDrawArrow(HDC dc, Square fromSquare, Square toSquare, int boardLeft, int boardTop, int squareSize) const
    {
        if (!fromSquare.valid() || !toSquare.valid() || squareSize <= 0)
            return;

        auto displayRowCol = [&](Square sq, int& displayRow, int& displayCol) {
            displayRow = playerColor_ == PieceColor::Black ? 7 - sq.row : sq.row;
            displayCol = playerColor_ == PieceColor::Black ? 7 - sq.col : sq.col;
            };

        int fr = 0, fc = 0, tr = 0, tc = 0;
        displayRowCol(fromSquare, fr, fc);
        displayRowCol(toSquare, tr, tc);

        const float fromX = boardLeft + fc * squareSize + squareSize * 0.5f;
        const float fromY = boardTop + fr * squareSize + squareSize * 0.5f;
        const float toX = boardLeft + tc * squareSize + squareSize * 0.5f;
        const float toY = boardTop + tr * squareSize + squareSize * 0.5f;
        const float dx = toX - fromX;
        const float dy = toY - fromY;
        const float len = std::sqrt(dx * dx + dy * dy);
        if (len < 1.0f)
            return;

        const float ux = dx / len;
        const float uy = dy / len;
        const float shrink = squareSize * 0.12f;
        const float startX = fromX + ux * shrink;
        const float startY = fromY + uy * shrink;
        const float tipX = toX - ux * shrink;
        const float tipY = toY - uy * shrink;
        const float head = std::max(17.0f, squareSize * 0.24f);
        const float wing = std::max(10.0f, squareSize * 0.13f);
        const float px = -uy;
        const float py = ux;
        const float shaftEndX = tipX - ux * head * 0.72f;
        const float shaftEndY = tipY - uy * head * 0.72f;

        HPEN pen = CreatePen(PS_SOLID, std::max(4, squareSize / 12), RGB(255, 179, 0));
        HGDIOBJ oldPen = SelectObject(dc, pen);
        MoveToEx(dc, static_cast<int>(startX), static_cast<int>(startY), nullptr);
        LineTo(dc, static_cast<int>(shaftEndX), static_cast<int>(shaftEndY));

        POINT pts[3] = {
            { static_cast<LONG>(tipX), static_cast<LONG>(tipY) },
            { static_cast<LONG>(tipX - ux * head + px * wing), static_cast<LONG>(tipY - uy * head + py * wing) },
            { static_cast<LONG>(tipX - ux * head - px * wing), static_cast<LONG>(tipY - uy * head - py * wing) }
        };
        HBRUSH brush = CreateSolidBrush(RGB(255, 179, 0));
        HGDIOBJ oldBrush = SelectObject(dc, brush);
        Polygon(dc, pts, 3);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);
    }

    void GifDrawMoveQualityBadge(HDC dc, const GifExportFrame& frame, int boardLeft, int boardTop, int squareSize) const
    {
        if (!frame.hasQualityMarker || !frame.to.valid())
            return;

        int displayRow = playerColor_ == PieceColor::Black ? 7 - frame.to.row : frame.to.row;
        int displayCol = playerColor_ == PieceColor::Black ? 7 - frame.to.col : frame.to.col;
        RECT squareRect{ boardLeft + displayCol * squareSize, boardTop + displayRow * squareSize,
            boardLeft + (displayCol + 1) * squareSize, boardTop + (displayRow + 1) * squareSize };
        const int size = std::max(18, static_cast<int>(squareSize * 0.32f));
        const int margin = std::max(4, static_cast<int>(squareSize * 0.05f));
        RECT iconRect{ squareRect.right - margin - size, squareRect.top + margin, squareRect.right - margin, squareRect.top + margin + size };

        const GifPieceSprite* sprite = GifQualitySpriteForMoveQuality(frame.qualityKind, frame.engineTopMove);
        if (sprite && sprite->valid())
        {
            GifDrawSpriteRect(dc, *sprite, iconRect, 0);
            return;
        }

        HBRUSH bubble = CreateSolidBrush(GifColorRefFromBadgeColor(frame.qualityKind, frame.engineTopMove));
        HPEN pen = CreatePen(PS_SOLID, 1, RGB(15, 15, 15));
        HGDIOBJ oldBrush = SelectObject(dc, bubble);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        Ellipse(dc, iconRect.left, iconRect.top, iconRect.right, iconRect.bottom);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(bubble);
        DeleteObject(pen);

        HFONT font = CreateFontW(-std::max(9, static_cast<int>(size * 0.42f)), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        GifDrawCenteredText(dc, MarkerTextForMoveQuality(frame.qualityKind, frame.engineTopMove), iconRect, font, RGB(255, 255, 255), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        if (font) DeleteObject(font);
    }

    void GifDrawStoredLineText(HDC dc, const std::wstring& text, const RECT& rect, HFONT font) const
    {
        if (!dc || !font || text.empty())
            return;
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(245, 245, 245));
        HFONT previousFont = static_cast<HFONT>(SelectObject(dc, font));
        DrawTextW(dc, text.c_str(), static_cast<int>(text.size()), const_cast<RECT*>(&rect),
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        SelectObject(dc, previousFont);
    }

    void GifDrawBrilliantWhyBox(HDC dc, const GifExportFrame& frame, const RECT& rect, HFONT font) const
    {
        if (!dc || !font)
            return;

        std::wstring why = StripLeadingSeparatorForUi(frame.brilliantWhyText);
        if (why.empty())
            return;
        std::wstring text = L"Why? " + why;

        HBRUSH fill = CreateSolidBrush(RGB(255, 255, 255));
        HPEN pen = CreatePen(PS_SOLID, 1, RGB(40, 40, 40));
        HGDIOBJ oldBrush = SelectObject(dc, fill);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        RoundRect(dc, rect.left, rect.top, rect.right, rect.bottom, 10, 10);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(fill);
        DeleteObject(pen);

        const int boxH = rect.bottom - rect.top;
        const int iconSize = std::max(11, boxH - 8);
        const int iconLeft = rect.left + 6;
        const int iconTop = rect.top + (boxH - iconSize) / 2;
        RECT iconRect{ iconLeft, iconTop, iconLeft + iconSize, iconTop + iconSize };
        if (qualityBrilliantGifSprite_.valid())
            GifDrawSpriteRect(dc, qualityBrilliantGifSprite_, iconRect, 0);

        RECT textRect{ rect.left + 6 + iconSize + 6, rect.top + 1, rect.right - 6, rect.bottom - 1 };
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(18, 18, 18));
        HFONT previousFont = static_cast<HFONT>(SelectObject(dc, font));
        DrawTextW(dc, text.c_str(), static_cast<int>(text.size()), &textRect,
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        SelectObject(dc, previousFont);
    }

    bool RenderGifFramePixels(
        const GifExportFrame& frame,
        int frameIndex,
        int frameCount,
        UINT width,
        UINT height,
        std::vector<BYTE>& pixels) const
    {
        pixels.clear();
        if (width < 64 || height < 64)
            return false;

        BITMAPINFO bitmapInfo{};
        bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bitmapInfo.bmiHeader.biWidth = static_cast<LONG>(width);
        bitmapInfo.bmiHeader.biHeight = -static_cast<LONG>(height);
        bitmapInfo.bmiHeader.biPlanes = 1;
        bitmapInfo.bmiHeader.biBitCount = 32;
        bitmapInfo.bmiHeader.biCompression = BI_RGB;

        void* bitmapBits = nullptr;
        HBITMAP bitmap = CreateDIBSection(nullptr, &bitmapInfo, DIB_RGB_COLORS, &bitmapBits, nullptr, 0);
        HDC dc = CreateCompatibleDC(nullptr);
        if (!bitmap || !dc || !bitmapBits)
        {
            if (dc)
                DeleteDC(dc);
            if (bitmap)
                DeleteObject(bitmap);
            return false;
        }

        HGDIOBJ previousBitmap = SelectObject(dc, bitmap);
        SetBkMode(dc, TRANSPARENT);
        SetStretchBltMode(dc, HALFTONE);

        const int margin = 24;
        const int headerHeight = gifExportShowEloAccuracy_ ? 62 : 52;
        const int lineCount = gifExportShowLines_ ? std::min(3, static_cast<int>(frame.topLineTexts.size())) : 0;
        const bool showBrilliantWhy = gifExportShowLines_ && frame.qualityKind == MoveQualityKind::Brilliant && !frame.brilliantWhyText.empty();
        const int extraLinesHeight = gifExportShowLines_ ? (lineCount * 18 + (showBrilliantWhy ? 24 : 0) + ((lineCount > 0 && showBrilliantWhy) ? 4 : 0)) : 0;
        const int footerHeight = 58 + extraLinesHeight;
        const int evalReserve = gifExportEvaluatePosition_ ? 56 : 0;
        const int boardSize = std::min<int>(
            static_cast<int>(width) - margin * 2 - evalReserve,
            static_cast<int>(height) - headerHeight - footerHeight - margin);
        const int squareSize = std::max(1, boardSize / 8);
        const int exactBoardSize = squareSize * 8;
        const int boardAreaLeft = margin + evalReserve;
        const int boardAreaWidth = static_cast<int>(width) - margin - boardAreaLeft;
        const int boardLeft = boardAreaLeft + std::max(0, (boardAreaWidth - exactBoardSize) / 2);
        const int boardTop = headerHeight;
        RECT evalBarRect{ boardLeft - 34, boardTop + 8, boardLeft - 18, boardTop + exactBoardSize - 8 };

        GifFillRect(dc, 0, 0, static_cast<int>(width), static_cast<int>(height), RGB(30, 30, 30));

        HFONT headerFont = CreateFontW(-25, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        HFONT footerFont = CreateFontW(-23, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        HFONT smallFont = CreateFontW(-14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        HFONT accuracyFont = CreateFontW(-10, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        HFONT linesFont = CreateFontW(-12, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_MODERN, L"Consolas");
        HFONT pieceFont = CreateFontW(-static_cast<int>(squareSize * 0.80), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
            DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI Symbol");

        const std::wstring whiteName = Utf8ToWide(PgnHeaderName(PieceColor::White));
        const std::wstring blackName = Utf8ToWide(PgnHeaderName(PieceColor::Black));
        RECT headerRect = gifExportShowEloAccuracy_
            ? RECT{ margin, 3, static_cast<int>(width) - margin, 32 }
        : RECT{ margin, 8, static_cast<int>(width) - margin, headerHeight - 4 };
        GifDrawCenteredText(dc, whiteName + L"  vs  " + blackName, headerRect, headerFont, RGB(245, 245, 245),
            DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        if (gifExportShowEloAccuracy_)
        {
            const std::wstring whiteStats = GifAccuracyPlayerText(
                whiteName,
                frame.whiteAccuracyMoveCount,
                frame.whiteAccuracyPercent,
                frame.whiteEstimatedElo);
            const std::wstring blackStats = GifAccuracyPlayerText(
                blackName,
                frame.blackAccuracyMoveCount,
                frame.blackAccuracyPercent,
                frame.blackEstimatedElo);
            RECT accuracyRect{ margin, 31, static_cast<int>(width) - margin, headerHeight - 2 };
            GifDrawCenteredText(dc, whiteStats + L"     " + blackStats, accuracyRect,
                accuracyFont, RGB(245, 245, 245),
                DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }

        if (gifExportEvaluatePosition_)
            GifDrawEvalBar(dc, frame, evalBarRect);

        Square checkedKing{};
        if (IsKingInCheck(frame.board, frame.turn))
            checkedKing = FindKing(frame.board, frame.turn);

        for (int displayRow = 0; displayRow < 8; ++displayRow)
        {
            for (int displayCol = 0; displayCol < 8; ++displayCol)
            {
                const int boardRow = playerColor_ == PieceColor::Black ? 7 - displayRow : displayRow;
                const int boardCol = playerColor_ == PieceColor::Black ? 7 - displayCol : displayCol;
                const Square square{ boardRow, boardCol };
                const bool light = ((boardRow + boardCol) % 2) == 0;

                COLORREF squareColor = light ? RGB(238, 238, 210) : RGB(118, 150, 86);
                if ((frame.from.valid() && square == frame.from) || (frame.to.valid() && square == frame.to))
                    squareColor = light ? RGB(246, 246, 105) : RGB(186, 202, 68);
                if (checkedKing.valid() && square == checkedKing)
                    squareColor = RGB(225, 78, 69);

                const int left = boardLeft + displayCol * squareSize;
                const int top = boardTop + displayRow * squareSize;
                const RECT squareRect{ left, top, left + squareSize, top + squareSize };
                GifFillRect(dc, squareRect.left, squareRect.top, squareRect.right, squareRect.bottom, squareColor);

                if (displayRow == 7)
                {
                    const wchar_t fileText[2] = { static_cast<wchar_t>(L'a' + boardCol), 0 };
                    RECT coordRect{ left + squareSize - 18, top + squareSize - 18, left + squareSize - 2, top + squareSize - 1 };
                    GifDrawCenteredText(dc, fileText, coordRect, smallFont,
                        light ? RGB(118, 150, 86) : RGB(238, 238, 210), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                }

                if (displayCol == 0)
                {
                    const wchar_t rankText[2] = { static_cast<wchar_t>(L'8' - boardRow), 0 };
                    RECT coordRect{ left + 2, top + 1, left + 18, top + 19 };
                    GifDrawCenteredText(dc, rankText, coordRect, smallFont,
                        light ? RGB(118, 150, 86) : RGB(238, 238, 210), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                }
            }
        }

        if (gifExportEvaluatePosition_ && frame.hasSuggestedArrow && frame.suggestedArrowFrom.valid() && frame.suggestedArrowTo.valid())
            GifDrawArrow(dc, frame.suggestedArrowFrom, frame.suggestedArrowTo, boardLeft, boardTop, squareSize);

        for (int displayRow = 0; displayRow < 8; ++displayRow)
        {
            for (int displayCol = 0; displayCol < 8; ++displayCol)
            {
                const int boardRow = playerColor_ == PieceColor::Black ? 7 - displayRow : displayRow;
                const int boardCol = playerColor_ == PieceColor::Black ? 7 - displayCol : displayCol;
                const Piece& piece = frame.board[boardRow][boardCol];
                if (piece.type == PieceType::None)
                    continue;
                const int left = boardLeft + displayCol * squareSize;
                const int top = boardTop + displayRow * squareSize;
                const RECT squareRect{ left, top, left + squareSize, top + squareSize };
                GifDrawPiece(dc, piece, squareRect, pieceFont);
            }
        }

        if (gifExportEvaluatePosition_ && frame.hasQualityMarker)
            GifDrawMoveQualityBadge(dc, frame, boardLeft, boardTop, squareSize);

        RECT boardBorder{ boardLeft - 1, boardTop - 1, boardLeft + exactBoardSize + 1, boardTop + exactBoardSize + 1 };
        FrameRect(dc, &boardBorder, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));

        int footerCursorY = boardTop + exactBoardSize + 8;
        if (gifExportShowLines_)
        {
            const int linesLeft = boardLeft;
            const int linesRight = boardLeft + exactBoardSize;
            if (showBrilliantWhy)
            {
                RECT whyRect{ linesLeft, footerCursorY, linesRight, footerCursorY + 20 };
                GifDrawBrilliantWhyBox(dc, frame, whyRect, linesFont);
                footerCursorY += 24;
            }

            for (int i = 0; i < lineCount; ++i)
            {
                std::wstring line = frame.topLineTexts[static_cast<size_t>(i)];
                if (line.size() > 180)
                    line = line.substr(0, 177) + L"...";
                RECT lineRect{ linesLeft, footerCursorY, linesRight, footerCursorY + 16 };
                GifDrawStoredLineText(dc, line, lineRect, linesFont);
                footerCursorY += 18;
            }
            if (lineCount > 0 || showBrilliantWhy)
                footerCursorY += 4;
        }

        std::wstring footer = frame.caption;
        if (frameIndex + 1 == frameCount)
        {
            const std::wstring result = Utf8ToWide(CurrentPgnResult());
            if (!result.empty() && result != L"*")
                footer += L"   Result: " + result;
        }
        RECT footerRect{ margin, footerCursorY, static_cast<int>(width) - 100, static_cast<int>(height) - 4 };
        GifDrawCenteredText(dc, footer, footerRect, footerFont, RGB(245, 245, 245),
            DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);

        RECT counterRect{ static_cast<int>(width) - 96, footerCursorY,
            static_cast<int>(width) - margin, static_cast<int>(height) - 4 };
        GifDrawCenteredText(dc, std::to_wstring(frameIndex + 1) + L"/" + std::to_wstring(frameCount), counterRect,
            smallFont, RGB(185, 185, 185), DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

        GdiFlush();
        const size_t byteCount = static_cast<size_t>(width) * static_cast<size_t>(height) * 4u;
        pixels.resize(byteCount);
        memcpy(pixels.data(), bitmapBits, byteCount);
        for (size_t i = 3; i < pixels.size(); i += 4)
            pixels[i] = 255;

        if (pieceFont)
            DeleteObject(pieceFont);
        if (linesFont)
            DeleteObject(linesFont);
        if (accuracyFont)
            DeleteObject(accuracyFont);
        if (smallFont)
            DeleteObject(smallFont);
        if (footerFont)
            DeleteObject(footerFont);
        if (headerFont)
            DeleteObject(headerFont);
        SelectObject(dc, previousBitmap);
        DeleteDC(dc);
        DeleteObject(bitmap);
        return true;
    }

    static void GifSetLoopMetadata(IWICBitmapEncoder* encoder)
    {
        if (!encoder)
            return;

        ComPtr<IWICMetadataQueryWriter> writer;
        if (FAILED(encoder->GetMetadataQueryWriter(writer.GetAddressOf())) || !writer)
            return;

        BYTE application[] = { 'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0' };
        PROPVARIANT value{};
        value.vt = VT_VECTOR | VT_UI1;
        value.caub.cElems = static_cast<ULONG>(sizeof(application));
        value.caub.pElems = application;
        writer->SetMetadataByName(L"/appext/application", &value);

        BYTE loopData[] = { 3, 1, 0, 0 };
        value = PROPVARIANT{};
        value.vt = VT_VECTOR | VT_UI1;
        value.caub.cElems = static_cast<ULONG>(sizeof(loopData));
        value.caub.pElems = loopData;
        writer->SetMetadataByName(L"/appext/data", &value);
    }

    static void GifSetPgnMetadata(IWICBitmapEncoder* encoder, const std::string& pgn)
    {
        if (!encoder || pgn.empty())
            return;

        ComPtr<IWICMetadataQueryWriter> writer;
        if (FAILED(encoder->GetMetadataQueryWriter(writer.GetAddressOf())) || !writer)
            return;

        std::string payload = "DIRECTXCHESS_PGN_V1\n" + pgn;
        PROPVARIANT value{};
        value.vt = VT_LPSTR;
        value.pszVal = const_cast<LPSTR>(payload.c_str());
        writer->SetMetadataByName(L"/commentext/TextEntry", &value);
    }

    static void GifSetFrameMetadata(IWICBitmapFrameEncode* frame, UINT delayCentiseconds)
    {
        if (!frame)
            return;

        ComPtr<IWICMetadataQueryWriter> writer;
        if (FAILED(frame->GetMetadataQueryWriter(writer.GetAddressOf())) || !writer)
            return;

        PROPVARIANT value{};
        value.vt = VT_UI2;
        value.uiVal = static_cast<USHORT>(std::min<UINT>(delayCentiseconds, 65535));
        writer->SetMetadataByName(L"/grctlext/Delay", &value);

        value = PROPVARIANT{};
        value.vt = VT_UI1;
        value.bVal = 1;
        writer->SetMetadataByName(L"/grctlext/Disposal", &value);
    }

    bool WriteAnimatedGif(const std::wstring& path, const std::vector<GifExportFrame>& frames)
    {
        if (!wicFactory_ || path.empty() || frames.empty())
            return false;

        const UINT kGifWidth = static_cast<UINT>(std::max(160, gifExportWidth_));
        const UINT kGifHeight = static_cast<UINT>(std::max(180, gifExportHeight_));

        auto createBitmapFromPixels = [&](const std::vector<BYTE>& pixels, ComPtr<IWICBitmap>& bitmap) -> HRESULT {
            bitmap.Reset();
            return wicFactory_->CreateBitmapFromMemory(
                kGifWidth,
                kGifHeight,
                GUID_WICPixelFormat32bppBGRA,
                kGifWidth * 4,
                static_cast<UINT>(pixels.size()),
                const_cast<BYTE*>(pixels.data()),
                bitmap.GetAddressOf());
            };

        // Use one global palette for the complete animation.  Discord and some
        // other GIF transcoders can produce severe color corruption when every
        // frame carries a different local palette.  The palette reference frame
        // includes every piece icon plus the normal move/check highlight colors.
        GifExportFrame paletteReference = frames.front();
        paletteReference.board = {};
        paletteReference.from = Square{ 6, 0 };
        paletteReference.to = Square{ 5, 0 };
        paletteReference.turn = PieceColor::White;
        paletteReference.caption = L"GIF palette reference";
        paletteReference.hasEval = true;
        paletteReference.evalWhiteCp = 135;
        paletteReference.evalText = L"+1.35";
        paletteReference.hasSuggestedArrow = true;
        paletteReference.suggestedArrowFrom = Square{ 7, 1 };
        paletteReference.suggestedArrowTo = Square{ 5, 2 };
        paletteReference.qualityKind = MoveQualityKind::Brilliant;
        paletteReference.engineTopMove = false;
        paletteReference.hasQualityMarker = true;
        paletteReference.hasAccuracySummary = true;
        paletteReference.whiteAccuracyMoveCount = 12;
        paletteReference.blackAccuracyMoveCount = 12;
        paletteReference.whiteAccuracyPercent = 96.4;
        paletteReference.blackAccuracyPercent = 91.7;
        paletteReference.whiteEstimatedElo = 1850;
        paletteReference.blackEstimatedElo = 1575;
        paletteReference.topLineTexts = { L"1) +1.35  b1c3 e7e5 g1f3", L"2) +0.82  d2d4 d7d5 c1f4", L"3) +0.41  g2g3 d7d5 f1g2" };
        paletteReference.brilliantWhyText = L"line b1c3 e7e5 g1f3 wins a queen";

        paletteReference.board[7][4] = Piece{ PieceType::King, PieceColor::White };
        paletteReference.board[7][0] = Piece{ PieceType::Queen, PieceColor::White };
        paletteReference.board[7][1] = Piece{ PieceType::Rook, PieceColor::White };
        paletteReference.board[7][2] = Piece{ PieceType::Bishop, PieceColor::White };
        paletteReference.board[7][3] = Piece{ PieceType::Knight, PieceColor::White };
        paletteReference.board[6][0] = Piece{ PieceType::Pawn, PieceColor::White };

        paletteReference.board[0][0] = Piece{ PieceType::King, PieceColor::Black };
        paletteReference.board[0][1] = Piece{ PieceType::Queen, PieceColor::Black };
        paletteReference.board[0][4] = Piece{ PieceType::Rook, PieceColor::Black };
        paletteReference.board[0][2] = Piece{ PieceType::Bishop, PieceColor::Black };
        paletteReference.board[0][3] = Piece{ PieceType::Knight, PieceColor::Black };
        paletteReference.board[1][7] = Piece{ PieceType::Pawn, PieceColor::Black };

        std::vector<BYTE> palettePixels;
        if (!RenderGifFramePixels(paletteReference, 0, 1, kGifWidth, kGifHeight, palettePixels))
            return false;

        ComPtr<IWICBitmap> paletteBitmap;
        HRESULT hr = createBitmapFromPixels(palettePixels, paletteBitmap);
        if (FAILED(hr))
            return false;

        ComPtr<IWICPalette> globalPalette;
        hr = wicFactory_->CreatePalette(globalPalette.GetAddressOf());
        if (FAILED(hr))
            return false;
        hr = globalPalette->InitializeFromBitmap(paletteBitmap.Get(), 256, FALSE);
        if (FAILED(hr))
            return false;

        ComPtr<IWICStream> stream;
        hr = wicFactory_->CreateStream(stream.GetAddressOf());
        if (FAILED(hr))
            return false;
        hr = stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE);
        if (FAILED(hr))
            return false;

        ComPtr<IWICBitmapEncoder> encoder;
        hr = wicFactory_->CreateEncoder(GUID_ContainerFormatGif, nullptr, encoder.GetAddressOf());
        if (FAILED(hr))
            return false;
        hr = encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache);
        if (FAILED(hr))
            return false;

        hr = encoder->SetPalette(globalPalette.Get());
        if (FAILED(hr))
            return false;
        GifSetLoopMetadata(encoder.Get());
        if (gifExportEmbedPgn_)
            GifSetPgnMetadata(encoder.Get(), BuildPgnText());

        std::vector<BYTE> pixels;
        for (size_t i = 0; i < frames.size(); ++i)
        {
            if (!RenderGifFramePixels(frames[i], static_cast<int>(i), static_cast<int>(frames.size()),
                kGifWidth, kGifHeight, pixels))
            {
                return false;
            }

            ComPtr<IWICBitmap> sourceBitmap;
            hr = createBitmapFromPixels(pixels, sourceBitmap);
            if (FAILED(hr))
                return false;

            ComPtr<IWICFormatConverter> converter;
            hr = wicFactory_->CreateFormatConverter(converter.GetAddressOf());
            if (FAILED(hr))
                return false;

            // Reuse the global palette for every frame.  No frame-local palette
            // is written, which keeps color indexes stable during Discord's GIF
            // optimization/transcoding.  Dithering is disabled to avoid colored
            // error-diffusion speckles around transparent antialiased pieces.
            hr = converter->Initialize(
                sourceBitmap.Get(),
                GUID_WICPixelFormat8bppIndexed,
                WICBitmapDitherTypeNone,
                globalPalette.Get(),
                0.0,
                WICBitmapPaletteTypeCustom);
            if (FAILED(hr))
                return false;

            ComPtr<IWICBitmapFrameEncode> gifFrame;
            ComPtr<IPropertyBag2> frameProperties;
            hr = encoder->CreateNewFrame(gifFrame.GetAddressOf(), frameProperties.GetAddressOf());
            if (FAILED(hr))
                return false;
            hr = gifFrame->Initialize(frameProperties.Get());
            if (FAILED(hr))
                return false;
            hr = gifFrame->SetSize(kGifWidth, kGifHeight);
            if (FAILED(hr))
                return false;
            hr = gifFrame->SetResolution(96.0, 96.0);
            if (FAILED(hr))
                return false;

            WICPixelFormatGUID format = GUID_WICPixelFormat8bppIndexed;
            hr = gifFrame->SetPixelFormat(&format);
            if (FAILED(hr) || !IsEqualGUID(format, GUID_WICPixelFormat8bppIndexed))
                return false;

            UINT delay = static_cast<UINT>(std::max(1, (gifExportMoveDelayMs_ + 5) / 10));

            // Give selected move qualities extra time on screen. The starting
            // and final-frame pauses remain controlled by their own dedicated
            // popup settings below.
            if (i > 0 && i + 1 < frames.size())
            {
                double pauseMultiplier = 1.0;
                if (frames[i].qualityKind == MoveQualityKind::Brilliant)
                    pauseMultiplier = gifExportBrilliantPauseMultiplier_;
                else if (frames[i].qualityKind == MoveQualityKind::Blunder)
                    pauseMultiplier = gifExportBlunderPauseMultiplier_;

                if (std::isfinite(pauseMultiplier) && pauseMultiplier > 0.0 && std::abs(pauseMultiplier - 1.0) > 0.0001)
                {
                    const UINT scaled = static_cast<UINT>(std::llround(static_cast<double>(delay) * pauseMultiplier));
                    delay = std::min<UINT>(65535u, std::max<UINT>(1u, scaled));
                }
            }

            if (i == 0)
                delay = static_cast<UINT>(std::max(1, (gifExportStartDelayMs_ + 5) / 10));
            if (i + 1 == frames.size())
                delay = static_cast<UINT>(std::max(1,
                    ((frames.size() == 1
                        ? std::max(gifExportStartDelayMs_, gifExportFinalDelayMs_)
                        : gifExportFinalDelayMs_) + 5) / 10));

            // Write metadata before pixel data so every decoder sees the frame's
            // timing and disposal information as part of the frame descriptor.
            GifSetFrameMetadata(gifFrame.Get(), delay);
            hr = gifFrame->WriteSource(converter.Get(), nullptr);
            if (FAILED(hr))
                return false;
            hr = gifFrame->Commit();
            if (FAILED(hr))
                return false;
        }

        return SUCCEEDED(encoder->Commit());
    }

    void ExportGifToFileDialog()
    {
        if (optionsPopupKind_ == OptionsPopupKind::GifExport)
            CommitGifExportPopupState(false);
        wchar_t path[MAX_PATH] = L"game.gif";
        OPENFILENAMEW ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd_;
        ofn.lpstrFilter = L"Animated GIF files (*.gif)\0*.gif\0All files (*.*)\0*.*\0";
        ofn.lpstrFile = path;
        ofn.nMaxFile = MAX_PATH;
        ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
        ofn.lpstrDefExt = L"gif";

        if (!GetSaveFileNameW(&ofn))
            return;

        std::vector<GifExportFrame> frames = BuildGifExportFrames();
        if (frames.empty())
        {
            engineStatusText_ = L"No board positions are available to export";
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        EnableWindow(exportGifButton_, FALSE);
        HCURSOR previousCursor = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
        bool analysisOk = true;
        if (gifExportEvaluatePosition_)
            analysisOk = EnsureGifFrameEvaluationData(frames);
        if (gifExportShowEloAccuracy_)
            PopulateGifFrameAccuracySummaries(frames);
        const bool ok = WriteAnimatedGif(path, frames);
        SetCursor(previousCursor);
        EnableWindow(exportGifButton_, TRUE);

        if (ok)
        {
            engineStatusText_ = L"GIF exported: " + std::to_wstring(frames.size()) + L" frames @ " + std::to_wstring(gifExportWidth_) + L"x" + std::to_wstring(gifExportHeight_);
            if (gifExportEvaluatePosition_ && !analysisOk)
                engineStatusText_ += L" (eval fallback unavailable for some positions)";
        }
        else
        {
            engineStatusText_ = L"Could not export GIF";
        }

        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void PastePgnFromClipboard()
    {
        if (!OpenClipboard(hwnd_))
        {
            engineStatusText_ = L"Could not open clipboard";
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        std::string pgnText;

        HANDLE unicodeHandle = GetClipboardData(CF_UNICODETEXT);
        if (unicodeHandle)
        {
            const wchar_t* wide = static_cast<const wchar_t*>(GlobalLock(unicodeHandle));
            if (wide)
            {
                pgnText = WideToUtf8(wide);
                GlobalUnlock(unicodeHandle);
            }
        }

        if (pgnText.empty())
        {
            HANDLE ansiHandle = GetClipboardData(CF_TEXT);
            if (ansiHandle)
            {
                const char* ansi = static_cast<const char*>(GlobalLock(ansiHandle));
                if (ansi)
                {
                    pgnText = ansi;
                    GlobalUnlock(ansiHandle);
                }
            }
        }

        CloseClipboard();

        if (TrimAscii(pgnText).empty())
        {
            engineStatusText_ = L"Clipboard does not contain PGN text";
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        LoadPgnText(pgnText);
    }

    static bool GifReadMetadataUInt(IWICMetadataQueryReader* reader, const wchar_t* query, UINT& value)
    {
        if (!reader || !query)
            return false;

        PROPVARIANT property{};
        const HRESULT hr = reader->GetMetadataByName(query, &property);
        if (FAILED(hr))
            return false;

        bool ok = true;
        if (property.vt == VT_UI1)
            value = property.bVal;
        else if (property.vt == VT_UI2)
            value = property.uiVal;
        else if (property.vt == VT_UI4)
            value = property.ulVal;
        else
            ok = false;
        PropVariantClear(&property);
        return ok;
    }

    static bool GifReadDirectXChessPgn(IWICBitmapDecoder* decoder, std::string& pgn)
    {
        pgn.clear();
        if (!decoder)
            return false;

        ComPtr<IWICMetadataQueryReader> reader;
        if (FAILED(decoder->GetMetadataQueryReader(reader.GetAddressOf())) || !reader)
            return false;

        const std::string marker = "DIRECTXCHESS_PGN_V1\n";
        const wchar_t* directQueries[] = {
            L"/commentext/TextEntry",
            L"/[0]commentext/TextEntry",
            L"/[1]commentext/TextEntry",
            L"/[2]commentext/TextEntry",
            L"/[3]commentext/TextEntry"
        };

        for (const wchar_t* query : directQueries)
        {
            PROPVARIANT property{};
            if (SUCCEEDED(reader->GetMetadataByName(query, &property)))
            {
                std::string text;
                if (property.vt == VT_LPSTR && property.pszVal)
                    text = property.pszVal;
                else if (property.vt == VT_LPWSTR && property.pwszVal)
                    text = WideToUtf8(property.pwszVal);
                PropVariantClear(&property);

                const size_t markerAt = text.find(marker);
                if (markerAt != std::string::npos)
                {
                    pgn = text.substr(markerAt + marker.size());
                    return !TrimAscii(pgn).empty();
                }
            }
        }
        return false;
    }

    bool DecodeGifFrames(const std::wstring& path, std::vector<GifDecodedFrame>& frames, std::string& embeddedPgn)
    {
        frames.clear();
        embeddedPgn.clear();
        if (!wicFactory_ || path.empty())
            return false;

        ComPtr<IWICBitmapDecoder> decoder;
        HRESULT hr = wicFactory_->CreateDecoderFromFilename(
            path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, decoder.GetAddressOf());
        if (FAILED(hr) || !decoder)
            return false;

        GifReadDirectXChessPgn(decoder.Get(), embeddedPgn);

        UINT logicalWidth = 0;
        UINT logicalHeight = 0;
        ComPtr<IWICMetadataQueryReader> decoderMetadata;
        if (SUCCEEDED(decoder->GetMetadataQueryReader(decoderMetadata.GetAddressOf())) && decoderMetadata)
        {
            GifReadMetadataUInt(decoderMetadata.Get(), L"/logscrdesc/Width", logicalWidth);
            GifReadMetadataUInt(decoderMetadata.Get(), L"/logscrdesc/Height", logicalHeight);
        }

        UINT frameCount = 0;
        if (FAILED(decoder->GetFrameCount(&frameCount)) || frameCount == 0)
            return false;

        std::vector<BYTE> canvas;
        std::vector<BYTE> restoreCanvas;
        UINT previousDisposal = 0;
        RECT previousRect{};

        for (UINT frameIndex = 0; frameIndex < frameCount; ++frameIndex)
        {
            ComPtr<IWICBitmapFrameDecode> frame;
            if (FAILED(decoder->GetFrame(frameIndex, frame.GetAddressOf())) || !frame)
                continue;

            UINT frameWidth = 0;
            UINT frameHeight = 0;
            if (FAILED(frame->GetSize(&frameWidth, &frameHeight)) || frameWidth == 0 || frameHeight == 0)
                continue;

            if (logicalWidth == 0)
                logicalWidth = frameWidth;
            if (logicalHeight == 0)
                logicalHeight = frameHeight;
            if (logicalWidth == 0 || logicalHeight == 0)
                continue;

            const size_t canvasBytes = static_cast<size_t>(logicalWidth) * static_cast<size_t>(logicalHeight) * 4u;
            if (canvas.size() != canvasBytes)
            {
                canvas.assign(canvasBytes, 0);
                restoreCanvas = canvas;
                previousDisposal = 0;
                previousRect = RECT{};
            }

            if (previousDisposal == 2)
            {
                const int left = std::max<LONG>(0, previousRect.left);
                const int top = std::max<LONG>(0, previousRect.top);
                const int right = std::min<LONG>(static_cast<LONG>(logicalWidth), previousRect.right);
                const int bottom = std::min<LONG>(static_cast<LONG>(logicalHeight), previousRect.bottom);
                for (int y = top; y < bottom; ++y)
                {
                    BYTE* row = canvas.data() + (static_cast<size_t>(y) * logicalWidth + static_cast<size_t>(left)) * 4u;
                    memset(row, 0, static_cast<size_t>(std::max(0, right - left)) * 4u);
                }
            }
            else if (previousDisposal == 3 && restoreCanvas.size() == canvas.size())
            {
                canvas = restoreCanvas;
            }

            restoreCanvas = canvas;

            UINT frameLeft = 0;
            UINT frameTop = 0;
            UINT metadataWidth = frameWidth;
            UINT metadataHeight = frameHeight;
            UINT disposal = 1;
            ComPtr<IWICMetadataQueryReader> frameMetadata;
            if (SUCCEEDED(frame->GetMetadataQueryReader(frameMetadata.GetAddressOf())) && frameMetadata)
            {
                GifReadMetadataUInt(frameMetadata.Get(), L"/imgdesc/Left", frameLeft);
                GifReadMetadataUInt(frameMetadata.Get(), L"/imgdesc/Top", frameTop);
                GifReadMetadataUInt(frameMetadata.Get(), L"/imgdesc/Width", metadataWidth);
                GifReadMetadataUInt(frameMetadata.Get(), L"/imgdesc/Height", metadataHeight);
                GifReadMetadataUInt(frameMetadata.Get(), L"/grctlext/Disposal", disposal);
            }

            ComPtr<IWICFormatConverter> converter;
            if (FAILED(wicFactory_->CreateFormatConverter(converter.GetAddressOf())) || !converter)
                continue;
            hr = converter->Initialize(
                frame.Get(), GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone,
                nullptr, 0.0, WICBitmapPaletteTypeCustom);
            if (FAILED(hr))
                continue;

            std::vector<BYTE> framePixels(static_cast<size_t>(frameWidth) * static_cast<size_t>(frameHeight) * 4u);
            hr = converter->CopyPixels(nullptr, frameWidth * 4, static_cast<UINT>(framePixels.size()), framePixels.data());
            if (FAILED(hr))
                continue;

            const UINT drawWidth = std::min(frameWidth, logicalWidth > frameLeft ? logicalWidth - frameLeft : 0u);
            const UINT drawHeight = std::min(frameHeight, logicalHeight > frameTop ? logicalHeight - frameTop : 0u);
            for (UINT y = 0; y < drawHeight; ++y)
            {
                for (UINT x = 0; x < drawWidth; ++x)
                {
                    const BYTE* src = framePixels.data() + (static_cast<size_t>(y) * frameWidth + x) * 4u;
                    BYTE* dst = canvas.data() + (static_cast<size_t>(frameTop + y) * logicalWidth + frameLeft + x) * 4u;
                    const UINT alpha = src[3];
                    if (alpha == 0)
                        continue;
                    if (alpha == 255)
                    {
                        memcpy(dst, src, 4);
                        continue;
                    }
                    const UINT inverse = 255u - alpha;
                    dst[0] = static_cast<BYTE>((src[0] * alpha + dst[0] * inverse + 127u) / 255u);
                    dst[1] = static_cast<BYTE>((src[1] * alpha + dst[1] * inverse + 127u) / 255u);
                    dst[2] = static_cast<BYTE>((src[2] * alpha + dst[2] * inverse + 127u) / 255u);
                    dst[3] = 255;
                }
            }

            GifDecodedFrame decoded;
            decoded.width = logicalWidth;
            decoded.height = logicalHeight;
            decoded.pixels = canvas;
            frames.push_back(std::move(decoded));

            previousDisposal = disposal;
            previousRect.left = static_cast<LONG>(frameLeft);
            previousRect.top = static_cast<LONG>(frameTop);
            previousRect.right = static_cast<LONG>(frameLeft + std::min(metadataWidth, drawWidth));
            previousRect.bottom = static_cast<LONG>(frameTop + std::min(metadataHeight, drawHeight));
        }

        return !frames.empty();
    }

    static uint32_t GifPackedRgb(const BYTE* pixel)
    {
        return static_cast<uint32_t>(pixel[2]) |
            (static_cast<uint32_t>(pixel[1]) << 8) |
            (static_cast<uint32_t>(pixel[0]) << 16);
    }

    static int GifRgbDistanceSquared(uint32_t a, uint32_t b)
    {
        const int ar = static_cast<int>(a & 0xFFu);
        const int ag = static_cast<int>((a >> 8) & 0xFFu);
        const int ab = static_cast<int>((a >> 16) & 0xFFu);
        const int br = static_cast<int>(b & 0xFFu);
        const int bg = static_cast<int>((b >> 8) & 0xFFu);
        const int bb = static_cast<int>((b >> 16) & 0xFFu);
        const int dr = ar - br;
        const int dg = ag - bg;
        const int db = ab - bb;
        return dr * dr + dg * dg + db * db;
    }

    static uint32_t GifDominantSquareColor(const GifDecodedFrame& frame, int left, int top, int squareSize)
    {
        std::unordered_map<uint32_t, int> counts;
        const int inset = std::max(1, squareSize / 18);
        const int step = std::max(1, squareSize / 30);
        for (int y = top + inset; y < top + squareSize - inset; y += step)
        {
            for (int x = left + inset; x < left + squareSize - inset; x += step)
            {
                if (x < 0 || y < 0 || x >= static_cast<int>(frame.width) || y >= static_cast<int>(frame.height))
                    continue;
                const BYTE* pixel = frame.pixels.data() + (static_cast<size_t>(y) * frame.width + static_cast<size_t>(x)) * 4u;
                if (pixel[3] < 64)
                    continue;
                ++counts[GifPackedRgb(pixel)];
            }
        }

        uint32_t bestColor = 0;
        int bestCount = -1;
        for (const auto& item : counts)
        {
            if (item.second > bestCount)
            {
                bestCount = item.second;
                bestColor = item.first;
            }
        }
        return bestColor;
    }

    static double GifBoardCandidateScore(const GifDecodedFrame& frame, const GifBoardRect& rect)
    {
        if (!rect.valid() || rect.left < 0 || rect.top < 0 ||
            rect.left + rect.squareSize * 8 > static_cast<int>(frame.width) ||
            rect.top + rect.squareSize * 8 > static_cast<int>(frame.height))
        {
            return -1.0e30;
        }

        std::array<uint32_t, 64> colors{};
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                colors[static_cast<size_t>(row * 8 + col)] = GifDominantSquareColor(
                    frame, rect.left + col * rect.squareSize, rect.top + row * rect.squareSize, rect.squareSize);
            }
        }

        auto averageParity = [&](int parity) -> uint32_t {
            long long r = 0, g = 0, b = 0, count = 0;
            for (int row = 0; row < 8; ++row)
            {
                for (int col = 0; col < 8; ++col)
                {
                    if (((row + col) & 1) != parity)
                        continue;
                    const uint32_t color = colors[static_cast<size_t>(row * 8 + col)];
                    r += color & 0xFFu;
                    g += (color >> 8) & 0xFFu;
                    b += (color >> 16) & 0xFFu;
                    ++count;
                }
            }
            if (count <= 0)
                return 0;
            return static_cast<uint32_t>(r / count) |
                (static_cast<uint32_t>(g / count) << 8) |
                (static_cast<uint32_t>(b / count) << 16);
            };

        const uint32_t parity0 = averageParity(0);
        const uint32_t parity1 = averageParity(1);
        double within = 0.0;
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                const uint32_t expected = ((row + col) & 1) == 0 ? parity0 : parity1;
                within += GifRgbDistanceSquared(colors[static_cast<size_t>(row * 8 + col)], expected);
            }
        }
        within /= 64.0;
        const double between = static_cast<double>(GifRgbDistanceSquared(parity0, parity1));
        return between - within * 0.35;
    }

    static GifBoardRect DetectGifBoardRect(const GifDecodedFrame& frame)
    {
        GifBoardRect best{};
        double bestScore = -1.0e30;
        auto consider = [&](GifBoardRect candidate) {
            const double score = GifBoardCandidateScore(frame, candidate);
            if (score > bestScore)
            {
                bestScore = score;
                best = candidate;
            }
            };

        if (frame.width == frame.height && frame.width >= 160)
            consider(GifBoardRect{ 0, 0, static_cast<int>(frame.width / 8) });

        const int width = static_cast<int>(frame.width);
        const int height = static_cast<int>(frame.height);
        const int margin = 24;
        const int header = 52;
        for (int evalReserve : { 0, 56 })
        {
            for (int extraFooter = 58; extraFooter <= 160; extraFooter += 18)
            {
                const int boardSize = std::min(width - margin * 2 - evalReserve, height - header - extraFooter - margin);
                const int square = boardSize / 8;
                if (square < 20)
                    continue;
                const int exact = square * 8;
                const int boardAreaLeft = margin + evalReserve;
                const int boardAreaWidth = width - margin - boardAreaLeft;
                const int left = boardAreaLeft + std::max(0, (boardAreaWidth - exact) / 2);
                consider(GifBoardRect{ left, header, square });
            }
        }

        if (bestScore < 800.0)
            return GifBoardRect{};
        return best;
    }

    static bool GifPiecesEqual(const Piece& a, const Piece& b)
    {
        return a.type == b.type && a.color == b.color;
    }

    static Board GifStandardStartBoard()
    {
        Board board{};
        board[0][0] = { PieceType::Rook, PieceColor::Black };
        board[0][1] = { PieceType::Knight, PieceColor::Black };
        board[0][2] = { PieceType::Bishop, PieceColor::Black };
        board[0][3] = { PieceType::Queen, PieceColor::Black };
        board[0][4] = { PieceType::King, PieceColor::Black };
        board[0][5] = { PieceType::Bishop, PieceColor::Black };
        board[0][6] = { PieceType::Knight, PieceColor::Black };
        board[0][7] = { PieceType::Rook, PieceColor::Black };
        for (int col = 0; col < 8; ++col)
            board[1][col] = { PieceType::Pawn, PieceColor::Black };

        board[7][0] = { PieceType::Rook, PieceColor::White };
        board[7][1] = { PieceType::Knight, PieceColor::White };
        board[7][2] = { PieceType::Bishop, PieceColor::White };
        board[7][3] = { PieceType::Queen, PieceColor::White };
        board[7][4] = { PieceType::King, PieceColor::White };
        board[7][5] = { PieceType::Bishop, PieceColor::White };
        board[7][6] = { PieceType::Knight, PieceColor::White };
        board[7][7] = { PieceType::Rook, PieceColor::White };
        for (int col = 0; col < 8; ++col)
            board[6][col] = { PieceType::Pawn, PieceColor::White };
        return board;
    }

    static CastlingRights GifInferCastlingRights(const Board& board)
    {
        CastlingRights rights{};
        rights.whiteKingSide =
            board[7][4].type == PieceType::King && board[7][4].color == PieceColor::White &&
            board[7][7].type == PieceType::Rook && board[7][7].color == PieceColor::White;
        rights.whiteQueenSide =
            board[7][4].type == PieceType::King && board[7][4].color == PieceColor::White &&
            board[7][0].type == PieceType::Rook && board[7][0].color == PieceColor::White;
        rights.blackKingSide =
            board[0][4].type == PieceType::King && board[0][4].color == PieceColor::Black &&
            board[0][7].type == PieceType::Rook && board[0][7].color == PieceColor::Black;
        rights.blackQueenSide =
            board[0][4].type == PieceType::King && board[0][4].color == PieceColor::Black &&
            board[0][0].type == PieceType::Rook && board[0][0].color == PieceColor::Black;
        return rights;
    }

    static COLORREF GifPackedToColorRef(uint32_t packed)
    {
        return RGB(
            static_cast<BYTE>(packed & 0xFFu),
            static_cast<BYTE>((packed >> 8) & 0xFFu),
            static_cast<BYTE>((packed >> 16) & 0xFFu));
    }

    double GifDirectXPieceTemplateError(
        const GifDecodedFrame& frame,
        int left,
        int top,
        int squareSize,
        const Piece& candidate,
        uint32_t background) const
    {
        if (squareSize <= 0)
            return 1.0e30;

        BITMAPINFO bitmapInfo{};
        bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bitmapInfo.bmiHeader.biWidth = squareSize;
        bitmapInfo.bmiHeader.biHeight = -squareSize;
        bitmapInfo.bmiHeader.biPlanes = 1;
        bitmapInfo.bmiHeader.biBitCount = 32;
        bitmapInfo.bmiHeader.biCompression = BI_RGB;

        void* bits = nullptr;
        HBITMAP bitmap = CreateDIBSection(nullptr, &bitmapInfo, DIB_RGB_COLORS, &bits, nullptr, 0);
        HDC dc = CreateCompatibleDC(nullptr);
        if (!bitmap || !dc || !bits)
        {
            if (dc)
                DeleteDC(dc);
            if (bitmap)
                DeleteObject(bitmap);
            return 1.0e30;
        }

        HGDIOBJ oldBitmap = SelectObject(dc, bitmap);
        RECT squareRect{ 0, 0, squareSize, squareSize };
        HBRUSH backgroundBrush = CreateSolidBrush(GifPackedToColorRef(background));
        FillRect(dc, &squareRect, backgroundBrush);
        DeleteObject(backgroundBrush);

        if (candidate.type != PieceType::None)
        {
            const GifPieceSprite* sprite = GifSpriteForPiece(candidate);
            if (sprite && sprite->valid())
                GifDrawPieceSprite(dc, *sprite, squareRect);
        }
        GdiFlush();

        const BYTE* generated = static_cast<const BYTE*>(bits);
        const int inset = std::max(2, squareSize / 24);
        const int step = squareSize >= 72 ? 2 : 1;
        long double error = 0.0;
        long long samples = 0;
        long long maskMismatch = 0;

        for (int y = inset; y < squareSize - inset; y += step)
        {
            for (int x = inset; x < squareSize - inset; x += step)
            {
                // Ignore the small coordinate-label corners used by the client exporter.
                if ((x < squareSize / 4 && y < squareSize / 4) ||
                    (x > squareSize * 3 / 4 && y > squareSize * 3 / 4))
                {
                    continue;
                }

                const int sourceX = left + x;
                const int sourceY = top + y;
                if (sourceX < 0 || sourceY < 0 ||
                    sourceX >= static_cast<int>(frame.width) || sourceY >= static_cast<int>(frame.height))
                {
                    continue;
                }

                const BYTE* observed = frame.pixels.data() +
                    (static_cast<size_t>(sourceY) * frame.width + static_cast<size_t>(sourceX)) * 4u;
                const BYTE* expected = generated +
                    (static_cast<size_t>(y) * static_cast<size_t>(squareSize) + static_cast<size_t>(x)) * 4u;

                const uint32_t observedColor = GifPackedRgb(observed);
                const uint32_t expectedColor = GifPackedRgb(expected);
                const int observedFromBackground = GifRgbDistanceSquared(observedColor, background);
                const int expectedFromBackground = GifRgbDistanceSquared(expectedColor, background);
                const bool observedForeground = observedFromBackground > 900;
                const bool expectedForeground = expectedFromBackground > 900;

                if (!observedForeground && !expectedForeground)
                    continue;

                error += static_cast<long double>(GifRgbDistanceSquared(observedColor, expectedColor));
                if (observedForeground != expectedForeground)
                    ++maskMismatch;
                ++samples;
            }
        }

        SelectObject(dc, oldBitmap);
        DeleteDC(dc);
        DeleteObject(bitmap);

        if (samples <= 0)
            return candidate.type == PieceType::None ? 0.0 : 1.0e30;
        return static_cast<double>(error / static_cast<long double>(samples)) +
            static_cast<double>(maskMismatch) * 220.0 / static_cast<double>(samples);
    }

    Piece ClassifyDirectXChessGifPiece(
        const GifDecodedFrame& frame,
        int left,
        int top,
        int squareSize,
        bool& confident) const
    {
        confident = false;
        const uint32_t background = GifDominantSquareColor(frame, left, top, squareSize);
        const Piece empty{};
        const double emptyError = GifDirectXPieceTemplateError(frame, left, top, squareSize, empty, background);

        const Piece candidates[] = {
            { PieceType::King, PieceColor::White },
            { PieceType::Queen, PieceColor::White },
            { PieceType::Rook, PieceColor::White },
            { PieceType::Bishop, PieceColor::White },
            { PieceType::Knight, PieceColor::White },
            { PieceType::Pawn, PieceColor::White },
            { PieceType::King, PieceColor::Black },
            { PieceType::Queen, PieceColor::Black },
            { PieceType::Rook, PieceColor::Black },
            { PieceType::Bishop, PieceColor::Black },
            { PieceType::Knight, PieceColor::Black },
            { PieceType::Pawn, PieceColor::Black }
        };

        Piece bestPiece{};
        double bestError = 1.0e30;
        double secondError = 1.0e30;
        for (const Piece& candidate : candidates)
        {
            const double error = GifDirectXPieceTemplateError(frame, left, top, squareSize, candidate, background);
            if (error < bestError)
            {
                secondError = bestError;
                bestError = error;
                bestPiece = candidate;
            }
            else if (error < secondError)
            {
                secondError = error;
            }
        }

        if (emptyError <= bestError * 0.82)
        {
            confident = true;
            return Piece{};
        }

        if (bestError < emptyError * 0.78 && bestError < secondError * 0.94)
        {
            confident = true;
            return bestPiece;
        }
        return Piece{};
    }

    static int GifBoardStandardMatchCount(const Board& board)
    {
        const Board standard = GifStandardStartBoard();
        int matches = 0;
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                if (GifPiecesEqual(board[row][col], standard[row][col]))
                    ++matches;
            }
        }
        return matches;
    }

    static int GifBoardOrientationHeuristic(const Board& board)
    {
        int score = 0;
        int whiteKings = 0;
        int blackKings = 0;
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                const Piece& piece = board[row][col];
                if (piece.type == PieceType::None)
                    continue;
                if (piece.color == PieceColor::White)
                    score += row * 2 - 7;
                else if (piece.color == PieceColor::Black)
                    score += 7 - row * 2;
                if (piece.type == PieceType::King && piece.color == PieceColor::White)
                    ++whiteKings;
                if (piece.type == PieceType::King && piece.color == PieceColor::Black)
                    ++blackKings;
            }
        }
        if (whiteKings == 1 && blackKings == 1)
            score += 200;
        else
            score -= 500;
        score += GifBoardStandardMatchCount(board) * 8;
        return score;
    }

    bool TryExtractDirectXChessInitialBoard(
        const GifDecodedFrame& frame,
        const GifBoardRect& rect,
        Board& outBoard,
        bool& whiteAtBottom) const
    {
        outBoard = {};
        whiteAtBottom = true;

        // DirectXChess exports use the fixed header/board composition. Full-board
        // GIFs such as Chess.com normally begin at (0,0), so leave those to the
        // generic legal-transition importer below.
        if (!rect.valid() || rect.top < 44 || rect.top > 60 || frame.width == frame.height)
            return false;

        Board displayBoard{};
        int confidentSquares = 0;
        int recognizedPieces = 0;
        for (int displayRow = 0; displayRow < 8; ++displayRow)
        {
            for (int displayCol = 0; displayCol < 8; ++displayCol)
            {
                bool confident = false;
                Piece piece = ClassifyDirectXChessGifPiece(
                    frame,
                    rect.left + displayCol * rect.squareSize,
                    rect.top + displayRow * rect.squareSize,
                    rect.squareSize,
                    confident);
                displayBoard[displayRow][displayCol] = piece;
                if (confident)
                    ++confidentSquares;
                if (piece.type != PieceType::None)
                    ++recognizedPieces;
            }
        }

        if (confidentSquares < 54 || recognizedPieces < 2 || recognizedPieces > 32)
            return false;

        Board whiteBottomBoard{};
        Board blackBottomBoard{};
        for (int displayRow = 0; displayRow < 8; ++displayRow)
        {
            for (int displayCol = 0; displayCol < 8; ++displayCol)
            {
                whiteBottomBoard[displayRow][displayCol] = displayBoard[displayRow][displayCol];
                blackBottomBoard[7 - displayRow][7 - displayCol] = displayBoard[displayRow][displayCol];
            }
        }

        const int whiteBottomScore = GifBoardOrientationHeuristic(whiteBottomBoard);
        const int blackBottomScore = GifBoardOrientationHeuristic(blackBottomBoard);
        whiteAtBottom = whiteBottomScore >= blackBottomScore;
        outBoard = whiteAtBottom ? whiteBottomBoard : blackBottomBoard;
        return std::max(whiteBottomScore, blackBottomScore) > 0;
    }

    static PieceColor ClassifyGifSquare(const GifDecodedFrame& frame, int left, int top, int squareSize)
    {
        if (squareSize <= 0)
            return PieceColor::None;

        const uint32_t background = GifDominantSquareColor(frame, left, top, squareSize);
        const int inset = std::max(1, squareSize / 30);
        long long foreground = 0;
        long long brightForeground = 0;
        long long foregroundLuma = 0;
        long long sampled = 0;

        for (int y = top + inset; y < top + squareSize - inset; ++y)
        {
            for (int x = left + inset; x < left + squareSize - inset; ++x)
            {
                if (x < 0 || y < 0 || x >= static_cast<int>(frame.width) || y >= static_cast<int>(frame.height))
                    continue;
                const BYTE* pixel = frame.pixels.data() + (static_cast<size_t>(y) * frame.width + static_cast<size_t>(x)) * 4u;
                if (pixel[3] < 64)
                    continue;
                ++sampled;
                const uint32_t color = GifPackedRgb(pixel);
                if (GifRgbDistanceSquared(color, background) <= 625)
                    continue;

                ++foreground;
                const int luma = (static_cast<int>(pixel[0]) + static_cast<int>(pixel[1]) + static_cast<int>(pixel[2])) / 3;
                foregroundLuma += luma;
                if (luma > 215)
                    ++brightForeground;
            }
        }

        if (sampled <= 0 || static_cast<double>(foreground) / static_cast<double>(sampled) < 0.045)
            return PieceColor::None;

        const double brightRatio = static_cast<double>(brightForeground) / static_cast<double>(sampled);
        const double averageForegroundLuma = foreground > 0 ? static_cast<double>(foregroundLuma) / static_cast<double>(foreground) : 0.0;
        return (brightRatio > 0.035 || averageForegroundLuma > 125.0) ? PieceColor::White : PieceColor::Black;
    }

    static GifObservedBoard ExtractGifObservedBoard(const GifDecodedFrame& frame, const GifBoardRect& rect, bool whiteAtBottom)
    {
        GifObservedBoard observed{};
        for (auto& row : observed)
            row.fill(PieceColor::None);

        for (int displayRow = 0; displayRow < 8; ++displayRow)
        {
            for (int displayCol = 0; displayCol < 8; ++displayCol)
            {
                const PieceColor color = ClassifyGifSquare(
                    frame,
                    rect.left + displayCol * rect.squareSize,
                    rect.top + displayRow * rect.squareSize,
                    rect.squareSize);
                const int boardRow = whiteAtBottom ? displayRow : 7 - displayRow;
                const int boardCol = whiteAtBottom ? displayCol : 7 - displayCol;
                observed[boardRow][boardCol] = color;
            }
        }
        return observed;
    }

    static bool GifObservedBoardsEqual(const GifObservedBoard& a, const GifObservedBoard& b)
    {
        return a == b;
    }

    static int GifObservationMismatch(const Board& board, const GifObservedBoard& observed)
    {
        int mismatch = 0;
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                const Piece& piece = board[row][col];
                const PieceColor expected = piece.type == PieceType::None ? PieceColor::None : piece.color;
                if (expected != observed[row][col])
                    ++mismatch;
            }
        }
        return mismatch;
    }

    std::vector<Move> AllLegalMovesForCurrentGifPosition() const
    {
        std::vector<Move> moves;
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                const Piece& piece = board_[row][col];
                if (piece.type != PieceType::None && piece.color == currentTurn_)
                {
                    const std::vector<Move> fromMoves = GenerateLegalMovesFrom(Square{ row, col });
                    moves.insert(moves.end(), fromMoves.begin(), fromMoves.end());
                }
            }
        }
        return moves;
    }

    int BestGifTransitionMismatch(const GifObservedBoard& observed, Move* bestMove) const
    {
        int bestMismatch = GifObservationMismatch(board_, observed);
        if (bestMove)
            *bestMove = Move{};

        const std::vector<Move> legalMoves = AllLegalMovesForCurrentGifPosition();
        for (const Move& move : legalMoves)
        {
            Board candidate = board_;
            ApplyMoveToBoard(candidate, move);
            const int mismatch = GifObservationMismatch(candidate, observed);
            const bool preferPromotionQueen = mismatch == bestMismatch &&
                bestMove && move.promotion == PieceType::Queen && bestMove->promotion != PieceType::Queen;
            if (mismatch < bestMismatch || preferPromotionQueen)
            {
                bestMismatch = mismatch;
                if (bestMove)
                    *bestMove = move;
            }
        }
        return bestMismatch;
    }

    bool LoadGifVisualFrames(const std::vector<GifDecodedFrame>& frames, int& loadedPly, std::wstring& errorText, bool& usedLegacyDirectXChess)
    {
        loadedPly = 0;
        errorText.clear();
        usedLegacyDirectXChess = false;
        if (frames.empty())
        {
            errorText = L"GIF contains no decodable frames";
            return false;
        }

        const GifBoardRect boardRect = DetectGifBoardRect(frames.front());
        if (!boardRect.valid())
        {
            errorText = L"Could not locate an 8x8 chessboard in the GIF";
            return false;
        }

        const Board savedBoard = board_;
        const Board savedInitialBoard = initialBoard_;
        const Board savedViewedBoard = viewedBoard_;
        const int savedViewedPly = viewedPly_;
        const PieceColor savedTurn = currentTurn_;
        const CastlingRights savedCastling = castlingRights_;
        const Square savedEnPassant = enPassantTarget_;
        const int savedHalfmove = halfmoveClock_;
        const int savedFullmove = fullmoveNumber_;
        const bool savedGameOver = gameOver_;
        const bool savedDrawByRepetition = drawByRepetition_;
        const bool savedDrawByLoneKnight = drawByLoneKnight_;
        const int savedRepetitionDrawCount = repetitionDrawCount_;
        const bool savedBoardEdited = boardEditedPosition_;
        const std::vector<MoveRecord> savedHistory = history_;
        const std::wstring savedLastMoveQuality = lastMoveQualityText_;
        const Square savedLastMoveBadgeSquare = lastMoveBadgeSquare_;
        const MoveQualityKind savedLastMoveKind = lastMoveQualityKind_;
        const bool savedLastMoveTop = lastMoveWasEngineTopChoice_;

        auto restoreSavedState = [&]() {
            board_ = savedBoard;
            initialBoard_ = savedInitialBoard;
            viewedBoard_ = savedViewedBoard;
            viewedPly_ = savedViewedPly;
            currentTurn_ = savedTurn;
            castlingRights_ = savedCastling;
            enPassantTarget_ = savedEnPassant;
            halfmoveClock_ = savedHalfmove;
            fullmoveNumber_ = savedFullmove;
            gameOver_ = savedGameOver;
            drawByRepetition_ = savedDrawByRepetition;
            drawByLoneKnight_ = savedDrawByLoneKnight;
            repetitionDrawCount_ = savedRepetitionDrawCount;
            boardEditedPosition_ = savedBoardEdited;
            history_ = savedHistory;
            lastMoveQualityText_ = savedLastMoveQuality;
            lastMoveBadgeSquare_ = savedLastMoveBadgeSquare;
            lastMoveQualityKind_ = savedLastMoveKind;
            lastMoveWasEngineTopChoice_ = savedLastMoveTop;
            UpdateMoveNavButtons();
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            };

        Board legacyInitialBoard{};
        bool whiteAtBottom = true;
        usedLegacyDirectXChess = TryExtractDirectXChessInitialBoard(
            frames.front(), boardRect, legacyInitialBoard, whiteAtBottom);

        ResetBoard();

        if (usedLegacyDirectXChess)
        {
            board_ = legacyInitialBoard;
            initialBoard_ = legacyInitialBoard;
            viewedBoard_ = legacyInitialBoard;
            viewedPly_ = -1;
            castlingRights_ = GifInferCastlingRights(legacyInitialBoard);
            enPassantTarget_ = {};
            halfmoveClock_ = 0;
            fullmoveNumber_ = 1;
            history_.clear();
            ClearOptionalDrawState();
            gameOver_ = false;

            // The image itself does not encode side-to-move. Try both sides against
            // the first completed transition and keep the side producing the best
            // legal board match. White remains the fallback for a one-frame GIF.
            int bestWhiteMismatch = 65;
            int bestBlackMismatch = 65;
            const Board inferenceBoard = board_;
            const CastlingRights inferenceCastling = castlingRights_;
            const size_t probeCount = std::min<size_t>(frames.size(), 16);
            for (size_t probe = 1; probe < probeCount; ++probe)
            {
                const GifObservedBoard observed = ExtractGifObservedBoard(frames[probe], boardRect, whiteAtBottom);
                if (GifObservationMismatch(inferenceBoard, observed) == 0)
                    continue;

                board_ = inferenceBoard;
                castlingRights_ = inferenceCastling;
                currentTurn_ = PieceColor::White;
                bestWhiteMismatch = std::min(bestWhiteMismatch, BestGifTransitionMismatch(observed, nullptr));
                board_ = inferenceBoard;
                castlingRights_ = inferenceCastling;
                currentTurn_ = PieceColor::Black;
                bestBlackMismatch = std::min(bestBlackMismatch, BestGifTransitionMismatch(observed, nullptr));
                if ((bestWhiteMismatch == 0 && bestBlackMismatch > 0) ||
                    (bestBlackMismatch == 0 && bestWhiteMismatch > 0))
                {
                    break;
                }
            }
            board_ = inferenceBoard;
            castlingRights_ = inferenceCastling;
            currentTurn_ = bestBlackMismatch < bestWhiteMismatch ? PieceColor::Black : PieceColor::White;
            initialBoard_ = board_;
            viewedBoard_ = board_;
        }
        else
        {
            const GifObservedBoard firstWhiteBottom = ExtractGifObservedBoard(frames.front(), boardRect, true);
            const GifObservedBoard firstBlackBottom = ExtractGifObservedBoard(frames.front(), boardRect, false);
            const int whiteBottomMismatch = BestGifTransitionMismatch(firstWhiteBottom, nullptr);
            const int blackBottomMismatch = BestGifTransitionMismatch(firstBlackBottom, nullptr);
            whiteAtBottom = whiteBottomMismatch <= blackBottomMismatch;
        }

        bool sawRecognizedBoard = false;
        bool haveLastObservation = false;
        GifObservedBoard lastObservation{};

        for (const GifDecodedFrame& frame : frames)
        {
            if (frame.width != frames.front().width || frame.height != frames.front().height)
                continue;

            const GifObservedBoard observed = ExtractGifObservedBoard(frame, boardRect, whiteAtBottom);
            if (haveLastObservation && GifObservedBoardsEqual(observed, lastObservation))
                continue;
            lastObservation = observed;
            haveLastObservation = true;

            const int currentMismatch = GifObservationMismatch(board_, observed);
            if (currentMismatch == 0)
            {
                sawRecognizedBoard = true;
                continue;
            }

            Move transition;
            const int bestMismatch = BestGifTransitionMismatch(observed, &transition);
            if (bestMismatch == 0 && transition.from.valid() && transition.to.valid())
            {
                MakeMove(transition);
                ++loadedPly;
                sawRecognizedBoard = true;
            }
            // Frames during Chess.com piece animation generally do not correspond
            // to a legal completed position. Ignore them until a stable frame does.
        }

        if (!sawRecognizedBoard)
        {
            restoreSavedState();
            errorText = L"No legal chess positions could be reconstructed from the GIF";
            return false;
        }

        boardEditedPosition_ = false;
        viewedPly_ = -1;
        viewedBoard_ = board_;
        ClearSelection();
        ClearLiveMoveBadge();
        UpdateMoveNavButtons();
        UpdateGameStatus();
        RebuildMoveQualityStats();
        InvalidateRect(hwnd_, nullptr, FALSE);

        if (WantsMoveReviewAnalysis())
        {
            ++positionAnalysisToken_;
            AnalyzeAllUnanalyzedMoves();
        }
        else
        {
            StartPositionAnalysis(BuildFen());
        }
        MaybeStartEngineMove();
        return true;
    }

    void LoadGifFromFileDialog()
    {
        wchar_t path[MAX_PATH]{};
        OPENFILENAMEW ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd_;
        ofn.lpstrFilter = L"GIF files (*.gif)\0*.gif\0All files (*.*)\0*.*\0";
        ofn.lpstrFile = path;
        ofn.nMaxFile = MAX_PATH;
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
        ofn.lpstrDefExt = L"gif";

        if (!GetOpenFileNameW(&ofn))
            return;

        std::vector<GifDecodedFrame> frames;
        std::string embeddedPgn;
        HCURSOR previousCursor = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
        const bool decoded = DecodeGifFrames(path, frames, embeddedPgn);
        SetCursor(previousCursor);

        if (!decoded)
        {
            engineStatusText_ = L"Could not decode GIF";
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        if (!TrimAscii(embeddedPgn).empty())
        {
            LoadPgnText(embeddedPgn);
            engineStatusText_ = L"Loaded GIF using embedded DirectXChess PGN: " + std::to_wstring(history_.size()) + L" ply";
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        int loadedPly = 0;
        std::wstring errorText;
        bool usedLegacyDirectXChess = false;
        previousCursor = SetCursor(LoadCursorW(nullptr, IDC_WAIT));
        const bool loaded = LoadGifVisualFrames(frames, loadedPly, errorText, usedLegacyDirectXChess);
        SetCursor(previousCursor);

        if (loaded)
        {
            engineStatusText_ = usedLegacyDirectXChess
                ? L"Loaded legacy DirectXChess GIF visually: " + std::to_wstring(loadedPly) + L" ply"
                : L"Loaded GIF visually: " + std::to_wstring(loadedPly) + L" ply";
        }
        else
            engineStatusText_ = L"GIF import failed: " + errorText;
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    void LoadPgnFromFileDialog()
    {
        wchar_t path[MAX_PATH]{};
        OPENFILENAMEW ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd_;
        ofn.lpstrFilter = L"PGN files (*.pgn)\0*.pgn\0All files (*.*)\0*.*\0";
        ofn.lpstrFile = path;
        ofn.nMaxFile = MAX_PATH;
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

        if (!GetOpenFileNameW(&ofn))
            return;

        FILE* file = nullptr;
        _wfopen_s(&file, path, L"rb");
        if (!file)
        {
            engineStatusText_ = L"Could not open PGN";
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        fseek(file, 0, SEEK_END);
        const long size = ftell(file);
        fseek(file, 0, SEEK_SET);
        std::string text;
        if (size > 0)
        {
            text.resize(static_cast<size_t>(size));
            fread(text.data(), 1, text.size(), file);
        }
        fclose(file);
        LoadPgnText(text);
    }

    static std::vector<std::string> TokenizePgnMoves(const std::string& pgn)
    {
        std::string cleaned;
        cleaned.reserve(pgn.size());
        bool inTag = false;
        bool inBraceComment = false;
        bool inSemicolonComment = false;
        int variationDepth = 0;

        for (char ch : pgn)
        {
            if (inSemicolonComment)
            {
                if (ch == '\n')
                    inSemicolonComment = false;
                continue;
            }
            if (inBraceComment)
            {
                if (ch == '}')
                    inBraceComment = false;
                continue;
            }
            if (inTag)
            {
                if (ch == ']')
                    inTag = false;
                continue;
            }
            if (variationDepth > 0)
            {
                if (ch == '(')
                    ++variationDepth;
                else if (ch == ')')
                    --variationDepth;
                continue;
            }

            if (ch == '[') { inTag = true; continue; }
            if (ch == '{') { inBraceComment = true; continue; }
            if (ch == ';') { inSemicolonComment = true; continue; }
            if (ch == '(') { variationDepth = 1; continue; }
            if (ch == '\r' || ch == '\n' || ch == '\t')
                cleaned.push_back(' ');
            else
                cleaned.push_back(ch);
        }

        std::vector<std::string> tokens;
        std::istringstream ss(cleaned);
        std::string token;
        while (ss >> token)
        {
            if (token.empty())
                continue;
            if (token == "1-0" || token == "0-1" || token == "1/2-1/2" || token == "*")
                break;
            if (token[0] == '$')
                continue;
            const size_t dot = token.find('.');
            if (dot != std::string::npos)
            {
                if (dot + 1 >= token.size())
                    continue;
                token = token.substr(dot + 1);
                if (token.empty() || token.find_first_not_of('.') == std::string::npos)
                    continue;
            }
            if (token == "e.p." || token == "ep" || token == "e.p")
                continue;
            tokens.push_back(token);
        }
        return tokens;
    }

    bool LoadRemoteMoveListText(const std::string& movesText, const std::string& expectedFen, int& loaded, std::wstring& errorText)
    {
        const std::vector<std::string> tokens = TokenizePgnMoves(movesText);
        loaded = 0;
        if (tokens.empty())
        {
            errorText = L"empty website move list";
            return false;
        }

        // Build the website move list transactionally. If parsing/validation
        // fails, restore the exact previous native state; never leave the board
        // partially reset or partially replayed.
        const Board savedBoard = board_;
        const Board savedInitialBoard = initialBoard_;
        const Board savedViewedBoard = viewedBoard_;
        const int savedViewedPly = viewedPly_;
        const PieceColor savedTurn = currentTurn_;
        const CastlingRights savedCastling = castlingRights_;
        const Square savedEnPassant = enPassantTarget_;
        const int savedHalfmove = halfmoveClock_;
        const int savedFullmove = fullmoveNumber_;
        const bool savedGameOver = gameOver_;
        const bool savedDrawByRepetition = drawByRepetition_;
        const bool savedDrawByLoneKnight = drawByLoneKnight_;
        const int savedRepetitionDrawCount = repetitionDrawCount_;
        const bool savedBoardEdited = boardEditedPosition_;
        const std::vector<MoveRecord> savedHistory = history_;
        const std::wstring savedLastMoveQuality = lastMoveQualityText_;
        const Square savedLastMoveBadgeSquare = lastMoveBadgeSquare_;
        const MoveQualityKind savedLastMoveKind = lastMoveQualityKind_;
        const bool savedLastMoveTop = lastMoveWasEngineTopChoice_;

        auto restoreSavedState = [&]() {
            board_ = savedBoard;
            initialBoard_ = savedInitialBoard;
            viewedBoard_ = savedViewedBoard;
            viewedPly_ = savedViewedPly;
            currentTurn_ = savedTurn;
            castlingRights_ = savedCastling;
            enPassantTarget_ = savedEnPassant;
            halfmoveClock_ = savedHalfmove;
            fullmoveNumber_ = savedFullmove;
            gameOver_ = savedGameOver;
            drawByRepetition_ = savedDrawByRepetition;
            drawByLoneKnight_ = savedDrawByLoneKnight;
            repetitionDrawCount_ = savedRepetitionDrawCount;
            boardEditedPosition_ = savedBoardEdited;
            history_ = savedHistory;
            lastMoveQualityText_ = savedLastMoveQuality;
            lastMoveBadgeSquare_ = savedLastMoveBadgeSquare;
            lastMoveQualityKind_ = savedLastMoveKind;
            lastMoveWasEngineTopChoice_ = savedLastMoveTop;
            UpdateMoveNavButtons();
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            };

        ResetBoard();

        for (const std::string& token : tokens)
        {
            Move move;
            if (!FindLegalMoveFromSan(token, move))
            {
                errorText = L"website move list stopped at token: ";
                errorText += Utf8ToWide(token);
                restoreSavedState();
                return false;
            }

            MakeMove(move);
            ++loaded;
        }

        if (!expectedFen.empty())
        {
            const std::string expectedKey = FenBoardAndSideKey(expectedFen);
            const std::string actualKey = FenBoardAndSideKey(BuildFen());
            if (!expectedKey.empty() && !actualKey.empty() && expectedKey != actualKey)
            {
                errorText = L"website move list did not match browser board";
                restoreSavedState();
                return false;
            }
        }

        boardEditedPosition_ = false;
        viewedPly_ = -1;
        viewedBoard_ = board_;
        ClearSelection();
        ClearLiveMoveBadge();
        ClearRemoteMoveInFlight();
        UpdateMoveNavButtons();
        UpdateGameStatus();
        RebuildMoveQualityStats();
        InvalidateRect(hwnd_, nullptr, FALSE);

        if (RemoteShouldEvaluate() && !ShouldReuseRemoteEngineMoveSearchForEval())
            StartPositionAnalysis(BuildFen());

        MaybeStartEngineMove();
        return true;
    }

    void LoadPgnText(const std::string& pgn)
    {
        const std::vector<std::string> tokens = TokenizePgnMoves(pgn);
        const std::string customStartFen = PgnCustomStartFen(pgn);
        const bool hasCustomStart = !customStartFen.empty() && !IsNormalPgnStartFen(customStartFen);

        if (!customStartFen.empty())
        {
            if (!SetCurrentBoardFromFen(customStartFen, true))
            {
                engineStatusText_ = L"PGN custom start/FEN was invalid; loading from normal start instead.";
                ResetBoard();
            }
        }
        else
        {
            ResetBoard();
        }

        int loaded = 0;
        for (const std::string& token : tokens)
        {
            Move move;
            if (!FindLegalMoveFromSan(token, move))
            {
                std::wstring bad = Utf8ToWide(token);
                engineStatusText_ = L"PGN load stopped at move token: " + bad;
                if (hasCustomStart)
                    engineStatusText_ += L" from [Custom] start";
                break;
            }
            MakeMove(move);
            ++loaded;
        }

        if (loaded == static_cast<int>(tokens.size()))
        {
            engineStatusText_ = hasCustomStart ? L"Loaded PGN [Custom]: " : L"Loaded PGN: ";
            engineStatusText_ += std::to_wstring(loaded);
            engineStatusText_ += L" ply";
        }

        boardEditedPosition_ = false;
        viewedPly_ = -1;
        viewedBoard_ = board_;
        ClearSelection();
        ClearLiveMoveBadge();
        UpdateMoveNavButtons();
        UpdateGameStatus();
        RebuildMoveQualityStats();
        InvalidateRect(hwnd_, nullptr, FALSE);
        if (WantsMoveReviewAnalysis())
        {
            // Full move review analyzes the same positions used for the live eval bar,
            // so do not also start a separate current-position analysis of the final FEN.
            ++positionAnalysisToken_;
            AnalyzeAllUnanalyzedMoves();
        }
        else
        {
            StartPositionAnalysis(BuildFen());
        }
        MaybeStartEngineMove();
    }

    bool LastMoveWasOpponentCaptureOfCurrentSide(Square* capturedSquare = nullptr) const
    {
        if (history_.empty())
            return false;

        const MoveRecord& last = history_.back();
        if (last.mover != Opponent(currentTurn_))
            return false;
        if (last.uci.size() < 4)
            return false;

        Board before{};
        PieceColor beforeTurn = PieceColor::White;
        Square ep{};
        if (!ChesskitParseFenBoard(last.beforeFen, before, beforeTurn, ep))
            return false;

        const Square from = UciToSquare(last.uci, 0);
        const Square to = UciToSquare(last.uci, 2);
        if (!from.valid() || !to.valid())
            return false;

        const Piece moving = before[from.row][from.col];
        if (moving.type == PieceType::None || moving.color != last.mover)
            return false;

        Piece captured = before[to.row][to.col];
        if (moving.type == PieceType::Pawn && to == ep && from.col != to.col && captured.type == PieceType::None)
            captured = before[from.row][to.col];

        if (captured.type == PieceType::None || captured.color != currentTurn_)
            return false;

        if (capturedSquare)
            *capturedSquare = to;
        return true;
    }

    static bool UciMoveEndsOnSquare(const std::string& uci, Square square)
    {
        if (uci.size() < 4 || !square.valid())
            return false;
        const Square to = UciToSquare(uci, 2);
        return to.valid() && to == square;
    }

    static bool UciMoveIsPromotion(const std::string& uci)
    {
        if (uci.size() < 5)
            return false;

        const char promo = static_cast<char>(std::tolower(static_cast<unsigned char>(uci[4])));
        return promo == 'q' || promo == 'r' || promo == 'b' || promo == 'n';
    }

    static bool PvContainsPromotionWithinPlies(const std::string& pv, int maxPlies)
    {
        if (maxPlies <= 0)
            return false;

        std::istringstream stream(pv);
        std::string move;
        int plies = 0;
        while (plies < maxPlies && stream >> move)
        {
            ++plies;
            if (UciMoveIsPromotion(move))
                return true;
        }

        return false;
    }

    static bool InstantProbeMainLineHasMate(const StockfishSearchResult& probe)
    {
        if (probe.hasMate)
            return true;
        return !probe.lines.empty() && probe.lines.front().hasMate;
    }

    static bool InstantProbeMainLineHasPromotion(const StockfishSearchResult& probe)
    {
        std::string first = probe.bestMove;
        if (!probe.lines.empty())
        {
            const std::string pvFirst = FirstMoveFromPv(probe.lines.front().pv);
            if (!pvFirst.empty())
                first = pvFirst;
        }

        return UciMoveIsPromotion(first) ||
            (!probe.lines.empty() && PvContainsPromotionWithinPlies(probe.lines.front().pv, 8));
    }

    void MaybeStartEngineMove()
    {
        if (maybeStartEngineMoveActive_)
        {
            ScheduleMaybeStartEngineMove();
            return;
        }

        struct StartGuard
        {
            bool& flag;
            explicit StartGuard(bool& f) : flag(f) { flag = true; }
            ~StartGuard() { flag = false; }
        } guard(maybeStartEngineMoveActive_);

        if (appMode_ == AppMode::AnalyzePosition || appMode_ == AppMode::NoOperation)
            return;
        UpdateGameClockFromTick();
        if (gameOver_ || engineThinking_)
            return;
        if (IsGameClockExpired())
        {
            engineStatusText_ = currentTurn_ == PieceColor::White
                ? L"White ran out of time."
                : L"Black ran out of time.";
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        int slot = 1;
        if (appMode_ == AppMode::PlayStockfish)
        {
            if (currentTurn_ != engineColor_)
                return;
            slot = 1;
        }
        else if (appMode_ == AppMode::RemotePlay)
        {
            if (!IsRemotePlayAsEngineEnabled() || currentTurn_ != playerColor_)
                return;
            if (remoteLastClickFailureBlocked_)
            {
                engineStatusText_ = L"Remote Play: last browser click failed; waiting for a new website move or Remote Play restart.";
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }
            if (!IsRemoteExtensionReady())
            {
                engineStatusText_ = L"Remote Play: engine is waiting for extension init and /poll connection.";
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }
            if (HasRemoteMoveInFlight())
            {
                if (IsRemoteMoveInFlightStale())
                {
                    ClearRemoteMoveInFlight();
                    engineStatusText_ = L"Remote Play: stale pending move cleared before engine move.";
                }
                else
                {
                    engineStatusText_ = L"Remote Play: engine is waiting for extension to apply previous move.";
                    UpdateGameStatus();
                    InvalidateRect(hwnd_, nullptr, FALSE);
                    return;
                }
            }

            // Remote Play "Play as Engine" always uses the selected primary engine.
            slot = 1;
        }
        else if (appMode_ == AppMode::EngineVsEngine)
        {
            slot = EngineSlotForSide(currentTurn_);
        }

        StockfishEngine* searchEngine = slot == 2 ? &secondaryEngine_ : &engine_;
        const bool ready = slot == 2 ? secondaryEngineReady_ : engineReady_;
        if (!ready || !searchEngine->IsRunning())
        {
            engineStatusText_ = slot == 2 ? L"Secondary engine is not ready." : L"Primary engine is not ready.";
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        const std::string fen = BuildFen();
        const EngineSettings settings = slot == 2 ? ReadSecondaryEngineSettings() : ReadPrimaryEngineSettings();
        EngineSettings instantProbeSettings = ReadSecondaryEngineSettings();
        instantProbeSettings.maximumStrength = true;
        instantProbeSettings.depth = 8;
        instantProbeSettings.clockEnabled = false;
        instantProbeSettings.humanClockEnabled = false;
        instantProbeSettings.humanMove = false;
        instantProbeSettings.humanTime = false;
        instantProbeSettings.instantReply = false;
        instantProbeSettings.randomizeLines = false;
        instantProbeSettings.randomizeLineCount = 1;

        Board instantReplyBoard{};
        PieceColor instantReplyTurn = PieceColor::None;
        Square instantReplyEp{};
        const bool instantReplyBoardParsed = ChesskitParseFenBoard(fen, instantReplyBoard, instantReplyTurn, instantReplyEp);
        const bool instantReplyPositionInCheck = instantReplyBoardParsed && IsKingInCheck(instantReplyBoard, instantReplyTurn);

        Square instantReplyTarget{};
        const bool instantRecaptureEnabled = settings.instantReply && settings.instantReplyConditions[kInstantReplyConditionRecapture];
        const bool instantMateEnabled = settings.instantReply && settings.instantReplyConditions[kInstantReplyConditionMate];
        const bool instantPromotionEnabled = settings.instantReply && settings.instantReplyConditions[kInstantReplyConditionPromotion];
        const bool instantReplyRecaptureCandidate = instantRecaptureEnabled && LastMoveWasOpponentCaptureOfCurrentSide(&instantReplyTarget);
        const bool instantProbeHasEnabledCheck = instantRecaptureEnabled || instantMateEnabled || instantPromotionEnabled;
        const bool instantProbeAvailable = settings.instantReply && instantProbeHasEnabledCheck && secondaryEngineReady_ && secondaryEngine_.IsRunning();
        const unsigned int token = ++engineSearchToken_;

        engineThinking_ = true;
        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);

        int moveMultiPv = 1;
        if (appMode_ == AppMode::RemotePlay && RemoteShouldEvaluate())
            moveMultiPv = AnalysisLineCount();
        if (settings.randomizeLines && settings.randomizeLineCount > 1)
            moveMultiPv = std::max(moveMultiPv, ClampInt(settings.randomizeLineCount, 1, 256));
        else if (slot == 1 && (settings.humanMove || settings.humanTime))
            moveMultiPv = HumanMultiPvForElo(settings.humanElo);

        std::thread([this, fen, settings, instantProbeSettings, token, searchEngine, slot, moveMultiPv, instantProbeAvailable, instantReplyRecaptureCandidate, instantReplyTarget, instantReplyBoard, instantReplyTurn, instantReplyPositionInCheck]() {
            StockfishSearchResult search;
            bool instantReplyUsed = false;
            bool instantProbeSkipHumanTime = false;
            std::string instantProbeSkipReason;
            DWORD instantProbeElapsedMs = 0;
            if (instantProbeAvailable)
            {
                const int quickTimeoutMs = instantProbeSettings.timeoutMs <= 0 ? 0 : std::max(1000, instantProbeSettings.timeoutMs);
                StockfishSearchResult quick = secondaryEngine_.GetBestMove(
                    fen,
                    true,
                    instantProbeSettings.elo,
                    8,
                    1,
                    quickTimeoutMs,
                    instantProbeSettings.threads,
                    false,
                    0,
                    0,
                    instantProbeSettings.eloOptionName);
                instantProbeElapsedMs = quick.elapsedMs;

                if (!quick.engineError && !quick.timedOut && !quick.abandoned)
                {
                    const bool instantRecaptureLandsOnTarget =
                        instantReplyRecaptureCandidate && UciMoveEndsOnSquare(quick.bestMove, instantReplyTarget);
                    const bool instantRecaptureGivesCheck =
                        instantRecaptureLandsOnTarget &&
                        settings.instantReplyConditions[kInstantReplyConditionBlockGivesCheck] &&
                        HumanMoveGivesCheckCheap(instantReplyBoard, instantReplyTurn, quick.bestMove);
                    const bool instantRecaptureBlockedByCheck =
                        instantRecaptureLandsOnTarget &&
                        ((settings.instantReplyConditions[kInstantReplyConditionBlockInCheck] && instantReplyPositionInCheck) || instantRecaptureGivesCheck);

                    if (instantRecaptureLandsOnTarget && !instantRecaptureBlockedByCheck)
                    {
                        search = quick;
                        search.instantReply = true;
                        search.humanDelayMs = 0;
                        search.humanDelayTargetMs = 0;
                        search.humanDelayBucket = "A instant secondary depth 8 recapture";
                        instantReplyUsed = true;
                    }
                    else if (settings.instantReplyConditions[kInstantReplyConditionMate] && InstantProbeMainLineHasMate(quick))
                    {
                        instantProbeSkipHumanTime = true;
                        instantProbeSkipReason = "HT skipped instant secondary depth 8 mate";
                    }
                    else if (settings.instantReplyConditions[kInstantReplyConditionPromotion] && InstantProbeMainLineHasPromotion(quick))
                    {
                        instantProbeSkipHumanTime = true;
                        instantProbeSkipReason = "HT skipped instant secondary depth 8 promotion";
                    }
                }
            }
            if (!instantReplyUsed)
                search = SearchBestMoveWithPolicy(searchEngine, fen, settings, moveMultiPv);

            if (!instantReplyUsed && instantProbeSkipHumanTime)
            {
                search.instantReply = true;
                search.humanDelayMs = 0;
                search.humanDelayTargetMs = 0;
                search.humanDelayBucket = instantProbeSkipReason;
            }

            if (search.humanDelayMs > 0)
            {
                const int targetDelayMs = search.humanDelayMs;
                const unsigned long long combinedElapsedMs =
                    static_cast<unsigned long long>(search.elapsedMs) + static_cast<unsigned long long>(instantProbeElapsedMs);
                const int elapsedMs = combinedElapsedMs > 2147483647ULL ? 2147483647 : static_cast<int>(combinedElapsedMs);
                const int waitMs = std::max(0, targetDelayMs - elapsedMs);
                search.humanDelayTargetMs = targetDelayMs;
                search.humanDelayMs = waitMs;
                if (waitMs > 0 && !closing_.load())
                    Sleep(static_cast<DWORD>(waitMs));
            }

            int extraMoveDelayMs = 0;
            if (settings.moveDelayMs >= 500 &&
                !search.bestMove.empty() &&
                !search.engineError &&
                !search.timedOut &&
                !search.abandoned)
            {
                const int low = std::max(0, settings.moveDelayMs - 500);
                const int high = settings.moveDelayMs + 500;
                std::mt19937 delayRng(HumanRandomSeed() ^ 0x6D764465u);
                std::uniform_int_distribution<int> delayDist(low, high);
                extraMoveDelayMs = delayDist(delayRng);
                if (extraMoveDelayMs > 0 && !closing_.load())
                    Sleep(static_cast<DWORD>(extraMoveDelayMs));
            }

            if (!instantReplyUsed && instantProbeElapsedMs > 0)
            {
                const unsigned long long shownElapsed =
                    static_cast<unsigned long long>(search.elapsedMs) + static_cast<unsigned long long>(instantProbeElapsedMs);
                search.elapsedMs = shownElapsed > 0xFFFFFFFFULL ? 0xFFFFFFFFu : static_cast<DWORD>(shownElapsed);
            }

            EngineReply* reply = new EngineReply{};
            reply->uciMove = search.bestMove;
            reply->token = token;
            reply->engineSlot = slot;
            reply->reachedDepth = search.reachedDepth;
            reply->requestedDepth = search.requestedDepth;
            reply->requestedElo = search.requestedElo;
            reply->hasScore = search.hasScore;
            reply->whiteScoreCp = search.whiteScoreCp;
            reply->hasMate = search.hasMate;
            reply->whiteMate = search.whiteMate;
            reply->pv = search.pv;
            reply->lines = search.lines;
            reply->nodes = search.nodes;
            reply->nps = search.nps;
            reply->elapsedMs = search.elapsedMs;
            reply->maximumStrength = search.maximumStrength;
            reply->engineError = search.engineError;
            reply->engineRecovered = search.recoveredAfterError;
            reply->timedOut = search.timedOut;
            reply->abandoned = search.abandoned;
            reply->retryAttempts = search.retryAttempts;
            reply->engineErrorText = Utf8ToWide(search.errorLine);
            reply->humanMoveSelected = search.humanMoveSelected;
            reply->humanTargetElo = search.humanTargetElo;
            reply->humanMultiPv = search.humanMultiPv;
            reply->humanDelayMs = search.humanDelayMs;
            reply->humanDelayTargetMs = search.humanDelayTargetMs;
            reply->extraMoveDelayMs = extraMoveDelayMs;
            reply->instantReply = search.instantReply;
            reply->humanDelayBucket = search.humanDelayBucket;
            reply->randomizeMoveSelected = search.randomizeMoveSelected;
            reply->randomizeChosenLine = search.randomizeChosenLine;
            reply->engineRawBestMove = search.engineRawBestMove;

            if (!closing_.load())
                PostMessageW(hwnd_, WM_STOCKFISH_MOVE, 0, reinterpret_cast<LPARAM>(reply));
            else
                delete reply;
            }).detach();
    }

    bool ApplyRemoteEngineMoveSearchToCurrentAnalysis(const EngineReply* reply)
    {
        if (!reply || appMode_ != AppMode::RemotePlay || !RemoteShouldEvaluate())
            return false;

        bool hasEval = reply->hasScore;
        bool hasMate = reply->hasMate;
        int whiteMate = reply->whiteMate;
        int whiteScoreCp = reply->whiteScoreCp;
        int reachedDepth = reply->reachedDepth;

        // Some engines/search modes fill MultiPV line scores before/without
        // setting the aggregate hasScore fields. In Remote Play, use the best
        // scored PV line as the eval-bar source instead of leaving the bar stale.
        if (!hasEval)
        {
            for (const StockfishSearchLine& line : reply->lines)
            {
                if (line.pv.empty())
                    continue;

                hasEval = true;
                hasMate = line.hasMate;
                whiteMate = line.whiteMate;
                whiteScoreCp = line.whiteScoreCp;
                reachedDepth = std::max(reachedDepth, line.reachedDepth);
                break;
            }
        }

        evalValid_ = hasEval;
        if (hasEval)
        {
            evalWhiteCp_ = whiteScoreCp;
            evalHasMate_ = hasMate;
            evalWhiteMate_ = whiteMate;
            evalText_ = FormatSearchEvalText(true, hasMate, whiteMate, whiteScoreCp);
        }
        else
        {
            evalText_ = L"...";
        }

        analysisLineTexts_.clear();
        analysisLinePvs_.clear();

        const int maxLines = AnalysisLineCount();
        for (const StockfishSearchLine& line : reply->lines)
        {
            if (line.pv.empty())
                continue;

            analysisLineTexts_.push_back(FormatAnalysisLineText(line));
            analysisLinePvs_.push_back(line.pv);
            if (static_cast<int>(analysisLineTexts_.size()) >= maxLines)
                break;
        }

        const std::string topMove = !reply->lines.empty() && !reply->lines[0].pv.empty()
            ? FirstMoveFromPv(reply->lines[0].pv)
            : reply->uciMove;

        analysisArrowFrom_ = {};
        analysisArrowTo_ = {};
        analysisWhiteArrowFrom_ = {};
        analysisWhiteArrowTo_ = {};
        analysisBlackArrowFrom_ = {};
        analysisBlackArrowTo_ = {};

        if (!topMove.empty())
        {
            analysisArrowFrom_ = UciToSquare(topMove, 0);
            analysisArrowTo_ = UciToSquare(topMove, 2);

            if (currentTurn_ == PieceColor::White)
            {
                analysisWhiteArrowFrom_ = analysisArrowFrom_;
                analysisWhiteArrowTo_ = analysisArrowTo_;
            }
            else if (currentTurn_ == PieceColor::Black)
            {
                analysisBlackArrowFrom_ = analysisArrowFrom_;
                analysisBlackArrowTo_ = analysisArrowTo_;
            }
        }

        std::wostringstream status;
        status << L"Remote Play eval updated from completed engine search";
        if (reachedDepth > 0)
            status << L" depth " << reachedDepth;
        if (reply->elapsedMs > 0)
            status << L" | " << reply->elapsedMs << L" ms";
        engineStatusText_ = status.str();

        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
        return true;
    }

    void MarkEngineMoveQualityFast(int historyIndex, const EngineReply* reply)
    {
        if (!reply || historyIndex < 0 || historyIndex >= static_cast<int>(history_.size()))
            return;

        MoveRecord& record = history_[static_cast<size_t>(historyIndex)];
        if (!record.to.valid())
            record.to = UciToSquare(record.uci, 2);

        if (reply->hasScore)
        {
            record.hasEval = true;
            record.evalWhiteCp = reply->whiteScoreCp;
            record.evalHasMate = reply->hasMate;
            record.evalWhiteMate = reply->whiteMate;
            record.evalDepth = std::max(record.evalDepth, reply->reachedDepth);
            record.evalText = FormatSearchEvalText(reply->hasScore, reply->hasMate, reply->whiteMate, reply->whiteScoreCp);
        }

        record.hasTopLines = false;
        record.topLineTexts.clear();
        record.topLinePvs.clear();
        record.bestMoveUci.clear();
        record.hasSuggestedArrow = false;
        record.suggestedArrowDepth = 0;
        record.suggestedArrowFrom = {};
        record.suggestedArrowTo = {};

        for (const StockfishSearchLine& line : reply->lines)
        {
            if (line.pv.empty())
                continue;

            record.topLineTexts.push_back(FormatAnalysisLineText(line));
            record.topLinePvs.push_back(line.pv);
            if (record.topLineTexts.size() >= 3)
                break;
        }

        if (!record.topLineTexts.empty())
        {
            record.hasTopLines = true;
            record.topLinesDepth = std::max(record.topLinesDepth, reply->reachedDepth);
        }

        const std::string topMove = !reply->lines.empty() ? FirstMoveFromPv(reply->lines[0].pv) : reply->uciMove;
        if (!topMove.empty())
            record.bestMoveUci = topMove;

        if (!topMove.empty() && topMove != record.uci)
        {
            record.hasSuggestedArrow = true;
            record.suggestedArrowDepth = std::max(record.suggestedArrowDepth, reply->reachedDepth);
            record.suggestedArrowFrom = UciToSquare(topMove, 0);
            record.suggestedArrowTo = UciToSquare(topMove, 2);
        }

        if (IsMoveByBookIndex(historyIndex))
        {
            record.qualityKind = MoveQualityKind::ByTheBook;
            record.engineTopMove = false;
            record.hasQualityMarker = true;
            record.qualityText = L"Opening";
        }
        else
        {
            bool engineTopMove = false;
            bool comparedAgainstSearchLines = false;
            int lossCp = 0;

            if (!topMove.empty())
            {
                engineTopMove = topMove == record.uci;
                comparedAgainstSearchLines = !reply->lines.empty() && !reply->lines[0].pv.empty();

                if (!engineTopMove && comparedAgainstSearchLines)
                {
                    const StockfishSearchLine& bestLine = reply->lines[0];
                    const int bestWhiteScore = ScoreForComparison(bestLine.hasMate, bestLine.whiteMate, bestLine.whiteScoreCp);
                    bool foundPlayedLine = false;
                    int playedWhiteScore = bestWhiteScore;

                    for (const StockfishSearchLine& line : reply->lines)
                    {
                        if (line.pv.empty() || FirstMoveFromPv(line.pv) != record.uci)
                            continue;

                        playedWhiteScore = ScoreForComparison(line.hasMate, line.whiteMate, line.whiteScoreCp);
                        foundPlayedLine = true;
                        break;
                    }

                    if (foundPlayedLine)
                    {
                        const int bestMoverScore = record.mover == PieceColor::White ? bestWhiteScore : -bestWhiteScore;
                        const int playedMoverScore = record.mover == PieceColor::White ? playedWhiteScore : -playedWhiteScore;
                        lossCp = std::max(0, bestMoverScore - playedMoverScore);
                    }
                    else if (!reply->maximumStrength)
                    {
                        // Limited-strength Stockfish can return a deliberately weaker move
                        // that is not inside the requested top lines. We avoid calling it
                        // a top engine move without doing an extra search.
                        comparedAgainstSearchLines = false;
                    }
                }
            }
            else if (reply->maximumStrength)
            {
                engineTopMove = true;
            }

            if (reply->maximumStrength && !comparedAgainstSearchLines)
            {
                engineTopMove = true;
                lossCp = 0;
            }

            if (comparedAgainstSearchLines || reply->maximumStrength)
            {
                MoveQualityResult quality{};
                quality.engineTopMove = engineTopMove;
                quality.lossCp = lossCp;
                quality.winPercentageLoss = ChesskitApproxWinPercentageLossFromCpLoss(lossCp);
                quality.kind = MoveQualityKindFromLoss(lossCp, engineTopMove);
                record.qualityKind = quality.kind;
                record.engineTopMove = quality.engineTopMove;
                record.qualityText = FormatMoveQualityText(quality);
                record.qualityText += L" | reused engine search";
            }
            else
            {
                record.qualityKind = MoveQualityKind::Good;
                record.engineTopMove = false;
                record.qualityText = L"Engine move (limited strength; enable Show top 3 lines to compare without an extra search)";
            }

            record.hasQualityMarker = record.qualityKind != MoveQualityKind::None && record.qualityKind != MoveQualityKind::AnalysisUnavailable;
        }

        RebuildMoveQualityStats();

        if (!IsViewingHistory() && historyIndex == static_cast<int>(history_.size()) - 1)
        {
            if (record.hasEval)
            {
                evalValid_ = true;
                evalWhiteCp_ = record.evalWhiteCp;
                evalHasMate_ = record.evalHasMate;
                evalWhiteMate_ = record.evalWhiteMate;
                evalText_ = record.evalText;
                if (record.evalDepth > 0)
                {
                    evalText_ += L" d";
                    evalText_ += std::to_wstring(record.evalDepth);
                }
            }

            lastMoveQualityText_ = record.qualityText;
            lastMoveBadgeSquare_ = record.to;
            lastMoveQualityKind_ = record.qualityKind;
            lastMoveWasEngineTopChoice_ = record.engineTopMove;
        }
    }

    void OnStockfishMove(const EngineReply* reply)
    {
        if (!reply || reply->token != engineSearchToken_)
            return;

        engineThinking_ = false;
        if (appMode_ != AppMode::PlayStockfish && appMode_ != AppMode::EngineVsEngine && appMode_ != AppMode::RemotePlay)
            return;

        if (appMode_ == AppMode::PlayStockfish)
        {
            if (gameOver_ || currentTurn_ != engineColor_ || reply->engineSlot != 1)
            {
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }
        }
        else if (appMode_ == AppMode::EngineVsEngine)
        {
            const int expectedSlot = EngineSlotForSide(currentTurn_);
            if (gameOver_ || reply->engineSlot != expectedSlot)
            {
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }
        }
        else if (appMode_ == AppMode::RemotePlay)
        {
            if (gameOver_ || currentTurn_ != playerColor_ || reply->engineSlot != 1 || !IsRemotePlayAsEngineEnabled())
            {
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }
        }

        if (reply->timedOut)
        {
            CancelPlayEngineNow(reply->engineErrorText.empty() ? L"engine timed out" : reply->engineErrorText);
            return;
        }

        if (reply->engineError)
        {
            if (!reply->engineRecovered)
            {
                if (reply->engineSlot == 2)
                    secondaryEngineReady_ = false;
                else
                    engineReady_ = false;
            }

            std::wstring message = reply->engineSlot == 2 ? L"Secondary Stockfish error detected: " : L"Primary Stockfish error detected: ";
            message += reply->engineErrorText.empty() ? L"(no details)" : reply->engineErrorText;
            message += L" | Stockfish rejected this position/command.";
            message += L" Engine process will be restarted and the board will be kept unchanged.";

            RestartEnginesAfterEngineProblemKeepingBoard(message);
            return;
        }

        if (appMode_ == AppMode::RemotePlay && IsRemotePlayAsEngineEnabled() && RemoteShouldEvaluate())
            ApplyRemoteEngineMoveSearchToCurrentAnalysis(reply);

        Move move;
        if (!reply->uciMove.empty() && FindLegalMoveFromUci(reply->uciMove, move))
        {
            const std::string remoteBeforeFen = appMode_ == AppMode::RemotePlay ? BuildFen() : std::string();
            if (appMode_ == AppMode::RemotePlay)
            {
                if (!IsRemoteExtensionReady() || !BeginRemoteLocalMove(reply->uciMove, remoteBeforeFen))
                {
                    engineStatusText_ = L"Remote Play: eval updated, but engine move is held because extension is not ready or previous move is still in flight.";
                    UpdateGameStatus();
                    InvalidateRect(hwnd_, nullptr, FALSE);
                    return;
                }
            }

            if (appMode_ == AppMode::RemotePlay && IsRemotePlayAsEngineEnabled())
            {
                // Do not MakeMove() locally in Remote Play. Queue the UCI move and
                // wait for the extension to confirm the browser actually applied it.
                // This prevents local currentTurn_ from desyncing or the piece
                // visually bouncing back inside the DirectX client.
                ClearSelection();
                engineStatusText_ = L"Remote Play engine move sent to extension; waiting for browser confirmation.";
                UpdateGameStatus();
                InvalidateRect(hwnd_, nullptr, FALSE);
                return;
            }

            const bool wasCapture = move.enPassant || board_[move.to.row][move.to.col].type != PieceType::None;
            MakeMove(move);
            if (appMode_ == AppMode::RemotePlay)
                MarkRemoteLocalMoveAppliedLocally(BuildFen());
            PlayMoveSound(wasCapture);
            const int historyIndex = static_cast<int>(history_.size()) - 1;

            // Reuse the search that selected the engine move. No extra before/after
            // grading search is launched for engine moves.
            MarkEngineMoveQualityFast(historyIndex, reply);

            ClearSelection();

            // In player-vs-engine mode, refresh the live position eval after the engine move.
            // Engine 1v1 skips this so the next move search is not blocked.
            if (appMode_ == AppMode::PlayStockfish)
                StartPositionAnalysis(BuildFen());
            else if (appMode_ == AppMode::RemotePlay)
            {
                // The primary engine's move was already placed into the one-move
                // Remote Play in-flight slot before MakeMove(). The extension must
                // confirm /moveApplied before another local/engine move can begin.
            }

            std::wstring moveText(reply->uciMove.begin(), reply->uciMove.end());
            engineStatusText_ = reply->engineSlot == 2 ? L"Secondary engine" : L"Primary engine";
            if (appMode_ == AppMode::EngineVsEngine)
            {
                engineStatusText_ += L" (";
                engineStatusText_ += EngineSideNameForSlot(reply->engineSlot);
                engineStatusText_ += L")";
            }
            else if (appMode_ == AppMode::RemotePlay)
            {
                engineStatusText_ += L" (Remote Play as your side)";
            }
            engineStatusText_ += L" played ";
            engineStatusText_ += moveText;
            if (reply->instantReply)
                engineStatusText_ += L" | Instant reply secondary depth 8";
            if (reply->randomizeMoveSelected)
            {
                engineStatusText_ += L" | Randomized line ";
                engineStatusText_ += std::to_wstring(reply->randomizeChosenLine);
            }
            if (reply->humanMoveSelected)
            {
                engineStatusText_ += L" | Human Elo ";
                engineStatusText_ += std::to_wstring(reply->humanTargetElo);
                engineStatusText_ += L" | spec lines ";
                engineStatusText_ += std::to_wstring(reply->humanMultiPv);
                if (!reply->engineRawBestMove.empty() && reply->engineRawBestMove != reply->uciMove)
                {
                    engineStatusText_ += L" | raw best ";
                    engineStatusText_ += Utf8ToWide(reply->engineRawBestMove);
                }
                if (!reply->humanDelayBucket.empty())
                {
                    engineStatusText_ += L" | ";
                    engineStatusText_ += Utf8ToWide(reply->humanDelayBucket);
                }
                if (reply->humanDelayTargetMs > 0)
                {
                    engineStatusText_ += L" | HT target ";
                    engineStatusText_ += std::to_wstring(reply->humanDelayTargetMs);
                    engineStatusText_ += L"ms";
                    engineStatusText_ += reply->humanDelayMs > 0 ? L" wait " : L" no wait ";
                    engineStatusText_ += std::to_wstring(reply->humanDelayMs);
                    engineStatusText_ += L"ms";
                }
            }
            if (reply->maximumStrength)
            {
                engineStatusText_ += L" | requested depth ";
                engineStatusText_ += std::to_wstring(reply->requestedDepth);
                engineStatusText_ += L" | reached depth ";
                engineStatusText_ += std::to_wstring(reply->reachedDepth);
            }
            else
            {
                engineStatusText_ += L" | Elo ";
                engineStatusText_ += std::to_wstring(reply->requestedElo);
            }

            engineStatusText_ += L" | ";
            engineStatusText_ += std::to_wstring(reply->elapsedMs);
            engineStatusText_ += L" ms";
            if (!reply->humanMoveSelected)
            {
                if (!reply->humanDelayBucket.empty())
                {
                    engineStatusText_ += L" | ";
                    engineStatusText_ += Utf8ToWide(reply->humanDelayBucket);
                }
                if (reply->humanDelayTargetMs > 0)
                {
                    engineStatusText_ += L" | HT target ";
                    engineStatusText_ += std::to_wstring(reply->humanDelayTargetMs);
                    engineStatusText_ += L"ms";
                    engineStatusText_ += reply->humanDelayMs > 0 ? L" wait " : L" no wait ";
                    engineStatusText_ += std::to_wstring(reply->humanDelayMs);
                    engineStatusText_ += L"ms";
                }
            }

            if (reply->extraMoveDelayMs > 0)
            {
                engineStatusText_ += L" | Delay ";
                engineStatusText_ += std::to_wstring(reply->extraMoveDelayMs);
                engineStatusText_ += L"ms";
            }

            if (reply->nodes > 0)
            {
                engineStatusText_ += L" | nodes ";
                engineStatusText_ += std::to_wstring(reply->nodes);
            }
        }
        else
        {
            engineStatusText_ = reply->engineSlot == 2
                ? L"Secondary engine returned no legal move, but no Stockfish error was detected. Board kept unchanged."
                : L"Primary engine returned no legal move, but no Stockfish error was detected. Board kept unchanged.";
            UpdateGameStatus();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return;
        }

        if (appMode_ == AppMode::PlayStockfish && TryApplyPendingPremove())
            return;

        UpdateGameStatus();
        InvalidateRect(hwnd_, nullptr, FALSE);
        ScheduleMaybeStartEngineMove();
    }

    static bool InBounds(int row, int col)
    {
        return row >= 0 && row < 8 && col >= 0 && col < 8;
    }

    static PieceColor Opponent(PieceColor color)
    {
        if (color == PieceColor::White)
            return PieceColor::Black;
        if (color == PieceColor::Black)
            return PieceColor::White;
        return PieceColor::None;
    }

    const wchar_t* PieceGlyph(const Piece& piece) const
    {
        if (piece.color == PieceColor::White)
        {
            switch (piece.type)
            {
            case PieceType::King:   return L"\u2654";
            case PieceType::Queen:  return L"\u2655";
            case PieceType::Rook:   return L"\u2656";
            case PieceType::Bishop: return L"\u2657";
            case PieceType::Knight: return L"\u2658";
            case PieceType::Pawn:   return L"\u2659";
            default: return nullptr;
            }
        }

        if (piece.color == PieceColor::Black)
        {
            switch (piece.type)
            {
            case PieceType::King:   return L"\u265A";
            case PieceType::Queen:  return L"\u265B";
            case PieceType::Rook:   return L"\u265C";
            case PieceType::Bishop: return L"\u265D";
            case PieceType::Knight: return L"\u265E";
            case PieceType::Pawn:   return L"\u265F";
            default: return nullptr;
            }
        }

        return nullptr;
    }

private:
    HINSTANCE instance_ = nullptr;
    HWND hwnd_ = nullptr;

    HWND primaryEngineLabel_ = nullptr;
    HWND primaryEngineCombo_ = nullptr;
    HWND eloLabel_ = nullptr;
    HWND eloEdit_ = nullptr;
    HWND maxStrengthCheck_ = nullptr;
    HWND depthLabel_ = nullptr;
    HWND depthEdit_ = nullptr;
    HWND depthDownButton_ = nullptr;
    HWND depthUpButton_ = nullptr;

    HWND secondaryEngineLabel_ = nullptr;
    HWND secondaryEngineCombo_ = nullptr;
    HWND secondaryEloLabel_ = nullptr;
    HWND secondaryEloEdit_ = nullptr;
    HWND secondaryMaxStrengthCheck_ = nullptr;
    HWND secondaryDepthLabel_ = nullptr;
    HWND secondaryDepthEdit_ = nullptr;
    HWND secondaryDepthDownButton_ = nullptr;
    HWND secondaryDepthUpButton_ = nullptr;
    HWND secondaryUseForAnalysisCheck_ = nullptr;

    HWND playWhiteRadio_ = nullptr;
    HWND playBlackRadio_ = nullptr;
    HWND loadPgnButton_ = nullptr;
    HWND loadGifButton_ = nullptr;
    HWND pastePgnButton_ = nullptr;
    HWND copyPgnButton_ = nullptr;
    HWND savePgnButton_ = nullptr;
    HWND exportGifButton_ = nullptr;
    HWND moveDelayLabel_ = nullptr;
    HWND moveDelayEdit_ = nullptr;
    HWND swapEngineSidesButton_ = nullptr;
    HWND soundToggleButton_ = nullptr;
    HWND humanMoveCheck_ = nullptr;
    HWND humanEloLabel_ = nullptr;
    HWND humanEloEdit_ = nullptr;
    HWND humanTimeCheck_ = nullptr;
    HWND instantReplyCheck_ = nullptr;
    HWND optionsPopup_ = nullptr;
    OptionsPopupKind optionsPopupKind_ = OptionsPopupKind::None;
    std::array<double, kHumanTimeBucketMultiplierCount> humanTimeBucketMultipliers_ = { 1.0, 1.0, 1.0, 1.0, 1.0 };
    std::array<double, kHumanTimeBucketMultiplierCount> humanTimeBucketMultiplierMaxes_ = { 0.0, 0.0, 0.0, 0.0, 0.0 };
    std::array<bool, kHumanTimeSkipCheckCount> humanTimeSkipChecks_ = { true, true, true, true, true, true, true };
    int humanTimeOpeningHalfMoveLimit_ = 6;
    int humanTimePieceCountSkipThreshold_ = 14;
    int humanTimeOwnClockSkipSeconds_ = 15;
    int humanTimeOpponentClockSkipSeconds_ = 15;
    std::array<bool, kInstantReplyConditionCount> instantReplyConditions_ = { true, true, true, true, true };
    std::array<HWND, kHumanTimeBucketMultiplierCount> humanTimeMultiplierEdits_{};
    std::array<HWND, kHumanTimeBucketMultiplierCount> humanTimeMultiplierMaxEdits_{};
    std::array<HWND, kHumanTimeThresholdEditCount> humanTimeThresholdEdits_{};
    std::array<HWND, kHumanTimeSkipCheckCount> humanTimeSkipChecksControls_{};
    std::array<HWND, kInstantReplyConditionCount> instantReplyConditionChecks_{};
    std::array<HWND, kGifExportSettingEditCount> gifExportSettingEdits_{};
    HWND gifExportUseAssetPiecesCheck_ = nullptr;
    HWND gifExportEvaluatePositionCheck_ = nullptr;
    HWND gifExportShowLinesCheck_ = nullptr;
    HWND gifExportEmbedPgnCheck_ = nullptr;
    HWND gifExportShowEloAccuracyCheck_ = nullptr;
    int gifExportWidth_ = 640;
    int gifExportHeight_ = 720;
    int gifExportMoveDelayMs_ = 650;
    int gifExportStartDelayMs_ = 1000;
    int gifExportFinalDelayMs_ = 1800;
    double gifExportBrilliantPauseMultiplier_ = 2.0;
    double gifExportBlunderPauseMultiplier_ = 1.0;
    bool gifExportUseAssetPieces_ = true;
    bool gifExportEvaluatePosition_ = false;
    bool gifExportShowLines_ = false;
    bool gifExportEmbedPgn_ = true;
    bool gifExportShowEloAccuracy_ = false;
    HWND humanDepthOffsetLabel_ = nullptr;
    HWND humanDepthOffsetEdit_ = nullptr;
    HWND humanDepthOffsetUpButton_ = nullptr;
    HWND humanDepthOffsetDownButton_ = nullptr;
    HWND modePlayStockfishRadio_ = nullptr;
    HWND modeAnalyzePositionRadio_ = nullptr;
    HWND modeEngineVsEngineRadio_ = nullptr;
    HWND modeRemotePlayRadio_ = nullptr;
    HWND modeNoOperationRadio_ = nullptr;
    HWND showLinesCheck_ = nullptr;
    HWND linesCountEdit_ = nullptr;
    HWND randomizeLinesCheck_ = nullptr;
    HWND evaluateMovesCheck_ = nullptr;
    HWND fullContinuousAnalysisCheck_ = nullptr;
    HWND fixedDepthAnalysisCheck_ = nullptr;
    HWND remoteEvalCheck_ = nullptr;
    HWND remotePlayAsEngineCheck_ = nullptr;
    HWND clockLabel_ = nullptr;
    HWND clockEdit_ = nullptr;
    HWND engineTimeoutLabel_ = nullptr;
    HWND engineTimeoutEdit_ = nullptr;
    HWND engineThreadsLabel_ = nullptr;
    HWND engineThreadsEdit_ = nullptr;
    HWND engineThreadsDownButton_ = nullptr;
    HWND engineThreadsUpButton_ = nullptr;
    HWND uciConfigSwitchButton_ = nullptr;
    HWND uciConfigSaveButton_ = nullptr;
    HWND uciConfigEdit_ = nullptr;
    HWND customPrimaryHeader_ = nullptr;
    HWND customSecondaryHeader_ = nullptr;
    HWND customPrimaryPanel_ = nullptr;
    HWND customSecondaryPanel_ = nullptr;
    HWND customPrimaryScroll_ = nullptr;
    HWND customSecondaryScroll_ = nullptr;
    HWND customOptionsDivider_ = nullptr;
    int primaryCustomOptionCount_ = 0;
    int secondaryCustomOptionCount_ = 0;
    int primaryCustomScrollOffset_ = 0;
    int secondaryCustomScrollOffset_ = 0;
    DWORD lastEngineSelectionRestartTick_ = 0;
    std::atomic<unsigned int> startupEngineLoadToken_{ 0 };
    std::atomic<unsigned int> startupEngineSlotToken_{ 0 };
    std::atomic<int> startupPendingEngineLoads_{ 0 };
    bool engineStartupLoading_ = false;
    bool startupDefaultEnginesStarted_ = false;
    bool startupLoadingSelectionRequested_ = false;
    std::wstring startupPendingPrimarySelectionPath_;
    std::wstring startupPendingSecondarySelectionPath_;
    std::array<HWND, kMaxCustomOptionInputs> primaryCustomOptionLabels_{};
    std::array<HWND, kMaxCustomOptionInputs> primaryCustomOptionEdits_{};
    std::array<HWND, kMaxCustomOptionInputs> secondaryCustomOptionLabels_{};
    std::array<HWND, kMaxCustomOptionInputs> secondaryCustomOptionEdits_{};
    std::array<HFONT, kCustomOptionLabelFontCount> customOptionLabelFonts_{};
    HWND drawsCheck_ = nullptr;
    HWND cancelAnalysisButton_ = nullptr;
    HWND cancelPlayEngineButton_ = nullptr;
    HWND firstMoveButton_ = nullptr;
    HWND prevMoveButton_ = nullptr;
    HWND nextMoveButton_ = nullptr;
    HWND lastMoveButton_ = nullptr;

    ComPtr<ID2D1Factory> d2dFactory_;
    ComPtr<IDWriteFactory> dwriteFactory_;
    ComPtr<IWICImagingFactory> wicFactory_;
    ComPtr<ID2D1HwndRenderTarget> renderTarget_;

    ComPtr<ID2D1SolidColorBrush> lightSquareBrush_;
    ComPtr<ID2D1SolidColorBrush> darkSquareBrush_;
    ComPtr<ID2D1SolidColorBrush> selectedBrush_;
    ComPtr<ID2D1SolidColorBrush> hoverBrush_;
    ComPtr<ID2D1SolidColorBrush> lastMoveHighlightBrush_;
    ComPtr<ID2D1SolidColorBrush> premoveHighlightBrush_;
    ComPtr<ID2D1SolidColorBrush> whitePieceBrush_;
    ComPtr<ID2D1SolidColorBrush> blackPieceBrush_;
    ComPtr<ID2D1SolidColorBrush> outlineBrush_;
    ComPtr<ID2D1SolidColorBrush> uiTextBrush_;
    ComPtr<ID2D1SolidColorBrush> backgroundBrush_;
    ComPtr<ID2D1SolidColorBrush> legalMoveBrush_;
    ComPtr<ID2D1SolidColorBrush> legalCaptureBrush_;
    ComPtr<ID2D1SolidColorBrush> checkBrush_;
    ComPtr<ID2D1SolidColorBrush> debugPanelBrush_;
    ComPtr<ID2D1SolidColorBrush> debugTextBrush_;
    ComPtr<ID2D1SolidColorBrush> evalWhiteBrush_;
    ComPtr<ID2D1SolidColorBrush> evalBlackBrush_;
    ComPtr<ID2D1SolidColorBrush> evalFrameBrush_;
    ComPtr<ID2D1SolidColorBrush> bestMoveArrowBrush_;
    ComPtr<ID2D1SolidColorBrush> evalLabelBackgroundBrush_;
    ComPtr<ID2D1SolidColorBrush> evalLabelTextBrush_;
    ComPtr<ID2D1SolidColorBrush> badgeFillBrush_;
    ComPtr<ID2D1SolidColorBrush> badgeTextLightBrush_;
    ComPtr<ID2D1SolidColorBrush> badgeTextDarkBrush_;

    ComPtr<ID2D1Bitmap> qualityIconBook_;
    ComPtr<ID2D1Bitmap> qualityIconBrilliant_;
    ComPtr<ID2D1Bitmap> qualityIconBest_;
    ComPtr<ID2D1Bitmap> qualityIconExcellent_;
    ComPtr<ID2D1Bitmap> qualityIconGreat_;
    ComPtr<ID2D1Bitmap> qualityIconGood_;
    ComPtr<ID2D1Bitmap> qualityIconInaccuracy_;
    ComPtr<ID2D1Bitmap> qualityIconMistake_;
    ComPtr<ID2D1Bitmap> qualityIconBlunder_;
    ComPtr<ID2D1Bitmap> qualityIconUnavailable_;

    ComPtr<ID2D1Bitmap> whiteKingIcon_;
    ComPtr<ID2D1Bitmap> whiteQueenIcon_;
    ComPtr<ID2D1Bitmap> whiteRookIcon_;
    ComPtr<ID2D1Bitmap> whiteBishopIcon_;
    ComPtr<ID2D1Bitmap> whiteKnightIcon_;
    ComPtr<ID2D1Bitmap> whitePawnIcon_;
    ComPtr<ID2D1Bitmap> blackKingIcon_;
    ComPtr<ID2D1Bitmap> blackQueenIcon_;
    ComPtr<ID2D1Bitmap> blackRookIcon_;
    ComPtr<ID2D1Bitmap> blackBishopIcon_;
    ComPtr<ID2D1Bitmap> blackKnightIcon_;
    ComPtr<ID2D1Bitmap> blackPawnIcon_;

    GifPieceSprite whiteKingGifSprite_;
    GifPieceSprite whiteQueenGifSprite_;
    GifPieceSprite whiteRookGifSprite_;
    GifPieceSprite whiteBishopGifSprite_;
    GifPieceSprite whiteKnightGifSprite_;
    GifPieceSprite whitePawnGifSprite_;
    GifPieceSprite blackKingGifSprite_;
    GifPieceSprite blackQueenGifSprite_;
    GifPieceSprite blackRookGifSprite_;
    GifPieceSprite blackBishopGifSprite_;
    GifPieceSprite blackKnightGifSprite_;
    GifPieceSprite blackPawnGifSprite_;

    GifPieceSprite qualityBookGifSprite_;
    GifPieceSprite qualityBrilliantGifSprite_;
    GifPieceSprite qualityBestGifSprite_;
    GifPieceSprite qualityExcellentGifSprite_;
    GifPieceSprite qualityGreatGifSprite_;
    GifPieceSprite qualityGoodGifSprite_;
    GifPieceSprite qualityInaccuracyGifSprite_;
    GifPieceSprite qualityMistakeGifSprite_;
    GifPieceSprite qualityBlunderGifSprite_;
    GifPieceSprite qualityUnavailableGifSprite_;

    int whiteQualityCounts_[kMoveQualityCount]{};
    int blackQualityCounts_[kMoveQualityCount]{};

    bool gameAccuracyReady_ = false;
    double whiteAccuracyPercent_ = 0.0;
    double blackAccuracyPercent_ = 0.0;
    int whiteEstimatedElo_ = 0;
    int blackEstimatedElo_ = 0;
    double whiteAverageLossCp_ = 0.0;
    double blackAverageLossCp_ = 0.0;

    bool pgnFirstPassActive_ = false;
    int pgnFirstPassDone_ = 0;
    int pgnFirstPassTotal_ = 0;
    bool pgnMoveAnalysisActive_ = false;
    bool pgnMoveAnalysisRestartPending_ = false;
    bool pgnMoveAnalysisActiveFullContinuous_ = false;
    int pgnMoveAnalysisActiveFocusedIndex_ = -1;
    int pgnMoveAnalysisActiveStartDepth_ = 0;
    int pgnMoveAnalysisActiveMaxDepth_ = 0;
    unsigned int pgnMoveAnalysisActiveToken_ = 0;
    bool pgnMoveAnalysisPendingFullContinuous_ = false;
    int pgnMoveAnalysisPendingFocusedIndex_ = -1;
    int pgnMoveAnalysisPendingStartDepth_ = 0;
    int pgnMoveAnalysisPendingMaxDepth_ = 0;
    std::string pgnWhiteName_;
    std::string pgnBlackName_;

    ComPtr<IDirectSound8> directSound_;
    CachedDirectSound moveSound_;
    CachedDirectSound captureSound_;

    Board board_{};
    Board initialBoard_{};
    Board viewedBoard_{};
    int viewedPly_ = -1;
    PieceColor currentTurn_ = PieceColor::White;
    CastlingRights castlingRights_{};
    Square enPassantTarget_{};
    Square selected_{};
    Square hover_{};
    Square boardEditDragFrom_{};
    bool boardEditDragging_ = false;
    Piece boardEditDragPiece_{};
    bool boardEditCopyActive_ = false;
    Square boardEditCopySource_{};
    Piece boardEditCopyPiece_{};
    bool pendingPremoveActive_ = false;
    bool pendingPremoveAwaitingConfirmation_ = false;
    Move pendingPremoveMove_{};
    PieceColor pendingPremoveColor_ = PieceColor::None;
    float boardEditDragX_ = 0.0f;
    float boardEditDragY_ = 0.0f;
    float boardEditCopyX_ = 0.0f;
    float boardEditCopyY_ = 0.0f;
    bool playableDragging_ = false;
    bool playableDragMoved_ = false;
    bool playableDragStartedWaitingForTurn_ = false;
    Square playableDragFrom_{};
    Piece playableDragPiece_{};
    float playableDragStartX_ = 0.0f;
    float playableDragStartY_ = 0.0f;
    float playableDragX_ = 0.0f;
    float playableDragY_ = 0.0f;
    bool pendingPromotionActive_ = false;
    Move pendingPromotionMove_{};
    PieceColor pendingPromotionColor_ = PieceColor::None;
    std::vector<Move> selectedMoves_;
    std::vector<MoveRecord> history_;
    std::vector<OpeningEntry> openingBook_;
    std::wstring statusText_ = L"White to move";
    std::wstring lastMoveQualityText_;
    Square lastMoveFromSquare_{};
    Square lastMoveToSquare_{};
    Square lastMoveBadgeSquare_{};
    MoveQualityKind lastMoveQualityKind_ = MoveQualityKind::None;
    bool lastMoveWasEngineTopChoice_ = false;
    AppMode appMode_ = AppMode::PlayStockfish;
    bool remoteEvalEnabled_ = false;
    bool remoteExtensionConnected_ = false;
    DWORD remoteLastPollTick_ = 0;
    bool remoteMoveInFlight_ = false;
    bool remoteMoveDelivered_ = false;
    DWORD remoteMoveInFlightStartedTick_ = 0;
    unsigned long long remoteMoveInFlightId_ = 0;
    unsigned long long remoteNextMoveId_ = 1;
    std::string remoteMoveInFlightUci_;
    std::string remoteMoveBeforeFen_;
    std::string remoteMoveAfterFen_;
    bool remoteLastClickFailureBlocked_ = false;
    std::string remoteLastClickFailureMove_;
    std::string remoteLastClickFailureReason_;
    std::atomic<bool> remoteServerRunning_{ false };
    SOCKET remoteListenSocket_ = INVALID_SOCKET;
    std::thread remoteServerThread_;
    std::mutex remoteOutMutex_;
    std::deque<std::string> remoteOutboundMoves_;
    std::vector<std::wstring> analysisLineTexts_;
    std::vector<std::string> analysisLinePvs_;
    std::vector<AnalysisLineMoveHit> analysisLineMoveHits_;
    std::vector<AnalysisLineMoveHit> brilliantWhyMoveHits_;
    std::vector<QualityStatHit> qualityStatHits_;
    std::vector<QualityNavHit> qualityNavHits_;
    MoveQualityKind selectedMoveQualityKind_ = MoveQualityKind::None;

    bool variationActive_ = false;
    Board variationBaseBoard_{};
    PieceColor variationBaseTurn_ = PieceColor::White;
    CastlingRights variationBaseCastling_{};
    Square variationBaseEnPassant_{};
    int variationBaseHalfmove_ = 0;
    int variationBaseFullmove_ = 1;
    std::vector<std::string> variationMoves_;
    int variationPly_ = 0;
    std::string variationBestMoveUci_;
    std::atomic<unsigned int> variationAnalysisToken_{ 0 };

    Square variationLastMoveFromSquare_{};
    Square variationLastMoveSquare_{};
    MoveQualityKind variationLastMoveKind_ = MoveQualityKind::None;
    bool variationLastMoveTop_ = false;
    std::wstring variationLastMoveText_;

    Board variationReturnBoard_{};
    PieceColor variationReturnTurn_ = PieceColor::White;
    CastlingRights variationReturnCastling_{};
    Square variationReturnEnPassant_{};
    int variationReturnHalfmove_ = 0;
    int variationReturnFullmove_ = 1;
    int variationReturnViewedPly_ = -1;
    bool variationReturnWasHistory_ = false;

    Square analysisArrowFrom_{};
    Square analysisArrowTo_{};
    Square analysisWhiteArrowFrom_{};
    Square analysisWhiteArrowTo_{};
    Square analysisBlackArrowFrom_{};
    Square analysisBlackArrowTo_{};
    std::wstring evalText_ = L"0.00";
    int evalWhiteCp_ = 0;
    bool evalHasMate_ = false;
    int evalWhiteMate_ = 0;
    bool evalValid_ = false;
    bool gameOver_ = false;
    bool boardEditedPosition_ = false;

    int halfmoveClock_ = 0;
    int fullmoveNumber_ = 1;

    StockfishEngine engine_;
    StockfishEngine secondaryEngine_;
    StockfishEngine analysisEngine_;
    std::vector<EngineCandidate> detectedEngines_;
    std::wstring stockfishPath_;
    std::wstring secondaryStockfishPath_;
    std::wstring analysisStockfishPath_;
    std::wstring engineStatusText_ = L"Stockfish not started";
    bool primaryEnginePlaysWhite_ = true;
    bool soundsEnabled_ = true;
    PieceColor playerColor_ = PieceColor::White;
    PieceColor engineColor_ = PieceColor::Black;
    bool engineReady_ = false;
    bool secondaryEngineReady_ = false;
    bool analysisEngineReady_ = false;
    bool engineThinking_ = false;
    bool analysisThinking_ = false;
    bool engineStartQueued_ = false;
    bool maybeStartEngineMoveActive_ = false;
    bool updateGameStatusActive_ = false;
    bool uciConfigEditingPrimary_ = true;
    bool suppressUciConfigEditChange_ = false;
    std::string primaryUciConfigText_;
    std::string secondaryUciConfigText_;
    bool gameClockStarted_ = false;
    bool gameClockExpired_ = false;
    DWORD gameClockLastTick_ = 0;
    int whiteClockMs_ = 0;
    int blackClockMs_ = 0;
    bool drawByRepetition_ = false;
    bool drawByLoneKnight_ = false;
    int repetitionDrawCount_ = 0;
    bool analysisEngineRestartPending_ = false;
    bool analysisRestartPending_ = false;
    bool analysisRestartApplying_ = false;
    bool analysisRestartMessageQueued_ = false;
    bool suppressControlChangeRestart_ = false;
    std::wstring analysisRestartReason_;
    std::atomic<int> analysisJobCount_{ 0 };
    std::string fixedDepthLastPositionAnalysisKey_;
    std::atomic<bool> closing_{ false };
    std::atomic<bool> shutdownStarted_{ false };
    std::atomic<bool> forcedSelfExitQueued_{ false };
    std::atomic<unsigned int> engineSearchToken_{ 0 };
    std::atomic<unsigned int> moveAnalysisToken_{ 0 };
    std::atomic<unsigned int> positionAnalysisToken_{ 0 };
    std::atomic<unsigned int> pgnMoveAnalysisToken_{ 0 };

    float boardLeft_ = 0.0f;
    float boardTop_ = 0.0f;
    float boardSize_ = 0.0f;
    float squareSize_ = 0.0f;
    float logPanelLeft_ = 0.0f;
    float logPanelTop_ = 0.0f;
    float logPanelWidth_ = 0.0f;
    float logPanelHeight_ = 0.0f;
    float analysisLinesPanelLeft_ = 0.0f;
    float analysisLinesPanelTop_ = 0.0f;
    float analysisLinesPanelWidth_ = 0.0f;
    float analysisLinesPanelHeight_ = 0.0f;
    float brilliantWhyPanelLeft_ = 0.0f;
    float brilliantWhyPanelTop_ = 0.0f;
    float brilliantWhyPanelWidth_ = 0.0f;
    float brilliantWhyPanelHeight_ = 0.0f;
    float evalBarLeft_ = 0.0f;
    float evalBarTop_ = 0.0f;
    float evalBarWidth_ = 22.0f;
    float evalBarHeight_ = 0.0f;

    static constexpr int bishopDirections_[4][2] = {
        { -1, -1 }, { -1, 1 }, { 1, -1 }, { 1, 1 }
    };

    static constexpr int rookDirections_[4][2] = {
        { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 }
    };

    static constexpr int queenDirections_[8][2] = {
        { -1, -1 }, { -1, 1 }, { 1, -1 }, { 1, 1 },
        { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 }
    };
};

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCmd)
{
    ChessApp app;
    HRESULT hr = app.Initialize(instance, showCmd);
    if (FAILED(hr))
    {
        wchar_t buffer[256]{};
        swprintf_s(buffer, L"Failed to initialize app. HRESULT: 0x%08X", static_cast<unsigned int>(hr));
        MessageBoxW(nullptr, buffer, L"DirectXChess error", MB_ICONERROR | MB_OK);
        return -1;
    }

    return app.Run();
}


