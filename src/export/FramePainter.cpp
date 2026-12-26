#include "export/FramePainter.h"

#include "gui/Paint.h"
#include "gui/Theme.h"

namespace
{
    constexpr qreal kGap = 10.0;
    constexpr qreal kHeaderHeight = 42.0;
    constexpr qreal kEvalBarWidth = 26.0;
    constexpr qreal kEvalBarGap = 12.0;
    constexpr qreal kVerdictHeight = 40.0;
    constexpr qreal kLineHeight = 26.0;

    const MoveQualityKind kKinds[] = {
        MoveQualityKind::Brilliant, MoveQualityKind::Great, MoveQualityKind::Best, MoveQualityKind::Excellent,
        MoveQualityKind::Good, MoveQualityKind::ByTheBook, MoveQualityKind::Inaccuracy, MoveQualityKind::Mistake,
        MoveQualityKind::Blunder
    };
    constexpr int kKindCount = static_cast<int>(std::size(kKinds));

    qreal Clamp(qreal value, qreal low, qreal high)
    {
        return std::max(low, std::min(high, value));
    }
}

FramePainter::FramePainter(ExportScene scene, PieceSet& pieces, QualityIcons& icons, Layout layout, const QSize& size)
    : scene_(std::move(scene)), pieces_(pieces), icons_(icons), layout_(layout), size_(size)
{
    // The panels are designed for these sizes and scaled to the output.
    const QSizeF design = layout == Layout::Wide ? QSizeF(1280.0, 720.0)
        : (layout == Layout::Tall ? QSizeF(540.0, 960.0) : QSizeF(480.0, 540.0));
    scale_ = std::max(0.05, std::min(size.width() / design.width(), size.height() / design.height()));
    pieces_.Preload();

    if (layout == Layout::Wide && (scene_.graph || scene_.moveList || scene_.counts || scene_.accuracy || scene_.lineRows > 0))
        PlaceWide();
    else if (layout == Layout::Tall)
        PlaceTall();
    else
        PlaceBoardOnly();
}

QRectF FramePainter::BoardInPixels() const
{
    return QRectF(board_.topLeft() * scale_, board_.size() * scale_);
}

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------

qreal FramePainter::BoardSize(qreal wanted) const
{
    // Whole output pixels per square keep the edges of the squares sharp.
    return std::max(1.0, std::floor(wanted * scale_ / 8.0)) * 8.0 / scale_;
}

void FramePainter::PlaceBoard(qreal left, qreal top, qreal size)
{
    constexpr qreal kHeaderGap = 8.0;
    if (scene_.evalBar)
    {
        evalBar_ = QRectF(Snap(left), Snap(top + kHeaderHeight + kHeaderGap), Snap(kEvalBarWidth), size);
        left += kEvalBarWidth + kEvalBarGap;
    }
    board_ = QRectF(Snap(left), Snap(top + kHeaderHeight + kHeaderGap), size, size);
    topHeader_ = QRectF(board_.left(), top, size, kHeaderHeight);
    bottomHeader_ = QRectF(board_.left(), board_.bottom() + kHeaderGap, size, kHeaderHeight);
}

qreal FramePainter::NotesHeight(int rows, bool title) const
{
    const qreal lines = rows > 0 ? rows * kLineHeight + (title ? 38.0 : 8.0) : 0.0;
    return std::max(lines, scene_.explanations ? paint::kWhyBoxTwoLines : 0.0);
}

void FramePainter::PlaceBoardOnly()
{
    const qreal width = size_.width() / scale_;
    const qreal height = size_.height() / scale_;
    constexpr qreal kMargin = 10.0;
    const qreal evalSpace = scene_.evalBar ? kEvalBarWidth + kEvalBarGap : 0.0;
    lineRows_ = std::min(scene_.lineRows, 3);
    notesTitle_ = false;
    const qreal notes = NotesHeight(lineRows_, notesTitle_);
    const qreal below = kVerdictHeight + kGap + (notes > 0.0 ? notes + kGap : 0.0);
    const qreal headers = 2.0 * (kHeaderHeight + 8.0);
    const qreal size = BoardSize(std::min(width - 2.0 * kMargin - evalSpace, height - 2.0 * kMargin - headers - below) * std::min(1.0, scene_.boardScale));

    const qreal left = (width - evalSpace - size) / 2.0;
    const qreal top = std::max(kMargin, (height - size - headers - below) / 2.0);
    PlaceBoard(left, top, size);
    const qreal panelLeft = scene_.evalBar ? evalBar_.left() : board_.left();
    verdict_ = QRectF(panelLeft, bottomHeader_.bottom() + kGap, board_.right() - panelLeft, kVerdictHeight);
    if (notes > 0.0)
        notes_ = QRectF(panelLeft, verdict_.bottom() + kGap, verdict_.width(), notes);
}

void FramePainter::PlaceWide()
{
    const qreal width = size_.width() / scale_;
    const qreal height = size_.height() / scale_;
    constexpr qreal kMargin = 20.0;
    constexpr qreal kColumnGap = 24.0;
    constexpr qreal kNarrowestPanel = 400.0;
    const qreal evalSpace = scene_.evalBar ? kEvalBarWidth + kEvalBarGap : 0.0;
    const qreal headers = 2.0 * (kHeaderHeight + 8.0);
    const qreal largest = std::min(height - 2.0 * kMargin - headers, width - 2.0 * kMargin - evalSpace - kColumnGap - kNarrowestPanel);
    const qreal size = BoardSize(std::min(largest, largest * scene_.boardScale));
    const qreal panelWidth = std::min(620.0, width - 2.0 * kMargin - evalSpace - size - kColumnGap);
    const qreal left = (width - evalSpace - size - kColumnGap - panelWidth) / 2.0;
    PlaceBoard(left, (height - size - headers) / 2.0, size);

    // The column of panels, from top to bottom. The graph and the tables share
    // whatever the others leave.
    const qreal x = board_.right() + kColumnGap;
    const qreal bottom = height - kMargin;
    qreal y = kMargin;
    info_ = QRectF(x, y, panelWidth, 18.0);
    verdict_ = QRectF(x, info_.bottom() + 6.0, panelWidth, kVerdictHeight);
    y = verdict_.bottom() + kGap;
    if (scene_.accuracy)
    {
        const qreal card = (panelWidth - kGap) / 2.0;
        whiteAccuracy_ = QRectF(x, y, card, 86.0);
        blackAccuracy_ = QRectF(x + card + kGap, y, card, 86.0);
        y = whiteAccuracy_.bottom() + kGap;
    }
    lineRows_ = std::min(scene_.lineRows, 4);
    const qreal notes = NotesHeight(lineRows_, true);
    if (notes > 0.0)
        notes_ = QRectF(x, bottom - notes, panelWidth, notes);
    qreal free = (notes > 0.0 ? notes_.top() - kGap : bottom) - y;
    const bool tables = scene_.counts || scene_.moveList;
    if (scene_.graph)
    {
        graph_ = QRectF(x, y, panelWidth, tables ? Clamp(free * 0.32, 60.0, 190.0) : std::min(free, 280.0));
        y = graph_.bottom() + kGap;
        free -= graph_.height() + kGap;
    }
    if (scene_.counts && scene_.moveList)
    {
        counts_ = QRectF(x, y, Clamp(panelWidth * 0.42, 190.0, 250.0), free);
        moveList_ = QRectF(counts_.right() + kGap, y, panelWidth - counts_.width() - kGap, free);
    }
    else if (scene_.counts)
        counts_ = QRectF(x, y, panelWidth, std::min(free, 300.0));
    else if (scene_.moveList)
        moveList_ = QRectF(x, y, panelWidth, free);
}

void FramePainter::PlaceTall()
{
    const qreal width = size_.width() / scale_;
    const qreal height = size_.height() / scale_;
    constexpr qreal kMargin = 16.0;
    const qreal evalSpace = scene_.evalBar ? kEvalBarWidth + kEvalBarGap : 0.0;
    const qreal headers = 2.0 * (kHeaderHeight + 8.0);
    const qreal panelWidth = width - 2.0 * kMargin;

    lineRows_ = std::min(scene_.lineRows, 2);
    const qreal notes = NotesHeight(lineRows_, true);
    const qreal review = scene_.counts ? 100.0 : (scene_.accuracy ? 86.0 : 0.0);
    qreal graph = scene_.graph ? 60.0 : 0.0;
    qreal panels = 18.0 + 6.0 + kVerdictHeight;
    for (const qreal part : { review, graph, scene_.moveList ? 36.0 : 0.0, notes })
        panels += part > 0.0 ? part + kGap : 0.0;

    const qreal room = height - 2.0 * kMargin - headers - kGap - panels;
    const qreal largest = std::min(width - 2.0 * kMargin - evalSpace, std::max(260.0, room));
    const qreal size = BoardSize(std::min(largest, largest * scene_.boardScale));
    // Spare height goes to the graph first; the rest is split above and below.
    qreal spare = std::max(0.0, room - size);
    if (scene_.graph)
    {
        const qreal growth = std::min(spare, 110.0);
        graph += growth;
        panels += growth;
        spare -= growth;
    }
    PlaceBoard((width - evalSpace - size) / 2.0, kMargin + spare / 2.0, size);

    const qreal x = kMargin;
    info_ = QRectF(x, bottomHeader_.bottom() + kGap, panelWidth, 18.0);
    verdict_ = QRectF(x, info_.bottom() + 6.0, panelWidth, kVerdictHeight);
    qreal y = verdict_.bottom() + kGap;
    if (scene_.counts)
    {
        reviewGrid_ = QRectF(x, y, panelWidth, review);
        y = reviewGrid_.bottom() + kGap;
    }
    else if (scene_.accuracy)
    {
        const qreal card = (panelWidth - kGap) / 2.0;
        whiteAccuracy_ = QRectF(x, y, card, review);
        blackAccuracy_ = QRectF(x + card + kGap, y, card, review);
        y = whiteAccuracy_.bottom() + kGap;
    }
    if (scene_.graph)
    {
        graph_ = QRectF(x, y, panelWidth, graph);
        y = graph_.bottom() + kGap;
    }
    if (scene_.moveList)
    {
        moveStrip_ = QRectF(x, y, panelWidth, 36.0);
        y = moveStrip_.bottom() + kGap;
    }
    if (notes > 0.0)
        notes_ = QRectF(x, y, panelWidth, notes);
}

// ---------------------------------------------------------------------------
// Painting
// ---------------------------------------------------------------------------

QImage FramePainter::Paint(const ExportFrame& frame) const
{
    // Qt smooths text with coloured subpixels in its usual image formats. That is
    // made for one screen and looks like fringes in a video; in this one it
    // uses plain shades of the text colour.
    QImage image(size_, QImage::Format_RGBA8888_Premultiplied);
    if (image.isNull())
        return image;
    image.fill(theme::kWindow);
    {
        QPainter painter(&image);
        painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
        QFont font(QStringLiteral("Segoe UI"));
        font.setStyleStrategy(QFont::PreferAntialias);
        font.setHintingPreference(QFont::PreferNoHinting);
        painter.setFont(font);
        painter.scale(scale_, scale_);

        PaintBoard(painter, frame);
        PaintPanels(painter, frame);
        if (frame.moment == ExportMoment::Result)
            PaintResult(painter, frame);
        else if (frame.moment == ExportMoment::Intro)
            PaintIntro(painter, frame);
    }
    return image.convertToFormat(QImage::Format_RGB32);
}

void FramePainter::PaintBoard(QPainter& painter, const ExportFrame& frame) const
{
    const bool blackBelow = scene_.blackBelow;
    PlayerHeaderView headers[] = { blackBelow ? frame.white : frame.black, blackBelow ? frame.black : frame.white };
    if (layout_ == Layout::Board && scene_.accuracy)
    {
        for (PlayerHeaderView& header : headers)
        {
            const ExportFrame::Accuracy& accuracy = header.white ? frame.whiteAccuracy : frame.blackAccuracy;
            if (accuracy.moves > 0)
                header.note = FromQString(QString::number(accuracy.percent, 'f', 1) + QLatin1Char('%') +
                    (accuracy.elo > 0 ? QStringLiteral("  •  Elo %1").arg(accuracy.elo) : QString()));
        }
    }
    paint::PlayerHeader(painter, pieces_, topHeader_, headers[0]);
    paint::PlayerHeader(painter, pieces_, bottomHeader_, headers[1]);
    if (!evalBar_.isEmpty())
        paint::EvalBar(painter, evalBar_, frame.evalBar, blackBelow);

    const auto square = [&](Square at) { return paint::Square(board_, at.row, at.col, blackBelow); };
    const QColor light = frame.bestLine ? theme::kGreyLight : scene_.lightSquare;
    const QColor dark = frame.bestLine ? theme::kGreyDark : scene_.darkSquare;

    paint::BoardShadow(painter, board_);
    painter.save();
    painter.setClipPath(paint::BoardOutline(board_));
    painter.setRenderHint(QPainter::Antialiasing, false);
    paint::Squares(painter, board_, light, dark);
    if (frame.from.valid() && frame.to.valid())
    {
        const QColor color = paint::LastMoveColor(frame.qualityKind);
        painter.fillRect(square(frame.from), color);
        painter.fillRect(square(frame.to), color);
    }
    painter.setRenderHint(QPainter::Antialiasing, true);
    if (frame.checkedKing.valid())
        paint::CheckGlow(painter, square(frame.checkedKing));
    if (scene_.coordinates)
        paint::Coordinates(painter, board_, light, dark, blackBelow);
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
            pieces_.Draw(painter, frame.board[static_cast<size_t>(row)][static_cast<size_t>(col)], paint::Square(board_, row, col, blackBelow));
    }
    for (const ExportFrame::Traveller& traveller : frame.travellers)
    {
        const QRectF from = square(traveller.from);
        const QRectF to = square(traveller.to);
        pieces_.Draw(painter, traveller.piece, from.translated((to.topLeft() - from.topLeft()) * frame.travelled));
    }
    painter.restore();

    if (frame.hasArrow && frame.arrowFrom.valid() && frame.arrowTo.valid())
    {
        QColor color = theme::QualityColor(MoveQualityKind::Best);
        color.setAlphaF(0.82);
        paint::Arrow(painter, square(frame.arrowFrom).center(), square(frame.arrowTo).center(), board_.width() / 8.0, color);
    }
    if (!frame.tween && !frame.bestLine && frame.to.valid())
        paint::MoveBadge(painter, icons_, board_, square(frame.to), frame.qualityKind, frame.engineTopMove);
    if (!frame.banner.empty())
        paint::Banner(painter, board_, ToQString(frame.banner));
}

void FramePainter::PaintPanels(QPainter& painter, const ExportFrame& frame) const
{
    if (!info_.isEmpty())
    {
        QString right;
        if (frame.shownMoves > 0 && frame.shownMoves <= static_cast<int>(scene_.moves.size()))
            right = QStringLiteral("Move %1 of %2").arg(scene_.moves[static_cast<size_t>(frame.shownMoves - 1)].number).arg(scene_.moves.back().number);
        // The engine is named in the card with its lines, if there is one.
        if (lineRows_ == 0 && !frame.lines.lines.empty())
            right = ToQString(frame.lines.detail) + QStringLiteral("  •  ") + right;
        paint::SetFont(painter, 12);
        const qreal rightWidth = paint::TextWidth(painter, right) + 2.0;
        paint::Text(painter, info_.adjusted(2.0, 0.0, -rightWidth - 8.0, 0.0), ToQString(frame.info), theme::kMutedText);
        paint::Text(painter, QRectF(info_.right() - rightWidth, info_.top(), rightWidth, info_.height()), right, theme::kMutedText,
            Qt::AlignRight | Qt::AlignVCenter);
    }
    if (frame.moment == ExportMoment::FindMove)
    {
        PaintPrompt(painter, frame);
        return;
    }

    paint::MoveVerdict(painter, icons_, verdict_, frame.verdict);
    if (!whiteAccuracy_.isEmpty())
    {
        paint::AccuracyCard(painter, whiteAccuracy_, true, ToQString(frame.white.name), frame.whiteAccuracy.moves, frame.whiteAccuracy.percent, frame.whiteAccuracy.elo);
        paint::AccuracyCard(painter, blackAccuracy_, false, ToQString(frame.black.name), frame.blackAccuracy.moves, frame.blackAccuracy.percent, frame.blackAccuracy.elo);
    }
    if (!reviewGrid_.isEmpty())
        PaintReviewGrid(painter, frame);
    if (!graph_.isEmpty())
    {
        // The line grows with the game, so it gives nothing away.
        const size_t shown = std::min(scene_.graphPoints.size(), static_cast<size_t>(frame.gradedMoves) + 1);
        const std::vector<EvalGraphPoint> points(scene_.graphPoints.begin(), scene_.graphPoints.begin() + static_cast<std::ptrdiff_t>(shown));
        paint::EvalGraph(painter, graph_, points, static_cast<int>(scene_.moves.size()), frame.gradedMoves);
    }
    if (!counts_.isEmpty())
        PaintCounts(painter, frame);
    if (!moveList_.isEmpty())
        PaintMoveList(painter, frame);
    if (!moveStrip_.isEmpty())
        PaintMoveStrip(painter, frame);
    if (!notes_.isEmpty())
        PaintNotes(painter, frame);
}

std::array<std::array<int, 2>, kMoveQualityCount> FramePainter::CountQualities(int moves) const
{
    std::array<std::array<int, 2>, kMoveQualityCount> counts{};
    for (int i = 0; i < std::min(moves, static_cast<int>(scene_.moves.size())); ++i)
    {
        const ExportScene::Move& move = scene_.moves[static_cast<size_t>(i)];
        if (const int index = QualityStatsIndex(move.kind); index >= 0)
            ++counts[static_cast<size_t>(index)][move.white ? 0 : 1];
    }
    return counts;
}

void FramePainter::PaintCounts(QPainter& painter, const ExportFrame& frame) const
{
    paint::Card(painter, counts_);
    const auto counts = CountQualities(frame.gradedMoves);
    constexpr qreal kCountWidth = 44.0;
    const qreal right = counts_.right() - 8.0;
    paint::SetFont(painter, 11);
    paint::Text(painter, QRectF(right - 2.0 * kCountWidth, counts_.top() + 4.0, kCountWidth, 20.0), QStringLiteral("White"), theme::kMutedText, Qt::AlignCenter);
    paint::Text(painter, QRectF(right - kCountWidth, counts_.top() + 4.0, kCountWidth, 20.0), QStringLiteral("Black"), theme::kMutedText, Qt::AlignCenter);

    const qreal top = counts_.top() + 24.0;
    const qreal rowHeight = std::min(30.0, (counts_.bottom() - 4.0 - top) / kKindCount);
    const qreal icon = Clamp(rowHeight - 6.0, 8.0, 20.0);
    for (int i = 0; i < kKindCount; ++i)
    {
        const QRectF row(counts_.left() + 10.0, top + i * rowHeight, right - counts_.left() - 10.0, rowHeight);
        paint::QualityIcon(painter, icons_, QRectF(row.left(), row.center().y() - icon / 2.0, icon, icon), kKinds[i], false);
        paint::SetFont(painter, 12);
        paint::Text(painter, QRectF(row.left() + 28.0, row.top(), row.width() - 28.0 - 2.0 * kCountWidth, rowHeight),
            theme::QualityLabel(kKinds[i]), theme::QualityColor(kKinds[i]));
        paint::SetFont(painter, 12, QFont::DemiBold);
        const int index = QualityStatsIndex(kKinds[i]);
        for (int side = 0; side < 2 && index >= 0; ++side)
        {
            const int count = counts[static_cast<size_t>(index)][static_cast<size_t>(side)];
            paint::Text(painter, QRectF(right - (2 - side) * kCountWidth, row.top(), kCountWidth, rowHeight), QString::number(count),
                count > 0 ? theme::kText : QColor(0x5C, 0x63, 0x6B), Qt::AlignCenter);
        }
    }
}

void FramePainter::PaintReviewGrid(QPainter& painter, const ExportFrame& frame) const
{
    // The review on its side: one column per classification, one row per player.
    paint::Card(painter, reviewGrid_);
    const auto counts = CountQualities(frame.gradedMoves);
    constexpr qreal kHead = 34.0;
    const qreal names = scene_.accuracy ? 116.0 : 84.0;
    const qreal column = (reviewGrid_.width() - names - 10.0) / kKindCount;
    const qreal rowHeight = (reviewGrid_.height() - kHead - 6.0) / 2.0;
    for (int i = 0; i < kKindCount; ++i)
    {
        const QRectF head(reviewGrid_.left() + names + i * column, reviewGrid_.top() + 4.0, column, kHead);
        paint::QualityIcon(painter, icons_, QRectF(head.center().x() - 11.0, head.center().y() - 11.0, 22.0, 22.0), kKinds[i], false);
    }
    for (int side = 0; side < 2; ++side)
    {
        const bool white = side == 0;
        const ExportFrame::Accuracy& accuracy = white ? frame.whiteAccuracy : frame.blackAccuracy;
        const QRectF row(reviewGrid_.left(), reviewGrid_.top() + kHead + side * rowHeight, reviewGrid_.width(), rowHeight);
        paint::SideDot(painter, QRectF(row.left() + 14.0, row.center().y() - 7.0, 14.0, 14.0), white);
        const QRectF label(row.left() + 36.0, row.top(), names - 38.0, rowHeight);
        if (scene_.accuracy)
        {
            paint::SetFont(painter, 18, QFont::DemiBold);
            paint::Text(painter, label, accuracy.moves > 0 ? QString::number(accuracy.percent, 'f', 1) + QLatin1Char('%') : QStringLiteral("–"), theme::kText);
        }
        else
        {
            paint::SetFont(painter, 13);
            paint::Text(painter, label, white ? QStringLiteral("White") : QStringLiteral("Black"), theme::kMutedText);
        }
        paint::SetFont(painter, 14, QFont::DemiBold);
        for (int i = 0; i < kKindCount; ++i)
        {
            const int index = QualityStatsIndex(kKinds[i]);
            const int count = index >= 0 ? counts[static_cast<size_t>(index)][static_cast<size_t>(side)] : 0;
            paint::Text(painter, QRectF(row.left() + names + i * column, row.top(), column, rowHeight), QString::number(count),
                count > 0 ? theme::kText : QColor(0x5C, 0x63, 0x6B), Qt::AlignCenter);
        }
    }
}

void FramePainter::PaintMoveList(QPainter& painter, const ExportFrame& frame) const
{
    paint::Card(painter, moveList_);
    painter.save();
    painter.setClipRect(moveList_.adjusted(1.0, 1.0, -1.0, -1.0), Qt::IntersectClip);

    struct Row { int number; int white; int black; };
    std::vector<Row> rows;
    const int shown = std::min(frame.shownMoves, static_cast<int>(scene_.moves.size()));
    for (int i = 0; i < shown; ++i)
    {
        const ExportScene::Move& move = scene_.moves[static_cast<size_t>(i)];
        if (!move.white && !rows.empty() && rows.back().white >= 0 && rows.back().black < 0)
            rows.back().black = i;
        else
            rows.push_back(move.white ? Row{ move.number, i, -1 } : Row{ move.number, -1, i });
    }

    const QRectF list = moveList_.adjusted(0.0, 5.0, 0.0, -5.0);
    const int visible = std::max(1, static_cast<int>(list.height() / 28.0));
    const qreal rowHeight = list.height() / visible;
    const int first = std::max(0, static_cast<int>(rows.size()) - visible);
    constexpr qreal kNumber = 42.0;
    const qreal cell = (list.width() - kNumber - 14.0) / 2.0;
    for (int r = first; r < static_cast<int>(rows.size()); ++r)
    {
        const Row& row = rows[static_cast<size_t>(r)];
        const qreal top = list.top() + (r - first) * rowHeight;
        if (r % 2 == 1)
            painter.fillRect(QRectF(list.left() + 1.0, top, list.width() - 2.0, rowHeight), theme::kPanelAlt);
        paint::SetFont(painter, 12);
        paint::Text(painter, QRectF(list.left(), top, kNumber - 8.0, rowHeight), QString::number(row.number) + QLatin1Char('.'),
            theme::kMutedText, Qt::AlignRight | Qt::AlignVCenter);
        for (const int index : { row.white, row.black })
        {
            if (index < 0)
                continue;
            const ExportScene::Move& move = scene_.moves[static_cast<size_t>(index)];
            const QRectF box(list.left() + kNumber + (move.white ? 0.0 : cell + 4.0), top + 2.0, cell, rowHeight - 4.0);
            if (index == shown - 1)
            {
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor(0x2F, 0x5F, 0x78));
                painter.drawRoundedRect(box, 5.0, 5.0);
            }
            if (index < frame.gradedMoves)
                paint::QualityIcon(painter, icons_, QRectF(box.left() + 6.0, box.center().y() - 9.0, 18.0, 18.0), move.kind, move.topMove);
            paint::SetFont(painter, 13, QFont::DemiBold);
            paint::Text(painter, box.adjusted(30.0, 0.0, -4.0, 0.0), move.san, theme::kText);
        }
    }
    painter.restore();
}

void FramePainter::PaintMoveStrip(QPainter& painter, const ExportFrame& frame) const
{
    // The latest moves side by side, as many as fit.
    paint::Card(painter, moveStrip_);
    const int shown = std::min(frame.shownMoves, static_cast<int>(scene_.moves.size()));
    paint::SetFont(painter, 13, QFont::DemiBold);
    std::vector<std::pair<int, qreal>> chips;
    qreal width = 16.0;
    for (int i = shown - 1; i >= 0; --i)
    {
        const qreal chip = paint::TextWidth(painter, scene_.moves[static_cast<size_t>(i)].label) + 36.0;
        if (width + chip > moveStrip_.width())
            break;
        chips.emplace_back(i, chip);
        width += chip + 2.0;
    }
    qreal x = moveStrip_.left() + 8.0;
    for (auto chip = chips.rbegin(); chip != chips.rend(); ++chip)
    {
        const ExportScene::Move& move = scene_.moves[static_cast<size_t>(chip->first)];
        const QRectF box(x, moveStrip_.top() + 5.0, chip->second, moveStrip_.height() - 10.0);
        if (chip->first == shown - 1)
        {
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(0x2F, 0x5F, 0x78));
            painter.drawRoundedRect(box, 5.0, 5.0);
        }
        if (chip->first < frame.gradedMoves)
            paint::QualityIcon(painter, icons_, QRectF(box.left() + 6.0, box.center().y() - 9.0, 18.0, 18.0), move.kind, move.topMove);
        paint::SetFont(painter, 13, QFont::DemiBold);
        paint::Text(painter, box.adjusted(28.0, 0.0, 0.0, 0.0), move.label, theme::kText);
        x += chip->second + 2.0;
    }
}

void FramePainter::PaintNotes(QPainter& painter, const ExportFrame& frame) const
{
    if (frame.why.visible)
    {
        paint::WhyBox(painter, icons_, QRectF(notes_.topLeft(), QSizeF(notes_.width(), std::min(notes_.height(), paint::WhyBoxHeight(painter.font(), notes_.width(), frame.why)))), frame.why);
        return;
    }
    if (lineRows_ <= 0)
        return;
    paint::Card(painter, notes_);
    qreal y = notes_.top() + 4.0;
    if (notesTitle_)
    {
        const QString title = ToQString(frame.lines.title);
        paint::SetFont(painter, 13, QFont::DemiBold);
        paint::Text(painter, QRectF(notes_.left() + 12.0, notes_.top() + 6.0, notes_.width() - 24.0, 22.0), title, theme::kText);
        const qreal left = notes_.left() + 24.0 + paint::TextWidth(painter, title);
        paint::SetFont(painter, 11);
        paint::Text(painter, QRectF(left, notes_.top() + 6.0, notes_.right() - 12.0 - left, 22.0), ToQString(frame.lines.detail),
            theme::kMutedText, Qt::AlignRight | Qt::AlignVCenter, Qt::ElideLeft);
        y = notes_.top() + 34.0;
    }
    if (frame.lines.lines.empty())
    {
        paint::SetFont(painter, 12);
        paint::Text(painter, QRectF(notes_.left() + 12.0, y, notes_.width() - 24.0, kLineHeight), ToQString(frame.lines.emptyText), theme::kMutedText);
    }
    for (int i = 0; i < std::min(lineRows_, static_cast<int>(frame.lines.lines.size())); ++i)
    {
        paint::EngineLine(painter, QRectF(notes_.left(), y + i * kLineHeight, notes_.width(), kLineHeight), frame.lines,
            frame.lines.lines[static_cast<size_t>(i)], nullptr, i == 0 ? frame.lineMove : -1);
    }
}

// ---------------------------------------------------------------------------
// Moments
// ---------------------------------------------------------------------------

void FramePainter::PaintPrompt(QPainter& painter, const ExportFrame& frame) const
{
    // Takes the place of all panels: they would give the answer away.
    QRectF card = verdict_;
    if (layout_ != Layout::Board)
    {
        const qreal bottom = layout_ == Layout::Wide ? size_.height() / scale_ - 20.0 : size_.height() / scale_ - 16.0;
        card.setHeight(std::min(bottom - card.top(), 420.0));
    }
    paint::Card(painter, card, theme::kPanel, theme::kAccent);

    const bool large = card.height() > 180.0;
    const qreal ring = large ? Clamp(card.height() * 0.4, 96.0, 160.0) : std::min(card.height() - 10.0, 96.0);
    const QRectF circle = large
        ? QRectF(card.center().x() - ring / 2.0, card.bottom() - ring - card.height() * 0.1, ring, ring)
        : QRectF(card.right() - ring - 10.0, card.center().y() - ring / 2.0, ring, ring);
    const qreal stroke = ring * 0.08;
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(theme::kBorder, stroke));
    painter.drawEllipse(circle.adjusted(stroke, stroke, -stroke, -stroke));
    painter.setPen(QPen(theme::kAccent, stroke, Qt::SolidLine, Qt::RoundCap));
    painter.drawArc(circle.adjusted(stroke, stroke, -stroke, -stroke), 90 * 16, qRound((1.0 - frame.momentProgress) * 360.0 * 16.0));
    paint::SetFont(painter, qRound(ring * 0.36), QFont::DemiBold);
    paint::Text(painter, circle, QString::number(frame.secondsLeft), theme::kText, Qt::AlignCenter);

    const int align = large ? Qt::AlignCenter : Qt::AlignLeft | Qt::AlignVCenter;
    const QRectF text = large ? QRectF(card.left() + 16.0, card.top() + 28.0, card.width() - 32.0, circle.top() - card.top() - 44.0)
        : QRectF(card.left() + 14.0, card.top(), circle.left() - card.left() - 22.0, card.height());
    if (card.height() < 60.0)
    {
        paint::SetFont(painter, 15, QFont::DemiBold);
        paint::Text(painter, text, ToQString(frame.title + L"  \u2022  " + frame.subtitle), theme::kText, align);
        return;
    }
    paint::SetFont(painter, large ? 28 : 20, QFont::DemiBold);
    paint::Text(painter, QRectF(text.left(), text.center().y() - 38.0, text.width(), 40.0), ToQString(frame.title), theme::kText, align);
    paint::SetFont(painter, large ? 16 : 13);
    paint::Text(painter, QRectF(text.left(), text.center().y() + 6.0, text.width(), 26.0), ToQString(frame.subtitle), theme::kMutedText, align);
}

void FramePainter::PaintResult(QPainter& painter, const ExportFrame& frame) const
{
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(0, 0, 0, 120));
    painter.drawPath(paint::BoardOutline(board_));

    const bool accuracy = frame.whiteAccuracy.moves > 0 && frame.blackAccuracy.moves > 0 && scene_.accuracy;
    const qreal width = std::min(board_.width() - 24.0, 340.0);
    const qreal height = 164.0 + (accuracy ? 40.0 : 0.0);
    const QRectF card(board_.center().x() - width / 2.0, board_.center().y() - height / 2.0, width, height);
    painter.setPen(QPen(theme::kBorder, 1.0));
    painter.setBrush(theme::kWindow);
    painter.drawRoundedRect(card, 12.0, 12.0);

    const QRectF circle(card.center().x() - 28.0, card.top() + 18.0, 56.0, 56.0);
    if (frame.winner == PieceColor::None)
    {
        painter.setPen(QPen(theme::kBorder, 1.0));
        painter.setBrush(theme::kPanelAlt);
        painter.drawEllipse(circle);
        paint::SetFont(painter, 24, QFont::DemiBold);
        paint::Text(painter, circle, QStringLiteral("½"), theme::kText, Qt::AlignCenter);
    }
    else
    {
        const bool white = frame.winner == PieceColor::White;
        paint::Avatar(painter, circle, ToQString(white ? frame.white.name : frame.black.name), white);
    }
    paint::SetFont(painter, 22, QFont::DemiBold);
    paint::Text(painter, QRectF(card.left() + 14.0, circle.bottom() + 10.0, card.width() - 28.0, 32.0), ToQString(frame.title), theme::kText, Qt::AlignCenter);
    paint::SetFont(painter, 13);
    paint::Text(painter, QRectF(card.left() + 14.0, circle.bottom() + 42.0, card.width() - 28.0, 22.0), ToQString(frame.subtitle), theme::kMutedText, Qt::AlignCenter);
    if (accuracy)
    {
        const qreal y = card.bottom() - 46.0;
        for (int side = 0; side < 2; ++side)
        {
            const bool white = side == 0;
            const QRectF half(card.left() + side * width / 2.0, y, width / 2.0, 30.0);
            paint::SetFont(painter, 17, QFont::DemiBold);
            const QString text = QString::number((white ? frame.whiteAccuracy : frame.blackAccuracy).percent, 'f', 1) + QLatin1Char('%');
            const qreal textWidth = paint::TextWidth(painter, text);
            paint::SideDot(painter, QRectF(half.center().x() - textWidth / 2.0 - 12.0, half.center().y() - 6.0, 13.0, 13.0), white);
            paint::Text(painter, half.adjusted(14.0, 0.0, 0.0, 0.0), text, theme::kText, Qt::AlignCenter);
        }
    }
}

void FramePainter::PaintIntro(QPainter& painter, const ExportFrame& frame) const
{
    // Covers the start position and then fades away.
    constexpr double kFadeStart = 0.7;
    const double opacity = frame.momentProgress <= kFadeStart ? 1.0 : std::max(0.0, 1.0 - (frame.momentProgress - kFadeStart) / (1.0 - kFadeStart));
    const QRectF full(0.0, 0.0, size_.width() / scale_, size_.height() / scale_);
    painter.save();
    painter.setOpacity(opacity);
    painter.fillRect(full, theme::kWindow);

    const auto player = [&](const PlayerHeaderView& view, const QRectF& area) {
        const qreal circle = std::min(area.height() * 0.5, 120.0);
        const qreal top = area.center().y() - (circle + 74.0) / 2.0;
        const QString name = ToQString(view.name);
        paint::Avatar(painter, QRectF(area.center().x() - circle / 2.0, top, circle, circle), name, view.white);
        paint::SetFont(painter, 28, QFont::DemiBold);
        paint::Text(painter, QRectF(area.left(), top + circle + 12.0, area.width(), 38.0), name, theme::kText, Qt::AlignCenter);
        paint::SetFont(painter, 15);
        paint::Text(painter, QRectF(area.left(), top + circle + 50.0, area.width(), 24.0), view.white ? QStringLiteral("White") : QStringLiteral("Black"),
            theme::kMutedText, Qt::AlignCenter);
    };
    QRectF versus;
    if (layout_ == Layout::Tall)
    {
        const qreal part = full.height() * 0.30;
        player(frame.black, QRectF(20.0, full.center().y() - part - 30.0, full.width() - 40.0, part));
        player(frame.white, QRectF(20.0, full.center().y() + 30.0, full.width() - 40.0, part));
        versus = QRectF(0.0, full.center().y() - 25.0, full.width(), 50.0);
    }
    else
    {
        const qreal part = full.width() * 0.36;
        player(frame.white, QRectF(full.center().x() - part - 50.0, full.height() * 0.2, part, full.height() * 0.5));
        player(frame.black, QRectF(full.center().x() + 50.0, full.height() * 0.2, part, full.height() * 0.5));
        versus = QRectF(full.center().x() - 50.0, full.height() * 0.45 - 45.0, 100.0, 50.0);
    }
    paint::SetFont(painter, 24, QFont::DemiBold);
    paint::Text(painter, versus, QStringLiteral("vs"), theme::kAccent, Qt::AlignCenter);
    paint::SetFont(painter, 16);
    paint::Text(painter, QRectF(20.0, full.height() * (layout_ == Layout::Tall ? 0.88 : 0.78), full.width() - 40.0, 30.0), ToQString(frame.subtitle),
        theme::kMutedText, Qt::AlignCenter);
    painter.restore();
}
