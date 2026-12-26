#pragma once

// The puzzle controls and the task card, shown above the move list in puzzle
// mode. It paints from ChessApp::CurrentPuzzlePanelView() on Refresh().

#include "Common.h"
#include "app/ViewTypes.h"

#include <QtWidgets/QFrame>
#include <QtWidgets/QProgressBar>

class ChessApp;

class PuzzlePanel : public QWidget
{
    Q_OBJECT
public:
    explicit PuzzlePanel(ChessApp& app, QWidget* parent = nullptr);
    void Refresh();

    int Rating() const { return rating_->value(); }
    int Kind() const { return kind_->currentIndex(); }
    void SetSettings(int rating, int kind);
    // Takes over a rating that was typed but not confirmed yet.
    void CommitSettings() { rating_->interpretText(); }
    void AskForPuzzle();

private:
    void BuildSettings(QVBoxLayout* layout);
    void BuildTask(QVBoxLayout* layout);
    void BuildExplanation(QVBoxLayout* layout);
    void ApplySettings();

    ChessApp& app_;
    QSpinBox* rating_ = nullptr;
    QComboBox* kind_ = nullptr;
    QPushButton* next_ = nullptr;

    QWidget* sideRow_ = nullptr;
    QLabel* sideDot_ = nullptr;
    QLabel* side_ = nullptr;
    QLabel* estimate_ = nullptr;
    QLabel* headline_ = nullptr;
    QLabel* task_ = nullptr;
    QLabel* progress_ = nullptr;
    QProgressBar* busy_ = nullptr;
    QLabel* praise_ = nullptr;
    QLabel* correction_ = nullptr;
    QPushButton* hint_ = nullptr;
    QPushButton* solution_ = nullptr;
    QPushButton* retry_ = nullptr;
    QPushButton* analyze_ = nullptr;
    QPushButton* stop_ = nullptr;
    QLabel* score_ = nullptr;

    QScrollArea* explanation_ = nullptr;
    QLabel* themes_ = nullptr;
    QLabel* notes_ = nullptr;
};
