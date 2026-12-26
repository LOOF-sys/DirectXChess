// What the GIF and the MP4 export have in common.

#include "app/ChessApp.h"
#include "gui/Theme.h"

#include <QtWidgets/QProgressDialog>

int ChessApp::ReadExportThreadCount()
{
    exportThreadCount_ = ReadIntEdit(exportThreadsEdit_, exportThreadCount_, 1, 64);
    return exportThreadCount_;
}

bool ChessApp::RunExport(const QString& title, int steps, const std::function<bool(const ExportProgress&)>& write)
{
    QProgressDialog dialog(QStringLiteral("Painting and encoding…"), QStringLiteral("Cancel"), 0, steps, view_ ? view_->DialogParent() : nullptr);
    dialog.setWindowTitle(title);
    dialog.setWindowModality(Qt::ApplicationModal);
    dialog.setMinimumDuration(300);
    dialog.setMinimumWidth(360);
    dialog.setAutoReset(false);
    theme::ApplyDarkTitleBar(&dialog);
    // setValue() also keeps the window alive while the export runs.
    return write([&dialog](int step) {
        dialog.setValue(step);
        return !dialog.wasCanceled();
        });
}

std::wstring ChessApp::ExportFileSummary(const std::wstring& path)
{
    WIN32_FILE_ATTRIBUTE_DATA data{};
    std::wstring name = path.substr(path.find_last_of(L"\\/") + 1);
    if (GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data))
    {
        const double megabytes = (static_cast<double>(data.nFileSizeHigh) * 4294967296.0 + data.nFileSizeLow) / 1048576.0;
        wchar_t size[32]{};
        swprintf_s(size, L" (%.1f MB)", megabytes);
        name += size;
    }
    return name;
}
