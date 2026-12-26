#include "puzzles/PuzzleEngine.h"

namespace puzzles
{
    namespace
    {
        // Reads the next space-separated token of an info line.
        std::string_view NextToken(std::string_view& text)
        {
            while (!text.empty() && text.front() == ' ')
                text.remove_prefix(1);
            const size_t end = std::min(text.find(' '), text.size());
            const std::string_view token = text.substr(0, end);
            text.remove_prefix(end);
            return token;
        }

        int ToInt(std::string_view text)
        {
            return std::atoi(std::string(text).c_str());
        }

        struct InfoLine
        {
            EngineLine line;
            int index = 1;          // MultiPV number
            bool bound = false;     // an unfinished aspiration-window result
        };

        bool ParseInfo(std::string_view text, InfoLine& info)
        {
            bool haveScore = false;
            while (!text.empty())
            {
                const std::string_view token = NextToken(text);
                if (token == "depth")
                    info.line.depth = ToInt(NextToken(text));
                else if (token == "multipv")
                    info.index = ToInt(NextToken(text));
                else if (token == "score")
                {
                    const std::string_view kind = NextToken(text);
                    const int value = ToInt(NextToken(text));
                    (kind == "mate" ? info.line.score.mate : info.line.score.centipawns) = value;
                    haveScore = kind == "cp" || (kind == "mate" && value != 0);
                }
                else if (token == "upperbound" || token == "lowerbound")
                    info.bound = true;
                else if (token == "string")
                    return false;
                else if (token == "pv")
                {
                    while (!text.empty() && text.front() == ' ')
                        text.remove_prefix(1);
                    info.line.pv = std::string(text);
                    info.line.move = std::string(NextToken(text));
                    return haveScore && !info.line.move.empty() && info.line.depth > 0 && info.index > 0;
                }
            }
            return false;
        }
    }

    double WinChanceFromCentipawns(double centipawns)
    {
        return 2.0 / (1.0 + std::exp(-0.00368208 * centipawns)) - 1.0;
    }

    double Score::WinChance() const
    {
        if (mate != 0)
            return mate > 0 ? 1.0 : -1.0;
        return WinChanceFromCentipawns(centipawns);
    }

    int Score::Rank() const
    {
        if (mate > 0)
            return 1000000 - mate;
        if (mate < 0)
            return -1000000 - mate;
        return centipawns;
    }

    const EngineLine* SearchResult::Find(const std::string& move) const
    {
        for (const EngineLine& line : lines)
        {
            if (line.move == move)
                return &line;
        }
        return nullptr;
    }

    // -----------------------------------------------------------------------
    // EngineJob
    // -----------------------------------------------------------------------

    EngineJob::EngineJob()
        : job_(CreateJobObjectW(nullptr, nullptr))
    {
        if (!job_)
            return;
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};
        limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
        SetInformationJobObject(job_, JobObjectExtendedLimitInformation, &limits, sizeof(limits));
    }

    EngineJob::~EngineJob()
    {
        if (job_)
            CloseHandle(job_);
    }

    void EngineJob::KillAll()
    {
        if (job_)
            TerminateJobObject(job_, 0);
    }

    // -----------------------------------------------------------------------
    // EngineProcess
    // -----------------------------------------------------------------------

    EngineProcess::~EngineProcess()
    {
        Stop();
    }

    bool EngineProcess::Start(const std::wstring& path, const EngineJob& job)
    {
        Stop();
        killed_ = false;

        SECURITY_ATTRIBUTES inheritable{ sizeof(inheritable), nullptr, TRUE };
        HANDLE childInput = nullptr;
        HANDLE childOutput = nullptr;
        if (!CreatePipe(&childInput, &input_, &inheritable, 0))
            return false;
        if (!CreatePipe(&output_, &childOutput, &inheritable, 1 << 16))
        {
            CloseHandle(childInput);
            Stop();
            return false;
        }
        SetHandleInformation(input_, HANDLE_FLAG_INHERIT, 0);
        SetHandleInformation(output_, HANDLE_FLAG_INHERIT, 0);

        // Workers start engines at the same time. Listing the handles to inherit
        // keeps one engine from holding another engine's pipe open, which would
        // hide the other engine's exit.
        HANDLE inherited[] = { childInput, childOutput };
        SIZE_T attributeBytes = 0;
        InitializeProcThreadAttributeList(nullptr, 1, 0, &attributeBytes);
        std::vector<BYTE> attributeStorage(attributeBytes);
        auto* attributes = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attributeStorage.data());
        PROCESS_INFORMATION child{};
        bool started = false;
        if (InitializeProcThreadAttributeList(attributes, 1, 0, &attributeBytes))
        {
            if (UpdateProcThreadAttribute(attributes, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                inherited, sizeof(inherited), nullptr, nullptr))
            {
                STARTUPINFOEXW startup{};
                startup.StartupInfo.cb = sizeof(startup);
                startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
                startup.StartupInfo.wShowWindow = SW_HIDE;
                startup.StartupInfo.hStdInput = childInput;
                startup.StartupInfo.hStdOutput = childOutput;
                startup.StartupInfo.hStdError = childOutput;
                startup.lpAttributeList = attributes;
                std::wstring command = L"\"" + path + L"\"";
                started = CreateProcessW(nullptr, command.data(), nullptr, nullptr, TRUE,
                    CREATE_NO_WINDOW | CREATE_SUSPENDED | EXTENDED_STARTUPINFO_PRESENT,
                    nullptr, nullptr, &startup.StartupInfo, &child) != FALSE;
            }
            DeleteProcThreadAttributeList(attributes);
        }
        CloseHandle(childInput);
        CloseHandle(childOutput);
        if (!started)
        {
            Stop();
            return false;
        }
        if (job.Handle())
            AssignProcessToJobObject(job.Handle(), child.hProcess);
        ResumeThread(child.hThread);
        CloseHandle(child.hThread);
        {
            std::lock_guard<std::mutex> lock(processMutex_);
            process_ = child.hProcess;
        }
        running_ = true;
        configuredLines_ = 1;

        busySince_ = std::max<DWORD>(1, GetTickCount());
        const bool ready = Configure();
        busySince_ = 0;
        if (!ready)
            Stop();
        return ready;
    }

    bool EngineProcess::Configure()
    {
        if (!Send("uci\n"))
            return false;
        bool multiPv = false;
        bool numaPolicy = false;
        std::string line;
        do
        {
            if (!ReadLine(line))
                return false;
            multiPv = multiPv || line.compare(0, 20, "option name MultiPV ") == 0;
            numaPolicy = numaPolicy || line.compare(0, 23, "option name NumaPolicy ") == 0;
        } while (line != "uciok");
        if (!multiPv)
            return false;
        // Stockfish pins its threads to one group of cores. With one process per
        // worker they would all pile onto the same group.
        return Send(std::string(numaPolicy ? "setoption name NumaPolicy value none\n" : "") +
            "setoption name Threads value 1\nsetoption name Hash value 16\nisready\n") && WaitFor("readyok");
    }

    void EngineProcess::Stop()
    {
        if (running_)
            Send("quit\n");
        running_ = false;
        {
            std::lock_guard<std::mutex> lock(processMutex_);
            if (process_)
            {
                if (WaitForSingleObject(process_, 200) != WAIT_OBJECT_0)
                    TerminateProcess(process_, 0);
                CloseHandle(process_);
                process_ = nullptr;
            }
        }
        for (HANDLE* pipe : { &input_, &output_ })
        {
            if (*pipe)
                CloseHandle(*pipe);
            *pipe = nullptr;
        }
        buffer_.clear();
        bufferPos_ = 0;
        busySince_ = 0;
    }

    void EngineProcess::Kill()
    {
        std::lock_guard<std::mutex> lock(processMutex_);
        if (!process_)
            return;
        killed_ = true;
        TerminateProcess(process_, 0);
    }

    void EngineProcess::SetBackground(bool background)
    {
        std::lock_guard<std::mutex> lock(processMutex_);
        if (process_)
            SetPriorityClass(process_, background ? BELOW_NORMAL_PRIORITY_CLASS : NORMAL_PRIORITY_CLASS);
    }

    DWORD EngineProcess::BusyMs() const
    {
        const DWORD since = busySince_;
        return since == 0 ? 0 : GetTickCount() - since;
    }

    bool EngineProcess::Send(const std::string& text)
    {
        DWORD written = 0;
        if (input_ && WriteFile(input_, text.data(), static_cast<DWORD>(text.size()), &written, nullptr) &&
            written == text.size())
            return true;
        running_ = false;
        return false;
    }

    bool EngineProcess::ReadLine(std::string& line)
    {
        for (;;)
        {
            const size_t newline = buffer_.find('\n', bufferPos_);
            if (newline != std::string::npos)
            {
                line.assign(buffer_, bufferPos_, newline - bufferPos_);
                bufferPos_ = newline + 1;
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();
                return true;
            }
            buffer_.erase(0, bufferPos_);
            bufferPos_ = 0;

            char chunk[16384];
            DWORD read = 0;
            if (!output_ || !ReadFile(output_, chunk, sizeof(chunk), &read, nullptr) || read == 0)
            {
                running_ = false;
                return false;
            }
            buffer_.append(chunk, read);
        }
    }

    bool EngineProcess::WaitFor(const char* token)
    {
        std::string line;
        while (ReadLine(line))
        {
            if (line == token)
                return true;
        }
        return false;
    }

    void EngineProcess::SetLines(int lines)
    {
        if (lines == configuredLines_)
            return;
        configuredLines_ = lines;
        Send("setoption name MultiPV value " + std::to_string(lines) + "\n");
    }

    bool EngineProcess::NewGame()
    {
        busySince_ = std::max<DWORD>(1, GetTickCount());
        const bool ready = running_ && Send("ucinewgame\nisready\n") && WaitFor("readyok");
        busySince_ = 0;
        return ready;
    }

    bool EngineProcess::Search(const Position& position, const SearchLimits& limits, SearchResult& result)
    {
        result.lines.clear();
        result.iterations.clear();
        if (!running_)
            return false;

        SetLines(std::clamp(limits.lines, 1, 250));
        std::string command = "position fen " + position.Fen() + "\ngo nodes " + std::to_string(limits.nodes);
        if (!limits.onlyMoves.empty())
        {
            command += " searchmoves";
            for (const std::string& move : limits.onlyMoves)
                command += " " + move;
        }
        command += "\n";

        busySince_ = std::max<DWORD>(1, GetTickCount());
        struct Idle
        {
            std::atomic<DWORD>& since;
            ~Idle() { since = 0; }
        } idle{ busySince_ };
        if (!Send(command))
            return false;

        std::vector<InfoLine> latest;                   // newest line per MultiPV number
        std::unordered_map<std::string, Score> exact;   // newest finished score per move
        std::string text;
        for (;;)
        {
            if (!ReadLine(text))
                return false;
            if (text.compare(0, 8, "bestmove") == 0)
                break;
            if (text.compare(0, 5, "info ") != 0)
                continue;
            InfoLine info;
            if (!ParseInfo(std::string_view(text).substr(5), info))
                continue;
            if (!info.bound)
                exact[info.line.move] = info.line.score;
            if (limits.keepIterations && info.line.depth <= 64)
            {
                if (result.iterations.size() < static_cast<size_t>(info.line.depth))
                    result.iterations.resize(static_cast<size_t>(info.line.depth));
                std::vector<EngineLine>& iteration = result.iterations[static_cast<size_t>(info.line.depth) - 1];
                const auto known = std::find_if(iteration.begin(), iteration.end(),
                    [&info](const EngineLine& line) { return line.move == info.line.move; });
                if (known == iteration.end())
                    iteration.push_back(info.line);
                else if (!info.bound)
                    *known = info.line;
            }
            if (latest.size() < static_cast<size_t>(info.index))
                latest.resize(static_cast<size_t>(info.index));
            latest[static_cast<size_t>(info.index) - 1] = std::move(info);
        }

        for (InfoLine& info : latest)
        {
            if (info.line.move.empty() || result.Find(info.line.move))
                continue;
            // A search that runs out of nodes can leave a bound as its last word
            // on a move. The last finished score is the better estimate.
            if (info.bound)
            {
                const auto known = exact.find(info.line.move);
                if (known != exact.end())
                    info.line.score = known->second;
            }
            result.lines.push_back(std::move(info.line));
        }
        std::stable_sort(result.lines.begin(), result.lines.end(),
            [](const EngineLine& a, const EngineLine& b) { return a.score.Rank() > b.score.Rank(); });
        return !result.lines.empty();
    }
}
