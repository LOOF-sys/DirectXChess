// PGN/PDN building, tags, clipboard and save dialogs.

#include "app/ChessApp.h"

std::string ChessApp::PgnEscapeTagValue(const std::string& value)
{
    std::string out;
    out.reserve(value.size());
    for (char ch : value)
    {
        if (ch == '\\' || ch == '"')
            out.push_back('\\');
        out.push_back(ch);
    }
    return out;
}

bool ChessApp::PgnTagNameEquals(const std::string& a, const std::string& b)
{
    return _stricmp(a.c_str(), b.c_str()) == 0;
}

std::string ChessApp::PgnTagValue(const std::string& pgn, const std::string& tagName)
{
    size_t pos = 0;
    while ((pos = pgn.find('[', pos)) != std::string::npos)
    {
        ++pos;
        while (pos < pgn.size() && std::isspace(static_cast<unsigned char>(pgn[pos])))
            ++pos;

        size_t nameStart = pos;
        while (pos < pgn.size() && !std::isspace(static_cast<unsigned char>(pgn[pos])) && pgn[pos] != ']' && pgn[pos] != '"')
            ++pos;
        const std::string name = pgn.substr(nameStart, pos - nameStart);
        while (pos < pgn.size() && std::isspace(static_cast<unsigned char>(pgn[pos])))
            ++pos;
        if (pos >= pgn.size() || pgn[pos] != '"')
            continue;
        ++pos;

        std::string value;
        bool escaped = false;
        for (; pos < pgn.size(); ++pos)
        {
            const char ch = pgn[pos];
            if (escaped)
            {
                value.push_back(ch);
                escaped = false;
                continue;
            }
            if (ch == '\\')
            {
                escaped = true;
                continue;
            }
            if (ch == '"')
                break;
            value.push_back(ch);
        }

        if (PgnTagNameEquals(name, tagName))
            return value;
    }
    return {};
}

std::string ChessApp::BuildFenFromBoardFields(const Board& board, const std::string& side, const std::string& castling, const std::string& ep, int halfmove, int fullmove)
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

    const std::string safeSide = (!side.empty() && side[0] == 'b') ? "b" : "w";
    const std::string safeCastling = castling.empty() ? "-" : castling;
    const std::string safeEp = ep.empty() ? "-" : ep;
    fen << ' ' << safeSide << ' ' << safeCastling << ' ' << safeEp << ' ';
    fen << std::max(0, halfmove) << ' ' << std::max(1, fullmove);
    return fen.str();
}

bool ChessApp::IsNormalPgnStartFen(const std::string& fen)
{
    std::istringstream stream(fen);
    std::string placement;
    std::string side;
    std::string castling;
    std::string ep;
    if (!(stream >> placement >> side >> castling >> ep))
        return true;

    return placement == "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR" &&
        side == "w" &&
        castling == "KQkq" &&
        ep == "-";
}

std::string ChessApp::PgnStartingFen() const
{
    if (!history_.empty() && !history_.front().beforeFen.empty())
        return history_.front().beforeFen;
    return BuildFen();
}

std::string ChessApp::BuildCompressedCustomStartFromFen(const std::string& fen)
{
    std::istringstream stream(fen);
    std::string placement;
    std::string side;
    std::string castling;
    std::string ep;
    int halfmove = 0;
    int fullmove = 1;
    if (!(stream >> placement >> side >> castling >> ep))
        return {};
    if (int value = 0; stream >> value)
    {
        halfmove = value;
        if (stream >> value)
            fullmove = value;
    }

    Board board{};
    PieceColor unusedTurn = PieceColor::White;
    Square unusedEp{};
    if (!ChesskitParseFenBoard(fen, board, unusedTurn, unusedEp))
        return {};

    std::ostringstream custom;
    bool first = true;
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Piece& piece = board[row][col];
            if (piece.type == PieceType::None)
                continue;

            if (!first)
                custom << ',';
            first = false;

            char ch = PieceFenChar(piece.type);
            if (piece.color == PieceColor::White)
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            custom << ch << '@' << SquareToUci(Square{ row, col });
        }
    }

    custom << ";turn=" << ((!side.empty() && side[0] == 'b') ? "b" : "w");
    custom << ";castle=" << (castling.empty() ? "-" : castling);
    custom << ";ep=" << (ep.empty() ? "-" : ep);
    custom << ";hm=" << std::max(0, halfmove);
    custom << ";fm=" << std::max(1, fullmove);
    return custom.str();
}

bool ChessApp::ParseCompressedCustomStartToFen(const std::string& custom, std::string& outFen)
{
    outFen.clear();
    if (TrimAscii(custom).empty())
        return false;

    Board board{};
    std::string side = "w";
    std::string castling = "-";
    std::string ep = "-";
    int halfmove = 0;
    int fullmove = 1;

    std::vector<std::string> sections;
    std::string section;
    std::istringstream customStream(custom);
    while (std::getline(customStream, section, ';'))
        sections.push_back(TrimAscii(section));
    if (sections.empty())
        return false;

    std::istringstream pieces(sections[0]);
    std::string token;
    while (std::getline(pieces, token, ','))
    {
        token = TrimAscii(token);
        if (token.empty())
            continue;

        char pieceChar = 0;
        std::string squareText;
        const size_t at = token.find('@');
        if (at != std::string::npos)
        {
            if (at != 1 || token.size() < at + 3)
                return false;
            pieceChar = token[0];
            squareText = token.substr(at + 1, 2);
        }
        else if (token.size() >= 3)
        {
            // Also accept the compact a2P/a7p style if old hand-written PGNs use it.
            squareText = token.substr(0, 2);
            pieceChar = token[2];
        }
        else
        {
            return false;
        }

        const PieceType type = PieceTypeFromFenChar(pieceChar);
        const Square sq = UciToSquare(squareText, 0);
        if (type == PieceType::None || !sq.valid())
            return false;

        board[sq.row][sq.col] = Piece{ type, std::isupper(static_cast<unsigned char>(pieceChar)) ? PieceColor::White : PieceColor::Black };
    }

    for (size_t i = 1; i < sections.size(); ++i)
    {
        const std::string& item = sections[i];
        const size_t equals = item.find('=');
        if (equals == std::string::npos)
            continue;
        const std::string key = TrimAscii(item.substr(0, equals));
        const std::string value = TrimAscii(item.substr(equals + 1));
        if (_stricmp(key.c_str(), "turn") == 0)
            side = (!value.empty() && value[0] == 'b') ? "b" : "w";
        else if (_stricmp(key.c_str(), "castle") == 0)
            castling = value.empty() ? "-" : value;
        else if (_stricmp(key.c_str(), "ep") == 0)
            ep = value.empty() ? "-" : value;
        else if (_stricmp(key.c_str(), "hm") == 0)
            halfmove = std::max(0, atoi(value.c_str()));
        else if (_stricmp(key.c_str(), "fm") == 0)
            fullmove = std::max(1, atoi(value.c_str()));
    }

    outFen = BuildFenFromBoardFields(board, side, castling, ep, halfmove, fullmove);
    return true;
}

std::string ChessApp::PgnCustomStartFen(const std::string& pgn) const
{
    const std::string setup = PgnTagValue(pgn, "SetUp");
    const std::string fen = PgnTagValue(pgn, "FEN");
    if (!fen.empty() && (setup.empty() || setup == "1"))
    {
        Board parsed{};
        PieceColor turn = PieceColor::White;
        Square ep{};
        if (ChesskitParseFenBoard(fen, parsed, turn, ep))
            return fen;
    }

    std::string customFen;
    const std::string custom = PgnTagValue(pgn, "Custom");
    if (!custom.empty() && ParseCompressedCustomStartToFen(custom, customFen))
        return customFen;

    return {};
}

bool ChessApp::IsStandardCheckersStartingBoard(const Board& state) const
{
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Square square{ row, col };
            Piece expected{};
            const int number = CheckersSquareNumber(square);
            if (number >= 1 && number <= 12)
                expected = Piece{ PieceType::Pawn, PieceColor::Black };
            else if (number >= 21 && number <= 32)
                expected = Piece{ PieceType::Pawn, PieceColor::White };
            const Piece actual = state[row][col];
            if (actual.type != expected.type || actual.color != expected.color)
                return false;
        }
    }
    return true;
}

bool ChessApp::IsComplexCheckersStartingBoard(const Board& state) const
{
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            Piece expected{};
            if (row <= 1)
                expected = Piece{ PieceType::Pawn, PieceColor::Black };
            else if (row >= 6)
                expected = Piece{ PieceType::Pawn, PieceColor::White };
            const Piece actual = state[row][col];
            if (actual.type != expected.type || actual.color != expected.color)
                return false;
        }
    }
    return true;
}

std::string ChessApp::BuildPdnText() const
{
    std::ostringstream pdn;
    std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_s(&local, &now);
    char date[32]{};
    std::strftime(date, sizeof(date), "%Y.%m.%d", &local);

    const std::string result = CurrentPgnResult();
    pdn << (boardVariant_ == BoardVariant::ComplexCheckers
        ? "[Event \"DirectXChess complex-checkers game\"]\n"
        : "[Event \"DirectXChess checkers game\"]\n");
    pdn << "[Site \"Local\"]\n";
    pdn << "[Date \"" << date << "\"]\n";
    pdn << "[Round \"-\"]\n";
    pdn << "[Black \"" << PgnEscapeTagValue(PgnHeaderName(PieceColor::Black)) << "\"]\n";
    pdn << "[White \"" << PgnEscapeTagValue(PgnHeaderName(PieceColor::White)) << "\"]\n";
    pdn << "[Result \"" << result << "\"]\n";
    pdn << "[GameType \"21,B,8,8,N1,0\"]\n";
    pdn << "[Variant \"" << (boardVariant_ == BoardVariant::ComplexCheckers ? "Complex Checkers" : "Checkers") << "\"]\n";
    pdn << "[ComplexCheckers \"" << (boardVariant_ == BoardVariant::ComplexCheckers ? "1" : "0") << "\"]\n";
    pdn << "[ForceJump \"" << (forceJumpEnabled_ ? "1" : "0") << "\"]\n";
    pdn << "[Majority \"" << (majorityEnabled_ ? "1" : "0") << "\"]\n";
    const bool standardStart = boardVariant_ == BoardVariant::ComplexCheckers
        ? IsComplexCheckersStartingBoard(initialBoard_)
        : IsStandardCheckersStartingBoard(initialBoard_);
    // Complex Checkers is nonstandard PDN, so always embed its exact 64-square
    // initial position even when it matches this client's default complex setup.
    if (boardVariant_ == BoardVariant::ComplexCheckers || !standardStart)
    {
        const PieceColor startTurn = history_.empty() ? currentTurn_ : history_.front().mover;
        pdn << "[SetUp \"1\"]\n";
        pdn << "[FEN \"" << BuildCheckersPdnFen(initialBoard_, startTurn) << "\"]\n";
    }
    pdn << "\n";

    int moveNumber = 1;
    bool firstCheckersMove = true;
    for (const MoveRecord& record : history_)
    {
        if (!IsCheckersVariant(record.boardVariant))
            continue;
        if (record.mover == PieceColor::Black)
            pdn << moveNumber << ". ";
        else if (firstCheckersMove)
            pdn << moveNumber << "... ";
        pdn << record.san << ' ';
        if (record.mover == PieceColor::White)
            ++moveNumber;
        firstCheckersMove = false;
    }
    pdn << result << "\n";
    return pdn.str();
}

std::string ChessApp::BuildPgnText() const
{
    if (IsCheckersVariant(boardVariant_))
        return BuildPdnText();
    std::ostringstream pgn;

    std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_s(&local, &now);
    char date[32]{};
    std::strftime(date, sizeof(date), "%Y.%m.%d", &local);

    const bool explicitCustomHistory = std::any_of(history_.begin(), history_.end(), [](const MoveRecord& record) {
        return !IsCheckersVariant(record.boardVariant) && record.customAction;
        });
    const std::string result = explicitCustomHistory ? "*" : CurrentPgnResult();
    const auto loaded = [this](const char* name, const std::string& fallback) {
        for (const auto& [tag, value] : loadedTags_)
        {
            if (PgnTagNameEquals(tag, name))
                return value;
        }
        return fallback;
    };
    const auto tag = [&pgn](const std::string& name, const std::string& value) {
        pgn << '[' << name << " \"" << PgnEscapeTagValue(value) << "\"]\n";
    };
    tag("Event", loaded("Event", "DirectXChess game"));
    tag("Site", loaded("Site", "Local"));
    tag("Date", loaded("Date", date));
    tag("Round", loaded("Round", "-"));
    tag("White", PgnHeaderName(PieceColor::White));
    tag("Black", PgnHeaderName(PieceColor::Black));
    tag("Result", result);
    for (const auto& [name, value] : loadedTags_)
    {
        if (!PgnTagNameEquals(name, "Event") && !PgnTagNameEquals(name, "Site") &&
            !PgnTagNameEquals(name, "Date") && !PgnTagNameEquals(name, "Round"))
            tag(name, value);
    }
    if (!recordedTermination_.empty())
        tag("Termination", recordedTermination_);
    if (explicitCustomHistory)
    {
        pgn << "[Variant \"DirectXChess Custom\"]\n";
        pgn << "[DirectXChessCustom \"1\"]\n";
    }

    const std::string startFen = PgnStartingFen();
    if (explicitCustomHistory || !IsNormalPgnStartFen(startFen))
    {
        pgn << "[SetUp \"1\"]\n";
        pgn << "[FEN \"" << PgnEscapeTagValue(startFen) << "\"]\n";
        const std::string custom = BuildCompressedCustomStartFromFen(startFen);
        if (!custom.empty())
            pgn << "[Custom \"" << PgnEscapeTagValue(custom) << "\"]\n";
    }

    pgn << "\n";

    if (explicitCustomHistory)
    {
        // These are action numbers, not alternating chess move numbers. Every
        // token carries its own mover, so W: can legally follow W: (or B: follow B:).
        for (size_t i = 0; i < history_.size(); ++i)
            pgn << (i + 1) << ". " << BuildExplicitColorCustomPgnToken(history_[i]) << ' ';
    }
    else
    {
        // Number moves from the start position's fullmove counter, and use
        // "N..." when the game starts with Black to move (custom FEN starts).
        int moveNumber = 1;
        {
            std::istringstream fenFields(startFen);
            std::string field;
            for (int i = 0; i < 6 && fenFields >> field; ++i)
            {
                if (i == 5)
                    moveNumber = std::max(1, atoi(field.c_str()));
            }
        }
        bool firstMove = true;
        for (const MoveRecord& record : history_)
        {
            if (record.mover != PieceColor::Black)
                pgn << moveNumber << ". ";
            else if (firstMove)
                pgn << moveNumber << "... ";
            pgn << record.san << ' ';
            if (record.mover == PieceColor::Black)
                ++moveNumber;
            firstMove = false;
        }
    }
    pgn << result << "\n";
    return pgn.str();
}

std::string ChessApp::CurrentPgnResult() const
{
    if (!gameOver_)
        return recordedResult_.empty() ? "*" : recordedResult_;
    if (gameEndedOnTime_)
        return gameWinner_ == PieceColor::White ? "1-0" : (gameWinner_ == PieceColor::Black ? "0-1" : "1/2-1/2");
    if (gameWinner_ == PieceColor::White)
        return "1-0";
    if (gameWinner_ == PieceColor::Black)
        return "0-1";
    if (AnyOptionalDrawActive())
        return "1/2-1/2";

    if (IsCheckersVariant(boardVariant_))
    {
        if (IsCheckersDisconnectedComplexDraw(board_))
        {
            const PieceColor leader = CheckersMaterialLeader(board_);
            if (majorityEnabled_ && leader == PieceColor::White)
                return "1-0";
            if (majorityEnabled_ && leader == PieceColor::Black)
                return "0-1";
            return "1/2-1/2";
        }
        const bool hasMoves = !GenerateAllCheckersMoves(currentTurn_, board_).empty();
        if (!hasMoves)
            return currentTurn_ == PieceColor::White ? "0-1" : "1-0";
        return "*";
    }

    const bool inCheck = IsKingInCheck(board_, currentTurn_);
    const bool hasMoves = HasAnyLegalMoves(currentTurn_);
    if (!hasMoves && inCheck)
        return currentTurn_ == PieceColor::White ? "0-1" : "1-0";
    if (!hasMoves && !inCheck)
        return "1/2-1/2";
    return "*";
}

void ChessApp::CopyPgnToClipboard()
{
    const std::string pgn = BuildPgnText();
    const std::wstring wide = Utf8ToWide(pgn);
    if (!OpenClipboard(hwnd_))
        return;

    EmptyClipboard();
    const size_t bytes = (wide.size() + 1) * sizeof(wchar_t);
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (memory)
    {
        void* data = GlobalLock(memory);
        if (data)
        {
            memcpy(data, wide.c_str(), bytes);
            GlobalUnlock(memory);
            SetClipboardData(CF_UNICODETEXT, memory);
            memory = nullptr;
            engineStatusText_ = IsCheckersVariant(boardVariant_) ? L"PDN copied to clipboard" : L"PGN copied to clipboard";
        }
    }
    if (memory)
        GlobalFree(memory);
    CloseClipboard();
    UpdateGameStatus();
    RequestRepaint();
}

void ChessApp::SavePgnToFileDialog()
{
    wchar_t path[MAX_PATH]{};
    wcscpy_s(path, IsCheckersVariant(boardVariant_) ? L"game.pdn" : L"game.pgn");
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = MainWindowHandle();
    ofn.lpstrFilter = IsCheckersVariant(boardVariant_)
        ? L"PDN files (*.pdn)\0*.pdn\0All files (*.*)\0*.*\0"
        : L"PGN files (*.pgn)\0*.pgn\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = IsCheckersVariant(boardVariant_) ? L"pdn" : L"pgn";

    if (!GetSaveFileNameW(&ofn))
        return;

    const std::string pgn = BuildPgnText();
    FILE* file = nullptr;
    _wfopen_s(&file, path, L"wb");
    if (!file)
    {
        engineStatusText_ = IsCheckersVariant(boardVariant_) ? L"Could not save PDN" : L"Could not save PGN";
    }
    else
    {
        fwrite(pgn.data(), 1, pgn.size(), file);
        fclose(file);
        engineStatusText_ = IsCheckersVariant(boardVariant_) ? L"PDN saved" : L"PGN saved";
    }
    UpdateGameStatus();
    RequestRepaint();
}

void ChessApp::SavePositionToFileDialog()
{
    wchar_t path[MAX_PATH]{};
    wcscpy_s(path, IsCheckersVariant(boardVariant_)
        ? L"analysis-position.pdn" : L"analysis-position.pgn");
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = MainWindowHandle();
    ofn.lpstrFilter = IsCheckersVariant(boardVariant_)
        ? L"PDN position with analysis (*.pdn)\0*.pdn\0All files (*.*)\0*.*\0"
        : L"PGN position with analysis (*.pgn)\0*.pgn\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = IsCheckersVariant(boardVariant_) ? L"pdn" : L"pgn";
    if (!GetSaveFileNameW(&ofn))
        return;

    const std::string text = BuildPositionText();
    FILE* file = nullptr;
    _wfopen_s(&file, path, L"wb");
    if (!file)
    {
        engineStatusText_ = L"Could not save resumable position";
    }
    else
    {
        fwrite(text.data(), 1, text.size(), file);
        fclose(file);
        engineStatusText_ = L"Saved PGN/PDN position with stored evaluation data";
    }
    UpdateGameStatus();
    RequestRepaint();
}

void ChessApp::PastePgnFromClipboard()
{
    if (!OpenClipboard(hwnd_))
    {
        engineStatusText_ = L"Could not open clipboard";
        UpdateGameStatus();
        RequestRepaint();
        return;
    }

    std::string pgnText;

    HANDLE unicodeHandle = GetClipboardData(CF_UNICODETEXT);
    if (unicodeHandle)
    {
        const wchar_t* wide = static_cast<const wchar_t*>(GlobalLock(unicodeHandle));
        if (wide)
        {
            pgnText = WideToUtf8(wide);
            GlobalUnlock(unicodeHandle);
        }
    }

    if (pgnText.empty())
    {
        HANDLE ansiHandle = GetClipboardData(CF_TEXT);
        if (ansiHandle)
        {
            const char* ansi = static_cast<const char*>(GlobalLock(ansiHandle));
            if (ansi)
            {
                pgnText = ansi;
                GlobalUnlock(ansiHandle);
            }
        }
    }

    CloseClipboard();

    if (TrimAscii(pgnText).empty())
    {
        engineStatusText_ = L"Clipboard does not contain PGN or FEN text";
        UpdateGameStatus();
        RequestRepaint();
        return;
    }

    // A bare FEN is loaded as a game that starts from that position.
    const std::string trimmed = TrimAscii(pgnText);
    const size_t firstSpace = trimmed.find(' ');
    const std::string placement = trimmed.substr(0, firstSpace);
    if (trimmed.find('\n') == std::string::npos && trimmed.find('[') == std::string::npos &&
        std::count(placement.begin(), placement.end(), '/') == 7)
    {
        pgnText = "[SetUp \"1\"]\n[FEN \"" + trimmed + "\"]\n\n*\n";
    }

    LoadPgnText(pgnText);
}
