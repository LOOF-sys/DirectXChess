#include "gui/BoardView.h"

#include "app/ChessApp.h"
#include "gui/Paint.h"
#include "gui/Theme.h"

#include <QtGui/QMouseEvent>
#include <QtGui/QWheelEvent>

namespace
{
    constexpr qreal kMargin = 14.0;
    constexpr qreal kEvalBarWidth = 26.0;
    constexpr qreal kEvalGap = 12.0;
    constexpr qreal kHeaderHeight = 42.0;
    constexpr qreal kHeaderGap = 8.0;

    QRectF ToQRect(const D2D1_RECT_F& rect)
    {
        return QRectF(QPointF(rect.left, rect.top), QPointF(rect.right, rect.bottom));
    }

    QColor WithAlpha(QColor color, qreal alpha)
    {
        color.setAlphaF(alpha);
        return color;
    }
}

BoardView::BoardView(ChessApp& app, QWidget* parent)
    : QWidget(parent), app_(app)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    SetBoardTheme(QStringLiteral("brown"));
}

void BoardView::SetBoardTheme(const QString& id)
{
    const theme::BoardTheme& chosen = theme::BoardThemeById(id);
    boardThemeId_ = QLatin1String(chosen.id);
    lightSquare_ = chosen.light;
    darkSquare_ = chosen.dark;
    update();
}

void BoardView::SetShowCoordinates(bool show)
{
    showCoordinates_ = show;
    update();
}

void BoardView::SetShowEvalBar(bool show)
{
    showEvalBar_ = show;
    UpdateGeometry();
    update();
}

void BoardView::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    UpdateGeometry();
}

void BoardView::UpdateGeometry()
{
    const qreal evalSpace = showEvalBar_ ? kEvalBarWidth + kEvalGap : 0.0;
    const qreal availableWidth = width() - kMargin * 2.0 - evalSpace;
    const qreal availableHeight = height() - kMargin * 2.0 - (kHeaderHeight + kHeaderGap) * 2.0;
    const qreal boardSize = std::max<qreal>(8.0, std::floor(std::min(availableWidth, availableHeight) / 8.0) * 8.0);
    square_ = boardSize / 8.0;

    const qreal groupWidth = evalSpace + boardSize;
    const qreal groupHeight = boardSize + (kHeaderHeight + kHeaderGap) * 2.0;
    const qreal left = std::floor((width() - groupWidth) / 2.0);
    const qreal top = std::floor(std::max(kMargin, (height() - groupHeight) / 2.0));

    const qreal boardLeft = left + evalSpace;
    const qreal boardTop = top + kHeaderHeight + kHeaderGap;
    boardRect_ = QRectF(boardLeft, boardTop, boardSize, boardSize);
    evalRect_ = QRectF(left, boardTop, kEvalBarWidth, boardSize);
    topHeaderRect_ = QRectF(boardLeft, top, boardSize, kHeaderHeight);
    bottomHeaderRect_ = QRectF(boardLeft, boardRect_.bottom() + kHeaderGap, boardSize, kHeaderHeight);

    // ChessApp hit-tests and animates in these coordinates.
    app_.boardLeft_ = static_cast<float>(boardLeft);
    app_.boardTop_ = static_cast<float>(boardTop);
    app_.boardSize_ = static_cast<float>(boardSize);
    app_.squareSize_ = static_cast<float>(square_);
    app_.evalBarLeft_ = static_cast<float>(evalRect_.left());
    app_.evalBarTop_ = static_cast<float>(evalRect_.top());
    app_.evalBarWidth_ = static_cast<float>(evalRect_.width());
    app_.evalBarHeight_ = static_cast<float>(evalRect_.height());
}

QRectF BoardView::SquareRectF(int row, int col) const
{
    return ToQRect(app_.SquareRect(row, col));
}

// ---------------------------------------------------------------------------
// Painting
// ---------------------------------------------------------------------------

void BoardView::paintEvent(QPaintEvent*)
{
    if (boardRect_.isEmpty())
        UpdateGeometry();

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.fillRect(rect(), theme::kWindow);

    if (showEvalBar_)
        PaintEvalBar(painter);

    const PieceColor bottom = BlackBelow() ? PieceColor::Black : PieceColor::White;
    paint::PlayerHeader(painter, pieces_, topHeaderRect_, app_.CurrentPlayerHeaderView(ChessApp::Opponent(bottom)));
    paint::PlayerHeader(painter, pieces_, bottomHeaderRect_, app_.CurrentPlayerHeaderView(bottom));
    PaintBoard(painter);
}

bool BoardView::BlackBelow() const
{
    return app_.boardSide_ == PieceColor::Black;
}

std::pair<QColor, QColor> BoardView::SquareColors() const
{
    // What-if lines are shown on a gray board.
    if (app_.variationActive_)
        return { theme::kGreyLight, theme::kGreyDark };
    return { lightSquare_, darkSquare_ };
}

void BoardView::PaintEvalBar(QPainter& painter)
{
    const EvalBarView eval = app_.CurrentEvalBarView();
    paint::EvalBar(painter, evalRect_, eval, BlackBelow());
    if (eval.valid)
        setToolTip(QStringLiteral("Evaluation %1%2").arg(ToQString(eval.longLabel),
            eval.depth > 0 ? QStringLiteral("  (depth %1)").arg(eval.depth) : QString()));
}

void BoardView::PaintBoard(QPainter& painter)
{
    paint::BoardShadow(painter, boardRect_);
    painter.save();
    painter.setClipPath(paint::BoardOutline(boardRect_));
    const auto [light, dark] = SquareColors();
    paint::Squares(painter, boardRect_, light, dark);
    PaintHighlights(painter);
    if (showCoordinates_)
        paint::Coordinates(painter, boardRect_, light, dark, BlackBelow());
    PaintMoveHints(painter);
    PaintPieces(painter);
    painter.restore();

    PaintArrows(painter);
    PaintBadge(painter);
    PaintDraggedPiece(painter);
    PaintPromotionPicker(painter);
    PaintBanner(painter);
}

void BoardView::PaintHighlights(QPainter& painter)
{
    const ChessApp::Board& board = app_.DisplayBoardForDrawing();
    const PieceColor turn = app_.DisplayTurnForDrawing();
    const bool fog = app_.FogHidesPieces();
    ChessApp::FogVisibilityMask visible{};
    if (fog)
        visible = app_.BuildFogVisibilityMask(board, app_.playerColor_);
    const auto seen = [&](Square square) { return !fog || visible[static_cast<size_t>(square.row)][static_cast<size_t>(square.col)]; };

    // Last move: classification colour when known, Chesskit yellow otherwise.
    Square from{};
    Square to{};
    if (app_.GetDisplayedLastMoveSquares(from, to))
    {
        Square badgeSquare{};
        MoveQualityKind kind = MoveQualityKind::None;
        bool topMove = false;
        app_.GetDisplayedMoveBadge(badgeSquare, kind, topMove);
        const QColor color = paint::LastMoveColor(kind);
        if (seen(from))
            painter.fillRect(SquareRectF(from.row, from.col), color);
        if (seen(to))
            painter.fillRect(SquareRectF(to.row, to.col), color);
    }

    if (app_.pendingPremoveActive_ && app_.pendingPremoveMove_.from.valid() && app_.pendingPremoveMove_.to.valid())
    {
        const QColor premove(20, 30, 85, 128);
        painter.fillRect(SquareRectF(app_.pendingPremoveMove_.from.row, app_.pendingPremoveMove_.from.col), premove);
        painter.fillRect(SquareRectF(app_.pendingPremoveMove_.to.row, app_.pendingPremoveMove_.to.col), premove);
    }

    const QColor selected(20, 85, 30, 128);
    if (app_.selected_.valid())
        painter.fillRect(SquareRectF(app_.selected_.row, app_.selected_.col), selected);
    if (app_.appMode_ == AppMode::NoOperation)
    {
        if (app_.boardEditDragging_ && app_.boardEditDragFrom_.valid())
            painter.fillRect(SquareRectF(app_.boardEditDragFrom_.row, app_.boardEditDragFrom_.col), selected);
        if (app_.boardEditCopyActive_ && app_.boardEditCopySource_.valid())
            painter.fillRect(SquareRectF(app_.boardEditCopySource_.row, app_.boardEditCopySource_.col), selected);
    }

    // Hovered drop target while dragging.
    if (app_.playableDragging_ && app_.playableDragMoved_)
    {
        const Square target = app_.PointToSquare(app_.playableDragX_, app_.playableDragY_);
        if (target.valid() && target != app_.playableDragFrom_)
        {
            painter.setPen(QPen(QColor(255, 255, 255, 150), std::max<qreal>(2.0, square_ * 0.05)));
            painter.setBrush(Qt::NoBrush);
            const qreal inset = square_ * 0.03;
            painter.drawRect(SquareRectF(target.row, target.col).adjusted(inset, inset, -inset, -inset));
        }
    }

    if (!IsCheckersVariant(app_.boardVariant_) && app_.IsKingInCheck(board, turn))
    {
        const Square king = app_.FindKing(board, turn);
        if (king.valid())
            paint::CheckGlow(painter, SquareRectF(king.row, king.col));
    }

    if (fog)
    {
        const QColor fogColor(10, 13, 16, 209);
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                if (!seen(Square{ row, col }))
                    painter.fillRect(SquareRectF(row, col), fogColor);
            }
        }
    }
}

void BoardView::PaintMoveHints(QPainter& painter)
{
    const ChessApp::Board& board = app_.DisplayBoardForDrawing();
    const QColor hint(0, 0, 0, 36);
    painter.setPen(Qt::NoPen);
    for (const Move& move : app_.selectedMoves_)
    {
        if (!move.to.valid())
            continue;
        const QRectF r = SquareRectF(move.to.row, move.to.col);
        const bool capture = move.enPassant || board[move.to.row][move.to.col].type != PieceType::None;
        if (capture)
        {
            // Ring around the capturable piece (lichess corner style).
            QPainterPath ring;
            ring.addRect(r);
            ring.addEllipse(r.center(), r.width() * 0.46, r.height() * 0.46);
            ring.setFillRule(Qt::OddEvenFill);
            painter.setBrush(hint);
            painter.drawPath(ring);
        }
        else
        {
            painter.setBrush(hint);
            painter.drawEllipse(r.center(), r.width() * 0.15, r.height() * 0.15);
        }
    }
}

void BoardView::PaintPieces(QPainter& painter)
{
    const ChessApp::Board& normalBoard = app_.DisplayBoardForDrawing();
    const bool animating = !app_.IsViewingHistory() && !app_.variationActive_ && app_.livePieceAnimationActive_;
    const ChessApp::Board& board = animating ? app_.livePieceAnimationBaseBoard_ : normalBoard;

    const bool fog = app_.FogHidesPieces();
    ChessApp::FogVisibilityMask visible{};
    if (fog)
        visible = app_.BuildFogVisibilityMask(normalBoard, app_.playerColor_);

    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Square square{ row, col };
            if (app_.playableDragging_ && app_.playableDragMoved_ && app_.playableDragFrom_ == square)
                continue;
            if (app_.boardEditDragging_ && app_.boardEditDragFrom_ == square)
                continue;
            const Piece& piece = board[row][col];
            if (piece.type == PieceType::None)
                continue;
            if (fog && piece.color == ChessApp::Opponent(app_.playerColor_) &&
                !visible[static_cast<size_t>(row)][static_cast<size_t>(col)])
                continue;
            pieces_.Draw(painter, piece, SquareRectF(row, col));
        }
    }

    // A piece that moves through the fog is not seen either.
    const bool hidden = fog && app_.livePieceAnimationPiece_.color != app_.playerColor_;
    if (animating && !hidden && app_.livePieceAnimationPiece_.type != PieceType::None)
        pieces_.Draw(painter, app_.livePieceAnimationPiece_, ToQRect(app_.InterpolatedLivePieceRect()));
}

void BoardView::PaintArrow(QPainter& painter, Square from, Square to, const QColor& color)
{
    paint::Arrow(painter, SquareRectF(from.row, from.col).center(), SquareRectF(to.row, to.col).center(), square_, color);
}

void BoardView::PaintPuzzleHint(QPainter& painter)
{
    Square from{};
    Square to{};
    if (!app_.GetPuzzleHint(from, to) || !from.valid())
        return;
    const QColor hint = theme::QualityColor(MoveQualityKind::Great);
    if (to.valid())
    {
        PaintArrow(painter, from, to, WithAlpha(hint, 0.8));
        return;
    }
    const qreal width = std::max<qreal>(3.0, square_ * 0.06);
    painter.setPen(QPen(WithAlpha(hint, 0.95), width));
    painter.setBrush(Qt::NoBrush);
    const qreal inset = width / 2.0;
    painter.drawRect(SquareRectF(from.row, from.col).adjusted(inset, inset, -inset, -inset));
}

void BoardView::PaintArrows(QPainter& painter)
{
    PaintPuzzleHint(painter);
    Square from{};
    Square to{};
    if (app_.GetHintArrow(from, to))
        PaintArrow(painter, from, to, WithAlpha(theme::QualityColor(MoveQualityKind::Best), 0.82));
}

void BoardView::PaintBadge(QPainter& painter)
{
    Square square{};
    MoveQualityKind kind = MoveQualityKind::None;
    bool topMove = false;
    if (app_.GetDisplayedMoveBadge(square, kind, topMove) && square.valid())
        paint::MoveBadge(painter, icons_, boardRect_, SquareRectF(square.row, square.col), kind, topMove);
}

void BoardView::PaintDraggedPiece(QPainter& painter)
{
    Piece piece{};
    QPointF center;
    if (app_.boardEditCopyActive_ && app_.boardEditCopyPiece_.type != PieceType::None)
    {
        piece = app_.boardEditCopyPiece_;
        center = QPointF(app_.boardEditCopyX_, app_.boardEditCopyY_);
    }
    else if (app_.playableDragging_ && app_.playableDragMoved_ && app_.playableDragFrom_.valid())
    {
        piece = app_.playableDragPiece_;
        center = QPointF(app_.playableDragX_, app_.playableDragY_);
    }
    else if (app_.boardEditDragging_ && app_.boardEditDragFrom_.valid())
    {
        piece = app_.boardEditDragPiece_;
        center = QPointF(app_.boardEditDragX_, app_.boardEditDragY_);
    }
    else
    {
        return;
    }

    const qreal size = square_ * 1.08;
    pieces_.Draw(painter, piece, QRectF(center.x() - size / 2.0, center.y() - size / 2.0, size, size));
}

void BoardView::PaintPromotionPicker(QPainter& painter)
{
    if (!app_.pendingPromotionActive_ || !app_.pendingPromotionMove_.to.valid())
        return;

    painter.save();
    painter.setClipPath(paint::BoardOutline(boardRect_));
    painter.fillRect(boardRect_, QColor(0, 0, 0, 115));

    const PieceColor color = app_.pendingPromotionColor_ == PieceColor::Black ? PieceColor::Black : PieceColor::White;
    for (int i = 0; i < 4; ++i)
    {
        const PieceType type = ChessApp::PromotionPieceForPickerIndex(i);
        if (type == PieceType::None)
            continue;
        const QRectF r = ToQRect(app_.PromotionPickerRectForIndex(i));
        const QPointF cursor = mapFromGlobal(QCursor::pos());
        const bool hovered = r.contains(cursor);
        painter.setPen(Qt::NoPen);
        painter.setBrush(hovered ? QColor(0xF6, 0x9B, 0x3A) : QColor(0xB0, 0xB0, 0xB0));
        painter.drawEllipse(r.center(), r.width() * 0.48, r.height() * 0.48);
        const qreal inset = r.width() * (hovered ? 0.04 : 0.12);
        pieces_.Draw(painter, Piece{ type, color }, r.adjusted(inset, inset, -inset, -inset));
    }
    painter.restore();
}

void BoardView::PaintBanner(QPainter& painter)
{
    QString text;
    if (app_.variationActive_)
        text = QStringLiteral("What-if line  •  press Esc to return");
    else if (app_.appMode_ == AppMode::NoOperation)
        text = QStringLiteral("Board editor  •  drag pieces, right-click a square to place or remove");
    if (!text.isEmpty())
        paint::Banner(painter, boardRect_, text);
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------

void BoardView::mousePressEvent(QMouseEvent* event)
{
    setFocus(Qt::MouseFocusReason);
    const QPoint p = event->pos();
    if (event->button() == Qt::LeftButton)
        app_.OnBoardLeftDown(p.x(), p.y());
    else if (event->button() == Qt::RightButton)
        app_.OnBoardRightDown(p.x(), p.y());
    else if (event->button() == Qt::BackButton)
        Q_EMIT navigateRequested(-1);
    else if (event->button() == Qt::ForwardButton)
        Q_EMIT navigateRequested(1);
    update();
}

void BoardView::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
        app_.OnBoardLeftUp(event->pos().x(), event->pos().y());
    unsetCursor();
    update();
}

void BoardView::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
        app_.OnBoardDoubleClick(event->pos().x(), event->pos().y());
    update();
}

void BoardView::mouseMoveEvent(QMouseEvent* event)
{
    if (app_.OnBoardMouseMove(event->pos().x(), event->pos().y()))
        update();
    if (app_.playableDragging_ && app_.playableDragMoved_)
        setCursor(Qt::ClosedHandCursor);
    else if (app_.pendingPromotionActive_)
        update();
}

void BoardView::leaveEvent(QEvent* event)
{
    app_.OnBoardMouseLeave();
    QWidget::leaveEvent(event);
    update();
}

void BoardView::wheelEvent(QWheelEvent* event)
{
    wheelAccumulator_ += event->angleDelta().y();
    while (std::abs(wheelAccumulator_) >= 120)
    {
        const int direction = wheelAccumulator_ > 0 ? -1 : 1;
        wheelAccumulator_ -= wheelAccumulator_ > 0 ? 120 : -120;
        Q_EMIT navigateRequested(direction);
    }
    event->accept();
}

void BoardView::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape)
    {
        app_.OnBoardEscape();
        update();
        return;
    }
    QWidget::keyPressEvent(event);
}
