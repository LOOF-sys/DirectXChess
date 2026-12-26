// Reading engine settings from the UI and engine-selection queries.

#include "app/ChessApp.h"

EngineSettings ChessApp::ReadPrimaryEngineSettings()
{
    EngineSettings settings;
    settings.maximumStrength = UiIsChecked(maxStrengthCheck_) || !SelectedEngineSupportsElo(primaryEngineCombo_);
    settings.elo = ReadEloEditForEngine(eloEdit_, primaryEngineCombo_);
    settings.depth = ReadDepthEditForEngine(depthEdit_);
    settings.timeoutMs = ReadEngineTimeoutMs();
    settings.threads = ReadEngineThreads();
    FillClockSettings(settings);
    settings.retryLowerDepth = false;
    settings.eloOptionName = SelectedEngineEloOptionName(primaryEngineCombo_);
    settings.forceJump = forceJumpEnabled_;
    settings.sendForceJumpOption = IsCheckersVariant(boardVariant_) &&
        SelectedEngineSupportsForceJump(primaryEngineCombo_);
    settings.majority = majorityEnabled_;
    settings.sendMajorityOption = IsCheckersVariant(boardVariant_) &&
        SelectedEngineSupportsMajority(primaryEngineCombo_);
    settings.randomizeLines = IsRandomizeLinesEnabled();
    settings.randomizeLineCount = AnalysisLineCount();
    settings.humanMove = IsHumanMoveEnabled();
    settings.humanTime = IsHumanTimeEnabled();
    settings.instantReply = IsInstantReplyEnabled();
    settings.moveDelayMs = ReadMoveDelayMs();
    settings.humanElo = ReadHumanElo();
    settings.humanDepthOffset = ReadHumanDepthOffset();
    FillHumanTimingAndInstantSettings(settings);
    return settings;
}

EngineSettings ChessApp::ReadSecondaryEngineSettings()
{
    EngineSettings settings;
    settings.maximumStrength = UiIsChecked(secondaryMaxStrengthCheck_) || !SelectedEngineSupportsElo(secondaryEngineCombo_);
    settings.elo = ReadEloEditForEngine(secondaryEloEdit_, secondaryEngineCombo_);
    settings.depth = ReadDepthEditForEngine(secondaryDepthEdit_);
    settings.timeoutMs = ReadEngineTimeoutMs();
    settings.threads = ReadEngineThreads();
    FillClockSettings(settings);
    settings.retryLowerDepth = false;
    settings.eloOptionName = SelectedEngineEloOptionName(secondaryEngineCombo_);
    settings.forceJump = forceJumpEnabled_;
    settings.sendForceJumpOption = IsCheckersVariant(boardVariant_) &&
        SelectedEngineSupportsForceJump(secondaryEngineCombo_);
    settings.majority = majorityEnabled_;
    settings.sendMajorityOption = IsCheckersVariant(boardVariant_) &&
        SelectedEngineSupportsMajority(secondaryEngineCombo_);
    settings.moveDelayMs = ReadMoveDelayMs();
    settings.randomizeLines = IsRandomizeLinesEnabled();
    settings.randomizeLineCount = AnalysisLineCount();
    settings.instantReply = IsInstantReplyEnabled();
    FillHumanTimingAndInstantSettings(settings);
    return settings;
}

bool ChessApp::UseSecondaryForAnalysisSelection() const
{
    return secondaryUseForAnalysisCheck_ &&
        UiIsChecked(secondaryUseForAnalysisCheck_);
}

bool ChessApp::AnalysisEngineReady() const
{
    return analysisEngineReady_ && analysisEngine_.IsRunning();
}

EngineSettings ChessApp::ReadAnalysisEngineSettings()
{
    // The opponent may be weakened on purpose; judging positions and moves
    // always needs the engine at full strength.
    const bool secondary = UseSecondaryForAnalysisSelection();
    EngineSettings settings = secondary ? ReadSecondaryEngineSettings() : ReadPrimaryEngineSettings();
    settings.maximumStrength = true;
    settings.elo = SelectedEngineMaxElo(secondary ? secondaryEngineCombo_ : primaryEngineCombo_);
    return settings;
}

std::wstring ChessApp::SelectedAnalysisEnginePath() const
{
    return SelectedEnginePath(UseSecondaryForAnalysisSelection() ? secondaryEngineCombo_ : primaryEngineCombo_);
}

std::wstring ChessApp::SelectedAnalysisEngineDisplayName() const
{
    QWidget* combo = UseSecondaryForAnalysisSelection() ? secondaryEngineCombo_ : primaryEngineCombo_;
    const EngineCandidate* candidate = SelectedEngineCandidateIncludingLoading(combo);
    if (!candidate || candidate->displayName.empty())
        return L"Analysis engine";
    return candidate->displayName;
}

int ChessApp::ComboSelectedIndex(QWidget* combo) const
{
    if (!combo)
        return 0;
    LRESULT selected = UiComboIndex(combo);
    if (selected == CB_ERR)
        return 0;
    return ClampInt(static_cast<int>(selected), 0, std::max(0, static_cast<int>(detectedEngines_.size()) - 1));
}

int ChessApp::EngineIndexForPath(const std::wstring& path) const
{
    if (path.empty())
        return -1;

    for (int i = 0; i < static_cast<int>(detectedEngines_.size()); ++i)
    {
        if (SamePathNoCase(detectedEngines_[static_cast<size_t>(i)].path, path))
            return i;
    }

    return -1;
}

int ChessApp::FirstReadyEngineIndex() const
{
    for (int i = 0; i < static_cast<int>(detectedEngines_.size()); ++i)
    {
        if (detectedEngines_[static_cast<size_t>(i)].startupReady)
            return i;
    }
    return -1;
}

int ChessApp::ReadyEngineCount() const
{
    int count = 0;
    for (const EngineCandidate& engine : detectedEngines_)
        if (engine.startupReady)
            ++count;
    return count;
}

bool ChessApp::HaveReadyEngines() const
{
    return ReadyEngineCount() > 0;
}

const EngineCandidate* ChessApp::SelectedEngineCandidateIncludingLoading(QWidget* combo) const
{
    if (detectedEngines_.empty())
        return nullptr;

    const int index = ComboSelectedIndex(combo);
    if (index < 0 || index >= static_cast<int>(detectedEngines_.size()))
        return nullptr;

    return &detectedEngines_[static_cast<size_t>(index)];
}

std::wstring ChessApp::SelectedEnginePathIncludingLoading(QWidget* combo) const
{
    const EngineCandidate* candidate = SelectedEngineCandidateIncludingLoading(combo);
    return candidate ? candidate->path : std::wstring{};
}

bool ChessApp::SelectedEngineIsStartupLoading(QWidget* combo) const
{
    const EngineCandidate* candidate = SelectedEngineCandidateIncludingLoading(combo);
    return candidate && !candidate->startupReady;
}

std::wstring ChessApp::SelectedEnginePath(QWidget* combo) const
{
    const EngineCandidate* candidate = SelectedEngineCandidate(combo);
    return candidate ? candidate->path : std::wstring{};
}

std::wstring ChessApp::SelectedEngineDisplayName(int slot) const
{
    QWidget* combo = slot == 2 ? secondaryEngineCombo_ : primaryEngineCombo_;
    const EngineCandidate* candidate = SelectedEngineCandidateIncludingLoading(combo);
    if (!candidate)
        return L"none";
    return candidate->displayName;
}

bool ChessApp::ContainsCaseInsensitive(const std::wstring& haystack, const std::wstring& needle)
{
    if (needle.empty())
        return true;
    return LowerWideText(haystack).find(LowerWideText(needle)) != std::wstring::npos;
}

bool ChessApp::CandidateIs4Checkers(const EngineCandidate* candidate)
{
    if (!candidate)
        return false;

    // The protocol marker is intentionally part of the UCI display name.
    // A conforming engine should answer, for example,
    //   id name My Engine 4checkers
    // during the normal `uci` handshake. If no id name is supplied, the
    // existing discovery code falls back to the executable base name, so a
    // filename containing 4checkers still works without treating an unrelated
    // parent-directory name as an engine capability declaration.
    return ContainsCaseInsensitive(candidate->displayName, L"4checkers");
}

bool ChessApp::CandidateSupportsForceJump(const EngineCandidate* candidate)
{
    return candidate && candidate->hasForceJumpOption;
}

bool ChessApp::SelectedEngineSupportsForceJump(QWidget* combo) const
{
    return CandidateSupportsForceJump(SelectedEngineCandidate(combo));
}

bool ChessApp::CandidateSupportsMajority(const EngineCandidate* candidate)
{
    if (!candidate)
        return false;
    for (const CustomUciOption& option : candidate->customOptions)
    {
        if (CustomOptionIsMajority(option) && CustomOptionIsType(option, "check"))
            return true;
    }
    return false;
}

bool ChessApp::SelectedEngineSupportsMajority(QWidget* combo) const
{
    return CandidateSupportsMajority(SelectedEngineCandidate(combo));
}

bool ChessApp::EngineSlotSupportsBoardVariant(int slot, BoardVariant variant) const
{
    QWidget* combo = slot == 2 ? secondaryEngineCombo_ : primaryEngineCombo_;
    const EngineCandidate* candidate = SelectedEngineCandidate(combo);
    if (!candidate)
        return false;
    const bool checkersEngine = CandidateIs4Checkers(candidate);
    if (IsCheckersVariant(variant))
    {
        // Standard compulsory-capture Checkers remains compatible with older
        // 4checkers engines. The optional-capture house rule requires an engine
        // that explicitly advertises the ForceJump check option.
        return checkersEngine &&
            (forceJumpEnabled_ || CandidateSupportsForceJump(candidate)) &&
            (!majorityEnabled_ || CandidateSupportsMajority(candidate));
    }
    return !checkersEngine;
}

bool ChessApp::AnalysisSelectionSupportsBoardVariant(BoardVariant variant) const
{
    QWidget* combo = UseSecondaryForAnalysisSelection() ? secondaryEngineCombo_ : primaryEngineCombo_;
    const EngineCandidate* candidate = SelectedEngineCandidate(combo);
    if (!candidate)
        return false;
    const bool checkersEngine = CandidateIs4Checkers(candidate);
    if (IsCheckersVariant(variant))
        return checkersEngine &&
        (forceJumpEnabled_ || CandidateSupportsForceJump(candidate)) &&
        (!majorityEnabled_ || CandidateSupportsMajority(candidate));
    return !checkersEngine;
}

const EngineCandidate* ChessApp::SelectedEngineCandidate(QWidget* combo) const
{
    const EngineCandidate* candidate = SelectedEngineCandidateIncludingLoading(combo);
    if (!candidate || !candidate->startupReady)
        return nullptr;
    return candidate;
}

bool ChessApp::SelectedEngineSupportsElo(QWidget* combo) const
{
    const EngineCandidate* candidate = SelectedEngineCandidate(combo);
    return candidate && candidate->hasEloRange && candidate->eloMin <= candidate->eloMax;
}

int ChessApp::SelectedEngineMaxElo(QWidget* combo) const
{
    const EngineCandidate* candidate = SelectedEngineCandidate(combo);
    return SelectedEngineSupportsElo(combo) ? candidate->eloMax : 0;
}

std::string ChessApp::SelectedEngineEloOptionName(QWidget* combo) const
{
    const EngineCandidate* candidate = SelectedEngineCandidate(combo);
    if (!candidate || candidate->eloOptionName.empty())
        return "UCI_Elo";
    return candidate->eloOptionName;
}

void ChessApp::SetEloEditToSelectedEngineMax(QWidget* edit, QWidget* combo)
{
    if (!edit)
        return;

    const EngineCandidate* candidate = SelectedEngineCandidate(combo);
    if (candidate && candidate->hasEloRange && candidate->eloMin <= candidate->eloMax)
    {
        const int maxElo = candidate->eloMax;
        std::wstring text = std::to_wstring(maxElo);
        UiSetText(edit, text.c_str());
    }
    else
    {
        UiSetText(edit, L"");
    }
}

int ChessApp::ReadEloEditForEngine(QWidget* edit, QWidget* combo) const
{
    const EngineCandidate* candidate = SelectedEngineCandidate(combo);
    if (!candidate || !candidate->hasEloRange || candidate->eloMin > candidate->eloMax)
        return 0;

    return ReadIntEditNoWrite(edit, candidate->eloMax, candidate->eloMin, candidate->eloMax);
}

bool ChessApp::EnforceMaxStrengthForEnginesWithoutElo(bool updateStatus)
{
    bool changed = false;

    if (maxStrengthCheck_ && !SelectedEngineSupportsElo(primaryEngineCombo_))
    {
        if (!UiIsChecked(maxStrengthCheck_))
            changed = true;
        UiSetChecked(maxStrengthCheck_, true);
        SetEloEditToSelectedEngineMax(eloEdit_, primaryEngineCombo_);
    }

    if (secondaryMaxStrengthCheck_ && !SelectedEngineSupportsElo(secondaryEngineCombo_))
    {
        if (!UiIsChecked(secondaryMaxStrengthCheck_))
            changed = true;
        UiSetChecked(secondaryMaxStrengthCheck_, true);
        SetEloEditToSelectedEngineMax(secondaryEloEdit_, secondaryEngineCombo_);
    }

    if (changed && updateStatus)
        engineStatusText_ = L"Selected engine does not expose UCI_Elo/Elo strength control; Maximum strength is required.";

    return changed;
}

int ChessApp::ReadDepthEditForEngine(QWidget* edit) const
{
    // No artificial lower/upper depth clamp. If the box is empty, keep 14.
    // Before sending UCI "go depth", we only normalize <=0 to 1 so engines
    // are not sent an invalid non-positive depth.
    return ReadIntEditNoWrite(edit, 14, 1, 0);
}

int ChessApp::ReadEngineTimeoutMs() const
{
    const int seconds = ReadIntEditNoWrite(engineTimeoutEdit_, 0, 0, 3600);
    return seconds <= 0 ? 0 : seconds * 1000;
}

int ChessApp::ReadEngineThreads() const
{
    return ReadIntEditNoWrite(engineThreadsEdit_, 4, 1, 512);
}

int ChessApp::ReadMoveDelayMs() const
{
    if (!moveDelayEdit_)
        return 0;

    const std::wstring text = UiGetText(moveDelayEdit_);
    wchar_t* end = nullptr;
    const double seconds = wcstod(text.c_str(), &end);
    if (end == text.c_str() || seconds < 0.5)
        return 0;

    const double clampedSeconds = std::min(120.0, std::max(0.5, seconds));
    return static_cast<int>(clampedSeconds * 1000.0);
}

bool ChessApp::IsHumanMoveEnabled() const
{
    return humanMoveCheck_ && UiIsChecked(humanMoveCheck_);
}

bool ChessApp::IsHumanTimeEnabled() const
{
    return humanTimeCheck_ && UiIsChecked(humanTimeCheck_);
}

bool ChessApp::IsInstantReplyEnabled() const
{
    return instantReplyCheck_ && UiIsChecked(instantReplyCheck_);
}

void ChessApp::FillHumanTimingAndInstantSettings(EngineSettings& settings) const
{
    settings.humanTimeBucketMultipliers = humanTimeBucketMultipliers_;
    settings.humanTimeBucketMultiplierMaxes = humanTimeBucketMultiplierMaxes_;
    settings.humanTimeSkipChecks = humanTimeSkipChecks_;
    settings.humanTimeOpeningHalfMoveLimit = humanTimeOpeningHalfMoveLimit_;
    settings.humanTimePieceCountSkipThreshold = humanTimePieceCountSkipThreshold_;
    settings.humanTimeOwnClockSkipMs = std::max(0, humanTimeOwnClockSkipSeconds_) * 1000;
    settings.humanTimeOpponentClockSkipMs = std::max(0, humanTimeOpponentClockSkipSeconds_) * 1000;
    settings.instantReplyConditions = instantReplyConditions_;
}

bool ChessApp::IsRandomizeLinesEnabled() const
{
    return randomizeLinesCheck_ && UiIsChecked(randomizeLinesCheck_);
}

int ChessApp::ReadHumanElo() const
{
    return ReadIntEditNoWrite(humanEloEdit_, 2400, 600, 3600);
}

int ChessApp::ReadHumanDepthOffset() const
{
    return ReadIntEditNoWrite(humanDepthOffsetEdit_, 0, -12, 12);
}

bool ChessApp::IsRepetitionDrawEnabled() const
{
    return repetitionDrawCheck_ && UiIsChecked(repetitionDrawCheck_);
}

bool ChessApp::IsFiftyMoveDrawEnabled() const
{
    return fiftyMoveDrawCheck_ && UiIsChecked(fiftyMoveDrawCheck_);
}

bool ChessApp::IsMaterialDrawEnabled() const
{
    return materialDrawCheck_ && UiIsChecked(materialDrawCheck_);
}

void ChessApp::ApplyEngineEloRangesToEdits()
{
    SetEloEditToSelectedEngineMax(eloEdit_, primaryEngineCombo_);
    SetEloEditToSelectedEngineMax(secondaryEloEdit_, secondaryEngineCombo_);
    EnforceMaxStrengthForEnginesWithoutElo(false);
    RefreshCustomOptionControls();
}
