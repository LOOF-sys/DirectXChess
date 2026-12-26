#include "gui/MainWindow.h"

#include "app/ChessApp.h"
#include "gui/AnalysisPanel.h"
#include "gui/BoardView.h"
#include "gui/PuzzlePanel.h"
#include "gui/Theme.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QUrl>
#include <QtGui/QCloseEvent>
#include <QtGui/QDesktopServices>
#include <QtGui/QIcon>
#include <QtGui/QScreen>
#include <QtWidgets/QActionGroup>
#include <QtWidgets/QDockWidget>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QToolBar>

namespace
{
    // Small monochrome vector icons, drawn at 2x for crisp rendering.
    QIcon MakeIcon(const QString& kind)
    {
        QIcon icon;
        for (const QColor& color : { QColor(0xD6, 0xDA, 0xDE), QColor(0x5C, 0x63, 0x6B) })
        {
            QPixmap pixmap(48, 48);
            pixmap.fill(Qt::transparent);
            QPainter p(&pixmap);
            p.setRenderHint(QPainter::Antialiasing);
            p.scale(2.0, 2.0);
            QPen pen(color, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            p.setPen(pen);
            p.setBrush(Qt::NoBrush);

            auto triangle = [&](qreal x1, qreal x2) {
                QPainterPath path;
                path.moveTo(x1, 6);
                path.lineTo(x2, 12);
                path.lineTo(x1, 18);
                path.closeSubpath();
                p.setBrush(color);
                p.setPen(Qt::NoPen);
                p.drawPath(path);
                p.setPen(pen);
                p.setBrush(Qt::NoBrush);
            };

            if (kind == QLatin1String("next"))
                triangle(8, 17);
            else if (kind == QLatin1String("prev"))
                triangle(16, 7);
            else if (kind == QLatin1String("first"))
            {
                triangle(18, 9);
                p.drawLine(QPointF(7, 6), QPointF(7, 18));
            }
            else if (kind == QLatin1String("last"))
            {
                triangle(6, 15);
                p.drawLine(QPointF(17, 6), QPointF(17, 18));
            }
            else if (kind == QLatin1String("flip"))
            {
                p.drawLine(QPointF(8, 4), QPointF(8, 20));
                p.drawLine(QPointF(8, 4), QPointF(4.5, 8));
                p.drawLine(QPointF(8, 4), QPointF(11.5, 8));
                p.drawLine(QPointF(16, 4), QPointF(16, 20));
                p.drawLine(QPointF(16, 20), QPointF(12.5, 16));
                p.drawLine(QPointF(16, 20), QPointF(19.5, 16));
            }
            else if (kind == QLatin1String("new"))
            {
                p.drawRoundedRect(QRectF(4, 4, 16, 16), 3, 3);
                p.drawLine(QPointF(12, 8), QPointF(12, 16));
                p.drawLine(QPointF(8, 12), QPointF(16, 12));
            }
            else if (kind == QLatin1String("open"))
            {
                QPainterPath path;
                path.moveTo(3, 19);
                path.lineTo(3, 6);
                path.lineTo(9, 6);
                path.lineTo(11, 8);
                path.lineTo(20, 8);
                path.lineTo(20, 19);
                path.closeSubpath();
                p.drawPath(path);
            }
            else if (kind == QLatin1String("save"))
            {
                p.drawRoundedRect(QRectF(4, 4, 16, 16), 2, 2);
                p.drawRect(QRectF(8, 4, 8, 5));
                p.drawRect(QRectF(7, 13, 10, 7));
            }
            else if (kind == QLatin1String("paste"))
            {
                p.drawRoundedRect(QRectF(5, 5, 14, 16), 2, 2);
                p.drawRoundedRect(QRectF(9, 3, 6, 4), 1, 1);
                p.drawLine(QPointF(9, 12), QPointF(15, 12));
                p.drawLine(QPointF(9, 16), QPointF(15, 16));
            }
            else if (kind == QLatin1String("copy"))
            {
                p.drawRoundedRect(QRectF(8, 8, 12, 12), 2, 2);
                p.drawPolyline(QPolygonF({ QPointF(5, 15), QPointF(4, 15), QPointF(4, 4), QPointF(15, 4), QPointF(15, 5) }));
            }
            else if (kind == QLatin1String("video"))
            {
                p.drawRoundedRect(QRectF(3, 6, 13, 12), 2, 2);
                QPainterPath lens;
                lens.moveTo(16, 10);
                lens.lineTo(21, 7);
                lens.lineTo(21, 17);
                lens.lineTo(16, 14);
                p.drawPath(lens);
            }
            else if (kind == QLatin1String("gif"))
            {
                p.drawRoundedRect(QRectF(3, 5, 18, 14), 2, 2);
                QFont font(QStringLiteral("Segoe UI"));
                font.setPixelSize(7);
                font.setBold(true);
                p.setFont(font);
                p.drawText(QRectF(3, 5, 18, 14), Qt::AlignCenter, QStringLiteral("GIF"));
            }
            else if (kind == QLatin1String("sound") || kind == QLatin1String("mute"))
            {
                QPainterPath speaker;
                speaker.moveTo(4, 9);
                speaker.lineTo(8, 9);
                speaker.lineTo(13, 5);
                speaker.lineTo(13, 19);
                speaker.lineTo(8, 15);
                speaker.lineTo(4, 15);
                speaker.closeSubpath();
                p.drawPath(speaker);
                if (kind == QLatin1String("sound"))
                {
                    p.drawArc(QRectF(12, 8, 6, 8), -60 * 16, 120 * 16);
                    p.drawArc(QRectF(12, 5, 10, 14), -60 * 16, 120 * 16);
                }
                else
                {
                    p.drawLine(QPointF(16, 9), QPointF(21, 15));
                    p.drawLine(QPointF(21, 9), QPointF(16, 15));
                }
            }
            else if (kind == QLatin1String("stop"))
            {
                p.setBrush(color);
                p.drawRoundedRect(QRectF(6, 6, 12, 12), 2, 2);
            }
            else if (kind == QLatin1String("analysis"))
            {
                p.drawPolyline(QPolygonF({ QPointF(3, 18), QPointF(8, 11), QPointF(12, 14), QPointF(20, 5) }));
                p.drawLine(QPointF(3, 21), QPointF(21, 21));
            }
            p.end();
            icon.addPixmap(pixmap, color == QColor(0x5C, 0x63, 0x6B) ? QIcon::Disabled : QIcon::Normal);
        }
        return icon;
    }

    QString ModeName(AppMode mode)
    {
        switch (mode)
        {
        case AppMode::PlayStockfish: return QStringLiteral("Play vs engine");
        case AppMode::AnalyzePosition: return QStringLiteral("Analysis");
        case AppMode::EngineVsEngine: return QStringLiteral("Engine vs engine");
        case AppMode::RemotePlay: return QStringLiteral("Remote play");
        case AppMode::CustomPlay: return QStringLiteral("Free play");
        case AppMode::NoOperation: return QStringLiteral("Board editor");
        case AppMode::Puzzles: return QStringLiteral("Puzzles");
        default: return QString();
        }
    }
}

MainWindow::MainWindow(ChessApp& app)
    : app_(app)
{
    setWindowTitle(QStringLiteral("DirectXChess"));
    setDockOptions(QMainWindow::AnimatedDocks | QMainWindow::AllowTabbedDocks);
    setCorner(Qt::BottomLeftCorner, Qt::LeftDockWidgetArea);
    setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);

    BuildCentralArea();
    BuildDocks();
    BuildActions();
    BuildMenus();
    BuildToolBar();
    BuildStatusBar();

    consoleTimer_.setInterval(300);
    connect(&consoleTimer_, &QTimer::timeout, this, [this]() {
        if (consoleDock_->isVisible())
            console_->RefreshFromLog();
    });
    consoleTimer_.start();
}

MainWindow::~MainWindow() = default;

QSettings& MainWindow::Settings()
{
    if (!settings_)
        settings_ = std::make_unique<QSettings>(
            QCoreApplication::applicationDirPath() + QStringLiteral("/DirectXChess_ui.ini"), QSettings::IniFormat);
    return *settings_;
}

void MainWindow::BuildCentralArea()
{
    auto* central = new QWidget(this);
    auto* layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 8);
    layout->setSpacing(4);

    board_ = new BoardView(app_, central);
    layout->addWidget(board_, 1);
    connect(board_, &BoardView::navigateRequested, this, [this](int direction) {
        app_.NavigateMoveHistory(direction);
        app_.RequestRepaint();
    });

    navBar_ = new QWidget(central);
    layout->addWidget(navBar_, 0, Qt::AlignHCenter);
    setCentralWidget(central);
}

void MainWindow::BuildDocks()
{
    // The mode picker stays visible above the pages.
    auto* setup = new QWidget;
    auto* setupLayout = new QVBoxLayout(setup);
    setupLayout->setContentsMargins(0, 0, 0, 0);
    setupLayout->setSpacing(6);
    modePicker_ = new QWidget(setup);
    setupTabs_ = new QTabWidget(setup);
    setupTabs_->setDocumentMode(true);
    setupLayout->addWidget(modePicker_);
    setupLayout->addWidget(setupTabs_, 1);
    setupDock_ = new QDockWidget(QStringLiteral("Setup"), this);
    setupDock_->setObjectName(QStringLiteral("SetupDock"));
    setupDock_->setWidget(setup);
    setupDock_->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetFloatable);
    setupDock_->setMinimumWidth(330);
    addDockWidget(Qt::LeftDockWidgetArea, setupDock_);

    analysis_ = new AnalysisPanel(app_, board_->Icons());
    analysisDock_ = new QDockWidget(QStringLiteral("Analysis"), this);
    analysisDock_->setObjectName(QStringLiteral("AnalysisDock"));
    analysisDock_->setWidget(analysis_);
    analysisDock_->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetFloatable);
    analysisDock_->setMinimumWidth(340);
    addDockWidget(Qt::RightDockWidgetArea, analysisDock_);

    console_ = new ConsoleWidget;
    consoleDock_ = new QDockWidget(QStringLiteral("Engine console"), this);
    consoleDock_->setObjectName(QStringLiteral("ConsoleDock"));
    consoleDock_->setWidget(console_);
    addDockWidget(Qt::BottomDockWidgetArea, consoleDock_);
    consoleDock_->hide();
    connect(consoleDock_, &QDockWidget::visibilityChanged, this, [this](bool visible) {
        if (visible)
            console_->RefreshFromLog();
    });

    resizeDocks({ setupDock_, analysisDock_ }, { 360, 420 }, Qt::Horizontal);
}

void MainWindow::Command(int id)
{
    app_.OnControlCommand(id, UiEvent::Clicked);
    ScheduleRefresh();
}

void MainWindow::NewGame()
{
    // In puzzle mode this asks for the next puzzle.
    analysis_->Puzzles().CommitSettings();
    app_.NewGameFromUi();
    ScheduleRefresh();
}

void MainWindow::BuildActions()
{
    // Keyboard only: the mode itself is chosen in the Mode box of the setup panel.
    const AppMode modes[] = { AppMode::PlayStockfish, AppMode::AnalyzePosition, AppMode::EngineVsEngine, AppMode::Puzzles,
        AppMode::CustomPlay, AppMode::NoOperation, AppMode::RemotePlay };
    int key = Qt::Key_1;
    for (AppMode mode : modes)
    {
        auto* shortcut = new QAction(this);
        shortcut->setShortcut(QKeySequence(Qt::CTRL + key++));
        addAction(shortcut);
        connect(shortcut, &QAction::triggered, this, [this, mode]() {
            app_.SelectModeFromUi(mode);
            ScheduleRefresh();
        });
    }

    nextPuzzleAction_ = new QAction(QStringLiteral("Ne&xt puzzle"), this);
    connect(nextPuzzleAction_, &QAction::triggered, this, [this]() { analysis_->Puzzles().AskForPuzzle(); });
    puzzleHintAction_ = new QAction(QStringLiteral("Puzzle &hint"), this);
    connect(puzzleHintAction_, &QAction::triggered, this, [this]() { app_.GivePuzzleHint(); });
    // H asks for a hint everywhere: the puzzle's, or the arrow in Analysis mode.
    auto* hintKey = new QAction(this);
    hintKey->setShortcut(QKeySequence(Qt::Key_H));
    addAction(hintKey);
    connect(hintKey, &QAction::triggered, this, [this]() {
        if (app_.appMode_ == AppMode::Puzzles)
            app_.GivePuzzleHint();
        else
            app_.SetCheckFromUi(app_.hintsCheck_, ID_HINTS_CHECK, !UiIsChecked(app_.hintsCheck_));
        ScheduleRefresh();
    });
    solutionAction_ = new QAction(QStringLiteral("Show puzzle s&olution"), this);
    connect(solutionAction_, &QAction::triggered, this, [this]() { app_.ShowPuzzleSolution(); });

    firstAction_ = new QAction(MakeIcon(QStringLiteral("first")), QStringLiteral("First move"), this);
    firstAction_->setShortcuts({ QKeySequence(Qt::Key_Home), QKeySequence(Qt::Key_Up) });
    connect(firstAction_, &QAction::triggered, this, [this]() { Command(ID_FIRST_MOVE_BUTTON); });
    prevAction_ = new QAction(MakeIcon(QStringLiteral("prev")), QStringLiteral("Previous move"), this);
    prevAction_->setShortcut(QKeySequence(Qt::Key_Left));
    connect(prevAction_, &QAction::triggered, this, [this]() { Command(ID_PREV_MOVE_BUTTON); });
    nextAction_ = new QAction(MakeIcon(QStringLiteral("next")), QStringLiteral("Next move"), this);
    nextAction_->setShortcut(QKeySequence(Qt::Key_Right));
    connect(nextAction_, &QAction::triggered, this, [this]() { Command(ID_NEXT_MOVE_BUTTON); });
    lastAction_ = new QAction(MakeIcon(QStringLiteral("last")), QStringLiteral("Last move"), this);
    lastAction_->setShortcuts({ QKeySequence(Qt::Key_End), QKeySequence(Qt::Key_Down) });
    connect(lastAction_, &QAction::triggered, this, [this]() { Command(ID_LAST_MOVE_BUTTON); });

    flipAction_ = new QAction(MakeIcon(QStringLiteral("flip")), QStringLiteral("Flip board"), this);
    flipAction_->setShortcut(QKeySequence(Qt::Key_F));
    flipAction_->setToolTip(QStringLiteral("Flip the board (F)"));
    connect(flipAction_, &QAction::triggered, this, [this]() {
        app_.FlipBoardFromUi();
        ScheduleRefresh();
    });

    pauseAction_ = new QAction(MakeIcon(QStringLiteral("stop")), QStringLiteral("Stop"), this);
    pauseAction_->setShortcut(QKeySequence(QStringLiteral("Ctrl+.")));
    connect(pauseAction_, &QAction::triggered, this, [this]() { Command(ID_PAUSE_ENGINES_BUTTON); });

    soundAction_ = new QAction(MakeIcon(QStringLiteral("sound")), QStringLiteral("Sound"), this);
    soundAction_->setCheckable(true);
    soundAction_->setShortcut(QKeySequence(QStringLiteral("Ctrl+M")));
    connect(soundAction_, &QAction::triggered, this, [this]() {
        app_.ToggleSoundsEnabled();
        ScheduleRefresh();
    });

    animationsAction_ = new QAction(QStringLiteral("Piece animations"), this);
    animationsAction_->setCheckable(true);
    connect(animationsAction_, &QAction::triggered, this, [this](bool checked) {
        app_.SetCheckFromUi(app_.pieceAnimationsCheck_, ID_PIECE_ANIMATIONS_CHECK, checked);
        ScheduleRefresh();
    });

    smoothEvalAction_ = new QAction(QStringLiteral("Smooth evaluation bar"), this);
    smoothEvalAction_->setCheckable(true);
    connect(smoothEvalAction_, &QAction::triggered, this, [this](bool checked) {
        app_.SetCheckFromUi(app_.smoothEvalCheck_, ID_SMOOTH_EVAL_CHECK, checked);
        ScheduleRefresh();
    });

    coordinatesAction_ = new QAction(QStringLiteral("Board coordinates"), this);
    coordinatesAction_->setCheckable(true);
    coordinatesAction_->setChecked(true);
    connect(coordinatesAction_, &QAction::toggled, board_, &BoardView::SetShowCoordinates);

    evalBarAction_ = new QAction(QStringLiteral("Evaluation bar"), this);
    evalBarAction_->setCheckable(true);
    evalBarAction_->setChecked(true);
    connect(evalBarAction_, &QAction::toggled, board_, &BoardView::SetShowEvalBar);

    // Board navigation is also reachable from the bar under the board.
    auto* navLayout = new QHBoxLayout(navBar_);
    navLayout->setContentsMargins(0, 0, 0, 0);
    navLayout->setSpacing(6);
    for (QAction* action : { firstAction_, prevAction_, nextAction_, lastAction_, flipAction_ })
    {
        auto* button = new QToolButton(navBar_);
        button->setDefaultAction(action);
        button->setIconSize(QSize(22, 22));
        button->setMinimumSize(QSize(46, 34));
        button->setToolButtonStyle(Qt::ToolButtonIconOnly);
        navLayout->addWidget(button);
    }
}

QAction* MainWindow::MirrorCheck(QMenu* menu, const QString& text, QWidget* ChessApp::* check, int id)
{
    // A menu entry for a checkbox of the setup panel; SyncActions() keeps both equal.
    QAction* action = menu->addAction(text);
    action->setCheckable(true);
    connect(action, &QAction::triggered, this, [this, check, id](bool checked) {
        app_.SetCheckFromUi(app_.*check, id, checked);
        ScheduleRefresh();
    });
    mirroredChecks_.push_back(MirroredCheck{ action, check });
    return action;
}

std::vector<std::pair<QString, QWidget*>> MainWindow::SavedChecks() const
{
    return {
        { QStringLiteral("analysis/hints"), app_.hintsCheck_ },
        { QStringLiteral("draws/repetition"), app_.repetitionDrawCheck_ },
        { QStringLiteral("draws/fiftyMoves"), app_.fiftyMoveDrawCheck_ },
        { QStringLiteral("draws/material"), app_.materialDrawCheck_ },
    };
}

void MainWindow::BuildMenus()
{
    QMenu* file = menuBar()->addMenu(QStringLiteral("&File"));
    QAction* newGame = file->addAction(MakeIcon(QStringLiteral("new")), QStringLiteral("&New game"), this, [this]() {
        NewGame();
    });
    newGame->setShortcut(QKeySequence::New);
    file->addSeparator();
    file->addAction(MakeIcon(QStringLiteral("open")), QStringLiteral("&Open PGN…"), this, [this]() { Command(ID_LOAD_PGN_BUTTON); })
        ->setShortcut(QKeySequence::Open);
    file->addAction(MakeIcon(QStringLiteral("paste")), QStringLiteral("&Paste PGN / FEN"), this, [this]() { Command(ID_PASTE_PGN_BUTTON); })
        ->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+V")));
    file->addAction(MakeIcon(QStringLiteral("copy")), QStringLiteral("&Copy PGN"), this, [this]() { Command(ID_COPY_PGN_BUTTON); })
        ->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+C")));
    file->addAction(MakeIcon(QStringLiteral("save")), QStringLiteral("&Save PGN…"), this, [this]() { Command(ID_SAVE_PGN_BUTTON); })
        ->setShortcut(QKeySequence::Save);
    file->addAction(QStringLiteral("Save &position (FEN)…"), this, [this]() { Command(ID_SAVE_POSITION_BUTTON); });
    file->addSeparator();
    file->addAction(QStringLiteral("&Import game from GIF…"), this, [this]() { Command(ID_LOAD_GIF_BUTTON); });
    file->addAction(MakeIcon(QStringLiteral("gif")), QStringLiteral("Export &GIF…"), this, [this]() { Command(ID_EXPORT_GIF_BUTTON); });
    file->addAction(MakeIcon(QStringLiteral("video")), QStringLiteral("Export &MP4…"), this, [this]() { Command(ID_EXPORT_MP4_BUTTON); });
    file->addAction(QStringLiteral("GIF export settings…"), this, [this]() { app_.ShowGifExportOptionsPopup(); });
    file->addAction(QStringLiteral("MP4 export settings…"), this, [this]() { app_.ShowMp4ExportOptionsPopup(); });
    file->addSeparator();
    file->addAction(QStringLiteral("E&xit"), this, &QWidget::close)->setShortcut(QKeySequence(QStringLiteral("Ctrl+Q")));

    QMenu* game = menuBar()->addMenu(QStringLiteral("&Game"));
    game->addAction(newGame);
    game->addSeparator();
    game->addAction(flipAction_);
    game->addAction(QStringLiteral("&Swap engine sides"), this, [this]() { Command(ID_SWAP_ENGINE_SIDES_BUTTON); });
    QMenu* draws = game->addMenu(QStringLiteral("&Draw rules"));
    MirrorCheck(draws, QStringLiteral("&Threefold repetition"), &ChessApp::repetitionDrawCheck_, ID_DRAW_REPETITION_CHECK);
    MirrorCheck(draws, QStringLiteral("&50-move rule"), &ChessApp::fiftyMoveDrawCheck_, ID_DRAW_FIFTY_MOVES_CHECK);
    MirrorCheck(draws, QStringLiteral("&Insufficient material"), &ChessApp::materialDrawCheck_, ID_DRAW_MATERIAL_CHECK);
    game->addSeparator();
    game->addAction(nextPuzzleAction_);
    game->addAction(puzzleHintAction_);
    game->addAction(solutionAction_);
    game->addSeparator();
    game->addAction(firstAction_);
    game->addAction(prevAction_);
    game->addAction(nextAction_);
    game->addAction(lastAction_);

    QMenu* engine = menuBar()->addMenu(QStringLiteral("&Engine"));
    engine->addAction(pauseAction_);
    engine->addSeparator();
    MirrorCheck(engine, QStringLiteral("&Analyze"), &ChessApp::evaluateMovesCheck_, ID_EVALUATE_MOVES_CHECK)
        ->setShortcut(QKeySequence(QStringLiteral("Ctrl+R")));
    MirrorCheck(engine, QStringLiteral("&Game history"), &ChessApp::fullContinuousAnalysisCheck_, ID_FULL_CONTINUOUS_ANALYSIS_CHECK);
    MirrorCheck(engine, QStringLiteral("&Hints"), &ChessApp::hintsCheck_, ID_HINTS_CHECK);
    engine->addSeparator();
    engine->addAction(QStringLiteral("&Human time settings…"), this, [this]() { app_.ShowHumanTimeOptionsPopup(); });
    engine->addAction(QStringLiteral("&Instant reply settings…"), this, [this]() { app_.ShowInstantReplyOptionsPopup(); });
    engine->addSeparator();
    engine->addAction(QStringLiteral("Open engine &log"), this, []() {
        QDesktopServices::openUrl(QUrl::fromLocalFile(QDir::current().absoluteFilePath(QStringLiteral("DirectXChess_stockfish_uci.log"))));
    });

    QMenu* view = menuBar()->addMenu(QStringLiteral("&View"));
    QMenu* pieces = view->addMenu(QStringLiteral("&Piece set"));
    pieceSetGroup_ = new QActionGroup(this);
    for (const QString& set : PieceSet::AvailableSets())
    {
        QAction* action = pieces->addAction(set);
        action->setCheckable(true);
        action->setData(set);
        pieceSetGroup_->addAction(action);
        connect(action, &QAction::triggered, this, [this, set]() {
            board_->Pieces().SetSet(set);
            board_->update();
            analysis_->update();
            Settings().setValue(QStringLiteral("view/pieceSet"), set);
        });
    }
    QMenu* themes = view->addMenu(QStringLiteral("&Board colours"));
    boardThemeGroup_ = new QActionGroup(this);
    for (const theme::BoardTheme& entry : theme::BoardThemes())
    {
        const QString id = QLatin1String(entry.id);
        QAction* action = themes->addAction(QLatin1String(entry.name));
        action->setCheckable(true);
        action->setData(id);
        boardThemeGroup_->addAction(action);
        connect(action, &QAction::triggered, this, [this, id]() {
            board_->SetBoardTheme(id);
            Settings().setValue(QStringLiteral("view/boardTheme"), id);
        });
    }
    view->addAction(coordinatesAction_);
    view->addAction(evalBarAction_);
    view->addAction(animationsAction_);
    view->addAction(smoothEvalAction_);
    view->addAction(soundAction_);
    view->addSeparator();
    view->addAction(setupDock_->toggleViewAction());
    view->addAction(analysisDock_->toggleViewAction());
    view->addAction(consoleDock_->toggleViewAction());
    view->addSeparator();
    view->addAction(QStringLiteral("&Reset layout"), this, [this]() {
        if (!defaultState_.isEmpty())
            restoreState(defaultState_);
        setupDock_->show();
        analysisDock_->show();
        consoleDock_->hide();
    });

    QMenu* help = menuBar()->addMenu(QStringLiteral("&Help"));
    help->addAction(QStringLiteral("&Keyboard shortcuts"), this, [this]() {
        QMessageBox::information(this, QStringLiteral("Keyboard shortcuts"), QStringLiteral(
            "Left / Right\tPrevious / next move\n"
            "Home / End\tFirst / last move\n"
            "Mouse wheel\tStep through moves over the board\n"
            "F\t\tFlip board\n"
            "Esc\t\tLeave a what-if line / cancel selection\n"
            "Ctrl+N\t\tNew game, or the next puzzle\n"
            "Ctrl+O / Ctrl+S\tOpen / save PGN\n"
            "Ctrl+1 to Ctrl+7\tSelect a mode, in the order of the Mode box\n"
            "H\t\tHints on / off, or a hint for the puzzle\n"
            "Ctrl+.\t\tStop / resume the engines\n"
            "Ctrl+R\t\tAnalyze: classify moves and compute accuracy\n"
            "Ctrl+M\t\tSound on / off"));
    });
    help->addAction(QStringLiteral("&About DirectXChess"), this, [this]() {
        QMessageBox::about(this, QStringLiteral("About DirectXChess"), QStringLiteral(
            "<b>DirectXChess</b><br>Chess analysis and engine play with UCI engines.<br><br>"
            "Board and piece styling follows Chesskit; piece sets are listed with their "
            "licences in <i>assets/pieces/LICENSES.md</i>."));
    });
}

void MainWindow::BuildToolBar()
{
    QToolBar* bar = addToolBar(QStringLiteral("Main"));
    bar->setObjectName(QStringLiteral("MainToolBar"));
    bar->setMovable(false);
    bar->setIconSize(QSize(20, 20));
    bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    auto add = [&](const QString& iconName, const QString& text, std::function<void()> handler, const QString& tip = QString()) {
        QAction* action = bar->addAction(MakeIcon(iconName), text);
        action->setToolTip(tip.isEmpty() ? text : tip);
        connect(action, &QAction::triggered, this, [handler]() { handler(); });
        return action;
    };

    add(QStringLiteral("new"), QStringLiteral("New"), [this]() { NewGame(); }, QStringLiteral("New game (Ctrl+N)"));
    add(QStringLiteral("open"), QStringLiteral("Open"), [this]() { Command(ID_LOAD_PGN_BUTTON); }, QStringLiteral("Open PGN (Ctrl+O)"));
    add(QStringLiteral("paste"), QStringLiteral("Paste"), [this]() { Command(ID_PASTE_PGN_BUTTON); }, QStringLiteral("Paste PGN or FEN from the clipboard"));
    add(QStringLiteral("copy"), QStringLiteral("Copy"), [this]() { Command(ID_COPY_PGN_BUTTON); }, QStringLiteral("Copy the game as PGN"));
    add(QStringLiteral("save"), QStringLiteral("Save"), [this]() { Command(ID_SAVE_PGN_BUTTON); }, QStringLiteral("Save PGN (Ctrl+S)"));
    bar->addSeparator();

    bar->addAction(pauseAction_);
    bar->addSeparator();
    QAction* gif = add(QStringLiteral("gif"), QStringLiteral("GIF"), [this]() { Command(ID_EXPORT_GIF_BUTTON); }, QStringLiteral("Export the game as an animated GIF"));
    QAction* mp4 = add(QStringLiteral("video"), QStringLiteral("MP4"), [this]() { Command(ID_EXPORT_MP4_BUTTON); }, QStringLiteral("Export the game as an MP4 video"));
    for (QAction* exportAction : { gif, mp4 })
    {
        if (auto* button = qobject_cast<QToolButton*>(bar->widgetForAction(exportAction)))
        {
            auto* menu = new QMenu(button);
            const bool isGif = exportAction == gif;
            menu->addAction(QStringLiteral("Export…"), this, [this, isGif]() { Command(isGif ? ID_EXPORT_GIF_BUTTON : ID_EXPORT_MP4_BUTTON); });
            menu->addAction(QStringLiteral("Settings…"), this, [this, isGif]() {
                if (isGif)
                    app_.ShowGifExportOptionsPopup();
                else
                    app_.ShowMp4ExportOptionsPopup();
            });
            button->setMenu(menu);
            button->setPopupMode(QToolButton::MenuButtonPopup);
        }
    }

    auto* spacer = new QWidget(bar);
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    bar->addWidget(spacer);
    bar->addAction(soundAction_);
}

void MainWindow::BuildStatusBar()
{
    statusLabel_ = new QLabel(this);
    statusLabel_->setProperty("primary", true);
    engineLabel_ = new QLabel(this);
    engineLabel_->setMinimumWidth(120);
    engineLabel_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    engineLabel_->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    statusBar()->addWidget(statusLabel_);
    statusBar()->addWidget(engineLabel_, 1);
    statusBar()->setSizeGripEnabled(true);
}

bool MainWindow::Start()
{
    ChessApp::ControlHosts hosts;
    hosts.modePicker = modePicker_;
    hosts.setupTabs = setupTabs_;
    hosts.firstMove = firstAction_;
    hosts.previousMove = prevAction_;
    hosts.nextMove = nextAction_;
    hosts.lastMove = lastAction_;
    if (FAILED(app_.Initialize(this, hosts)))
        return false;

    RestoreUiState();
    show();
    theme::ApplyDarkTitleBar(this);
    app_.StartRuntime();
    Refresh();
    return true;
}

void MainWindow::RestoreUiState()
{
    QSettings& settings = Settings();
    defaultState_ = saveState();

    const QString set = settings.value(QStringLiteral("view/pieceSet"), PieceSet::DefaultSet()).toString();
    board_->Pieces().SetSet(set);
    const QString themeId = settings.value(QStringLiteral("view/boardTheme"), QStringLiteral("brown")).toString();
    board_->SetBoardTheme(themeId);
    coordinatesAction_->setChecked(settings.value(QStringLiteral("view/coordinates"), true).toBool());
    evalBarAction_->setChecked(settings.value(QStringLiteral("view/evalBar"), true).toBool());
    for (const auto& [key, check] : SavedChecks())
        UiSetChecked(check, settings.value(key, UiIsChecked(check)).toBool());
    app_.UpdateControlEnabledState();
    analysis_->Puzzles().SetSettings(settings.value(QStringLiteral("puzzles/rating"), 1500).toInt(),
        settings.value(QStringLiteral("puzzles/kind"), 0).toInt());
    for (QAction* action : pieceSetGroup_->actions())
        action->setChecked(action->data().toString() == board_->Pieces().CurrentSet());
    for (QAction* action : boardThemeGroup_->actions())
        action->setChecked(action->data().toString() == board_->BoardThemeId());

    if (!restoreGeometry(settings.value(QStringLiteral("window/geometry")).toByteArray()))
    {
        const QRect available = screen() ? screen()->availableGeometry() : QRect(0, 0, 1600, 1000);
        resize(std::min(1680, available.width() - 40), std::min(1000, available.height() - 40));
        move(available.center() - rect().center());
    }
    restoreState(settings.value(QStringLiteral("window/state")).toByteArray());
}

void MainWindow::SaveUiState()
{
    QSettings& settings = Settings();
    settings.setValue(QStringLiteral("window/geometry"), saveGeometry());
    settings.setValue(QStringLiteral("window/state"), saveState());
    settings.setValue(QStringLiteral("view/pieceSet"), board_->Pieces().CurrentSet());
    settings.setValue(QStringLiteral("view/boardTheme"), board_->BoardThemeId());
    settings.setValue(QStringLiteral("view/coordinates"), coordinatesAction_->isChecked());
    settings.setValue(QStringLiteral("view/evalBar"), evalBarAction_->isChecked());
    for (const auto& [key, check] : SavedChecks())
        settings.setValue(key, UiIsChecked(check));
    settings.setValue(QStringLiteral("puzzles/rating"), analysis_->Puzzles().Rating());
    settings.setValue(QStringLiteral("puzzles/kind"), analysis_->Puzzles().Kind());
    settings.sync();
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    SaveUiState();
    event->accept();
    // Engines and worker threads are torn down hard; this does not return.
    app_.ForceTerminateEverythingNow();
}

HWND MainWindow::MainWindowHandle()
{
    return reinterpret_cast<HWND>(winId());
}

AppView::BoardLook MainWindow::CurrentBoardLook()
{
    return BoardLook{ board_->Pieces(), board_->Icons(), board_->LightSquare(), board_->DarkSquare(), board_->ShowCoordinates() };
}

QPoint MainWindow::BoardPointToGlobal(int x, int y)
{
    return board_->mapToGlobal(QPoint(x, y));
}

void MainWindow::ScheduleRefresh()
{
    if (refreshQueued_.exchange(true))
        return;
    QMetaObject::invokeMethod(this, [this]() { Refresh(); }, Qt::QueuedConnection);
}

void MainWindow::Refresh()
{
    refreshQueued_.store(false);
    board_->update();
    analysis_->Refresh();

    const QString status = ToQString(app_.statusText_);
    if (statusLabel_->text() != status)
        statusLabel_->setText(status);
    const QString engine = ToQString(app_.engineStatusText_);
    if (engineLabel_->toolTip() != engine)
    {
        engineLabel_->setToolTip(engine);
        engineLabel_->setText(engineLabel_->fontMetrics().elidedText(engine, Qt::ElideRight, std::max(120, engineLabel_->width() - 12)));
    }

    const QString dockTitle = app_.appMode_ == AppMode::Puzzles ? QStringLiteral("Puzzle") : QStringLiteral("Analysis");
    if (analysisDock_->windowTitle() != dockTitle)
        analysisDock_->setWindowTitle(dockTitle);

    const QString title = QStringLiteral("DirectXChess  —  ") + ModeName(app_.appMode_);
    if (windowTitle() != title)
        setWindowTitle(title);

    SyncActions();
}

void MainWindow::SyncActions()
{
    const auto setChecked = [](QAction* action, bool checked) {
        if (action->isChecked() != checked)
        {
            const QSignalBlocker blocker(action);
            action->setChecked(checked);
        }
    };
    for (const MirroredCheck& entry : mirroredChecks_)
    {
        setChecked(entry.action, UiIsChecked(app_.*entry.check));
        entry.action->setEnabled(UiIsEnabled(app_.*entry.check));
    }
    if (const bool paused = app_.enginesPaused_; paused != pauseAction_->property("paused").toBool() || pauseAction_->toolTip().isEmpty() || pauseAction_->iconText().isEmpty())
    {
        pauseAction_->setProperty("paused", paused);
        pauseAction_->setIcon(MakeIcon(paused ? QStringLiteral("next") : QStringLiteral("stop")));
        pauseAction_->setText(paused ? QStringLiteral("Resume") : QStringLiteral("Stop"));
        pauseAction_->setToolTip(paused ? QStringLiteral("Let the engines continue (Ctrl+.)") : QStringLiteral("Stop the engines (Ctrl+.)"));
    }
    setChecked(soundAction_, app_.soundsEnabled_);
    soundAction_->setIcon(MakeIcon(app_.soundsEnabled_ ? QStringLiteral("sound") : QStringLiteral("mute")));
    setChecked(animationsAction_, app_.pieceAnimationsEnabled_);
    setChecked(smoothEvalAction_, app_.smoothEvalEnabled_);

    for (QAction* action : { nextPuzzleAction_, puzzleHintAction_, solutionAction_ })
        action->setEnabled(app_.appMode_ == AppMode::Puzzles);
}
