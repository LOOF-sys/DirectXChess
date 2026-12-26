// Remote-play HTTP bridge for the browser extension.

#include "app/ChessApp.h"

std::string ChessApp::JsonStringValue(const std::string& body, const std::string& key, const std::string& fallback)
{
    const std::string needle = "\"" + key + "\"";
    size_t pos = body.find(needle);
    if (pos == std::string::npos)
        return fallback;
    pos = body.find(':', pos + needle.size());
    if (pos == std::string::npos)
        return fallback;
    pos = body.find('"', pos);
    if (pos == std::string::npos)
        return fallback;

    std::string out;
    bool escape = false;
    for (size_t i = pos + 1; i < body.size(); ++i)
    {
        const char ch = body[i];

        if (escape)
        {
            switch (ch)
            {
            case '"': out.push_back('"'); break;
            case '\\': out.push_back('\\'); break;
            case '/': out.push_back('/'); break;
            case 'b': out.push_back('\b'); break;
            case 'f': out.push_back('\f'); break;
            case 'n': out.push_back('\n'); break;
            case 'r': out.push_back('\r'); break;
            case 't': out.push_back('\t'); break;
            default:
                // Keep unknown escapes literally enough for this local JSON.
                out.push_back(ch);
                break;
            }
            escape = false;
            continue;
        }

        if (ch == '\\')
        {
            escape = true;
            continue;
        }

        if (ch == '"')
            return out;

        out.push_back(ch);
    }

    return fallback;
}

bool ChessApp::JsonBoolValue(const std::string& body, const std::string& key, bool fallback)
{
    const std::string needle = "\"" + key + "\"";
    size_t pos = body.find(needle);
    if (pos == std::string::npos)
        return fallback;
    pos = body.find(':', pos + needle.size());
    if (pos == std::string::npos)
        return fallback;
    ++pos;
    while (pos < body.size() && std::isspace(static_cast<unsigned char>(body[pos])))
        ++pos;
    if (body.compare(pos, 4, "true") == 0)
        return true;
    if (body.compare(pos, 5, "false") == 0)
        return false;
    return fallback;
}

unsigned long long ChessApp::JsonUnsignedLongLongValue(const std::string& body, const std::string& key, unsigned long long fallback)
{
    const std::string needle = "\"" + key + "\"";
    size_t pos = body.find(needle);
    if (pos == std::string::npos)
        return fallback;
    pos = body.find(':', pos + needle.size());
    if (pos == std::string::npos)
        return fallback;
    ++pos;
    while (pos < body.size() && std::isspace(static_cast<unsigned char>(body[pos])))
        ++pos;

    const char* start = body.c_str() + pos;
    char* end = nullptr;
    unsigned long long value = std::strtoull(start, &end, 10);
    if (end == start)
        return fallback;
    return value;
}

std::string ChessApp::JsonEscape(const std::string& value)
{
    std::string out;
    for (char ch : value)
    {
        if (ch == '"' || ch == '\\')
        {
            out.push_back('\\');
            out.push_back(ch);
        }
        else if (ch == '\n')
        {
            out += "\\n";
        }
        else
        {
            out.push_back(ch);
        }
    }
    return out;
}

std::string ChessApp::HttpJson(const std::string& json, int code, const char* status)
{
    std::ostringstream out;
    out << "HTTP/1.1 " << code << " " << status << "\r\n"
        << "Content-Type: application/json\r\n"
        << "Access-Control-Allow-Origin: *\r\n"
        << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
        << "Access-Control-Allow-Headers: Content-Type\r\n"
        << "Content-Length: " << json.size() << "\r\n"
        << "Connection: close\r\n\r\n"
        << json;
    return out.str();
}

bool ChessApp::RemoteShouldEvaluate() const
{
    return remoteEvalEnabled_ || (remoteEvalCheck_ && UiIsChecked(remoteEvalCheck_));
}

bool ChessApp::IsRemotePlayAsEngineEnabled() const
{
    return remotePlayAsEngineCheck_ &&
        UiIsChecked(remotePlayAsEngineCheck_);
}

const char* ChessApp::PieceColorJson(PieceColor color)
{
    switch (color)
    {
    case PieceColor::White: return "white";
    case PieceColor::Black: return "black";
    default: return "none";
    }
}

bool ChessApp::ShouldReuseRemoteEngineMoveSearchForEval() const
{
    return appMode_ == AppMode::RemotePlay &&
        RemoteShouldEvaluate() &&
        IsRemotePlayAsEngineEnabled() &&
        currentTurn_ == playerColor_;
}

bool ChessApp::IsRemoteExtensionReady() const
{
    if (appMode_ != AppMode::RemotePlay || !remoteExtensionConnected_)
        return false;
    if (remoteLastPollTick_ == 0)
        return false;
    return GetTickCount() - remoteLastPollTick_ < 5000;
}

bool ChessApp::HasRemoteMoveInFlight() const
{
    return remoteMoveInFlight_;
}

bool ChessApp::IsRemoteMoveInFlightStale(DWORD staleMs) const
{
    return remoteMoveInFlight_ &&
        remoteMoveInFlightStartedTick_ != 0 &&
        GetTickCount() - remoteMoveInFlightStartedTick_ > staleMs;
}

void ChessApp::ClearRemoteMoveInFlight()
{
    remoteMoveInFlight_ = false;
    remoteMoveDelivered_ = false;
    remoteMoveInFlightStartedTick_ = 0;
    remoteMoveInFlightId_ = 0;
    remoteMoveInFlightUci_.clear();
    remoteMoveBeforeFen_.clear();
    remoteMoveAfterFen_.clear();
}

bool ChessApp::BeginRemoteLocalMove(const std::string& uci, const std::string& beforeFen)
{
    if (uci.empty() || !IsRemoteExtensionReady())
        return false;

    if (remoteMoveInFlight_)
    {
        if (!IsRemoteMoveInFlightStale())
            return false;

        // Never let an old missing /moveApplied or /moveFailed permanently
        // lock the player out when the client says it is their turn.
        ClearRemoteMoveInFlight();
    }

    remoteMoveInFlight_ = true;
    remoteMoveDelivered_ = false;
    remoteMoveInFlightStartedTick_ = GetTickCount();
    remoteMoveInFlightId_ = remoteNextMoveId_++;
    if (remoteNextMoveId_ == 0)
        remoteNextMoveId_ = 1;
    remoteMoveInFlightUci_ = uci;
    remoteMoveBeforeFen_ = beforeFen;
    remoteMoveAfterFen_.clear();
    return true;
}

void ChessApp::ClearStaleRemoteMoveIfPlayersTurn()
{
    if (appMode_ == AppMode::RemotePlay &&
        currentTurn_ == playerColor_ &&
        IsRemoteMoveInFlightStale())
    {
        ClearRemoteMoveInFlight();
        engineStatusText_ = L"Remote Play: cleared stale pending browser confirmation on your turn.";
    }
}

void ChessApp::MarkRemoteLocalMoveAppliedLocally(const std::string& afterFen)
{
    if (remoteMoveInFlight_)
        remoteMoveAfterFen_ = afterFen;
}

std::string ChessApp::RemoteMoveForPoll()
{
    if (!remoteMoveInFlight_ || remoteMoveInFlightUci_.empty())
        return {};

    // Keep returning the pending move until /moveApplied or /moveFailed.
    // The extension deduplicates by moveId, so this makes delivery reliable
    // without causing duplicate website moves.
    remoteMoveDelivered_ = true;
    return remoteMoveInFlightUci_;
}

unsigned long long ChessApp::RemoteMoveIdForPoll() const
{
    return remoteMoveInFlight_ ? remoteMoveInFlightId_ : 0;
}

std::string ChessApp::RemotePollDiagnosticJson()
{
    std::string reason = "ready";

    if (appMode_ != AppMode::RemotePlay)
        reason = "not in Remote Play mode";
    else if (!IsRemotePlayAsEngineEnabled())
        reason = "Play as Engine is off";
    else if (gameOver_)
        reason = "game over";
    else if (engineThinking_)
        reason = "engine search already running";
    else if (currentTurn_ != playerColor_)
        reason = "not player/engine turn";
    else if (!IsRemoteExtensionReady())
        reason = "extension not ready/polling";
    else if (remoteMoveInFlight_)
        reason = IsRemoteMoveInFlightStale()
        ? "stale move in flight will be cleared on next engine attempt"
        : "move in flight awaiting browser confirmation";
    else if (!engineReady_ || !engine_.IsRunning())
        reason = "primary engine not ready";
    else if (remoteLastClickFailureBlocked_)
        reason = "last browser click failed; waiting for a new website move or restart";

    return std::string(",\"diagnostic\":{\"reason\":\"") + JsonEscape(reason) +
        "\",\"turn\":\"" + PieceColorJson(currentTurn_) +
        "\",\"playerColor\":\"" + PieceColorJson(playerColor_) +
        "\",\"playAsEngine\":" + (IsRemotePlayAsEngineEnabled() ? "true" : "false") +
        ",\"gameOver\":" + (gameOver_ ? "true" : "false") +
        ",\"engineThinking\":" + (engineThinking_ ? "true" : "false") +
        ",\"extensionReady\":" + (IsRemoteExtensionReady() ? "true" : "false") +
        ",\"primaryReady\":" + (engineReady_ ? "true" : "false") +
        ",\"primaryRunning\":" + (engine_.IsRunning() ? "true" : "false") +
        ",\"moveInFlight\":" + (remoteMoveInFlight_ ? "true" : "false") +
        ",\"moveInFlightUci\":\"" + JsonEscape(remoteMoveInFlightUci_) +
        "\",\"lastClickFailed\":" + (remoteLastClickFailureBlocked_ ? "true" : "false") +
        ",\"lastClickFailedMove\":\"" + JsonEscape(remoteLastClickFailureMove_) +
        "\",\"lastClickFailureReason\":\"" + JsonEscape(remoteLastClickFailureReason_) +
        "\"}";
}

bool ChessApp::CompleteRemoteMoveAck(const std::string& uci, unsigned long long moveId)
{
    if (!remoteMoveInFlight_)
        return false;
    if (moveId != 0 && remoteMoveInFlightId_ != 0 && moveId != remoteMoveInFlightId_)
        return false;
    if (!uci.empty() && !remoteMoveInFlightUci_.empty() && uci != remoteMoveInFlightUci_)
        return false;

    if (pendingPremoveAwaitingConfirmation_ &&
        (uci.empty() || MoveToUci(pendingPremoveMove_) == uci))
    {
        ClearPendingPremove();
    }

    ClearRemoteMoveInFlight();
    return true;
}

bool ChessApp::RemoteMoveAckMatches(const std::string& uci, unsigned long long moveId) const
{
    if (!remoteMoveInFlight_)
        return false;
    if (moveId != 0 && remoteMoveInFlightId_ != 0 && moveId != remoteMoveInFlightId_)
        return false;
    if (!uci.empty() && !remoteMoveInFlightUci_.empty() && uci != remoteMoveInFlightUci_)
        return false;
    return true;
}

bool ChessApp::TryApplyRemoteMoveFailedAsApplied(const std::string& uci, unsigned long long moveId, const std::string& browserFen, const std::string& body)
{
    if (appMode_ != AppMode::RemotePlay || !RemoteMoveAckMatches(uci, moveId) || uci.empty() || browserFen.empty())
        return false;

    Move move;
    if (!TryTrustedWebsiteMoveFromUci(uci, browserFen, move))
        return false;

    const bool wasCapture = move.enPassant || board_[move.to.row][move.to.col].type != PieceType::None;

    // The extension reported failure, but the browser FEN proves the move
    // already landed. Apply the queued move instead of clearing it; this
    // prevents one-ply desyncs such as Qxd4 being skipped while the website
    // already has the queen on d4.
    MakeMove(move);
    ApplyRemoteClockSyncFromJson(body, false);
    remoteLastClickFailureBlocked_ = false;
    remoteLastClickFailureMove_.clear();
    remoteLastClickFailureReason_.clear();
    PlayMoveSound(wasCapture);

    CompleteRemoteMoveAck(uci, moveId);

    RefreshAnalysis();
    engineStatusText_ = L"Remote Play recovered applied move from browser FEN after false failure: ";
    engineStatusText_ += Utf8ToWide(uci);

    MaybeStartEngineMove();
    return true;
}

void ChessApp::FailRemoteMoveAck(const std::string& uci, unsigned long long moveId, const std::string& reason, const std::string& browserFen)
{
    const bool matches = remoteMoveInFlight_ &&
        (moveId == 0 || remoteMoveInFlightId_ == 0 || moveId == remoteMoveInFlightId_) &&
        (uci.empty() || remoteMoveInFlightUci_.empty() || uci == remoteMoveInFlightUci_);

    if (matches)
    {
        // Do not repair failed website clicks by loading browser FEN. That
        // deletes/rebases native history and hides the real click failure.
        // The extension now retries the click until it is actually applied.
        if (pendingPremoveAwaitingConfirmation_)
            ClearPendingPremove();
        ClearRemoteMoveInFlight();
    }

    engineStatusText_ = L"Remote Play move was not applied by extension";
    if (!reason.empty())
    {
        engineStatusText_ += L": ";
        engineStatusText_ += Utf8ToWide(reason);
    }
}

void ChessApp::ResetRemotePlayTransportState(const std::string& reason, bool clearTerminalState)
{
    ClearRemoteMoveInFlight();
    ClearPendingPremove();
    remoteLastClickFailureBlocked_ = false;
    remoteLastClickFailureMove_.clear();
    remoteLastClickFailureReason_.clear();

    if (clearTerminalState)
        ClearRemoteTerminalStateForNewPosition(reason.empty() ? "transport reset" : reason);

    engineStatusText_ = L"Remote Play transport reset";
    if (!reason.empty())
    {
        engineStatusText_ += L": ";
        engineStatusText_ += Utf8ToWide(reason);
    }
}

std::string ChessApp::HandleRemoteHttpRequest(const std::string& method, const std::string& path, const std::string& body)
{
    if (method == "OPTIONS")
        return HttpJson("{\"ok\":true}");

    if (path == "/status")
    {
        const bool ready = appMode_ == AppMode::RemotePlay;
        const bool polling = remoteLastPollTick_ != 0 && GetTickCount() - remoteLastPollTick_ < 5000;
        std::string json = std::string("{\"ok\":true,\"remoteMode\":") + (ready ? "true" : "false") +
            ",\"connected\":" + (remoteExtensionConnected_ ? "true" : "false") +
            ",\"polling\":" + (polling ? "true" : "false") +
            ",\"ready\":" + (IsRemoteExtensionReady() ? "true" : "false") +
            ",\"moveInFlight\":" + (remoteMoveInFlight_ ? "true" : "false") +
            ",\"eval\":" + (remoteEvalEnabled_ ? "true" : "false") +
            ",\"build\":\"" + JsonEscape(kRemotePlayBuild) + "\"}";
        return HttpJson(json);
    }

    if (path == "/setEval")
    {
        const bool eval = JsonBoolValue(body, "eval", false);
        remoteEvalEnabled_ = eval;
        if (remoteEvalCheck_)
            UiSetChecked(remoteEvalCheck_, eval);

        engineStatusText_ = eval ? L"Remote Play client eval enabled." : L"Remote Play client eval disabled.";
        if (eval)
        {
            if (ShouldReuseRemoteEngineMoveSearchForEval())
                MaybeStartEngineMove();
        }
        UpdateGameStatus();
        RequestRepaint();
        return HttpJson("{\"ok\":true}");
    }

    if (path == "/pgnSync")
    {
        const std::string movesText = JsonStringValue(body, "movesText");
        const std::string reason = JsonStringValue(body, "reason");
        if (appMode_ != AppMode::RemotePlay)
            return HttpJson("{\"ok\":false,\"error\":\"not in Remote Play mode\"}", 409, "Conflict");

        if (movesText.empty())
            return HttpJson("{\"ok\":true,\"synced\":false,\"ignored\":true,\"reason\":\"empty move list\"}");

        const std::vector<std::string> syncTokens = TokenizePgnMoves(movesText);
        const int remotePlyCount = static_cast<int>(syncTokens.size());
        const int nativePlyCount = static_cast<int>(history_.size());

        // Normal live play should not replay same-length/shorter website
        // move lists over the native board. That was creating warning spam
        // and could fight the strict one-move transaction model.
        if (remotePlyCount <= nativePlyCount)
        {
            return HttpJson("{\"ok\":true,\"synced\":false,\"ignored\":true,\"reason\":\"stale or unchanged move list\",\"remotePly\":" +
                std::to_string(remotePlyCount) + ",\"nativePly\":" + std::to_string(nativePlyCount) + "}");
        }

        int loaded = 0;
        std::wstring errorText;
        if (!LoadRemoteMoveListText(movesText, std::string(), loaded, errorText))
        {
            std::string detail = WideToUtf8(errorText);
            AddDebugLogLine("!! Remote Play ignored website move-list sync: " + detail);
            return HttpJson("{\"ok\":true,\"synced\":false,\"rejected\":true,\"detail\":\"" +
                JsonEscape(detail) + "\",\"remotePly\":" + std::to_string(remotePlyCount) +
                ",\"nativePly\":" + std::to_string(nativePlyCount) + "}");
        }

        engineStatusText_ = L"Remote Play synced from website move list";
        if (!reason.empty())
        {
            engineStatusText_ += L" (";
            engineStatusText_ += Utf8ToWide(reason);
            engineStatusText_ += L")";
        }
        engineStatusText_ += L": ";
        engineStatusText_ += std::to_wstring(loaded);
        engineStatusText_ += L" ply.";

        UpdateGameStatus();
        RequestRepaint();
        return HttpJson("{\"ok\":true,\"synced\":true,\"source\":\"moves\",\"remotePly\":" +
            std::to_string(remotePlyCount) + ",\"nativePly\":" + std::to_string(nativePlyCount) + "}");
    }

    if (path == "/desyncRepair")
    {
        const std::string fen = JsonStringValue(body, "fen");
        const std::string reason = JsonStringValue(body, "reason");
        const std::string movesText = JsonStringValue(body, "movesText");
        if (appMode_ != AppMode::RemotePlay)
            return HttpJson("{\"ok\":false,\"error\":\"not in Remote Play mode\"}", 409, "Conflict");

        if (!movesText.empty())
        {
            int loaded = 0;
            std::wstring errorText;
            if (LoadRemoteMoveListText(movesText, fen, loaded, errorText))
            {
                engineStatusText_ = L"Remote Play repaired from website move list: ";
                engineStatusText_ += std::to_wstring(loaded);
                engineStatusText_ += L" ply.";
                if (!reason.empty())
                {
                    engineStatusText_ += L" Reason: ";
                    engineStatusText_ += Utf8ToWide(reason);
                }
                UpdateGameStatus();
                RequestRepaint();
                return HttpJson("{\"ok\":true,\"repaired\":true,\"historyReset\":false,\"source\":\"moves\"}");
            }

            engineStatusText_ = L"Remote Play website move-list repair failed: ";
            engineStatusText_ += errorText;
        }

        // No FEN reset fallback here. If the website move list is unavailable
        // or invalid, report the problem instead of deleting/rebasing history.
        UpdateGameStatus();
        RequestRepaint();
        return HttpJson("{\"ok\":false,\"error\":\"move-list repair unavailable; FEN history reset disabled\"}", 409, "Conflict");
    }

    if (path == "/position")
    {
        const std::string fen = JsonStringValue(body, "fen");
        const std::string reason = JsonStringValue(body, "reason");
        if (appMode_ != AppMode::RemotePlay)
            return HttpJson("{\"ok\":false,\"error\":\"not in Remote Play mode\"}", 409, "Conflict");

        if (reason == "afterClientMoveApplied")
            return HttpJson("{\"ok\":false,\"error\":\"legacy afterClientMoveApplied position sync disabled; use /moveApplied\"}", 409, "Conflict");

        // Do not allow arbitrary FEN sync to rewrite an active Remote Play
        // game. That corrupts history/navigation when the website briefly
        // hides pieces during animations/captures. Active positions must
        // arrive as one legal /opponentMove or one verified /moveApplied.
        if (!history_.empty() || remoteMoveInFlight_)
        {
            engineStatusText_ = L"Remote Play ignored arbitrary active-game position sync to protect move history.";
            UpdateGameStatus();
            RequestRepaint();
            return HttpJson("{\"ok\":true,\"synced\":false,\"ignored\":true,\"reason\":\"active game requires move endpoints\"}");
        }

        if (fen.empty() || !SetCurrentBoardFromFen(fen, false))
            return HttpJson("{\"ok\":false,\"error\":\"invalid fen\"}", 400, "Bad Request");

        engineStatusText_ = L"Remote Play initial/idle position synced.";
        RefreshAnalysis();
        ScheduleMaybeStartEngineMove();
        UpdateGameStatus();
        RequestRepaint();
        return HttpJson("{\"ok\":true,\"synced\":true}");
    }

    if (path == "/init")
    {
        std::string color = JsonStringValue(body, "playerColor", "");
        if (color.empty())
            color = JsonStringValue(body, "evalPerspective", "");
        if (color.empty())
            color = JsonStringValue(body, "orientation", "white");
        const bool eval = JsonBoolValue(body, "eval", false);
        remoteEvalEnabled_ = eval;
        if (remoteEvalCheck_)
            UiSetChecked(remoteEvalCheck_, eval);

        // Leave whatever mode is active properly before taking over.
        OnAppModeChanged(AppMode::RemotePlay);
        playerColor_ = color == "black" ? PieceColor::Black : PieceColor::White;
        engineColor_ = Opponent(playerColor_);
        boardSide_ = playerColor_;
        UiSetChecked(playWhiteRadio_, playerColor_ == PieceColor::White);
        UiSetChecked(playBlackRadio_, playerColor_ == PieceColor::Black);

        const std::string startFen = JsonStringValue(body, "fen");
        const std::string baselineFen = JsonStringValue(body, "baselineFen");
        const std::string movesText = JsonStringValue(body, "movesText");
        ClearRemoteTerminalStateForNewPosition("remote init/reconnect");
        bool loadedRemoteMoves = false;
        bool loadedRemoteFen = false;
        bool usedCurrentPositionBaseline = false;
        std::wstring initReplayError;

        if (!movesText.empty())
        {
            int loaded = 0;
            std::wstring errorText;
            if (LoadRemoteMoveListText(movesText, startFen, loaded, errorText))
            {
                loadedRemoteMoves = true;
            }
            else
            {
                initReplayError = errorText;
            }
        }

        if (!loadedRemoteMoves)
        {
            const std::string fenToLoad = !baselineFen.empty() ? baselineFen : startFen;
            if (!fenToLoad.empty())
                loadedRemoteFen = SetCurrentBoardFromFen(fenToLoad, true);

            if (loadedRemoteFen)
                usedCurrentPositionBaseline = !movesText.empty() || !IsStandardStartingBoardPosition();
            else
                ResetBoard();

            EnsureWhiteToMoveForStandardRemoteStart();
        }

        {
            std::lock_guard<std::mutex> lock(remoteOutMutex_);
            remoteOutboundMoves_.clear();
        }
        remoteExtensionConnected_ = true;
        remoteLastPollTick_ = 0;
        ResetRemotePlayTransportState("init/reconnect");
        ApplyRemoteClockSyncFromJson(body, true);

        if (loadedRemoteMoves)
        {
            const int ply = static_cast<int>(history_.size());
            engineStatusText_ = L"Remote Play connected from website move list: ";
            engineStatusText_ += std::to_wstring(ply);
            engineStatusText_ += L" ply.";
        }
        else if (usedCurrentPositionBaseline)
        {
            engineStatusText_ = L"Remote Play connected from current board baseline; recording future moves only.";
            if (!initReplayError.empty())
            {
                engineStatusText_ += L" Replay issue: ";
                engineStatusText_ += initReplayError;
            }
        }
        else
        {
            engineStatusText_ = loadedRemoteFen
                ? L"Remote Play connected with current Chess.com position."
                : L"Remote Play connected with default starting position.";
        }

        UpdateControlEnabledState();
        UpdateGameStatus();
        RequestRepaint();
        RefreshAnalysis();
        ScheduleMaybeStartEngineMove();

        return HttpJson("{\"ok\":true,\"mode\":\"remote\",\"port\":3000,\"source\":\"" +
            std::string(loadedRemoteMoves ? "moves" : (usedCurrentPositionBaseline ? "baseline" : (loadedRemoteFen ? "fen" : "default"))) +
            "\",\"historyImported\":" + std::string(loadedRemoteMoves ? "true" : "false") +
            ",\"initNever409\":true" +
            ",\"build\":\"" + JsonEscape(kRemotePlayBuild) + "\"" +
            ",\"warning\":\"" + JsonEscape(WideToUtf8(initReplayError)) + "\"}");
    }

    if (path == "/opponentMove")
    {
        const std::string moveText = JsonStringValue(body, "move");
        const std::string browserAfterFen = JsonStringValue(body, "afterFen");
        Move move;
        bool trustedWebsiteCastle = false;
        bool trustedWebsiteMove = false;
        if (appMode_ != AppMode::RemotePlay)
            return HttpJson("{\"ok\":false,\"error\":\"not in Remote Play mode\"}", 409, "Conflict");

        if (moveText.empty() || !FindLegalMoveFromUci(moveText, move))
        {
            trustedWebsiteCastle = !moveText.empty() && TryTrustedWebsiteCastleMoveFromUci(moveText, browserAfterFen, move);
            trustedWebsiteMove = trustedWebsiteCastle || (!moveText.empty() && TryTrustedWebsiteMoveFromUci(moveText, browserAfterFen, move));
            if (!trustedWebsiteMove)
            {
                // Never recover an active game by blindly setting afterFen here.
                // A transient website board can be missing pieces for seconds,
                // especially during captures. If accepted, that FEN rewrite
                // desyncs native history and makes move navigation jump.
                engineStatusText_ = L"Remote opponent move rejected: illegal/unknown move; FEN fallback disabled to protect history.";
                UpdateGameStatus();
                RequestRepaint();
                return HttpJson("{\"ok\":false,\"error\":\"illegal or unknown move; fallback fen sync disabled\"}", 400, "Bad Request");
            }
        }

        const bool wasCapture = move.enPassant || board_[move.to.row][move.to.col].type != PieceType::None;
        MakeMove(move);
        ApplyRemoteClockSyncFromJson(body, false);
        remoteLastClickFailureBlocked_ = false;
        remoteLastClickFailureMove_.clear();
        remoteLastClickFailureReason_.clear();
        PlayMoveSound(wasCapture);
        MarkRemoteLocalMoveAppliedLocally(BuildFen());
        RefreshAnalysis();
        engineStatusText_ = trustedWebsiteMove
            ? L"Remote opponent move accepted from website board: "
            : L"Remote opponent move received: ";
        engineStatusText_ += Utf8ToWide(moveText);
        const bool premoveApplied = TryApplyPendingPremove();
        if (!premoveApplied)
            MaybeStartEngineMove();
        UpdateGameStatus();
        RequestRepaint();
        return HttpJson(std::string("{\"ok\":true") +
            (trustedWebsiteCastle ? ",\"trustedWebsiteCastle\":true" : "") +
            (trustedWebsiteMove ? ",\"trustedWebsiteMove\":true" : "") +
            "}");

    }

    if (path == "/poll")
    {
        remoteLastPollTick_ = GetTickCount();
        MaybeStartEngineMove();

        const std::string move = RemoteMoveForPoll();
        if (move.empty())
            return HttpJson("{\"ok\":true,\"move\":null,\"moveId\":0,\"moveInFlight\":" +
                std::string(remoteMoveInFlight_ ? "true" : "false") + RemotePollDiagnosticJson() + "}");

        std::string promotionJson;
        if (move.size() >= 5)
        {
            const char promo = static_cast<char>(std::tolower(static_cast<unsigned char>(move[4])));
            if (promo == 'q' || promo == 'n' || promo == 'r' || promo == 'b')
            {
                promotionJson = std::string(",\"promotion\":\"") + promo + "\"";
                promotionJson += ",\"promotionSquare\":\"" + JsonEscape(move.substr(2, 2)) + "\"";
            }
        }

        return HttpJson("{\"ok\":true,\"move\":\"" + JsonEscape(move) +
            "\",\"moveId\":" + std::to_string(RemoteMoveIdForPoll()) +
            promotionJson +
            ",\"moveInFlight\":true" + RemotePollDiagnosticJson() + "}");
    }

    if (path == "/moveApplied")
    {
        const std::string moveText = JsonStringValue(body, "move");
        const unsigned long long moveId = JsonUnsignedLongLongValue(body, "moveId", 0);
        const std::string fen = JsonStringValue(body, "fen");
        if (appMode_ != AppMode::RemotePlay)
            return HttpJson("{\"ok\":false,\"error\":\"not in Remote Play mode\"}", 409, "Conflict");

        if (!RemoteMoveAckMatches(moveText, moveId))
        {
            return HttpJson("{\"ok\":false,\"error\":\"stale or mismatched move ack\",\"ignored\":true}", 409, "Conflict");
        }

        bool appliedAsMove = false;
        Move move;
        if (!moveText.empty() && FindLegalMoveFromUci(moveText, move))
        {
            const bool wasCapture = move.enPassant || board_[move.to.row][move.to.col].type != PieceType::None;

            // This is the only place Remote Play applies a local/client move.
            // The browser already confirmed it, so currentTurn_ flips once.
            MakeMove(move);
            ApplyRemoteClockSyncFromJson(body, false);
            remoteLastClickFailureBlocked_ = false;
            remoteLastClickFailureMove_.clear();
            remoteLastClickFailureReason_.clear();
            PlayMoveSound(wasCapture);
            appliedAsMove = true;
        }

        if (!appliedAsMove)
        {
            // A /moveApplied ACK is allowed to confirm exactly one pending
            // native move, not repair the game by setting FEN. If the move is
            // not legal in the native client's current state, applying the
            // ACK FEN would desync board history/navigation.
            engineStatusText_ = L"Remote Play rejected moveApplied ACK because the move is not legal in native state.";
            UpdateGameStatus();
            RequestRepaint();
            return HttpJson("{\"ok\":false,\"error\":\"moveApplied move is illegal in native state; fen overwrite disabled\"}", 409, "Conflict");
        }
        else if (!fen.empty() && BuildFen() != fen)
        {
            // Important: do NOT SetCurrentBoardFromFen here. The ACK may have
            // raced with an opponent reply. Keep native history correct by
            // recording exactly one move; the extension must send any opponent
            // reply separately through /opponentMove.
            engineStatusText_ = L"Remote Play confirmed move; ignored mismatched ACK FEN to preserve one-ply history.";
        }

        CompleteRemoteMoveAck(moveText, moveId);

        RefreshAnalysis();
        engineStatusText_ = L"Remote Play extension confirmed browser move.";
        MaybeStartEngineMove();
        UpdateGameStatus();
        RequestRepaint();
        return HttpJson("{\"ok\":true,\"acked\":true}");
    }

    if (path == "/resetRemote")
    {
        const std::string reason = JsonStringValue(body, "reason");
        ResetRemotePlayTransportState(reason, true);
        UpdateGameStatus();
        RequestRepaint();
        return HttpJson("{\"ok\":true,\"reset\":true,\"reason\":\"" + JsonEscape(reason) + "\"}");
    }

    if (path == "/moveFailed")
    {
        const std::string moveText = JsonStringValue(body, "move");
        const unsigned long long moveId = JsonUnsignedLongLongValue(body, "moveId", 0);
        const std::string reason = JsonStringValue(body, "reason");
        const std::string fen = JsonStringValue(body, "fen");

        if (TryApplyRemoteMoveFailedAsApplied(moveText, moveId, fen, body))
        {
            UpdateGameStatus();
            RequestRepaint();
            return HttpJson("{\"ok\":true,\"acked\":true,\"recoveredAppliedFromMoveFailed\":true,\"move\":\"" +
                JsonEscape(moveText) + "\"}");
        }

        FailRemoteMoveAck(moveText, moveId, reason, fen);
        remoteLastClickFailureBlocked_ = true;
        remoteLastClickFailureMove_ = moveText;
        remoteLastClickFailureReason_ = reason;
        UpdateGameStatus();
        RequestRepaint();
        return HttpJson("{\"ok\":true,\"cleared\":true,\"blockedUntilOpponentMoveOrRestart\":true,\"move\":\"" +
            JsonEscape(moveText) + "\",\"reason\":\"" + JsonEscape(reason) + "\"}");
    }

    return HttpJson("{\"ok\":false,\"error\":\"unknown endpoint\"}", 404, "Not Found");
}

void ChessApp::HandleRemoteClient(SOCKET client)
{
    std::string request;
    char buffer[4096];
    int received = 0;
    // Requests are small JSON documents; refuse to buffer anything absurd.
    constexpr size_t kMaxRemoteRequestBytes = 8u * 1024u * 1024u;
    while ((received = recv(client, buffer, sizeof(buffer), 0)) > 0)
    {
        request.append(buffer, buffer + received);
        if (request.size() > kMaxRemoteRequestBytes)
        {
            const std::string tooLarge = HttpJson("{\"ok\":false,\"error\":\"request too large\"}", 413, "Payload Too Large");
            send(client, tooLarge.c_str(), static_cast<int>(tooLarge.size()), 0);
            closesocket(client);
            return;
        }
        size_t headerEnd = request.find("\r\n\r\n");
        if (headerEnd != std::string::npos)
        {
            size_t contentLength = 0;
            std::string headers = request.substr(0, headerEnd);
            std::string lower = headers;
            std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            size_t cl = lower.find("content-length:");
            if (cl != std::string::npos)
            {
                cl += 15;
                while (cl < lower.size() && std::isspace(static_cast<unsigned char>(lower[cl])))
                    ++cl;
                contentLength = static_cast<size_t>(std::strtoul(lower.c_str() + cl, nullptr, 10));
            }
            if (request.size() >= headerEnd + 4 + contentLength)
                break;
        }
    }

    if (request.empty())
    {
        closesocket(client);
        return;
    }

    std::istringstream firstLine(request);
    std::string method;
    std::string path;
    firstLine >> method >> path;
    const size_t query = path.find('?');
    if (query != std::string::npos)
        path = path.substr(0, query);

    std::string body;
    const size_t headerEnd = request.find("\r\n\r\n");
    if (headerEnd != std::string::npos)
        body = request.substr(headerEnd + 4);

    std::string response;
    HWND targetHwnd = hwnd_;
    if (targetHwnd && !closing_.load())
    {
        RemoteHttpRequest remoteRequest{};
        remoteRequest.method = method;
        remoteRequest.path = path;
        remoteRequest.body = body;

        // This must be synchronous.  The request object is stack-owned by this
        // client thread.  Posting it lets the stack object expire if the UI thread
        // is busy during engine switching/restarts, and then WM_REMOTE_HTTP can
        // crash when assigning request->response.
        SendMessageW(targetHwnd, WM_REMOTE_HTTP, 0, reinterpret_cast<LPARAM>(&remoteRequest));
        response = remoteRequest.response.empty()
            ? HttpJson("{\"ok\":false,\"error\":\"empty response\"}", 500, "Internal Server Error")
            : remoteRequest.response;
    }
    else
    {
        response = HttpJson("{\"ok\":false,\"error\":\"server unavailable\"}", 503, "Unavailable");
    }

    send(client, response.c_str(), static_cast<int>(response.size()), 0);
    closesocket(client);
}

void ChessApp::StartRemoteServer()
{
    if (remoteServerRunning_.load())
        return;

    // A previous server thread that exited by itself (e.g. port 3000 was busy)
    // is still joinable; assigning over a joinable std::thread terminates.
    if (remoteServerThread_.joinable())
        remoteServerThread_.join();

    remoteServerRunning_ = true;
    remoteServerThread_ = std::thread([this]() {
        WSADATA data{};
        if (WSAStartup(MAKEWORD(2, 2), &data) != 0)
        {
            remoteServerRunning_ = false;
            return;
        }

        SOCKET listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        remoteListenSocket_ = listenSocket;
        if (listenSocket == INVALID_SOCKET)
        {
            WSACleanup();
            remoteServerRunning_ = false;
            return;
        }

        BOOL opt = TRUE;
        setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        addr.sin_port = htons(3000);

        if (bind(listenSocket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR ||
            listen(listenSocket, SOMAXCONN) == SOCKET_ERROR)
        {
            if (remoteListenSocket_.exchange(INVALID_SOCKET) != INVALID_SOCKET)
                closesocket(listenSocket);
            WSACleanup();
            remoteServerRunning_ = false;
            return;
        }

        AddDebugLogLine("!! Remote Play server listening on http://localhost:3000");

        while (remoteServerRunning_.load())
        {
            SOCKET client = accept(listenSocket, nullptr, nullptr);
            if (client == INVALID_SOCKET)
                break;
            std::thread(&ChessApp::HandleRemoteClient, this, client).detach();
        }

        if (remoteListenSocket_.exchange(INVALID_SOCKET) != INVALID_SOCKET)
            closesocket(listenSocket);
        WSACleanup();
        remoteServerRunning_ = false;
        });
}

void ChessApp::StopRemoteServer()
{
    remoteServerRunning_ = false;
    const SOCKET listenSocket = remoteListenSocket_.exchange(INVALID_SOCKET);
    if (listenSocket != INVALID_SOCKET)
        closesocket(listenSocket);
    if (remoteServerThread_.joinable())
        remoteServerThread_.join();
}

bool ChessApp::ApplyRemoteEngineMoveSearchToCurrentAnalysis(const EngineReply* reply)
{
    // The playing engine has just searched the position on the board, so its
    // result serves as the analysis of that position.
    if (!reply || appMode_ != AppMode::RemotePlay || !RemoteShouldEvaluate())
        return false;

    StockfishAnalysisResult result;
    for (const StockfishSearchLine& line : reply->lines)
    {
        if (line.pv.empty())
            continue;
        StockfishAnalysisLine converted;
        converted.multipv = line.multipv;
        converted.reachedDepth = line.reachedDepth;
        converted.whiteScoreCp = line.whiteScoreCp;
        converted.hasMate = line.hasMate;
        converted.whiteMate = line.whiteMate;
        converted.pv = line.pv;
        result.lines.push_back(converted);
    }
    if (!reply->hasScore && result.lines.empty())
        return false;

    // Some engines only score their lines, not the search as a whole.
    result.ok = true;
    result.whiteScoreCp = reply->hasScore ? reply->whiteScoreCp : result.lines.front().whiteScoreCp;
    result.hasMate = reply->hasScore ? reply->hasMate : result.lines.front().hasMate;
    result.whiteMate = reply->hasScore ? reply->whiteMate : result.lines.front().whiteMate;
    result.reachedDepth = reply->reachedDepth > 0 || result.lines.empty() ? reply->reachedDepth : result.lines.front().reachedDepth;
    result.bestMove = result.lines.empty() ? reply->uciMove : FirstMoveFromPv(result.lines.front().pv);

    PositionAnalysis& analysis = positionAnalyses_[reply->searchedPosition];
    analysis.lines = std::max(analysis.lines, static_cast<int>(result.lines.size()));
    analysis.Store(result, AnalysisBaseDepth());
    RefreshAnalysis();
    return true;
}
