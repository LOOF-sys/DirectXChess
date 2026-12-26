#pragma once

// Renders chess pieces from the SVG piece sets in assets/pieces/<set>/ and
// caches one image per piece and size. Falls back to the PNG pieces and finally
// to Unicode glyphs when a set is missing.
//
// Pieces and icons are kept as QImage behind a lock, because the video export
// paints them on several threads at once.

#include "Common.h"
#include "chess/ChessTypes.h"
#include "app/AppTypes.h"

#include <QtCore/QHash>
#include <QtGui/QImage>

class QSvgRenderer;

class PieceSet
{
public:
    PieceSet();
    ~PieceSet();

    static QStringList AvailableSets();
    static QString DefaultSet() { return QStringLiteral("maestro"); }

    void SetSet(const QString& name);
    const QString& CurrentSet() const { return setName_; }

    // Draws the piece scaled into rect, sharp at any scale of the painter.
    void Draw(QPainter& painter, const Piece& piece, const QRectF& rect, qreal opacity = 1.0);

    // Loads all pieces now, on the calling thread.
    void Preload();

private:
    static QString PieceCode(const Piece& piece);
    QImage Image(const Piece& piece, int pixelSize);
    QSvgRenderer* Renderer(const QString& code);

    std::mutex mutex_;
    QString setName_;
    QHash<QString, QSvgRenderer*> renderers_;
    QHash<QString, QImage> cache_;
};

// Move-classification icons (assets/icons/*.png), cached per size.
class QualityIcons
{
public:
    // Paints nothing for moves without a classification.
    void Draw(QPainter& painter, const QRectF& rect, MoveQualityKind kind, bool engineTopMove);

private:
    QImage Icon(const QString& file, int pixelSize);

    std::mutex mutex_;
    QHash<QString, QImage> source_;
    QHash<QString, QImage> cache_;
};

QString AssetDirectory();
