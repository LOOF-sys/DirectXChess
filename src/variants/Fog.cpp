// Fog of war: a side only sees its own pieces and the squares they reach.

#include "app/ChessApp.h"

ChessApp::FogVisibilityMask ChessApp::BuildFogVisibilityMask(const Board& state, PieceColor perspective) const
{
    FogVisibilityMask visible{};
    auto mark = [&](int row, int col) {
        if (InBounds(row, col))
            visible[static_cast<size_t>(row)][static_cast<size_t>(col)] = true;
        };
    auto markRay = [&](int row, int col, int dr, int dc) {
        row += dr;
        col += dc;
        while (InBounds(row, col))
        {
            mark(row, col);
            if (state[row][col].type != PieceType::None)
                break;
            row += dr;
            col += dc;
        }
        };

    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Piece piece = state[row][col];
            if (piece.color != perspective || piece.type == PieceType::None)
                continue;
            mark(row, col);
            switch (piece.type)
            {
            case PieceType::Pawn:
            {
                const int dir = perspective == PieceColor::White ? -1 : 1;
                mark(row + dir, col - 1);
                mark(row + dir, col + 1);
                // The squares ahead are only seen when the pawn can go there.
                const auto empty = [&](int r) { return InBounds(r, col) && state[r][col].type == PieceType::None; };
                if (empty(row + dir))
                {
                    mark(row + dir, col);
                    if (row == (perspective == PieceColor::White ? 6 : 1) && empty(row + 2 * dir))
                        mark(row + 2 * dir, col);
                }
                break;
            }
            case PieceType::Knight:
            {
                const int offsets[8][2] = {
                    {-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}
                };
                for (const auto& offset : offsets)
                    mark(row + offset[0], col + offset[1]);
                break;
            }
            case PieceType::Bishop:
                markRay(row, col, -1, -1); markRay(row, col, -1, 1);
                markRay(row, col, 1, -1); markRay(row, col, 1, 1);
                break;
            case PieceType::Rook:
                markRay(row, col, -1, 0); markRay(row, col, 1, 0);
                markRay(row, col, 0, -1); markRay(row, col, 0, 1);
                break;
            case PieceType::Queen:
                markRay(row, col, -1, -1); markRay(row, col, -1, 1);
                markRay(row, col, 1, -1); markRay(row, col, 1, 1);
                markRay(row, col, -1, 0); markRay(row, col, 1, 0);
                markRay(row, col, 0, -1); markRay(row, col, 0, 1);
                break;
            case PieceType::King:
                for (int dr = -1; dr <= 1; ++dr)
                    for (int dc = -1; dc <= 1; ++dc)
                        if (dr != 0 || dc != 0)
                            mark(row + dr, col + dc);
                break;
            default:
                break;
            }
        }
    }
    return visible;
}

ChessApp::Board ChessApp::FogMaskedBoard(const Board& state, PieceColor perspective) const
{
    Board masked = state;
    const FogVisibilityMask visible = BuildFogVisibilityMask(state, perspective);
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            if (masked[row][col].color == Opponent(perspective) &&
                !visible[static_cast<size_t>(row)][static_cast<size_t>(col)])
                masked[row][col] = Piece{};
        }
    }
    return masked;
}

std::string ChessApp::MaskChessFenForFog(const std::string& fen, PieceColor perspective) const
{
    Board parsed{};
    PieceColor turn = PieceColor::White;
    Square ep{};
    if (!ChesskitParseFenBoard(fen, parsed, turn, ep))
        return fen;

    std::istringstream input(fen);
    std::string placement, side, castling, epText;
    int halfmove = 0;
    int fullmove = 1;
    if (!(input >> placement >> side >> castling >> epText >> halfmove >> fullmove))
        return fen;

    // An engine needs both kings, and nobody overlooks a check to their own.
    const PieceColor enemy = Opponent(perspective);
    Board masked = FogMaskedBoard(parsed, perspective);
    const bool inCheck = IsKingInCheck(parsed, perspective);
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Piece& piece = parsed[row][col];
            if (piece.color != enemy || piece.type == PieceType::None || masked[row][col].type != PieceType::None)
                continue;
            bool known = piece.type == PieceType::King;
            if (!known && inCheck)
            {
                // Does this very piece give the check? All others only block.
                Board probe = parsed;
                for (int r = 0; r < 8; ++r)
                {
                    for (int c = 0; c < 8; ++c)
                    {
                        if (probe[r][c].color == enemy && !(r == row && c == col))
                            probe[r][c] = Piece{ PieceType::Pawn, perspective };
                    }
                }
                known = IsKingInCheck(probe, perspective);
            }
            if (known)
                masked[row][col] = piece;
        }
    }

    // Rights that hang on pieces which cannot be seen would make it invalid.
    const auto has = [&](int row, int col, PieceType type, PieceColor color) {
        return masked[row][col].type == type && masked[row][col].color == color;
    };
    std::string rights;
    for (const char right : castling)
    {
        const PieceColor color = right == 'K' || right == 'Q' ? PieceColor::White : PieceColor::Black;
        const int home = color == PieceColor::White ? 7 : 0;
        const int rook = right == 'K' || right == 'k' ? 7 : 0;
        if (right != '-' && has(home, 4, PieceType::King, color) && has(home, rook, PieceType::Rook, color))
            rights += right;
    }
    if (ep.valid() && !has(ep.row == 2 ? 3 : 4, ep.col, PieceType::Pawn, ep.row == 2 ? PieceColor::Black : PieceColor::White))
        epText = "-";
    return BuildFenFromBoardFields(masked, side, rights.empty() ? "-" : rights, epText, halfmove, fullmove);
}

bool ChessApp::FogHidesPieces() const
{
    // The fog lifts when the game is over and for looking at it afterwards.
    return boardVariant_ == BoardVariant::FogOfWar && !gameOver_ &&
        (appMode_ == AppMode::PlayStockfish || appMode_ == AppMode::EngineVsEngine);
}

std::string ChessApp::PositionForPlayingEngine() const
{
    // An engine only gets to know what its own side sees. If that made it choose
    // an impossible move, it may look at the whole board once.
    const std::string fen = BuildFen();
    return FogHidesPieces() && !fogEngineSeesAll_ ? MaskChessFenForFog(fen, currentTurn_) : fen;
}
