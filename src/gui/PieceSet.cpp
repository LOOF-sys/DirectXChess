#include "gui/PieceSet.h"

#include "gui/Theme.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtSvg/QSvgRenderer>

QString AssetDirectory()
{
    return QCoreApplication::applicationDirPath() + QStringLiteral("/assets");
}

namespace
{
    QString LegacyPngName(const Piece& piece)
    {
        QString color = piece.color == PieceColor::Black ? QStringLiteral("black") : QStringLiteral("white");
        QString type;
        switch (piece.type)
        {
        case PieceType::King: type = QStringLiteral("king"); break;
        case PieceType::Queen: type = QStringLiteral("queen"); break;
        case PieceType::Rook: type = QStringLiteral("rook"); break;
        case PieceType::Bishop: type = QStringLiteral("bishop"); break;
        case PieceType::Knight: type = QStringLiteral("knight"); break;
        case PieceType::Pawn: type = QStringLiteral("pawn"); break;
        default: return QString();
        }
        return color + QLatin1Char('_') + type + QStringLiteral(".png");
    }

    QChar GlyphFor(const Piece& piece)
    {
        static const ushort white[] = { 0x2654, 0x2655, 0x2656, 0x2657, 0x2658, 0x2659 };
        static const ushort black[] = { 0x265A, 0x265B, 0x265C, 0x265D, 0x265E, 0x265F };
        int index = 0;
        switch (piece.type)
        {
        case PieceType::King: index = 0; break;
        case PieceType::Queen: index = 1; break;
        case PieceType::Rook: index = 2; break;
        case PieceType::Bishop: index = 3; break;
        case PieceType::Knight: index = 4; break;
        default: index = 5; break;
        }
        return QChar(piece.color == PieceColor::Black ? black[index] : white[index]);
    }
}

PieceSet::PieceSet()
{
    SetSet(DefaultSet());
}

PieceSet::~PieceSet()
{
    qDeleteAll(renderers_);
}

QStringList PieceSet::AvailableSets()
{
    QStringList sets;
    const QDir dir(AssetDirectory() + QStringLiteral("/pieces"));
    for (const QFileInfo& entry : dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
    {
        if (QFileInfo::exists(entry.absoluteFilePath() + QStringLiteral("/wK.svg")))
            sets << entry.fileName();
    }
    return sets;
}

void PieceSet::SetSet(const QString& name)
{
    QString chosen = name;
    if (!QFileInfo::exists(AssetDirectory() + QStringLiteral("/pieces/") + chosen + QStringLiteral("/wK.svg")))
    {
        const QStringList sets = AvailableSets();
        if (sets.contains(DefaultSet()))
            chosen = DefaultSet();
        else if (!sets.isEmpty())
            chosen = sets.front();
    }
    const std::lock_guard<std::mutex> lock(mutex_);
    if (chosen == setName_)
        return;

    setName_ = chosen;
    qDeleteAll(renderers_);
    renderers_.clear();
    cache_.clear();
}

QString PieceSet::PieceCode(const Piece& piece)
{
    QString code(piece.color == PieceColor::Black ? QLatin1Char('b') : QLatin1Char('w'));
    switch (piece.type)
    {
    case PieceType::King: code += QLatin1Char('K'); break;
    case PieceType::Queen: code += QLatin1Char('Q'); break;
    case PieceType::Rook: code += QLatin1Char('R'); break;
    case PieceType::Bishop: code += QLatin1Char('B'); break;
    case PieceType::Knight: code += QLatin1Char('N'); break;
    case PieceType::Pawn: code += QLatin1Char('P'); break;
    default: return QString();
    }
    return code;
}

QSvgRenderer* PieceSet::Renderer(const QString& code)
{
    auto it = renderers_.find(code);
    if (it != renderers_.end())
        return it.value();

    QSvgRenderer* renderer = nullptr;
    const QString path = AssetDirectory() + QStringLiteral("/pieces/") + setName_ + QLatin1Char('/') + code + QStringLiteral(".svg");
    if (QFileInfo::exists(path))
    {
        renderer = new QSvgRenderer(path);
        if (!renderer->isValid())
        {
            delete renderer;
            renderer = nullptr;
        }
    }
    renderers_.insert(code, renderer);
    return renderer;
}

QImage PieceSet::Image(const Piece& piece, int pixelSize)
{
    const QString code = PieceCode(piece);
    if (code.isEmpty() || pixelSize <= 0)
        return QImage();

    const std::lock_guard<std::mutex> lock(mutex_);
    const QString key = code + QLatin1Char('@') + QString::number(pixelSize);
    const auto cached = cache_.constFind(key);
    if (cached != cache_.constEnd())
        return cached.value();

    QImage image(pixelSize, pixelSize, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        const QRectF target(0, 0, pixelSize, pixelSize);
        if (QSvgRenderer* renderer = Renderer(code))
        {
            renderer->render(&painter, target);
        }
        else if (const QImage png(AssetDirectory() + QStringLiteral("/pieces/") + LegacyPngName(piece)); !png.isNull())
        {
            painter.drawImage(target, png.scaled(pixelSize, pixelSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
        }
        else
        {
            QFont font(QStringLiteral("Segoe UI Symbol"));
            font.setPixelSize(std::max(1, qRound(pixelSize * 0.8)));
            painter.setFont(font);
            painter.setPen(piece.color == PieceColor::Black ? QColor(0x11, 0x11, 0x11) : QColor(0xFA, 0xFA, 0xFA));
            painter.drawText(target, Qt::AlignCenter, QString(GlyphFor(piece)));
        }
    }
    cache_.insert(key, image);
    return image;
}

namespace
{
    // How many device pixels one unit of the painter covers.
    qreal PixelScale(const QPainter& painter)
    {
        const QTransform transform = painter.deviceTransform();
        return std::max<qreal>(0.01, std::hypot(transform.m11(), transform.m12()));
    }

    void DrawImage(QPainter& painter, const QRectF& rect, const QImage& image, qreal opacity)
    {
        const qreal before = painter.opacity();
        painter.setOpacity(before * opacity);
        painter.drawImage(rect, image);
        painter.setOpacity(before);
    }
}

void PieceSet::Draw(QPainter& painter, const Piece& piece, const QRectF& rect, qreal opacity)
{
    if (piece.type == PieceType::None || rect.width() <= 0.0)
        return;
    const QImage image = Image(piece, std::max(1, qRound(rect.width() * PixelScale(painter))));
    if (!image.isNull())
        DrawImage(painter, rect, image, opacity);
}

void PieceSet::Preload()
{
    for (PieceColor color : { PieceColor::White, PieceColor::Black })
    {
        for (PieceType type : { PieceType::King, PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight, PieceType::Pawn })
            Image(Piece{ type, color }, 64);
    }
}

QImage QualityIcons::Icon(const QString& file, int pixelSize)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    const QString key = file + QLatin1Char('@') + QString::number(pixelSize);
    const auto cached = cache_.constFind(key);
    if (cached != cache_.constEnd())
        return cached.value();

    auto source = source_.find(file);
    if (source == source_.end())
        source = source_.insert(file, QImage(AssetDirectory() + QStringLiteral("/icons/") + file));
    QImage scaled;
    if (!source.value().isNull())
    {
        scaled = source.value().scaled(pixelSize, pixelSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
            .convertToFormat(QImage::Format_ARGB32_Premultiplied);
    }
    cache_.insert(key, scaled);
    return scaled;
}

void QualityIcons::Draw(QPainter& painter, const QRectF& rect, MoveQualityKind kind, bool engineTopMove)
{
    const QString file = theme::QualityIconFile(kind, engineTopMove);
    if (file.isEmpty() || rect.width() <= 0.0)
        return;
    const QImage image = Icon(file, std::max(1, qRound(rect.width() * PixelScale(painter))));
    if (!image.isNull())
    {
        DrawImage(painter, rect, image, 1.0);
        return;
    }
    // The picture is missing: a plain dot in the colour of the classification.
    painter.setPen(QPen(QColor(0, 0, 0, 160), 1.0));
    painter.setBrush(theme::QualityColor(kind));
    painter.drawEllipse(rect.adjusted(1.0, 1.0, -1.0, -1.0));
}
