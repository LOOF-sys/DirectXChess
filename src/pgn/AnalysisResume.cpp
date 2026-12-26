// Embedded analysis-resume payloads (base64) for PGN round-tripping.

#include "app/ChessApp.h"

std::string ChessApp::Base64Encode(const std::string& input)
{
    static constexpr char alphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string output;
    output.reserve(((input.size() + 2u) / 3u) * 4u);
    unsigned int value = 0;
    int bits = -6;
    for (unsigned char ch : input)
    {
        value = (value << 8) | ch;
        bits += 8;
        while (bits >= 0)
        {
            output.push_back(alphabet[(value >> bits) & 0x3Fu]);
            bits -= 6;
        }
    }
    if (bits > -6)
        output.push_back(alphabet[((value << 8) >> (bits + 8)) & 0x3Fu]);
    while ((output.size() & 3u) != 0u)
        output.push_back('=');
    return output;
}

bool ChessApp::Base64Decode(const std::string& input, std::string& output)
{
    static std::array<int, 256> table = [] {
        std::array<int, 256> result{};
        result.fill(-1);
        const std::string alphabet =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        for (int i = 0; i < static_cast<int>(alphabet.size()); ++i)
            result[static_cast<unsigned char>(alphabet[static_cast<size_t>(i)])] = i;
        return result;
        }();

    output.clear();
    unsigned int value = 0;
    int bits = -8;
    for (unsigned char ch : input)
    {
        if (std::isspace(ch))
            continue;
        if (ch == '=')
            break;
        const int decoded = table[ch];
        if (decoded < 0)
            return false;
        value = (value << 6) | static_cast<unsigned int>(decoded);
        bits += 6;
        if (bits >= 0)
        {
            output.push_back(static_cast<char>((value >> bits) & 0xFFu));
            bits -= 8;
        }
    }
    return true;
}

std::vector<std::string> ChessApp::SplitTabFields(const std::string& line)
{
    std::vector<std::string> fields;
    size_t start = 0;
    while (start <= line.size())
    {
        const size_t end = line.find('\t', start);
        fields.push_back(line.substr(start,
            end == std::string::npos ? std::string::npos : end - start));
        if (end == std::string::npos)
            break;
        start = end + 1;
    }
    return fields;
}

int ChessApp::ResumeInt(const std::vector<std::string>& fields, size_t index, int fallback)
{
    if (index >= fields.size())
        return fallback;
    char* end = nullptr;
    const long value = std::strtol(fields[index].c_str(), &end, 10);
    return end != fields[index].c_str() ? static_cast<int>(value) : fallback;
}

double ChessApp::ResumeDouble(const std::vector<std::string>& fields, size_t index, double fallback)
{
    if (index >= fields.size())
        return fallback;
    char* end = nullptr;
    const double value = std::strtod(fields[index].c_str(), &end);
    return end != fields[index].c_str() && std::isfinite(value) ? value : fallback;
}

std::string ChessApp::BuildAnalysisResumePayload() const
{
    std::ostringstream out;
    out << "DXA1\n";
    for (size_t i = 0; i < history_.size(); ++i)
    {
        const MoveRecord& record = history_[i];
        out << "R\t" << i
            << '\t' << Base64Encode(record.uci)
            << '\t' << (record.gradedDepth > 0 ? 1 : 0)
            << '\t' << (record.hasEval ? 1 : 0)
            << '\t' << record.evalWhiteCp
            << '\t' << (record.evalHasMate ? 1 : 0)
            << '\t' << record.evalWhiteMate
            << '\t' << record.evalDepth
            << '\t' << Base64Encode(WideToUtf8(record.evalText))
            << '\t' << (record.hasTopLines ? 1 : 0)
            << '\t' << record.topLinesDepth
            << '\t' << Base64Encode(record.bestMoveUci)
            << '\t' << (record.hasSuggestedArrow ? 1 : 0)
            << '\t' << record.suggestedArrowDepth
            << '\t' << record.suggestedArrowFrom.row
            << '\t' << record.suggestedArrowFrom.col
            << '\t' << record.suggestedArrowTo.row
            << '\t' << record.suggestedArrowTo.col
            << '\t' << static_cast<int>(record.qualityKind)
            << '\t' << (record.engineTopMove ? 1 : 0)
            << '\t' << (record.hasQualityMarker ? 1 : 0)
            << '\t' << (record.hasAccuracyLoss ? 1 : 0)
            << '\t' << record.accuracyLossCp
            << '\t' << (record.hasAccuracyLoss ? 1 : 0)
            << '\t' << std::setprecision(17) << record.winPercentageLoss
            << '\t' << 0
            << '\t' << Base64Encode(WideToUtf8(record.analysisEngineName))
            // Fields older versions used to plan further searches.
            << '\t' << 0
            << '\t' << std::min(record.gradedDepth, record.evalDepth)
            << '\t' << 1
            << '\t' << 0
            << '\t' << Base64Encode(WideToUtf8(record.qualityText))
            << '\t' << Base64Encode(WideToUtf8(record.brilliantWhyText))
            << '\t' << Base64Encode(WideToUtf8(record.blunderWhyText))
            << '\t' << Base64Encode(record.blunderLinePv)
            << '\t' << std::min(record.topLineTexts.size(), record.topLinePvs.size())
            << '\t' << std::setprecision(17) << record.accuracyLoss
            << '\n';

        const size_t lineCount = std::min(record.topLineTexts.size(), record.topLinePvs.size());
        for (size_t lineIndex = 0; lineIndex < lineCount; ++lineIndex)
        {
            out << "L\t" << i
                << '\t' << Base64Encode(WideToUtf8(record.topLineTexts[lineIndex]))
                << '\t' << Base64Encode(record.topLinePvs[lineIndex])
                << '\n';
        }
    }
    return out.str();
}

std::string ChessApp::BuildPositionText() const
{
    std::string text = BuildPgnText();
    const std::string payload = "DXA1:" + Base64Encode(BuildAnalysisResumePayload());
    const std::string tag = "[DirectXChessAnalysis \"" + payload + "\"]\n";
    const size_t movetext = text.find("\n\n");
    if (movetext == std::string::npos)
        return tag + "\n" + text;
    text.insert(movetext + 1, tag);
    return text;
}

int ChessApp::RestoreAnalysisResumePayload(const std::string& pgnOrPdn)
{
    std::string encoded = PgnTagValue(pgnOrPdn, "DirectXChessAnalysis");
    if (encoded.rfind("DXA1:", 0) != 0)
        return 0;
    encoded.erase(0, 5);

    std::string payload;
    if (!Base64Decode(encoded, payload) || payload.rfind("DXA1\n", 0) != 0)
        return 0;

    int restored = 0;
    std::istringstream input(payload);
    std::string line;
    std::getline(input, line); // DXA1 header
    while (std::getline(input, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;
        const std::vector<std::string> fields = SplitTabFields(line);
        if (fields.empty())
            continue;

        if (fields[0] == "R" && fields.size() >= 35)
        {
            const int index = ResumeInt(fields, 1, -1);
            if (index < 0 || index >= static_cast<int>(history_.size()))
                continue;
            std::string savedUci;
            if (!Base64Decode(fields[2], savedUci) || savedUci != history_[static_cast<size_t>(index)].uci)
                continue;

            MoveRecord& record = history_[static_cast<size_t>(index)];
            record.hasEval = ResumeInt(fields, 4) != 0;
            record.evalWhiteCp = ResumeInt(fields, 5);
            record.evalHasMate = ResumeInt(fields, 6) != 0;
            record.evalWhiteMate = ResumeInt(fields, 7);
            record.evalDepth = std::max(0, ResumeInt(fields, 8));
            std::string decoded;
            if (Base64Decode(fields[9], decoded)) record.evalText = Utf8ToWide(decoded);
            record.hasTopLines = ResumeInt(fields, 10) != 0;
            record.topLinesDepth = std::max(0, ResumeInt(fields, 11));
            if (Base64Decode(fields[12], decoded)) record.bestMoveUci = decoded;
            record.hasSuggestedArrow = ResumeInt(fields, 13) != 0;
            record.suggestedArrowDepth = std::max(0, ResumeInt(fields, 14));
            record.suggestedArrowFrom = Square{ ResumeInt(fields, 15, -1), ResumeInt(fields, 16, -1) };
            record.suggestedArrowTo = Square{ ResumeInt(fields, 17, -1), ResumeInt(fields, 18, -1) };
            const int quality = ClampInt(ResumeInt(fields, 19),
                static_cast<int>(MoveQualityKind::None),
                static_cast<int>(MoveQualityKind::AnalysisUnavailable));
            record.qualityKind = static_cast<MoveQualityKind>(quality);
            record.engineTopMove = ResumeInt(fields, 20) != 0;
            record.hasQualityMarker = ResumeInt(fields, 21) != 0;
            record.hasAccuracyLoss = ResumeInt(fields, 22) != 0;
            record.accuracyLossCp = std::max(0, ResumeInt(fields, 23));
            record.winPercentageLoss = std::max(0.0, ResumeDouble(fields, 25));
            record.accuracyLoss = std::max(0.0, ResumeDouble(fields, 37, -1.0));
            if (fields.size() < 38 && index > 0 && record.hasEval && history_[static_cast<size_t>(index - 1)].hasEval)
            {
                // Saved by a version without this field.
                const MoveRecord& previous = history_[static_cast<size_t>(index - 1)];
                record.accuracyLoss = accuracy::Loss(
                    MoverScore(previous.evalHasMate, previous.evalWhiteMate, previous.evalWhiteCp, record.mover),
                    MoverScore(record.evalHasMate, record.evalWhiteMate, record.evalWhiteCp, record.mover));
            }
            if (Base64Decode(fields[27], decoded)) record.analysisEngineName = Utf8ToWide(decoded);
            // Already classified moves are not searched again at this depth.
            record.gradedDepth = record.hasQualityMarker && record.qualityKind != MoveQualityKind::AnalysisUnavailable
                ? record.evalDepth : 0;
            record.sacrifice = record.qualityKind == MoveQualityKind::Brilliant ? SacrificeCheck::Passed : SacrificeCheck::None;
            if (Base64Decode(fields[32], decoded)) record.qualityText = Utf8ToWide(decoded);
            if (Base64Decode(fields[33], decoded)) record.brilliantWhyText = Utf8ToWide(decoded);
            if (fields.size() >= 37)
            {
                if (Base64Decode(fields[34], decoded)) record.blunderWhyText = Utf8ToWide(decoded);
                if (Base64Decode(fields[35], decoded)) record.blunderLinePv = decoded;
            }
            record.topLineTexts.clear();
            record.topLinePvs.clear();
            ++restored;
        }
        else if (fields[0] == "L" && fields.size() >= 4)
        {
            const int index = ResumeInt(fields, 1, -1);
            if (index < 0 || index >= static_cast<int>(history_.size()))
                continue;
            std::string textUtf8;
            std::string pv;
            if (!Base64Decode(fields[2], textUtf8) || !Base64Decode(fields[3], pv))
                continue;
            MoveRecord& record = history_[static_cast<size_t>(index)];
            record.topLineTexts.push_back(Utf8ToWide(textUtf8));
            record.topLinePvs.push_back(pv);
            record.hasTopLines = true;
        }
    }

    if (restored > 0)
        UpdateReviewSummary();
    return restored;
}
