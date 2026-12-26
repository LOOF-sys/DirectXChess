#pragma once

// Puzzles that are ready to be solved.
//
// Three text files sit behind it: a starter set shipped with the app, the stock
// of puzzles generated on this computer, and the list of puzzles already shown.
// The last two only ever grow by whole lines, so a crash cannot damage them;
// they are tidied up the next time the store is opened.

#include "puzzles/PuzzleFinder.h"

namespace puzzles
{
    // One tab-separated line; the reverse returns nothing for damaged text.
    std::string WritePuzzle(const Puzzle& puzzle);
    std::optional<Puzzle> ReadPuzzle(const std::string& line);

    // All functions may be called from any thread.
    class PuzzleStore
    {
    public:
        void Open(const std::wstring& starterPath, const std::wstring& stockPath, const std::wstring& seenPath);

        // Adds a generated puzzle. Returns false if it is known already.
        bool Add(const Puzzle& puzzle);

        // Hands out a random puzzle that fits, and never the same one again.
        // Every wanted kind gets the same chance, however many there are of it.
        std::optional<Puzzle> Take(const PuzzleWish& wish, std::mt19937& random);
        // Hands out the puzzle of a wanted kind that comes closest to a rating.
        std::optional<Puzzle> TakeNearest(int rating, const std::array<bool, kPuzzleKindCount>& kinds);

        int Count(const PuzzleWish& wish) const;
        size_t Size() const;

    private:
        struct Entry
        {
            PuzzleKind kind = PuzzleKind::Mate;
            int rating = 0;
            int solverMoves = 0;
            unsigned long long id = 0;
            std::string line;
        };
        static std::optional<Entry> Index(const std::string& line);
        static bool Fits(const Entry& entry, const PuzzleWish& wish, PuzzleKind kind);
        // Removes an entry and marks it as shown. Expects mutex_ to be held.
        std::optional<Puzzle> Serve(size_t index);

        mutable std::mutex mutex_;
        std::vector<Entry> entries_;
        std::set<unsigned long long> known_;    // every id ever added or shown
        std::wstring stockPath_;
        std::wstring seenPath_;
    };
}
