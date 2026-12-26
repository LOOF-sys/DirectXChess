#pragma once

// Application look: dark Fusion palette, style sheet, board colour themes and
// the Chesskit move-classification colours.

#include "Common.h"
#include "app/AppTypes.h"

namespace theme
{
    // Accent used for selection, focus and highlights (Chesskit main colour).
    inline const QColor kAccent(0x3B, 0x9A, 0xC6);
    inline const QColor kWindow(0x16, 0x18, 0x1B);
    inline const QColor kPanel(0x1E, 0x21, 0x25);
    inline const QColor kPanelAlt(0x25, 0x29, 0x2E);
    inline const QColor kBorder(0x33, 0x38, 0x3E);
    inline const QColor kText(0xE8, 0xEA, 0xED);
    inline const QColor kMutedText(0x9A, 0xA3, 0xAD);

    // The board of what-if lines.
    inline const QColor kGreyLight(0xC4, 0xC4, 0xC4);
    inline const QColor kGreyDark(0x8E, 0x8E, 0x8E);

    struct BoardTheme
    {
        const char* id;
        const char* name;
        QColor light;
        QColor dark;
    };

    // Board colour presets. "brown" matches react-chessboard / Chesskit.
    const std::vector<BoardTheme>& BoardThemes();
    const BoardTheme& BoardThemeById(const QString& id);

    // Applies the Fusion style, the dark palette, the UI font and the style sheet.
    void ApplyApplicationTheme(QApplication& app);

    // Gives a top-level window a dark title bar on Windows 10/11.
    void ApplyDarkTitleBar(QWidget* window);

    QColor QualityColor(MoveQualityKind kind);
    QString QualityLabel(MoveQualityKind kind);
    QString QualityIconFile(MoveQualityKind kind, bool engineTopMove);
}
