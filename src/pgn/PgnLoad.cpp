// PGN/PDN parsing and loading.

#include "app/ChessApp.h"

void ChessApp::LoadPgnFromFileDialog()
{
    wchar_t path[MAX_PATH]{};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = MainWindowHandle();
    ofn.lpstrFilter = L"PGN / PDN files (*.pgn;*.pdn)\0*.pgn;*.pdn\0PGN files (*.pgn)\0*.pgn\0PDN files (*.pdn)\0*.pdn\0All files (*.*)\0*.*\0";
    ofn.lpstrDefExt = IsCheckersVariant(boardVariant_) ? L"pdn" : L"pgn";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (!GetOpenFileNameW(&ofn))
        return;

    FILE* file = nullptr;
    _wfopen_s(&file, path, L"rb");
    if (!file)
    {
        engineStatusText_ = L"Could not open PGN / PDN";
        UpdateGameStatus();
        RequestRepaint();
        return;
    }

    fseek(file, 0, SEEK_END);
    const long size = ftell(file);
    fseek(file, 0, SEEK_SET);
    std::string text;
    if (size > 0)
    {
        text.resize(static_cast<size_t>(size));
        fread(text.data(), 1, text.size(), file);
    }
    fclose(file);
    LoadPgnText(text);
}

std::vector<std::string> ChessApp::TokenizePgnMoves(const std::string& pgn)
{
    std::string cleaned;
    cleaned.reserve(pgn.size());
    bool inTag = false;
    bool inTagString = false;
    bool tagEscape = false;
    bool inBraceComment = false;
    bool inSemicolonComment = false;
    int variationDepth = 0;

    for (char ch : pgn)
    {
        if (inSemicolonComment)
        {
            if (ch == '\n')
                inSemicolonComment = false;
            continue;
        }
        if (inBraceComment)
        {
            if (ch == '}')
                inBraceComment = false;
            continue;
        }
        if (inTag)
        {
            // Tag values are quoted strings that may themselves contain ']'.
            if (inTagString)
            {
                if (tagEscape)
                    tagEscape = false;
                else if (ch == '\\')
                    tagEscape = true;
                else if (ch == '"')
                    inTagString = false;
            }
            else if (ch == '"')
            {
                inTagString = true;
            }
            else if (ch == ']')
            {
                inTag = false;
            }
            continue;
        }
        if (variationDepth > 0)
        {
            if (ch == '(')
                ++variationDepth;
            else if (ch == ')')
                --variationDepth;
            continue;
        }

        if (ch == '[') { inTag = true; continue; }
        if (ch == '{') { inBraceComment = true; continue; }
        if (ch == ';') { inSemicolonComment = true; continue; }
        if (ch == '(') { variationDepth = 1; continue; }
        if (ch == '\r' || ch == '\n' || ch == '\t')
            cleaned.push_back(' ');
        else
            cleaned.push_back(ch);
    }

    std::vector<std::string> tokens;
    std::istringstream ss(cleaned);
    std::string token;
    while (ss >> token)
    {
        if (token.empty())
            continue;
        if (token == "1-0" || token == "0-1" || token == "1/2-1/2" || token == "*")
            break;
        if (token[0] == '$')
            continue;
        if (token == "e.p." || token == "ep" || token == "e.p")
            continue;

        // Strip a move number prefix: "12.", "12...", "12.e4" or "12...e5".
        size_t digits = 0;
        while (digits < token.size() && std::isdigit(static_cast<unsigned char>(token[digits])))
            ++digits;
        if (digits < token.size() && token[digits] == '.')
        {
            size_t moveStart = digits;
            while (moveStart < token.size() && token[moveStart] == '.')
                ++moveStart;
            token = token.substr(moveStart);
            if (token.empty())
                continue;
        }
        if (token.find_first_not_of('.') == std::string::npos)
            continue;
        tokens.push_back(token);
    }
    return tokens;
}

bool ChessApp::LoadRemoteMoveListText(const std::string& movesText, const std::string& expectedFen, int& loaded, std::wstring& errorText)
{
    const std::vector<std::string> tokens = TokenizePgnMoves(movesText);
    loaded = 0;
    if (tokens.empty())
    {
        errorText = L"empty website move list";
        return false;
    }

    // Build the website move list transactionally. If parsing/validation
    // fails, restore the exact previous native state; never leave the board
    // partially reset or partially replayed.
    const Board savedBoard = board_;
    const Board savedInitialBoard = initialBoard_;
    const Board savedViewedBoard = viewedBoard_;
    const int savedViewedPly = viewedPly_;
    const PieceColor savedTurn = currentTurn_;
    const CastlingRights savedCastling = castlingRights_;
    const Square savedEnPassant = enPassantTarget_;
    const int savedHalfmove = halfmoveClock_;
    const int savedFullmove = fullmoveNumber_;
    const bool savedGameOver = gameOver_;
    const bool savedDrawByRepetition = drawByRepetition_;
    const int savedRepetitionDrawCount = repetitionDrawCount_;
    const bool savedDrawByFiftyMove = drawByFiftyMoveRule_;
    const bool savedDrawByInsufficientMaterial = drawByInsufficientMaterial_;
    const bool savedBoardEdited = boardEditedPosition_;
    const std::vector<MoveRecord> savedHistory = history_;

    auto restoreSavedState = [&]() {
        board_ = savedBoard;
        initialBoard_ = savedInitialBoard;
        viewedBoard_ = savedViewedBoard;
        viewedPly_ = savedViewedPly;
        currentTurn_ = savedTurn;
        castlingRights_ = savedCastling;
        enPassantTarget_ = savedEnPassant;
        halfmoveClock_ = savedHalfmove;
        fullmoveNumber_ = savedFullmove;
        gameOver_ = savedGameOver;
        drawByRepetition_ = savedDrawByRepetition;
        repetitionDrawCount_ = savedRepetitionDrawCount;
        drawByFiftyMoveRule_ = savedDrawByFiftyMove;
        drawByInsufficientMaterial_ = savedDrawByInsufficientMaterial;
        boardEditedPosition_ = savedBoardEdited;
        history_ = savedHistory;
        UpdateReviewSummary();
        UpdateMoveNavButtons();
        UpdateGameStatus();
        RequestRepaint();
        };

    ResetBoard();

    for (const std::string& token : tokens)
    {
        Move move;
        if (!FindLegalMoveFromSan(token, move))
        {
            errorText = L"website move list stopped at token: ";
            errorText += Utf8ToWide(token);
            restoreSavedState();
            return false;
        }

        MakeMove(move);
        ++loaded;
    }

    if (!expectedFen.empty())
    {
        const std::string expectedKey = FenBoardAndSideKey(expectedFen);
        const std::string actualKey = FenBoardAndSideKey(BuildFen());
        if (!expectedKey.empty() && !actualKey.empty() && expectedKey != actualKey)
        {
            errorText = L"website move list did not match browser board";
            restoreSavedState();
            return false;
        }
    }

    boardEditedPosition_ = false;
    viewedPly_ = -1;
    viewedBoard_ = board_;
    ClearSelection();
    ClearRemoteMoveInFlight();
    UpdateMoveNavButtons();
    UpdateGameStatus();
    UpdateReviewSummary();
    RefreshAnalysis();
    RequestRepaint();
    MaybeStartEngineMove();
    return true;
}

std::vector<std::string> ChessApp::TokenizePdnMoves(const std::string& pdn)
{
    std::vector<std::string> tokens = TokenizePgnMoves(pdn);
    for (std::string& token : tokens)
    {
        token = TrimAscii(token);
        while (!token.empty() && (token.back() == '!' || token.back() == '?'))
            token.pop_back();
        token = TrimAscii(token);
    }
    tokens.erase(std::remove_if(tokens.begin(), tokens.end(), [](const std::string& token) {
        return token.empty();
        }), tokens.end());
    return tokens;
}

bool ChessApp::LooksLikePdnText(const std::string& text)
{
    if (!PgnTagValue(text, "GameType").empty())
        return true;

    const std::string fen = TrimAscii(PgnTagValue(text, "FEN"));
    if (fen.size() >= 2 && (fen[0] == 'W' || fen[0] == 'w' || fen[0] == 'B' || fen[0] == 'b') && fen[1] == ':')
        return true;

    const std::vector<std::string> tokens = TokenizePdnMoves(text);
    for (const std::string& token : tokens)
    {
        std::vector<Square> path;
        bool capture = false;
        if (TryParseCheckersPathToken(Utf8ToWide(token), path, capture))
            return true;
        // The first actual non-checkers move token indicates ordinary PGN.
        if (!token.empty())
            return false;
    }
    return false;
}

void ChessApp::LoadPdnText(const std::string& pdn)
{
    if (appMode_ == AppMode::RemotePlay)
    {
        engineStatusText_ = L"Remote Play supports Standard chess only. Exit Remote Play before loading PDN.";
        UpdateGameStatus();
        RequestRepaint();
        return;
    }

    RequestPlayEngineRestartDeferred(
        L"PDN loaded",
        60,
        AppModeUsesPlayingEngine(appMode_));
    const std::string variantTag = LowerAsciiText(TrimAscii(PgnTagValue(pdn, "Variant")));
    const std::string complexTag = LowerAsciiText(TrimAscii(PgnTagValue(pdn, "ComplexCheckers")));
    const bool complexCheckers = variantTag.find("complex") != std::string::npos ||
        complexTag == "1" || complexTag == "true" || complexTag == "yes" || complexTag == "on";
    boardVariant_ = complexCheckers ? BoardVariant::ComplexCheckers : BoardVariant::Checkers;
    UiSetChecked(boardVariantStandardRadio_, false);
    UiSetChecked(boardVariantFogRadio_, false);
    UiSetChecked(boardVariantCheckersRadio_, boardVariant_ == BoardVariant::Checkers);
    UiSetChecked(boardVariantComplexCheckersRadio_, boardVariant_ == BoardVariant::ComplexCheckers);

    const std::string forceJumpTag = LowerAsciiText(TrimAscii(PgnTagValue(pdn, "ForceJump")));
    forceJumpEnabled_ = forceJumpTag.empty() ||
        (forceJumpTag != "0" && forceJumpTag != "false" &&
            forceJumpTag != "off" && forceJumpTag != "no");
    if (forceJumpCheck_)
        UiSetChecked(forceJumpCheck_, forceJumpEnabled_);

    const std::string majorityTag = LowerAsciiText(TrimAscii(PgnTagValue(pdn, "Majority")));
    majorityEnabled_ = majorityTag == "1" || majorityTag == "true" ||
        majorityTag == "on" || majorityTag == "yes";
    if (majorityCheck_)
        UiSetChecked(majorityCheck_, majorityEnabled_);
    SyncForceJumpCustomOptionControls();
    SyncMajorityCustomOptionControls();
    ResetBoard();

    const std::string setup = PgnTagValue(pdn, "SetUp");
    const std::string startFen = PgnTagValue(pdn, "FEN");
    if (!startFen.empty() && (setup.empty() || setup == "1"))
    {
        Board parsed{};
        PieceColor turn = PieceColor::Black;
        if (!ParseCheckersPdnFen(startFen, parsed, turn))
        {
            engineStatusText_ = L"PDN custom start/FEN was invalid; loading from the standard checkers start instead.";
        }
        else
        {
            board_ = parsed;
            initialBoard_ = parsed;
            viewedBoard_ = parsed;
            currentTurn_ = turn;
            viewedPly_ = -1;
            castlingRights_ = CastlingRights{};
            enPassantTarget_ = {};
            halfmoveClock_ = 0;
            fullmoveNumber_ = 1;
            history_.clear();
            lastMoveFromSquare_ = {};
            lastMoveToSquare_ = {};
            UpdateReviewSummary();
        }
    }

    const std::vector<std::string> tokens = TokenizePdnMoves(pdn);
    int loaded = 0;
    for (const std::string& token : tokens)
    {
        std::vector<Square> path;
        bool capture = false;
        if (!TryParseCheckersPathToken(Utf8ToWide(token), path, capture))
        {
            engineStatusText_ = L"PDN load stopped at move token: " + Utf8ToWide(token);
            break;
        }

        const CheckersMove* legal = FindLegalCheckersMoveByPath(path);
        if (!legal)
        {
            engineStatusText_ = L"PDN load stopped at illegal checkers move: " + Utf8ToWide(token);
            break;
        }

        MakeCheckersMove(*legal, true, false);
        ++loaded;
    }

    if (loaded == static_cast<int>(tokens.size()))
    {
        engineStatusText_ = L"Loaded PDN: " + std::to_wstring(loaded) + L" ply";
    }

    const int restoredAnalysis = RestoreAnalysisResumePayload(pdn);
    if (restoredAnalysis > 0)
        engineStatusText_ += L", with its analysis";
    LoadPgnPlayerNamesFromTags(pdn);

    FinishLoadingGame();
}

void ChessApp::LoadPgnText(const std::string& pgn)
{
    // Files saved by many Windows editors start with a UTF-8 byte-order mark,
    // which would otherwise be read as a bogus first move token.
    if (pgn.rfind("\xEF\xBB\xBF", 0) == 0)
    {
        LoadPgnText(pgn.substr(3));
        return;
    }

    // A loaded game replaces the puzzle on the board.
    if (appMode_ == AppMode::Puzzles)
        SelectModeFromUi(AppMode::AnalyzePosition);

    if (LooksLikePdnText(pgn))
    {
        LoadPdnText(pgn);
        return;
    }

    const std::vector<std::string> tokens = TokenizePgnMoves(pgn);
    const bool explicitCustomPgn = IsExplicitColorCustomPgn(pgn, tokens);

    RequestPlayEngineRestartDeferred(
        explicitCustomPgn ? L"explicit-color custom PGN loaded" : L"PGN loaded",
        60,
        explicitCustomPgn ? false : AppModeUsesPlayingEngine(appMode_));
    if (explicitCustomPgn && appMode_ != AppMode::CustomPlay)
        OnAppModeChanged(AppMode::CustomPlay);

    if (IsCheckersVariant(boardVariant_))
    {
        boardVariant_ = BoardVariant::Standard;
        UiSetChecked(boardVariantStandardRadio_, true);
        UiSetChecked(boardVariantFogRadio_, false);
        UiSetChecked(boardVariantCheckersRadio_, false);
        UiSetChecked(boardVariantComplexCheckersRadio_, false);
    }

    const std::string customStartFen = PgnCustomStartFen(pgn);
    const bool hasCustomStart = !customStartFen.empty() && !IsNormalPgnStartFen(customStartFen);

    if (!customStartFen.empty())
    {
        if (!SetCurrentBoardFromFen(customStartFen, true))
        {
            engineStatusText_ = explicitCustomPgn
                ? L"Custom PGN start position was structurally invalid; loading from normal start instead."
                : L"PGN custom start/FEN was invalid; loading from normal start instead.";
            ResetBoard();
        }
    }
    else
    {
        ResetBoard();
    }

    int loaded = 0;
    for (const std::string& token : tokens)
    {
        PieceColor explicitMover = PieceColor::None;
        std::string customBody;
        if (SplitExplicitColorPgnToken(token, explicitMover, customBody))
        {
            std::wstring detail;
            if (!ApplyExplicitColorCustomPgnToken(token, detail))
            {
                engineStatusText_ = L"Custom PGN load stopped at action: " + Utf8ToWide(token);
                if (!detail.empty())
                    engineStatusText_ += L" (" + detail + L")";
                break;
            }
            ++loaded;
            continue;
        }

        Move move;
        if (!FindLegalMoveFromSan(token, move))
        {
            std::wstring bad = Utf8ToWide(token);
            engineStatusText_ = explicitCustomPgn
                ? L"The game was loaded up to an action without W: or B: in front: " + bad
                : L"The game was loaded up to a move that is not legal here: " + bad;
            break;
        }
        MakeMove(move);
        if (explicitCustomPgn && !history_.empty())
            history_.back().customAction = true;
        ++loaded;
    }

    if (loaded == static_cast<int>(tokens.size()))
    {
        const int moves = explicitCustomPgn ? loaded : (loaded + 1) / 2;
        engineStatusText_ = L"Game loaded: " + std::to_wstring(moves) + (explicitCustomPgn ? L" actions" : (moves == 1 ? L" move" : L" moves"));
    }

    const int restoredAnalysis = explicitCustomPgn ? 0 : RestoreAnalysisResumePayload(pgn);
    if (restoredAnalysis > 0)
        engineStatusText_ += L", with its analysis";
    LoadPgnPlayerNamesFromTags(pgn);

    KeepLoadedTags(pgn);
    LoadRecordedResultFromTags(pgn);
    FinishLoadingGame();
}

void ChessApp::FinishLoadingGame()
{
    boardEditedPosition_ = false;
    enginesPaused_ = false;
    viewedPly_ = -1;
    viewedBoard_ = board_;
    ClearSelection();
    CancelLivePieceAnimation();
    // A finished game is there to be looked at; the engine must not play on.
    if (HasFinalResult() && AppModeUsesPlayingEngine(appMode_) && appMode_ != AppMode::RemotePlay && !history_.empty())
    {
        const std::wstring status = engineStatusText_;
        SelectModeFromUi(AppMode::AnalyzePosition);
        engineStatusText_ = status;
    }
    UpdateMoveNavButtons();
    UpdateControlEnabledState();
    UpdatePlayerNameFields();
    UpdateGameStatus();
    UpdateReviewSummary();
    RefreshAnalysis();
    RequestRepaint();
    MaybeStartEngineMove();
}

void ChessApp::KeepLoadedTags(const std::string& pgn)
{
    // Everything this app does not manage itself goes back into the file when
    // the game is saved or copied again.
    static const std::set<std::string> managed = { "white", "black", "result", "setup", "fen", "custom", "variant",
        "termination", "currentposition", "directxchesscustom", "directxchessanalysis" };
    loadedTags_.clear();
    std::istringstream lines(pgn);
    std::string line;
    while (std::getline(lines, line))
    {
        line = TrimAscii(line);
        if (line.empty() && !loadedTags_.empty())
            break;
        const size_t space = line.find(' ');
        if (line.size() < 4 || line.front() != '[' || line.back() != ']' || space == std::string::npos)
            continue;
        const std::string name = line.substr(1, space - 1);
        const std::string value = PgnTagValue(line, name);
        if (!value.empty() && managed.count(LowerAsciiText(name)) == 0)
            loadedTags_.emplace_back(name, value);
    }
}
