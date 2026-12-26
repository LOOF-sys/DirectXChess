#pragma once

// The chess board widget: evaluation bar, player headers and the board itself,
// painted with QPainter in the style of Chesskit / react-chessboard.

#include "Common.h"
#include "gui/PieceSet.h"

class ChessApp;

class BoardView : public QWidget
{
    Q_OBJECT

public:
    explicit BoardView(ChessApp& app, QWidget* parent = nullptr);

    PieceSet& Pieces() { return pieces_; }
    QualityIcons& Icons() { return icons_; }

    void SetBoardTheme(const QString& id);
    QString BoardThemeId() const { return boardThemeId_; }
    QColor LightSquare() const { return lightSquare_; }
    QColor DarkSquare() const { return darkSquare_; }
    void SetShowCoordinates(bool show);
    bool ShowCoordinates() const { return showCoordinates_; }
    void SetShowEvalBar(bool show);
    bool ShowEvalBar() const { return showEvalBar_; }

    QSize sizeHint() const override { return QSize(760, 760); }
    QSize minimumSizeHint() const override { return QSize(360, 360); }

Q_SIGNALS:
    void navigateRequested(int direction);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void UpdateGeometry();
    bool BlackBelow() const;
    std::pair<QColor, QColor> SquareColors() const;   // light, dark
    QRectF SquareRectF(int row, int col) const;

    void PaintEvalBar(QPainter& painter);
    void PaintBoard(QPainter& painter);
    void PaintHighlights(QPainter& painter);
    void PaintMoveHints(QPainter& painter);
    void PaintPieces(QPainter& painter);
    void PaintArrows(QPainter& painter);
    void PaintArrow(QPainter& painter, Square from, Square to, const QColor& color);
    void PaintPuzzleHint(QPainter& painter);
    void PaintBadge(QPainter& painter);
    void PaintDraggedPiece(QPainter& painter);
    void PaintPromotionPicker(QPainter& painter);
    void PaintBanner(QPainter& painter);

    ChessApp& app_;
    PieceSet pieces_;
    QualityIcons icons_;
    QString boardThemeId_;
    QColor lightSquare_;
    QColor darkSquare_;
    bool showCoordinates_ = true;
    bool showEvalBar_ = true;

    QRectF boardRect_;
    QRectF evalRect_;
    QRectF topHeaderRect_;
    QRectF bottomHeaderRect_;
    qreal square_ = 0.0;
    int wheelAccumulator_ = 0;
};
