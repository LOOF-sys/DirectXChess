// Checkers / complex-checkers rules, PDN and move generation.

#include "app/ChessApp.h"

std::wstring ChessApp::TrimWideText(const std::wstring& text)
{
    size_t first = 0;
    while (first < text.size() && iswspace(text[first]))
        ++first;
    size_t last = text.size();
    while (last > first && iswspace(text[last - 1]))
        --last;
    return text.substr(first, last - first);
}

std::wstring ChessApp::LowerWideText(std::wstring text)
{
    std::transform(text.begin(), text.end(), text.begin(), [](wchar_t ch) {
        return static_cast<wchar_t>(towlower(ch));
        });
    return text;
}

bool ChessApp::TryParseBoardCoordinate(const std::wstring& token, Square& out)
{
    std::wstring value = TrimWideText(token);
    if (value.size() != 2)
        return false;
    const wchar_t file = static_cast<wchar_t>(towlower(value[0]));
    const wchar_t rank = value[1];
    if (file < L'a' || file > L'h' || rank < L'1' || rank > L'8')
        return false;
    out.col = static_cast<int>(file - L'a');
    out.row = 7 - static_cast<int>(rank - L'1');
    return out.valid();
}

bool ChessApp::IsCheckersPlayableSquare(Square square)
{
    return square.valid() && ((square.row + square.col) & 1) == 1;
}

int ChessApp::CheckersSquareNumber(Square square)
{
    if (!IsCheckersPlayableSquare(square))
        return 0;
    return square.row * 4 + square.col / 2 + 1;
}

Square ChessApp::CheckersSquareFromNumber(int number)
{
    if (number < 1 || number > 32)
        return {};
    const int index = number - 1;
    const int row = index / 4;
    const int offset = index % 4;
    const int col = (row & 1) == 0 ? 1 + offset * 2 : offset * 2;
    return Square{ row, col };
}

std::string ChessApp::CheckersCoordinate(Square square)
{
    if (!square.valid())
        return {};
    std::string text;
    text.push_back(static_cast<char>('a' + square.col));
    text.push_back(static_cast<char>('8' - square.row));
    return text;
}

std::string ChessApp::CheckersPlacementToken(Square square)
{
    const int pdn = CheckersSquareNumber(square);
    return pdn > 0 ? std::to_string(pdn) : CheckersCoordinate(square);
}

bool ChessApp::TryParseCheckersPlacementToken(const std::wstring& rawToken, Square& square)
{
    square = {};
    const std::wstring token = TrimWideText(rawToken);
    if (token.empty())
        return false;

    if (token[0] == L'@')
    {
        wchar_t* end = nullptr;
        const long physical = wcstol(token.c_str() + 1, &end, 10);
        if (!end || end == token.c_str() + 1 || *end != L'\0' || physical < 1 || physical > 64)
            return false;
        const int index = static_cast<int>(physical - 1);
        square = Square{ index / 8, index % 8 };
        return square.valid();
    }

    wchar_t* end = nullptr;
    const long number = wcstol(token.c_str(), &end, 10);
    if (end && end != token.c_str() && *end == L'\0')
    {
        square = CheckersSquareFromNumber(static_cast<int>(number));
        return square.valid();
    }

    return TryParseBoardCoordinate(token, square);
}

int ChessApp::CheckersMaterialValue(PieceType type)
{
    if (type == PieceType::Pawn)
        return 100;
    if (type == PieceType::King)
        return 200;
    return 0;
}

bool ChessApp::IsCheckersPiece(const Piece& piece)
{
    return piece.type == PieceType::Pawn || piece.type == PieceType::King;
}

int ChessApp::CheckersPieceCountOnBoard(const Board& state, PieceColor color)
{
    if (color == PieceColor::None)
        return 0;
    int count = 0;
    for (const auto& row : state)
        for (const Piece& piece : row)
            if (piece.color == color && IsCheckersPiece(piece))
                ++count;
    return count;
}

bool ChessApp::CheckersSquareColorComplexContested(const Board& state, bool standardPdnComplex)
{
    bool whitePresent = false;
    bool blackPresent = false;
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Square square{ row, col };
            if (IsCheckersPlayableSquare(square) != standardPdnComplex)
                continue;
            const Piece piece = state[row][col];
            if (!IsCheckersPiece(piece))
                continue;
            whitePresent = whitePresent || piece.color == PieceColor::White;
            blackPresent = blackPresent || piece.color == PieceColor::Black;
        }
    }
    return whitePresent && blackPresent;
}

bool ChessApp::IsCheckersDisconnectedComplexDraw(const Board& state)
{
    // Diagonal Checkers movement never changes square colour. If neither
    // square-colour complex contains pieces from both sides, no future move
    // can ever produce a capture between the players. This is a dead draw
    // even while both sides still have harmless quiet moves.
    if (CheckersPieceCountOnBoard(state, PieceColor::White) == 0 ||
        CheckersPieceCountOnBoard(state, PieceColor::Black) == 0)
        return false;
    return !CheckersSquareColorComplexContested(state, true) &&
        !CheckersSquareColorComplexContested(state, false);
}

PieceColor ChessApp::CheckersMaterialLeader(const Board& state)
{
    const int white = CheckersPieceCountOnBoard(state, PieceColor::White);
    const int black = CheckersPieceCountOnBoard(state, PieceColor::Black);
    if (white > black)
        return PieceColor::White;
    if (black > white)
        return PieceColor::Black;
    return PieceColor::None;
}

void ChessApp::SetCheckersDrawOutcome(const std::wstring& reason)
{
    gameOver_ = true;
    gameWinner_ = PieceColor::None;
    const int white = CheckersPieceCountOnBoard(board_, PieceColor::White);
    const int black = CheckersPieceCountOnBoard(board_, PieceColor::Black);
    const PieceColor leader = CheckersMaterialLeader(board_);

    if (majorityEnabled_ && leader != PieceColor::None)
    {
        gameWinner_ = leader;
        const int advantage = std::abs(white - black);
        gameResultText_ = leader == PieceColor::White
            ? L"White won by Majority after "
            : L"Black won by Majority after ";
        gameResultText_ += reason;
        gameResultText_ += L" (+" + std::to_wstring(advantage) +
            (advantage == 1 ? L" checker)" : L" checkers)");
    }
    else
    {
        gameResultText_ = L"Draw by " + reason;
        if (majorityEnabled_)
            gameResultText_ += L" (equal material)";
    }
    statusText_ = gameResultText_;
    engineStatusText_ = gameResultText_;
}

std::string ChessApp::CheckersMoveToPdn(const CheckersMove& move)
{
    if (!move.valid())
        return {};

    // Preserve ordinary PDN for a path wholly on the standard 32-square
    // complex. The 4checkers custom64 protocol requires algebraic coordinates
    // for the entire path when even one landing belongs to the other square
    // colour, for example c8-d7 or c8xa6.
    bool allStandardPdnSquares = true;
    for (Square square : move.path)
        allStandardPdnSquares = allStandardPdnSquares && IsCheckersPlayableSquare(square);

    std::ostringstream out;
    const char separator = move.capture ? 'x' : '-';
    for (size_t i = 0; i < move.path.size(); ++i)
    {
        if (i > 0)
            out << separator;
        if (allStandardPdnSquares)
            out << CheckersSquareNumber(move.path[i]);
        else
            out << CheckersCoordinate(move.path[i]);
    }
    return out.str();
}

bool ChessApp::TryParseCheckersPathToken(const std::wstring& text, std::vector<Square>& path, bool& capture)
{
    path.clear();
    capture = false;
    std::wstring token = TrimWideText(text);
    if (token.empty())
        return false;

    std::wstring normalized;
    normalized.reserve(token.size());
    for (wchar_t ch : token)
    {
        if (!iswspace(ch))
            normalized.push_back(ch == L'X' ? L'x' : ch);
    }
    if (normalized.empty())
        return false;

    capture = normalized.find(L'x') != std::wstring::npos;
    const wchar_t separator = capture ? L'x' : L'-';
    size_t start = 0;
    while (start <= normalized.size())
    {
        const size_t end = normalized.find(separator, start);
        const std::wstring part = normalized.substr(start,
            end == std::wstring::npos ? std::wstring::npos : end - start);
        if (part.empty())
            return false;

        Square square{};
        if (!TryParseCheckersPlacementToken(part, square))
            return false;
        path.push_back(square);
        if (end == std::wstring::npos)
            break;
        start = end + 1;
    }
    return path.size() >= 2;
}

std::string ChessApp::NormalizeVariantMoveToken(std::string move)
{
    move = TrimAscii(move);
    move.erase(std::remove_if(move.begin(), move.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
        }), move.end());
    std::transform(move.begin(), move.end(), move.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
        });
    return move;
}

bool ChessApp::TryVariantMovePath(const std::string& moveText, BoardVariant variant,
    std::vector<Square>& path, bool* captureOut)
{
    path.clear();
    bool capture = false;
    if (IsCheckersVariant(variant))
    {
        if (!TryParseCheckersPathToken(Utf8ToWide(moveText), path, capture))
            return false;
    }
    else
    {
        const std::string move = NormalizeVariantMoveToken(moveText);
        if (move.size() < 4)
            return false;
        const Square from = UciToSquare(move, 0);
        const Square to = UciToSquare(move, 2);
        if (!from.valid() || !to.valid())
            return false;
        path = { from, to };
    }
    if (captureOut)
        *captureOut = capture;
    return path.size() >= 2;
}

bool ChessApp::TryVariantMoveEndpoints(const std::string& moveText, BoardVariant variant,
    Square& from, Square& to)
{
    std::vector<Square> path;
    if (!TryVariantMovePath(moveText, variant, path))
        return false;
    from = path.front();
    to = path.back();
    return from.valid() && to.valid();
}

bool ChessApp::VariantMoveTextEqual(const std::string& a, const std::string& b, BoardVariant variant)
{
    if (IsCheckersVariant(variant))
    {
        std::vector<Square> pathA;
        std::vector<Square> pathB;
        bool captureA = false;
        bool captureB = false;
        if (TryParseCheckersPathToken(Utf8ToWide(a), pathA, captureA) &&
            TryParseCheckersPathToken(Utf8ToWide(b), pathB, captureB))
        {
            return captureA == captureB && pathA == pathB;
        }
    }
    return NormalizeVariantMoveToken(a) == NormalizeVariantMoveToken(b);
}

void ChessApp::CollectCheckersCapturesRecursive(
    const Board& state,
    Square from,
    Piece moving,
    std::vector<Square> path,
    std::vector<Square> captured,
    std::vector<CheckersMove>& output) const
{
    bool extended = false;
    const int forward = moving.color == PieceColor::White ? -1 : 1;
    const int directions[4][2] = {
        { -1, -1 }, { -1, 1 }, { 1, -1 }, { 1, 1 }
    };

    for (const auto& direction : directions)
    {
        if (moving.type == PieceType::Pawn && direction[0] != forward)
            continue;

        const Square jumped{ from.row + direction[0], from.col + direction[1] };
        const Square landing{ from.row + direction[0] * 2, from.col + direction[1] * 2 };
        if (!jumped.valid() || !landing.valid())
            continue;
        const Piece victim = state[jumped.row][jumped.col];
        if (!IsCheckersPiece(victim) || victim.color == moving.color)
            continue;
        if (std::find(captured.begin(), captured.end(), jumped) != captured.end())
            continue;
        if (state[landing.row][landing.col].type != PieceType::None)
            continue;

        extended = true;
        Board next = state;
        next[from.row][from.col] = Piece{};
        // English/American draughts removes all captured men when the
        // complete capturing sequence ends. Keep each jumped man on the
        // temporary search board so it remains a blocker during the rest of
        // this multi-jump; the final application removes move.captured.
        next[landing.row][landing.col] = moving;

        std::vector<Square> nextPath = path;
        nextPath.push_back(landing);
        std::vector<Square> nextCaptured = captured;
        nextCaptured.push_back(jumped);

        const bool promotes = moving.type == PieceType::Pawn &&
            ((moving.color == PieceColor::White && landing.row == 0) ||
                (moving.color == PieceColor::Black && landing.row == 7));
        if (promotes)
        {
            CheckersMove move{};
            move.path = std::move(nextPath);
            move.captured = std::move(nextCaptured);
            move.capture = true;
            move.promotes = true;
            output.push_back(std::move(move));
            continue;
        }

        CollectCheckersCapturesRecursive(next, landing, moving,
            std::move(nextPath), std::move(nextCaptured), output);
    }

    if (!extended && !captured.empty())
    {
        CheckersMove move{};
        move.path = std::move(path);
        move.captured = std::move(captured);
        move.capture = true;
        output.push_back(std::move(move));
    }
}

std::vector<ChessApp::CheckersMove> ChessApp::GenerateAllCheckersMoves(PieceColor color, const Board& state) const
{
    std::vector<CheckersMove> captures;
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Piece piece = state[row][col];
            if (piece.color != color || !IsCheckersPiece(piece))
                continue;
            const Square from{ row, col };
            CollectCheckersCapturesRecursive(state, from, piece, { from }, {}, captures);
        }
    }
    if (!captures.empty() && forceJumpEnabled_)
        return captures;

    std::vector<CheckersMove> normal;
    const int directions[4][2] = {
        { -1, -1 }, { -1, 1 }, { 1, -1 }, { 1, 1 }
    };
    const int forward = color == PieceColor::White ? -1 : 1;
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Piece piece = state[row][col];
            if (piece.color != color || !IsCheckersPiece(piece))
                continue;
            for (const auto& direction : directions)
            {
                if (piece.type == PieceType::Pawn && direction[0] != forward)
                    continue;
                const Square to{ row + direction[0], col + direction[1] };
                if (!to.valid() || state[to.row][to.col].type != PieceType::None)
                    continue;
                CheckersMove move{};
                move.path = { Square{ row, col }, to };
                move.capture = false;
                move.promotes = piece.type == PieceType::Pawn &&
                    ((piece.color == PieceColor::White && to.row == 0) ||
                        (piece.color == PieceColor::Black && to.row == 7));
                normal.push_back(std::move(move));
            }
        }
    }
    if (!forceJumpEnabled_ && !captures.empty())
    {
        // House-rule mode: preserve complete capture chains, but also expose
        // ordinary moves for every checker. A selected capture still carries
        // its entire forced continuation in one CheckersMove path.
        captures.insert(captures.end(), normal.begin(), normal.end());
        return captures;
    }
    return normal;
}

std::vector<ChessApp::CheckersMove> ChessApp::GenerateCheckersMovesFrom(Square from) const
{
    std::vector<CheckersMove> result;
    if (!from.valid())
        return result;
    const Piece piece = board_[from.row][from.col];
    if (piece.color == PieceColor::None || !IsCheckersPiece(piece))
        return result;
    for (const CheckersMove& move : GenerateAllCheckersMoves(piece.color, board_))
    {
        if (move.from() == from)
            result.push_back(move);
    }
    return result;
}

const ChessApp::CheckersMove* ChessApp::FindSelectedCheckersMove(Square destination) const
{
    if (!destination.valid())
        return nullptr;

    // Clicking the final landing is unambiguous and always takes priority.
    for (const CheckersMove& move : selectedCheckersMoves_)
    {
        if (move.to() == destination)
            return &move;
    }

    // A multi-jump exposes every landing square. Clicking an intermediate
    // marker starts the complete legal chain containing that landing. When
    // two continuations share the same early landing, prefer the shortest
    // complete chain and then stable PDN order; branch-specific later markers
    // still select their exact continuation.
    const CheckersMove* best = nullptr;
    size_t bestPathLength = std::numeric_limits<size_t>::max();
    std::string bestPdn;
    for (const CheckersMove& move : selectedCheckersMoves_)
    {
        if (move.path.size() < 3)
            continue;
        const auto begin = move.path.begin() + 1;
        if (std::find(begin, move.path.end(), destination) == move.path.end())
            continue;

        const std::string pdn = CheckersMoveToPdn(move);
        if (!best || move.path.size() < bestPathLength ||
            (move.path.size() == bestPathLength && pdn < bestPdn))
        {
            best = &move;
            bestPathLength = move.path.size();
            bestPdn = pdn;
        }
    }
    return best;
}

bool ChessApp::BuildCustomCheckersJumpFromEndpoints(Square from, Square to, CheckersMove& out) const
{
    out = CheckersMove{};
    if (!from.valid() || !to.valid())
        return false;

    const Piece moving = board_[from.row][from.col];
    if (!IsCheckersPiece(moving) || moving.color == PieceColor::None)
        return false;

    const int dr = to.row - from.row;
    const int dc = to.col - from.col;
    if (std::abs(dr) != 2 || std::abs(dc) != 2)
        return false;

    const Square jumped{ (from.row + to.row) / 2, (from.col + to.col) / 2 };
    const Piece victim = board_[jumped.row][jumped.col];
    if (!IsCheckersPiece(victim) || victim.color == moving.color)
        return false;

    out.path = { from, to };
    out.captured = { jumped };
    out.capture = true;
    out.promotes = moving.type == PieceType::Pawn &&
        ((moving.color == PieceColor::White && to.row == 0) ||
            (moving.color == PieceColor::Black && to.row == 7));
    return true;
}

bool ChessApp::ApplyCustomCheckersMove(const CheckersMove& move)
{
    if (appMode_ != AppMode::CustomPlay || !move.valid())
        return false;
    const CheckersMove copy = move;
    BeginCustomBoardMutation();
    MakeCheckersMove(copy);
    return true;
}

const ChessApp::CheckersMove* ChessApp::FindLegalCheckersMoveByPath(const std::vector<Square>& path) const
{
    if (path.size() < 2)
        return nullptr;
    const std::vector<CheckersMove> legal = GenerateAllCheckersMoves(currentTurn_, board_);
    for (const CheckersMove& move : legal)
    {
        if (move.path == path)
        {
            checkersMoveScratch_ = move;
            return &checkersMoveScratch_;
        }
    }
    return nullptr;
}

void ChessApp::ApplyCheckersMoveToBoard(Board& state, const CheckersMove& move)
{
    if (!move.valid())
        return;
    Piece moving = state[move.from().row][move.from().col];
    state[move.from().row][move.from().col] = Piece{};
    for (Square captured : move.captured)
    {
        if (captured.valid())
            state[captured.row][captured.col] = Piece{};
    }
    if (move.promotes)
        moving.type = PieceType::King;
    state[move.to().row][move.to().col] = moving;
}

std::string ChessApp::BuildCheckersPdnFen(const Board& state, PieceColor turn) const
{
    std::ostringstream out;
    out << (turn == PieceColor::Black ? 'B' : 'W');

    auto appendColor = [&](PieceColor color, char section)
        {
            out << ':' << section;
            bool first = true;
            auto appendPiece = [&](Square square, const Piece& piece)
                {
                    if (!first)
                        out << ',';
                    if (piece.type == PieceType::King)
                        out << 'K';
                    out << CheckersPlacementToken(square);
                    first = false;
                };

            // Keep legacy positions byte-compatible: ordinary dark-square pieces
            // remain numeric PDN 1..32 in ascending order. Then append every piece
            // on the other square-colour complex using physical coordinates.
            for (int number = 1; number <= 32; ++number)
            {
                const Square square = CheckersSquareFromNumber(number);
                const Piece piece = state[square.row][square.col];
                if (piece.color == color && IsCheckersPiece(piece))
                    appendPiece(square, piece);
            }
            for (int row = 0; row < 8; ++row)
            {
                for (int col = 0; col < 8; ++col)
                {
                    const Square square{ row, col };
                    if (IsCheckersPlayableSquare(square))
                        continue;
                    const Piece piece = state[row][col];
                    if (piece.color == color && IsCheckersPiece(piece))
                        appendPiece(square, piece);
                }
            }
        };

    appendColor(PieceColor::White, 'W');
    appendColor(PieceColor::Black, 'B');
    return out.str();
}

bool ChessApp::ParseCheckersPdnFen(const std::string& text, Board& outBoard, PieceColor& outTurn)
{
    outBoard = Board{};
    outTurn = PieceColor::Black;

    const std::string fen = TrimAscii(text);
    if (fen.size() < 2 || fen[1] != ':')
        return false;

    const char turn = static_cast<char>(std::toupper(static_cast<unsigned char>(fen[0])));
    if (turn != 'W' && turn != 'B')
        return false;
    outTurn = turn == 'B' ? PieceColor::Black : PieceColor::White;

    bool sawWhite = false;
    bool sawBlack = false;
    auto place = [&](PieceColor color, PieceType type, Square square)
        {
            if (!square.valid() || outBoard[square.row][square.col].type != PieceType::None)
                return false;
            outBoard[square.row][square.col] = Piece{ type, color };
            return true;
        };

    size_t start = 2;
    while (start <= fen.size())
    {
        const size_t end = fen.find(':', start);
        std::string field = TrimAscii(fen.substr(start,
            end == std::string::npos ? std::string::npos : end - start));
        if (!field.empty())
        {
            const char sideToken = static_cast<char>(std::toupper(static_cast<unsigned char>(field[0])));
            if (sideToken != 'W' && sideToken != 'B')
                return false;
            const PieceColor color = sideToken == 'W' ? PieceColor::White : PieceColor::Black;
            if ((color == PieceColor::White && sawWhite) ||
                (color == PieceColor::Black && sawBlack))
                return false;
            sawWhite = sawWhite || color == PieceColor::White;
            sawBlack = sawBlack || color == PieceColor::Black;

            const std::string pieces = field.substr(1);
            size_t pieceStart = 0;
            while (pieceStart <= pieces.size())
            {
                const size_t pieceEnd = pieces.find(',', pieceStart);
                std::string token = TrimAscii(pieces.substr(pieceStart,
                    pieceEnd == std::string::npos ? std::string::npos : pieceEnd - pieceStart));
                if (!token.empty())
                {
                    bool king = false;
                    if (token[0] == 'K' || token[0] == 'k')
                    {
                        king = true;
                        token.erase(token.begin());
                        token = TrimAscii(token);
                    }
                    if (token.empty())
                        return false;

                    // Standard numeric ranges remain supported for imported PDN,
                    // while coordinate and @physical placements are single-square
                    // custom64 extensions understood by the 4checkers engine.
                    const size_t dash = token.find('-');
                    const bool numericRange = dash != std::string::npos &&
                        token.find_first_not_of("0123456789-") == std::string::npos;
                    if (numericRange)
                    {
                        if (token.find('-', dash + 1) != std::string::npos)
                            return false;
                        char* firstEnd = nullptr;
                        char* lastEnd = nullptr;
                        const std::string firstText = token.substr(0, dash);
                        const std::string lastText = token.substr(dash + 1);
                        const long first = std::strtol(firstText.c_str(), &firstEnd, 10);
                        const long last = std::strtol(lastText.c_str(), &lastEnd, 10);
                        if (!firstEnd || firstEnd == firstText.c_str() || *firstEnd != '\0' ||
                            !lastEnd || lastEnd == lastText.c_str() || *lastEnd != '\0' ||
                            first < 1 || last > 32 || first > last)
                            return false;
                        for (long number = first; number <= last; ++number)
                        {
                            if (!place(color, king ? PieceType::King : PieceType::Pawn,
                                CheckersSquareFromNumber(static_cast<int>(number))))
                                return false;
                        }
                    }
                    else
                    {
                        Square square{};
                        if (!TryParseCheckersPlacementToken(Utf8ToWide(token), square) ||
                            !place(color, king ? PieceType::King : PieceType::Pawn, square))
                        {
                            return false;
                        }
                    }
                }

                if (pieceEnd == std::string::npos)
                    break;
                pieceStart = pieceEnd + 1;
            }
        }

        if (end == std::string::npos)
            break;
        start = end + 1;
    }

    return sawWhite && sawBlack;
}
