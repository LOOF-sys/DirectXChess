#pragma once

// Standalone chess position for the puzzle generator. The app's own move
// generator works on live game state, so worker threads cannot use it; this
// class carries everything it needs in one copyable value.

#include "chess/ChessTypes.h"

namespace puzzles
{
    using Board = std::array<std::array<Piece, 8>, 8>;

    inline PieceColor Other(PieceColor color)
    {
        return color == PieceColor::White ? PieceColor::Black : PieceColor::White;
    }

    // Material in pawns: 1, 3, 3, 5, 9. The king counts as 0.
    int PieceValue(PieceType type);

    // "e2", "e7e8q".
    std::string SquareName(Square square);
    std::string MoveToUci(const Move& move);
    bool SameMove(const Move& a, const Move& b);

    class Position
    {
    public:
        // The normal starting position.
        Position();

        // Returns nothing unless the FEN describes a legal-looking position:
        // one king each, no pawns on the back ranks, and the side that just
        // moved not left in check.
        static std::optional<Position> FromFen(const std::string& fen);
        std::string Fen() const;

        // Identifies the position for repetition checks (no move counters).
        std::string Key() const;

        const Board& Squares() const { return board_; }
        const Piece& At(Square square) const { return board_[square.row][square.col]; }
        PieceColor Turn() const { return turn_; }
        const CastlingRights& Castling() const { return castling_; }
        int HalfmoveClock() const { return halfmoveClock_; }
        int FullmoveNumber() const { return fullmoveNumber_; }

        std::vector<Move> LegalMoves() const;
        bool HasLegalMove() const;
        bool InCheck() const { return InCheck(turn_); }
        bool InCheck(PieceColor color) const;
        bool IsCheckmate() const { return InCheck() && !HasLegalMove(); }
        bool IsStalemate() const { return !InCheck() && !HasLegalMove(); }
        bool IsInsufficientMaterial() const;

        void Play(const Move& move);
        Position After(const Move& move) const;

        // Both return nothing when the text is not a legal move here.
        std::optional<Move> FromUci(const std::string& uci) const;
        std::optional<Move> FromSan(const std::string& san) const;
        std::string San(const Move& move) const;

        bool IsCapture(const Move& move) const;
        PieceType CapturedType(const Move& move) const;
        bool GivesCheck(const Move& move) const;

        Square King(PieceColor color) const;
        bool IsAttacked(Square target, PieceColor by) const;
        std::vector<Square> Attackers(Square target, PieceColor by) const;
        // Squares a piece attacks, including squares holding its own side's pieces.
        std::vector<Square> AttackedFrom(Square from) const;

        int Material(PieceColor color) const;
        // Side to move's material minus the opponent's.
        int MaterialBalance() const { return Material(turn_) - Material(Other(turn_)); }
        int PieceCount() const;

        // Material won by a move once every recapture on its target square has
        // been played out (static exchange evaluation, in pawns). Negative when
        // the move puts material en prise.
        int ExchangeGain(const Move& move) const;
        // Material the opponent of the piece on `target` could win by taking it.
        int ExchangeThreat(Square target) const;

    private:
        void AddPseudoMoves(Square from, std::vector<Move>& moves) const;
        void AddCastling(std::vector<Move>& moves) const;
        bool LeavesKingSafe(const Move& move) const;
        static void MovePieces(Board& board, const Move& move);
        static bool IsAttackedOn(const Board& board, Square target, PieceColor by);
        static void CollectAttackers(const Board& board, Square target, PieceColor by, std::vector<Square>& out);
        static Square FindKing(const Board& board, PieceColor color);
        static int WinByCapturing(Board board, Square target, PieceColor by);

        Board board_{};
        PieceColor turn_ = PieceColor::White;
        CastlingRights castling_{};
        Square enPassant_{};
        int halfmoveClock_ = 0;
        int fullmoveNumber_ = 1;
    };
}
