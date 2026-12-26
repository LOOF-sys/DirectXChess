// Player names for the board, saved games and exports.
//
// In order of preference: the names that belong to the game on the board (from
// a loaded PGN, or kept when a finished game is analyzed), names typed on the
// Game page, and finally what the current mode suggests.

#include "app/ChessApp.h"

namespace
{
    // Earlier versions stored automatic engine names ("Stockfish 18-depth18")
    // as if they had been typed in, which then hid the names of every game.
    bool IsAutomaticEngineName(const std::string& name)
    {
        const size_t at = name.rfind("-depth");
        return at != std::string::npos && at + 6 < name.size() &&
            std::all_of(name.begin() + static_cast<std::ptrdiff_t>(at) + 6, name.end(),
                [](unsigned char ch) { return std::isdigit(ch) != 0; });
    }
}

std::string ChessApp::NormalizeConfiguredPlayerName(std::string value)
{
    value = TrimAscii(value);
    value.erase(std::remove_if(value.begin(), value.end(), [](unsigned char ch) {
        return ch < 0x20 || ch == 0x7F;
        }), value.end());
    return TrimAscii(value);
}

std::string ChessApp::EnginePlayerNameForSlot(int slot) const
{
    const EngineCandidate* candidate = SelectedEngineCandidateForSlot(slot);
    if (!candidate || candidate->displayName.empty())
        return {};

    std::string name = NormalizeConfiguredPlayerName(WideToUtf8(candidate->displayName));
    if (name.empty())
        return {};

    const int depth = ReadDepthEditForEngine(slot == 2 ? secondaryDepthEdit_ : depthEdit_);
    return name + "-depth" + std::to_string(depth);
}

std::string ChessApp::DynamicPgnPlayerName(PieceColor side) const
{
    std::string name;
    switch (appMode_)
    {
    case AppMode::EngineVsEngine:
        name = EnginePlayerNameForSlot(EngineSlotForSide(side));
        break;
    case AppMode::PlayStockfish:
        name = side == playerColor_ ? std::string("Human") : EnginePlayerNameForSlot(1);
        break;
    case AppMode::RemotePlay:
        if (side != playerColor_)
            name = "Remote Opponent";
        else
            name = IsRemotePlayAsEngineEnabled() ? EnginePlayerNameForSlot(1) : std::string("Human");
        break;
    default:
        break;
    }
    if (name.empty())
        name = side == PieceColor::White ? "White" : "Black";
    return name;
}

std::string ChessApp::PgnHeaderName(PieceColor side) const
{
    const bool white = side == PieceColor::White;
    if (const std::string& name = white ? pgnWhiteName_ : pgnBlackName_; !name.empty())
        return name;
    if (const std::string& name = white ? configuredWhiteName_ : configuredBlackName_; !name.empty())
        return name;
    return DynamicPgnPlayerName(side);
}

void ChessApp::KeepPlayerNamesWithGame()
{
    // The names of a game that was just played would otherwise be lost as soon
    // as another mode suggests different ones.
    if (history_.empty() || !(appMode_ == AppMode::PlayStockfish || appMode_ == AppMode::EngineVsEngine || appMode_ == AppMode::RemotePlay))
        return;
    const std::string white = PgnHeaderName(PieceColor::White);
    const std::string black = PgnHeaderName(PieceColor::Black);
    pgnWhiteName_ = white;
    pgnBlackName_ = black;
}

void ChessApp::LoadPgnPlayerNamesFromTags(const std::string& text)
{
    pgnWhiteName_ = NormalizeConfiguredPlayerName(PgnTagValue(text, "White"));
    pgnBlackName_ = NormalizeConfiguredPlayerName(PgnTagValue(text, "Black"));
    for (std::string* name : { &pgnWhiteName_, &pgnBlackName_ })
    {
        if (*name == "?")
            name->clear();
    }
    UpdatePlayerNameFields();
}

// ---------------------------------------------------------------------------
// The two fields on the Game page
// ---------------------------------------------------------------------------

void ChessApp::UpdatePlayerNameFields()
{
    // An empty field means "automatic" and shows the resulting name in gray, so
    // an automatic name can never be mistaken for one that was typed in.
    const auto update = [this](QWidget* field, PieceColor side, const std::string& gameName, const std::string& typedName) {
        auto* edit = qobject_cast<QLineEdit*>(field);
        if (!edit)
            return;
        const QString text = QString::fromStdString(gameName.empty() ? typedName : gameName);
        if (edit->text() != text && !edit->hasFocus())
            edit->setText(text);
        edit->setPlaceholderText(QString::fromStdString(DynamicPgnPlayerName(side)));
    };
    update(boardConfigWhiteNameEdit_, PieceColor::White, pgnWhiteName_, configuredWhiteName_);
    update(boardConfigBlackNameEdit_, PieceColor::Black, pgnBlackName_, configuredBlackName_);
}

void ChessApp::CommitPlayerNameFields()
{
    const auto commit = [](QWidget* field, std::string& gameName, std::string& typedName) {
        const auto* edit = qobject_cast<QLineEdit*>(field);
        if (!edit)
            return false;
        const std::string text = NormalizeConfiguredPlayerName(edit->text().toStdString());
        // Correcting a name of a loaded game concerns that game only.
        std::string& target = gameName.empty() ? typedName : gameName;
        if (target == text)
            return false;
        target = text;
        return &target == &typedName;
    };
    const bool white = commit(boardConfigWhiteNameEdit_, pgnWhiteName_, configuredWhiteName_);
    const bool black = commit(boardConfigBlackNameEdit_, pgnBlackName_, configuredBlackName_);
    if (white || black)
        SaveConfiguredPlayerNamesFile();
    RequestRepaint();
}

std::wstring ChessApp::ConfiguredPlayerNamesFilePath() const
{
    wchar_t modulePath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, modulePath, MAX_PATH);
    return DirectoryOf(modulePath) + L"\\player_names.txt";
}

void ChessApp::SaveConfiguredPlayerNamesFile() const
{
    std::ostringstream out;
    out << "# DirectXChess player names typed on the Game page; blank values are automatic\n";
    out << "white=" << configuredWhiteName_ << '\n';
    out << "black=" << configuredBlackName_ << '\n';
    WriteUtf8TextFile(ConfiguredPlayerNamesFilePath(), out.str());
}

void ChessApp::LoadConfiguredPlayerNamesFile()
{
    configuredWhiteName_.clear();
    configuredBlackName_.clear();
    std::istringstream input(ReadUtf8TextFile(ConfiguredPlayerNamesFilePath()));
    std::string line;
    while (std::getline(input, line))
    {
        line = TrimAscii(line);
        const size_t equals = line.find('=');
        if (line.empty() || line[0] == '#' || equals == std::string::npos)
            continue;
        const std::string key = LowerAsciiText(TrimAscii(line.substr(0, equals)));
        const std::string value = NormalizeConfiguredPlayerName(line.substr(equals + 1));
        if (IsAutomaticEngineName(value))
            continue;
        if (key == "white")
            configuredWhiteName_ = value;
        else if (key == "black")
            configuredBlackName_ = value;
    }
}
