#include "puzzles/PuzzleStore.h"

namespace puzzles
{
    namespace
    {
        constexpr const char* kKindNames[kPuzzleKindCount] = { "mate", "win", "positional", "hold" };

        // Unseen puzzles kept from earlier sessions.
        constexpr size_t kLargestStock = 4000;

        std::string Join(const std::vector<std::string>& words)
        {
            std::string text;
            for (const std::string& word : words)
                text += (text.empty() ? "" : " ") + word;
            return text;
        }

        std::vector<std::string> Split(const std::string& text, char separator)
        {
            std::vector<std::string> parts;
            std::istringstream stream(text);
            for (std::string part; std::getline(stream, part, separator);)
            {
                if (separator == '\t' || !part.empty())
                    parts.push_back(part);
            }
            return parts;
        }

        std::vector<std::string> ReadLines(const std::wstring& path)
        {
            std::vector<std::string> lines;
            std::ifstream file(path.c_str());
            for (std::string line; std::getline(file, line);)
            {
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();
                if (!line.empty() && line[0] != '#')
                    lines.push_back(line);
            }
            return lines;
        }

        void AppendLine(const std::wstring& path, const std::string& line)
        {
            std::ofstream file(path.c_str(), std::ios::app);
            file << line << '\n';
        }

        // FNV-1a. Identifies a puzzle across sessions.
        unsigned long long Hash(const std::string& text)
        {
            unsigned long long hash = 14695981039346656037ull;
            for (unsigned char ch : text)
                hash = (hash ^ ch) * 1099511628211ull;
            return hash;
        }
    }

    std::string WritePuzzle(const Puzzle& puzzle)
    {
        std::string opening = puzzle.opening;
        std::replace(opening.begin(), opening.end(), '\t', ' ');
        std::ostringstream line;
        line << kKindNames[static_cast<size_t>(puzzle.kind)] << '\t' << puzzle.rating << '\t' << puzzle.players << '\t'
            << puzzle.materialGain << '\t' << puzzle.evaluation << '\t' << opening << '\t' << Join(puzzle.game) << '\t'
            << Join(puzzle.solution) << '\t' << Join(puzzle.aftermath);
        return line.str();
    }

    std::optional<Puzzle> ReadPuzzle(const std::string& line)
    {
        const std::vector<std::string> fields = Split(line, '\t');
        if (fields.size() < 8)
            return std::nullopt;
        Puzzle puzzle;
        const auto kind = std::find(std::begin(kKindNames), std::end(kKindNames), fields[0]);
        if (kind == std::end(kKindNames))
            return std::nullopt;
        puzzle.kind = static_cast<PuzzleKind>(kind - std::begin(kKindNames));
        puzzle.rating = std::atoi(fields[1].c_str());
        puzzle.players = std::atoi(fields[2].c_str());
        puzzle.materialGain = std::atoi(fields[3].c_str());
        puzzle.evaluation = std::atoi(fields[4].c_str());
        puzzle.opening = fields[5];
        puzzle.game = Split(fields[6], ' ');
        puzzle.solution = Split(fields[7], ' ');
        if (fields.size() > 8)
            puzzle.aftermath = Split(fields[8], ' ');

        // The files can be edited, so replay everything before trusting it.
        std::optional<Position> position = puzzle.Start();
        if (!position || puzzle.game.empty() || puzzle.solution.size() % 2 == 0)
            return std::nullopt;
        for (const std::string& uci : puzzle.solution)
        {
            const std::optional<Move> move = position->FromUci(uci);
            if (!move)
                return std::nullopt;
            position->Play(*move);
        }
        if ((puzzle.kind == PuzzleKind::Mate) != position->IsCheckmate())
            return std::nullopt;
        return puzzle;
    }

    std::optional<PuzzleStore::Entry> PuzzleStore::Index(const std::string& line)
    {
        const std::vector<std::string> fields = Split(line, '\t');
        const auto kind = fields.size() < 8 ? std::end(kKindNames)
            : std::find(std::begin(kKindNames), std::end(kKindNames), fields[0]);
        if (kind == std::end(kKindNames))
            return std::nullopt;
        Entry entry;
        entry.kind = static_cast<PuzzleKind>(kind - std::begin(kKindNames));
        entry.rating = std::atoi(fields[1].c_str());
        entry.solverMoves = static_cast<int>(std::count(fields[7].begin(), fields[7].end(), ' ')) / 2 + 1;
        entry.id = Hash(fields[6] + "|" + fields[7]);
        entry.line = line;
        return entry;
    }

    bool PuzzleStore::Fits(const Entry& entry, const PuzzleWish& wish, PuzzleKind kind)
    {
        const PuzzleWish::Moves& length = wish.MovesFor(kind);
        return entry.kind == kind && entry.rating >= wish.minRating && entry.rating <= wish.maxRating &&
            entry.solverMoves >= length.least && entry.solverMoves <= length.most;
    }

    void PuzzleStore::Open(const std::wstring& starterPath, const std::wstring& stockPath, const std::wstring& seenPath)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        entries_.clear();
        known_.clear();
        stockPath_ = stockPath;
        seenPath_ = seenPath;
        for (const std::string& line : ReadLines(seenPath))
            known_.insert(std::strtoull(line.c_str(), nullptr, 16));

        const auto load = [this](const std::wstring& path) {
            size_t read = 0;
            for (const std::string& line : ReadLines(path))
            {
                ++read;
                std::optional<Entry> entry = Index(line);
                if (entry && known_.insert(entry->id).second)
                    entries_.push_back(std::move(*entry));
            }
            return read;
        };
        const size_t stockLines = load(stockPath);
        // Drop shown and surplus puzzles from the stock file once in a while.
        const size_t kept = std::min(entries_.size(), kLargestStock);
        if (stockLines > kept + 200)
        {
            entries_.erase(entries_.begin(), entries_.end() - static_cast<std::ptrdiff_t>(kept));
            const std::wstring fresh = stockPath + L".new";
            std::ofstream file(fresh.c_str(), std::ios::trunc);
            for (const Entry& entry : entries_)
                file << entry.line << '\n';
            file.close();
            if (file.good())
                MoveFileExW(fresh.c_str(), stockPath.c_str(), MOVEFILE_REPLACE_EXISTING);
        }
        load(starterPath);
    }

    bool PuzzleStore::Add(const Puzzle& puzzle)
    {
        std::optional<Entry> entry = Index(WritePuzzle(puzzle));
        std::lock_guard<std::mutex> lock(mutex_);
        if (!entry || !known_.insert(entry->id).second)
            return false;
        AppendLine(stockPath_, entry->line);
        entries_.push_back(std::move(*entry));
        return true;
    }

    std::optional<Puzzle> PuzzleStore::Take(const PuzzleWish& wish, std::mt19937& random)
    {
        std::vector<PuzzleKind> kinds;
        for (int i = 0; i < kPuzzleKindCount; ++i)
        {
            if (wish.Allows(static_cast<PuzzleKind>(i)))
                kinds.push_back(static_cast<PuzzleKind>(i));
        }
        std::shuffle(kinds.begin(), kinds.end(), random);

        std::lock_guard<std::mutex> lock(mutex_);
        for (PuzzleKind kind : kinds)
        {
            for (;;)
            {
                std::vector<size_t> fitting;
                for (size_t i = 0; i < entries_.size(); ++i)
                {
                    if (Fits(entries_[i], wish, kind))
                        fitting.push_back(i);
                }
                if (fitting.empty())
                    break;
                const size_t at = fitting[std::uniform_int_distribution<size_t>(0, fitting.size() - 1)(random)];
                if (std::optional<Puzzle> puzzle = Serve(at))
                    return puzzle;
            }
        }
        return std::nullopt;
    }

    std::optional<Puzzle> PuzzleStore::TakeNearest(int rating, const std::array<bool, kPuzzleKindCount>& kinds)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (;;)
        {
            std::optional<size_t> nearest;
            for (size_t i = 0; i < entries_.size(); ++i)
            {
                if (kinds[static_cast<size_t>(entries_[i].kind)] &&
                    (!nearest || std::abs(entries_[i].rating - rating) < std::abs(entries_[*nearest].rating - rating)))
                    nearest = i;
            }
            if (!nearest)
                return std::nullopt;
            if (std::optional<Puzzle> puzzle = Serve(*nearest))
                return puzzle;
        }
    }

    std::optional<Puzzle> PuzzleStore::Serve(size_t index)
    {
        const Entry entry = std::move(entries_[index]);
        entries_.erase(entries_.begin() + static_cast<std::ptrdiff_t>(index));
        std::ostringstream id;
        id << std::hex << entry.id;
        AppendLine(seenPath_, id.str());
        return ReadPuzzle(entry.line);
    }

    int PuzzleStore::Count(const PuzzleWish& wish) const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return static_cast<int>(std::count_if(entries_.begin(), entries_.end(), [&wish](const Entry& entry) {
            return wish.Allows(entry.kind) && Fits(entry, wish, entry.kind);
        }));
    }

    size_t PuzzleStore::Size() const
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return entries_.size();
    }
}
