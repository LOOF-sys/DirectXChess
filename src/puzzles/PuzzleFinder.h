#pragma once

// Finds puzzles in simulated games.
//
// At some turns the finder asks which moves a player of that strength might
// plausibly choose, and looks at each one deeper than a human would. A tempting
// mistake becomes a puzzle when it leaves the opponent exactly one good answer,
// again and again until the point is made. A position where the player to move
// has only one move that does not lose becomes a defensive puzzle.

#include "puzzles/GameSimulator.h"
#include "puzzles/PuzzleRating.h"

namespace puzzles
{
    enum class PuzzleKind
    {
        Mate,           // force checkmate in N
        WinMaterial,    // a tactic that comes out ahead in material
        Positional,     // a lasting advantage without winning material
        Hold            // the only moves that keep the game level
    };
    inline constexpr int kPuzzleKindCount = 4;

    struct Puzzle
    {
        PuzzleKind kind = PuzzleKind::Mate;
        int rating = 0;
        std::string opening;
        // The simulated game from the starting position, in UCI. Its last move
        // is the opponent's move that sets up the puzzle.
        std::vector<std::string> game;
        // The solver's move, the reply, the solver's next move and so on. The
        // solver always has the last word.
        std::vector<std::string> solution;
        // A few moves of best play after the solution, showing what it was for.
        std::vector<std::string> aftermath;
        int players = 0;            // average rating of the simulated players
        int materialGain = 0;       // in pawns, once the captures are over
        int evaluation = 0;         // centipawns for the solver at the end; 0 for mates

        int SolverMoves() const { return static_cast<int>(solution.size() + 1) / 2; }
        // The position the solver has to move in, or nothing if the moves are bad.
        std::optional<Position> Start() const;
    };

    // Which puzzles are worth the time to build right now.
    struct PuzzleWish
    {
        struct Moves
        {
            int least = 1;
            int most = 8;
        };

        std::array<bool, kPuzzleKindCount> kinds{ true, true, true, true };
        std::array<Moves, kPuzzleKindCount> moves{};    // solver moves, for each kind
        int minRating = 0;
        int maxRating = 4000;

        // Puzzles around a rating. The harder they are, the longer the solution.
        static PuzzleWish ForRating(int rating, int tolerance);

        bool Allows(PuzzleKind kind) const { return kinds[static_cast<size_t>(kind)]; }
        const Moves& MovesFor(PuzzleKind kind) const { return moves[static_cast<size_t>(kind)]; }
        bool Matches(const Puzzle& puzzle) const;
    };

    class PuzzleFinder
    {
    public:
        // `eyes` only ever runs glances, so that deep results in its hash table
        // cannot leak into what a player would see. `brain` does the real work.
        PuzzleFinder(EngineProcess& eyes, EngineProcess& brain) : eyes_(eyes), brain_(brain) {}

        using Sink = std::function<void(Puzzle&&)>;

        // Examines the current position of the game and plays one more move.
        // Returns false when the game is over or an engine stopped.
        bool Advance(SimulatedGame& game, const PuzzleWish& wish, std::mt19937& random, const Sink& found);

        long long PositionsSeen() const { return positionsSeen_; }

        // Re-checks a finished puzzle with a much deeper search.
        bool Prove(const Puzzle& puzzle);

    private:
        struct Candidate
        {
            Position position;              // solver to move
            RecentMoves recent;
            std::optional<Move> mistake;    // played after the game's last move
            double chanceBefore = 0.0;      // solver's winning chance before it
            std::string answer;             // what the probe thinks the solver should play
        };

        // Explores the plausible moves of a position. `playChances` holds how
        // likely each is to be played on, and is adjusted to keep games level.
        bool Probe(const SimulatedGame& game, const PuzzleWish& wish, const std::vector<Move>& plausible,
            const std::string& seemsBest, std::vector<double>& playChances, const Sink& found);
        bool WorthBuilding(const Candidate& candidate, const PuzzleWish& wish);
        std::optional<Puzzle> Build(const SimulatedGame& game, const Candidate& candidate, const PuzzleWish& wish);

        // Best play from a candidate for as long as the solver has exactly one
        // good move. There is one reply between any two steps.
        struct Line
        {
            std::vector<Move> lead;         // moves before the puzzle starts
            std::vector<SolverStep> steps;
            std::vector<Move> replies;
        };
        std::optional<Line> FollowLine(PuzzleKind kind, const Candidate& candidate);
        // Fills in what a line achieves and settles the kind. Returns false if
        // it does not make a good puzzle.
        bool Judge(const Line& line, Puzzle& puzzle);

        std::optional<PuzzleKind> Classify(const Candidate& candidate, const SearchResult& search) const;
        static bool IsOnlyMove(PuzzleKind kind, const SearchResult& search, double slack);
        std::optional<Move> ChooseReply(PuzzleKind kind, const Position& position);
        bool Look(const Position& position, int nodes, int lines, SearchResult& result);

        // Best play from a position until its threats have been carried out.
        struct Outcome
        {
            std::vector<Move> moves;
            Position end;
            int balance = 0;    // solver's material minus the opponent's
        };
        std::optional<Outcome> PlayOut(const Position& position, const std::string& pv, PieceColor solver);

        EngineProcess& eyes_;
        EngineProcess& brain_;
        long long positionsSeen_ = 0;
    };
}
