#include "gui/Theme.h"

#include <QtCore/QCoreApplication>
#include <QtCore/QDir>
#include <QtGui/QPalette>
#include <QtWidgets/QStyleFactory>

namespace theme
{
    const std::vector<BoardTheme>& BoardThemes()
    {
        static const std::vector<BoardTheme> themes = {
            { "brown", "Brown (Chesskit)", QColor(0xF0, 0xD9, 0xB5), QColor(0xB5, 0x88, 0x63) },
            { "blue", "Blue", QColor(0xDE, 0xE3, 0xE6), QColor(0x8C, 0xA2, 0xAD) },
            { "green", "Green", QColor(0xEB, 0xEC, 0xD0), QColor(0x73, 0x95, 0x52) },
            { "grey", "Slate", QColor(0xD9, 0xDC, 0xE0), QColor(0x86, 0x8E, 0x99) },
            { "purple", "Purple", QColor(0xE8, 0xE0, 0xF0), QColor(0x8E, 0x76, 0xB0) },
        };
        return themes;
    }

    const BoardTheme& BoardThemeById(const QString& id)
    {
        for (const BoardTheme& entry : BoardThemes())
        {
            if (id == QLatin1String(entry.id))
                return entry;
        }
        return BoardThemes().front();
    }

    void ApplyApplicationTheme(QApplication& app)
    {
        app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

        QPalette palette;
        palette.setColor(QPalette::Window, kWindow);
        palette.setColor(QPalette::WindowText, kText);
        palette.setColor(QPalette::Base, QColor(0x12, 0x14, 0x17));
        palette.setColor(QPalette::AlternateBase, kPanelAlt);
        palette.setColor(QPalette::ToolTipBase, QColor(0x2A, 0x2E, 0x33));
        palette.setColor(QPalette::ToolTipText, kText);
        palette.setColor(QPalette::PlaceholderText, kMutedText);
        palette.setColor(QPalette::Text, kText);
        palette.setColor(QPalette::Button, QColor(0x2A, 0x2E, 0x33));
        palette.setColor(QPalette::ButtonText, kText);
        palette.setColor(QPalette::BrightText, QColor(0xFF, 0x6B, 0x6B));
        palette.setColor(QPalette::Link, kAccent);
        palette.setColor(QPalette::Highlight, kAccent);
        palette.setColor(QPalette::HighlightedText, Qt::white);
        palette.setColor(QPalette::Light, QColor(0x3A, 0x3F, 0x45));
        palette.setColor(QPalette::Midlight, QColor(0x30, 0x35, 0x3A));
        palette.setColor(QPalette::Mid, QColor(0x26, 0x2A, 0x2F));
        palette.setColor(QPalette::Dark, QColor(0x10, 0x12, 0x14));
        palette.setColor(QPalette::Shadow, QColor(0x05, 0x05, 0x06));

        const QColor disabledText(0x6B, 0x72, 0x7A);
        palette.setColor(QPalette::Disabled, QPalette::WindowText, disabledText);
        palette.setColor(QPalette::Disabled, QPalette::Text, disabledText);
        palette.setColor(QPalette::Disabled, QPalette::ButtonText, disabledText);
        palette.setColor(QPalette::Disabled, QPalette::Highlight, QColor(0x3A, 0x3F, 0x45));
        palette.setColor(QPalette::Disabled, QPalette::Base, QColor(0x17, 0x19, 0x1C));
        app.setPalette(palette);

        QFont font(QStringLiteral("Segoe UI"));
        font.setPointSizeF(9.5);
        font.setStyleStrategy(QFont::PreferAntialias);
        app.setFont(font);

        QString styleSheet = QStringLiteral(R"(
QMainWindow, QDialog { background: #16181b; }
QMainWindow::separator { background: #16181b; width: 6px; height: 6px; }
QMainWindow::separator:hover { background: #3b9ac6; }

QToolTip { color: #e8eaed; background: #2a2e33; border: 1px solid #3a3f45; padding: 4px 6px; }

QMenuBar { background: #16181b; color: #e8eaed; border-bottom: 1px solid #23272b; }
QMenuBar::item { padding: 5px 10px; background: transparent; border-radius: 4px; }
QMenuBar::item:selected { background: #2a2e33; }
QMenu { background: #1e2125; color: #e8eaed; border: 1px solid #33383e; padding: 4px; }
QMenu::item { padding: 6px 28px 6px 24px; border-radius: 4px; }
QMenu::item:selected { background: #2f5f78; }
QMenu::item:disabled { color: #6b727a; }
QMenu::separator { height: 1px; background: #33383e; margin: 4px 8px; }

QToolBar { background: #16181b; border: none; border-bottom: 1px solid #23272b; padding: 4px 6px; spacing: 4px; }
QToolBar::separator { background: #33383e; width: 1px; margin: 4px 6px; }
QToolButton { color: #e8eaed; background: transparent; border: 1px solid transparent; border-radius: 6px; padding: 5px 8px; }
QToolButton:hover { background: #2a2e33; border-color: #33383e; }
QToolButton:pressed { background: #33383e; }
QToolButton:checked { background: #23465a; border-color: #3b9ac6; }
QToolButton:disabled { color: #5c636b; }

QDockWidget { color: #9aa3ad; font-weight: 600; }
QDockWidget::title { background: #16181b; padding: 6px 10px; text-align: left; }

QTabWidget::pane { border: 1px solid #2a2e33; border-radius: 8px; top: -1px; background: #1e2125; }
QTabBar::tab { background: transparent; color: #9aa3ad; padding: 7px 14px; border: none; border-bottom: 2px solid transparent; margin-right: 2px; }
QTabBar::tab:selected { color: #e8eaed; border-bottom: 2px solid #3b9ac6; }
QTabBar::tab:hover:!selected { color: #d0d5da; }

QGroupBox { background: #1e2125; border: 1px solid #2c3035; border-radius: 8px; margin-top: 18px; padding: 10px 10px 8px 10px; }
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 10px; padding: 0 4px; color: #9aa3ad; font-weight: 600; }

QLabel { color: #e8eaed; }
QLabel[muted="true"] { color: #9aa3ad; }
QLabel[heading="true"] { color: #e8eaed; font-weight: 600; font-size: 10.5pt; }

QLabel[headline="true"] { color: #e8eaed; font-weight: 600; font-size: 14pt; }
QLabel[accentText="true"] { color: #6fc0e4; font-weight: 600; }
QLabel[tone="good"] { background: #17301f; border: 1px solid #2f6b3f; border-radius: 6px; padding: 6px 10px; }
QLabel[tone="bad"] { background: #381a1d; border: 1px solid #8a3a41; border-radius: 6px; padding: 6px 10px; }
QFrame[card="true"] { background: #1e2125; border: 1px solid #33383e; border-radius: 8px; }
QProgressBar { background: #33383e; border: none; border-radius: 3px; }
QProgressBar::chunk { background: #3b9ac6; border-radius: 3px; }

QPushButton { background: #2a2e33; color: #e8eaed; border: 1px solid #3a3f45; border-radius: 6px; padding: 5px 12px; min-height: 18px; }
QPushButton:hover { background: #32373c; border-color: #4a5057; }
QPushButton:pressed { background: #26292d; }
QPushButton:disabled { color: #5c636b; background: #1f2226; border-color: #2a2e33; }
QPushButton[accent="true"] { background: #2f7fa5; border-color: #3b9ac6; color: #ffffff; font-weight: 600; }
QPushButton[accent="true"]:hover { background: #3690bb; }
QPushButton[segment="true"] { border-radius: 0px; padding: 5px 10px; }
QPushButton[segment="true"]:checked { background: #23465a; border-color: #3b9ac6; color: #ffffff; }

QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QPlainTextEdit {
    background: #121417; color: #e8eaed; border: 1px solid #33383e; border-radius: 6px; padding: 4px 6px;
    selection-background-color: #3b9ac6; }
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus, QPlainTextEdit:focus { border-color: #3b9ac6; }
QLineEdit:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled, QComboBox:disabled { color: #5c636b; background: #17191c; border-color: #26292d; }
QComboBox::drop-down { border: none; width: 22px; }
QComboBox QAbstractItemView { background: #1e2125; color: #e8eaed; border: 1px solid #33383e; selection-background-color: #2f5f78; outline: 0; }
QSpinBox::up-button, QSpinBox::down-button, QDoubleSpinBox::up-button, QDoubleSpinBox::down-button { width: 16px; border: none; background: transparent; }

QCheckBox, QRadioButton { color: #e8eaed; spacing: 7px; }
QCheckBox:disabled, QRadioButton:disabled { color: #5c636b; }

QScrollArea { background: transparent; border: none; }
QScrollArea > QWidget > QWidget { background: transparent; }
QScrollBar:vertical { background: transparent; width: 10px; margin: 2px; }
QScrollBar::handle:vertical { background: #3a3f45; border-radius: 3px; min-height: 28px; }
QScrollBar::handle:vertical:hover { background: #4a5057; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 2px; }
QScrollBar::handle:horizontal { background: #3a3f45; border-radius: 3px; min-width: 28px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0px; height: 0px; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

QCheckBox::indicator, QRadioButton::indicator { width: 16px; height: 16px; }
QCheckBox::indicator { border: 1px solid #5c636b; border-radius: 4px; background: #121417; }
QCheckBox::indicator:hover, QRadioButton::indicator:hover { border-color: #3b9ac6; }
QCheckBox::indicator:checked { background: #3b9ac6; border-color: #3b9ac6; image: url("%ASSETS%/ui/check.svg"); }
QCheckBox::indicator:disabled { border-color: #33383e; background: #17191c; }
QCheckBox::indicator:checked:disabled { background: #2b4655; border-color: #2b4655; }
QRadioButton::indicator { border: 1px solid #5c636b; border-radius: 9px; background: #121417; }
QRadioButton::indicator:checked { border-color: #3b9ac6; image: url("%ASSETS%/ui/radio.svg"); }
QRadioButton::indicator:disabled { border-color: #33383e; background: #17191c; }

QSpinBox, QDoubleSpinBox { padding-right: 22px; }
QSpinBox::up-button, QDoubleSpinBox::up-button { subcontrol-origin: border; subcontrol-position: top right; width: 20px; border: none; background: transparent; }
QSpinBox::down-button, QDoubleSpinBox::down-button { subcontrol-origin: border; subcontrol-position: bottom right; width: 20px; border: none; background: transparent; }
QSpinBox::up-button:hover, QSpinBox::down-button:hover, QDoubleSpinBox::up-button:hover, QDoubleSpinBox::down-button:hover { background: #2a2e33; }
QSpinBox::up-arrow, QDoubleSpinBox::up-arrow { image: url("%ASSETS%/ui/chevron-up.svg"); width: 10px; height: 10px; }
QSpinBox::down-arrow, QDoubleSpinBox::down-arrow { image: url("%ASSETS%/ui/chevron-down.svg"); width: 10px; height: 10px; }
QSpinBox::up-arrow:disabled, QDoubleSpinBox::up-arrow:disabled { image: url("%ASSETS%/ui/chevron-up-disabled.svg"); }
QSpinBox::down-arrow:disabled, QDoubleSpinBox::down-arrow:disabled { image: url("%ASSETS%/ui/chevron-down-disabled.svg"); }
QComboBox::down-arrow { image: url("%ASSETS%/ui/chevron-down.svg"); width: 11px; height: 11px; }
QComboBox::down-arrow:disabled { image: url("%ASSETS%/ui/chevron-down-disabled.svg"); }
QToolButton::menu-button { border: none; background: transparent; width: 16px; border-top-right-radius: 6px; border-bottom-right-radius: 6px; }
QToolButton::menu-button:hover { background: #33383e; }
QToolButton::menu-arrow { image: url("%ASSETS%/ui/chevron-down.svg"); width: 10px; height: 10px; }
QToolButton::menu-indicator { image: url("%ASSETS%/ui/chevron-down.svg"); width: 10px; height: 10px; subcontrol-position: right center; subcontrol-origin: padding; }
QToolButton[popupMode="2"] { padding-right: 20px; }
QDockWidget::close-button, QDockWidget::float-button { border: none; background: transparent; padding: 2px; border-radius: 4px; }
QDockWidget::close-button:hover, QDockWidget::float-button:hover { background: #2a2e33; }

QStatusBar { background: #121417; color: #9aa3ad; border-top: 1px solid #23272b; }
QStatusBar QLabel { color: #9aa3ad; padding: 0 6px; }
QStatusBar QLabel[primary="true"] { color: #e8eaed; font-weight: 600; }
QSplitter::handle { background: #16181b; }
)");
        const QString assets = QDir::fromNativeSeparators(QCoreApplication::applicationDirPath() + QStringLiteral("/assets"));
        styleSheet.replace(QStringLiteral("%ASSETS%"), assets);
        app.setStyleSheet(styleSheet);
    }

    void ApplyDarkTitleBar(QWidget* window)
    {
        if (!window)
            return;
        const HWND hwnd = reinterpret_cast<HWND>(window->winId());
        BOOL enabled = TRUE;
        // 20 is DWMWA_USE_IMMERSIVE_DARK_MODE; 19 is the pre-20H1 value.
        if (FAILED(DwmSetWindowAttribute(hwnd, 20, &enabled, sizeof(enabled))))
            DwmSetWindowAttribute(hwnd, 19, &enabled, sizeof(enabled));
    }

    QColor QualityColor(MoveQualityKind kind)
    {
        switch (kind)
        {
        case MoveQualityKind::Brilliant: return QColor(0x19, 0xD4, 0xAF);
        case MoveQualityKind::Great: return QColor(0x38, 0x94, 0xEB);
        case MoveQualityKind::Best: return QColor(0x22, 0xAC, 0x38);
        case MoveQualityKind::Excellent: return QColor(0x22, 0xAC, 0x38);
        case MoveQualityKind::Good: return QColor(0x74, 0xB0, 0x38);
        case MoveQualityKind::ByTheBook: return QColor(0xDB, 0xAC, 0x86);
        case MoveQualityKind::Inaccuracy: return QColor(0xF2, 0xBE, 0x1F);
        case MoveQualityKind::Mistake: return QColor(0xE6, 0x9F, 0x00);
        case MoveQualityKind::Blunder: return QColor(0xDF, 0x53, 0x53);
        case MoveQualityKind::AnalysisUnavailable: return QColor(0x85, 0x8B, 0x91);
        default: return QColor(0xFA, 0xD5, 0x41);
        }
    }

    QString QualityLabel(MoveQualityKind kind)
    {
        switch (kind)
        {
        case MoveQualityKind::Brilliant: return QStringLiteral("Brilliant");
        case MoveQualityKind::Great: return QStringLiteral("Perfect");
        case MoveQualityKind::Best: return QStringLiteral("Best");
        case MoveQualityKind::Excellent: return QStringLiteral("Excellent");
        case MoveQualityKind::Good: return QStringLiteral("Okay");
        case MoveQualityKind::ByTheBook: return QStringLiteral("Opening");
        case MoveQualityKind::Inaccuracy: return QStringLiteral("Inaccuracy");
        case MoveQualityKind::Mistake: return QStringLiteral("Mistake");
        case MoveQualityKind::Blunder: return QStringLiteral("Blunder");
        case MoveQualityKind::AnalysisUnavailable: return QStringLiteral("Unavailable");
        default: return QString();
        }
    }

    QString QualityIconFile(MoveQualityKind kind, bool engineTopMove)
    {
        if (engineTopMove && kind == MoveQualityKind::Best)
            return QStringLiteral("best.png");
        switch (kind)
        {
        case MoveQualityKind::ByTheBook: return QStringLiteral("opening.png");
        case MoveQualityKind::Brilliant: return QStringLiteral("splendid.png");
        case MoveQualityKind::Best: return QStringLiteral("best.png");
        case MoveQualityKind::Excellent: return QStringLiteral("excellent.png");
        case MoveQualityKind::Great: return QStringLiteral("perfect.png");
        case MoveQualityKind::Good: return QStringLiteral("okay.png");
        case MoveQualityKind::Inaccuracy: return QStringLiteral("inaccuracy.png");
        case MoveQualityKind::Mistake: return QStringLiteral("mistake.png");
        case MoveQualityKind::Blunder: return QStringLiteral("blunder.png");
        case MoveQualityKind::AnalysisUnavailable: return QStringLiteral("forced.png");
        default: return QString();
        }
    }
}
