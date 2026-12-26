// Default engine settings and the human-time settings file.

#include "app/ChessApp.h"

std::wstring ChessApp::HumanTimeInstantSettingsFilePath() const
{
    wchar_t modulePath[MAX_PATH]{};
    GetModuleFileNameW(nullptr, modulePath, MAX_PATH);
    return DirectoryOf(modulePath) + L"\\ht_instant_settings.txt";
}

void ChessApp::FlushHumanTimeInstantPopupControls()
{
    for (int i = 0; i < kHumanTimeBucketMultiplierCount; ++i)
    {
        const size_t index = static_cast<size_t>(i);
        if (humanTimeMultiplierEdits_[index])
        {
            humanTimeBucketMultipliers_[index] = ReadDoubleEditNoWrite(
                humanTimeMultiplierEdits_[index],
                humanTimeBucketMultipliers_[index],
                0.0,
                10.0);
        }
        if (humanTimeMultiplierMaxEdits_[index])
        {
            double parsed = 0.0;
            humanTimeBucketMultiplierMaxes_[index] = TryReadDoubleEditNoWrite(
                humanTimeMultiplierMaxEdits_[index],
                parsed,
                0.0,
                10.0) ? parsed : 0.0;
        }
    }

    if (humanTimeThresholdEdits_[kHtThresholdOpeningHalfMoves])
    {
        humanTimeOpeningHalfMoveLimit_ = ReadIntEditNoWrite(
            humanTimeThresholdEdits_[kHtThresholdOpeningHalfMoves],
            humanTimeOpeningHalfMoveLimit_,
            0,
            80);
    }
    if (humanTimeThresholdEdits_[kHtThresholdPieceCount])
    {
        humanTimePieceCountSkipThreshold_ = ReadIntEditNoWrite(
            humanTimeThresholdEdits_[kHtThresholdPieceCount],
            humanTimePieceCountSkipThreshold_,
            0,
            32);
    }
    if (humanTimeThresholdEdits_[kHtThresholdOwnClockSeconds])
    {
        humanTimeOwnClockSkipSeconds_ = ReadIntEditNoWrite(
            humanTimeThresholdEdits_[kHtThresholdOwnClockSeconds],
            humanTimeOwnClockSkipSeconds_,
            0,
            3600);
    }
    if (humanTimeThresholdEdits_[kHtThresholdOpponentClockSeconds])
    {
        humanTimeOpponentClockSkipSeconds_ = ReadIntEditNoWrite(
            humanTimeThresholdEdits_[kHtThresholdOpponentClockSeconds],
            humanTimeOpponentClockSkipSeconds_,
            0,
            3600);
    }

    for (int i = 0; i < kHumanTimeSkipCheckCount; ++i)
    {
        QWidget* check = humanTimeSkipChecksControls_[static_cast<size_t>(i)];
        if (check)
            humanTimeSkipChecks_[static_cast<size_t>(i)] = UiIsChecked(check);
    }

    for (int i = 0; i < kInstantReplyConditionCount; ++i)
    {
        QWidget* check = instantReplyConditionChecks_[static_cast<size_t>(i)];
        if (check)
            instantReplyConditions_[static_cast<size_t>(i)] = UiIsChecked(check);
    }
}

void ChessApp::SaveHumanTimeInstantSettingsFile()
{
    FlushHumanTimeInstantPopupControls();

    std::ostringstream out;
    out << "# DirectXChess Human Time / Instant Reply settings\n";
    out << "ht_enabled=" << (IsHumanTimeEnabled() ? 1 : 0) << '\n';
    out << "instant_reply_enabled=" << (IsInstantReplyEnabled() ? 1 : 0) << '\n';

    for (int i = 0; i < kHumanTimeBucketMultiplierCount; ++i)
    {
        out << "ht_multiplier_min_" << i << '=' << humanTimeBucketMultipliers_[static_cast<size_t>(i)] << '\n';
        out << "ht_multiplier_max_" << i << '=' << humanTimeBucketMultiplierMaxes_[static_cast<size_t>(i)] << '\n';
    }

    out << "ht_opening_half_moves=" << humanTimeOpeningHalfMoveLimit_ << '\n';
    out << "ht_piece_count_threshold=" << humanTimePieceCountSkipThreshold_ << '\n';
    out << "ht_own_clock_min_seconds=" << humanTimeOwnClockSkipSeconds_ << '\n';
    out << "ht_opponent_clock_min_seconds=" << humanTimeOpponentClockSkipSeconds_ << '\n';

    for (int i = 0; i < kHumanTimeSkipCheckCount; ++i)
        out << "ht_skip_" << i << '=' << (humanTimeSkipChecks_[static_cast<size_t>(i)] ? 1 : 0) << '\n';

    for (int i = 0; i < kInstantReplyConditionCount; ++i)
        out << "instant_condition_" << i << '=' << (instantReplyConditions_[static_cast<size_t>(i)] ? 1 : 0) << '\n';

    WriteUtf8TextFile(HumanTimeInstantSettingsFilePath(), out.str());
}

void ChessApp::LoadHumanTimeInstantSettingsFile()
{
    const std::string text = ReadUtf8TextFile(HumanTimeInstantSettingsFilePath());
    if (text.empty())
        return;

    auto parseBool = [](const std::string& value, bool fallback) -> bool {
        std::string lower = TrimAscii(value);
        std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) {
            return static_cast<char>(std::tolower(ch));
            });
        if (lower == "1" || lower == "true" || lower == "yes" || lower == "on")
            return true;
        if (lower == "0" || lower == "false" || lower == "no" || lower == "off")
            return false;
        return fallback;
        };

    auto parseInt = [](const std::string& value, int fallback, int low, int high) -> int {
        char* end = nullptr;
        long parsed = strtol(value.c_str(), &end, 10);
        if (end == value.c_str())
            return fallback;
        return ClampInt(static_cast<int>(parsed), low, high);
        };

    auto parseDouble = [](const std::string& value, double fallback, double low, double high) -> double {
        char* end = nullptr;
        double parsed = strtod(value.c_str(), &end);
        if (end == value.c_str() || !std::isfinite(parsed))
            return fallback;
        return std::max(low, std::min(high, parsed));
        };

    std::istringstream input(text);
    std::string line;
    while (std::getline(input, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        line = TrimAscii(line);
        if (line.empty() || line[0] == '#' || line.rfind("//", 0) == 0)
            continue;

        const size_t equals = line.find('=');
        if (equals == std::string::npos)
            continue;

        const std::string key = TrimAscii(line.substr(0, equals));
        const std::string value = TrimAscii(line.substr(equals + 1));

        if (key == "ht_enabled")
        {
            if (humanTimeCheck_)
                UiSetChecked(humanTimeCheck_, parseBool(value, IsHumanTimeEnabled()));
        }
        else if (key == "instant_reply_enabled")
        {
            if (instantReplyCheck_)
                UiSetChecked(instantReplyCheck_, parseBool(value, IsInstantReplyEnabled()));
        }
        else if (key == "ht_opening_half_moves")
        {
            humanTimeOpeningHalfMoveLimit_ = parseInt(value, humanTimeOpeningHalfMoveLimit_, 0, 80);
        }
        else if (key == "ht_piece_count_threshold")
        {
            humanTimePieceCountSkipThreshold_ = parseInt(value, humanTimePieceCountSkipThreshold_, 0, 32);
        }
        else if (key == "ht_own_clock_min_seconds")
        {
            humanTimeOwnClockSkipSeconds_ = parseInt(value, humanTimeOwnClockSkipSeconds_, 0, 3600);
        }
        else if (key == "ht_opponent_clock_min_seconds")
        {
            humanTimeOpponentClockSkipSeconds_ = parseInt(value, humanTimeOpponentClockSkipSeconds_, 0, 3600);
        }
        else if (key.rfind("ht_multiplier_min_", 0) == 0)
        {
            const int index = parseInt(key.substr(18), -1, -1, kHumanTimeBucketMultiplierCount - 1);
            if (index >= 0)
                humanTimeBucketMultipliers_[static_cast<size_t>(index)] = parseDouble(value, humanTimeBucketMultipliers_[static_cast<size_t>(index)], 0.0, 10.0);
        }
        else if (key.rfind("ht_multiplier_max_", 0) == 0)
        {
            const int index = parseInt(key.substr(18), -1, -1, kHumanTimeBucketMultiplierCount - 1);
            if (index >= 0)
                humanTimeBucketMultiplierMaxes_[static_cast<size_t>(index)] = parseDouble(value, humanTimeBucketMultiplierMaxes_[static_cast<size_t>(index)], 0.0, 10.0);
        }
        else if (key.rfind("ht_skip_", 0) == 0)
        {
            const int index = parseInt(key.substr(8), -1, -1, kHumanTimeSkipCheckCount - 1);
            if (index >= 0)
                humanTimeSkipChecks_[static_cast<size_t>(index)] = parseBool(value, humanTimeSkipChecks_[static_cast<size_t>(index)]);
        }
        else if (key.rfind("instant_condition_", 0) == 0)
        {
            const int index = parseInt(key.substr(18), -1, -1, kInstantReplyConditionCount - 1);
            if (index >= 0)
                instantReplyConditions_[static_cast<size_t>(index)] = parseBool(value, instantReplyConditions_[static_cast<size_t>(index)]);
        }
    }
}

