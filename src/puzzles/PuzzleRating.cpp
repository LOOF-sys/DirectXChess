#include "puzzles/PuzzleRating.h"

namespace puzzles
{
    namespace
    {
        struct TreeRow
        {
            int feature;    // -1 for a leaf
            float value;    // threshold, or the leaf's contribution
            int atMost;     // rows to continue at, counted from the tree's first row
            int above;
        };

        constexpr TreeRow kRows[] = {
#include "puzzles/PuzzleRatingModel.inc"
        };

        std::vector<size_t> FindTreeStarts()
        {
            // Trees are stored depth-first, so the rightmost leaf is the last row.
            std::vector<size_t> starts;
            for (size_t start = 0; start < std::size(kRows);)
            {
                starts.push_back(start);
                size_t row = start;
                while (kRows[row].feature >= 0)
                    row = start + static_cast<size_t>(kRows[row].above);
                start = row + 1;
            }
            return starts;
        }

        // What makes one solver move easy or hard to find.
        struct StepView
        {
            double surprise = 0.0;          // -ln(chance a 1600 player picks the move)
            double expertSurprise = 0.0;    // the same for a 2200 player
            double firstLoss = 0.0;         // how much worse it looks than the best move at depth 1
            double thirdLoss = 0.0;         // ... at depth 3
            double glanceLoss = 0.0;        // ... after the whole glance
            double temptation = 0.0;        // chance of the most popular wrong move
            int legalMoves = 0;
            int legalReplies = 0;
            int otherChecks = 0;
            int otherCaptures = 0;
            int offered = 0;                // material the move puts en prise
            int captured = 0;
            bool check = false;
            bool capture = false;
            bool quiet = false;
            bool retreat = false;
        };

        StepView ViewStep(const SolverStep& step)
        {
            const Position& position = step.position;
            const std::vector<Move> legal = position.LegalMoves();
            const std::vector<HumanFeatures> moves = DescribeMoves(position, step.recent, legal, step.glance);
            const std::vector<double> club = HumanMoveProbabilities(moves, 1600);
            const std::vector<double> expert = HumanMoveProbabilities(moves, 2200);

            StepView view;
            view.legalMoves = static_cast<int>(legal.size());
            for (size_t i = 0; i < legal.size(); ++i)
            {
                const Move& move = legal[i];
                if (SameMove(move, step.solution))
                {
                    view.surprise = -std::log(std::max(1e-6, club[i]));
                    view.expertSurprise = -std::log(std::max(1e-6, expert[i]));
                    view.firstLoss = moves[i][0];
                    view.thirdLoss = moves[i][2];
                    view.glanceLoss = moves[i][3];
                    continue;
                }
                view.temptation = std::max(view.temptation, club[i]);
                view.otherChecks += position.GivesCheck(move) ? 1 : 0;
                view.otherCaptures += position.IsCapture(move) ? 1 : 0;
            }

            const Move& move = step.solution;
            const Position after = position.After(move);
            const int forward = (move.from.row - move.to.row) * (position.Turn() == PieceColor::White ? 1 : -1);
            view.legalReplies = static_cast<int>(after.LegalMoves().size());
            view.check = after.InCheck();
            view.capture = position.IsCapture(move);
            view.captured = PieceValue(position.CapturedType(move));
            view.quiet = !view.check && !view.capture && move.promotion == PieceType::None;
            view.retreat = position.At(move.from).type != PieceType::Pawn && forward < 0;
            view.offered = std::max(0, -position.ExchangeGain(move));
            return view;
        }
    }

    RatingFeatures DescribePuzzle(const std::vector<SolverStep>& steps)
    {
        RatingFeatures row;
        row.fill(0.0f);
        if (steps.empty())
            return row;

        std::vector<StepView> views;
        views.reserve(steps.size());
        for (const SolverStep& step : steps)
            views.push_back(ViewStep(step));

        const SolverStep& first = steps.front();
        const SolverStep& last = steps.back();
        const Position end = last.position.After(last.solution);
        const PieceColor solver = first.position.Turn();
        int heavyMaterial = 0;
        int queens = 0;
        for (const auto& rank : first.position.Squares())
        {
            for (const Piece& piece : rank)
            {
                heavyMaterial += piece.type == PieceType::Pawn ? 0 : PieceValue(piece.type);
                queens += piece.type == PieceType::Queen ? 1 : 0;
            }
        }

        const auto total = [&views](auto value) {
            double sum = 0.0;
            for (const StepView& view : views)
                sum += static_cast<double>(value(view));
            return sum;
        };
        const auto most = [&views](auto value) {
            double highest = 0.0;
            for (const StepView& view : views)
                highest = std::max(highest, static_cast<double>(value(view)));
            return highest;
        };
        const auto surpriseOf = [&views](size_t index) { return index < views.size() ? views[index].surprise : 0.0; };

        size_t next = 0;
        const auto add = [&row, &next](double value) { row[next++] = static_cast<float>(value); };
        const double count = static_cast<double>(views.size());

        // The puzzle as a whole.
        add(count);
        add(end.IsCheckmate());
        add(first.position.PieceCount());
        add(std::clamp(first.position.MaterialBalance(), -12, 12));
        add(std::clamp(end.Material(solver) - end.Material(Other(solver)) - first.position.MaterialBalance(), -12, 12));
        add(heavyMaterial);
        add(queens);
        add(first.position.InCheck());
        add(first.recent.opponentCaptured);
        add(first.recent.opponentLast && first.recent.opponentLast->to == first.solution.to);

        // How findable the moves are.
        add(total([](const StepView& v) { return v.surprise; }));
        add(most([](const StepView& v) { return v.surprise; }));
        add(surpriseOf(0));
        add(surpriseOf(1));
        add(surpriseOf(2));
        add(views.back().surprise);
        add(total([](const StepView& v) { return v.expertSurprise; }));
        add(views.front().expertSurprise);
        add(total([](const StepView& v) { return v.firstLoss; }));
        add(most([](const StepView& v) { return v.firstLoss; }));
        add(views.front().firstLoss);
        add(views.front().thirdLoss);
        add(views.front().glanceLoss);
        add(most([](const StepView& v) { return v.thirdLoss; }));
        add(most([](const StepView& v) { return v.glanceLoss; }));
        add(total([](const StepView& v) { return v.glanceLoss; }));
        add(views.front().temptation);
        add(most([](const StepView& v) { return v.temptation; }));

        // What kind of moves they are.
        add(total([](const StepView& v) { return v.quiet; }));
        add(views.front().quiet);
        add(total([](const StepView& v) { return v.check; }));
        add(views.front().check);
        add(total([](const StepView& v) { return v.capture; }));
        add(views.front().capture);
        add(views.front().captured);
        add(total([](const StepView& v) { return v.offered > 0; }));
        add(views.front().offered);
        add(most([](const StepView& v) { return v.offered; }));
        add(total([](const StepView& v) { return v.retreat; }));
        add(static_cast<int>(first.position.At(first.solution.from).type));
        add(first.solution.promotion != PieceType::None || last.solution.promotion != PieceType::None);

        // How much there is to calculate.
        add(views.front().legalMoves);
        add(total([](const StepView& v) { return v.legalMoves; }) / count);
        add(views.front().legalReplies);
        add(total([](const StepView& v) { return v.legalReplies; }) / count);
        add(total([](const StepView& v) { return v.legalReplies == 1; }));
        add(views.front().otherChecks);
        add(views.front().otherCaptures);
        return row;
    }

    double EstimateRating(const RatingFeatures& features)
    {
        static const std::vector<size_t> starts = FindTreeStarts();
        double rating = 0.0;
        for (size_t start : starts)
        {
            size_t row = start;
            while (kRows[row].feature >= 0)
            {
                const TreeRow& split = kRows[row];
                const bool above = features[static_cast<size_t>(split.feature)] > split.value;
                row = start + static_cast<size_t>(above ? split.above : split.atMost);
            }
            rating += kRows[row].value;
        }
        return rating;
    }
}
