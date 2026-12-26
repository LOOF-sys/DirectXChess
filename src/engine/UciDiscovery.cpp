#include "engine/UciDiscovery.h"

bool SamePathNoCase(const std::wstring& a, const std::wstring& b)
{
    return _wcsicmp(a.c_str(), b.c_str()) == 0;
}

std::wstring BaseFileName(const std::wstring& path)
{
    const size_t slash = path.find_last_of(L"\\/");
    return slash == std::wstring::npos ? path : path.substr(slash + 1);
}

std::wstring StripExeExtension(const std::wstring& name)
{
    if (name.size() >= 4 && _wcsicmp(name.c_str() + name.size() - 4, L".exe") == 0)
        return name.substr(0, name.size() - 4);
    return name;
}

bool IsDirectXChessClientExecutable(const std::wstring& path)
{
    std::wstring name = BaseFileName(path);
    std::transform(name.begin(), name.end(), name.begin(), [](wchar_t ch) {
        return static_cast<wchar_t>(std::towlower(ch));
        });

    // Old builds are commonly kept beside the current executable while testing.
    // They are GUI clients, not UCI engines, and waiting for them to answer "uci"
    // leaves permanent "(loading...)" rows when startup probing has no deadline.
    return name.rfind(L"directxchess", 0) == 0 ||
        name.rfind(L"directx_chess", 0) == 0 ||
        name.find(L"chesskit_ui_mp4") != std::wstring::npos;
}

int PositiveSearchDepth(int depth)
{
    return std::max(1, depth);
}

bool TryParseUciOptionLineParts(const std::string& line, std::string& name, std::string& type, std::string& defaultValue)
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

bool IsKnownAutomatedUciOptionName(const std::string& name)
{
    std::string lower;
    lower.reserve(name.size());
    for (char ch : name)
        lower.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));

    // Only hide options that have a real first-class client control and are
    // always supplied automatically. Everything else belongs in the custom
    // options editor. ForceJump is intentionally visible there as a synchronized
    // mirror of the Board Configurator rule.
    return lower == "uci_limitstrength" ||
        lower == "uci_elo" ||
        lower == "elo" ||
        lower == "threads" ||
        lower == "multipv";
}

bool TryParseUciEloRangeLine(const std::string& line, int& minElo, int& maxElo, std::string& eloOptionName)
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

bool TryParseCustomUciOptionLine(const std::string& line, CustomUciOption& out)
{
    std::string name;
    std::string type;
    std::string defaultValue;
    if (!TryParseUciOptionLineParts(line, name, type, defaultValue))
        return false;

    if (IsKnownAutomatedUciOptionName(name))
        return false;
    if (type != "spin" && type != "string" && type != "check" &&
        type != "combo" && type != "button")
        return false;

    out.name = name;
    out.type = type;
    out.defaultValue = defaultValue;
    return true;
}

bool ReadPipeAvailable(HANDLE pipe, std::string& out)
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

bool TryProbeUciEngine(const std::wstring& exePath, std::wstring& displayName, bool& hasEloRange, int& eloMin, int& eloMax, std::string& eloOptionName, bool& hasForceJumpOption, std::vector<CustomUciOption>& allUciOptions, std::vector<CustomUciOption>& customOptions, DWORD timeoutMs)
{
    displayName.clear();
    hasEloRange = false;
    eloMin = 0;
    eloMax = 0;
    eloOptionName = "UCI_Elo";
    hasForceJumpOption = false;
    allUciOptions.clear();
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
                std::string parsedOptionName;
                std::string parsedOptionType;
                std::string parsedOptionDefault;
                const bool parsedOption = TryParseUciOptionLineParts(
                    line, parsedOptionName, parsedOptionType, parsedOptionDefault);
                if (parsedOption)
                {
                    bool duplicate = false;
                    for (const CustomUciOption& existing : allUciOptions)
                    {
                        if (_stricmp(existing.name.c_str(), parsedOptionName.c_str()) == 0)
                        {
                            duplicate = true;
                            break;
                        }
                    }
                    if (!duplicate)
                    {
                        allUciOptions.push_back(CustomUciOption{
                            parsedOptionName, parsedOptionType, parsedOptionDefault });
                    }
                }
                if (parsedOption && _stricmp(parsedOptionName.c_str(), "ForceJump") == 0)
                {
                    // ForceJump is both a detected protocol capability and a visible
                    // custom option. Its value is synchronized with the Board
                    // Configurator so the engine and local move generator cannot drift.
                    hasForceJumpOption = _stricmp(parsedOptionType.c_str(), "check") == 0;
                }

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

void AddDetectedUciExeMatches(const std::wstring& directory, const std::wstring& currentExe, std::vector<EngineCandidate>& out)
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
        if (SamePathNoCase(path, currentExe) || IsDirectXChessClientExecutable(path))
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
        bool hasForceJumpOption = false;
        std::vector<CustomUciOption> allUciOptions;
        std::vector<CustomUciOption> customOptions;
        if (TryProbeUciEngine(path, displayName, hasEloRange, eloMin, eloMax,
            eloOptionName, hasForceJumpOption, allUciOptions, customOptions))
        {
            out.push_back(EngineCandidate{ path, displayName, hasEloRange, eloMin,
                eloMax, eloOptionName, hasForceJumpOption, allUciOptions,
                customOptions });
        }
    } while (FindNextFileW(find, &data));

    FindClose(find);
}

void AddDetectedExePathMatches(const std::wstring& directory, const std::wstring& currentExe, std::vector<std::wstring>& out)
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
        if (SamePathNoCase(path, currentExe) || IsDirectXChessClientExecutable(path))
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

std::vector<std::wstring> FindUciEngineExecutablePaths()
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

[[maybe_unused]] std::vector<EngineCandidate> FindStockfishExecutables()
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
