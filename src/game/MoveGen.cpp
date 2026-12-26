// Chess move generation, attack detection and basic board queries.

#include "app/ChessApp.h"

std::vector<Move> ChessApp::GenerateLegalMovesFrom(Square from) const
{
    thread_local int legalMoveGenerationDepth = 0;
    if (legalMoveGenerationDepth > 32)
    {
        AddDebugLogLine("!! GenerateLegalMovesFrom recursion guard tripped");
        return {};
    }

    struct LegalMoveGenerationGuard
    {
        int& depth;
        explicit LegalMoveGenerationGuard(int& d) : depth(d) { ++depth; }
        ~LegalMoveGenerationGuard() { --depth; }
    } legalGuard(legalMoveGenerationDepth);

    std::vector<Move> legal;
    if (!from.valid())
        return legal;

    const Piece piece = board_[from.row][from.col];
    if (piece.type == PieceType::None)
        return legal;

    std::vector<Move> pseudo = GeneratePseudoMovesFrom(from);
    legal.reserve(pseudo.size());

    for (const Move& move : pseudo)
    {
        Board testBoard = board_;
        ApplyMoveToBoard(testBoard, move);
        if (!IsKingInCheck(testBoard, piece.color))
            legal.push_back(move);
    }

    return legal;
}

bool ChessApp::HasAnyLegalMoves(PieceColor color) const
{
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            if (board_[row][col].type != PieceType::None && board_[row][col].color == color)
            {
                if (!GenerateLegalMovesFrom(Square{ row, col }).empty())
                    return true;
            }
        }
    }
    return false;
}

std::vector<Move> ChessApp::GeneratePseudoMovesFrom(Square from) const
{
    std::vector<Move> moves;
    const Piece piece = board_[from.row][from.col];

    switch (piece.type)
    {
    case PieceType::Pawn:
        AddPawnMoves(moves, from, piece.color);
        break;
    case PieceType::Knight:
        AddKnightMoves(moves, from, piece.color);
        break;
    case PieceType::Bishop:
        AddSlidingMoves(moves, from, piece.color, bishopDirections_, 4);
        break;
    case PieceType::Rook:
        AddSlidingMoves(moves, from, piece.color, rookDirections_, 4);
        break;
    case PieceType::Queen:
        AddSlidingMoves(moves, from, piece.color, queenDirections_, 8);
        break;
    case PieceType::King:
        AddKingMoves(moves, from, piece.color);
        break;
    default:
        break;
    }

    return moves;
}

void ChessApp::AddPawnMoves(std::vector<Move>& moves, Square from, PieceColor color) const
{
    const int dir = color == PieceColor::White ? -1 : 1;
    const int startRow = color == PieceColor::White ? 6 : 1;
    const int promotionRow = color == PieceColor::White ? 0 : 7;

    const int oneRow = from.row + dir;
    if (InBounds(oneRow, from.col) && board_[oneRow][from.col].type == PieceType::None)
    {
        AddPawnMoveWithPromotion(moves, from, Square{ oneRow, from.col }, promotionRow);

        const int twoRow = from.row + dir * 2;
        if (from.row == startRow && InBounds(twoRow, from.col) && board_[twoRow][from.col].type == PieceType::None)
            moves.push_back(Move{ from, Square{ twoRow, from.col } });
    }

    for (int dc : { -1, 1 })
    {
        const int targetRow = from.row + dir;
        const int targetCol = from.col + dc;
        if (!InBounds(targetRow, targetCol))
            continue;

        const Piece& target = board_[targetRow][targetCol];
        if (target.type != PieceType::None && target.color == Opponent(color) && target.type != PieceType::King)
            AddPawnMoveWithPromotion(moves, from, Square{ targetRow, targetCol }, promotionRow);

        if (enPassantTarget_.valid() && enPassantTarget_.row == targetRow && enPassantTarget_.col == targetCol)
        {
            const Piece& capturedPawn = board_[from.row][targetCol];
            if (capturedPawn.type == PieceType::Pawn && capturedPawn.color == Opponent(color))
            {
                Move move{ from, Square{ targetRow, targetCol } };
                move.enPassant = true;
                moves.push_back(move);
            }
        }
    }
}

void ChessApp::AddPawnMoveWithPromotion(std::vector<Move>& moves, Square from, Square to, int promotionRow) const
{
    if (to.row != promotionRow)
    {
        moves.push_back(Move{ from, to });
        return;
    }

    // Queen first, so a normal user click auto-queens. UCI parsing can still accept underpromotions from Stockfish.
    for (PieceType promotion : { PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight })
    {
        Move move{ from, to };
        move.promotion = promotion;
        moves.push_back(move);
    }
}

void ChessApp::AddKnightMoves(std::vector<Move>& moves, Square from, PieceColor color) const
{
    static const int offsets[8][2] = {
        { -2, -1 }, { -2, 1 }, { -1, -2 }, { -1, 2 },
        { 1, -2 }, { 1, 2 }, { 2, -1 }, { 2, 1 }
    };

    for (const auto& offset : offsets)
    {
        const int row = from.row + offset[0];
        const int col = from.col + offset[1];
        if (CanMoveTo(row, col, color))
            moves.push_back(Move{ from, Square{ row, col } });
    }
}

void ChessApp::AddSlidingMoves(std::vector<Move>& moves, Square from, PieceColor color, const int directions[][2], int count) const
{
    for (int i = 0; i < count; ++i)
    {
        int row = from.row + directions[i][0];
        int col = from.col + directions[i][1];

        while (InBounds(row, col))
        {
            const Piece& target = board_[row][col];
            if (target.type == PieceType::None)
            {
                moves.push_back(Move{ from, Square{ row, col } });
            }
            else
            {
                if (target.color != color && target.type != PieceType::King)
                    moves.push_back(Move{ from, Square{ row, col } });
                break;
            }

            row += directions[i][0];
            col += directions[i][1];
        }
    }
}

void ChessApp::AddKingMoves(std::vector<Move>& moves, Square from, PieceColor color) const
{
    for (int dr = -1; dr <= 1; ++dr)
    {
        for (int dc = -1; dc <= 1; ++dc)
        {
            if (dr == 0 && dc == 0)
                continue;

            const int row = from.row + dr;
            const int col = from.col + dc;
            if (CanMoveTo(row, col, color))
                moves.push_back(Move{ from, Square{ row, col } });
        }
    }

    AddCastlingMoves(moves, from, color);
}

void ChessApp::AddCastlingMoves(std::vector<Move>& moves, Square from, PieceColor color) const
{
    const int row = color == PieceColor::White ? 7 : 0;
    if (from.row != row || from.col != 4)
        return;

    if (IsKingInCheck(board_, color))
        return;

    const PieceColor enemy = Opponent(color);

    const bool canKingSide = color == PieceColor::White ? castlingRights_.whiteKingSide : castlingRights_.blackKingSide;
    if (canKingSide &&
        board_[row][7].type == PieceType::Rook && board_[row][7].color == color &&
        board_[row][5].type == PieceType::None && board_[row][6].type == PieceType::None &&
        !IsSquareAttacked(board_, Square{ row, 5 }, enemy) &&
        !IsSquareAttacked(board_, Square{ row, 6 }, enemy))
    {
        Move move{ from, Square{ row, 6 } };
        move.castleKingSide = true;
        moves.push_back(move);
    }

    const bool canQueenSide = color == PieceColor::White ? castlingRights_.whiteQueenSide : castlingRights_.blackQueenSide;
    if (canQueenSide &&
        board_[row][0].type == PieceType::Rook && board_[row][0].color == color &&
        board_[row][1].type == PieceType::None && board_[row][2].type == PieceType::None && board_[row][3].type == PieceType::None &&
        !IsSquareAttacked(board_, Square{ row, 3 }, enemy) &&
        !IsSquareAttacked(board_, Square{ row, 2 }, enemy))
    {
        Move move{ from, Square{ row, 2 } };
        move.castleQueenSide = true;
        moves.push_back(move);
    }
}

bool ChessApp::IsKingInCheck(const Board& board, PieceColor color) const
{
    Square king = FindKing(board, color);
    if (!king.valid())
        return true;

    return IsSquareAttacked(board, king, Opponent(color));
}

Square ChessApp::FindKing(const Board& board, PieceColor color) const
{
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Piece& piece = board[row][col];
            if (piece.type == PieceType::King && piece.color == color)
                return Square{ row, col };
        }
    }
    return {};
}

bool ChessApp::IsSquareAttacked(const Board& board, Square square, PieceColor byColor) const
{
    if (!square.valid() || byColor == PieceColor::None)
        return false;

    const int pawnDir = byColor == PieceColor::White ? -1 : 1;
    const int pawnSourceRow = square.row - pawnDir;
    for (int dc : { -1, 1 })
    {
        const int pawnSourceCol = square.col + dc;
        if (InBounds(pawnSourceRow, pawnSourceCol))
        {
            const Piece& p = board[pawnSourceRow][pawnSourceCol];
            if (p.type == PieceType::Pawn && p.color == byColor)
                return true;
        }
    }

    static const int knightOffsets[8][2] = {
        { -2, -1 }, { -2, 1 }, { -1, -2 }, { -1, 2 },
        { 1, -2 }, { 1, 2 }, { 2, -1 }, { 2, 1 }
    };
    for (const auto& offset : knightOffsets)
    {
        const int row = square.row + offset[0];
        const int col = square.col + offset[1];
        if (InBounds(row, col))
        {
            const Piece& p = board[row][col];
            if (p.type == PieceType::Knight && p.color == byColor)
                return true;
        }
    }

    if (IsAttackedBySlider(board, square, byColor, bishopDirections_, 4, PieceType::Bishop, PieceType::Queen))
        return true;

    if (IsAttackedBySlider(board, square, byColor, rookDirections_, 4, PieceType::Rook, PieceType::Queen))
        return true;

    for (int dr = -1; dr <= 1; ++dr)
    {
        for (int dc = -1; dc <= 1; ++dc)
        {
            if (dr == 0 && dc == 0)
                continue;

            const int row = square.row + dr;
            const int col = square.col + dc;
            if (InBounds(row, col))
            {
                const Piece& p = board[row][col];
                if (p.type == PieceType::King && p.color == byColor)
                    return true;
            }
        }
    }

    return false;
}

bool ChessApp::IsAttackedBySlider(const Board& board, Square square, PieceColor byColor, const int directions[][2], int count, PieceType sliderA, PieceType sliderB) const
{
    for (int i = 0; i < count; ++i)
    {
        int row = square.row + directions[i][0];
        int col = square.col + directions[i][1];

        while (InBounds(row, col))
        {
            const Piece& p = board[row][col];
            if (p.type != PieceType::None)
            {
                if (p.color == byColor && (p.type == sliderA || p.type == sliderB))
                    return true;
                break;
            }

            row += directions[i][0];
            col += directions[i][1];
        }
    }
    return false;
}

bool ChessApp::CanMoveTo(int row, int col, PieceColor movingColor) const
{
    if (!InBounds(row, col))
        return false;

    const Piece& target = board_[row][col];
    if (target.type == PieceType::King)
        return false;
    return target.type == PieceType::None || target.color != movingColor;
}

char ChessApp::PieceLetter(PieceType type)
{
    switch (type)
    {
    case PieceType::Knight: return 'N';
    case PieceType::Bishop: return 'B';
    case PieceType::Rook: return 'R';
    case PieceType::Queen: return 'Q';
    case PieceType::King: return 'K';
    default: return '\0';
    }
}

int ChessApp::PieceValue(PieceType type)
{
    switch (type)
    {
    case PieceType::Pawn: return 100;
    case PieceType::Knight: return 320;
    case PieceType::Bishop: return 330;
    case PieceType::Rook: return 500;
    case PieceType::Queen: return 900;
    default: return 0;
    }
}

int ChessApp::MaterialScoreFor(PieceColor color) const
{
    int mine = 0;
    int theirs = 0;
    for (const auto& row : board_)
    {
        for (const Piece& piece : row)
        {
            if (piece.type == PieceType::None)
                continue;
            const int value = IsCheckersVariant(boardVariant_)
                ? CheckersMaterialValue(piece.type)
                : PieceValue(piece.type);
            if (piece.color == color)
                mine += value;
            else
                theirs += value;
        }
    }
    return mine - theirs;
}

bool ChessApp::InBounds(int row, int col)
{
    return row >= 0 && row < 8 && col >= 0 && col < 8;
}

PieceColor ChessApp::Opponent(PieceColor color)
{
    if (color == PieceColor::White)
        return PieceColor::Black;
    if (color == PieceColor::Black)
        return PieceColor::White;
    return PieceColor::None;
}

