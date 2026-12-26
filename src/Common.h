#pragma once

// Shared system/standard-library includes and small macros used everywhere.

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <d2d1.h>
#include <wincodec.h>
#include <mmsystem.h>
#include <dsound.h>
#include <wrl/client.h>
#include <uxtheme.h>
#include <dwmapi.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <codecapi.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdlib>
#include <cctype>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iomanip>
#include <deque>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <random>
#include <limits>
#include <unordered_map>
#include <memory>
#include <optional>
#include <iterator>
#include <ctime>
#include <utility>
#include <map>
#include <set>
#include <string_view>

// rpcndr.h defines `small` as a macro, which breaks ordinary identifiers.
#undef small

// Qt (Widgets + Svg). QT_NO_KEYWORDS is set by the build, so GUI code uses
// Q_SIGNALS / Q_SLOTS / Q_EMIT.
#include <QtCore/QObject>
#include <QtCore/QPointer>
#include <QtCore/QSettings>
#include <QtCore/QString>
#include <QtCore/QTimer>
#include <QtGui/QColor>
#include <QtGui/QFont>
#include <QtGui/QFontMetrics>
#include <QtGui/QPainter>
#include <QtGui/QPainterPath>
#include <QtGui/QPixmap>
#include <QtWidgets/QAbstractButton>
#include <QtWidgets/QAction>
#include <QtWidgets/QApplication>
#include <QtWidgets/QCheckBox>
#include <QtWidgets/QComboBox>
#include <QtWidgets/QDialog>
#include <QtWidgets/QFormLayout>
#include <QtWidgets/QGridLayout>
#include <QtWidgets/QGroupBox>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QLineEdit>
#include <QtWidgets/QMenu>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QPlainTextEdit>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QRadioButton>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QSpinBox>
#include <QtWidgets/QToolButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QWidget>

using Microsoft::WRL::ComPtr;

#define HR_CHECK(x) do { HRESULT _hr = (x); if (FAILED(_hr)) return _hr; } while (0)

inline constexpr const char* kRemotePlayBuild =
    "ChesskitUiMp4Export_v114_1_NetworkPlayMega_20260804";
