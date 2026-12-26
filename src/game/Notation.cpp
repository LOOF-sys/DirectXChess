// SAN/UCI/FEN conversion and custom explicit-colour PGN tokens.

#include "app/ChessApp.h"

std::string ChessApp::MoveToUci(const Move& move) const
{
    std::string text = SquareToUci(move.from) + SquareToUci(move.to);
    if (move.promotion != PieceType::None)
    {
        char ch = PieceFenChar(move.promotion);
        text.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    }
    return text;
}

std::string ChessApp::BuildSanPrefix(const Move& move) const
{
    const Piece moving = board_[move.from.row][move.from.col];
    const Piece target = board_[move.to.row][move.to.col];
    const bool capture = move.enPassant || target.type != PieceType::None;

    if (move.castleKingSide)
        return "O-O";
    if (move.castleQueenSide)
        return "O-O-O";

    std::string san;
    if (moving.type != PieceType::Pawn)
    {
        const char letter = PieceLetter(moving.type);
        if (letter)
            san.push_back(letter);

        bool sameFile = false;
        bool sameRank = false;
        bool anyOther = false;
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                if (row == move.from.row && col == move.from.col)
                    continue;

                const Piece& p = board_[row][col];
                if (p.type != moving.type || p.color != moving.color)
                    continue;

                const std::vector<Move> legal = GenerateLegalMovesFrom(Square{ row, col });
                for (const Move& other : legal)
                {
                    if (other.to == move.to)
                    {
                        anyOther = true;
                        if (col == move.from.col)
                            sameFile = true;
                        if (row == move.from.row)
                            sameRank = true;
                    }
                }
            }
        }

        if (anyOther)
        {
            if (!sameFile)
                san.push_back(static_cast<char>('a' + move.from.col));
            else if (!sameRank)
                san.push_back(static_cast<char>('8' - move.from.row));
            else
            {
                san.push_back(static_cast<char>('a' + move.from.col));
                san.push_back(static_cast<char>('8' - move.from.row));
            }
        }
    }
    else if (capture)
    {
        san.push_back(static_cast<char>('a' + move.from.col));
    }

    if (capture)
        san.push_back('x');

    san += SquareToUci(move.to);

    if (move.promotion != PieceType::None)
    {
        san.push_back('=');
        san.push_back(PieceLetter(move.promotion));
    }

    return san;
}

std::string ChessApp::NormalizeSanToken(std::string token)
{
    token = TrimAscii(token);
    while (!token.empty() && (token.back() == '+' || token.back() == '#' || token.back() == '!' || token.back() == '?' || token.back() == '\r' || token.back() == '\n'))
        token.pop_back();
    if (token == "0-0" || token == "o-o") token = "O-O";
    if (token == "0-0-0" || token == "o-o-o") token = "O-O-O";
    return token;
}

bool ChessApp::FindLegalMoveFromSan(const std::string& sanToken, Move& outMove) const
{
    const std::string wanted = NormalizeSanToken(sanToken);
    if (wanted.empty())
        return false;

    if (wanted.size() >= 4)
    {
        Move uciMove;
        if (FindLegalMoveFromUci(wanted, uciMove))
        {
            outMove = uciMove;
            return true;
        }
    }

    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            if (board_[row][col].type == PieceType::None || board_[row][col].color != currentTurn_)
                continue;

            const std::vector<Move> legal = GenerateLegalMovesFrom(Square{ row, col });
            for (const Move& move : legal)
            {
                if (NormalizeSanToken(BuildSanPrefix(move)) == wanted)
                {
                    outMove = move;
                    return true;
                }
            }
        }
    }

    // Structural SAN match. The exact comparison above only accepts SAN spelled
    // the way this app writes it, so also accept other valid spellings found in
    // PGNs from other tools: redundant disambiguation ("Ngf3"), promotions with
    // no '=' or a lowercase piece ("e8Q", "e8=q") and "e.p." suffixes.
    {
        std::string text = wanted;
        for (const char* suffix : { "e.p.", "e.p", "ep" })
        {
            const size_t len = std::strlen(suffix);
            if (text.size() > len + 1 && text.compare(text.size() - len, len, suffix) == 0)
            {
                text.erase(text.size() - len);
                text = TrimAscii(text);
                break;
            }
        }

        PieceType pieceType = PieceType::Pawn;
        size_t pos = 0;
        switch (text.empty() ? '\0' : text[0])
        {
        case 'K': pieceType = PieceType::King; pos = 1; break;
        case 'Q': pieceType = PieceType::Queen; pos = 1; break;
        case 'R': pieceType = PieceType::Rook; pos = 1; break;
        case 'B': pieceType = PieceType::Bishop; pos = 1; break;
        case 'N': pieceType = PieceType::Knight; pos = 1; break;
        default: break;
        }

        bool capture = false;
        std::string core;
        for (size_t i = pos; i < text.size(); ++i)
        {
            const char ch = text[i];
            if (ch == 'x' || ch == ':')
                capture = true;
            else if (ch != '-' && ch != '=')
                core.push_back(ch);
        }

        PieceType promotion = PieceType::None;
        if (pieceType == PieceType::Pawn && core.size() >= 3 &&
            std::isdigit(static_cast<unsigned char>(core[core.size() - 2])))
        {
            promotion = PromotionFromUciChar(core.back());
            if (promotion != PieceType::None)
                core.pop_back();
        }

        const Square target = core.size() >= 2 ? UciToSquare(core, core.size() - 2) : Square{};
        int fromCol = -1;
        int fromRow = -1;
        bool wellFormed = target.valid() && core.size() <= 4;
        for (size_t i = 0; wellFormed && i + 2 < core.size(); ++i)
        {
            const char ch = core[i];
            if (ch >= 'a' && ch <= 'h')
                fromCol = ch - 'a';
            else if (ch >= '1' && ch <= '8')
                fromRow = '8' - ch;
            else
                wellFormed = false;
        }

        if (wellFormed)
        {
            int matches = 0;
            Move match{};
            for (int row = 0; row < 8; ++row)
            {
                for (int col = 0; col < 8; ++col)
                {
                    const Piece& piece = board_[row][col];
                    if (piece.type != pieceType || piece.color != currentTurn_)
                        continue;
                    if ((fromCol >= 0 && col != fromCol) || (fromRow >= 0 && row != fromRow))
                        continue;
                    if (pieceType == PieceType::Pawn && capture != (col != target.col))
                        continue;

                    for (const Move& move : GenerateLegalMovesFrom(Square{ row, col }))
                    {
                        if (move.to != target || move.castleKingSide || move.castleQueenSide)
                            continue;
                        // A promotion written without a piece means a queen.
                        const PieceType wantedPromotion = move.promotion != PieceType::None && promotion == PieceType::None
                            ? PieceType::Queen
                            : promotion;
                        if (move.promotion != wantedPromotion)
                            continue;
                        match = move;
                        ++matches;
                    }
                }
            }

            if (matches == 1)
            {
                outMove = match;
                return true;
            }
            if (matches > 1)
                return false; // genuinely ambiguous
        }
    }

    // Chess.com's visible move-list text can sometimes lose the pawn's
    // source file and yield tokens like "xd5" instead of "exd5". Do not
    // reject the whole website move-list for that. If exactly one legal
    // capture to the target square exists, recover it transactionally.
    if (wanted.size() >= 3 && wanted[0] == 'x')
    {
        const size_t eq = wanted.find('=');
        const std::string targetText = wanted.substr(1, 2);
        const Square target = UciToSquare(targetText, 0);
        if (target.valid())
        {
            const PieceType requestedPromotion =
                eq != std::string::npos && eq + 1 < wanted.size()
                ? PromotionFromUciChar(wanted[eq + 1])
                : PieceType::None;

            bool found = false;
            Move candidate{};
            for (int row = 0; row < 8; ++row)
            {
                for (int col = 0; col < 8; ++col)
                {
                    if (board_[row][col].type == PieceType::None || board_[row][col].color != currentTurn_)
                        continue;

                    const std::vector<Move> legal = GenerateLegalMovesFrom(Square{ row, col });
                    for (const Move& move : legal)
                    {
                        if (move.to != target)
                            continue;
                        if (move.promotion != PieceType::None || requestedPromotion != PieceType::None)
                        {
                            if (move.promotion != requestedPromotion)
                                continue;
                        }

                        if (found)
                            return false; // Ambiguous missing-file capture; reject safely.

                        candidate = move;
                        found = true;
                    }
                }
            }

            if (found)
            {
                outMove = candidate;
                return true;
            }
        }
    }

    return false;
}

bool ChessApp::SplitExplicitColorPgnToken(const std::string& rawToken, PieceColor& mover, std::string& body)
{
    const std::string token = TrimAscii(rawToken);
    mover = PieceColor::None;
    body.clear();
    if (token.size() < 3 || token[1] != ':')
        return false;

    const char side = static_cast<char>(std::toupper(static_cast<unsigned char>(token[0])));
    if (side != 'W' && side != 'B')
        return false;

    mover = side == 'W' ? PieceColor::White : PieceColor::Black;
    body = TrimAscii(token.substr(2));
    return !body.empty();
}

PieceType ChessApp::CustomPgnPieceTypeFromLetter(char ch)
{
    switch (static_cast<char>(std::tolower(static_cast<unsigned char>(ch))))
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

bool ChessApp::CustomPgnFindSquares(const std::string& text, std::vector<std::pair<size_t, Square>>& out)
{
    out.clear();
    for (size_t i = 0; i + 1 < text.size(); ++i)
    {
        const char file = static_cast<char>(std::tolower(static_cast<unsigned char>(text[i])));
        const char rank = text[i + 1];
        if (file < 'a' || file > 'h' || rank < '1' || rank > '8')
            continue;
        out.push_back({ i, Square{ '8' - rank, file - 'a' } });
        ++i;
    }
    return !out.empty();
}

std::string ChessApp::StripCustomPgnDecorations(std::string body)
{
    body = TrimAscii(body);
    while (!body.empty() &&
        (body.back() == '+' || body.back() == '#' || body.back() == '!' || body.back() == '?'))
    {
        body.pop_back();
    }
    return TrimAscii(body);
}

bool ChessApp::IsExplicitColorCustomPgn(const std::string& pgn, const std::vector<std::string>& tokens) const
{
    const std::string tag = LowerAsciiText(TrimAscii(PgnTagValue(pgn, "DirectXChessCustom")));
    if (tag == "1" || tag == "true" || tag == "yes" || tag == "on")
        return true;

    const std::string variant = LowerAsciiText(TrimAscii(PgnTagValue(pgn, "Variant")));
    if (variant.find("directxchess custom") != std::string::npos ||
        variant.find("broken") != std::string::npos)
    {
        return true;
    }

    for (const std::string& token : tokens)
    {
        PieceColor mover = PieceColor::None;
        std::string body;
        if (SplitExplicitColorPgnToken(token, mover, body))
            return true;
    }
    return false;
}

Square ChessApp::FindCustomPgnSource(
    PieceColor mover,
    PieceType requestedType,
    Square target,
    const std::string& notation,
    const std::vector<std::pair<size_t, Square>>& squares,
    bool hasExplicitSource,
    Square explicitSource) const
{
    if (hasExplicitSource && explicitSource.valid())
    {
        const Piece& piece = board_[explicitSource.row][explicitSource.col];
        if (piece.type != PieceType::None && piece.color == mover &&
            (requestedType == PieceType::None || piece.type == requestedType))
        {
            return explicitSource;
        }
        return {};
    }

    // Prefer the normal SAN resolution when the move happens to be legal in the
    // current broken position. The explicit prefix, not currentTurn_, is authoritative.
    Move legal{};
    if (FindLegalMoveFromSan(notation, legal))
    {
        const Piece& piece = board_[legal.from.row][legal.from.col];
        if (piece.type != PieceType::None && piece.color == mover &&
            (requestedType == PieceType::None || piece.type == requestedType))
        {
            return legal.from;
        }
    }

    int sourceFileHint = -1;
    int sourceRowHint = -1;
    if (!squares.empty())
    {
        const size_t targetPos = squares.back().first;
        size_t begin = 0;
        if (!notation.empty() && CustomPgnPieceTypeFromLetter(notation[0]) != PieceType::None)
            begin = 1;
        for (size_t i = begin; i < targetPos; ++i)
        {
            const char ch = static_cast<char>(std::tolower(static_cast<unsigned char>(notation[i])));
            if (ch >= 'a' && ch <= 'h' && (i + 1 >= notation.size() || notation[i + 1] < '1' || notation[i + 1] > '8'))
                sourceFileHint = ch - 'a';
            else if (ch >= '1' && ch <= '8')
                sourceRowHint = '8' - ch;
        }
    }

    Square best{};
    int bestDistance = std::numeric_limits<int>::max();
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Piece& piece = board_[row][col];
            if (piece.type == PieceType::None || piece.color != mover)
                continue;
            if (requestedType != PieceType::None && piece.type != requestedType)
                continue;
            if (sourceFileHint >= 0 && col != sourceFileHint)
                continue;
            if (sourceRowHint >= 0 && row != sourceRowHint)
                continue;

            const int distance = std::abs(row - target.row) + std::abs(col - target.col);
            if (!best.valid() || distance < bestDistance ||
                (distance == bestDistance && (row < best.row || (row == best.row && col < best.col))))
            {
                best = Square{ row, col };
                bestDistance = distance;
            }
        }
    }
    return best;
}

bool ChessApp::ApplyExplicitColorCustomPgnToken(const std::string& rawToken, std::wstring& errorText)
{
    PieceColor mover = PieceColor::None;
    std::string body;
    if (!SplitExplicitColorPgnToken(rawToken, mover, body))
    {
        errorText = L"missing W:/B: mover prefix";
        return false;
    }

    body = StripCustomPgnDecorations(body);
    if (body.empty())
    {
        errorText = L"empty custom move";
        return false;
    }

    // The prefix controls the side for this action even after another action by
    // the same color. This also makes beforeFen accurately describe the mover.
    currentTurn_ = mover;

    const std::string lower = LowerAsciiText(body);

    // Preserve every normal chess special case (castling, en passant, and
    // promotion) whenever the explicitly colored action is legal. Only fall
    // through to unrestricted movement/spawn semantics when legal SAN fails.
    const bool obviousMutationSyntax = body.find('@') != std::string::npos ||
        lower.rfind("clear", 0) == 0 || lower.rfind("delete", 0) == 0 ||
        lower.rfind("empty", 0) == 0 || lower.rfind("x@", 0) == 0;
    if (!obviousMutationSyntax)
    {
        Move legal{};
        if (FindLegalMoveFromSan(body, legal))
        {
            MakeMove(legal);
            if (!history_.empty())
            {
                history_.back().customAction = true;
                history_.back().san = body;
            }
            return true;
        }
    }
    bool remove = false;
    Square target{};
    PieceType requestedType = PieceType::None;
    PieceType promotion = PieceType::None;
    Square explicitSource{};
    bool hasExplicitSource = false;
    bool castleKingSide = false;
    bool castleQueenSide = false;

    std::vector<std::pair<size_t, Square>> squares;
    CustomPgnFindSquares(body, squares);

    if (lower.rfind("x@", 0) == 0 || lower.rfind("clear@", 0) == 0 ||
        lower.rfind("delete@", 0) == 0 || lower.rfind("empty@", 0) == 0)
    {
        remove = true;
        if (squares.empty())
        {
            errorText = L"delete action has no target square";
            return false;
        }
        target = squares.back().second;
    }
    else if (lower == "o-o" || lower == "0-0")
    {
        requestedType = PieceType::King;
        castleKingSide = true;
        target = Square{ mover == PieceColor::White ? 7 : 0, 6 };
    }
    else if (lower == "o-o-o" || lower == "0-0-0")
    {
        requestedType = PieceType::King;
        castleQueenSide = true;
        target = Square{ mover == PieceColor::White ? 7 : 0, 2 };
    }
    else
    {
        if (!body.empty())
            requestedType = CustomPgnPieceTypeFromLetter(body[0]);

        const size_t equals = body.find('=');
        if (equals != std::string::npos && equals + 1 < body.size())
            promotion = CustomPgnPieceTypeFromLetter(body[equals + 1]);
        else if (squares.size() >= 2)
        {
            const size_t afterTarget = squares.back().first + 2;
            if (afterTarget < body.size())
            {
                const PieceType compactPromotion = CustomPgnPieceTypeFromLetter(body[afterTarget]);
                if (compactPromotion == PieceType::Queen || compactPromotion == PieceType::Rook ||
                    compactPromotion == PieceType::Bishop || compactPromotion == PieceType::Knight)
                {
                    promotion = compactPromotion;
                }
            }
        }

        const size_t at = body.find('@');
        if (at != std::string::npos)
        {
            if (requestedType == PieceType::None || squares.empty())
            {
                errorText = L"spawn action needs a piece letter and target square";
                return false;
            }
            target = squares.back().second;
        }
        else
        {
            if (squares.empty())
            {
                errorText = L"custom move has no destination square";
                return false;
            }
            target = squares.back().second;
            if (squares.size() >= 2)
            {
                explicitSource = squares.front().second;
                hasExplicitSource = true;
            }
            // A one-square SAN token without a piece letter is a pawn move.
            // Two-square coordinate notation infers the piece from its source;
            // if that source is empty the fallback spawn remains a pawn.
            if (requestedType == PieceType::None && squares.size() < 2)
                requestedType = PieceType::Pawn;
        }
    }

    if (!target.valid())
    {
        errorText = L"custom move target is invalid";
        return false;
    }

    const Board beforeBoard = board_;
    const std::string beforePosition = BuildFen();
    const int materialBefore = MaterialScoreFor(mover);
    const Piece oldTarget = board_[target.row][target.col];
    Piece animatedPiece{};
    Square from{};
    std::vector<Square> animationPath;

    if (remove)
    {
        board_[target.row][target.col] = Piece{};
    }
    else
    {
        // @ means an unconditional spawn. SAN/UCI notation first looks for a
        // matching piece; if none exists, the named piece is created on target.
        const bool explicitSpawn = body.find('@') != std::string::npos;
        if (!explicitSpawn)
        {
            // Legal SAN matching reads currentTurn_, which was set from W:/B: above.
            from = FindCustomPgnSource(mover, requestedType, target, body,
                squares, hasExplicitSource, explicitSource);
        }

        Piece moving{};
        if (from.valid())
        {
            moving = board_[from.row][from.col];
            board_[from.row][from.col] = Piece{};
            animatedPiece = moving;
            if (from != target)
                animationPath = { from, target };
        }
        else
        {
            moving = Piece{ requestedType == PieceType::None ? PieceType::Pawn : requestedType, mover };
        }

        if (promotion != PieceType::None)
            moving.type = promotion;
        board_[target.row][target.col] = moving;

        if (from.valid() && (castleKingSide || castleQueenSide))
        {
            const int row = mover == PieceColor::White ? 7 : 0;
            const int rookFromCol = castleKingSide ? 7 : 0;
            const int rookToCol = castleKingSide ? 5 : 3;
            const Piece rook = board_[row][rookFromCol];
            if (rook.type == PieceType::Rook && rook.color == mover)
            {
                board_[row][rookFromCol] = Piece{};
                board_[row][rookToCol] = rook;
            }
        }
    }

    currentTurn_ = Opponent(mover);
    enPassantTarget_ = {};
    castlingRights_ = CastlingRights{};
    if (remove || oldTarget.type != PieceType::None || requestedType == PieceType::Pawn)
        halfmoveClock_ = 0;
    else
        ++halfmoveClock_;
    if (mover == PieceColor::Black)
        ++fullmoveNumber_;

    gameOver_ = false;
    gameEndedOnTime_ = false;
    gameWinner_ = PieceColor::None;
    timedOutColor_ = PieceColor::None;
    gameResultText_.clear();
    ClearOptionalDrawState();

    RecordCustomBoardAction(beforeBoard, mover, from, target, body,
        beforePosition, materialBefore, animatedPiece, animationPath);
    PlayMoveSound(oldTarget.type != PieceType::None || remove);
    return true;
}

char ChessApp::CustomPgnPieceLetter(PieceType type)
{
    if (type == PieceType::Pawn)
        return 'P';
    const char letter = PieceLetter(type);
    return letter == '\0' ? 'X' : letter;
}

std::string ChessApp::BuildExplicitColorCustomPgnToken(const MoveRecord& record) const
{
    std::string token = record.mover == PieceColor::Black ? "B:" : "W:";

    // Keep readable SAN/UCI such as W:Kxg6, W:O-O, or B:e7e5 when it is
    // already one self-contained token. Commands containing spaces or the old
    // inner-color spawn form (wk@g6) are rewritten to the exact canonical form.
    const std::string readable = TrimAscii(record.san);
    const bool oneToken = !readable.empty() &&
        std::none_of(readable.begin(), readable.end(), [](unsigned char ch) { return std::isspace(ch) != 0; });
    if (oneToken)
    {
        const std::string lowerReadable = LowerAsciiText(readable);
        const char first = static_cast<char>(std::tolower(static_cast<unsigned char>(readable[0])));
        const bool acceptedLead = CustomPgnPieceTypeFromLetter(first) != PieceType::None ||
            (first >= 'a' && first <= 'h') || lowerReadable == "o-o" || lowerReadable == "0-0" ||
            lowerReadable == "o-o-o" || lowerReadable == "0-0-0" ||
            lowerReadable.rfind("x@", 0) == 0 || lowerReadable.rfind("clear@", 0) == 0 ||
            lowerReadable.rfind("delete@", 0) == 0 || lowerReadable.rfind("empty@", 0) == 0;
        const bool oldInnerColorSpawn = readable.size() >= 3 &&
            (first == 'w' || first == 'b') && CustomPgnPieceTypeFromLetter(readable[1]) != PieceType::None &&
            readable.find('@') != std::string::npos;
        if (acceptedLead && !oldInnerColorSpawn)
            return token + readable;
    }

    Board before{};
    PieceColor beforeTurn = PieceColor::White;
    Square beforeEp{};
    const bool haveBefore = ChesskitParseFenBoard(record.beforeFen, before, beforeTurn, beforeEp);

    if (record.from.valid() && record.to.valid())
    {
        Piece moving{};
        if (haveBefore)
            moving = before[record.from.row][record.from.col];
        if (moving.type == PieceType::None)
            moving = record.boardAfter[record.to.row][record.to.col];

        token.push_back(CustomPgnPieceLetter(moving.type));
        token += SquareToUci(record.from);
        const bool capture = haveBefore && record.from != record.to &&
            before[record.to.row][record.to.col].type != PieceType::None;
        token.push_back(capture ? 'x' : '-');
        token += SquareToUci(record.to);

        const Piece after = record.boardAfter[record.to.row][record.to.col];
        if (moving.type == PieceType::Pawn && after.type != PieceType::None && after.type != PieceType::Pawn)
        {
            token.push_back('=');
            token.push_back(CustomPgnPieceLetter(after.type));
        }
        return token;
    }

    if (record.to.valid())
    {
        const Piece after = record.boardAfter[record.to.row][record.to.col];
        if (after.type == PieceType::None)
        {
            token += "X@";
        }
        else
        {
            token.push_back(CustomPgnPieceLetter(after.type));
            token.push_back('@');
        }
        token += SquareToUci(record.to);
        return token;
    }

    std::string fallback = TrimAscii(record.san);
    std::replace_if(fallback.begin(), fallback.end(), [](unsigned char ch) {
        return std::isspace(ch) != 0;
        }, '_');
    token += fallback.empty() ? "X@a1" : fallback;
    return token;
}

std::string ChessApp::BuildFen() const
{
    if (IsCheckersVariant(boardVariant_))
        return BuildCheckersPdnFen(board_, currentTurn_);

    std::ostringstream fen;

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
            {
                fen << empty;
                empty = 0;
            }

            char ch = PieceFenChar(piece.type);
            if (piece.color == PieceColor::White)
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            fen << ch;
        }

        if (empty > 0)
            fen << empty;
        if (row != 7)
            fen << '/';
    }

    fen << ' ' << (currentTurn_ == PieceColor::White ? 'w' : 'b') << ' ';

    std::string castling;
    if (castlingRights_.whiteKingSide) castling += 'K';
    if (castlingRights_.whiteQueenSide) castling += 'Q';
    if (castlingRights_.blackKingSide) castling += 'k';
    if (castlingRights_.blackQueenSide) castling += 'q';
    fen << (castling.empty() ? "-" : castling) << ' ';

    fen << (enPassantTarget_.valid() ? SquareToUci(enPassantTarget_) : "-") << ' ';
    fen << halfmoveClock_ << ' ' << fullmoveNumber_;
    return fen.str();
}

char ChessApp::PieceFenChar(PieceType type)
{
    switch (type)
    {
    case PieceType::Pawn: return 'p';
    case PieceType::Knight: return 'n';
    case PieceType::Bishop: return 'b';
    case PieceType::Rook: return 'r';
    case PieceType::Queen: return 'q';
    case PieceType::King: return 'k';
    default: return '1';
    }
}

std::string ChessApp::SquareToUci(Square square)
{
    std::string s;
    s.push_back(static_cast<char>('a' + square.col));
    s.push_back(static_cast<char>('8' - square.row));
    return s;
}

Square ChessApp::UciToSquare(const std::string& move, size_t offset)
{
    if (move.size() < offset + 2)
        return {};

    const char file = static_cast<char>(std::tolower(static_cast<unsigned char>(move[offset])));
    const char rank = move[offset + 1];
    if (file < 'a' || file > 'h' || rank < '1' || rank > '8')
        return {};

    return Square{ '8' - rank, file - 'a' };
}

PieceType ChessApp::PromotionFromUciChar(char ch)
{
    switch (static_cast<char>(std::tolower(static_cast<unsigned char>(ch))))
    {
    case 'q': return PieceType::Queen;
    case 'r': return PieceType::Rook;
    case 'b': return PieceType::Bishop;
    case 'n': return PieceType::Knight;
    default: return PieceType::None;
    }
}

bool ChessApp::FindLegalMoveFromUci(const std::string& uci, Move& outMove) const
{
    if (uci.size() < 4)
        return false;

    const Square from = UciToSquare(uci, 0);
    const Square to = UciToSquare(uci, 2);
    if (!from.valid() || !to.valid())
        return false;

    const PieceType promotion = uci.size() >= 5 ? PromotionFromUciChar(uci[4]) : PieceType::None;
    const std::vector<Move> legal = GenerateLegalMovesFrom(from);

    for (const Move& move : legal)
    {
        if (move.to != to)
            continue;

        if (move.promotion != PieceType::None || promotion != PieceType::None)
        {
            if (move.promotion == promotion)
            {
                outMove = move;
                return true;
            }
            continue;
        }

        outMove = move;
        return true;
    }

    return false;
}

std::string ChessApp::BoardPlacementFen(const Board& board) const
{
    std::ostringstream fen;

    for (int row = 0; row < 8; ++row)
    {
        int empty = 0;
        for (int col = 0; col < 8; ++col)
        {
            const Piece& piece = board[row][col];
            if (piece.type == PieceType::None)
            {
                ++empty;
                continue;
            }

            if (empty > 0)
            {
                fen << empty;
                empty = 0;
            }

            char ch = PieceFenChar(piece.type);
            if (piece.color == PieceColor::White)
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            fen << ch;
        }

        if (empty > 0)
            fen << empty;
        if (row != 7)
            fen << '/';
    }

    return fen.str();
}

bool ChessApp::TryTrustedWebsiteCastleMoveFromUci(const std::string& uci, const std::string& browserAfterFen, Move& outMove) const
{
    if (uci != "e1g1" && uci != "e1c1" && uci != "e8g8" && uci != "e8c8")
        return false;

    const Square from = UciToSquare(uci, 0);
    const Square to = UciToSquare(uci, 2);
    if (!from.valid() || !to.valid())
        return false;

    const Piece king = board_[from.row][from.col];
    if (king.type != PieceType::King || king.color != currentTurn_)
        return false;

    const bool kingSide = to.col == 6;
    const int rookCol = kingSide ? 7 : 0;
    const Piece rook = board_[from.row][rookCol];
    if (rook.type != PieceType::Rook || rook.color != king.color)
        return false;

    const int firstEmptyCol = kingSide ? 5 : 1;
    const int lastEmptyCol = kingSide ? 6 : 3;
    for (int col = firstEmptyCol; col <= lastEmptyCol; ++col)
    {
        if (col == from.col)
            continue;
        if (board_[from.row][col].type != PieceType::None)
            return false;
    }

    Move trusted{ from, to };
    trusted.castleKingSide = kingSide;
    trusted.castleQueenSide = !kingSide;

    if (!browserAfterFen.empty())
    {
        Board simulated = board_;
        ApplyMoveToBoard(simulated, trusted);
        const std::string expectedBoard = FenBoardKey(browserAfterFen);
        const std::string actualBoard = BoardPlacementFen(simulated);
        if (!expectedBoard.empty() && expectedBoard != actualBoard)
            return false;
    }

    outMove = trusted;
    return true;
}

bool ChessApp::TryTrustedWebsiteMoveFromUci(const std::string& uci, const std::string& browserAfterFen, Move& outMove) const
{
    if (uci.size() < 4 || browserAfterFen.empty())
        return false;

    const Square from = UciToSquare(uci, 0);
    const Square to = UciToSquare(uci, 2);
    if (!from.valid() || !to.valid())
        return false;

    const Piece moving = board_[from.row][from.col];
    if (moving.type == PieceType::None || moving.color != currentTurn_)
        return false;

    Move trusted{ from, to };
    trusted.promotion = uci.size() >= 5 ? PromotionFromUciChar(uci[4]) : PieceType::None;

    if (moving.type == PieceType::King && from.col == 4 && std::abs(to.col - from.col) == 2)
    {
        trusted.castleKingSide = to.col == 6;
        trusted.castleQueenSide = to.col == 2;
    }

    // Baseline startup cannot know en-passant target history. If Chess.com
    // shows a diagonal pawn move to an empty square and the simulated board
    // matches the website after-FEN, trust it as en-passant.
    if (moving.type == PieceType::Pawn && from.col != to.col && board_[to.row][to.col].type == PieceType::None)
        trusted.enPassant = true;

    Board simulated = board_;
    ApplyMoveToBoard(simulated, trusted);

    const std::string expectedBoard = FenBoardKey(browserAfterFen);
    const std::string actualBoard = BoardPlacementFen(simulated);
    if (expectedBoard.empty() || expectedBoard != actualBoard)
        return false;

    outMove = trusted;
    return true;
}
