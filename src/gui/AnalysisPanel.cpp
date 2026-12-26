#include "gui/AnalysisPanel.h"

#include "app/ChessApp.h"
#include "gui/Paint.h"
#include "gui/PuzzlePanel.h"
#include "gui/Theme.h"

#include <QtGui/QMouseEvent>
#include <QtWidgets/QScrollBar>
#include <QtWidgets/QTabWidget>
#include <QtWidgets/QToolTip>

namespace
{
    QFont SizedFont(const QFont& base, int pixelSize, int weight = QFont::Normal)
    {
        QFont font = base;
        font.setPixelSize(pixelSize);
        font.setWeight(weight);
        return font;
    }

}

// ---------------------------------------------------------------------------
// Engine lines
// ---------------------------------------------------------------------------

EngineLinesWidget::EngineLinesWidget(ChessApp& app, QWidget* parent)
    : QWidget(parent), app_(app)
{
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

QSize EngineLinesWidget::sizeHint() const
{
    return QSize(320, 40 + lineSlots_ * 26);
}

void EngineLinesWidget::Refresh()
{
    view_ = app_.CurrentAnalysisLinesView();
    // Outside analysis there is nothing useful to show here.
    setVisible(view_.visible);
    const int slots = std::max(1, static_cast<int>(view_.lines.size()));
    if (slots != lineSlots_)
    {
        lineSlots_ = slots;
        updateGeometry();
    }
    update();
}

void EngineLinesWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);
    paint::Card(painter, rect());
    hits_.clear();

    const QString title = ToQString(view_.title);
    paint::SetFont(painter, 13, QFont::DemiBold);
    paint::Text(painter, QRectF(12, 6, width() - 24, 22), title, theme::kText);
    const qreal detailLeft = 12 + paint::TextWidth(painter, title) + 12;
    paint::SetFont(painter, 11);
    paint::Text(painter, QRectF(detailLeft, 6, width() - detailLeft - 12, 22), ToQString(view_.detail), theme::kMutedText,
        Qt::AlignRight | Qt::AlignVCenter, Qt::ElideLeft);

    if (view_.lines.empty())
        paint::Text(painter, QRectF(12, 34, width() - 24, 22), ToQString(view_.emptyText), theme::kMutedText);
    for (int i = 0; i < static_cast<int>(view_.lines.size()); ++i)
    {
        const QRectF row(0, 34 + i * 26, width(), 26);
        if (i % 2 == 1)
            painter.fillRect(row.adjusted(1, 0, -1, 0), QColor(255, 255, 255, 6));
        std::vector<QRectF> tokens;
        const int firstHit = static_cast<int>(hits_.size());
        paint::EngineLine(painter, row, view_, view_.lines[static_cast<size_t>(i)], &tokens,
            view_.clickable && hovered_ >= firstHit ? hovered_ - firstHit : -1);
        if (view_.clickable)
        {
            for (size_t move = 0; move < tokens.size(); ++move)
                hits_.push_back(Hit{ tokens[move], i, static_cast<int>(move) + 1 });
        }
    }
}

void EngineLinesWidget::mouseMoveEvent(QMouseEvent* event)
{
    int hovered = -1;
    for (size_t i = 0; i < hits_.size(); ++i)
    {
        if (hits_[i].rect.contains(event->pos()))
        {
            hovered = static_cast<int>(i);
            break;
        }
    }
    if (hovered != hovered_)
    {
        hovered_ = hovered;
        setCursor(hovered >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
}

void EngineLinesWidget::leaveEvent(QEvent*)
{
    if (hovered_ != -1)
    {
        hovered_ = -1;
        unsetCursor();
        update();
    }
}

void EngineLinesWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;
    for (const Hit& hit : hits_)
    {
        if (!hit.rect.contains(event->pos()) || hit.line < 0 || hit.line >= static_cast<int>(view_.lines.size()))
            continue;
        const std::string pv = view_.lines[static_cast<size_t>(hit.line)].pv;
        app_.EnterVariationFromPv(pv, hit.moveCount, view_.baseFen);
        app_.RequestRepaint();
        return;
    }
}

// ---------------------------------------------------------------------------
// Verdict on the move that led to the shown position
// ---------------------------------------------------------------------------

MoveVerdictWidget::MoveVerdictWidget(ChessApp& app, QualityIcons& icons, QWidget* parent)
    : QWidget(parent), app_(app), icons_(icons)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void MoveVerdictWidget::Refresh()
{
    view_ = app_.CurrentMoveVerdict();
    setVisible(view_.visible);
    update();
}

void MoveVerdictWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    paint::MoveVerdict(painter, icons_, rect(), view_);
}

// ---------------------------------------------------------------------------
// What-if line
// ---------------------------------------------------------------------------

VariationLineWidget::VariationLineWidget(ChessApp& app, QualityIcons& icons, QWidget* parent)
    : QWidget(parent), app_(app), icons_(icons)
{
    setMouseTracking(true);
    QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
}

void VariationLineWidget::Refresh()
{
    setVisible(app_.variationActive_ && !app_.variationLine_.empty());
    if (shownMoves_ != app_.variationLine_.size())
    {
        shownMoves_ = app_.variationLine_.size();
        updateGeometry();
    }
    update();
}

int VariationLineWidget::Layout(int width, std::vector<Chip>* chips) const
{
    const QFontMetricsF metrics(SizedFont(font(), 13, QFont::DemiBold));
    constexpr qreal kRow = 28;
    qreal x = 8;
    qreal y = 6;
    int ply = 0;
    for (const MoveRecord& move : app_.variationLine_)
    {
        // Numbers only where a reader needs them: White's moves and the start.
        const QString text = ply == 0 || move.mover == PieceColor::White
            ? ToQString(ChessApp::MoveLabel(move)) : QString::fromStdString(move.san);
        const qreal chip = metrics.horizontalAdvance(text) + 34;
        if (x + chip > width - 8 && x > 8)
        {
            x = 8;
            y += kRow;
        }
        if (chips)
            chips->push_back(Chip{ QRectF(x, y, chip, kRow - 4), text, ply + 1 });
        x += chip + 2;
        ++ply;
    }
    return static_cast<int>(y + kRow + 2);
}

void VariationLineWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    paint::Card(painter, rect());
    chips_.clear();
    Layout(width(), &chips_);
    painter.setFont(SizedFont(font(), 13, QFont::DemiBold));
    for (const Chip& chip : chips_)
    {
        const MoveRecord& move = app_.variationLine_[static_cast<size_t>(chip.ply - 1)];
        const bool current = chip.ply == app_.variationPly_;
        if (current || chip.ply == hovered_)
        {
            painter.setPen(Qt::NoPen);
            painter.setBrush(current ? QColor(0x2F, 0x5F, 0x78) : QColor(255, 255, 255, 18));
            painter.drawRoundedRect(chip.rect, 5, 5);
        }
        if (move.hasQualityMarker)
            paint::QualityIcon(painter, icons_, QRectF(chip.rect.left() + 5, chip.rect.center().y() - 8, 16, 16), move.qualityKind, move.engineTopMove);
        // Moves further down the line than the board are shown fainter.
        painter.setPen(chip.ply <= app_.variationPly_ ? theme::kText : theme::kMutedText);
        painter.drawText(chip.rect.adjusted(25, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, chip.text);
    }
}

void VariationLineWidget::mouseMoveEvent(QMouseEvent* event)
{
    int hovered = -1;
    for (const Chip& chip : chips_)
    {
        if (chip.rect.contains(event->pos()))
            hovered = chip.ply;
    }
    if (hovered != hovered_)
    {
        hovered_ = hovered;
        setCursor(hovered > 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
}

void VariationLineWidget::leaveEvent(QEvent*)
{
    hovered_ = -1;
    unsetCursor();
    update();
}

void VariationLineWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;
    for (const Chip& chip : chips_)
    {
        if (chip.rect.contains(event->pos()))
        {
            app_.ShowVariationPly(chip.ply);
            return;
        }
    }
}

// ---------------------------------------------------------------------------
// Why box
// ---------------------------------------------------------------------------

WhyBoxWidget::WhyBoxWidget(ChessApp& app, QualityIcons& icons, QWidget* parent)
    : QWidget(parent), app_(app), icons_(icons)
{
    setMouseTracking(true);
    QSizePolicy policy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    policy.setHeightForWidth(true);
    setSizePolicy(policy);
}

void WhyBoxWidget::Refresh()
{
    const WhyBoxView next = app_.CurrentWhyBoxView();
    const bool changed = next.visible != view_.visible || next.tokens.size() != view_.tokens.size() ||
        (next.visible && !next.tokens.empty() && next.tokens.front().text != view_.tokens.front().text);
    view_ = next;
    setVisible(view_.visible);
    if (changed)
        updateGeometry();
    update();
}

int WhyBoxWidget::heightForWidth(int width) const
{
    return view_.visible ? static_cast<int>(std::ceil(paint::WhyBoxHeight(font(), width, view_))) : 0;
}

QSize WhyBoxWidget::sizeHint() const
{
    return QSize(320, heightForWidth(std::max(200, width())));
}

void WhyBoxWidget::paintEvent(QPaintEvent*)
{
    if (!view_.visible)
        return;
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);

    std::vector<QRectF> links;
    paint::WhyBox(painter, icons_, rect(), view_, &links, hovered_);
    hits_.clear();
    size_t link = 0;
    for (size_t token = 0; token < view_.tokens.size() && link < links.size(); ++token)
    {
        if (!view_.tokens[token].pv.empty())
            hits_.push_back(Hit{ links[link++], token });
    }
}

void WhyBoxWidget::mouseMoveEvent(QMouseEvent* event)
{
    int hovered = -1;
    for (size_t i = 0; i < hits_.size(); ++i)
    {
        if (hits_[i].rect.contains(event->pos()))
        {
            hovered = static_cast<int>(i);
            break;
        }
    }
    if (hovered != hovered_)
    {
        hovered_ = hovered;
        setCursor(hovered >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
}

void WhyBoxWidget::leaveEvent(QEvent*)
{
    hovered_ = -1;
    unsetCursor();
    update();
}

void WhyBoxWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;
    for (const Hit& hit : hits_)
    {
        if (!hit.rect.contains(event->pos()) || hit.token >= view_.tokens.size())
            continue;
        const WhyTextToken& token = view_.tokens[hit.token];
        if (token.pv.empty() || view_.baseFen.empty())
            return;
        app_.EnterVariationFromPv(token.pv, token.moveCount, view_.baseFen);
        app_.RequestRepaint();
        return;
    }
}

// ---------------------------------------------------------------------------
// Move list
// ---------------------------------------------------------------------------

namespace
{
    constexpr int kMoveRowHeight = 30;
}

MoveListWidget::MoveListWidget(ChessApp& app, QualityIcons& icons, QWidget* parent)
    : QWidget(parent), app_(app), icons_(icons)
{
    setMouseTracking(true);
}

QSize MoveListWidget::sizeHint() const
{
    return QSize(300, std::max(1, rowCount_) * kMoveRowHeight + 8);
}

void MoveListWidget::Refresh()
{
    // Count rows exactly as they are painted (a black first move starts its own row).
    int rows = 0;
    bool openWhite = false;
    for (const MoveRecord& record : app_.history_)
    {
        if (record.mover == PieceColor::Black && openWhite)
        {
            openWhite = false;
            continue;
        }
        ++rows;
        openWhite = record.mover != PieceColor::Black;
    }
    if (rows != rowCount_)
    {
        rowCount_ = rows;
        setMinimumHeight(std::max(1, rowCount_) * kMoveRowHeight + 8);
        updateGeometry();
    }

    const int active = app_.DashboardActivePly();
    if (active != lastActivePly_ || app_.history_.size() != lastHistorySize_)
    {
        lastActivePly_ = active;
        lastHistorySize_ = app_.history_.size();
        update();
        const int top = ActiveRowTop();
        if (top >= 0)
            Q_EMIT activeRowChanged(top, top + kMoveRowHeight);
    }
    else
    {
        update();
    }
}

int MoveListWidget::ActiveRowTop() const
{
    const int active = app_.DashboardActivePly();
    if (active <= 0)
        return 0;
    int row = -1;
    bool openWhite = false;
    for (int i = 0; i < static_cast<int>(app_.history_.size()); ++i)
    {
        const MoveRecord& record = app_.history_[static_cast<size_t>(i)];
        if (record.mover == PieceColor::Black && openWhite)
            openWhite = false;
        else
        {
            ++row;
            openWhite = record.mover != PieceColor::Black;
        }
        if (i + 1 == active)
            return 4 + row * kMoveRowHeight;
    }
    return -1;
}

void MoveListWidget::paintEvent(QPaintEvent* event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.fillRect(rect(), theme::kPanel);
    cells_.clear();

    const QFont numberFont = SizedFont(font(), 12);
    const QFont moveFont = SizedFont(font(), 13, QFont::DemiBold);
    const QFontMetricsF moveMetrics(moveFont);
    const int active = app_.DashboardActivePly();

    if (app_.history_.empty())
    {
        painter.setFont(numberFont);
        painter.setPen(theme::kMutedText);
        painter.drawText(QRectF(12, 8, width() - 24, 40), Qt::AlignLeft | Qt::TextWordWrap,
            QStringLiteral("Moves appear here as the game is played or a PGN is loaded."));
        return;
    }

    struct Row { int number; int whitePly; int blackPly; };
    std::vector<Row> rows;
    for (int i = 0; i < static_cast<int>(app_.history_.size()); ++i)
    {
        const bool black = app_.history_[static_cast<size_t>(i)].mover == PieceColor::Black;
        if (black && !rows.empty() && rows.back().whitePly > 0 && rows.back().blackPly < 0)
            rows.back().blackPly = i + 1;
        else if (black)
            rows.push_back(Row{ static_cast<int>(rows.size()) + 1, -1, i + 1 });
        else
            rows.push_back(Row{ static_cast<int>(rows.size()) + 1, i + 1, -1 });
    }

    const qreal numberWidth = 44;
    const qreal cellWidth = (width() - numberWidth - 16) / 2.0;
    const QRect dirty = event->rect();

    auto paintCell = [&](int ply, const QRectF& cell) {
        cells_.push_back(Cell{ cell, ply });
        const MoveRecord& record = app_.history_[static_cast<size_t>(ply - 1)];
        if (ply == active)
        {
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(0x2F, 0x5F, 0x78));
            painter.drawRoundedRect(cell, 5, 5);
        }
        else if (ply == hoveredPly_)
        {
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(255, 255, 255, 18));
            painter.drawRoundedRect(cell, 5, 5);
        }

        qreal textLeft = cell.left() + 8;
        if (record.hasQualityMarker && record.qualityKind != MoveQualityKind::None)
        {
            paint::QualityIcon(painter, icons_, QRectF(cell.left() + 6, cell.center().y() - 9, 18, 18), record.qualityKind, record.engineTopMove);
            textLeft = cell.left() + 30;
        }
        // In the fog the opponent's moves stay secret until the game is over.
        const QString san = app_.FogHidesPieces() && record.mover != app_.playerColor_ ? QStringLiteral("?")
            : QString::fromStdString(record.san.empty() ? record.uci : record.san);
        painter.setFont(moveFont);
        painter.setPen(theme::kText);
        const qreal available = cell.right() - textLeft - 4;
        painter.drawText(QRectF(textLeft, cell.top(), available, cell.height()),
            Qt::AlignLeft | Qt::AlignVCenter, moveMetrics.elidedText(san, Qt::ElideRight, available));
    };

    for (size_t r = 0; r < rows.size(); ++r)
    {
        const Row& row = rows[r];
        const qreal top = 4 + static_cast<qreal>(r) * kMoveRowHeight;
        if (top > dirty.bottom() || top + kMoveRowHeight < dirty.top())
            continue;
        if (r % 2 == 1)
            painter.fillRect(QRectF(0, top, width(), kMoveRowHeight), theme::kPanelAlt);
        painter.setFont(numberFont);
        painter.setPen(theme::kMutedText);
        painter.drawText(QRectF(6, top, numberWidth - 12, kMoveRowHeight), Qt::AlignRight | Qt::AlignVCenter,
            QString::number(row.number) + QLatin1Char('.'));
        if (row.whitePly > 0)
            paintCell(row.whitePly, QRectF(numberWidth, top + 2, cellWidth, kMoveRowHeight - 4));
        if (row.blackPly > 0)
            paintCell(row.blackPly, QRectF(numberWidth + cellWidth + 6, top + 2, cellWidth, kMoveRowHeight - 4));
    }
}

void MoveListWidget::mouseMoveEvent(QMouseEvent* event)
{
    int hovered = -1;
    for (const Cell& cell : cells_)
    {
        if (cell.rect.contains(event->pos()))
        {
            hovered = cell.ply;
            break;
        }
    }
    if (hovered != hoveredPly_)
    {
        hoveredPly_ = hovered;
        setCursor(hovered > 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
}

void MoveListWidget::leaveEvent(QEvent*)
{
    hoveredPly_ = -1;
    unsetCursor();
    update();
}

void MoveListWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;
    for (const Cell& cell : cells_)
    {
        if (!cell.rect.contains(event->pos()))
            continue;
        app_.ViewMoveQualityHistoryIndex(cell.ply - 1);
        app_.RequestRepaint();
        return;
    }
}

// ---------------------------------------------------------------------------
// Review (accuracy + classification counts)
// ---------------------------------------------------------------------------

ReviewWidget::ReviewWidget(ChessApp& app, QualityIcons& icons, QWidget* parent)
    : QWidget(parent), app_(app), icons_(icons)
{
    setMouseTracking(true);
    setMinimumHeight(430);
}

void ReviewWidget::Refresh()
{
    update();
}

void ReviewWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.fillRect(rect(), theme::kPanel);
    hits_.clear();

    const qreal w = width();
    const QFont labelFont = SizedFont(font(), 12);
    const QFont smallFont = SizedFont(font(), 11);
    const QFont boldFont = SizedFont(font(), 12, QFont::DemiBold);

    // Accuracy cards.
    const bool haveAccuracy = app_.review_.white.moves + app_.review_.black.moves > 0;
    const qreal cardWidth = (w - 30) / 2.0;
    for (int side = 0; side < 2; ++side)
    {
        const bool white = side == 0;
        const ChessApp::ReviewSummary::Side& summary = white ? app_.review_.white : app_.review_.black;
        paint::AccuracyCard(painter, QRectF(10 + side * (cardWidth + 10), 10, cardWidth, 86), white,
            white ? QStringLiteral("White") : QStringLiteral("Black"), summary.moves, summary.accuracy, summary.elo);
    }

    qreal y = 106;
    if (!haveAccuracy)
    {
        painter.setFont(smallFont);
        painter.setPen(theme::kMutedText);
        painter.drawText(QRectF(12, y, w - 24, 18), Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("Turn on Analyze (Ctrl+R) to classify moves and compute accuracy."));
        y += 22;
    }

    if (const ReviewProgressView progress = app_.CurrentReviewProgress(); progress.active)
    {
        const double fraction = static_cast<double>(progress.done) / std::max(1, progress.total);
        painter.setFont(smallFont);
        painter.setPen(theme::kMutedText);
        painter.drawText(QRectF(12, y, w - 24, 16), Qt::AlignLeft | Qt::AlignVCenter,
            QStringLiteral("Analyzing the game at depth %1:  %2 of %3 moves").arg(progress.depth).arg(progress.done).arg(progress.total));
        y += 18;
        const QRectF track(12, y, w - 24, 6);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0x33, 0x38, 0x3E));
        painter.drawRoundedRect(track, 3, 3);
        painter.setBrush(theme::kAccent);
        painter.drawRoundedRect(QRectF(track.left(), track.top(), track.width() * fraction, track.height()), 3, 3);
        y += 14;
    }

    // Classification table.
    const qreal countWidth = 54;
    painter.setFont(smallFont);
    painter.setPen(theme::kMutedText);
    painter.drawText(QRectF(w - 12 - countWidth * 2, y, countWidth, 18), Qt::AlignCenter, QStringLiteral("White"));
    painter.drawText(QRectF(w - 12 - countWidth, y, countWidth, 18), Qt::AlignCenter, QStringLiteral("Black"));
    y += 22;

    const MoveQualityKind selected = app_.selectedMoveQualityKind_;
    for (MoveQualityKind kind : ChessApp::MoveQualityNavigationKinds())
    {
        const QRectF row(8, y, w - 16, 28);
        if (kind == selected)
        {
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(0x2F, 0x5F, 0x78, 150));
            painter.drawRoundedRect(row, 5, 5);
        }
        paint::QualityIcon(painter, icons_, QRectF(row.left() + 6, row.center().y() - 10, 20, 20), kind, false);
        painter.setFont(labelFont);
        painter.setPen(theme::QualityColor(kind));
        painter.drawText(QRectF(row.left() + 34, row.top(), 140, row.height()), Qt::AlignLeft | Qt::AlignVCenter,
            theme::QualityLabel(kind));
        hits_.push_back(Hit{ QRectF(row.left(), row.top(), row.width() - countWidth * 2 - 4, row.height()), kind, PieceColor::None, 0 });

        const int index = QualityStatsIndex(kind);
        for (int side = 0; side < 2; ++side)
        {
            const int count = index >= 0 ? (side == 0 ? app_.review_.white : app_.review_.black).counts[static_cast<size_t>(index)] : 0;
            const QRectF countRect(w - 12 - countWidth * (2 - side), row.top() + 3, countWidth - 6, row.height() - 6);
            const int hitIndex = static_cast<int>(hits_.size());
            hits_.push_back(Hit{ countRect, kind, side == 0 ? PieceColor::White : PieceColor::Black, 0 });
            if (hovered_ == hitIndex && count > 0)
            {
                painter.setPen(Qt::NoPen);
                painter.setBrush(QColor(255, 255, 255, 22));
                painter.drawRoundedRect(countRect, 4, 4);
            }
            painter.setFont(boldFont);
            painter.setPen(count > 0 ? theme::kText : QColor(0x5C, 0x63, 0x6B));
            painter.drawText(countRect, Qt::AlignCenter, QString::number(count));
        }
        y += 30;
    }

    // Previous / next move of the selected classification.
    y += 6;
    const qreal buttonWidth = (w - 30) / 2.0;
    const QString kindName = selected == MoveQualityKind::None ? QStringLiteral("move") : theme::QualityLabel(selected).toLower();
    for (int i = 0; i < 2; ++i)
    {
        const QRectF button(10 + i * (buttonWidth + 10), y, buttonWidth, 30);
        const int hitIndex = static_cast<int>(hits_.size());
        hits_.push_back(Hit{ button, selected, PieceColor::None, i == 0 ? -1 : 1 });
        const bool enabled = selected != MoveQualityKind::None;
        painter.setPen(QPen(theme::kBorder, 1));
        painter.setBrush(hovered_ == hitIndex && enabled ? QColor(0x32, 0x37, 0x3C) : QColor(0x2A, 0x2E, 0x33));
        painter.drawRoundedRect(button, 6, 6);
        painter.setFont(labelFont);
        painter.setPen(enabled ? theme::kText : QColor(0x5C, 0x63, 0x6B));
        painter.drawText(button, Qt::AlignCenter, i == 0
            ? QStringLiteral("‹  Previous %1").arg(kindName)
            : QStringLiteral("Next %1  ›").arg(kindName));
    }
    const int needed = static_cast<int>(y + 44);
    if (minimumHeight() != needed)
        setMinimumHeight(needed);
}

void ReviewWidget::mouseMoveEvent(QMouseEvent* event)
{
    int hovered = -1;
    for (size_t i = 0; i < hits_.size(); ++i)
    {
        if (hits_[i].rect.contains(event->pos()))
        {
            hovered = static_cast<int>(i);
            break;
        }
    }
    if (hovered != hovered_)
    {
        hovered_ = hovered;
        setCursor(hovered >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
}

void ReviewWidget::leaveEvent(QEvent*)
{
    hovered_ = -1;
    unsetCursor();
    update();
}

void ReviewWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return;
    for (const Hit& hit : hits_)
    {
        if (!hit.rect.contains(event->pos()))
            continue;
        if (hit.direction != 0)
            app_.NavigateSelectedMoveQuality(hit.direction);
        else if (hit.kind != MoveQualityKind::None)
            app_.JumpToFirstMoveWithQuality(hit.kind, hit.side);
        app_.RequestRepaint();
        return;
    }
}

// ---------------------------------------------------------------------------
// Evaluation graph
// ---------------------------------------------------------------------------

EvalGraphWidget::EvalGraphWidget(ChessApp& app, QWidget* parent)
    : QWidget(parent), app_(app)
{
    setMouseTracking(true);
    setMinimumHeight(150);
}

void EvalGraphWidget::Refresh()
{
    update();
}

QRectF EvalGraphWidget::GraphRect() const
{
    return QRectF(rect()).adjusted(10, 10, -10, -10);
}

int EvalGraphWidget::PlyAt(qreal x) const
{
    const QRectF graph = GraphRect();
    const int count = static_cast<int>(app_.history_.size());
    if (count <= 0 || graph.width() <= 1)
        return 0;
    const qreal t = (x - graph.left()) / graph.width();
    return std::max(0, std::min(count, static_cast<int>(std::lround(t * count))));
}

void EvalGraphWidget::JumpToPly(int ply)
{
    app_.ShowPly(ply);
}

void EvalGraphWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), theme::kPanel);

    const int count = static_cast<int>(app_.history_.size());
    paint::EvalGraph(painter, GraphRect(), app_.CurrentEvalGraph(), count, app_.DashboardActivePly(), hoverPly_);
    if (count == 0)
        paint::Text(painter, GraphRect(), QStringLiteral("The evaluation graph fills in as moves are analyzed."), theme::kMutedText, Qt::AlignCenter);
}

void EvalGraphWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && !app_.history_.empty())
        JumpToPly(PlyAt(event->pos().x()));
}

void EvalGraphWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (app_.history_.empty())
        return;
    const int ply = PlyAt(event->pos().x());
    if ((event->buttons() & Qt::LeftButton) && ply != app_.DashboardActivePly())
        JumpToPly(ply);
    if (ply != hoverPly_)
    {
        hoverPly_ = ply;
        QString tip = ply <= 0 ? QStringLiteral("Start position") : ToQString(app_.MoveRecordPgnLabel(ply - 1));
        if (ply > 0)
        {
            const MoveRecord& record = app_.history_[static_cast<size_t>(ply - 1)];
            if (record.hasEval)
            {
                tip += QStringLiteral("   ") + ToQString(ChessApp::ShortScoreText(record.evalHasMate, record.evalWhiteMate, record.evalWhiteCp, nullptr));
            }
            if (record.hasQualityMarker)
                tip += QStringLiteral("   ") + theme::QualityLabel(record.qualityKind);
        }
        QToolTip::showText(event->globalPos(), tip, this);
        update();
    }
}

void EvalGraphWidget::leaveEvent(QEvent*)
{
    hoverPly_ = -1;
    update();
}

// ---------------------------------------------------------------------------
// Console
// ---------------------------------------------------------------------------

ConsoleWidget::ConsoleWidget(QWidget* parent)
    : QPlainTextEdit(parent)
{
    setReadOnly(true);
    setLineWrapMode(QPlainTextEdit::NoWrap);
    setMaximumBlockCount(4000);
    QFont mono(QStringLiteral("Consolas"));
    mono.setPointSizeF(9.0);
    setFont(mono);
    setPlaceholderText(QStringLiteral("Waiting for UCI activity…"));
}

void ConsoleWidget::RefreshFromLog()
{
    const std::vector<std::string> lines = g_debugLog.Snapshot();
    if (lines.size() == lastCount_ && (lines.empty() || lines.back() == lastLine_))
        return;
    lastCount_ = lines.size();
    lastLine_ = lines.empty() ? std::string() : lines.back();

    QScrollBar* bar = verticalScrollBar();
    const bool atBottom = bar->value() >= bar->maximum() - 4;
    const int previous = bar->value();

    QString text;
    text.reserve(static_cast<int>(lines.size()) * 60);
    for (const std::string& line : lines)
    {
        text += QString::fromUtf8(line.c_str());
        text += QLatin1Char('\n');
    }
    setPlainText(text);
    bar->setValue(atBottom ? bar->maximum() : previous);
}

// ---------------------------------------------------------------------------
// Panel
// ---------------------------------------------------------------------------

AnalysisPanel::AnalysisPanel(ChessApp& app, QualityIcons& icons, QWidget* parent)
    : QWidget(parent), app_(app)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(8);

    puzzles_ = new PuzzlePanel(app, this);
    layout->addWidget(puzzles_);

    openingLabel_ = new QLabel(this);
    openingLabel_->setProperty("muted", true);
    openingLabel_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    layout->addWidget(openingLabel_);

    verdict_ = new MoveVerdictWidget(app, icons, this);
    verdict_->setVisible(false);
    layout->addWidget(verdict_);

    variation_ = new VariationLineWidget(app, icons, this);
    variation_->setVisible(false);
    layout->addWidget(variation_);

    lines_ = new EngineLinesWidget(app, this);
    layout->addWidget(lines_);

    why_ = new WhyBoxWidget(app, icons, this);
    why_->setVisible(false);
    layout->addWidget(why_);

    tabs_ = new QTabWidget(this);
    tabs_->setDocumentMode(true);
    tabs_->setMinimumHeight(120);

    moves_ = new MoveListWidget(app, icons);
    moveScroll_ = new QScrollArea;
    moveScroll_->setWidget(moves_);
    moveScroll_->setWidgetResizable(true);
    moveScroll_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    moveScroll_->setFrameShape(QFrame::NoFrame);
    tabs_->addTab(moveScroll_, QStringLiteral("Moves"));
    connect(moves_, &MoveListWidget::activeRowChanged, this, [this](int top, int bottom) {
        moveScroll_->ensureVisible(0, (top + bottom) / 2, 0, (bottom - top) * 2);
    });

    review_ = new ReviewWidget(app, icons);
    auto* reviewScroll = new QScrollArea;
    reviewScroll->setWidget(review_);
    reviewScroll->setWidgetResizable(true);
    reviewScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    reviewScroll->setFrameShape(QFrame::NoFrame);
    tabs_->addTab(reviewScroll, QStringLiteral("Review"));

    auto* graphPage = new QWidget;
    auto* graphLayout = new QVBoxLayout(graphPage);
    graphLayout->setContentsMargins(0, 0, 0, 0);
    graphLayout->setSpacing(4);
    graph_ = new EvalGraphWidget(app, graphPage);
    graphLayout->addWidget(graph_, 1);
    metadataLabel_ = new QLabel(graphPage);
    metadataLabel_->setProperty("muted", true);
    metadataLabel_->setContentsMargins(10, 0, 10, 6);
    graphLayout->addWidget(metadataLabel_);
    tabs_->addTab(graphPage, QStringLiteral("Graph"));

    layout->addWidget(tabs_, 1);
}

void AnalysisPanel::Refresh()
{
    puzzles_->Refresh();
    const QString opening = ToQString(app_.CurrentOpeningText());
    openingLabel_->setVisible(!opening.isEmpty() && app_.appMode_ != AppMode::Puzzles);
    if (openingLabel_->text() != opening)
        openingLabel_->setText(opening);

    verdict_->Refresh();
    variation_->Refresh();
    lines_->Refresh();
    why_->Refresh();
    moves_->Refresh();
    if (tabs_->currentIndex() == 1)
        review_->Refresh();
    if (tabs_->currentIndex() == 2)
    {
        graph_->Refresh();
        const QString metadata = ToQString(app_.GraphCaption());
        if (metadataLabel_->text() != metadata)
            metadataLabel_->setText(metadata);
    }
}
