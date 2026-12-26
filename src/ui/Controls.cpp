// Setup panel controls (Qt): creation, wiring, enable/visibility state and
// small helpers for reading numeric fields.

#include "app/ChessApp.h"

#include <QtWidgets/QTabWidget>

namespace
{
    QScrollArea* MakePage(QWidget*& content, QVBoxLayout*& layout)
    {
        auto* scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        content = new QWidget;
        layout = new QVBoxLayout(content);
        layout->setContentsMargins(10, 4, 10, 10);
        layout->setSpacing(10);
        scroll->setWidget(content);
        return scroll;
    }

    QGroupBox* MakeGroup(const QString& title, QVBoxLayout* pageLayout)
    {
        auto* group = new QGroupBox(title);
        pageLayout->addWidget(group);
        return group;
    }

    QFormLayout* MakeForm(QWidget* parent)
    {
        auto* form = new QFormLayout(parent);
        form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        form->setHorizontalSpacing(12);
        form->setVerticalSpacing(8);
        return form;
    }

    QSpinBox* MakeSpin(int minimum, int maximum, int value, const QString& suffix = QString(),
        const QString& specialValue = QString())
    {
        auto* spin = new QSpinBox;
        spin->setRange(minimum, maximum);
        spin->setValue(value);
        spin->setSuffix(suffix);
        if (!specialValue.isEmpty())
            spin->setSpecialValueText(specialValue);
        spin->setKeyboardTracking(false);
        spin->setAccelerated(true);
        spin->setMinimumWidth(84);
        return spin;
    }

    QLabel* MakeHint(const QString& text)
    {
        auto* label = new QLabel(text);
        label->setProperty("muted", true);
        label->setWordWrap(true);
        return label;
    }

    QWidget* Row(std::initializer_list<QWidget*> widgets, bool stretch = true)
    {
        auto* row = new QWidget;
        auto* layout = new QHBoxLayout(row);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(8);
        for (QWidget* widget : widgets)
            layout->addWidget(widget);
        if (stretch)
            layout->addStretch(1);
        return row;
    }
}

QWidget* ChessApp::WireControl(QWidget* control, int id)
{
    if (!control || id == 0)
        return control;

    if (auto* button = qobject_cast<QAbstractButton*>(control))
    {
        QObject::connect(button, &QAbstractButton::clicked, button, [this, id]() {
            OnControlCommand(id, UiEvent::Clicked);
        });
    }
    else if (auto* spin = qobject_cast<QSpinBox*>(control))
    {
        // Keyboard tracking is off, so this fires once per committed value
        // (Enter, focus change, arrow click) rather than per keystroke.
        spin->setKeyboardTracking(false);
        QObject::connect(spin, QOverload<int>::of(&QSpinBox::valueChanged), spin, [this, id](int) {
            OnControlCommand(id, UiEvent::Changed);
            OnControlCommand(id, UiEvent::Committed);
        });
    }
    else if (auto* edit = qobject_cast<QLineEdit*>(control))
    {
        QObject::connect(edit, &QLineEdit::textEdited, edit, [this, id](const QString&) {
            OnControlCommand(id, UiEvent::Changed);
        });
        QObject::connect(edit, &QLineEdit::editingFinished, edit, [this, id]() {
            OnControlCommand(id, UiEvent::Committed);
        });
    }
    else if (auto* combo = qobject_cast<QComboBox*>(control))
    {
        QObject::connect(combo, QOverload<int>::of(&QComboBox::activated), combo, [this, id](int) {
            OnControlCommand(id, UiEvent::Selected);
        });
    }
    return control;
}

void ChessApp::BuildModePicker(QWidget* host)
{
    // The only place where the mode is chosen (Ctrl+1 to Ctrl+7 do the same).
    // It sits above the pages, so it is there whichever page is open.
    auto* outer = new QVBoxLayout(host);
    outer->setContentsMargins(10, 4, 10, 0);
    auto* box = new QGroupBox(QStringLiteral("Mode"), host);
    outer->addWidget(box);
    auto* grid = new QGridLayout(box);
    grid->setHorizontalSpacing(16);
    grid->setVerticalSpacing(8);

    struct Entry { AppMode mode; const char* text; const char* tip; };
    const Entry entries[] = {
        { AppMode::PlayStockfish, "Play vs engine", "Play against the primary engine (Ctrl+1)" },
        { AppMode::AnalyzePosition, "Analysis", "Engine lines and evaluation for any position, game review (Ctrl+2)" },
        { AppMode::EngineVsEngine, "Engine vs engine", "The primary and the secondary engine play each other (Ctrl+3)" },
        { AppMode::Puzzles, "Puzzles", "Solve freshly generated puzzles at a rating you choose (Ctrl+4)" },
        { AppMode::CustomPlay, "Free play", "Move any piece anywhere; useful for setting up ideas (Ctrl+5)" },
        { AppMode::NoOperation, "Board editor", "Place and remove pieces freely (Ctrl+6)" },
        { AppMode::RemotePlay, "Remote play", "Mirror a game from the browser extension on localhost:3000 (Ctrl+7)" },
    };
    int index = 0;
    for (const Entry& entry : entries)
    {
        auto* button = new QRadioButton(QString::fromLatin1(entry.text), box);
        button->setToolTip(QString::fromLatin1(entry.tip));
        const AppMode mode = entry.mode;
        QObject::connect(button, &QRadioButton::clicked, button, [this, mode]() { SelectModeFromUi(mode); });
        modeButtons_[mode] = button;
        grid->addWidget(button, index / 2, index % 2);
        ++index;
    }
}

QWidget* ChessApp::BuildGamePage()
{
    QWidget* content = nullptr;
    QVBoxLayout* page = nullptr;
    QScrollArea* scroll = MakePage(content, page);

    // Board and side
    QGroupBox* boardBox = MakeGroup(QStringLiteral("Board"), page);
    auto* boardLayout = new QVBoxLayout(boardBox);
    boardLayout->setSpacing(8);
    {
        auto* sides = new QWidget(boardBox);
        auto* sideLayout = new QHBoxLayout(sides);
        sideLayout->setContentsMargins(0, 0, 0, 0);
        sideLayout->setSpacing(0);
        auto makeSegment = [&](QWidget*& member, const QString& text, int id) {
            auto* button = new QPushButton(text, sides);
            button->setCheckable(true);
            button->setAutoExclusive(true);
            button->setProperty("segment", true);
            member = WireControl(button, id);
            sideLayout->addWidget(button, 1);
        };
        makeSegment(playWhiteRadio_, QStringLiteral("Play White"), ID_PLAY_WHITE_RADIO);
        makeSegment(playBlackRadio_, QStringLiteral("Play Black"), ID_PLAY_BLACK_RADIO);
        boardLayout->addWidget(sides);

        auto* swap = new QPushButton(QStringLiteral("Swap engine sides"));
        swap->setToolTip(QStringLiteral("Engine vs engine: exchange which engine plays White"));
        swapEngineSidesButton_ = WireControl(swap, ID_SWAP_ENGINE_SIDES_BUTTON);

        auto* variants = new QWidget(boardBox);
        auto* variantLayout = new QHBoxLayout(variants);
        variantLayout->setContentsMargins(0, 0, 0, 0);
        variantLayout->setSpacing(12);
        auto* standard = new QRadioButton(QStringLiteral("Standard chess"), variants);
        auto* fog = new QRadioButton(QStringLiteral("Fog of war"), variants);
        fog->setToolTip(QStringLiteral("You only see squares your pieces can reach"));
        boardVariantStandardRadio_ = WireControl(standard, ID_BOARD_VARIANT_STANDARD_RADIO);
        boardVariantFogRadio_ = WireControl(fog, ID_BOARD_VARIANT_FOG_RADIO);
        variantLayout->addWidget(standard);
        variantLayout->addWidget(fog);
        variantLayout->addStretch(1);
        boardLayout->addWidget(variants);
        boardLayout->addWidget(Row({ swap }));

        pieceAnimationsCheck_ = WireControl(new QCheckBox(QStringLiteral("Animate pieces")), ID_PIECE_ANIMATIONS_CHECK);
        smoothEvalCheck_ = WireControl(new QCheckBox(QStringLiteral("Smooth evaluation bar")), ID_SMOOTH_EVAL_CHECK);
        boardLayout->addWidget(Row({ pieceAnimationsCheck_, smoothEvalCheck_ }));
    }

    // Draw rules
    QGroupBox* drawBox = MakeGroup(QStringLiteral("Draw rules"), page);
    {
        auto* layout = new QVBoxLayout(drawBox);
        layout->setSpacing(8);
        auto* repetition = new QCheckBox(QStringLiteral("Threefold repetition"));
        repetition->setToolTip(QStringLiteral("The game is drawn when a position occurs for the third time"));
        auto* fiftyMoves = new QCheckBox(QStringLiteral("50-move rule"));
        fiftyMoves->setToolTip(QStringLiteral("The game is drawn after 50 moves by each side without a capture or a pawn move"));
        auto* material = new QCheckBox(QStringLiteral("Insufficient material"));
        material->setToolTip(QStringLiteral("The game is drawn when neither side has enough pieces left to checkmate"));
        repetitionDrawCheck_ = WireControl(repetition, ID_DRAW_REPETITION_CHECK);
        fiftyMoveDrawCheck_ = WireControl(fiftyMoves, ID_DRAW_FIFTY_MOVES_CHECK);
        materialDrawCheck_ = WireControl(material, ID_DRAW_MATERIAL_CHECK);
        layout->addWidget(repetitionDrawCheck_);
        layout->addWidget(fiftyMoveDrawCheck_);
        layout->addWidget(materialDrawCheck_);
    }

    // Clock
    QGroupBox* clockBox = MakeGroup(QStringLiteral("Clock"), page);
    {
        QFormLayout* form = MakeForm(clockBox);
        clockLabel_ = new QLabel(QStringLiteral("Base time"));
        clockEdit_ = WireControl(MakeSpin(0, 86400, 0, QStringLiteral(" s"), QStringLiteral("No clock")), ID_CLOCK_EDIT);
        static_cast<QSpinBox*>(clockEdit_)->setSingleStep(30);
        timePercentLabel_ = new QLabel(QStringLiteral("Increment"));
        timePercentEdit_ = WireControl(MakeSpin(0, 100, 0, QStringLiteral(" % per move"), QStringLiteral("None")), ID_TIME_PERCENT_EDIT);
        timePercentEdit_->setToolTip(QStringLiteral("Added after every move, as a percentage of the mover's remaining time"));
        form->addRow(clockLabel_, clockEdit_);
        form->addRow(timePercentLabel_, timePercentEdit_);
    }

    // Players
    QGroupBox* playersBox = MakeGroup(QStringLiteral("Player names"), page);
    {
        QFormLayout* form = MakeForm(playersBox);
        boardConfigWhiteNameLabel_ = new QLabel(QStringLiteral("White"));
        boardConfigBlackNameLabel_ = new QLabel(QStringLiteral("Black"));
        auto* white = new QLineEdit;
        auto* black = new QLineEdit;
        white->setMaxLength(64);
        black->setMaxLength(64);
        boardConfigWhiteNameEdit_ = WireControl(white, ID_BOARD_CONFIG_WHITE_NAME_EDIT);
        boardConfigBlackNameEdit_ = WireControl(black, ID_BOARD_CONFIG_BLACK_NAME_EDIT);
        form->addRow(boardConfigWhiteNameLabel_, white);
        form->addRow(boardConfigBlackNameLabel_, black);
    }

    // Typed moves
    QGroupBox* moveBox = MakeGroup(QStringLiteral("Enter a move"), page);
    {
        auto* layout = new QVBoxLayout(moveBox);
        auto* edit = new QLineEdit;
        edit->setPlaceholderText(QStringLiteral("e4, Nf3, e2e4 … or wQ@e4, clear e4 in Free play"));
        boardConfigMoveEdit_ = WireControl(edit, ID_BOARD_CONFIG_MOVE_EDIT);
        auto* apply = new QPushButton(QStringLiteral("Play"));
        apply->setProperty("accent", true);
        boardConfigApplyButton_ = WireControl(apply, ID_BOARD_CONFIG_APPLY_BUTTON);
        QObject::connect(edit, &QLineEdit::returnPressed, edit, [this]() { ApplyBoardConfiguratorMoveText(); });
        auto* row = new QWidget;
        auto* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(8);
        rowLayout->addWidget(edit, 1);
        rowLayout->addWidget(apply);
        layout->addWidget(row);
        boardConfigMoveLabel_ = MakeHint(QStringLiteral("Legal moves work in every mode. Free play also accepts any move, spawning and deleting."));
        layout->addWidget(boardConfigMoveLabel_);
    }

    // Remote play (shown only in Remote play mode)
    auto* remote = new QGroupBox(QStringLiteral("Remote play"));
    page->addWidget(remote);
    remoteGroup_ = remote;
    {
        auto* layout = new QVBoxLayout(remote);
        remoteEvalCheck_ = WireControl(new QCheckBox(QStringLiteral("Analyze the remote game")), ID_REMOTE_EVAL_CHECK);
        remotePlayAsEngineCheck_ = WireControl(new QCheckBox(QStringLiteral("Engine plays my side")), ID_REMOTE_PLAY_AS_ENGINE_CHECK);
        layout->addWidget(remoteEvalCheck_);
        layout->addWidget(remotePlayAsEngineCheck_);
        layout->addWidget(MakeHint(QStringLiteral("The browser extension connects to localhost:3000.")));
    }

    page->addStretch(1);
    return scroll;
}

QWidget* ChessApp::BuildEnginePage()
{
    QWidget* content = nullptr;
    QVBoxLayout* page = nullptr;
    QScrollArea* scroll = MakePage(content, page);

    auto buildEngineGroup = [&](bool secondary) {
        auto* group = new QGroupBox(secondary ? QStringLiteral("Secondary engine") : QStringLiteral("Primary engine"));
        page->addWidget(group);
        QFormLayout* form = MakeForm(group);
        auto* combo = new QComboBox;
        combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        combo->setMinimumContentsLength(12);
        auto* maxStrength = new QCheckBox(QStringLiteral("Full strength"));
        auto* eloLabel = new QLabel(QStringLiteral("Elo"));
        auto* elo = MakeSpin(0, 5000, 3000);
        elo->setSingleStep(50);
        auto* depthLabel = new QLabel(QStringLiteral("Depth"));
        auto* depth = MakeSpin(1, 245, 14);
        form->addRow(QStringLiteral("Engine"), combo);
        form->addRow(QStringLiteral("Strength"), Row({ maxStrength, eloLabel, elo }));
        form->addRow(depthLabel, depth);
        if (!secondary)
        {
            primaryEngineLabel_ = group;
            primaryEngineCombo_ = WireControl(combo, ID_PRIMARY_ENGINE_COMBO);
            maxStrengthCheck_ = WireControl(maxStrength, ID_MAX_STRENGTH_CHECK);
            eloLabel_ = eloLabel;
            eloEdit_ = WireControl(elo, ID_ELO_EDIT);
            depthLabel_ = depthLabel;
            depthEdit_ = WireControl(depth, ID_DEPTH_EDIT);
        }
        else
        {
            secondaryEngineLabel_ = group;
            secondaryEngineCombo_ = WireControl(combo, ID_SECONDARY_ENGINE_COMBO);
            secondaryMaxStrengthCheck_ = WireControl(maxStrength, ID_SECONDARY_MAX_STRENGTH_CHECK);
            secondaryEloLabel_ = eloLabel;
            secondaryEloEdit_ = WireControl(elo, ID_SECONDARY_ELO_EDIT);
            secondaryDepthLabel_ = depthLabel;
            secondaryDepthEdit_ = WireControl(depth, ID_SECONDARY_DEPTH_EDIT);
            secondaryUseForAnalysisCheck_ = WireControl(new QCheckBox(QStringLiteral("Use for analysis")), ID_SECONDARY_USE_ANALYSIS_CHECK);
            secondaryUseForAnalysisCheck_->setToolTip(QStringLiteral("Analyze with the secondary engine instead of the primary one"));
            form->addRow(QString(), secondaryUseForAnalysisCheck_);
        }
    };
    buildEngineGroup(false);
    buildEngineGroup(true);

    QGroupBox* search = MakeGroup(QStringLiteral("Search"), page);
    {
        QFormLayout* form = MakeForm(search);
        engineThreadsLabel_ = new QLabel(QStringLiteral("Threads"));
        engineThreadsEdit_ = WireControl(MakeSpin(1, 512, 4), ID_ENGINE_THREADS_EDIT);
        engineTimeoutLabel_ = new QLabel(QStringLiteral("Move time limit"));
        engineTimeoutEdit_ = WireControl(MakeSpin(0, 3600, 0, QStringLiteral(" s"), QStringLiteral("None")), ID_ENGINE_TIMEOUT_EDIT);
        showLinesCheck_ = new QLabel(QStringLiteral("Lines (MultiPV)"));
        linesCountEdit_ = WireControl(MakeSpin(1, 64, 1), ID_LINES_COUNT_EDIT);
        randomizeLinesCheck_ = WireControl(new QCheckBox(QStringLiteral("Randomize engine moves among the lines")), ID_RANDOMIZE_LINES_CHECK);
        form->addRow(engineThreadsLabel_, engineThreadsEdit_);
        form->addRow(engineTimeoutLabel_, engineTimeoutEdit_);
        form->addRow(showLinesCheck_, linesCountEdit_);
        form->addRow(randomizeLinesCheck_);
    }

    pauseEnginesButton_ = WireControl(new QPushButton(QStringLiteral("Stop engines")), ID_PAUSE_ENGINES_BUTTON);
    page->addWidget(Row({ pauseEnginesButton_ }));
    page->addStretch(1);
    return scroll;
}

QWidget* ChessApp::BuildAnalysisPage()
{
    QWidget* content = nullptr;
    QVBoxLayout* page = nullptr;
    QScrollArea* scroll = MakePage(content, page);

    QGroupBox* review = MakeGroup(QStringLiteral("Game review"), page);
    {
        auto* layout = new QVBoxLayout(review);
        evaluateMovesCheck_ = WireControl(new QCheckBox(QStringLiteral("Analyze")), ID_EVALUATE_MOVES_CHECK);
        evaluateMovesCheck_->setToolTip(QStringLiteral("Classify moves and compute accuracy (Ctrl+R)"));
        fullContinuousAnalysisCheck_ = WireControl(new QCheckBox(QStringLiteral("Game history")), ID_FULL_CONTINUOUS_ANALYSIS_CHECK);
        fullContinuousAnalysisCheck_->setToolTip(QStringLiteral("Analyze every move of the game, not just the one on the board"));
        hintsCheck_ = WireControl(new QCheckBox(QStringLiteral("Hints")), ID_HINTS_CHECK);
        hintsCheck_->setToolTip(QStringLiteral("Show an arrow for the best next move, unless it is the move that was played"));
        fixedDepthAnalysisCheck_ = WireControl(new QCheckBox(QStringLiteral("Fixed depth (one search per position)")), ID_FIXED_DEPTH_ANALYSIS_CHECK);
        fixedDepthAnalysisCheck_->setToolTip(QStringLiteral("Stop at the depth set on the Engines page instead of searching ever deeper"));
        layout->addWidget(evaluateMovesCheck_);
        layout->addWidget(fullContinuousAnalysisCheck_);
        layout->addWidget(hintsCheck_);
        layout->addWidget(fixedDepthAnalysisCheck_);
        layout->addWidget(MakeHint(QStringLiteral("Classifications, accuracy and the graph appear in the Analysis panel.")));
    }

    QGroupBox* human = MakeGroup(QStringLiteral("Human-like engine"), page);
    {
        QFormLayout* form = MakeForm(human);
        humanMoveCheck_ = WireControl(new QCheckBox(QStringLiteral("Human-like move choice")), ID_HUMAN_MOVE_CHECK);
        humanEloLabel_ = new QLabel(QStringLiteral("Elo"));
        auto* elo = MakeSpin(600, 3600, 2400);
        elo->setSingleStep(50);
        humanEloEdit_ = WireControl(elo, ID_HUMAN_ELO_EDIT);
        form->addRow(humanMoveCheck_);
        form->addRow(humanEloLabel_, humanEloEdit_);

        humanTimeCheck_ = WireControl(new QCheckBox(QStringLiteral("Human-like thinking time")), ID_HUMAN_TIME_CHECK);
        auto* timeSettings = new QPushButton(QStringLiteral("Settings…"));
        QObject::connect(timeSettings, &QPushButton::clicked, timeSettings, [this]() { ShowHumanTimeOptionsPopup(); });
        form->addRow(Row({ humanTimeCheck_, timeSettings }));

        instantReplyCheck_ = WireControl(new QCheckBox(QStringLiteral("Instant recaptures")), ID_INSTANT_REPLY_CHECK);
        auto* replySettings = new QPushButton(QStringLiteral("Settings…"));
        QObject::connect(replySettings, &QPushButton::clicked, replySettings, [this]() { ShowInstantReplyOptionsPopup(); });
        form->addRow(Row({ instantReplyCheck_, replySettings }));

        humanDepthOffsetLabel_ = new QLabel(QStringLiteral("Depth offset"));
        humanDepthOffsetEdit_ = WireControl(MakeSpin(-12, 12, 0), ID_HUMAN_DEPTH_OFFSET_EDIT);
        form->addRow(humanDepthOffsetLabel_, humanDepthOffsetEdit_);
    }

    QGroupBox* exportBox = MakeGroup(QStringLiteral("GIF / MP4 export"), page);
    {
        QFormLayout* form = MakeForm(exportBox);
        exportThreadsLabel_ = new QLabel(QStringLiteral("Render threads"));
        exportThreadsEdit_ = WireControl(MakeSpin(1, 64, 8), ID_EXPORT_THREADS_EDIT);
        form->addRow(exportThreadsLabel_, exportThreadsEdit_);
        auto* gif = new QPushButton(QStringLiteral("GIF settings…"));
        auto* mp4 = new QPushButton(QStringLiteral("MP4 settings…"));
        QObject::connect(gif, &QPushButton::clicked, gif, [this]() { ShowGifExportOptionsPopup(); });
        QObject::connect(mp4, &QPushButton::clicked, mp4, [this]() { ShowMp4ExportOptionsPopup(); });
        form->addRow(Row({ gif, mp4 }));
    }

    // Legacy fixed move delay: kept hidden for settings compatibility.
    moveDelayLabel_ = new QLabel(content);
    moveDelayEdit_ = new QLineEdit(QStringLiteral("0"), content);
    moveDelayLabel_->hide();
    moveDelayEdit_->hide();

    page->addStretch(1);
    return scroll;
}

QWidget* ChessApp::BuildEngineOptionsPage()
{
    QWidget* content = nullptr;
    QVBoxLayout* page = nullptr;
    QScrollArea* scroll = MakePage(content, page);

    page->addWidget(MakeHint(QStringLiteral("Extra UCI options advertised by the selected engines. Values apply as soon as you leave a field.")));

    auto buildSide = [&](int slot) {
        auto* group = new QGroupBox(slot == 2 ? QStringLiteral("Secondary engine options") : QStringLiteral("Primary engine options"));
        page->addWidget(group);
        auto* grid = new QGridLayout(group);
        grid->setHorizontalSpacing(10);
        grid->setVerticalSpacing(6);
        grid->setColumnStretch(0, 1);

        auto* empty = MakeHint(QStringLiteral("No extra options."));
        grid->addWidget(empty, 0, 0, 1, 2);
        if (slot == 2)
            customSecondaryEmptyLabel_ = empty;
        else
            customPrimaryEmptyLabel_ = empty;

        auto& labels = slot == 2 ? secondaryCustomOptionLabels_ : primaryCustomOptionLabels_;
        auto& edits = slot == 2 ? secondaryCustomOptionEdits_ : primaryCustomOptionEdits_;
        auto& checks = slot == 2 ? secondaryCustomOptionChecks_ : primaryCustomOptionChecks_;
        auto& buttons = slot == 2 ? secondaryCustomOptionButtons_ : primaryCustomOptionButtons_;
        const int editBase = slot == 2 ? ID_SECONDARY_CUSTOM_OPTION_EDIT_BASE : ID_PRIMARY_CUSTOM_OPTION_EDIT_BASE;
        const int checkBase = slot == 2 ? ID_SECONDARY_CUSTOM_OPTION_CHECK_BASE : ID_PRIMARY_CUSTOM_OPTION_CHECK_BASE;
        const int buttonBase = slot == 2 ? ID_SECONDARY_CUSTOM_OPTION_BUTTON_BASE : ID_PRIMARY_CUSTOM_OPTION_BUTTON_BASE;

        for (int i = 0; i < kMaxCustomOptionInputs; ++i)
        {
            auto* label = new QLabel(group);
            label->setWordWrap(true);
            auto* edit = new QLineEdit(group);
            edit->setMaximumWidth(140);
            auto* check = new QCheckBox(group);
            auto* button = new QPushButton(QStringLiteral("Run"), group);
            labels[static_cast<size_t>(i)] = label;
            edits[static_cast<size_t>(i)] = WireControl(edit, editBase + i);
            checks[static_cast<size_t>(i)] = WireControl(check, checkBase + i);
            buttons[static_cast<size_t>(i)] = WireControl(button, buttonBase + i);

            auto* valueCell = new QWidget(group);
            auto* valueLayout = new QHBoxLayout(valueCell);
            valueLayout->setContentsMargins(0, 0, 0, 0);
            valueLayout->addWidget(edit);
            valueLayout->addWidget(check);
            valueLayout->addWidget(button);
            grid->addWidget(label, i + 1, 0);
            grid->addWidget(valueCell, i + 1, 1, Qt::AlignRight);
            label->hide();
            edit->hide();
            check->hide();
            button->hide();
        }
    };
    buildSide(1);
    buildSide(2);
    page->addStretch(1);
    return scroll;
}

void ChessApp::CreateControls(const ControlHosts& hosts)
{
    firstMoveButton_ = hosts.firstMove;
    prevMoveButton_ = hosts.previousMove;
    nextMoveButton_ = hosts.nextMove;
    lastMoveButton_ = hosts.lastMove;

    if (hosts.modePicker)
        BuildModePicker(hosts.modePicker);
    if (hosts.setupTabs)
    {
        hosts.setupTabs->addTab(BuildGamePage(), QStringLiteral("Game"));
        hosts.setupTabs->addTab(BuildEnginePage(), QStringLiteral("Engines"));
        hosts.setupTabs->addTab(BuildAnalysisPage(), QStringLiteral("Analysis"));
        hosts.setupTabs->addTab(BuildEngineOptionsPage(), QStringLiteral("Engine options"));
    }

    UiSetChecked(repetitionDrawCheck_, true);
    UiSetChecked(fiftyMoveDrawCheck_, true);
    UiSetChecked(materialDrawCheck_, true);
    UiSetChecked(maxStrengthCheck_, true);
    UiSetChecked(secondaryMaxStrengthCheck_, true);
    UiSetChecked(modeButtons_[appMode_], true);
    UiSetChecked(playWhiteRadio_, true);
    UiSetChecked(fullContinuousAnalysisCheck_, true);
    UiSetChecked(boardVariantStandardRadio_, true);
    UiSetChecked(pieceAnimationsCheck_, true);
    UiSetChecked(smoothEvalCheck_, true);

    LoadHumanTimeInstantSettingsFile();
    LoadConfiguredPlayerNamesFile();
    UpdatePlayerNameFields();
    ResetGameClockFromInput(false);
    UpdateControlEnabledState();

    // Programmatic updates above never emit signals; from here on user edits
    // may queue engine reloads.
    engineControlEventsArmed_ = true;
}

void ChessApp::SetCheckFromUi(QWidget* check, int id, bool checked)
{
    if (!check || !UiIsEnabled(check))
        return;
    UiSetChecked(check, checked);
    OnControlCommand(id, UiEvent::Clicked);
}

void ChessApp::UpdateContextualControls()
{
    UiSetVisible(remoteGroup_, appMode_ == AppMode::RemotePlay);
    const bool engineVsEngine = appMode_ == AppMode::EngineVsEngine;
    UiSetVisible(swapEngineSidesButton_, engineVsEngine);
}

int ChessApp::EngineSlotForSide(PieceColor color) const
{
    if (color == PieceColor::White)
        return primaryEnginePlaysWhite_ ? 1 : 2;
    if (color == PieceColor::Black)
        return primaryEnginePlaysWhite_ ? 2 : 1;
    return 1;
}

PieceColor ChessApp::EngineSideForSlot(int slot) const
{
    if (slot == 1)
        return primaryEnginePlaysWhite_ ? PieceColor::White : PieceColor::Black;
    if (slot == 2)
        return primaryEnginePlaysWhite_ ? PieceColor::Black : PieceColor::White;
    return PieceColor::None;
}

std::wstring ChessApp::EngineSideAssignmentText() const
{
    return primaryEnginePlaysWhite_
        ? L"Engine 1v1 sides: Primary=White, Secondary=Black."
        : L"Engine 1v1 sides: Primary=Black, Secondary=White.";
}

void ChessApp::UpdateEngineSideLabels()
{
    // Engine 1v1 owns the Primary/Secondary assignment table. In Play Engine,
    // however, the primary engine is always the human's opponent, so its label
    // must follow engineColor_ rather than primaryEnginePlaysWhite_. The old
    // shared label path made Swap W/B appear to change sides while the actual
    // Play Engine mover remained unchanged.
    PieceColor primaryDisplayedSide = PieceColor::None;
    PieceColor secondaryDisplayedSide = PieceColor::None;
    if (appMode_ == AppMode::PlayStockfish)
    {
        primaryDisplayedSide = engineColor_;
    }
    else if (appMode_ == AppMode::EngineVsEngine)
    {
        primaryDisplayedSide = EngineSideForSlot(1);
        secondaryDisplayedSide = EngineSideForSlot(2);
    }

    auto appendSide = [](std::wstring& label, PieceColor side) {
        if (side == PieceColor::None)
            return;
        label += side == PieceColor::White ? L"  \u2014  plays White" : L"  \u2014  plays Black";
        };

    if (primaryEngineLabel_)
    {
        std::wstring label = L"Primary engine";
        appendSide(label, primaryDisplayedSide);
        UiSetText(primaryEngineLabel_, label.c_str());
    }

    if (secondaryEngineLabel_)
    {
        std::wstring label = L"Secondary engine";
        appendSide(label, secondaryDisplayedSide);
        UiSetText(secondaryEngineLabel_, label.c_str());
    }
}

void ChessApp::UpdateControlEnabledState()
{
    const bool haveEngines = HaveReadyEngines();
    const bool primaryCompatible = EngineSlotSupportsBoardVariant(1, boardVariant_);
    const bool secondaryCompatible = EngineSlotSupportsBoardVariant(2, boardVariant_);
    const bool analysisCompatible = AnalysisSelectionSupportsBoardVariant(boardVariant_);
    const bool primaryHasElo = haveEngines && SelectedEngineSupportsElo(primaryEngineCombo_);
    const bool secondaryHasElo = haveEngines && SelectedEngineSupportsElo(secondaryEngineCombo_);

    if (haveEngines && !primaryHasElo)
        UiSetChecked(maxStrengthCheck_, true);
    if (haveEngines && !secondaryHasElo)
        UiSetChecked(secondaryMaxStrengthCheck_, true);

    const bool primaryMax = UiIsChecked(maxStrengthCheck_);
    const bool secondaryMax = UiIsChecked(secondaryMaxStrengthCheck_);
    const bool engineConfigEnabled = haveEngines;

    UiSetEnabled(primaryEngineCombo_, true);
    UiSetEnabled(secondaryEngineCombo_, true);
    UiSetEnabled(maxStrengthCheck_, engineConfigEnabled && primaryHasElo);
    UiSetEnabled(secondaryMaxStrengthCheck_, engineConfigEnabled && secondaryHasElo);
    UiSetEnabled(depthEdit_, engineConfigEnabled);
    UiSetEnabled(secondaryDepthEdit_, engineConfigEnabled);
    UiSetEnabled(eloEdit_, haveEngines && !primaryMax && primaryHasElo);
    UiSetEnabled(eloLabel_, haveEngines && !primaryMax && primaryHasElo);
    UiSetEnabled(secondaryEloEdit_, haveEngines && !secondaryMax && secondaryHasElo);
    UiSetEnabled(secondaryEloLabel_, haveEngines && !secondaryMax && secondaryHasElo);

    UiSetEnabled(engineTimeoutEdit_, engineConfigEnabled);
    UiSetEnabled(engineThreadsEdit_, engineConfigEnabled);
    const bool puzzleMode = appMode_ == AppMode::Puzzles;
    UiSetEnabled(fixedDepthAnalysisCheck_, haveEngines && appMode_ == AppMode::AnalyzePosition);

    for (QWidget* edit : primaryCustomOptionEdits_)
        UiSetEnabled(edit, engineConfigEnabled);
    for (QWidget* edit : secondaryCustomOptionEdits_)
        UiSetEnabled(edit, engineConfigEnabled);
    for (QWidget* check : primaryCustomOptionChecks_)
        UiSetEnabled(check, engineConfigEnabled);
    for (QWidget* check : secondaryCustomOptionChecks_)
        UiSetEnabled(check, engineConfigEnabled);
    // UCI button options are one-shot commands. Their handler checks that all
    // engine workers are idle before sending, so they stay clickable and can
    // explain why they cannot run during a search.
    for (QWidget* button : primaryCustomOptionButtons_)
        UiSetEnabled(button, engineConfigEnabled);
    for (QWidget* button : secondaryCustomOptionButtons_)
        UiSetEnabled(button, engineConfigEnabled);

    UiSetEnabled(showLinesCheck_, haveEngines);
    UiSetEnabled(linesCountEdit_, haveEngines && (appMode_ == AppMode::AnalyzePosition || IsRandomizeLinesEnabled() ||
        (appMode_ == AppMode::RemotePlay && RemoteShouldEvaluate())));
    UiSetEnabled(randomizeLinesCheck_, engineConfigEnabled);
    UiSetEnabled(evaluateMovesCheck_, haveEngines && analysisCompatible && appMode_ != AppMode::NoOperation &&
        appMode_ != AppMode::CustomPlay && !puzzleMode);
    UiSetEnabled(fullContinuousAnalysisCheck_, haveEngines && analysisCompatible && appMode_ == AppMode::AnalyzePosition);
    UiSetEnabled(hintsCheck_, haveEngines && analysisCompatible && HintsAvailable());
    const bool remoteControls = haveEngines && primaryCompatible && appMode_ == AppMode::RemotePlay &&
        boardVariant_ == BoardVariant::Standard;
    UiSetEnabled(remoteEvalCheck_, remoteControls);
    UiSetEnabled(remotePlayAsEngineCheck_, remoteControls);
    UiSetEnabled(secondaryUseForAnalysisCheck_, haveEngines && secondaryEngineReady_ && secondaryCompatible);
    UiSetEnabled(swapEngineSidesButton_, haveEngines);
    UiSetEnabled(exportThreadsEdit_, true);

    const bool humanChoice = engineConfigEnabled && primaryCompatible && boardVariant_ == BoardVariant::Standard;
    UiSetEnabled(humanMoveCheck_, humanChoice);
    UiSetEnabled(humanTimeCheck_, humanChoice);
    UiSetEnabled(instantReplyCheck_, humanChoice);
    const bool humanTuning = haveEngines && (IsHumanMoveEnabled() || IsHumanTimeEnabled());
    UiSetEnabled(humanEloEdit_, humanTuning);
    UiSetEnabled(humanEloLabel_, humanTuning);
    UiSetEnabled(humanDepthOffsetLabel_, humanTuning);
    UiSetEnabled(humanDepthOffsetEdit_, humanTuning);

    UiSetEnabled(boardVariantStandardRadio_, true);
    UiSetEnabled(boardVariantFogRadio_, appMode_ != AppMode::RemotePlay && !puzzleMode);
    const bool typedMoves = appMode_ != AppMode::RemotePlay;
    UiSetEnabled(boardConfigMoveEdit_, typedMoves);
    UiSetEnabled(boardConfigApplyButton_, typedMoves);
    UiSetEnabled(boardConfigWhiteNameEdit_, true);
    UiSetEnabled(boardConfigBlackNameEdit_, true);

    UiSetEnabled(clockLabel_, !puzzleMode);
    UiSetEnabled(clockEdit_, !puzzleMode);
    UiSetEnabled(timePercentLabel_, !puzzleMode);
    UiSetEnabled(timePercentEdit_, !puzzleMode);

    UiSetText(pauseEnginesButton_, enginesPaused_ ? L"Resume engines" : L"Stop engines");
    UpdateEngineSideLabels();
    UpdateContextualControls();

    const bool playing = appMode_ == AppMode::PlayStockfish || appMode_ == AppMode::RemotePlay;
    UiSetText(playWhiteRadio_, playing ? L"Play White" : L"View as White");
    UiSetText(playBlackRadio_, playing ? L"Play Black" : L"View as Black");
}

int ChessApp::ReadIntEdit(QWidget* edit, int fallback, int minValue, int maxValue)
{
    if (!edit)
        return fallback;

    const std::wstring original = UiGetText(edit);
    wchar_t* end = nullptr;
    long value = wcstol(original.c_str(), &end, 10);
    if (end == original.c_str())
        value = fallback;

    if (minValue <= maxValue)
        value = ClampInt(static_cast<int>(value), minValue, maxValue);

    const std::wstring normalized = std::to_wstring(value);
    if (original != normalized)
    {
        const bool wasSuppressing = suppressControlChangeRestart_;
        suppressControlChangeRestart_ = true;
        UiSetText(edit, normalized);
        suppressControlChangeRestart_ = wasSuppressing;
    }

    return static_cast<int>(value);
}

int ChessApp::ReadIntEditNoWrite(QWidget* edit, int fallback, int minValue, int maxValue) const
{
    if (!edit)
        return fallback;

    const std::wstring text = UiGetText(edit);
    wchar_t* end = nullptr;
    long value = wcstol(text.c_str(), &end, 10);
    if (end == text.c_str())
        value = fallback;

    if (minValue <= maxValue)
        return ClampInt(static_cast<int>(value), minValue, maxValue);
    return static_cast<int>(value);
}

double ChessApp::ReadDoubleEditNoWrite(QWidget* edit, double fallback, double minValue, double maxValue) const
{
    if (!edit)
        return fallback;

    const std::wstring text = UiGetText(edit);
    wchar_t* end = nullptr;
    double value = wcstod(text.c_str(), &end);
    if (end == text.c_str() || !std::isfinite(value))
        value = fallback;

    if (minValue <= maxValue)
        value = std::max(minValue, std::min(maxValue, value));
    return value;
}

bool ChessApp::TryReadDoubleEditNoWrite(QWidget* edit, double& value, double minValue, double maxValue) const
{
    if (!edit)
        return false;

    const std::wstring text = UiGetText(edit);
    const wchar_t* p = text.c_str();
    while (*p && iswspace(*p))
        ++p;
    if (!*p)
        return false;

    wchar_t* end = nullptr;
    double parsed = wcstod(p, &end);
    if (end == p || !std::isfinite(parsed))
        return false;

    if (minValue <= maxValue)
        parsed = std::max(minValue, std::min(maxValue, parsed));
    value = parsed;
    return true;
}

std::wstring ChessApp::FormatPopupDouble(double value)
{
    std::wostringstream out;
    out.setf(std::ios::fixed);
    out << std::setprecision(2) << value;
    std::wstring text = out.str();
    while (!text.empty() && text.back() == L'0')
        text.pop_back();
    if (!text.empty() && text.back() == L'.')
        text.pop_back();
    if (text.empty())
        text = L"0";
    return text;
}

std::wstring ChessApp::FormatMultiplierText(double value)
{
    value = std::max(0.0, std::min(10.0, value));
    wchar_t buffer[32]{};
    swprintf_s(buffer, L"%.2f", value);
    std::wstring text = buffer;
    while (text.size() > 1 && text.back() == L'0')
        text.pop_back();
    if (!text.empty() && text.back() == L'.')
        text.pop_back();
    return text;
}

std::wstring ChessApp::FormatOptionalMultiplierText(double value)
{
    if (value <= 0.0 || !std::isfinite(value))
        return L"";
    return FormatMultiplierText(value);
}
