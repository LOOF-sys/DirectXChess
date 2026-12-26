#pragma once

// Right-hand analysis panel: engine lines, the "why" note for brilliant moves
// and blunders, the move list, the game review summary and the evaluation
// graph. Every widget paints from ChessApp snapshots on Refresh().

#include "Common.h"
#include "app/ViewTypes.h"
#include "gui/PieceSet.h"

class ChessApp;
class PuzzlePanel;
class QTabWidget;

class EngineLinesWidget : public QWidget
{
    Q_OBJECT
public:
    EngineLinesWidget(ChessApp& app, QWidget* parent = nullptr);
    void Refresh();
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    struct Hit { QRectF rect; int line; int moveCount; };
    ChessApp& app_;
    AnalysisLinesView view_;
    std::vector<Hit> hits_;
    int hovered_ = -1;
    int lineSlots_ = 1;
};

// "29... g5 is okay. Best was Be6+." with the icon of the classification.
class MoveVerdictWidget : public QWidget
{
    Q_OBJECT
public:
    MoveVerdictWidget(ChessApp& app, QualityIcons& icons, QWidget* parent = nullptr);
    void Refresh();
    QSize sizeHint() const override { return QSize(320, 34); }

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    ChessApp& app_;
    QualityIcons& icons_;
    MoveVerdictView view_;
};

// The moves of a what-if line, each with its classification. They wrap over
// several rows and can be clicked.
class VariationLineWidget : public QWidget
{
    Q_OBJECT
public:
    VariationLineWidget(ChessApp& app, QualityIcons& icons, QWidget* parent = nullptr);
    void Refresh();
    QSize sizeHint() const override { return QSize(320, heightForWidth(std::max(200, width()))); }
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override { return Layout(width, nullptr); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    struct Chip { QRectF rect; QString text; int ply; };
    int Layout(int width, std::vector<Chip>* chips) const;
    ChessApp& app_;
    QualityIcons& icons_;
    std::vector<Chip> chips_;
    size_t shownMoves_ = 0;
    int hovered_ = -1;
};

class WhyBoxWidget : public QWidget
{
    Q_OBJECT
public:
    WhyBoxWidget(ChessApp& app, QualityIcons& icons, QWidget* parent = nullptr);
    void Refresh();
    QSize sizeHint() const override;
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    struct Hit { QRectF rect; size_t token; };
    ChessApp& app_;
    QualityIcons& icons_;
    WhyBoxView view_;
    std::vector<Hit> hits_;
    int hovered_ = -1;
};

class MoveListWidget : public QWidget
{
    Q_OBJECT
public:
    MoveListWidget(ChessApp& app, QualityIcons& icons, QWidget* parent = nullptr);
    void Refresh();
    int ActiveRowTop() const;
    QSize sizeHint() const override;

Q_SIGNALS:
    void activeRowChanged(int top, int bottom);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    struct Cell { QRectF rect; int ply; };
    ChessApp& app_;
    QualityIcons& icons_;
    std::vector<Cell> cells_;
    int rowCount_ = 0;
    int hoveredPly_ = -1;
    int lastActivePly_ = -2;
    size_t lastHistorySize_ = 0;
};

class ReviewWidget : public QWidget
{
    Q_OBJECT
public:
    ReviewWidget(ChessApp& app, QualityIcons& icons, QWidget* parent = nullptr);
    void Refresh();
    QSize sizeHint() const override { return QSize(320, 420); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    struct Hit { QRectF rect; MoveQualityKind kind; PieceColor side; int direction; };
    ChessApp& app_;
    QualityIcons& icons_;
    std::vector<Hit> hits_;
    int hovered_ = -1;
};

class EvalGraphWidget : public QWidget
{
    Q_OBJECT
public:
    explicit EvalGraphWidget(ChessApp& app, QWidget* parent = nullptr);
    void Refresh();
    QSize sizeHint() const override { return QSize(320, 180); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QRectF GraphRect() const;
    int PlyAt(qreal x) const;
    void JumpToPly(int ply);
    ChessApp& app_;
    int hoverPly_ = -1;
};

class ConsoleWidget : public QPlainTextEdit
{
    Q_OBJECT
public:
    explicit ConsoleWidget(QWidget* parent = nullptr);
    void RefreshFromLog();

private:
    size_t lastCount_ = 0;
    std::string lastLine_;
};

class AnalysisPanel : public QWidget
{
    Q_OBJECT
public:
    AnalysisPanel(ChessApp& app, QualityIcons& icons, QWidget* parent = nullptr);
    void Refresh();
    PuzzlePanel& Puzzles() { return *puzzles_; }

private:
    ChessApp& app_;
    PuzzlePanel* puzzles_ = nullptr;
    QLabel* openingLabel_ = nullptr;
    MoveVerdictWidget* verdict_ = nullptr;
    VariationLineWidget* variation_ = nullptr;
    EngineLinesWidget* lines_ = nullptr;
    WhyBoxWidget* why_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    QScrollArea* moveScroll_ = nullptr;
    MoveListWidget* moves_ = nullptr;
    ReviewWidget* review_ = nullptr;
    EvalGraphWidget* graph_ = nullptr;
    QLabel* metadataLabel_ = nullptr;
};
