// Converts engine principal variations (UCI) into SAN for display.

#include "app/ChessApp.h"

namespace
{
    char PieceLetter(PieceType type)
    {
        switch (type)
        {
        case PieceType::King: return 'K';
        case PieceType::Queen: return 'Q';
        case PieceType::Rook: return 'R';
        case PieceType::Bishop: return 'B';
        case PieceType::Knight: return 'N';
        default: return '\0';
        }
    }

    std::string LowerAscii(std::string text)
    {
        std::transform(text.begin(), text.end(), text.begin(),
            [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        return text;
    }
}

std::vector<std::string> ChessApp::PvToSan(const std::string& fen, const std::vector<std::string>& uciMoves) const
{
    std::vector<std::string> sanMoves;
    Board board{};
    PieceColor turn = PieceColor::None;
    Square enPassant{};
    if (!ChesskitParseFenBoard(fen, board, turn, enPassant) || turn == PieceColor::None)
        return sanMoves;

    for (const std::string& rawMove : uciMoves)
    {
        const std::string uci = LowerAscii(rawMove);
        if (uci.size() < 4)
            break;

        const Square from = UciToSquare(uci, 0);
        const Square to = UciToSquare(uci, 2);
        if (!from.valid() || !to.valid())
            break;

        const Piece moving = board[from.row][from.col];
        if (moving.type == PieceType::None || moving.color != turn)
            break;

        const bool castling = moving.type == PieceType::King && std::abs(to.col - from.col) == 2;
        const std::vector<std::string> legal = ChesskitLegalUciMovesFromBoard(board, turn, enPassant);
        // The helper generator does not produce castling; trust the engine there.
        if (!castling && std::find(legal.begin(), legal.end(), uci) == legal.end())
            break;

        std::string san;
        if (castling)
        {
            san = to.col > from.col ? "O-O" : "O-O-O";
        }
        else
        {
            const bool capture = board[to.row][to.col].type != PieceType::None ||
                (moving.type == PieceType::Pawn && from.col != to.col);
            const std::string fromName = SquareToUci(from);
            const std::string toName = SquareToUci(to);

            if (moving.type == PieceType::Pawn)
            {
                if (capture)
                    san += fromName[0];
            }
            else
            {
                san += PieceLetter(moving.type);

                bool ambiguous = false;
                bool sharesFile = false;
                bool sharesRank = false;
                for (const std::string& other : legal)
                {
                    if (other.size() < 4 || other.compare(2, 2, toName) != 0 || other.compare(0, 2, fromName) == 0)
                        continue;
                    const Square otherFrom = UciToSquare(other, 0);
                    if (!otherFrom.valid() || board[otherFrom.row][otherFrom.col].type != moving.type)
                        continue;
                    ambiguous = true;
                    sharesFile = sharesFile || otherFrom.col == from.col;
                    sharesRank = sharesRank || otherFrom.row == from.row;
                }
                if (ambiguous)
                {
                    if (!sharesFile)
                        san += fromName[0];
                    else if (!sharesRank)
                        san += fromName[1];
                    else
                        san += fromName;
                }
            }

            if (capture)
                san += 'x';
            san += toName;
            if (uci.size() >= 5)
            {
                san += '=';
                san += static_cast<char>(std::toupper(static_cast<unsigned char>(uci[4])));
            }
        }

        Board after = board;
        Square nextEnPassant = enPassant;
        ChesskitApplyUciMoveToBoard(after, uci, nextEnPassant);
        const PieceColor next = Opponent(turn);
        if (IsKingInCheck(after, next))
            san += ChesskitLegalUciMovesFromBoard(after, next, nextEnPassant).empty() ? "#" : "+";

        sanMoves.push_back(san);
        board = after;
        turn = next;
        enPassant = nextEnPassant;
    }
    return sanMoves;
}
