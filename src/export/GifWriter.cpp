// Animated GIF writing via WIC.

#include "app/ChessApp.h"
#include "export/FramePipeline.h"

namespace
{
    // Maps colours to the closest entry of the palette. A video of a game uses
    // the same few hundred colours again and again, so the answers are kept.
    class GifColors
    {
    public:
        explicit GifColors(IWICPalette* palette)
        {
            UINT count = 0;
            if (SUCCEEDED(palette->GetColorCount(&count)) && count > 0)
            {
                colors_.resize(count);
                palette->GetColors(count, colors_.data(), &count);
                colors_.resize(count);
            }
        }

        std::vector<BYTE> Map(const QImage& image, const QRect& area)
        {
            std::vector<BYTE> indexes;
            indexes.reserve(static_cast<size_t>(area.width()) * static_cast<size_t>(area.height()));
            QRgb last = 0;
            BYTE lastIndex = 0;
            for (int y = area.top(); y <= area.bottom(); ++y)
            {
                const QRgb* row = reinterpret_cast<const QRgb*>(image.constScanLine(y));
                for (int x = area.left(); x <= area.right(); ++x)
                {
                    const QRgb color = row[x] | 0xFF000000u;
                    if (color != last)
                    {
                        last = color;
                        lastIndex = Closest(color);
                    }
                    indexes.push_back(lastIndex);
                }
            }
            return indexes;
        }

    private:
        BYTE Closest(QRgb color)
        {
            const auto known = known_.find(color);
            if (known != known_.end())
                return known->second;
            size_t best = 0;
            int bestDistance = std::numeric_limits<int>::max();
            for (size_t i = 0; i < colors_.size() && bestDistance > 0; ++i)
            {
                const int red = qRed(color) - qRed(colors_[i]);
                const int green = qGreen(color) - qGreen(colors_[i]);
                const int blue = qBlue(color) - qBlue(colors_[i]);
                const int distance = 3 * red * red + 6 * green * green + blue * blue;
                if (distance < bestDistance)
                {
                    bestDistance = distance;
                    best = i;
                }
            }
            return known_.emplace(color, static_cast<BYTE>(best)).first->second;
        }

        std::vector<WICColor> colors_;
        std::unordered_map<QRgb, BYTE> known_;
    };
}

void ChessApp::GifSetLoopMetadata(IWICBitmapEncoder* encoder)
{
    if (!encoder)
        return;

    ComPtr<IWICMetadataQueryWriter> writer;
    if (FAILED(encoder->GetMetadataQueryWriter(writer.GetAddressOf())) || !writer)
        return;

    BYTE application[] = { 'N', 'E', 'T', 'S', 'C', 'A', 'P', 'E', '2', '.', '0' };
    PROPVARIANT value{};
    value.vt = VT_VECTOR | VT_UI1;
    value.caub.cElems = static_cast<ULONG>(sizeof(application));
    value.caub.pElems = application;
    writer->SetMetadataByName(L"/appext/application", &value);

    BYTE loopData[] = { 3, 1, 0, 0 };
    value = PROPVARIANT{};
    value.vt = VT_VECTOR | VT_UI1;
    value.caub.cElems = static_cast<ULONG>(sizeof(loopData));
    value.caub.pElems = loopData;
    writer->SetMetadataByName(L"/appext/data", &value);
}

void ChessApp::GifSetPgnMetadata(IWICBitmapEncoder* encoder, const std::string& pgn)
{
    if (!encoder || pgn.empty())
        return;

    ComPtr<IWICMetadataQueryWriter> writer;
    if (FAILED(encoder->GetMetadataQueryWriter(writer.GetAddressOf())) || !writer)
        return;

    std::string payload = "DIRECTXCHESS_PGN_V1\n" + pgn;
    PROPVARIANT value{};
    value.vt = VT_LPSTR;
    value.pszVal = const_cast<LPSTR>(payload.c_str());
    writer->SetMetadataByName(L"/commentext/TextEntry", &value);
}

void ChessApp::GifSetFrameMetadata(IWICBitmapFrameEncode* frame, UINT delayCentiseconds, const QPoint& position)
{
    if (!frame)
        return;

    ComPtr<IWICMetadataQueryWriter> writer;
    if (FAILED(frame->GetMetadataQueryWriter(writer.GetAddressOf())) || !writer)
        return;

    PROPVARIANT value{};
    value.vt = VT_UI2;
    value.uiVal = static_cast<USHORT>(std::min<UINT>(delayCentiseconds, 65535));
    writer->SetMetadataByName(L"/grctlext/Delay", &value);

    value = PROPVARIANT{};
    value.vt = VT_UI1;
    value.bVal = 1;
    writer->SetMetadataByName(L"/grctlext/Disposal", &value);

    value = PROPVARIANT{};
    value.vt = VT_UI2;
    value.uiVal = static_cast<USHORT>(position.x());
    writer->SetMetadataByName(L"/imgdesc/Left", &value);
    value.uiVal = static_cast<USHORT>(position.y());
    writer->SetMetadataByName(L"/imgdesc/Top", &value);
}

int ChessApp::GifFrameDelayMs(const std::vector<ExportFrame>& frames, size_t index) const
{
    const ExportFrame& frame = frames[index];
    const bool last = index + 1 == frames.size();
    int delay = gifExportMoveDelayMs_;
    if (index == 0)
        delay = gifExportStartDelayMs_;
    if (last && !frame.bestLine)
        delay = frames.size() == 1 ? std::max(gifExportStartDelayMs_, gifExportFinalDelayMs_) : gifExportFinalDelayMs_;

    double factor = 1.0;
    if (index > 0 && frame.qualityKind == MoveQualityKind::Brilliant)
        factor = gifExportBrilliantPauseMultiplier_;
    else if (index > 0 && frame.qualityKind == MoveQualityKind::Blunder)
    {
        // A blunder stays for a second, whatever the usual time per move is.
        delay = last ? std::max(delay, 1000) : 1000;
        factor = gifExportBlunderPauseMultiplier_;
    }
    factor *= frame.holdMultiplier;
    if (std::isfinite(factor) && factor > 0.0)
        delay = static_cast<int>(std::lround(delay * factor));
    if (last && frame.bestLine)
        delay = std::max(delay, gifExportFinalDelayMs_);
    return ClampInt(delay, 20, 655350);
}

bool ChessApp::BuildGifPalette(const FramePainter& painter, const std::vector<ExportFrame>& frames, ComPtr<IWICPalette>& palette) const
{
    // One palette for the whole animation: Discord and some converters garble
    // GIFs in which every frame brings its own. It is made from frames that
    // differ as much as possible: every classification, the gray board, a check
    // and some in between.
    std::set<size_t> samples{ 0, frames.size() - 1 };
    std::set<int> kinds;
    bool gray = false;
    bool check = false;
    for (size_t i = 0; i < frames.size(); ++i)
    {
        const ExportFrame& frame = frames[i];
        const bool newKind = !frame.tween && kinds.insert(static_cast<int>(frame.qualityKind)).second;
        if (newKind || (frame.bestLine && !gray) || (frame.checkedKing.valid() && !check))
            samples.insert(i);
        gray = gray || frame.bestLine;
        check = check || frame.checkedKing.valid();
    }
    for (size_t i = 1; i < 6; ++i)
        samples.insert(frames.size() * i / 6);

    std::unordered_map<QRgb, int> counts;
    long long total = 0;
    for (const size_t sample : samples)
    {
        const QImage image = painter.Paint(frames[sample]);
        if (image.isNull())
            return false;
        for (int y = 0; y < image.height(); y += 2)
        {
            const QRgb* row = reinterpret_cast<const QRgb*>(image.constScanLine(y));
            for (int x = y / 2 % 2; x < image.width(); x += 2)
            {
                ++counts[row[x] | 0xFF000000u];
                ++total;
            }
        }
    }

    // Large plain areas keep their exact colour. The rest of the palette covers
    // soft edges and shades.
    std::vector<std::pair<int, QRgb>> byCount;
    byCount.reserve(counts.size());
    for (const auto& [color, count] : counts)
        byCount.emplace_back(count, color);
    std::sort(byCount.rbegin(), byCount.rend());
    std::vector<WICColor> colors;
    size_t exact = 0;
    while (exact < byCount.size() && exact < 128 && byCount[exact].first > total / 4000)
        colors.push_back(byCount[exact++].second);

    std::vector<QRgb> rest;
    for (size_t i = exact; i < byCount.size(); ++i)
    {
        const int copies = std::min(64, 1 + byCount[i].first / 2);
        rest.insert(rest.end(), static_cast<size_t>(copies), byCount[i].second);
    }
    if (rest.size() >= 16)
    {
        const UINT width = 256;
        rest.resize((rest.size() + width - 1) / width * width, rest.back());
        ComPtr<IWICBitmap> bitmap;
        ComPtr<IWICPalette> shades;
        const UINT wanted = static_cast<UINT>(256 - colors.size());
        UINT found = 0;
        std::vector<WICColor> extra(wanted);
        if (FAILED(wicFactory_->CreateBitmapFromMemory(width, static_cast<UINT>(rest.size() / width), GUID_WICPixelFormat32bppBGRA, width * 4u,
                static_cast<UINT>(rest.size() * 4u), reinterpret_cast<BYTE*>(rest.data()), bitmap.GetAddressOf())) ||
            FAILED(wicFactory_->CreatePalette(shades.GetAddressOf())) ||
            FAILED(shades->InitializeFromBitmap(bitmap.Get(), wanted, FALSE)) ||
            FAILED(shades->GetColors(wanted, extra.data(), &found)))
            return false;
        colors.insert(colors.end(), extra.begin(), extra.begin() + found);
    }
    return SUCCEEDED(wicFactory_->CreatePalette(palette.GetAddressOf())) &&
        SUCCEEDED(palette->InitializeCustom(colors.data(), static_cast<UINT>(colors.size())));
}

QRect ChessApp::ChangedArea(const QImage& before, const QImage& after)
{
    if (before.size() != after.size())
        return after.rect();
    const int width = after.width();
    const size_t bytes = static_cast<size_t>(width) * 4u;
    int top = 0;
    while (top < after.height() && memcmp(before.constScanLine(top), after.constScanLine(top), bytes) == 0)
        ++top;
    if (top == after.height())
        return QRect();
    int bottom = after.height() - 1;
    while (memcmp(before.constScanLine(bottom), after.constScanLine(bottom), bytes) == 0)
        --bottom;
    int left = width;
    int right = -1;
    for (int y = top; y <= bottom; ++y)
    {
        const QRgb* a = reinterpret_cast<const QRgb*>(before.constScanLine(y));
        const QRgb* b = reinterpret_cast<const QRgb*>(after.constScanLine(y));
        for (int x = 0; x < left; ++x)
        {
            if (a[x] != b[x])
                left = x;
        }
        for (int x = width - 1; x > right; --x)
        {
            if (a[x] != b[x])
                right = x;
        }
    }
    return QRect(QPoint(left, top), QPoint(right, bottom));
}

bool ChessApp::WriteAnimatedGif(const std::wstring& path, const FramePainter& painter, const std::vector<ExportFrame>& frames,
    const std::string& pgn, int threads, const ExportProgress& progress) const
{
    if (!wicFactory_ || path.empty() || frames.empty())
        return false;

    ComPtr<IWICPalette> palette;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    if (!BuildGifPalette(painter, frames, palette) ||
        FAILED(wicFactory_->CreateStream(stream.GetAddressOf())) ||
        FAILED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) ||
        FAILED(wicFactory_->CreateEncoder(GUID_ContainerFormatGif, nullptr, encoder.GetAddressOf())) ||
        FAILED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) ||
        FAILED(encoder->SetPalette(palette.Get())))
        return false;
    GifSetLoopMetadata(encoder.Get());
    if (!pgn.empty())
        GifSetPgnMetadata(encoder.Get(), pgn);

    GifColors colors(palette.Get());
    FramePipeline pipeline(painter, frames, 0, static_cast<int>(frames.size()) - 1, threads);
    QImage previous;
    for (size_t i = 0; i < frames.size(); ++i)
    {
        if (!progress(static_cast<int>(i)))
            return false;
        const QImage image = pipeline.Next();
        if (image.isNull())
            return false;

        // Only the part that has changed is stored, which makes the file a lot
        // smaller. A picture without any change still needs its time.
        QRect area = previous.isNull() ? image.rect() : ChangedArea(previous, image);
        if (area.isEmpty())
            area = QRect(0, 0, 1, 1);
        previous = image;

        std::vector<BYTE> indexes = colors.Map(image, area);
        ComPtr<IWICBitmapFrameEncode> frame;
        ComPtr<IPropertyBag2> properties;
        WICPixelFormatGUID format = GUID_WICPixelFormat8bppIndexed;
        if (FAILED(encoder->CreateNewFrame(frame.GetAddressOf(), properties.GetAddressOf())) ||
            FAILED(frame->Initialize(properties.Get())) ||
            FAILED(frame->SetSize(static_cast<UINT>(area.width()), static_cast<UINT>(area.height()))) ||
            FAILED(frame->SetResolution(96.0, 96.0)) ||
            FAILED(frame->SetPixelFormat(&format)) || !IsEqualGUID(format, GUID_WICPixelFormat8bppIndexed))
            return false;
        GifSetFrameMetadata(frame.Get(), static_cast<UINT>((GifFrameDelayMs(frames, i) + 5) / 10), area.topLeft());
        if (FAILED(frame->WritePixels(static_cast<UINT>(area.height()), static_cast<UINT>(area.width()), static_cast<UINT>(indexes.size()), indexes.data())) ||
            FAILED(frame->Commit()))
            return false;
    }
    return SUCCEEDED(encoder->Commit());
}

bool ChessApp::ExportGif(const std::wstring& path)
{
    std::vector<ExportFrame> frames = BuildExportFrames();
    ExportScene scene = BuildExportScene(frames);
    scene.accuracy = scene.accuracy && gifExportShowEloAccuracy_;
    scene.explanations = scene.explanations && gifExportShowLines_;
    if (!gifExportShowLines_)
        scene.lineRows = 0;

    BestLineStats bestLines;
    if (gifExportShowBrilliantPathway_)
        bestLines = InsertBestLines(frames);
    AddExportAnimation(frames, gifExportPieceAnimations_, gifExportSmoothEval_, 6, 0);

    const AppView::BoardLook look = view_->CurrentBoardLook();
    const QSize size(std::max(160, gifExportWidth_), std::max(180, gifExportHeight_));
    const FramePainter painter(scene, look.pieces, look.icons, FramePainter::Layout::Board, size);
    const std::string pgn = gifExportEmbedPgn_ ? BuildPgnText() : std::string();
    const int threads = ReadExportThreadCount();
    bool cancelled = false;
    const bool ok = RunExport(QStringLiteral("GIF export"), static_cast<int>(frames.size()), [&](const ExportProgress& progress) {
        return WriteAnimatedGif(path, painter, frames, pgn, threads, [&](int step) {
            cancelled = cancelled || !progress(step);
            return !cancelled;
            });
        });

    if (ok)
    {
        engineStatusText_ = L"Saved " + ExportFileSummary(path) + L": " + std::to_wstring(history_.size()) + L" moves, " +
            std::to_wstring(size.width()) + L"\u00D7" + std::to_wstring(size.height());
        if (bestLines.shown > 0)
            engineStatusText_ += L", " + std::to_wstring(bestLines.shown) + (bestLines.shown == 1 ? L" best line played out" : L" best lines played out");
    }
    else
    {
        // Do not leave half a file behind.
        DeleteFileW(path.c_str());
        engineStatusText_ = cancelled ? L"GIF export cancelled" : L"The GIF could not be written. Is the folder writable and the file closed in other programs?";
    }
    UpdateGameStatus();
    RequestRepaint();
    return ok;
}

void ChessApp::ExportGifToFileDialog()
{
    if (optionsPopupKind_ == OptionsPopupKind::GifExport)
        CommitGifExportPopupState(false);
    wchar_t path[MAX_PATH] = L"game.gif";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = MainWindowHandle();
    ofn.lpstrFilter = L"Animated GIF files (*.gif)\0*.gif\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = L"gif";
    if (GetSaveFileNameW(&ofn))
        ExportGif(path);
}
