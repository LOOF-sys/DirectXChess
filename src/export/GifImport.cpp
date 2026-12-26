// Importing games from DirectXChess GIFs.

#include "app/ChessApp.h"
#include "export/FramePainter.h"

bool ChessApp::GifReadMetadataUInt(IWICMetadataQueryReader* reader, const wchar_t* query, UINT& value)
{
    if (!reader || !query)
        return false;

    PROPVARIANT property{};
    const HRESULT hr = reader->GetMetadataByName(query, &property);
    if (FAILED(hr))
        return false;

    bool ok = true;
    if (property.vt == VT_UI1)
        value = property.bVal;
    else if (property.vt == VT_UI2)
        value = property.uiVal;
    else if (property.vt == VT_UI4)
        value = property.ulVal;
    else
        ok = false;
    PropVariantClear(&property);
    return ok;
}

bool ChessApp::GifReadDirectXChessPgn(IWICBitmapDecoder* decoder, std::string& pgn)
{
    pgn.clear();
    if (!decoder)
        return false;

    ComPtr<IWICMetadataQueryReader> reader;
    if (FAILED(decoder->GetMetadataQueryReader(reader.GetAddressOf())) || !reader)
        return false;

    const std::string marker = "DIRECTXCHESS_PGN_V1\n";
    const wchar_t* directQueries[] = {
        L"/commentext/TextEntry",
        L"/[0]commentext/TextEntry",
        L"/[1]commentext/TextEntry",
        L"/[2]commentext/TextEntry",
        L"/[3]commentext/TextEntry"
    };

    for (const wchar_t* query : directQueries)
    {
        PROPVARIANT property{};
        if (SUCCEEDED(reader->GetMetadataByName(query, &property)))
        {
            std::string text;
            if (property.vt == VT_LPSTR && property.pszVal)
                text = property.pszVal;
            else if (property.vt == VT_LPWSTR && property.pwszVal)
                text = WideToUtf8(property.pwszVal);
            PropVariantClear(&property);

            const size_t markerAt = text.find(marker);
            if (markerAt != std::string::npos)
            {
                pgn = text.substr(markerAt + marker.size());
                return !TrimAscii(pgn).empty();
            }
        }
    }
    return false;
}

bool ChessApp::DecodeGifFrames(const std::wstring& path, std::vector<GifDecodedFrame>& frames, std::string& embeddedPgn)
{
    frames.clear();
    embeddedPgn.clear();
    if (!wicFactory_ || path.empty())
        return false;

    ComPtr<IWICBitmapDecoder> decoder;
    HRESULT hr = wicFactory_->CreateDecoderFromFilename(
        path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, decoder.GetAddressOf());
    if (FAILED(hr) || !decoder)
        return false;

    GifReadDirectXChessPgn(decoder.Get(), embeddedPgn);

    UINT logicalWidth = 0;
    UINT logicalHeight = 0;
    ComPtr<IWICMetadataQueryReader> decoderMetadata;
    if (SUCCEEDED(decoder->GetMetadataQueryReader(decoderMetadata.GetAddressOf())) && decoderMetadata)
    {
        GifReadMetadataUInt(decoderMetadata.Get(), L"/logscrdesc/Width", logicalWidth);
        GifReadMetadataUInt(decoderMetadata.Get(), L"/logscrdesc/Height", logicalHeight);
    }

    UINT frameCount = 0;
    if (FAILED(decoder->GetFrameCount(&frameCount)) || frameCount == 0)
        return false;

    std::vector<BYTE> canvas;
    std::vector<BYTE> restoreCanvas;
    UINT previousDisposal = 0;
    RECT previousRect{};

    for (UINT frameIndex = 0; frameIndex < frameCount; ++frameIndex)
    {
        ComPtr<IWICBitmapFrameDecode> frame;
        if (FAILED(decoder->GetFrame(frameIndex, frame.GetAddressOf())) || !frame)
            continue;

        UINT frameWidth = 0;
        UINT frameHeight = 0;
        if (FAILED(frame->GetSize(&frameWidth, &frameHeight)) || frameWidth == 0 || frameHeight == 0)
            continue;

        if (logicalWidth == 0)
            logicalWidth = frameWidth;
        if (logicalHeight == 0)
            logicalHeight = frameHeight;
        if (logicalWidth == 0 || logicalHeight == 0)
            continue;

        const size_t canvasBytes = static_cast<size_t>(logicalWidth) * static_cast<size_t>(logicalHeight) * 4u;
        if (canvas.size() != canvasBytes)
        {
            canvas.assign(canvasBytes, 0);
            restoreCanvas = canvas;
            previousDisposal = 0;
            previousRect = RECT{};
        }

        if (previousDisposal == 2)
        {
            const int left = std::max<LONG>(0, previousRect.left);
            const int top = std::max<LONG>(0, previousRect.top);
            const int right = std::min<LONG>(static_cast<LONG>(logicalWidth), previousRect.right);
            const int bottom = std::min<LONG>(static_cast<LONG>(logicalHeight), previousRect.bottom);
            for (int y = top; y < bottom; ++y)
            {
                BYTE* row = canvas.data() + (static_cast<size_t>(y) * logicalWidth + static_cast<size_t>(left)) * 4u;
                memset(row, 0, static_cast<size_t>(std::max(0, right - left)) * 4u);
            }
        }
        else if (previousDisposal == 3 && restoreCanvas.size() == canvas.size())
        {
            canvas = restoreCanvas;
        }

        restoreCanvas = canvas;

        UINT frameLeft = 0;
        UINT frameTop = 0;
        UINT metadataWidth = frameWidth;
        UINT metadataHeight = frameHeight;
        UINT disposal = 1;
        UINT delay = 0;
        ComPtr<IWICMetadataQueryReader> frameMetadata;
        if (SUCCEEDED(frame->GetMetadataQueryReader(frameMetadata.GetAddressOf())) && frameMetadata)
        {
            GifReadMetadataUInt(frameMetadata.Get(), L"/imgdesc/Left", frameLeft);
            GifReadMetadataUInt(frameMetadata.Get(), L"/imgdesc/Top", frameTop);
            GifReadMetadataUInt(frameMetadata.Get(), L"/imgdesc/Width", metadataWidth);
            GifReadMetadataUInt(frameMetadata.Get(), L"/imgdesc/Height", metadataHeight);
            GifReadMetadataUInt(frameMetadata.Get(), L"/grctlext/Disposal", disposal);
            GifReadMetadataUInt(frameMetadata.Get(), L"/grctlext/Delay", delay);
        }

        ComPtr<IWICFormatConverter> converter;
        if (FAILED(wicFactory_->CreateFormatConverter(converter.GetAddressOf())) || !converter)
            continue;
        hr = converter->Initialize(
            frame.Get(), GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone,
            nullptr, 0.0, WICBitmapPaletteTypeCustom);
        if (FAILED(hr))
            continue;

        std::vector<BYTE> framePixels(static_cast<size_t>(frameWidth) * static_cast<size_t>(frameHeight) * 4u);
        hr = converter->CopyPixels(nullptr, frameWidth * 4, static_cast<UINT>(framePixels.size()), framePixels.data());
        if (FAILED(hr))
            continue;

        const UINT drawWidth = std::min(frameWidth, logicalWidth > frameLeft ? logicalWidth - frameLeft : 0u);
        const UINT drawHeight = std::min(frameHeight, logicalHeight > frameTop ? logicalHeight - frameTop : 0u);
        for (UINT y = 0; y < drawHeight; ++y)
        {
            for (UINT x = 0; x < drawWidth; ++x)
            {
                const BYTE* src = framePixels.data() + (static_cast<size_t>(y) * frameWidth + x) * 4u;
                BYTE* dst = canvas.data() + (static_cast<size_t>(frameTop + y) * logicalWidth + frameLeft + x) * 4u;
                const UINT alpha = src[3];
                if (alpha == 0)
                    continue;
                if (alpha == 255)
                {
                    memcpy(dst, src, 4);
                    continue;
                }
                const UINT inverse = 255u - alpha;
                dst[0] = static_cast<BYTE>((src[0] * alpha + dst[0] * inverse + 127u) / 255u);
                dst[1] = static_cast<BYTE>((src[1] * alpha + dst[1] * inverse + 127u) / 255u);
                dst[2] = static_cast<BYTE>((src[2] * alpha + dst[2] * inverse + 127u) / 255u);
                dst[3] = 255;
            }
        }

        GifDecodedFrame decoded;
        decoded.width = logicalWidth;
        decoded.height = logicalHeight;
        decoded.delayMs = delay * 10u;
        decoded.pixels = canvas;
        frames.push_back(std::move(decoded));

        previousDisposal = disposal;
        previousRect.left = static_cast<LONG>(frameLeft);
        previousRect.top = static_cast<LONG>(frameTop);
        previousRect.right = static_cast<LONG>(frameLeft + std::min(metadataWidth, drawWidth));
        previousRect.bottom = static_cast<LONG>(frameTop + std::min(metadataHeight, drawHeight));
    }

    return !frames.empty();
}

uint32_t ChessApp::GifPackedRgb(const BYTE* pixel)
{
    return static_cast<uint32_t>(pixel[2]) |
        (static_cast<uint32_t>(pixel[1]) << 8) |
        (static_cast<uint32_t>(pixel[0]) << 16);
}

int ChessApp::GifRgbDistanceSquared(uint32_t a, uint32_t b)
{
    const int ar = static_cast<int>(a & 0xFFu);
    const int ag = static_cast<int>((a >> 8) & 0xFFu);
    const int ab = static_cast<int>((a >> 16) & 0xFFu);
    const int br = static_cast<int>(b & 0xFFu);
    const int bg = static_cast<int>((b >> 8) & 0xFFu);
    const int bb = static_cast<int>((b >> 16) & 0xFFu);
    const int dr = ar - br;
    const int dg = ag - bg;
    const int db = ab - bb;
    return dr * dr + dg * dg + db * db;
}

uint32_t ChessApp::GifDominantSquareColor(const GifDecodedFrame& frame, int left, int top, int squareSize)
{
    std::unordered_map<uint32_t, int> counts;
    const int inset = std::max(1, squareSize / 18);
    const int step = std::max(1, squareSize / 30);
    for (int y = top + inset; y < top + squareSize - inset; y += step)
    {
        for (int x = left + inset; x < left + squareSize - inset; x += step)
        {
            if (x < 0 || y < 0 || x >= static_cast<int>(frame.width) || y >= static_cast<int>(frame.height))
                continue;
            const BYTE* pixel = frame.pixels.data() + (static_cast<size_t>(y) * frame.width + static_cast<size_t>(x)) * 4u;
            if (pixel[3] < 64)
                continue;
            ++counts[GifPackedRgb(pixel)];
        }
    }

    uint32_t bestColor = 0;
    int bestCount = -1;
    for (const auto& item : counts)
    {
        if (item.second > bestCount)
        {
            bestCount = item.second;
            bestColor = item.first;
        }
    }
    return bestColor;
}

double ChessApp::GifBoardCandidateScore(const GifDecodedFrame& frame, const GifBoardRect& rect)
{
    if (!rect.valid() || rect.left < 0 || rect.top < 0 ||
        rect.left + rect.squareSize * 8 > static_cast<int>(frame.width) ||
        rect.top + rect.squareSize * 8 > static_cast<int>(frame.height))
    {
        return -1.0e30;
    }

    std::array<uint32_t, 64> colors{};
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            colors[static_cast<size_t>(row * 8 + col)] = GifDominantSquareColor(
                frame, rect.left + col * rect.squareSize, rect.top + row * rect.squareSize, rect.squareSize);
        }
    }

    auto averageParity = [&](int parity) -> uint32_t {
        long long r = 0, g = 0, b = 0, count = 0;
        for (int row = 0; row < 8; ++row)
        {
            for (int col = 0; col < 8; ++col)
            {
                if (((row + col) & 1) != parity)
                    continue;
                const uint32_t color = colors[static_cast<size_t>(row * 8 + col)];
                r += color & 0xFFu;
                g += (color >> 8) & 0xFFu;
                b += (color >> 16) & 0xFFu;
                ++count;
            }
        }
        if (count <= 0)
            return 0;
        return static_cast<uint32_t>(r / count) |
            (static_cast<uint32_t>(g / count) << 8) |
            (static_cast<uint32_t>(b / count) << 16);
        };

    const uint32_t parity0 = averageParity(0);
    const uint32_t parity1 = averageParity(1);
    double within = 0.0;
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const uint32_t expected = ((row + col) & 1) == 0 ? parity0 : parity1;
            within += GifRgbDistanceSquared(colors[static_cast<size_t>(row * 8 + col)], expected);
        }
    }
    within /= 64.0;
    const double between = static_cast<double>(GifRgbDistanceSquared(parity0, parity1));
    // On a real board all squares of one colour look the same, apart from the
    // two of the last move. A rectangle that is a bit off mixes the colours.
    return between / (1.0 + within / 400.0);
}

ChessApp::GifBoardRect ChessApp::DetectGifBoardRect(const GifDecodedFrame& frame) const
{
    GifBoardRect best{};
    double bestScore = -1.0e30;
    auto consider = [&](GifBoardRect candidate) {
        const double score = GifBoardCandidateScore(frame, candidate);
        if (score > bestScore)
        {
            bestScore = score;
            best = candidate;
        }
        };

    if (frame.width == frame.height && frame.width >= 160)
        consider(GifBoardRect{ 0, 0, static_cast<int>(frame.width / 8) });

    const int width = static_cast<int>(frame.width);
    const int height = static_cast<int>(frame.height);
    if (view_)
    {
        // Where the export puts the board, with and without what can go around it.
        const AppView::BoardLook look = view_->CurrentBoardLook();
        for (int variant = 0; variant < 10; ++variant)
        {
            ExportScene scene;
            scene.evalBar = variant % 2 == 0;
            scene.lineRows = std::min(3, variant / 2);
            scene.explanations = variant / 2 == 4;
            if (scene.explanations)
                scene.lineRows = 0;
            const QRectF board = FramePainter(scene, look.pieces, look.icons, FramePainter::Layout::Board, QSize(width, height)).BoardInPixels();
            consider(GifBoardRect{ qRound(board.left()), qRound(board.top()), qRound(board.width() / 8.0) });
        }
    }

    // Earlier versions.
    const int margin = 24;
    const int header = 52;
    for (int evalReserve : { 0, 56 })
    {
        for (int extraFooter = 58; extraFooter <= 160; extraFooter += 18)
        {
            const int boardSize = std::min(width - margin * 2 - evalReserve, height - header - extraFooter - margin);
            const int square = boardSize / 8;
            if (square < 20)
                continue;
            const int exact = square * 8;
            const int boardAreaLeft = margin + evalReserve;
            const int boardAreaWidth = width - margin - boardAreaLeft;
            const int left = boardAreaLeft + std::max(0, (boardAreaWidth - exact) / 2);
            consider(GifBoardRect{ left, header, square });
        }
    }

    if (bestScore < 800.0)
        return GifBoardRect{};
    return best;
}

bool ChessApp::GifPiecesEqual(const Piece& a, const Piece& b)
{
    return a.type == b.type && a.color == b.color;
}

ChessApp::Board ChessApp::GifStandardStartBoard()
{
    Board board{};
    board[0][0] = { PieceType::Rook, PieceColor::Black };
    board[0][1] = { PieceType::Knight, PieceColor::Black };
    board[0][2] = { PieceType::Bishop, PieceColor::Black };
    board[0][3] = { PieceType::Queen, PieceColor::Black };
    board[0][4] = { PieceType::King, PieceColor::Black };
    board[0][5] = { PieceType::Bishop, PieceColor::Black };
    board[0][6] = { PieceType::Knight, PieceColor::Black };
    board[0][7] = { PieceType::Rook, PieceColor::Black };
    for (int col = 0; col < 8; ++col)
        board[1][col] = { PieceType::Pawn, PieceColor::Black };

    board[7][0] = { PieceType::Rook, PieceColor::White };
    board[7][1] = { PieceType::Knight, PieceColor::White };
    board[7][2] = { PieceType::Bishop, PieceColor::White };
    board[7][3] = { PieceType::Queen, PieceColor::White };
    board[7][4] = { PieceType::King, PieceColor::White };
    board[7][5] = { PieceType::Bishop, PieceColor::White };
    board[7][6] = { PieceType::Knight, PieceColor::White };
    board[7][7] = { PieceType::Rook, PieceColor::White };
    for (int col = 0; col < 8; ++col)
        board[6][col] = { PieceType::Pawn, PieceColor::White };
    return board;
}

CastlingRights ChessApp::GifInferCastlingRights(const Board& board)
{
    CastlingRights rights{};
    rights.whiteKingSide =
        board[7][4].type == PieceType::King && board[7][4].color == PieceColor::White &&
        board[7][7].type == PieceType::Rook && board[7][7].color == PieceColor::White;
    rights.whiteQueenSide =
        board[7][4].type == PieceType::King && board[7][4].color == PieceColor::White &&
        board[7][0].type == PieceType::Rook && board[7][0].color == PieceColor::White;
    rights.blackKingSide =
        board[0][4].type == PieceType::King && board[0][4].color == PieceColor::Black &&
        board[0][7].type == PieceType::Rook && board[0][7].color == PieceColor::Black;
    rights.blackQueenSide =
        board[0][4].type == PieceType::King && board[0][4].color == PieceColor::Black &&
        board[0][0].type == PieceType::Rook && board[0][0].color == PieceColor::Black;
    return rights;
}

namespace
{
    // How GIFs of earlier versions showed a piece: the PNG pictures, scaled into
    // the square with a margin of a tenth.
    QImage OldGifSquare(const Piece& piece, int size, uint32_t background)
    {
        QImage image(size, size, QImage::Format_RGB32);
        image.fill(qRgb(background & 0xFFu, (background >> 8) & 0xFFu, (background >> 16) & 0xFFu));
        if (piece.type == PieceType::None)
            return image;
        static const char* names[] = { "king", "queen", "rook", "bishop", "knight", "pawn" };
        const PieceType types[] = { PieceType::King, PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight, PieceType::Pawn };
        const auto index = std::find(std::begin(types), std::end(types), piece.type) - std::begin(types);
        static std::map<std::pair<int, int>, QImage> pictures;
        const std::pair<int, int> key{ piece.color == PieceColor::Black ? 1 : 0, static_cast<int>(index) };
        auto picture = pictures.find(key);
        if (picture == pictures.end())
            picture = pictures.emplace(key, QImage(AssetDirectory() + QStringLiteral("/pieces/%1_%2.png")
                .arg(key.first ? QStringLiteral("black") : QStringLiteral("white"), QLatin1String(names[index])))).first;
        const int margin = std::max(2, size / 10);
        QPainter painter(&image);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);
        painter.drawImage(QRect(margin, margin, size - 2 * margin, size - 2 * margin), picture->second);
        return image;
    }
}

double ChessApp::GifDirectXPieceTemplateError(
    const GifDecodedFrame& frame,
    int left,
    int top,
    int squareSize,
    const Piece& candidate,
    uint32_t background) const
{
    if (squareSize <= 0)
        return 1.0e30;

    const QImage picture = OldGifSquare(candidate, squareSize, background);
    const BYTE* generated = picture.constBits();
    const int inset = std::max(2, squareSize / 24);
    const int step = squareSize >= 72 ? 2 : 1;
    long double error = 0.0;
    long long samples = 0;
    long long maskMismatch = 0;

    for (int y = inset; y < squareSize - inset; y += step)
    {
        for (int x = inset; x < squareSize - inset; x += step)
        {
            // Ignore the small coordinate-label corners used by the client exporter.
            if ((x < squareSize / 4 && y < squareSize / 4) ||
                (x > squareSize * 3 / 4 && y > squareSize * 3 / 4))
            {
                continue;
            }

            const int sourceX = left + x;
            const int sourceY = top + y;
            if (sourceX < 0 || sourceY < 0 ||
                sourceX >= static_cast<int>(frame.width) || sourceY >= static_cast<int>(frame.height))
            {
                continue;
            }

            const BYTE* observed = frame.pixels.data() +
                (static_cast<size_t>(sourceY) * frame.width + static_cast<size_t>(sourceX)) * 4u;
            const BYTE* expected = generated +
                (static_cast<size_t>(y) * static_cast<size_t>(squareSize) + static_cast<size_t>(x)) * 4u;

            const uint32_t observedColor = GifPackedRgb(observed);
            const uint32_t expectedColor = GifPackedRgb(expected);
            const int observedFromBackground = GifRgbDistanceSquared(observedColor, background);
            const int expectedFromBackground = GifRgbDistanceSquared(expectedColor, background);
            const bool observedForeground = observedFromBackground > 900;
            const bool expectedForeground = expectedFromBackground > 900;

            if (!observedForeground && !expectedForeground)
                continue;

            error += static_cast<long double>(GifRgbDistanceSquared(observedColor, expectedColor));
            if (observedForeground != expectedForeground)
                ++maskMismatch;
            ++samples;
        }
    }

    if (samples <= 0)
        return candidate.type == PieceType::None ? 0.0 : 1.0e30;
    return static_cast<double>(error / static_cast<long double>(samples)) +
        static_cast<double>(maskMismatch) * 220.0 / static_cast<double>(samples);
}

Piece ChessApp::ClassifyDirectXChessGifPiece(
    const GifDecodedFrame& frame,
    int left,
    int top,
    int squareSize,
    bool& confident) const
{
    confident = false;
    const uint32_t background = GifDominantSquareColor(frame, left, top, squareSize);
    const Piece empty{};
    const double emptyError = GifDirectXPieceTemplateError(frame, left, top, squareSize, empty, background);

    const Piece candidates[] = {
        { PieceType::King, PieceColor::White },
        { PieceType::Queen, PieceColor::White },
        { PieceType::Rook, PieceColor::White },
        { PieceType::Bishop, PieceColor::White },
        { PieceType::Knight, PieceColor::White },
        { PieceType::Pawn, PieceColor::White },
        { PieceType::King, PieceColor::Black },
        { PieceType::Queen, PieceColor::Black },
        { PieceType::Rook, PieceColor::Black },
        { PieceType::Bishop, PieceColor::Black },
        { PieceType::Knight, PieceColor::Black },
        { PieceType::Pawn, PieceColor::Black }
    };

    Piece bestPiece{};
    double bestError = 1.0e30;
    double secondError = 1.0e30;
    for (const Piece& candidate : candidates)
    {
        const double error = GifDirectXPieceTemplateError(frame, left, top, squareSize, candidate, background);
        if (error < bestError)
        {
            secondError = bestError;
            bestError = error;
            bestPiece = candidate;
        }
        else if (error < secondError)
        {
            secondError = error;
        }
    }

    if (emptyError <= bestError * 0.82)
    {
        confident = true;
        return Piece{};
    }

    if (bestError < emptyError * 0.78 && bestError < secondError * 0.94)
    {
        confident = true;
        return bestPiece;
    }
    return Piece{};
}

int ChessApp::GifBoardStandardMatchCount(const Board& board)
{
    const Board standard = GifStandardStartBoard();
    int matches = 0;
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            if (GifPiecesEqual(board[row][col], standard[row][col]))
                ++matches;
        }
    }
    return matches;
}

int ChessApp::GifBoardOrientationHeuristic(const Board& board)
{
    int score = 0;
    int whiteKings = 0;
    int blackKings = 0;
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Piece& piece = board[row][col];
            if (piece.type == PieceType::None)
                continue;
            if (piece.color == PieceColor::White)
                score += row * 2 - 7;
            else if (piece.color == PieceColor::Black)
                score += 7 - row * 2;
            if (piece.type == PieceType::King && piece.color == PieceColor::White)
                ++whiteKings;
            if (piece.type == PieceType::King && piece.color == PieceColor::Black)
                ++blackKings;
        }
    }
    if (whiteKings == 1 && blackKings == 1)
        score += 200;
    else
        score -= 500;
    score += GifBoardStandardMatchCount(board) * 8;
    return score;
}

bool ChessApp::TryExtractDirectXChessInitialBoard(
    const GifDecodedFrame& frame,
    const GifBoardRect& rect,
    Board& outBoard,
    bool& whiteAtBottom) const
{
    outBoard = {};
    whiteAtBottom = true;

    // DirectXChess exports use the fixed header/board composition. Full-board
    // GIFs such as Chess.com normally begin at (0,0), so leave those to the
    // generic legal-transition importer below.
    if (!rect.valid() || rect.top < 44 || rect.top > 60 || frame.width == frame.height)
        return false;

    Board displayBoard{};
    int confidentSquares = 0;
    int recognizedPieces = 0;
    for (int displayRow = 0; displayRow < 8; ++displayRow)
    {
        for (int displayCol = 0; displayCol < 8; ++displayCol)
        {
            bool confident = false;
            Piece piece = ClassifyDirectXChessGifPiece(
                frame,
                rect.left + displayCol * rect.squareSize,
                rect.top + displayRow * rect.squareSize,
                rect.squareSize,
                confident);
            displayBoard[displayRow][displayCol] = piece;
            if (confident)
                ++confidentSquares;
            if (piece.type != PieceType::None)
                ++recognizedPieces;
        }
    }

    if (confidentSquares < 54 || recognizedPieces < 2 || recognizedPieces > 32)
        return false;

    Board whiteBottomBoard{};
    Board blackBottomBoard{};
    for (int displayRow = 0; displayRow < 8; ++displayRow)
    {
        for (int displayCol = 0; displayCol < 8; ++displayCol)
        {
            whiteBottomBoard[displayRow][displayCol] = displayBoard[displayRow][displayCol];
            blackBottomBoard[7 - displayRow][7 - displayCol] = displayBoard[displayRow][displayCol];
        }
    }

    const int whiteBottomScore = GifBoardOrientationHeuristic(whiteBottomBoard);
    const int blackBottomScore = GifBoardOrientationHeuristic(blackBottomBoard);
    whiteAtBottom = whiteBottomScore >= blackBottomScore;
    outBoard = whiteAtBottom ? whiteBottomBoard : blackBottomBoard;
    return std::max(whiteBottomScore, blackBottomScore) > 0;
}

PieceColor ChessApp::ClassifyGifSquare(const GifDecodedFrame& frame, int left, int top, int squareSize)
{
    if (squareSize <= 0)
        return PieceColor::None;

    const uint32_t background = GifDominantSquareColor(frame, left, top, squareSize);
    const int inset = std::max(1, squareSize / 30);
    long long foreground = 0;
    long long brightForeground = 0;
    long long foregroundLuma = 0;
    long long sampled = 0;

    for (int y = top + inset; y < top + squareSize - inset; ++y)
    {
        for (int x = left + inset; x < left + squareSize - inset; ++x)
        {
            if (x < 0 || y < 0 || x >= static_cast<int>(frame.width) || y >= static_cast<int>(frame.height))
                continue;
            const BYTE* pixel = frame.pixels.data() + (static_cast<size_t>(y) * frame.width + static_cast<size_t>(x)) * 4u;
            if (pixel[3] < 64)
                continue;
            ++sampled;
            const uint32_t color = GifPackedRgb(pixel);
            if (GifRgbDistanceSquared(color, background) <= 625)
                continue;

            ++foreground;
            const int luma = (static_cast<int>(pixel[0]) + static_cast<int>(pixel[1]) + static_cast<int>(pixel[2])) / 3;
            foregroundLuma += luma;
            if (luma > 215)
                ++brightForeground;
        }
    }

    if (sampled <= 0 || static_cast<double>(foreground) / static_cast<double>(sampled) < 0.045)
        return PieceColor::None;

    const double brightRatio = static_cast<double>(brightForeground) / static_cast<double>(sampled);
    const double averageForegroundLuma = foreground > 0 ? static_cast<double>(foregroundLuma) / static_cast<double>(foreground) : 0.0;
    return (brightRatio > 0.035 || averageForegroundLuma > 125.0) ? PieceColor::White : PieceColor::Black;
}

ChessApp::GifObservedBoard ChessApp::ExtractGifObservedBoard(const GifDecodedFrame& frame, const GifBoardRect& rect, bool whiteAtBottom)
{
    GifObservedBoard observed{};
    for (auto& row : observed)
        row.fill(PieceColor::None);

    for (int displayRow = 0; displayRow < 8; ++displayRow)
    {
        for (int displayCol = 0; displayCol < 8; ++displayCol)
        {
            const PieceColor color = ClassifyGifSquare(
                frame,
                rect.left + displayCol * rect.squareSize,
                rect.top + displayRow * rect.squareSize,
                rect.squareSize);
            const int boardRow = whiteAtBottom ? displayRow : 7 - displayRow;
            const int boardCol = whiteAtBottom ? displayCol : 7 - displayCol;
            observed[boardRow][boardCol] = color;
        }
    }
    return observed;
}

bool ChessApp::GifObservedBoardsEqual(const GifObservedBoard& a, const GifObservedBoard& b)
{
    return a == b;
}

int ChessApp::GifObservationMismatch(const Board& board, const GifObservedBoard& observed)
{
    int mismatch = 0;
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Piece& piece = board[row][col];
            const PieceColor expected = piece.type == PieceType::None ? PieceColor::None : piece.color;
            if (expected != observed[row][col])
                ++mismatch;
        }
    }
    return mismatch;
}

std::vector<Move> ChessApp::AllLegalMovesForCurrentGifPosition() const
{
    std::vector<Move> moves;
    for (int row = 0; row < 8; ++row)
    {
        for (int col = 0; col < 8; ++col)
        {
            const Piece& piece = board_[row][col];
            if (piece.type != PieceType::None && piece.color == currentTurn_)
            {
                const std::vector<Move> fromMoves = GenerateLegalMovesFrom(Square{ row, col });
                moves.insert(moves.end(), fromMoves.begin(), fromMoves.end());
            }
        }
    }
    return moves;
}

int ChessApp::BestGifTransitionMismatch(const GifObservedBoard& observed, Move* bestMove, bool* onlyOne) const
{
    // The best fit among all legal moves and no move at all.
    int bestMismatch = GifObservationMismatch(board_, observed);
    if (onlyOne)
        *onlyOne = false;
    if (bestMove)
        *bestMove = Move{};

    const std::vector<Move> legalMoves = AllLegalMovesForCurrentGifPosition();
    for (const Move& move : legalMoves)
    {
        Board candidate = board_;
        ApplyMoveToBoard(candidate, move);
        const int mismatch = GifObservationMismatch(candidate, observed);
        const bool samePromotion = bestMove && move.promotion != PieceType::None && move.from == bestMove->from && move.to == bestMove->to;
        const bool preferPromotionQueen = mismatch == bestMismatch &&
            bestMove && move.promotion == PieceType::Queen && bestMove->promotion != PieceType::Queen;
        if (onlyOne && mismatch <= bestMismatch && !samePromotion)
            *onlyOne = mismatch < bestMismatch;
        if (mismatch < bestMismatch || preferPromotionQueen)
        {
            bestMismatch = mismatch;
            if (bestMove)
                *bestMove = move;
        }
    }
    return bestMismatch;
}

bool ChessApp::LoadGifVisualFrames(const std::vector<GifDecodedFrame>& allFrames, int& loadedPly, std::wstring& errorText, bool& usedLegacyDirectXChess)
{
    // Pictures of a piece on its way can look like another legal move. They are
    // only shown for an instant, while finished positions stay for a while.
    const bool animated = std::any_of(allFrames.begin(), allFrames.end(), [](const GifDecodedFrame& frame) { return frame.delayMs >= 300; });
    std::vector<GifDecodedFrame> frames;
    std::copy_if(allFrames.begin(), allFrames.end(), std::back_inserter(frames), [animated](const GifDecodedFrame& frame) {
        return !animated || frame.delayMs >= 100;
        });

    loadedPly = 0;
    errorText.clear();
    usedLegacyDirectXChess = false;
    if (frames.empty())
    {
        errorText = L"GIF contains no decodable frames";
        return false;
    }

    const GifBoardRect boardRect = DetectGifBoardRect(frames.front());
    if (!boardRect.valid())
    {
        errorText = L"Could not locate an 8x8 chessboard in the GIF";
        return false;
    }

    const Board savedBoard = board_;
    const Board savedInitialBoard = initialBoard_;
    const Board savedViewedBoard = viewedBoard_;
    const int savedViewedPly = viewedPly_;
    const PieceColor savedTurn = currentTurn_;
    const CastlingRights savedCastling = castlingRights_;
    const Square savedEnPassant = enPassantTarget_;
    const int savedHalfmove = halfmoveClock_;
    const int savedFullmove = fullmoveNumber_;
    const bool savedGameOver = gameOver_;
    const bool savedDrawByRepetition = drawByRepetition_;
    const int savedRepetitionDrawCount = repetitionDrawCount_;
    const bool savedDrawByFiftyMove = drawByFiftyMoveRule_;
    const bool savedDrawByInsufficientMaterial = drawByInsufficientMaterial_;
    const bool savedBoardEdited = boardEditedPosition_;
    const std::vector<MoveRecord> savedHistory = history_;

    auto restoreSavedState = [&]() {
        board_ = savedBoard;
        initialBoard_ = savedInitialBoard;
        viewedBoard_ = savedViewedBoard;
        viewedPly_ = savedViewedPly;
        currentTurn_ = savedTurn;
        castlingRights_ = savedCastling;
        enPassantTarget_ = savedEnPassant;
        halfmoveClock_ = savedHalfmove;
        fullmoveNumber_ = savedFullmove;
        gameOver_ = savedGameOver;
        drawByRepetition_ = savedDrawByRepetition;
        repetitionDrawCount_ = savedRepetitionDrawCount;
        drawByFiftyMoveRule_ = savedDrawByFiftyMove;
        drawByInsufficientMaterial_ = savedDrawByInsufficientMaterial;
        boardEditedPosition_ = savedBoardEdited;
        history_ = savedHistory;
        UpdateReviewSummary();
        UpdateMoveNavButtons();
        UpdateGameStatus();
        RequestRepaint();
        };

    Board legacyInitialBoard{};
    bool whiteAtBottom = true;
    usedLegacyDirectXChess = TryExtractDirectXChessInitialBoard(
        frames.front(), boardRect, legacyInitialBoard, whiteAtBottom);

    ResetBoard();

    if (usedLegacyDirectXChess)
    {
        board_ = legacyInitialBoard;
        initialBoard_ = legacyInitialBoard;
        viewedBoard_ = legacyInitialBoard;
        viewedPly_ = -1;
        castlingRights_ = GifInferCastlingRights(legacyInitialBoard);
        enPassantTarget_ = {};
        halfmoveClock_ = 0;
        fullmoveNumber_ = 1;
        history_.clear();
        ClearOptionalDrawState();
        gameOver_ = false;

        // The image itself does not encode side-to-move. Try both sides against
        // the first completed transition and keep the side producing the best
        // legal board match. White remains the fallback for a one-frame GIF.
        int bestWhiteMismatch = 65;
        int bestBlackMismatch = 65;
        const Board inferenceBoard = board_;
        const CastlingRights inferenceCastling = castlingRights_;
        const size_t probeCount = std::min<size_t>(frames.size(), 16);
        for (size_t probe = 1; probe < probeCount; ++probe)
        {
            const GifObservedBoard observed = ExtractGifObservedBoard(frames[probe], boardRect, whiteAtBottom);
            if (GifObservationMismatch(inferenceBoard, observed) == 0)
                continue;

            board_ = inferenceBoard;
            castlingRights_ = inferenceCastling;
            currentTurn_ = PieceColor::White;
            bestWhiteMismatch = std::min(bestWhiteMismatch, BestGifTransitionMismatch(observed, nullptr));
            board_ = inferenceBoard;
            castlingRights_ = inferenceCastling;
            currentTurn_ = PieceColor::Black;
            bestBlackMismatch = std::min(bestBlackMismatch, BestGifTransitionMismatch(observed, nullptr));
            if ((bestWhiteMismatch == 0 && bestBlackMismatch > 0) ||
                (bestBlackMismatch == 0 && bestWhiteMismatch > 0))
            {
                break;
            }
        }
        board_ = inferenceBoard;
        castlingRights_ = inferenceCastling;
        currentTurn_ = bestBlackMismatch < bestWhiteMismatch ? PieceColor::Black : PieceColor::White;
        initialBoard_ = board_;
        viewedBoard_ = board_;
    }
    else
    {
        const GifObservedBoard firstWhiteBottom = ExtractGifObservedBoard(frames.front(), boardRect, true);
        const GifObservedBoard firstBlackBottom = ExtractGifObservedBoard(frames.front(), boardRect, false);
        const int whiteBottomMismatch = BestGifTransitionMismatch(firstWhiteBottom, nullptr);
        const int blackBottomMismatch = BestGifTransitionMismatch(firstBlackBottom, nullptr);
        whiteAtBottom = whiteBottomMismatch <= blackBottomMismatch;
    }

    bool sawRecognizedBoard = false;
    bool haveLastObservation = false;
    GifObservedBoard lastObservation{};

    for (const GifDecodedFrame& frame : frames)
    {
        if (frame.width != frames.front().width || frame.height != frames.front().height)
            continue;

        const GifObservedBoard observed = ExtractGifObservedBoard(frame, boardRect, whiteAtBottom);
        if (haveLastObservation && GifObservedBoardsEqual(observed, lastObservation))
            continue;
        lastObservation = observed;
        haveLastObservation = true;

        const int currentMismatch = GifObservationMismatch(board_, observed);
        if (currentMismatch == 0)
        {
            sawRecognizedBoard = true;
            continue;
        }

        Move transition;
        bool onlyOne = false;
        const int bestMismatch = BestGifTransitionMismatch(observed, &transition, &onlyOne);
        // Arrows and badges can disguise a few squares. That is fine in a picture
        // of a finished position, as long as one move fits better than any other.
        if ((bestMismatch == 0 || (animated && bestMismatch <= 4 && onlyOne)) && transition.from.valid() && transition.to.valid())
        {
            MakeMove(transition);
            ++loadedPly;
            sawRecognizedBoard = true;
        }
        // Frames during Chess.com piece animation generally do not correspond
        // to a legal completed position. Ignore them until a stable frame does.
    }

    if (!sawRecognizedBoard)
    {
        restoreSavedState();
        errorText = L"No legal chess positions could be reconstructed from the GIF";
        return false;
    }

    FinishLoadingGame();
    return true;
}

void ChessApp::LoadGifFromFileDialog()
{
    wchar_t path[MAX_PATH]{};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = MainWindowHandle();
    ofn.lpstrFilter = L"GIF files (*.gif)\0*.gif\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = path;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    ofn.lpstrDefExt = L"gif";

    if (!GetOpenFileNameW(&ofn))
        return;

    std::vector<GifDecodedFrame> frames;
    std::string embeddedPgn;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const bool decoded = DecodeGifFrames(path, frames, embeddedPgn);
    QApplication::restoreOverrideCursor();

    if (!decoded)
    {
        engineStatusText_ = L"This GIF could not be read.";
        UpdateGameStatus();
        RequestRepaint();
        return;
    }

    if (!TrimAscii(embeddedPgn).empty())
    {
        LoadPgnText(embeddedPgn);
        engineStatusText_ = L"Loaded the game stored in the GIF: " + std::to_wstring((history_.size() + 1) / 2) + L" moves";
        UpdateGameStatus();
        RequestRepaint();
        return;
    }

    int loadedPly = 0;
    std::wstring errorText;
    bool usedLegacyDirectXChess = false;
    QApplication::setOverrideCursor(Qt::WaitCursor);
    const bool loaded = LoadGifVisualFrames(frames, loadedPly, errorText, usedLegacyDirectXChess);
    QApplication::restoreOverrideCursor();

    if (loaded)
    {
        engineStatusText_ = L"Read the game from the pictures of the GIF: " + std::to_wstring((loadedPly + 1) / 2) + L" moves";
    }
    else
        engineStatusText_ = L"No game could be read from this GIF: " + errorText;
    UpdateGameStatus();
    RequestRepaint();
}
