#include "puzzles/PuzzlePosition.h"

namespace puzzles
{
    namespace
    {
        constexpr int kKnightSteps[8][2] = {
            { -2, -1 }, { -2, 1 }, { -1, -2 }, { -1, 2 }, { 1, -2 }, { 1, 2 }, { 2, -1 }, { 2, 1 } };
        // The first four are rook directions, the last four bishop directions.
        constexpr int kRays[8][2] = {
            { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 }, { -1, -1 }, { -1, 1 }, { 1, -1 }, { 1, 1 } };

        bool OnBoard(int row, int col)
        {
            return row >= 0 && row < 8 && col >= 0 && col < 8;
        }

        int Forward(PieceColor color)
        {
            return color == PieceColor::White ? -1 : 1;
        }

        char FenLetter(const Piece& piece)
        {
            char letter = '?';
            switch (piece.type)
            {
            case PieceType::Pawn: letter = 'p'; break;
            case PieceType::Knight: letter = 'n'; break;
            case PieceType::Bishop: letter = 'b'; break;
            case PieceType::Rook: letter = 'r'; break;
            case PieceType::Queen: letter = 'q'; break;
            case PieceType::King: letter = 'k'; break;
            default: break;
            }
            return piece.color == PieceColor::White
                ? static_cast<char>(std::toupper(static_cast<unsigned char>(letter)))
                : letter;
        }

        PieceType TypeFromLetter(char letter)
        {
            switch (std::tolower(static_cast<unsigned char>(letter)))
            {
            case 'p': return PieceType::Pawn;
            case 'n': return PieceType::Knight;
            case 'b': return PieceType::Bishop;
            case 'r': return PieceType::Rook;
            case 'q': return PieceType::Queen;
            case 'k': return PieceType::King;
            default: return PieceType::None;
            }
        }

        // Slider and leaper attacks from one square on an arbitrary board.
        template <typename Visit>
        void ForEachAttack(const Board& board, Square from, Visit visit)
        {
            const Piece piece = board[from.row][from.col];
            switch (piece.type)
            {
            case PieceType::Pawn:
                for (int dc : { -1, 1 })
                {
                    if (OnBoard(from.row + Forward(piece.color), from.col + dc))
                        visit(Square{ from.row + Forward(piece.color), from.col + dc });
                }
                return;
            case PieceType::Knight:
                for (const auto& step : kKnightSteps)
                {
                    if (OnBoard(from.row + step[0], from.col + step[1]))
                        visit(Square{ from.row + step[0], from.col + step[1] });
                }
                return;
            case PieceType::King:
                for (const auto& step : kRays)
                {
                    if (OnBoard(from.row + step[0], from.col + step[1]))
                        visit(Square{ from.row + step[0], from.col + step[1] });
                }
                return;
            case PieceType::Bishop:
            case PieceType::Rook:
            case PieceType::Queen:
            {
                const int first = piece.type == PieceType::Bishop ? 4 : 0;
                const int last = piece.type == PieceType::Rook ? 4 : 8;
                for (int i = first; i < last; ++i)
                {
                    int row = from.row + kRays[i][0];
                    int col = from.col + kRays[i][1];
                    while (OnBoard(row, col))
                    {
                        visit(Square{ row, col });
                        if (board[row][col].type != PieceType::None)
                            break;
                        row += kRays[i][0];
                        col += kRays[i][1];
                    }
                }
                return;
            }
            default:
                return;
            }
        }
    }

    int PieceValue(PieceType type)
    {
        switch (type)
        {
        case PieceType::Pawn: return 1;
        case PieceType::Knight: return 3;
        case PieceType::Bishop: return 3;
        case PieceType::Rook: return 5;
        case PieceType::Queen: return 9;
        default: return 0;
        }
    }

    std::string SquareName(Square square)
    {
        if (!square.valid())
            return "-";
        return std::string{ static_cast<char>('a' + square.col), static_cast<char>('8' - square.row) };
    }

    std::string MoveToUci(const Move& move)
    {
        std::string text = SquareName(move.from) + SquareName(move.to);
        if (move.promotion != PieceType::None)
            text.push_back(FenLetter(Piece{ move.promotion, PieceColor::Black }));
        return text;
    }

    bool SameMove(const Move& a, const Move& b)
    {
        return a.from == b.from && a.to == b.to && a.promotion == b.promotion;
    }

    Position::Position()
    {
        constexpr PieceType backRank[8] = {
            PieceType::Rook, PieceType::Knight, PieceType::Bishop, PieceType::Queen,
            PieceType::King, PieceType::Bishop, PieceType::Knight, PieceType::Rook };
        for (int col = 0; col < 8; ++col)
        {
            board_[0][col] = Piece{ backRank[col], PieceColor::Black };
            board_[1][col] = Piece{ PieceType::Pawn, PieceColor::Black };
            board_[6][col] = Piece{ PieceType::Pawn, PieceColor::White };
            board_[7][col] = Piece{ backRank[col], PieceColor::White };
        }
    }

    std::optional<Position> Position::FromFen(const std::string& fen)
    {
        std::istringstream input(fen);
        std::string placement;
        std::string side;
        std::string castling;
        std::string enPassant;
        if (!(input >> placement >> side >> castling >> enPassant))
            return std::nullopt;

        Position position;
        position.board_ = Board{};
        position.castling_ = CastlingRights{ false, false, false, false };

        int row = 0;
        int col = 0;
        int whiteKings = 0;
        int blackKings = 0;
        for (char ch : placement)
        {
            if (ch == '/')
            {
                if (col != 8 || ++row > 7)
                    return std::nullopt;
                col = 0;
                continue;
            }
            if (ch >= '1' && ch <= '8')
            {
                col += ch - '0';
                if (col > 8)
                    return std::nullopt;
                continue;
            }
            const PieceType type = TypeFromLetter(ch);
            if (type == PieceType::None || col > 7)
                return std::nullopt;
            const PieceColor color = std::isupper(static_cast<unsigned char>(ch))
                ? PieceColor::White : PieceColor::Black;
            if (type == PieceType::Pawn && (row == 0 || row == 7))
                return std::nullopt;
            if (type == PieceType::King)
                ++(color == PieceColor::White ? whiteKings : blackKings);
            position.board_[row][col++] = Piece{ type, color };
        }
        if (row != 7 || col != 8 || whiteKings != 1 || blackKings != 1)
            return std::nullopt;

        if (side != "w" && side != "b")
            return std::nullopt;
        position.turn_ = side == "w" ? PieceColor::White : PieceColor::Black;

        const auto has = [&position](int r, int c, PieceType type, PieceColor color) {
            const Piece& piece = position.board_[r][c];
            return piece.type == type && piece.color == color;
        };
        const bool whiteKingHome = has(7, 4, PieceType::King, PieceColor::White);
        const bool blackKingHome = has(0, 4, PieceType::King, PieceColor::Black);
        position.castling_.whiteKingSide = castling.find('K') != std::string::npos &&
            whiteKingHome && has(7, 7, PieceType::Rook, PieceColor::White);
        position.castling_.whiteQueenSide = castling.find('Q') != std::string::npos &&
            whiteKingHome && has(7, 0, PieceType::Rook, PieceColor::White);
        position.castling_.blackKingSide = castling.find('k') != std::string::npos &&
            blackKingHome && has(0, 7, PieceType::Rook, PieceColor::Black);
        position.castling_.blackQueenSide = castling.find('q') != std::string::npos &&
            blackKingHome && has(0, 0, PieceType::Rook, PieceColor::Black);

        if (enPassant.size() == 2 && enPassant[0] >= 'a' && enPassant[0] <= 'h')
        {
            const Square target{ '8' - enPassant[1], enPassant[0] - 'a' };
            const int expectedRow = position.turn_ == PieceColor::White ? 2 : 5;
            const int pawnRow = target.row - Forward(position.turn_);
            if (target.row == expectedRow && has(pawnRow, target.col, PieceType::Pawn, Other(position.turn_)))
                position.enPassant_ = target;
        }

        int halfmove = 0;
        int fullmove = 1;
        if (input >> halfmove)
            position.halfmoveClock_ = std::max(0, halfmove);
        if (input >> fullmove)
            position.fullmoveNumber_ = std::max(1, fullmove);

        if (position.InCheck(Other(position.turn_)))
            return std::nullopt;
        return position;
    }

    std::string Position::Key() const
    {
        std::string text;
        text.reserve(80);
        for (int row = 0; row < 8; ++row)
        {
            int empty = 0;
            for (int col = 0; col < 8; ++col)
            {
                const Piece& piece = board_[row][col];
                if (piece.type == PieceType::None)
                {
                    ++empty;
                    continue;
                }
                if (empty > 0)
                    text.push_back(static_cast<char>('0' + empty));
                empty = 0;
                text.push_back(FenLetter(piece));
            }
            if (empty > 0)
                text.push_back(static_cast<char>('0' + empty));
            if (row < 7)
                text.push_back('/');
        }
        text += turn_ == PieceColor::White ? " w " : " b ";

        const size_t beforeCastling = text.size();
        if (castling_.whiteKingSide) text.push_back('K');
        if (castling_.whiteQueenSide) text.push_back('Q');
        if (castling_.blackKingSide) text.push_back('k');
        if (castling_.blackQueenSide) text.push_back('q');
        if (text.size() == beforeCastling)
            text.push_back('-');
        text.push_back(' ');

        // Only name the en-passant square when a pawn could really capture there.
        bool capturable = false;
        if (enPassant_.valid())
        {
            const int pawnRow = enPassant_.row - Forward(turn_);
            for (int dc : { -1, 1 })
            {
                if (OnBoard(pawnRow, enPassant_.col + dc))
                {
                    const Piece& pawn = board_[pawnRow][enPassant_.col + dc];
                    capturable = capturable || (pawn.type == PieceType::Pawn && pawn.color == turn_);
                }
            }
        }
        text += capturable ? SquareName(enPassant_) : "-";
        return text;
    }

    std::string Position::Fen() const
    {
        return Key() + " " + std::to_string(halfmoveClock_) + " " + std::to_string(fullmoveNumber_);
    }

    // -----------------------------------------------------------------------
    // Moves
    // -----------------------------------------------------------------------

    void Position::AddPseudoMoves(Square from, std::vector<Move>& moves) const
    {
        const Piece piece = At(from);
        if (piece.type == PieceType::Pawn)
        {
            const int dir = Forward(piece.color);
            const int startRow = piece.color == PieceColor::White ? 6 : 1;
            const auto add = [&](Square to) {
                if (to.row == 0 || to.row == 7)
                {
                    for (PieceType promotion : { PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight })
                        moves.push_back(Move{ from, to, promotion });
                }
                else
                {
                    moves.push_back(Move{ from, to });
                }
            };

            const Square one{ from.row + dir, from.col };
            if (one.valid() && At(one).type == PieceType::None)
            {
                add(one);
                const Square two{ from.row + 2 * dir, from.col };
                if (from.row == startRow && At(two).type == PieceType::None)
                    add(two);
            }
            for (int dc : { -1, 1 })
            {
                const Square to{ from.row + dir, from.col + dc };
                if (!to.valid())
                    continue;
                if (At(to).type != PieceType::None && At(to).color != piece.color)
                {
                    add(to);
                }
                else if (to == enPassant_)
                {
                    Move move{ from, to };
                    move.enPassant = true;
                    moves.push_back(move);
                }
            }
            return;
        }

        ForEachAttack(board_, from, [&](Square to) {
            if (At(to).type == PieceType::None || At(to).color != piece.color)
                moves.push_back(Move{ from, to });
        });
    }

    void Position::AddCastling(std::vector<Move>& moves) const
    {
        const bool white = turn_ == PieceColor::White;
        const int row = white ? 7 : 0;
        const bool kingSide = white ? castling_.whiteKingSide : castling_.blackKingSide;
        const bool queenSide = white ? castling_.whiteQueenSide : castling_.blackQueenSide;
        if ((!kingSide && !queenSide) || InCheck())
            return;

        const auto empty = [&](int col) { return board_[row][col].type == PieceType::None; };
        const auto safe = [&](int col) { return !IsAttacked(Square{ row, col }, Other(turn_)); };
        if (kingSide && empty(5) && empty(6) && safe(5) && safe(6))
        {
            Move move{ Square{ row, 4 }, Square{ row, 6 } };
            move.castleKingSide = true;
            moves.push_back(move);
        }
        if (queenSide && empty(1) && empty(2) && empty(3) && safe(3) && safe(2))
        {
            Move move{ Square{ row, 4 }, Square{ row, 2 } };
            move.castleQueenSide = true;
            moves.push_back(move);
        }
    }

    void Position::MovePieces(Board& board, const Move& move)
    {
        Piece moving = board[move.from.row][move.from.col];
        board[move.from.row][move.from.col] = Piece{};
        if (move.enPassant)
            board[move.from.row][move.to.col] = Piece{};
        if (move.castleKingSide)
            std::swap(board[move.from.row][7], board[move.from.row][5]);
        if (move.castleQueenSide)
            std::swap(board[move.from.row][0], board[move.from.row][3]);
        if (move.promotion != PieceType::None)
            moving.type = move.promotion;
        board[move.to.row][move.to.col] = moving;
    }

    bool Position::LeavesKingSafe(const Move& move) const
    {
        Board after = board_;
        MovePieces(after, move);
        return !IsAttackedOn(after, FindKing(after, turn_), Other(turn_));
    }

    std::vector<Move> Position::LegalMoves() const
    {
        std::vector<Move> pseudo;
        pseudo.reserve(64);
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                if (board_[row][col].type != PieceType::None && board_[row][col].color == turn_)
                    AddPseudoMoves(Square{ row, col }, pseudo);
            }
        }
        AddCastling(pseudo);
        pseudo.erase(std::remove_if(pseudo.begin(), pseudo.end(),
            [this](const Move& move) { return !LeavesKingSafe(move); }), pseudo.end());
        return pseudo;
    }

    bool Position::HasLegalMove() const
    {
        std::vector<Move> pseudo;
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                if (board_[row][col].type == PieceType::None || board_[row][col].color != turn_)
                    continue;
                pseudo.clear();
                AddPseudoMoves(Square{ row, col }, pseudo);
                if (std::any_of(pseudo.begin(), pseudo.end(), [this](const Move& move) { return LeavesKingSafe(move); }))
                    return true;
            }
        }
        // Whenever castling is legal the king can also step sideways.
        return false;
    }

    void Position::Play(const Move& move)
    {
        const Piece moving = At(move.from);
        const bool resetsClock = moving.type == PieceType::Pawn || IsCapture(move);
        MovePieces(board_, move);

        const auto touch = [this](Square square) {
            if (square == Square{ 7, 4 }) castling_.whiteKingSide = castling_.whiteQueenSide = false;
            if (square == Square{ 0, 4 }) castling_.blackKingSide = castling_.blackQueenSide = false;
            if (square == Square{ 7, 7 }) castling_.whiteKingSide = false;
            if (square == Square{ 7, 0 }) castling_.whiteQueenSide = false;
            if (square == Square{ 0, 7 }) castling_.blackKingSide = false;
            if (square == Square{ 0, 0 }) castling_.blackQueenSide = false;
        };
        touch(move.from);
        touch(move.to);

        enPassant_ = Square{};
        if (moving.type == PieceType::Pawn && std::abs(move.to.row - move.from.row) == 2)
            enPassant_ = Square{ (move.from.row + move.to.row) / 2, move.from.col };

        halfmoveClock_ = resetsClock ? 0 : halfmoveClock_ + 1;
        if (turn_ == PieceColor::Black)
            ++fullmoveNumber_;
        turn_ = Other(turn_);
    }

    Position Position::After(const Move& move) const
    {
        Position next = *this;
        next.Play(move);
        return next;
    }

    bool Position::IsCapture(const Move& move) const
    {
        return move.enPassant || At(move.to).type != PieceType::None;
    }

    PieceType Position::CapturedType(const Move& move) const
    {
        return move.enPassant ? PieceType::Pawn : At(move.to).type;
    }

    bool Position::GivesCheck(const Move& move) const
    {
        Board after = board_;
        MovePieces(after, move);
        return IsAttackedOn(after, FindKing(after, Other(turn_)), turn_);
    }

    // -----------------------------------------------------------------------
    // Attacks and material
    // -----------------------------------------------------------------------

    Square Position::FindKing(const Board& board, PieceColor color)
    {
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                if (board[row][col].type == PieceType::King && board[row][col].color == color)
                    return Square{ row, col };
            }
        }
        return {};
    }

    Square Position::King(PieceColor color) const
    {
        return FindKing(board_, color);
    }

    void Position::CollectAttackers(const Board& board, Square target, PieceColor by, std::vector<Square>& out)
    {
        const auto isPiece = [&](int row, int col, PieceType type) {
            return OnBoard(row, col) && board[row][col].type == type && board[row][col].color == by;
        };
        for (int dc : { -1, 1 })
        {
            if (isPiece(target.row - Forward(by), target.col + dc, PieceType::Pawn))
                out.push_back(Square{ target.row - Forward(by), target.col + dc });
        }
        for (const auto& step : kKnightSteps)
        {
            if (isPiece(target.row + step[0], target.col + step[1], PieceType::Knight))
                out.push_back(Square{ target.row + step[0], target.col + step[1] });
        }
        for (int i = 0; i < 8; ++i)
        {
            int row = target.row + kRays[i][0];
            int col = target.col + kRays[i][1];
            if (isPiece(row, col, PieceType::King))
                out.push_back(Square{ row, col });
            while (OnBoard(row, col) && board[row][col].type == PieceType::None)
            {
                row += kRays[i][0];
                col += kRays[i][1];
            }
            if (isPiece(row, col, PieceType::Queen) || isPiece(row, col, i < 4 ? PieceType::Rook : PieceType::Bishop))
                out.push_back(Square{ row, col });
        }
    }

    bool Position::IsAttackedOn(const Board& board, Square target, PieceColor by)
    {
        const auto isPiece = [&](int row, int col, PieceType type) {
            return OnBoard(row, col) && board[row][col].type == type && board[row][col].color == by;
        };
        for (int dc : { -1, 1 })
        {
            if (isPiece(target.row - Forward(by), target.col + dc, PieceType::Pawn))
                return true;
        }
        for (const auto& step : kKnightSteps)
        {
            if (isPiece(target.row + step[0], target.col + step[1], PieceType::Knight))
                return true;
        }
        for (int i = 0; i < 8; ++i)
        {
            int row = target.row + kRays[i][0];
            int col = target.col + kRays[i][1];
            if (isPiece(row, col, PieceType::King))
                return true;
            while (OnBoard(row, col) && board[row][col].type == PieceType::None)
            {
                row += kRays[i][0];
                col += kRays[i][1];
            }
            if (isPiece(row, col, PieceType::Queen) || isPiece(row, col, i < 4 ? PieceType::Rook : PieceType::Bishop))
                return true;
        }
        return false;
    }

    bool Position::InCheck(PieceColor color) const
    {
        return IsAttackedOn(board_, FindKing(board_, color), Other(color));
    }

    bool Position::IsAttacked(Square target, PieceColor by) const
    {
        return IsAttackedOn(board_, target, by);
    }

    std::vector<Square> Position::Attackers(Square target, PieceColor by) const
    {
        std::vector<Square> attackers;
        CollectAttackers(board_, target, by, attackers);
        return attackers;
    }

    std::vector<Square> Position::AttackedFrom(Square from) const
    {
        std::vector<Square> squares;
        ForEachAttack(board_, from, [&squares](Square to) { squares.push_back(to); });
        return squares;
    }

    int Position::Material(PieceColor color) const
    {
        int total = 0;
        for (const auto& row : board_)
        {
            for (const Piece& piece : row)
            {
                if (piece.color == color)
                    total += PieceValue(piece.type);
            }
        }
        return total;
    }

    int Position::PieceCount() const
    {
        int count = 0;
        for (const auto& row : board_)
        {
            for (const Piece& piece : row)
                count += piece.type != PieceType::None ? 1 : 0;
        }
        return count;
    }

    bool Position::IsInsufficientMaterial() const
    {
        int knights = 0;
        int bishops = 0;
        int lightBishops = 0;
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                switch (board_[row][col].type)
                {
                case PieceType::None:
                case PieceType::King:
                    break;
                case PieceType::Knight:
                    ++knights;
                    break;
                case PieceType::Bishop:
                    ++bishops;
                    lightBishops += (row + col) % 2 == 0 ? 1 : 0;
                    break;
                default:
                    return false;
                }
            }
        }
        if (knights == 0)
            return lightBishops == 0 || lightBishops == bishops;
        return knights == 1 && bishops == 0;
    }

    int Position::WinByCapturing(Board board, Square target, PieceColor by)
    {
        std::vector<Square> attackers;
        CollectAttackers(board, target, by, attackers);
        if (attackers.empty())
            return 0;
        // The king joins in last, and only when nothing can take back.
        const auto worth = [&board](Square square) {
            const PieceType type = board[square.row][square.col].type;
            return type == PieceType::King ? 100 : PieceValue(type);
        };
        const Square cheapest = *std::min_element(attackers.begin(), attackers.end(),
            [&worth](Square a, Square b) { return worth(a) < worth(b); });
        const bool king = board[cheapest.row][cheapest.col].type == PieceType::King;
        const int won = PieceValue(board[target.row][target.col].type);
        MovePieces(board, Move{ cheapest, target });
        if (king)
            return IsAttackedOn(board, target, Other(by)) ? 0 : won;
        return std::max(0, won - WinByCapturing(board, target, Other(by)));
    }

    int Position::ExchangeThreat(Square target) const
    {
        return WinByCapturing(board_, target, Other(At(target).color));
    }

    int Position::ExchangeGain(const Move& move) const
    {
        Board after = board_;
        MovePieces(after, move);
        int won = PieceValue(CapturedType(move));
        if (move.promotion != PieceType::None)
            won += PieceValue(move.promotion) - PieceValue(PieceType::Pawn);
        return won - WinByCapturing(after, move.to, Other(turn_));
    }

    // -----------------------------------------------------------------------
    // Notation
    // -----------------------------------------------------------------------

    std::optional<Move> Position::FromUci(const std::string& uci) const
    {
        if (uci.size() != 4 && uci.size() != 5)
            return std::nullopt;
        for (const Move& move : LegalMoves())
        {
            if (MoveToUci(move) == uci)
                return move;
        }
        return std::nullopt;
    }

    std::string Position::San(const Move& move) const
    {
        const Piece moving = At(move.from);
        std::string san;
        if (move.castleKingSide)
        {
            san = "O-O";
        }
        else if (move.castleQueenSide)
        {
            san = "O-O-O";
        }
        else
        {
            const bool capture = IsCapture(move);
            if (moving.type == PieceType::Pawn)
            {
                if (capture)
                    san.push_back(static_cast<char>('a' + move.from.col));
            }
            else
            {
                san.push_back(FenLetter(Piece{ moving.type, PieceColor::White }));
                bool ambiguous = false;
                bool sameFile = false;
                bool sameRank = false;
                for (Square other : Attackers(move.to, moving.color))
                {
                    if (other == move.from || At(other).type != moving.type || !LeavesKingSafe(Move{ other, move.to }))
                        continue;
                    ambiguous = true;
                    sameFile = sameFile || other.col == move.from.col;
                    sameRank = sameRank || other.row == move.from.row;
                }
                if (ambiguous && (!sameFile || sameRank))
                    san.push_back(static_cast<char>('a' + move.from.col));
                if (ambiguous && sameFile)
                    san.push_back(static_cast<char>('8' - move.from.row));
            }
            if (capture)
                san.push_back('x');
            san += SquareName(move.to);
            if (move.promotion != PieceType::None)
            {
                san.push_back('=');
                san.push_back(FenLetter(Piece{ move.promotion, PieceColor::White }));
            }
        }

        const Position next = After(move);
        if (next.InCheck())
            san.push_back(next.HasLegalMove() ? '+' : '#');
        return san;
    }

    std::optional<Move> Position::FromSan(const std::string& san) const
    {
        const auto bare = [](std::string text) {
            while (!text.empty() && std::strchr("+#!?", text.back()))
                text.pop_back();
            return text;
        };
        const std::string wanted = bare(san);
        if (wanted.size() < 2)
            return std::nullopt;
        // Compare only moves of the named piece: writing SAN is the slow part.
        const char first = wanted[0];
        for (const Move& move : LegalMoves())
        {
            const PieceType type = At(move.from).type;
            const bool castles = move.castleKingSide || move.castleQueenSide;
            const char letter = castles ? 'O' : type == PieceType::Pawn
                ? static_cast<char>('a' + move.from.col) : FenLetter(Piece{ type, PieceColor::White });
            if (letter == first && bare(San(move)) == wanted)
                return move;
        }
        return std::nullopt;
    }
}
