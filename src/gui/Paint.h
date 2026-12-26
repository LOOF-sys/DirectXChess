#pragma once

// Painting shared by the window and by the GIF and MP4 export, so that both
// always look the same.
//
// All measures are on-screen pixels. A video paints the same things larger by
// scaling the painter. Nothing here touches the game or a widget, and every
// function can be called on any thread.

#include "Common.h"
#include "app/AppTypes.h"
#include "app/ViewTypes.h"
#include "gui/PieceSet.h"
#include "gui/UiControls.h"

namespace paint
{
    inline const QColor kWhiteSide(0xF5, 0xF5, 0xF5);
    inline const QColor kBlackSide(0x42, 0x42, 0x42);

    // --- text ---

    // The painter's current font in another size; family and hints stay.
    void SetFont(QPainter& painter, int pixelSize, int weight = QFont::Normal);
    qreal TextWidth(const QPainter& painter, const QString& text);
    // One line; what does not fit is cut off with an ellipsis.
    void Text(QPainter& painter, const QRectF& rect, const QString& text, const QColor& color,
        int alignment = Qt::AlignLeft | Qt::AlignVCenter, Qt::TextElideMode elide = Qt::ElideRight);

    // --- panels ---

    void Card(QPainter& painter, const QRectF& rect, const QColor& fill, const QColor& border);
    void Card(QPainter& painter, const QRectF& rect);
    void ScoreChip(QPainter& painter, const QRectF& rect, const QString& text, bool whiteBetter);
    void QualityIcon(QPainter& painter, QualityIcons& icons, const QRectF& rect, MoveQualityKind kind, bool topMove);

    // The verdict on a move, "29... g5 is okay. Best was Be6+."
    void MoveVerdict(QPainter& painter, QualityIcons& icons, const QRectF& rect, const MoveVerdictView& view);

    // One engine line. `tokens` receives where each move was painted.
    void EngineLine(QPainter& painter, const QRectF& row, const AnalysisLinesView& view, const AnalysisLineView& line,
        std::vector<QRectF>* tokens = nullptr, int hoveredMove = -1);

    // Why a move is brilliant or a blunder. Wraps over several lines; what does
    // not fit into the height is cut off. `tokens` receives where each clickable
    // move was painted, in the order of the tokens of the view.
    inline constexpr qreal kWhyBoxTwoLines = 56.0;
    qreal WhyBoxHeight(const QFont& font, qreal width, const WhyBoxView& view);
    void WhyBox(QPainter& painter, QualityIcons& icons, const QRectF& rect, const WhyBoxView& view,
        std::vector<QRectF>* tokens = nullptr, int hoveredToken = -1);

    // The small circle that stands for a player.
    void SideDot(QPainter& painter, const QRectF& circle, bool white);
    void AccuracyCard(QPainter& painter, const QRectF& rect, bool white, const QString& title, int moves, double accuracy, int elo);

    // points[0] is the start position. `total` is how many moves the full width
    // stands for, which may be more than there are points.
    void EvalGraph(QPainter& painter, const QRectF& rect, const std::vector<EvalGraphPoint>& points, int total, int active, int hovered = -1);

    // --- the board ---

    QRectF Square(const QRectF& board, int row, int col, bool blackBelow);
    QPainterPath BoardOutline(const QRectF& board);
    void BoardShadow(QPainter& painter, const QRectF& board);
    void Squares(QPainter& painter, const QRectF& board, const QColor& light, const QColor& dark);
    void Coordinates(QPainter& painter, const QRectF& board, const QColor& light, const QColor& dark, bool blackBelow);
    // Colour of the squares of the last move: the classification, else yellow.
    QColor LastMoveColor(MoveQualityKind kind);
    void CheckGlow(QPainter& painter, const QRectF& square);
    void Arrow(QPainter& painter, const QPointF& from, const QPointF& to, qreal squareSize, const QColor& color);
    void MoveBadge(QPainter& painter, QualityIcons& icons, const QRectF& board, const QRectF& square, MoveQualityKind kind, bool topMove);

    // A short notice across the top of the board.
    void Banner(QPainter& painter, const QRectF& board, const QString& text);

    void EvalBar(QPainter& painter, const QRectF& bar, const EvalBarView& view, bool blackBelow);
    void PlayerHeader(QPainter& painter, PieceSet& pieces, const QRectF& rect, const PlayerHeaderView& view);
    void Avatar(QPainter& painter, const QRectF& circle, const QString& name, bool white);
}
