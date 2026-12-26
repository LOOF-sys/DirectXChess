// Per-engine custom UCI option controls (edits, checks, buttons, scrolling).

#include "app/ChessApp.h"

bool ChessApp::IsCustomOptionEditId(int id, int* outSlot, int* outIndex) const
{
    if (id >= ID_PRIMARY_CUSTOM_OPTION_EDIT_BASE && id < ID_PRIMARY_CUSTOM_OPTION_EDIT_BASE + kMaxCustomOptionInputs)
    {
        if (outSlot) *outSlot = 1;
        if (outIndex) *outIndex = id - ID_PRIMARY_CUSTOM_OPTION_EDIT_BASE;
        return true;
    }
    if (id >= ID_SECONDARY_CUSTOM_OPTION_EDIT_BASE && id < ID_SECONDARY_CUSTOM_OPTION_EDIT_BASE + kMaxCustomOptionInputs)
    {
        if (outSlot) *outSlot = 2;
        if (outIndex) *outIndex = id - ID_SECONDARY_CUSTOM_OPTION_EDIT_BASE;
        return true;
    }
    return false;
}

bool ChessApp::IsCustomOptionCheckId(int id, int* outSlot, int* outIndex) const
{
    if (id >= ID_PRIMARY_CUSTOM_OPTION_CHECK_BASE && id < ID_PRIMARY_CUSTOM_OPTION_CHECK_BASE + kMaxCustomOptionInputs)
    {
        if (outSlot) *outSlot = 1;
        if (outIndex) *outIndex = id - ID_PRIMARY_CUSTOM_OPTION_CHECK_BASE;
        return true;
    }
    if (id >= ID_SECONDARY_CUSTOM_OPTION_CHECK_BASE && id < ID_SECONDARY_CUSTOM_OPTION_CHECK_BASE + kMaxCustomOptionInputs)
    {
        if (outSlot) *outSlot = 2;
        if (outIndex) *outIndex = id - ID_SECONDARY_CUSTOM_OPTION_CHECK_BASE;
        return true;
    }
    return false;
}

bool ChessApp::IsCustomOptionButtonId(int id, int* outSlot, int* outIndex) const
{
    if (id >= ID_PRIMARY_CUSTOM_OPTION_BUTTON_BASE && id < ID_PRIMARY_CUSTOM_OPTION_BUTTON_BASE + kMaxCustomOptionInputs)
    {
        if (outSlot) *outSlot = 1;
        if (outIndex) *outIndex = id - ID_PRIMARY_CUSTOM_OPTION_BUTTON_BASE;
        return true;
    }
    if (id >= ID_SECONDARY_CUSTOM_OPTION_BUTTON_BASE && id < ID_SECONDARY_CUSTOM_OPTION_BUTTON_BASE + kMaxCustomOptionInputs)
    {
        if (outSlot) *outSlot = 2;
        if (outIndex) *outIndex = id - ID_SECONDARY_CUSTOM_OPTION_BUTTON_BASE;
        return true;
    }
    return false;
}

bool ChessApp::CustomOptionIsType(const CustomUciOption& option, const char* type)
{
    return _stricmp(option.type.c_str(), type) == 0;
}

bool ChessApp::CustomOptionIsForceJump(const CustomUciOption& option)
{
    return _stricmp(option.name.c_str(), "ForceJump") == 0 ||
        _stricmp(option.name.c_str(), "Force Jump") == 0;
}

bool ChessApp::CustomOptionIsMajority(const CustomUciOption& option)
{
    return _stricmp(option.name.c_str(), "Majority") == 0;
}

bool ChessApp::ParseUciCheckValue(const std::string& text, bool fallback)
{
    std::string lower = TrimAscii(text);
    std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
        });
    if (lower == "true" || lower == "1" || lower == "yes" || lower == "on")
        return true;
    if (lower == "false" || lower == "0" || lower == "no" || lower == "off")
        return false;
    return fallback;
}

std::string ChessApp::CustomOptionOverrideKey(int slot, const CustomUciOption& option) const
{
    const EngineCandidate* candidate = SelectedEngineCandidateForSlot(slot);
    std::string path = candidate ? WideToUtf8(candidate->path) : std::string{};
    std::string name = option.name;
    std::transform(path.begin(), path.end(), path.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
        });
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
        });
    return std::to_string(slot) + "\n" + path + "\n" + name;
}

std::string ChessApp::CustomOptionValueForRefresh(int slot, const CustomUciOption& option) const
{
    const auto it = customOptionOverrides_.find(CustomOptionOverrideKey(slot, option));
    return it != customOptionOverrides_.end() ? it->second : option.defaultValue;
}

void ChessApp::StoreCustomOptionOverride(int slot, const CustomUciOption& option, const std::string& value)
{
    customOptionOverrides_[CustomOptionOverrideKey(slot, option)] = value;
}

const EngineCandidate* ChessApp::SelectedEngineCandidateForSlot(int slot) const
{
    return SelectedEngineCandidate(slot == 2 ? secondaryEngineCombo_ : primaryEngineCombo_);
}

std::wstring ChessApp::CompactCustomOptionLabel(const CustomUciOption& option)
{
    return Utf8ToWide(option.name);
}

std::vector<std::pair<std::string, std::string>> ChessApp::UciConfigOptionsForSlot(int slot) const
{
    std::vector<std::pair<std::string, std::string>> options;
    const EngineCandidate* candidate = SelectedEngineCandidateForSlot(slot);
    if (!candidate)
        return options;

    const auto& edits = slot == 2 ? secondaryCustomOptionEdits_ : primaryCustomOptionEdits_;
    const auto& checks = slot == 2 ? secondaryCustomOptionChecks_ : primaryCustomOptionChecks_;
    const int count = std::min(static_cast<int>(candidate->customOptions.size()), kMaxCustomOptionInputs);

    for (int i = 0; i < count; ++i)
    {
        const CustomUciOption& option = candidate->customOptions[static_cast<size_t>(i)];

        // A UCI button is a one-shot action and must never fire automatically
        // during startup/reload/config application. It is sent only from the
        // visible Run button. ForceJump and Majority are sent by every Checkers search from
        // the Board Configurator's synchronized rule state.
        if (CustomOptionIsType(option, "button") ||
            CustomOptionIsForceJump(option) || CustomOptionIsMajority(option))
            continue;

        std::string value;
        if (CustomOptionIsType(option, "check"))
        {
            const QWidget* check = checks[static_cast<size_t>(i)];
            const bool checked = check && UiIsChecked(check);
            value = checked ? "true" : "false";
        }
        else
        {
            const QWidget* edit = edits[static_cast<size_t>(i)];
            if (!edit)
                continue;

            value = TrimAscii(WideToUtf8(UiGetText(edit)));
            if (value.empty())
                value = option.defaultValue;
        }

        options.push_back({ option.name, value });
    }

    return options;
}

void ChessApp::RefreshCustomOptionControls()
{
    const bool previousSuppressControlChangeRestart = suppressControlChangeRestart_;
    suppressControlChangeRestart_ = true;

    const auto refreshSide = [&](int slot)
        {
            const EngineCandidate* candidate = SelectedEngineCandidateForSlot(slot);
            const auto& labels = slot == 2 ? secondaryCustomOptionLabels_ : primaryCustomOptionLabels_;
            const auto& edits = slot == 2 ? secondaryCustomOptionEdits_ : primaryCustomOptionEdits_;
            const auto& checks = slot == 2 ? secondaryCustomOptionChecks_ : primaryCustomOptionChecks_;
            const auto& buttons = slot == 2 ? secondaryCustomOptionButtons_ : primaryCustomOptionButtons_;
            int& countOut = slot == 2 ? secondaryCustomOptionCount_ : primaryCustomOptionCount_;
            countOut = candidate ? std::min(static_cast<int>(candidate->customOptions.size()), kMaxCustomOptionInputs) : 0;
            UiSetVisible(slot == 2 ? customSecondaryEmptyLabel_ : customPrimaryEmptyLabel_, countOut == 0);

            for (int i = 0; i < kMaxCustomOptionInputs; ++i)
            {
                QWidget* const label = labels[static_cast<size_t>(i)];
                QWidget* const edit = edits[static_cast<size_t>(i)];
                QWidget* const check = checks[static_cast<size_t>(i)];
                QWidget* const button = buttons[static_cast<size_t>(i)];
                if (!label || !edit || !check || !button)
                    continue;

                bool showEdit = false;
                bool showCheck = false;
                bool showButton = false;
                if (i < countOut)
                {
                    const CustomUciOption& option = candidate->customOptions[static_cast<size_t>(i)];
                    UiSetText(label, CompactCustomOptionLabel(option));
                    UiSetToolTip(label, Utf8ToWide(option.name + " (" + option.type + ", default " +
                        (option.defaultValue.empty() ? std::string("empty") : option.defaultValue) + ")"));

                    if (CustomOptionIsType(option, "check"))
                    {
                        const bool checked = CustomOptionIsForceJump(option)
                            ? forceJumpEnabled_
                            : (CustomOptionIsMajority(option)
                                ? majorityEnabled_
                                : ParseUciCheckValue(CustomOptionValueForRefresh(slot, option), false));
                        UiSetChecked(check, checked);
                        UiSetText(edit, L"");
                        showCheck = true;
                    }
                    else if (CustomOptionIsType(option, "button"))
                    {
                        UiSetText(edit, L"");
                        showButton = true;
                    }
                    else
                    {
                        UiSetText(edit, Utf8ToWide(CustomOptionValueForRefresh(slot, option)));
                        showEdit = true;
                    }
                }
                else
                {
                    UiSetText(label, L"");
                    UiSetText(edit, L"");
                    UiSetChecked(check, false);
                }

                UiSetVisible(label, i < countOut);
                UiSetVisible(edit, showEdit);
                UiSetVisible(check, showCheck);
                UiSetVisible(button, showButton);
            }
        };

    refreshSide(1);
    refreshSide(2);
    suppressControlChangeRestart_ = previousSuppressControlChangeRestart;
}

void ChessApp::SyncForceJumpCustomOptionControls()
{
    const bool previousSuppress = suppressControlChangeRestart_;
    suppressControlChangeRestart_ = true;
    for (int slot = 1; slot <= 2; ++slot)
    {
        const EngineCandidate* candidate = SelectedEngineCandidateForSlot(slot);
        if (!candidate)
            continue;
        const auto& checks = slot == 2 ? secondaryCustomOptionChecks_ : primaryCustomOptionChecks_;
        const int count = std::min(static_cast<int>(candidate->customOptions.size()), kMaxCustomOptionInputs);
        for (int i = 0; i < count; ++i)
        {
            if (CustomOptionIsForceJump(candidate->customOptions[static_cast<size_t>(i)]))
                UiSetChecked(checks[static_cast<size_t>(i)], forceJumpEnabled_);
        }
    }
    suppressControlChangeRestart_ = previousSuppress;
}

void ChessApp::SyncMajorityCustomOptionControls()
{
    const bool previousSuppress = suppressControlChangeRestart_;
    suppressControlChangeRestart_ = true;
    for (int slot = 1; slot <= 2; ++slot)
    {
        const EngineCandidate* candidate = SelectedEngineCandidateForSlot(slot);
        if (!candidate)
            continue;
        const auto& checks = slot == 2 ? secondaryCustomOptionChecks_ : primaryCustomOptionChecks_;
        const int count = std::min(static_cast<int>(candidate->customOptions.size()), kMaxCustomOptionInputs);
        for (int i = 0; i < count; ++i)
        {
            if (CustomOptionIsMajority(candidate->customOptions[static_cast<size_t>(i)]))
                UiSetChecked(checks[static_cast<size_t>(i)], majorityEnabled_);
        }
    }
    suppressControlChangeRestart_ = previousSuppress;
}

void ChessApp::ApplyCustomOptionValueChange(int slot, int index)
{
    const EngineCandidate* candidate = SelectedEngineCandidateForSlot(slot);
    if (!candidate || index < 0 || index >= static_cast<int>(candidate->customOptions.size()))
        return;

    const CustomUciOption& option = candidate->customOptions[static_cast<size_t>(index)];
    if (CustomOptionIsForceJump(option))
    {
        const auto& checks = slot == 2 ? secondaryCustomOptionChecks_ : primaryCustomOptionChecks_;
        const QWidget* check = checks[static_cast<size_t>(index)];
        const bool enabled = check && UiIsChecked(check);
        if (forceJumpCheck_)
            UiSetChecked(forceJumpCheck_, enabled);
        HandleControlCommand(ID_FORCE_JUMP_CHECK, UiEvent::Clicked);
        return;
    }
    if (CustomOptionIsMajority(option))
    {
        const auto& checks = slot == 2 ? secondaryCustomOptionChecks_ : primaryCustomOptionChecks_;
        const QWidget* check = checks[static_cast<size_t>(index)];
        const bool enabled = check && UiIsChecked(check);
        if (majorityCheck_)
            UiSetChecked(majorityCheck_, enabled);
        HandleControlCommand(ID_MAJORITY_CHECK, UiEvent::Clicked);
        return;
    }

    std::string committedValue;
    if (CustomOptionIsType(option, "check"))
    {
        const auto& checks = slot == 2 ? secondaryCustomOptionChecks_ : primaryCustomOptionChecks_;
        const QWidget* check = checks[static_cast<size_t>(index)];
        committedValue = (check && UiIsChecked(check))
            ? "true" : "false";
    }
    else
    {
        const auto& edits = slot == 2 ? secondaryCustomOptionEdits_ : primaryCustomOptionEdits_;
        committedValue = TrimAscii(WideToUtf8(UiGetText(edits[static_cast<size_t>(index)])));
        if (committedValue.empty())
            committedValue = option.defaultValue;
    }
    StoreCustomOptionOverride(slot, option, committedValue);

    // Changing a UCI option under a running search is unsafe for many engines.
    // If a worker is active, reload processes asynchronously; the new controls
    // are applied after readyok. Otherwise apply immediately.
    if (!EngineLifecycleWorkersIdle() || fullEngineRestartPending_)
    {
        RequestFullEngineRestartDeferred(
            L"custom UCI option changed: " + Utf8ToWide(option.name),
            true, 50, AppModeUsesPlayingEngine(appMode_));
        return;
    }

    ApplyUciConfigToEngineSlot(slot);
    if ((slot == 2 && UseSecondaryForAnalysisSelection()) ||
        (slot == 1 && !UseSecondaryForAnalysisSelection()))
        ApplyUciConfigToAnalysisEngine();
    engineStatusText_ = L"Applied custom UCI option: " + Utf8ToWide(option.name);
    UpdateGameStatus();
}

void ChessApp::ApplyCustomOptionEditChange(int slot, int index)
{
    ApplyCustomOptionValueChange(slot, index);
}

void ChessApp::ApplyCustomOptionCheckChange(int slot, int index)
{
    ApplyCustomOptionValueChange(slot, index);
}

void ChessApp::ApplyCustomOptionButton(int slot, int index)
{
    const EngineCandidate* candidate = SelectedEngineCandidateForSlot(slot);
    if (!candidate || index < 0 || index >= static_cast<int>(candidate->customOptions.size()))
        return;
    const CustomUciOption& option = candidate->customOptions[static_cast<size_t>(index)];
    if (!CustomOptionIsType(option, "button"))
        return;

    if (!EngineLifecycleWorkersIdle() || fullEngineRestartPending_)
    {
        engineStatusText_ = L"Custom UCI button is available after the active search stops: ";
        engineStatusText_ += Utf8ToWide(option.name);
        UpdateGameStatus();
        return;
    }

    const std::vector<std::pair<std::string, std::string>> command = { { option.name, std::string{} } };
    StockfishEngine* target = slot == 2 ? &secondaryEngine_ : &engine_;
    bool applied = target && target->IsRunning() && target->ApplyUciOptions(command);
    if ((slot == 2 && UseSecondaryForAnalysisSelection()) ||
        (slot == 1 && !UseSecondaryForAnalysisSelection()))
    {
        if (analysisEngine_.IsRunning())
            applied = analysisEngine_.ApplyUciOptions(command) && applied;
    }

    engineStatusText_ = applied
        ? L"Ran custom UCI button: " + Utf8ToWide(option.name)
        : L"Failed to run custom UCI button: " + Utf8ToWide(option.name);
    UpdateGameStatus();
    RequestRepaint();
}
