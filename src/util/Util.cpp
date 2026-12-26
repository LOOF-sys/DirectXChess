#include "util/Util.h"

int ClampInt(int value, int low, int high)
{
    return std::max(low, std::min(high, value));
}

// UCI represents an already checkmated position as "score mate 0". Zero has
// no sign, so testing whiteMate >= 0 incorrectly treats every mate-zero result
// as a White win. Keep the exact M0 distance in whiteMate, carry the winner in
// whiteScoreCp, and route every display/comparison through these helpers.
int EvaluationSign(int value)
{
    return value > 0 ? 1 : (value < 0 ? -1 : 0);
}

int WhiteMateOutcomeSign(bool hasMate, int whiteMate, int whiteScoreCp)
{
    if (!hasMate)
        return EvaluationSign(whiteScoreCp);
    if (whiteMate > 0)
        return 1;
    if (whiteMate < 0)
        return -1;
    return EvaluationSign(whiteScoreCp);
}

int MateScoreCpForDisplay(bool hasMate, int whiteMate, int whiteScoreCp, int magnitude)
{
    if (!hasMate)
        return whiteScoreCp;
    return WhiteMateOutcomeSign(true, whiteMate, whiteScoreCp) * std::abs(magnitude);
}

std::wstring FormatMateEvaluationText(int whiteMate, int whiteScoreCp)
{
    const int winnerSign = WhiteMateOutcomeSign(true, whiteMate, whiteScoreCp);
    std::wstring out;
    if (winnerSign > 0)
        out = L"W M";
    else if (winnerSign < 0)
        out = L"B M";
    else
        out = L"M";
    out += std::to_wstring(std::abs(whiteMate));
    return out;
}

std::string WideToUtf8(const std::wstring& value)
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

std::wstring Utf8ToWide(const std::string& value)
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

std::string TrimAscii(const std::string& text)
{
    size_t first = 0;
    while (first < text.size() && std::isspace(static_cast<unsigned char>(text[first])))
        ++first;
    size_t last = text.size();
    while (last > first && std::isspace(static_cast<unsigned char>(text[last - 1])))
        --last;
    return text.substr(first, last - first);
}

std::string LowerAsciiText(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
        });
    return text;
}

std::string ReadUtf8TextFile(const std::wstring& path)
{
    std::ifstream file(path.c_str(), std::ios::binary);
    if (!file)
        return {};

    std::ostringstream stream;
    stream << file.rdbuf();
    return stream.str();
}

bool WriteUtf8TextFile(const std::wstring& path, const std::string& text)
{
    std::ofstream file(path.c_str(), std::ios::binary | std::ios::trunc);
    if (!file)
        return false;

    file.write(text.data(), static_cast<std::streamsize>(text.size()));
    return !!file;
}

std::vector<std::pair<std::string, std::string>> ParseUciConfigText(const std::string& text)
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

bool IsStockfishErrorLine(const std::string& line)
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

bool FileExists(const std::wstring& path)
{
    const DWORD attrs = GetFileAttributesW(path.c_str());
    return attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
}

std::wstring DirectoryOf(const std::wstring& path)
{
    const size_t slash = path.find_last_of(L"\\/");
    if (slash == std::wstring::npos)
        return L".";
    return path.substr(0, slash);
}

std::wstring FileNameOf(const std::wstring& path)
{
    const size_t slash = path.find_last_of(L"\\/");
    if (slash == std::wstring::npos)
        return path;
    return path.substr(slash + 1);
}
