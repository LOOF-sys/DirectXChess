#include "gui/Paint.h"

#include "gui/Theme.h"

#include <QtGui/QRadialGradient>

namespace paint
{
    // -----------------------------------------------------------------------
    // Text
    // -----------------------------------------------------------------------

    void SetFont(QPainter& painter, int pixelSize, int weight)
    {
        QFont font = painter.font();
        font.setPixelSize(std::max(1, pixelSize));
        font.setWeight(weight);
        painter.setFont(font);
    }

    qreal TextWidth(const QPainter& painter, const QString& text)
    {
        return QFontMetricsF(painter.font()).horizontalAdvance(text);
    }

    void Text(QPainter& painter, const QRectF& rect, const QString& text, const QColor& color, int alignment, Qt::TextElideMode elide)
    {
        if (rect.width() <= 0.0 || text.isEmpty())
            return;
        painter.setPen(color);
        // Rounding must not cut off a text that fits exactly.
        painter.drawText(rect, alignment | Qt::TextSingleLine,
            QFontMetricsF(painter.font()).elidedText(text, elide, rect.width() + 0.5));
    }

    // -----------------------------------------------------------------------
    // Panels
    // -----------------------------------------------------------------------

    void Card(QPainter& painter, const QRectF& rect, const QColor& fill, const QColor& border)
    {
        painter.setPen(QPen(border, 1.0));
        painter.setBrush(fill);
        painter.drawRoundedRect(rect.adjusted(0.5, 0.5, -0.5, -0.5), 8.0, 8.0);
    }

    void Card(QPainter& painter, const QRectF& rect)
    {
        Card(painter, rect, theme::kPanel, theme::kBorder);
    }

    void ScoreChip(QPainter& painter, const QRectF& rect, const QString& text, bool whiteBetter)
    {
        painter.setPen(Qt::NoPen);
        painter.setBrush(whiteBetter ? kWhiteSide : kBlackSide);
        painter.drawRoundedRect(rect, 4.0, 4.0);
        Text(painter, rect, text, whiteBetter ? QColor(0x21, 0x21, 0x21) : kWhiteSide, Qt::AlignCenter);
    }

    void QualityIcon(QPainter& painter, QualityIcons& icons, const QRectF& rect, MoveQualityKind kind, bool topMove)
    {
        icons.Draw(painter, rect, kind, topMove);
    }

    void MoveVerdict(QPainter& painter, QualityIcons& icons, const QRectF& rect, const MoveVerdictView& view)
    {
        Card(painter, rect);
        qreal left = rect.left() + 12.0;
        const auto kind = static_cast<MoveQualityKind>(view.qualityKind);
        if (!view.pending && kind != MoveQualityKind::None)
        {
            QualityIcon(painter, icons, QRectF(rect.left() + 10.0, rect.center().y() - 10.0, 20.0, 20.0), kind, view.topMove);
            left = rect.left() + 38.0;
        }
        SetFont(painter, 13, view.pending ? QFont::Normal : QFont::DemiBold);
        Text(painter, QRectF(left, rect.top(), rect.right() - left - 10.0, rect.height()), ToQString(view.text),
            view.pending ? theme::kMutedText : theme::kText);
    }

    void EngineLine(QPainter& painter, const QRectF& row, const AnalysisLinesView& view, const AnalysisLineView& line,
        std::vector<QRectF>* tokens, int hoveredMove)
    {
        qreal x = row.left() + 10.0;
        if (line.pending || !line.evalText.empty())
        {
            SetFont(painter, 11, QFont::DemiBold);
            ScoreChip(painter, QRectF(x, row.center().y() - 10.0, 54.0, 20.0),
                line.pending ? QStringLiteral("…") : ToQString(line.evalText), line.whiteBetter);
            x += 64.0;
        }
        if (line.pending)
        {
            SetFont(painter, 13);
            Text(painter, QRectF(x, row.top(), row.right() - x - 10.0, row.height()), QStringLiteral("calculating…"), theme::kMutedText);
            return;
        }

        constexpr int kLeft = Qt::AlignLeft | Qt::AlignVCenter;
        const qreal right = row.right() - 10.0;
        for (size_t i = 0; i < line.uciMoves.size(); ++i)
        {
            const size_t ply = i + (view.blackToMove ? 1 : 0);
            QString number;
            if (i == 0 || ply % 2 == 0)
                number = QString::number(view.firstMoveNumber + static_cast<int>(ply / 2)) +
                    (ply % 2 == 0 ? QStringLiteral(".") : QStringLiteral("…"));
            const QString text = QString::fromStdString(i < line.sanMoves.size() ? line.sanMoves[i] : line.uciMoves[i]);

            SetFont(painter, 12);
            const qreal numberWidth = number.isEmpty() ? 0.0 : TextWidth(painter, number) + 3.0;
            SetFont(painter, 13);
            const qreal textWidth = TextWidth(painter, text);
            if (x + numberWidth + textWidth > right - 14.0)
            {
                Text(painter, QRectF(x, row.top(), 14.0, row.height()), QStringLiteral("…"), theme::kMutedText, kLeft);
                return;
            }
            if (!number.isEmpty())
            {
                SetFont(painter, 12);
                Text(painter, QRectF(x, row.top(), numberWidth, row.height()), number, theme::kMutedText, kLeft);
                x += numberWidth;
            }
            const QRectF token(x - 2.0, row.center().y() - 10.0, textWidth + 4.0, 20.0);
            const bool hovered = hoveredMove == static_cast<int>(i);
            if (hovered)
            {
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor(0x3B, 0x9A, 0xC6, 60));
                painter.drawRoundedRect(token, 3.0, 3.0);
            }
            if (tokens)
                tokens->push_back(token);
            SetFont(painter, 13);
            Text(painter, QRectF(x, row.top(), textWidth + 1.0, row.height()), text, hovered ? QColor(0xBF, 0xE6, 0xF7) : theme::kText, kLeft);
            x += textWidth + 7.0;
        }
    }

    namespace
    {
        constexpr qreal kWhyLeft = 40.0;
        constexpr qreal kWhyRight = 12.0;
        constexpr qreal kWhyTop = 9.0;
        constexpr qreal kWhyLine = 19.0;

        struct WhyWord
        {
            QRectF rect;
            QString text;
            int link = -1;      // number of the clickable move, -1 for plain text
        };

        // Lays the text out word by word, relative to the top-left corner of the box.
        std::vector<WhyWord> LayOutWhy(const QFont& base, qreal width, const WhyBoxView& view)
        {
            QFont font = base;
            font.setPixelSize(12);
            font.setWeight(QFont::Normal);
            const QFontMetricsF plain(font);
            font.setWeight(QFont::DemiBold);
            const QFontMetricsF bold(font);

            std::vector<WhyWord> words;
            qreal x = kWhyLeft + bold.horizontalAdvance(QStringLiteral("Why? "));
            qreal y = kWhyTop;
            const auto place = [&](const QString& text, const QFontMetricsF& metrics, int link) {
                const qreal advance = metrics.horizontalAdvance(text);
                if (x + metrics.horizontalAdvance(text.trimmed()) > width - kWhyRight && x > kWhyLeft)
                {
                    x = kWhyLeft;
                    y += kWhyLine;
                }
                words.push_back(WhyWord{ QRectF(x, y, advance, kWhyLine), text, link });
                x += advance;
            };
            int link = 0;
            for (const WhyTextToken& token : view.tokens)
            {
                const QString text = ToQString(token.text);
                if (!token.pv.empty())
                {
                    place(text, bold, link++);
                    continue;
                }
                const QStringList parts = text.split(QLatin1Char(' '));
                for (int i = 0; i < parts.size(); ++i)
                    place(i + 1 < parts.size() ? parts[i] + QLatin1Char(' ') : parts[i], plain, -1);
            }
            return words;
        }
    }

    qreal WhyBoxHeight(const QFont& font, qreal width, const WhyBoxView& view)
    {
        const std::vector<WhyWord> words = LayOutWhy(font, width, view);
        return std::max(38.0, (words.empty() ? kWhyTop + kWhyLine : words.back().rect.bottom()) + kWhyTop);
    }

    void WhyBox(QPainter& painter, QualityIcons& icons, const QRectF& rect, const WhyBoxView& view, std::vector<QRectF>* tokens, int hoveredToken)
    {
        Card(painter, rect, view.blunder ? QColor(0x43, 0x1A, 0x1E) : QColor(0x17, 0x36, 0x34),
            view.blunder ? QColor(0xA4, 0x3D, 0x47) : QColor(0x2F, 0x6B, 0x64));
        QualityIcon(painter, icons, QRectF(rect.left() + 10.0, rect.top() + 9.0, 22.0, 22.0),
            view.blunder ? MoveQualityKind::Blunder : MoveQualityKind::Brilliant, false);

        constexpr int kAlign = Qt::AlignLeft | Qt::AlignVCenter | Qt::TextDontClip;
        SetFont(painter, 12, QFont::DemiBold);
        painter.setPen(Qt::white);
        painter.drawText(QRectF(rect.left() + kWhyLeft, rect.top() + kWhyTop, 60.0, kWhyLine), kAlign, QStringLiteral("Why?"));

        const std::vector<WhyWord> words = LayOutWhy(painter.font(), rect.width(), view);
        const qreal lowest = rect.height() - kWhyTop + 1.0;
        for (size_t i = 0; i < words.size(); ++i)
        {
            const WhyWord& word = words[i];
            if (word.rect.bottom() > lowest)
                break;
            // More text than fits: end the last visible line with an ellipsis.
            const bool cut = i + 1 < words.size() && words[i + 1].rect.bottom() > lowest;
            const QRectF at = word.rect.translated(rect.topLeft());
            const bool link = word.link >= 0;
            const bool hovered = link && word.link == hoveredToken;
            SetFont(painter, 12, link ? QFont::DemiBold : QFont::Normal);
            painter.setPen(link ? (hovered ? QColor(0xBF, 0xE6, 0xF7) : QColor(0x8F, 0xD3, 0xF0)) : QColor(0xEE, 0xEE, 0xEE));
            painter.drawText(at, kAlign, cut ? QStringLiteral("…") : word.text);
            if (hovered)
                painter.drawLine(QPointF(at.left(), at.bottom() - 2.0), QPointF(at.right(), at.bottom() - 2.0));
            if (link && tokens)
                tokens->push_back(at);
        }
    }

    void SideDot(QPainter& painter, const QRectF& circle, bool white)
    {
        painter.setPen(QPen(white ? QColor(0, 0, 0, 160) : QColor(0x5C, 0x63, 0x6B), 1.0));
        painter.setBrush(white ? kWhiteSide : QColor(0x14, 0x14, 0x14));
        painter.drawEllipse(circle);
    }

    void AccuracyCard(QPainter& painter, const QRectF& rect, bool white, const QString& title, int moves, double accuracy, int elo)
    {
        Card(painter, rect, theme::kPanelAlt, theme::kBorder);
        SideDot(painter, QRectF(rect.left() + 12.0, rect.top() + 12.0, 12.0, 12.0), white);
        SetFont(painter, 12, QFont::DemiBold);
        Text(painter, QRectF(rect.left() + 30.0, rect.top() + 8.0, rect.width() - 40.0, 20.0), title, theme::kMutedText);

        SetFont(painter, 24, QFont::DemiBold);
        Text(painter, QRectF(rect.left() + 12.0, rect.top() + 28.0, rect.width() - 24.0, 32.0),
            moves > 0 ? QString::number(accuracy, 'f', 1) + QLatin1Char('%') : QStringLiteral("–"), theme::kText);

        QString detail = QStringLiteral("accuracy");
        if (elo > 0)
            detail = QStringLiteral("Played like Elo %1").arg(elo);
        else if (moves > 0)
            detail = moves == 1 ? QStringLiteral("1 move so far") : QStringLiteral("%1 moves so far").arg(moves);
        SetFont(painter, 11);
        Text(painter, QRectF(rect.left() + 12.0, rect.top() + 60.0, rect.width() - 24.0, 20.0), detail, theme::kMutedText);
    }

    void EvalGraph(QPainter& painter, const QRectF& rect, const std::vector<EvalGraphPoint>& points, int total, int active, int hovered)
    {
        total = std::max(total, static_cast<int>(points.size()) - 1);
        const auto at = [&](int index) {
            const double share = std::max(0.0, std::min(1.0, points[static_cast<size_t>(index)].whiteShare));
            return QPointF(rect.left() + (total > 0 ? rect.width() * index / total : 0.0), rect.bottom() - rect.height() * share);
        };
        const int last = static_cast<int>(points.size()) - 1;

        QPainterPath clip;
        clip.addRoundedRect(rect, 6.0, 6.0);
        painter.save();
        painter.setClipPath(clip, Qt::IntersectClip);
        painter.fillRect(rect, QColor(0x3A, 0x3A, 0x3A));
        if (last > 0)
        {
            QPainterPath area;
            area.moveTo(rect.bottomLeft());
            for (int i = 0; i <= last; ++i)
                area.lineTo(at(i));
            area.lineTo(at(last).x(), rect.bottom());
            area.closeSubpath();
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(0xF0, 0xF0, 0xF0));
            painter.drawPath(area);
        }

        painter.setPen(QPen(QColor(0x9E, 0x9E, 0x9E, 160), 1.0, Qt::DashLine));
        painter.drawLine(QPointF(rect.left(), rect.center().y()), QPointF(rect.right(), rect.center().y()));

        // Notable moves as coloured dots.
        for (int i = 1; i <= last; ++i)
        {
            const auto kind = static_cast<MoveQualityKind>(points[static_cast<size_t>(i)].qualityKind);
            if (kind != MoveQualityKind::Brilliant && kind != MoveQualityKind::Great &&
                kind != MoveQualityKind::Inaccuracy && kind != MoveQualityKind::Mistake && kind != MoveQualityKind::Blunder)
                continue;
            painter.setPen(QPen(QColor(0, 0, 0, 120), 1.0));
            painter.setBrush(theme::QualityColor(kind));
            painter.drawEllipse(at(i), 4.0, 4.0);
        }

        const auto marker = [&](int index, const QPen& pen) {
            if (index < 0 || index > last || total <= 0)
                return;
            painter.setPen(pen);
            painter.drawLine(QPointF(at(index).x(), rect.top()), QPointF(at(index).x(), rect.bottom()));
        };
        marker(active, QPen(theme::kAccent, 2.0));
        marker(hovered, QPen(QColor(0x3B, 0x9A, 0xC6, 110), 1.0));
        painter.restore();

        painter.setPen(QPen(theme::kBorder, 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(rect.adjusted(0.5, 0.5, -0.5, -0.5), 6.0, 6.0);
    }

    // -----------------------------------------------------------------------
    // The board
    // -----------------------------------------------------------------------

    namespace
    {
        constexpr qreal kBoardRadius = 5.0;
    }

    QRectF Square(const QRectF& board, int row, int col, bool blackBelow)
    {
        const qreal size = board.width() / 8.0;
        const int displayRow = blackBelow ? 7 - row : row;
        const int displayCol = blackBelow ? 7 - col : col;
        return QRectF(board.left() + displayCol * size, board.top() + displayRow * size, size, size);
    }

    QPainterPath BoardOutline(const QRectF& board)
    {
        QPainterPath path;
        path.addRoundedRect(board, kBoardRadius, kBoardRadius);
        return path;
    }

    void BoardShadow(QPainter& painter, const QRectF& board)
    {
        // Chesskit: 0 2px 10px rgba(0,0,0,.5).
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, 9));
        for (int i = 10; i >= 1; --i)
            painter.drawRoundedRect(board.adjusted(-i, -i + 2, i, i + 2), kBoardRadius + i, kBoardRadius + i);
    }

    void Squares(QPainter& painter, const QRectF& board, const QColor& light, const QColor& dark)
    {
        // a8 and h1 are light, so this looks the same from both sides.
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
                painter.fillRect(Square(board, row, col, false), (row + col) % 2 == 0 ? light : dark);
        }
    }

    void Coordinates(QPainter& painter, const QRectF& board, const QColor& light, const QColor& dark, bool blackBelow)
    {
        const qreal size = board.width() / 8.0;
        const qreal pad = std::max<qreal>(2.0, size * 0.05);
        SetFont(painter, std::max(9, static_cast<int>(size * 0.16)), QFont::DemiBold);
        for (int i = 0; i < 8; ++i)
        {
            const int row = blackBelow ? 7 - i : i;
            const int leftCol = blackBelow ? 7 : 0;
            painter.setPen((row + leftCol) % 2 == 0 ? dark : light);
            painter.drawText(Square(board, row, leftCol, blackBelow).adjusted(pad, pad * 0.6, 0.0, 0.0),
                Qt::AlignLeft | Qt::AlignTop, QString(QChar('8' - row)));

            const int col = blackBelow ? 7 - i : i;
            const int bottomRow = blackBelow ? 0 : 7;
            painter.setPen((bottomRow + col) % 2 == 0 ? dark : light);
            painter.drawText(Square(board, bottomRow, col, blackBelow).adjusted(0.0, 0.0, -pad, -pad * 0.4),
                Qt::AlignRight | Qt::AlignBottom, QString(QChar('a' + col)));
        }
    }

    QColor LastMoveColor(MoveQualityKind kind)
    {
        QColor color = kind == MoveQualityKind::None || kind == MoveQualityKind::AnalysisUnavailable
            ? QColor(0xFA, 0xD5, 0x41) : theme::QualityColor(kind);
        color.setAlphaF(0.5);
        return color;
    }

    void CheckGlow(QPainter& painter, const QRectF& square)
    {
        // Like Lichess: a red glow under the king.
        QRadialGradient glow(square.center(), square.width() * 0.62);
        glow.setColorAt(0.0, QColor(255, 0, 0, 255));
        glow.setColorAt(0.25, QColor(231, 0, 0, 255));
        glow.setColorAt(0.89, QColor(169, 0, 0, 0));
        glow.setColorAt(1.0, QColor(158, 0, 0, 0));
        painter.fillRect(square, glow);
    }

    void Arrow(QPainter& painter, const QPointF& from, const QPointF& to, qreal squareSize, const QColor& color)
    {
        const QPointF delta = to - from;
        const qreal length = std::hypot(delta.x(), delta.y());
        if (length < 1.0)
            return;

        const QPointF unit = delta / length;
        const QPointF normal(-unit.y(), unit.x());
        const qreal halfStroke = squareSize * 0.075;
        const qreal headHalfWidth = squareSize * 0.26;
        const QPointF start = from + unit * (squareSize * 0.12);
        const QPointF tip = to - unit * (squareSize * 0.06);
        const QPointF headBase = tip - unit * (squareSize * 0.38);

        QPainterPath path;
        path.moveTo(start + normal * halfStroke);
        path.lineTo(headBase + normal * halfStroke);
        path.lineTo(headBase + normal * headHalfWidth);
        path.lineTo(tip);
        path.lineTo(headBase - normal * headHalfWidth);
        path.lineTo(headBase - normal * halfStroke);
        path.lineTo(start - normal * halfStroke);
        path.closeSubpath();

        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawPath(path);
    }

    void MoveBadge(QPainter& painter, QualityIcons& icons, const QRectF& board, const QRectF& square, MoveQualityKind kind, bool topMove)
    {
        // Overhangs the top-right corner like Chesskit, but stays near the board.
        const qreal size = std::max<qreal>(18.0, std::min<qreal>(40.0, board.width() * 0.058));
        const qreal left = std::min(square.right() - size * 0.62, board.right() + size * 0.35);
        const qreal top = std::max(square.top() - size * 0.38, board.top() - size * 0.4);
        QualityIcon(painter, icons, QRectF(left, top, size, size), kind, topMove);
    }

    void Banner(QPainter& painter, const QRectF& board, const QString& text)
    {
        SetFont(painter, 12, QFont::DemiBold);
        const qreal width = std::min(board.width() - 16.0, TextWidth(painter, text) + 24.0);
        const QRectF banner(board.center().x() - width / 2.0, board.top() + 8.0, width, 26.0);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(18, 20, 23, 215));
        painter.drawRoundedRect(banner, 13.0, 13.0);
        Text(painter, banner.adjusted(8.0, 0.0, -8.0, 0.0), text, theme::kText, Qt::AlignCenter);
    }

    void EvalBar(QPainter& painter, const QRectF& bar, const EvalBarView& view, bool blackBelow)
    {
        QPainterPath clip;
        clip.addRoundedRect(bar, 5.0, 5.0);
        painter.save();
        painter.setClipPath(clip, Qt::IntersectClip);
        painter.fillRect(bar, kBlackSide);
        const qreal whiteHeight = bar.height() * (view.valid ? view.whiteFraction : 0.5);
        painter.fillRect(blackBelow
            ? QRectF(bar.left(), bar.top(), bar.width(), whiteHeight)
            : QRectF(bar.left(), bar.bottom() - whiteHeight, bar.width(), whiteHeight), kWhiteSide);

        // Centre tick, like most analysis boards.
        painter.fillRect(QRectF(bar.left(), bar.center().y() - 0.5, bar.width(), 1.0), QColor(0xD0, 0x4A, 0x4A, 160));

        if (view.valid && !view.label.empty())
        {
            // The number sits at the end that belongs to the side that is ahead.
            SetFont(painter, view.label.size() > 3 ? 10 : 11, QFont::DemiBold);
            painter.setPen(view.whiteAhead ? QColor(0x21, 0x21, 0x21) : kWhiteSide);
            painter.drawText(view.whiteAhead != blackBelow
                ? QRectF(bar.left(), bar.bottom() - 22.0, bar.width(), 20.0)
                : QRectF(bar.left(), bar.top() + 2.0, bar.width(), 20.0),
                Qt::AlignCenter, ToQString(view.label));
        }
        painter.restore();

        painter.setPen(QPen(QColor(0, 0, 0, 200), 1.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(bar.adjusted(0.5, 0.5, -0.5, -0.5), 5.0, 5.0);
    }

    void Avatar(QPainter& painter, const QRectF& circle, const QString& name, bool white)
    {
        painter.setPen(QPen(white ? QColor(0, 0, 0, 220) : QColor(0x4A, 0x50, 0x57), 1.0));
        painter.setBrush(white ? kWhiteSide : QColor(0x14, 0x14, 0x14));
        painter.drawEllipse(circle);
        SetFont(painter, qRound(circle.width() * 0.44), QFont::DemiBold);
        painter.setPen(white ? QColor(0x14, 0x14, 0x14) : kWhiteSide);
        painter.drawText(circle, Qt::AlignCenter, name.left(1).toUpper());
    }

    void PlayerHeader(QPainter& painter, PieceSet& pieces, const QRectF& rect, const PlayerHeaderView& view)
    {
        const QString name = ToQString(view.name);
        const QRectF avatar(rect.left(), rect.center().y() - 17.0, 34.0, 34.0);
        Avatar(painter, avatar, name, view.white);

        // Clock on the right.
        qreal right = rect.right();
        if (view.hasClock)
        {
            SetFont(painter, 17, QFont::DemiBold);
            const QString time = ToQString(view.clockText);
            const qreal width = std::max<qreal>(82.0, TextWidth(painter, time) + 22.0);
            const QRectF clock(right - width, rect.center().y() - 16.0, width, 32.0);
            QColor background = view.white ? kWhiteSide : QColor(0x14, 0x14, 0x14);
            QColor foreground = view.white ? QColor(0x14, 0x14, 0x14) : kWhiteSide;
            if (!view.clockActive)
            {
                background = view.white ? QColor(0xB8, 0xBC, 0xC0) : QColor(0x2A, 0x2D, 0x31);
                foreground = view.white ? QColor(0x3A, 0x3D, 0x40) : theme::kMutedText;
            }
            else if (view.clockLow)
            {
                background = QColor(0xC6, 0x28, 0x28);
                foreground = Qt::white;
            }
            painter.setPen(QPen(view.clockActive ? theme::kAccent : kBlackSide, view.clockActive ? 2.0 : 1.0));
            painter.setBrush(background);
            painter.drawRoundedRect(clock, 5.0, 5.0);
            Text(painter, clock.adjusted(8.0, 0.0, -10.0, 0.0), time, foreground, Qt::AlignVCenter | Qt::AlignRight);
            right = clock.left() - 10.0;
        }
        if (!view.note.empty())
        {
            SetFont(painter, 13, QFont::DemiBold);
            const QString note = ToQString(view.note);
            const qreal width = TextWidth(painter, note) + 4.0;
            Text(painter, QRectF(right - width, rect.top(), width, rect.height()), note, theme::kText, Qt::AlignVCenter | Qt::AlignRight);
            right -= width + 10.0;
        }

        // Name on the first line, captured pieces and material on the second.
        const qreal left = avatar.right() + 9.0;
        SetFont(painter, 13, QFont::DemiBold);
        Text(painter, QRectF(left, rect.center().y() - 20.0, std::max<qreal>(10.0, right - left), 19.0), name, theme::kText);

        constexpr qreal kIcon = 19.0;
        const PieceType order[] = { PieceType::Pawn, PieceType::Knight, PieceType::Bishop, PieceType::Rook, PieceType::Queen };
        const PieceColor captured = view.white ? PieceColor::Black : PieceColor::White;
        const qreal y = rect.center().y();
        qreal x = left - 3.0;
        for (size_t type = 0; type < view.captured.size(); ++type)
        {
            if (view.captured[type] <= 0)
                continue;
            for (int i = 0; i < view.captured[type] && x + kIcon < right; ++i)
            {
                pieces.Draw(painter, Piece{ order[type], captured }, QRectF(x, y, kIcon, kIcon), 0.95);
                x += kIcon * 0.62;
            }
            x += kIcon * 0.55;
        }
        if (view.materialAdvantage > 0 && x + 28.0 < right)
        {
            SetFont(painter, 12);
            Text(painter, QRectF(x + 2.0, y, 40.0, kIcon), QStringLiteral("+%1").arg(view.materialAdvantage), theme::kMutedText);
        }
    }
}
