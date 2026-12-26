#pragma once

// Top-level window: menus, toolbar, the board in the centre, the setup panel
// (left dock), the analysis panel (right dock), the engine console (bottom
// dock) and the status bar. It implements AppView for ChessApp.

#include "Common.h"
#include "app/AppView.h"
#include "app/AppTypes.h"

#include <QtWidgets/QMainWindow>

class ChessApp;
class BoardView;
class AnalysisPanel;
class ConsoleWidget;
class QActionGroup;
class QMenu;
class QDockWidget;
class QTabWidget;

class MainWindow : public QMainWindow, public AppView
{
    Q_OBJECT

public:
    explicit MainWindow(ChessApp& app);
    ~MainWindow() override;

    // Initializes ChessApp against this window and shows it.
    bool Start();

    // AppView
    void ScheduleRefresh() override;
    QWidget* DialogParent() override { return this; }
    HWND MainWindowHandle() override;
    QPoint BoardPointToGlobal(int x, int y) override;
    BoardLook CurrentBoardLook() override;

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void BuildCentralArea();
    void BuildDocks();
    void BuildActions();
    void BuildMenus();
    void BuildToolBar();
    void BuildStatusBar();
    void Refresh();
    void SyncActions();
    QAction* MirrorCheck(QMenu* menu, const QString& text, QWidget* ChessApp::* check, int id);
    std::vector<std::pair<QString, QWidget*>> SavedChecks() const;
    void Command(int id);
    void NewGame();
    void SaveUiState();
    void RestoreUiState();
    QSettings& Settings();

    ChessApp& app_;
    BoardView* board_ = nullptr;
    QWidget* navBar_ = nullptr;
    AnalysisPanel* analysis_ = nullptr;
    QWidget* modePicker_ = nullptr;
    QTabWidget* setupTabs_ = nullptr;
    QDockWidget* setupDock_ = nullptr;
    QDockWidget* analysisDock_ = nullptr;
    QDockWidget* consoleDock_ = nullptr;
    ConsoleWidget* console_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QLabel* engineLabel_ = nullptr;
    QTimer consoleTimer_;
    std::atomic<bool> refreshQueued_{ false };
    std::unique_ptr<QSettings> settings_;
    QByteArray defaultState_;

    struct MirroredCheck
    {
        QAction* action;
        QWidget* ChessApp::* check;
    };
    std::vector<MirroredCheck> mirroredChecks_;
    QAction* flipAction_ = nullptr;
    QAction* nextPuzzleAction_ = nullptr;
    QAction* puzzleHintAction_ = nullptr;
    QAction* solutionAction_ = nullptr;
    QAction* pauseAction_ = nullptr;
    QAction* soundAction_ = nullptr;
    QAction* animationsAction_ = nullptr;
    QAction* smoothEvalAction_ = nullptr;
    QAction* coordinatesAction_ = nullptr;
    QAction* evalBarAction_ = nullptr;
    QAction* firstAction_ = nullptr;
    QAction* prevAction_ = nullptr;
    QAction* nextAction_ = nullptr;
    QAction* lastAction_ = nullptr;
    QActionGroup* pieceSetGroup_ = nullptr;
    QActionGroup* boardThemeGroup_ = nullptr;
};
