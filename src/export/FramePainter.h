#pragma once

// Paints the pictures of a GIF or MP4 export in the look of the app's window.

#include "export/ExportFrame.h"
#include "gui/PieceSet.h"

class FramePainter
{
public:
    enum class Layout
    {
        Board,    // the board with the verdict below it
        Wide,     // panels next to the board
        Tall      // 9:16, panels below the board
    };

    FramePainter(ExportScene scene, PieceSet& pieces, QualityIcons& icons, Layout layout, const QSize& size);

    QSize Size() const { return size_; }
    // An image in Format_RGB32. Can be called on any thread.
    QImage Paint(const ExportFrame& frame) const;
    QRectF BoardInPixels() const;

private:
    qreal Snap(qreal value) const { return std::round(value * scale_) / scale_; }
    qreal BoardSize(qreal wanted) const;
    void PlaceBoard(qreal left, qreal top, qreal size);
    void PlaceBoardOnly();
    void PlaceWide();
    void PlaceTall();
    qreal NotesHeight(int rows, bool title) const;

    void PaintBoard(QPainter& painter, const ExportFrame& frame) const;
    void PaintPanels(QPainter& painter, const ExportFrame& frame) const;
    void PaintCounts(QPainter& painter, const ExportFrame& frame) const;
    void PaintReviewGrid(QPainter& painter, const ExportFrame& frame) const;
    void PaintMoveList(QPainter& painter, const ExportFrame& frame) const;
    void PaintMoveStrip(QPainter& painter, const ExportFrame& frame) const;
    void PaintNotes(QPainter& painter, const ExportFrame& frame) const;
    void PaintPrompt(QPainter& painter, const ExportFrame& frame) const;
    void PaintResult(QPainter& painter, const ExportFrame& frame) const;
    void PaintIntro(QPainter& painter, const ExportFrame& frame) const;
    std::array<std::array<int, 2>, kMoveQualityCount> CountQualities(int moves) const;

    ExportScene scene_;
    PieceSet& pieces_;
    QualityIcons& icons_;
    Layout layout_;
    QSize size_;
    qreal scale_ = 1.0;           // output pixels per on-screen pixel

    // Where everything goes, in on-screen pixels. Empty means not shown.
    QRectF evalBar_;
    QRectF board_;
    QRectF topHeader_;
    QRectF bottomHeader_;
    QRectF info_;
    QRectF verdict_;
    QRectF whiteAccuracy_;
    QRectF blackAccuracy_;
    QRectF reviewGrid_;
    QRectF graph_;
    QRectF counts_;
    QRectF moveList_;
    QRectF moveStrip_;
    QRectF notes_;
    bool notesTitle_ = true;
    int lineRows_ = 0;
};
