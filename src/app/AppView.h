#pragma once

// The window that hosts ChessApp. ChessApp only talks to its user interface
// through this interface plus the control handles it owns, so the game/engine
// code never depends on a concrete window class.

#include "Common.h"

class PieceSet;
class QualityIcons;

class AppView
{
public:
    virtual ~AppView() = default;

    // Repaint the board and refresh every panel. Safe to call from any thread;
    // repeated calls before the refresh runs are coalesced.
    virtual void ScheduleRefresh() = 0;

    // Parent widget for dialogs and message boxes.
    virtual QWidget* DialogParent() = 0;

    // Native handle of the top-level window (file dialogs, DirectSound).
    virtual HWND MainWindowHandle() = 0;

    // How the board looks at the moment, for the GIF and MP4 export.
    struct BoardLook
    {
        PieceSet& pieces;
        QualityIcons& icons;
        QColor light;
        QColor dark;
        bool coordinates;
    };
    virtual BoardLook CurrentBoardLook() = 0;

    // Converts a point in board-view coordinates to global screen coordinates.
    virtual QPoint BoardPointToGlobal(int x, int y) = 0;
};
