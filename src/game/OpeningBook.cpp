// Opening book loading and lookup.

#include "app/ChessApp.h"

std::string ChessApp::NormalizeOpeningSan(std::string san)
{
    san.erase(std::remove(san.begin(), san.end(), '+'), san.end());
    san.erase(std::remove(san.begin(), san.end(), '#'), san.end());
    san.erase(std::remove(san.begin(), san.end(), '!'), san.end());
    san.erase(std::remove(san.begin(), san.end(), '?'), san.end());
    return san;
}

void ChessApp::LoadOpeningBook()
{
    openingBook_.clear();

    const std::wstring path = AssetPath(L"openings\\openings.tsv");
    std::ifstream file(path.c_str());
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

bool ChessApp::OpeningEntryMatchesThroughPly(const OpeningEntry& entry, int plyCount) const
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

bool ChessApp::IsMoveByBookIndex(int historyIndex) const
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

std::wstring ChessApp::OpeningTextThroughPly(int limit) const
{
    if (openingBook_.empty())
        return L"";

    limit = ClampInt(limit, 0, static_cast<int>(history_.size()));
    if (limit <= 0)
        return L"";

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

std::wstring ChessApp::CurrentOpeningText() const
{
    if (FogHidesPieces())
        return L"";
    const int limit = IsViewingHistory()
        ? viewedPly_
        : static_cast<int>(history_.size());
    return OpeningTextThroughPly(limit);
}
