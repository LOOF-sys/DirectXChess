#include "gui/PuzzlePanel.h"

#include "app/ChessApp.h"
#include "gui/Theme.h"

#include <QtWidgets/QShortcut>

namespace
{
    // The range in which the generator finds puzzles in reasonable time.
    constexpr int kEasiest = 600;
    constexpr int kHardest = 2600;

    QFrame* MakeCard(QVBoxLayout* outer, QVBoxLayout*& inner)
    {
        auto* card = new QFrame;
        card->setProperty("card", true);
        inner = new QVBoxLayout(card);
        inner->setContentsMargins(14, 12, 14, 12);
        inner->setSpacing(8);
        outer->addWidget(card);
        return card;
    }

    QLabel* MakeText(QVBoxLayout* layout, const char* style = nullptr)
    {
        auto* label = new QLabel;
        label->setWordWrap(true);
        if (style)
            label->setProperty(style, true);
        layout->addWidget(label);
        return label;
    }

    // As tall as its content if there is room, otherwise it scrolls.
    class FittingScrollArea : public QScrollArea
    {
    public:
        FittingScrollArea()
        {
            setWidgetResizable(true);
            setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        }
        QSize sizeHint() const override
        {
            const int frame = 2 * frameWidth();
            return QSize(200, widget() ? widget()->heightForWidth(std::max(100, width() - frame)) + frame : 60);
        }
        QSize minimumSizeHint() const override { return QSize(100, 60); }

    protected:
        void resizeEvent(QResizeEvent* event) override
        {
            QScrollArea::resizeEvent(event);
            if (event->size().width() != event->oldSize().width())
                updateGeometry();
        }
    };

    QPixmap SideDot(bool white, qreal ratio)
    {
        QPixmap pixmap(qRound(14 * ratio), qRound(14 * ratio));
        pixmap.setDevicePixelRatio(ratio);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(QPen(QColor(0x9A, 0xA3, 0xAD), 1.0));
        painter.setBrush(white ? QColor(0xF5, 0xF5, 0xF5) : QColor(0x14, 0x14, 0x14));
        painter.drawEllipse(QRectF(1.0, 1.0, 12.0, 12.0));
        return pixmap;
    }

    QString ProgressDots(int found, int total)
    {
        QString text;
        for (int i = 0; i < total; ++i)
        {
            const QColor color = i < found ? theme::QualityColor(MoveQualityKind::Best) : QColor(0x4A, 0x50, 0x57);
            text += QStringLiteral("<span style=\"color:%1; font-size:15pt;\">&#9679;</span> ").arg(color.name());
        }
        return text;
    }
}

PuzzlePanel::PuzzlePanel(ChessApp& app, QWidget* parent)
    : QWidget(parent), app_(app)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    BuildSettings(layout);
    BuildTask(layout);
    BuildExplanation(layout);
}

void PuzzlePanel::BuildSettings(QVBoxLayout* layout)
{
    auto* row = new QHBoxLayout;
    row->setSpacing(8);
    rating_ = new QSpinBox;
    rating_->setRange(kEasiest, kHardest);
    rating_->setSingleStep(50);
    rating_->setValue(1500);
    rating_->setPrefix(QStringLiteral("Elo "));
    rating_->setKeyboardTracking(false);
    rating_->setMinimumWidth(96);
    rating_->setToolTip(QStringLiteral("Difficulty on the Lichess puzzle scale, %1 to %2.\n"
        "Higher ratings mean moves that are harder to find and longer solutions.").arg(kEasiest).arg(kHardest));
    kind_ = new QComboBox;
    // The order after "Any kind" is that of puzzles::PuzzleKind.
    kind_->addItems({ QStringLiteral("Any kind"), QStringLiteral("Checkmate"), QStringLiteral("Win material"),
        QStringLiteral("Positional advantage"), QStringLiteral("Hold the balance") });
    next_ = new QPushButton(QStringLiteral("New puzzle"));
    next_->setProperty("accent", true);
    next_->setToolTip(QStringLiteral("Get a puzzle with these settings (Ctrl+N)"));
    row->addWidget(rating_);
    row->addWidget(kind_, 1);
    row->addWidget(next_);
    layout->addLayout(row);

    connect(rating_, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int) { ApplySettings(); });
    connect(kind_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { ApplySettings(); });
    connect(next_, &QPushButton::clicked, this, &PuzzlePanel::AskForPuzzle);
    // Type a rating, press Enter, get a puzzle.
    for (const Qt::Key key : { Qt::Key_Return, Qt::Key_Enter })
    {
        auto* enter = new QShortcut(QKeySequence(key), rating_);
        enter->setContext(Qt::WidgetWithChildrenShortcut);
        connect(enter, &QShortcut::activated, this, &PuzzlePanel::AskForPuzzle);
    }
}

void PuzzlePanel::AskForPuzzle()
{
    CommitSettings();
    app_.NextPuzzle();
}

void PuzzlePanel::BuildTask(QVBoxLayout* layout)
{
    QVBoxLayout* card = nullptr;
    MakeCard(layout, card);

    sideRow_ = new QWidget;
    auto* side = new QHBoxLayout(sideRow_);
    side->setContentsMargins(0, 0, 0, 0);
    side->setSpacing(7);
    sideDot_ = new QLabel;
    side_ = new QLabel;
    side_->setProperty("muted", true);
    estimate_ = new QLabel;
    estimate_->setProperty("muted", true);
    estimate_->setToolTip(QStringLiteral("Estimated from how hard the moves are to find.\n"
        "For a single puzzle the estimate is typically off by about 250 points."));
    side->addWidget(sideDot_);
    side->addWidget(side_);
    side->addStretch(1);
    side->addWidget(estimate_);
    card->addWidget(sideRow_);

    headline_ = MakeText(card, "headline");
    task_ = MakeText(card);
    progress_ = MakeText(card);
    progress_->setTextFormat(Qt::RichText);
    busy_ = new QProgressBar;
    busy_->setRange(0, 0);
    busy_->setTextVisible(false);
    busy_->setFixedHeight(6);
    card->addWidget(busy_);
    praise_ = MakeText(card);
    praise_->setProperty("tone", QStringLiteral("good"));
    correction_ = MakeText(card);
    correction_->setProperty("tone", QStringLiteral("bad"));

    auto* buttons = new QHBoxLayout;
    buttons->setSpacing(8);
    const auto add = [&](const QString& text, const QString& tip, void (ChessApp::*action)()) {
        auto* button = new QPushButton(text);
        button->setToolTip(tip);
        connect(button, &QPushButton::clicked, this, [this, action]() { (app_.*action)(); });
        buttons->addWidget(button);
        return button;
    };
    hint_ = add(QStringLiteral("Hint"), QStringLiteral("Show which piece to move; press again for the move (H)"), &ChessApp::GivePuzzleHint);
    solution_ = add(QStringLiteral("Show solution"), QStringLiteral("Play the solution on the board"), &ChessApp::ShowPuzzleSolution);
    retry_ = add(QStringLiteral("Try again"), QStringLiteral("Start this puzzle over"), &ChessApp::RetryPuzzle);
    analyze_ = add(QStringLiteral("Analyze"), QStringLiteral("Open the position in Analysis mode"), &ChessApp::AnalyzePuzzle);
    stop_ = add(QStringLiteral("Stop"), QStringLiteral("Stop looking for a puzzle"), &ChessApp::StopPuzzleSearch);
    buttons->addStretch(1);
    card->addLayout(buttons);
    score_ = MakeText(card, "muted");
}

void PuzzlePanel::BuildExplanation(QVBoxLayout* layout)
{
    auto* content = new QWidget;
    auto* card = new QVBoxLayout(content);
    card->setContentsMargins(14, 12, 14, 12);
    card->setSpacing(8);
    explanation_ = new FittingScrollArea;
    explanation_->setProperty("card", true);
    explanation_->setWidget(content);
    layout->addWidget(explanation_);
    themes_ = MakeText(card, "accentText");
    notes_ = MakeText(card);
    notes_->setTextFormat(Qt::RichText);
    notes_->setTextInteractionFlags(Qt::TextSelectableByMouse);
}

void PuzzlePanel::SetSettings(int rating, int kind)
{
    const QSignalBlocker blockRating(rating_);
    const QSignalBlocker blockKind(kind_);
    rating_->setValue(rating);
    kind_->setCurrentIndex(std::max(0, std::min(kind_->count() - 1, kind)));
    ApplySettings();
}

void PuzzlePanel::ApplySettings()
{
    puzzles::PuzzleGenerator::Kinds kinds{};
    for (size_t i = 0; i < kinds.size(); ++i)
        kinds[i] = Kind() == 0 || Kind() == static_cast<int>(i) + 1;
    app_.SetPuzzleSettings(Rating(), kinds);
}

void PuzzlePanel::Refresh()
{
    const PuzzlePanelView view = app_.CurrentPuzzlePanelView();
    setVisible(view.visible);
    if (!view.visible)
        return;

    const auto show = [](QLabel* label, const QString& text) {
        label->setText(text);
        label->setVisible(!text.isEmpty());
    };
    sideRow_->setVisible(view.hasPuzzle);
    if (view.hasPuzzle)
    {
        const QString side = view.whiteToMove ? QStringLiteral("White to move") : QStringLiteral("Black to move");
        if (side_->text() != side)
        {
            side_->setText(side);
            sideDot_->setPixmap(SideDot(view.whiteToMove, devicePixelRatioF()));
        }
        estimate_->setText(QStringLiteral("rated about %1").arg(view.rating / 10 * 10));
    }
    show(headline_, ToQString(view.headline));
    show(task_, ToQString(view.task));
    show(progress_, view.hasPuzzle ? ProgressDots(view.movesFound, view.movesTotal) : QString());
    busy_->setVisible(view.waiting);

    show(praise_, view.messageIsGood ? ToQString(view.message) : QString());
    show(correction_, view.messageIsGood ? QString() : ToQString(view.message));

    hint_->setVisible(view.canHelp);
    solution_->setVisible(view.canHelp);
    retry_->setVisible(view.finished);
    analyze_->setVisible(view.finished);
    stop_->setVisible(view.waiting);
    show(score_, ToQString(view.score));

    QStringList themes;
    for (const std::wstring& theme : view.themes)
        themes << ToQString(theme);
    show(themes_, themes.join(QStringLiteral("  \u2022  ")));
    QString notes;
    for (const std::wstring& note : view.notes)
        notes += QStringLiteral("<p style=\"margin:0 0 7px 0;\">%1</p>").arg(ToQString(note).toHtmlEscaped());
    if (notes_->text() != notes)
    {
        show(notes_, notes);
        explanation_->updateGeometry();
    }
    explanation_->setVisible(view.finished && !notes.isEmpty());
}
