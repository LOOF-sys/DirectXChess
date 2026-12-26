// Option dialogs: human-like thinking time, instant recaptures, GIF and MP4
// export settings. Values are committed live while editing and once more when
// the dialog closes.

#include "app/ChessApp.h"
#include "gui/Theme.h"

#include <QtWidgets/QDialogButtonBox>

namespace
{
    QLabel* DialogHint(const QString& text)
    {
        auto* label = new QLabel(text);
        label->setProperty("muted", true);
        label->setWordWrap(true);
        return label;
    }

    QFormLayout* DialogForm(QGroupBox* group)
    {
        auto* form = new QFormLayout(group);
        form->setHorizontalSpacing(14);
        form->setVerticalSpacing(7);
        form->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);
        return form;
    }
}

QWidget* ChessApp::MakePopupEdit(const std::wstring& text, int id)
{
    auto* edit = new QLineEdit(ToQString(text));
    edit->setMaximumWidth(90);
    WireControl(edit, id);
    return edit;
}

QWidget* ChessApp::MakePopupSpin(int value, int minimum, int maximum, int id, const QString& suffix)
{
    auto* spin = new QSpinBox;
    spin->setRange(minimum, maximum);
    spin->setValue(ClampInt(value, minimum, maximum));
    spin->setSuffix(suffix);
    spin->setMinimumWidth(110);
    spin->setAccelerated(true);
    WireControl(spin, id);
    return spin;
}

QWidget* ChessApp::MakePopupCheck(const wchar_t* text, int id, bool checked)
{
    auto* check = new QCheckBox(ToQString(text));
    check->setChecked(checked);
    WireControl(check, id);
    return check;
}

void ChessApp::RunOptionsDialog(OptionsPopupKind kind, const QString& title,
    const std::function<void(QVBoxLayout&)>& build)
{
    CloseOptionsPopup();

    QDialog dialog(view_ ? view_->DialogParent() : nullptr);
    dialog.setWindowTitle(title);
    dialog.setModal(true);
    optionsPopupKind_ = kind;
    optionsPopup_ = &dialog;

    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(16, 14, 16, 12);
    layout->setSpacing(10);
    build(*layout);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::accept);
    layout->addWidget(buttons);

    theme::ApplyDarkTitleBar(&dialog);
    dialog.exec();
    CloseOptionsPopup();
}

void ChessApp::CloseOptionsPopup()
{
    if (optionsPopup_)
    {
        // Commit anything still sitting in an edit box before the controls go away.
        if (optionsPopupKind_ == OptionsPopupKind::GifExport)
            CommitGifExportPopupState(false);
        else if (optionsPopupKind_ == OptionsPopupKind::Mp4Export)
            CommitMp4ExportPopupState(false);
        else
            SaveHumanTimeInstantSettingsFile();

        if (auto* dialog = qobject_cast<QDialog*>(optionsPopup_.data()); dialog && dialog->isVisible())
            dialog->accept();
    }
    OnOptionsPopupDestroyed();
}

void ChessApp::OnOptionsPopupDestroyed()
{
    optionsPopup_ = nullptr;
    optionsPopupKind_ = OptionsPopupKind::None;
    humanTimeMultiplierEdits_.fill(nullptr);
    humanTimeMultiplierMaxEdits_.fill(nullptr);
    humanTimeThresholdEdits_.fill(nullptr);
    humanTimeSkipChecksControls_.fill(nullptr);
    instantReplyConditionChecks_.fill(nullptr);
    gifExportSettingEdits_.fill(nullptr);
    gifExportShowLinesCheck_ = nullptr;
    gifExportEmbedPgnCheck_ = nullptr;
    gifExportShowEloAccuracyCheck_ = nullptr;
    gifExportShowBrilliantPathwayCheck_ = nullptr;
    gifExportPieceAnimationsCheck_ = nullptr;
    gifExportSmoothEvalCheck_ = nullptr;
    mp4ExportSettingEdits_.fill(nullptr);
    mp4ExportShowLinesCheck_ = nullptr;
    mp4ExportEmbedPgnCheck_ = nullptr;
    mp4ExportShowEloAccuracyCheck_ = nullptr;
    mp4ExportShowEvalBarCheck_ = nullptr;
    mp4ExportShowEvalGraphCheck_ = nullptr;
    mp4ExportShowMoveListCheck_ = nullptr;
    mp4ExportShowQualitySummaryCheck_ = nullptr;
    mp4ExportShowArrowsCheck_ = nullptr;
    mp4ExportShowBrilliantPathwayCheck_ = nullptr;
    mp4ExportIncludeAudioCheck_ = nullptr;
    mp4ExportYoutubeShortsCheck_ = nullptr;
    mp4ExportPieceAnimationsCheck_ = nullptr;
    mp4ExportSmoothEvalCheck_ = nullptr;
    mp4ExportShowWinnerCheck_ = nullptr;
    mp4ExportFindMoveCheck_ = nullptr;
    mp4ExportIntroCheck_ = nullptr;
}

void ChessApp::ShowHumanTimeOptionsPopup()
{
    RunOptionsDialog(OptionsPopupKind::HumanTime, QStringLiteral("Human-like thinking time"), [this](QVBoxLayout& layout) {
        layout.addWidget(DialogHint(QStringLiteral(
            "Thinking time is scaled by how the position looks. Leave a maximum blank to use a fixed multiplier.")));

        auto* multipliers = new QGroupBox(QStringLiteral("Time multipliers"));
        auto* grid = new QGridLayout(multipliers);
        grid->setHorizontalSpacing(10);
        grid->setVerticalSpacing(6);
        grid->addWidget(DialogHint(QStringLiteral("minimum")), 0, 1);
        grid->addWidget(DialogHint(QStringLiteral("maximum")), 0, 2);
        static const wchar_t* labels[kHumanTimeBucketMultiplierCount] = {
            L"Obvious move", L"Routine move", L"Trade", L"Tactical", L"Critical"
        };
        for (int i = 0; i < kHumanTimeBucketMultiplierCount; ++i)
        {
            grid->addWidget(new QLabel(ToQString(labels[i])), i + 1, 0);
            humanTimeMultiplierEdits_[static_cast<size_t>(i)] = MakePopupEdit(
                FormatMultiplierText(humanTimeBucketMultipliers_[static_cast<size_t>(i)]),
                ID_HUMAN_TIME_MULTIPLIER_EDIT_BASE + i);
            humanTimeMultiplierMaxEdits_[static_cast<size_t>(i)] = MakePopupEdit(
                FormatOptionalMultiplierText(humanTimeBucketMultiplierMaxes_[static_cast<size_t>(i)]),
                ID_HUMAN_TIME_MULTIPLIER_MAX_EDIT_BASE + i);
            grid->addWidget(humanTimeMultiplierEdits_[static_cast<size_t>(i)], i + 1, 1);
            grid->addWidget(humanTimeMultiplierMaxEdits_[static_cast<size_t>(i)], i + 1, 2);
        }
        layout.addWidget(multipliers);

        auto* thresholds = new QGroupBox(QStringLiteral("Thresholds"));
        QFormLayout* form = DialogForm(thresholds);
        humanTimeThresholdEdits_[kHtThresholdOpeningHalfMoves] = MakePopupSpin(
            humanTimeOpeningHalfMoveLimit_, 0, 80, ID_HUMAN_TIME_THRESHOLD_EDIT_BASE + kHtThresholdOpeningHalfMoves);
        humanTimeThresholdEdits_[kHtThresholdPieceCount] = MakePopupSpin(
            humanTimePieceCountSkipThreshold_, 0, 32, ID_HUMAN_TIME_THRESHOLD_EDIT_BASE + kHtThresholdPieceCount);
        humanTimeThresholdEdits_[kHtThresholdOwnClockSeconds] = MakePopupSpin(
            humanTimeOwnClockSkipSeconds_, 0, 3600, ID_HUMAN_TIME_THRESHOLD_EDIT_BASE + kHtThresholdOwnClockSeconds, QStringLiteral(" s"));
        humanTimeThresholdEdits_[kHtThresholdOpponentClockSeconds] = MakePopupSpin(
            humanTimeOpponentClockSkipSeconds_, 0, 3600, ID_HUMAN_TIME_THRESHOLD_EDIT_BASE + kHtThresholdOpponentClockSeconds, QStringLiteral(" s"));
        form->addRow(QStringLiteral("Opening half-moves"), humanTimeThresholdEdits_[kHtThresholdOpeningHalfMoves]);
        form->addRow(QStringLiteral("Piece count below"), humanTimeThresholdEdits_[kHtThresholdPieceCount]);
        form->addRow(QStringLiteral("Own clock below"), humanTimeThresholdEdits_[kHtThresholdOwnClockSeconds]);
        form->addRow(QStringLiteral("Opponent clock below"), humanTimeThresholdEdits_[kHtThresholdOpponentClockSeconds]);
        layout.addWidget(thresholds);

        auto* skips = new QGroupBox(QStringLiteral("Move instantly when"));
        auto* skipLayout = new QVBoxLayout(skips);
        static const wchar_t* skipLabels[kHumanTimeSkipCheckCount] = {
            L"Piece count is below the threshold",
            L"The side to move is in check",
            L"Still within the opening half-moves",
            L"The chosen move is a capture",
            L"The move escapes a threatened piece",
            L"Our clock is below the minimum",
            L"The opponent's clock is below the minimum"
        };
        for (int i = 0; i < kHumanTimeSkipCheckCount; ++i)
        {
            humanTimeSkipChecksControls_[static_cast<size_t>(i)] = MakePopupCheck(
                skipLabels[i], ID_HUMAN_TIME_SKIP_CHECK_BASE + i, humanTimeSkipChecks_[static_cast<size_t>(i)]);
            skipLayout->addWidget(humanTimeSkipChecksControls_[static_cast<size_t>(i)]);
        }
        layout.addWidget(skips);
    });
}

void ChessApp::ShowInstantReplyOptionsPopup()
{
    RunOptionsDialog(OptionsPopupKind::InstantReply, QStringLiteral("Instant recaptures"), [this](QVBoxLayout& layout) {
        layout.addWidget(DialogHint(QStringLiteral("Obvious replies are played immediately, using a quick depth-8 check from the secondary engine.")));
        auto* group = new QGroupBox(QStringLiteral("Conditions"));
        auto* groupLayout = new QVBoxLayout(group);
        static const wchar_t* labels[kInstantReplyConditionCount] = {
            L"Use the secondary engine's depth-8 recapture",
            L"Skip thinking time on a depth-8 mate line",
            L"Skip thinking time on a depth-8 promotion line",
            L"Do not instantly recapture while in check",
            L"Do not instantly recapture if it gives check"
        };
        for (int i = 0; i < kInstantReplyConditionCount; ++i)
        {
            instantReplyConditionChecks_[static_cast<size_t>(i)] = MakePopupCheck(
                labels[i], ID_INSTANT_REPLY_CONDITION_CHECK_BASE + i, instantReplyConditions_[static_cast<size_t>(i)]);
            groupLayout->addWidget(instantReplyConditionChecks_[static_cast<size_t>(i)]);
        }
        layout.addWidget(group);
    });
}

void ChessApp::ShowGifExportOptionsPopup()
{
    RunOptionsDialog(OptionsPopupKind::GifExport, QStringLiteral("GIF export settings"), [this](QVBoxLayout& layout) {
        layout.addWidget(DialogHint(QStringLiteral(
            "The GIF looks like the app and shows the analysis that is there now. For verdicts on every move, run Analyze with Game history first.")));

        auto* size = new QGroupBox(QStringLiteral("Size and timing"));
        QFormLayout* form = DialogForm(size);
        gifExportSettingEdits_[kGifSettingWidth] = MakePopupSpin(gifExportWidth_, 160, 2048, ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifSettingWidth, QStringLiteral(" px"));
        gifExportSettingEdits_[kGifSettingHeight] = MakePopupSpin(gifExportHeight_, 180, 2048, ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifSettingHeight, QStringLiteral(" px"));
        gifExportSettingEdits_[kGifSettingMoveDelayMs] = MakePopupSpin(gifExportMoveDelayMs_, 10, 60000, ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifSettingMoveDelayMs, QStringLiteral(" ms"));
        gifExportSettingEdits_[kGifSettingStartDelayMs] = MakePopupSpin(gifExportStartDelayMs_, 10, 60000, ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifSettingStartDelayMs, QStringLiteral(" ms"));
        gifExportSettingEdits_[kGifSettingFinalDelayMs] = MakePopupSpin(gifExportFinalDelayMs_, 10, 60000, ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifSettingFinalDelayMs, QStringLiteral(" ms"));
        gifExportSettingEdits_[kGifSettingBrilliantPauseMultiplier] = MakePopupEdit(
            FormatPopupDouble(gifExportBrilliantPauseMultiplier_), ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifSettingBrilliantPauseMultiplier);
        gifExportSettingEdits_[kGifSettingBlunderPauseMultiplier] = MakePopupEdit(
            FormatPopupDouble(gifExportBlunderPauseMultiplier_), ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifSettingBlunderPauseMultiplier);
        form->addRow(QStringLiteral("Width"), gifExportSettingEdits_[kGifSettingWidth]);
        form->addRow(QStringLiteral("Height"), gifExportSettingEdits_[kGifSettingHeight]);
        form->addRow(QStringLiteral("Time per move"), gifExportSettingEdits_[kGifSettingMoveDelayMs]);
        form->addRow(QStringLiteral("Start pause"), gifExportSettingEdits_[kGifSettingStartDelayMs]);
        form->addRow(QStringLiteral("Final pause"), gifExportSettingEdits_[kGifSettingFinalDelayMs]);
        form->addRow(QStringLiteral("Brilliant pause ×"), gifExportSettingEdits_[kGifSettingBrilliantPauseMultiplier]);
        form->addRow(QStringLiteral("Blunder pause ×"), gifExportSettingEdits_[kGifSettingBlunderPauseMultiplier]);
        layout.addWidget(size);

        auto* content = new QGroupBox(QStringLiteral("Content"));
        auto* contentLayout = new QVBoxLayout(content);
        gifExportShowLinesCheck_ = MakePopupCheck(L"Show saved lines and brilliant explanations", ID_GIF_EXPORT_SHOW_LINES_CHECK, gifExportShowLines_);
        gifExportEmbedPgnCheck_ = MakePopupCheck(L"Embed the PGN in the file", ID_GIF_EXPORT_EMBED_PGN_CHECK, gifExportEmbedPgn_);
        gifExportShowEloAccuracyCheck_ = MakePopupCheck(L"Show Elo estimate and accuracy", ID_GIF_EXPORT_SHOW_ELO_ACCURACY_CHECK, gifExportShowEloAccuracy_);
        gifExportShowBrilliantPathwayCheck_ = MakePopupCheck(L"Play out brilliant-move lines", ID_GIF_EXPORT_SHOW_BRILLIANT_PATHWAY_CHECK, gifExportShowBrilliantPathway_);
        gifExportPieceAnimationsCheck_ = MakePopupCheck(L"Animate pieces", ID_GIF_EXPORT_PIECE_ANIMATIONS_CHECK, gifExportPieceAnimations_);
        gifExportSmoothEvalCheck_ = MakePopupCheck(L"Smooth evaluation bar", ID_GIF_EXPORT_SMOOTH_EVAL_CHECK, gifExportSmoothEval_);
        for (QWidget* check : { gifExportShowLinesCheck_, gifExportEmbedPgnCheck_,
            gifExportShowEloAccuracyCheck_, gifExportShowBrilliantPathwayCheck_, gifExportPieceAnimationsCheck_, gifExportSmoothEvalCheck_ })
            contentLayout->addWidget(check);
        layout.addWidget(content);
    });
}

void ChessApp::ShowMp4ExportOptionsPopup()
{
    RunOptionsDialog(OptionsPopupKind::Mp4Export, QStringLiteral("MP4 export settings"), [this](QVBoxLayout& layout) {
        layout.addWidget(DialogHint(QStringLiteral(
            "The video looks like the app and shows the analysis that is there now. For the full review, run Analyze with Game history first.")));

        auto* columns = new QWidget;
        auto* columnsLayout = new QHBoxLayout(columns);
        columnsLayout->setContentsMargins(0, 0, 0, 0);
        columnsLayout->setSpacing(12);

        const int maxPly = static_cast<int>(history_.size());
        const int effectiveEndPly = mp4ExportEndPly_ < 0 ? maxPly : ClampInt(mp4ExportEndPly_, 0, maxPly);
        auto* video = new QGroupBox(QStringLiteral("Video and timing"));
        QFormLayout* form = DialogForm(video);
        auto spin = [&](int index, int value, int minimum, int maximum, const QString& suffix = QString()) {
            mp4ExportSettingEdits_[static_cast<size_t>(index)] = MakePopupSpin(value, minimum, maximum, ID_MP4_EXPORT_SETTING_EDIT_BASE + index, suffix);
            return mp4ExportSettingEdits_[static_cast<size_t>(index)];
        };
        auto text = [&](int index, const std::wstring& value) {
            mp4ExportSettingEdits_[static_cast<size_t>(index)] = MakePopupEdit(value, ID_MP4_EXPORT_SETTING_EDIT_BASE + index);
            return mp4ExportSettingEdits_[static_cast<size_t>(index)];
        };
        form->addRow(QStringLiteral("Width"), spin(kMp4SettingWidth, mp4ExportWidth_, 1280, 3840, QStringLiteral(" px")));
        form->addRow(QStringLiteral("Height"), spin(kMp4SettingHeight, mp4ExportHeight_, 720, 2160, QStringLiteral(" px")));
        form->addRow(QStringLiteral("Frame rate"), spin(kMp4SettingFps, mp4ExportFps_, 1, 120, QStringLiteral(" fps")));
        form->addRow(QStringLiteral("Bitrate"), spin(kMp4SettingBitrateMbps, mp4ExportBitrateMbps_, 1, 200, QStringLiteral(" Mbps")));
        form->addRow(QStringLiteral("Playback speed ×"), text(kMp4SettingPlaybackSpeed, FormatPopupDouble(mp4ExportPlaybackSpeed_)));
        form->addRow(QStringLiteral("Board scale"), spin(kMp4SettingBoardScalePercent, mp4ExportBoardScalePercent_, 60, 120, QStringLiteral(" %")));
        form->addRow(QStringLiteral("Time per move"), spin(kMp4SettingMoveDelayMs, mp4ExportMoveDelayMs_, 10, 60000, QStringLiteral(" ms")));
        form->addRow(QStringLiteral("Start hold"), spin(kMp4SettingStartDelayMs, mp4ExportStartDelayMs_, 10, 60000, QStringLiteral(" ms")));
        form->addRow(QStringLiteral("Final hold"), spin(kMp4SettingFinalDelayMs, mp4ExportFinalDelayMs_, 10, 60000, QStringLiteral(" ms")));
        form->addRow(QStringLiteral("Brilliant pause ×"), text(kMp4SettingBrilliantPauseMultiplier, FormatPopupDouble(mp4ExportBrilliantPauseMultiplier_)));
        form->addRow(QStringLiteral("Blunder pause ×"), text(kMp4SettingBlunderPauseMultiplier, FormatPopupDouble(mp4ExportBlunderPauseMultiplier_)));
        form->addRow(QStringLiteral("Line playback per move"), spin(kMp4SettingGreyboardMoveDelayMs, mp4ExportGreyboardMoveDelayMs_, 10, 60000, QStringLiteral(" ms")));
        form->addRow(QStringLiteral("Guess-the-move at ply"), spin(kMp4SettingFindMoveNumber, mp4ExportFindMoveNumber_, 1, std::max(1, maxPly)));
        form->addRow(QStringLiteral("Guess-the-move time"), spin(kMp4SettingFindMoveSeconds, mp4ExportFindMoveSeconds_, 1, 60, QStringLiteral(" s")));
        form->addRow(QStringLiteral("First ply (0 = start)"), spin(kMp4SettingStartPly, ClampInt(mp4ExportStartPly_, 0, maxPly), 0, maxPly));
        form->addRow(QStringLiteral("Last ply"), spin(kMp4SettingEndPly, effectiveEndPly, 0, maxPly));
        columnsLayout->addWidget(video);

        auto* content = new QGroupBox(QStringLiteral("Content"));
        auto* contentLayout = new QVBoxLayout(content);
        mp4ExportShowLinesCheck_ = MakePopupCheck(L"Saved engine lines", ID_MP4_EXPORT_SHOW_LINES_CHECK, mp4ExportShowLines_);
        mp4ExportEmbedPgnCheck_ = MakePopupCheck(L"Embed the PGN in the file", ID_MP4_EXPORT_EMBED_PGN_CHECK, mp4ExportEmbedPgn_);
        mp4ExportShowEloAccuracyCheck_ = MakePopupCheck(L"Elo estimate and accuracy", ID_MP4_EXPORT_SHOW_ELO_ACCURACY_CHECK, mp4ExportShowEloAccuracy_);
        mp4ExportShowEvalBarCheck_ = MakePopupCheck(L"Evaluation bar", ID_MP4_EXPORT_SHOW_EVAL_BAR_CHECK, mp4ExportShowEvalBar_);
        mp4ExportShowEvalGraphCheck_ = MakePopupCheck(L"Evaluation graph", ID_MP4_EXPORT_SHOW_EVAL_GRAPH_CHECK, mp4ExportShowEvalGraph_);
        mp4ExportShowMoveListCheck_ = MakePopupCheck(L"Move list", ID_MP4_EXPORT_SHOW_MOVE_LIST_CHECK, mp4ExportShowMoveList_);
        mp4ExportShowQualitySummaryCheck_ = MakePopupCheck(L"Move-quality summary", ID_MP4_EXPORT_SHOW_QUALITY_SUMMARY_CHECK, mp4ExportShowQualitySummary_);
        mp4ExportShowArrowsCheck_ = MakePopupCheck(L"Best-move arrows", ID_MP4_EXPORT_SHOW_ARROWS_CHECK, mp4ExportShowArrows_);
        mp4ExportShowBrilliantPathwayCheck_ = MakePopupCheck(L"Play out brilliant-move lines", ID_MP4_EXPORT_SHOW_BRILLIANT_PATHWAY_CHECK, mp4ExportShowBrilliantPathway_);
        mp4ExportShowWinnerCheck_ = MakePopupCheck(L"Result screen", ID_MP4_EXPORT_SHOW_WINNER_CHECK, mp4ExportShowWinner_);
        mp4ExportFindMoveCheck_ = MakePopupCheck(L"Guess-the-move countdown", ID_MP4_EXPORT_FIND_MOVE_CHECK, mp4ExportFindMove_);
        mp4ExportIntroCheck_ = MakePopupCheck(L"Intro: player vs player", ID_MP4_EXPORT_INTRO_CHECK, mp4ExportIntro_);
        mp4ExportPieceAnimationsCheck_ = MakePopupCheck(L"Animate pieces", ID_MP4_EXPORT_PIECE_ANIMATIONS_CHECK, mp4ExportPieceAnimations_);
        mp4ExportSmoothEvalCheck_ = MakePopupCheck(L"Smooth evaluation bar", ID_MP4_EXPORT_SMOOTH_EVAL_CHECK, mp4ExportSmoothEval_);
        mp4ExportIncludeAudioCheck_ = MakePopupCheck(L"Move and capture sounds", ID_MP4_EXPORT_INCLUDE_AUDIO_CHECK, mp4ExportIncludeAudio_);
        mp4ExportYoutubeShortsCheck_ = MakePopupCheck(L"Vertical 9:16 (YouTube Shorts)", ID_MP4_EXPORT_YOUTUBE_SHORTS_CHECK, mp4ExportYoutubeShorts_);
        for (QWidget* check : { mp4ExportShowLinesCheck_, mp4ExportEmbedPgnCheck_,
            mp4ExportShowEloAccuracyCheck_, mp4ExportShowEvalBarCheck_, mp4ExportShowEvalGraphCheck_, mp4ExportShowMoveListCheck_,
            mp4ExportShowQualitySummaryCheck_, mp4ExportShowArrowsCheck_, mp4ExportShowBrilliantPathwayCheck_, mp4ExportShowWinnerCheck_,
            mp4ExportFindMoveCheck_, mp4ExportIntroCheck_, mp4ExportPieceAnimationsCheck_, mp4ExportSmoothEvalCheck_,
            mp4ExportIncludeAudioCheck_, mp4ExportYoutubeShortsCheck_ })
            contentLayout->addWidget(check);
        contentLayout->addStretch(1);
        columnsLayout->addWidget(content);
        layout.addWidget(columns);
        layout.addWidget(DialogHint(QStringLiteral(
            "A ply is a move by one side, so ply 23 is White's 12th move. Guess-the-move stops before the chosen ply and runs a countdown. "
            "The result screen needs a finished game that is exported to the end.")));
    });
}

void ChessApp::CommitGifExportPopupState(bool updateStatus)
{
    if (gifExportSettingEdits_[kGifSettingWidth])
        gifExportWidth_ = ReadIntEditNoWrite(gifExportSettingEdits_[kGifSettingWidth], gifExportWidth_, 160, 2048);
    if (gifExportSettingEdits_[kGifSettingHeight])
        gifExportHeight_ = ReadIntEditNoWrite(gifExportSettingEdits_[kGifSettingHeight], gifExportHeight_, 180, 2048);
    if (gifExportSettingEdits_[kGifSettingMoveDelayMs])
        gifExportMoveDelayMs_ = ReadIntEditNoWrite(gifExportSettingEdits_[kGifSettingMoveDelayMs], gifExportMoveDelayMs_, 10, 60000);
    if (gifExportSettingEdits_[kGifSettingStartDelayMs])
        gifExportStartDelayMs_ = ReadIntEditNoWrite(gifExportSettingEdits_[kGifSettingStartDelayMs], gifExportStartDelayMs_, 10, 60000);
    if (gifExportSettingEdits_[kGifSettingFinalDelayMs])
        gifExportFinalDelayMs_ = ReadIntEditNoWrite(gifExportSettingEdits_[kGifSettingFinalDelayMs], gifExportFinalDelayMs_, 10, 60000);
    if (gifExportSettingEdits_[kGifSettingBrilliantPauseMultiplier])
        gifExportBrilliantPauseMultiplier_ = ReadDoubleEditNoWrite(gifExportSettingEdits_[kGifSettingBrilliantPauseMultiplier], gifExportBrilliantPauseMultiplier_, 0.0, 10.0);
    if (gifExportSettingEdits_[kGifSettingBlunderPauseMultiplier])
        gifExportBlunderPauseMultiplier_ = ReadDoubleEditNoWrite(gifExportSettingEdits_[kGifSettingBlunderPauseMultiplier], gifExportBlunderPauseMultiplier_, 0.0, 10.0);
    if (gifExportShowLinesCheck_)
        gifExportShowLines_ = UiIsChecked(gifExportShowLinesCheck_);
    if (gifExportEmbedPgnCheck_)
        gifExportEmbedPgn_ = UiIsChecked(gifExportEmbedPgnCheck_);
    if (gifExportShowEloAccuracyCheck_)
        gifExportShowEloAccuracy_ = UiIsChecked(gifExportShowEloAccuracyCheck_);
    if (gifExportShowBrilliantPathwayCheck_)
        gifExportShowBrilliantPathway_ = UiIsChecked(gifExportShowBrilliantPathwayCheck_);
    if (gifExportPieceAnimationsCheck_)
        gifExportPieceAnimations_ = UiIsChecked(gifExportPieceAnimationsCheck_);
    if (gifExportSmoothEvalCheck_)
        gifExportSmoothEval_ = UiIsChecked(gifExportSmoothEvalCheck_);

    if (updateStatus)
    {
        engineStatusText_ = L"GIF export settings updated.";
        UpdateGameStatus();
        RequestRepaint();
    }
}

void ChessApp::CommitMp4ExportPopupState(bool updateStatus)
{
    auto evenDimension = [](int value, int minimum, int maximum) {
        value = ClampInt(value, minimum, maximum);
        if (value & 1)
            --value;
        return std::max(minimum, value);
        };

    if (mp4ExportSettingEdits_[kMp4SettingWidth])
        mp4ExportWidth_ = evenDimension(ReadIntEditNoWrite(mp4ExportSettingEdits_[kMp4SettingWidth], mp4ExportWidth_, 1280, 3840), 1280, 3840);
    if (mp4ExportSettingEdits_[kMp4SettingHeight])
        mp4ExportHeight_ = evenDimension(ReadIntEditNoWrite(mp4ExportSettingEdits_[kMp4SettingHeight], mp4ExportHeight_, 720, 2160), 720, 2160);
    if (mp4ExportSettingEdits_[kMp4SettingFps])
        mp4ExportFps_ = ReadIntEditNoWrite(mp4ExportSettingEdits_[kMp4SettingFps], mp4ExportFps_, 1, 120);
    if (mp4ExportSettingEdits_[kMp4SettingBitrateMbps])
        mp4ExportBitrateMbps_ = ReadIntEditNoWrite(mp4ExportSettingEdits_[kMp4SettingBitrateMbps], mp4ExportBitrateMbps_, 1, 200);
    if (mp4ExportSettingEdits_[kMp4SettingMoveDelayMs])
        mp4ExportMoveDelayMs_ = ReadIntEditNoWrite(mp4ExportSettingEdits_[kMp4SettingMoveDelayMs], mp4ExportMoveDelayMs_, 10, 60000);
    if (mp4ExportSettingEdits_[kMp4SettingStartDelayMs])
        mp4ExportStartDelayMs_ = ReadIntEditNoWrite(mp4ExportSettingEdits_[kMp4SettingStartDelayMs], mp4ExportStartDelayMs_, 10, 60000);
    if (mp4ExportSettingEdits_[kMp4SettingFinalDelayMs])
        mp4ExportFinalDelayMs_ = ReadIntEditNoWrite(mp4ExportSettingEdits_[kMp4SettingFinalDelayMs], mp4ExportFinalDelayMs_, 10, 60000);
    if (mp4ExportSettingEdits_[kMp4SettingPlaybackSpeed])
        mp4ExportPlaybackSpeed_ = ReadDoubleEditNoWrite(mp4ExportSettingEdits_[kMp4SettingPlaybackSpeed], mp4ExportPlaybackSpeed_, 0.10, 8.0);
    if (mp4ExportSettingEdits_[kMp4SettingBoardScalePercent])
        mp4ExportBoardScalePercent_ = ReadIntEditNoWrite(mp4ExportSettingEdits_[kMp4SettingBoardScalePercent], mp4ExportBoardScalePercent_, 60, 120);
    if (mp4ExportSettingEdits_[kMp4SettingBrilliantPauseMultiplier])
        mp4ExportBrilliantPauseMultiplier_ = ReadDoubleEditNoWrite(mp4ExportSettingEdits_[kMp4SettingBrilliantPauseMultiplier], mp4ExportBrilliantPauseMultiplier_, 0.0, 10.0);
    if (mp4ExportSettingEdits_[kMp4SettingBlunderPauseMultiplier])
        mp4ExportBlunderPauseMultiplier_ = ReadDoubleEditNoWrite(mp4ExportSettingEdits_[kMp4SettingBlunderPauseMultiplier], mp4ExportBlunderPauseMultiplier_, 0.0, 10.0);
    if (mp4ExportSettingEdits_[kMp4SettingGreyboardMoveDelayMs])
        mp4ExportGreyboardMoveDelayMs_ = ReadIntEditNoWrite(
            mp4ExportSettingEdits_[kMp4SettingGreyboardMoveDelayMs],
            mp4ExportGreyboardMoveDelayMs_, 10, 60000);

    const int maxPly = static_cast<int>(history_.size());
    if (mp4ExportSettingEdits_[kMp4SettingFindMoveNumber])
        mp4ExportFindMoveNumber_ = ReadIntEditNoWrite(
            mp4ExportSettingEdits_[kMp4SettingFindMoveNumber],
            mp4ExportFindMoveNumber_, 1, std::max(1, maxPly));
    if (mp4ExportSettingEdits_[kMp4SettingFindMoveSeconds])
        mp4ExportFindMoveSeconds_ = ReadIntEditNoWrite(
            mp4ExportSettingEdits_[kMp4SettingFindMoveSeconds],
            mp4ExportFindMoveSeconds_, 1, 60);
    if (mp4ExportSettingEdits_[kMp4SettingStartPly])
        mp4ExportStartPly_ = ReadIntEditNoWrite(mp4ExportSettingEdits_[kMp4SettingStartPly], mp4ExportStartPly_, 0, maxPly);
    if (mp4ExportSettingEdits_[kMp4SettingEndPly])
    {
        const int last = ReadIntEditNoWrite(mp4ExportSettingEdits_[kMp4SettingEndPly], maxPly, 0, maxPly);
        // The end of the game stays the end when the game goes on.
        mp4ExportEndPly_ = last >= maxPly ? -1 : last;
    }
    if (mp4ExportEndPly_ >= 0 && mp4ExportEndPly_ < mp4ExportStartPly_)
        std::swap(mp4ExportStartPly_, mp4ExportEndPly_);

    if (mp4ExportShowLinesCheck_)
        mp4ExportShowLines_ = UiIsChecked(mp4ExportShowLinesCheck_);
    if (mp4ExportEmbedPgnCheck_)
        mp4ExportEmbedPgn_ = UiIsChecked(mp4ExportEmbedPgnCheck_);
    if (mp4ExportShowEloAccuracyCheck_)
        mp4ExportShowEloAccuracy_ = UiIsChecked(mp4ExportShowEloAccuracyCheck_);
    if (mp4ExportShowEvalBarCheck_)
        mp4ExportShowEvalBar_ = UiIsChecked(mp4ExportShowEvalBarCheck_);
    if (mp4ExportShowEvalGraphCheck_)
        mp4ExportShowEvalGraph_ = UiIsChecked(mp4ExportShowEvalGraphCheck_);
    if (mp4ExportShowMoveListCheck_)
        mp4ExportShowMoveList_ = UiIsChecked(mp4ExportShowMoveListCheck_);
    if (mp4ExportShowQualitySummaryCheck_)
        mp4ExportShowQualitySummary_ = UiIsChecked(mp4ExportShowQualitySummaryCheck_);
    if (mp4ExportShowArrowsCheck_)
        mp4ExportShowArrows_ = UiIsChecked(mp4ExportShowArrowsCheck_);
    if (mp4ExportShowBrilliantPathwayCheck_)
        mp4ExportShowBrilliantPathway_ = UiIsChecked(mp4ExportShowBrilliantPathwayCheck_);
    if (mp4ExportIncludeAudioCheck_)
        mp4ExportIncludeAudio_ = UiIsChecked(mp4ExportIncludeAudioCheck_);
    if (mp4ExportYoutubeShortsCheck_)
        mp4ExportYoutubeShorts_ = UiIsChecked(mp4ExportYoutubeShortsCheck_);
    if (mp4ExportPieceAnimationsCheck_)
        mp4ExportPieceAnimations_ = UiIsChecked(mp4ExportPieceAnimationsCheck_);
    if (mp4ExportSmoothEvalCheck_)
        mp4ExportSmoothEval_ = UiIsChecked(mp4ExportSmoothEvalCheck_);
    if (mp4ExportShowWinnerCheck_)
        mp4ExportShowWinner_ = UiIsChecked(mp4ExportShowWinnerCheck_);
    if (mp4ExportFindMoveCheck_)
        mp4ExportFindMove_ = UiIsChecked(mp4ExportFindMoveCheck_);
    if (mp4ExportIntroCheck_)
        mp4ExportIntro_ = UiIsChecked(mp4ExportIntroCheck_);

    if (updateStatus)
    {
        engineStatusText_ = mp4ExportYoutubeShorts_
            ? L"MP4 export settings updated (9:16 YouTube Shorts, H.264 / optional AAC)."
            : L"MP4 export settings updated (horizontal H.264 / optional AAC).";
        UpdateGameStatus();
        RequestRepaint();
    }
}

bool ChessApp::HandleOptionsPopupCommand(int id, UiEvent event)
{
    if (id >= ID_HUMAN_TIME_MULTIPLIER_EDIT_BASE && id < ID_HUMAN_TIME_MULTIPLIER_EDIT_BASE + kHumanTimeBucketMultiplierCount)
    {
        const int index = id - ID_HUMAN_TIME_MULTIPLIER_EDIT_BASE;
        if (event != UiEvent::Clicked)
        {
            humanTimeBucketMultipliers_[static_cast<size_t>(index)] = ReadDoubleEditNoWrite(
                humanTimeMultiplierEdits_[static_cast<size_t>(index)],
                humanTimeBucketMultipliers_[static_cast<size_t>(index)],
                0.0,
                10.0);
            engineStatusText_ = L"Human Time multiplier min updated.";
            UpdateGameStatus();
            RequestRepaint();
        }
        return true;
    }

    if (id >= ID_HUMAN_TIME_MULTIPLIER_MAX_EDIT_BASE && id < ID_HUMAN_TIME_MULTIPLIER_MAX_EDIT_BASE + kHumanTimeBucketMultiplierCount)
    {
        const int index = id - ID_HUMAN_TIME_MULTIPLIER_MAX_EDIT_BASE;
        if (event != UiEvent::Clicked)
        {
            double parsed = 0.0;
            humanTimeBucketMultiplierMaxes_[static_cast<size_t>(index)] = TryReadDoubleEditNoWrite(
                humanTimeMultiplierMaxEdits_[static_cast<size_t>(index)],
                parsed,
                0.0,
                10.0) ? parsed : 0.0;
            engineStatusText_ = L"Human Time multiplier max updated.";
            UpdateGameStatus();
            RequestRepaint();
        }
        return true;
    }

    if (id >= ID_HUMAN_TIME_THRESHOLD_EDIT_BASE && id < ID_HUMAN_TIME_THRESHOLD_EDIT_BASE + kHumanTimeThresholdEditCount)
    {
        const int index = id - ID_HUMAN_TIME_THRESHOLD_EDIT_BASE;
        if (event != UiEvent::Clicked)
        {
            if (index == kHtThresholdOpeningHalfMoves)
            {
                humanTimeOpeningHalfMoveLimit_ = ReadIntEditNoWrite(
                    humanTimeThresholdEdits_[kHtThresholdOpeningHalfMoves],
                    humanTimeOpeningHalfMoveLimit_,
                    0,
                    80);
            }
            else if (index == kHtThresholdPieceCount)
            {
                humanTimePieceCountSkipThreshold_ = ReadIntEditNoWrite(
                    humanTimeThresholdEdits_[kHtThresholdPieceCount],
                    humanTimePieceCountSkipThreshold_,
                    0,
                    32);
            }
            else if (index == kHtThresholdOwnClockSeconds)
            {
                humanTimeOwnClockSkipSeconds_ = ReadIntEditNoWrite(
                    humanTimeThresholdEdits_[kHtThresholdOwnClockSeconds],
                    humanTimeOwnClockSkipSeconds_,
                    0,
                    3600);
            }
            else if (index == kHtThresholdOpponentClockSeconds)
            {
                humanTimeOpponentClockSkipSeconds_ = ReadIntEditNoWrite(
                    humanTimeThresholdEdits_[kHtThresholdOpponentClockSeconds],
                    humanTimeOpponentClockSkipSeconds_,
                    0,
                    3600);
            }
            engineStatusText_ = L"Human Time threshold updated.";
            UpdateGameStatus();
            RequestRepaint();
        }
        return true;
    }

    if (id >= ID_HUMAN_TIME_SKIP_CHECK_BASE && id < ID_HUMAN_TIME_SKIP_CHECK_BASE + kHumanTimeSkipCheckCount)
    {
        const int index = id - ID_HUMAN_TIME_SKIP_CHECK_BASE;
        if (event == UiEvent::Clicked)
        {
            QWidget* check = humanTimeSkipChecksControls_[static_cast<size_t>(index)];
            humanTimeSkipChecks_[static_cast<size_t>(index)] = check && UiIsChecked(check);
            engineStatusText_ = L"Human Time skip rule updated.";
            UpdateGameStatus();
            RequestRepaint();
        }
        return true;
    }

    if (id >= ID_INSTANT_REPLY_CONDITION_CHECK_BASE && id < ID_INSTANT_REPLY_CONDITION_CHECK_BASE + kInstantReplyConditionCount)
    {
        const int index = id - ID_INSTANT_REPLY_CONDITION_CHECK_BASE;
        if (event == UiEvent::Clicked)
        {
            QWidget* check = instantReplyConditionChecks_[static_cast<size_t>(index)];
            instantReplyConditions_[static_cast<size_t>(index)] = check && UiIsChecked(check);
            engineStatusText_ = L"Instant Reply condition updated.";
            ScheduleMaybeStartEngineMove();
            UpdateGameStatus();
            RequestRepaint();
        }
        return true;
    }

    if (id >= ID_GIF_EXPORT_SETTING_EDIT_BASE && id < ID_GIF_EXPORT_SETTING_EDIT_BASE + kGifExportSettingEditCount)
    {
        if (event != UiEvent::Clicked)
            CommitGifExportPopupState(true);
        return true;
    }

    if (id == ID_GIF_EXPORT_SHOW_LINES_CHECK ||
        id == ID_GIF_EXPORT_EMBED_PGN_CHECK ||
        id == ID_GIF_EXPORT_SHOW_ELO_ACCURACY_CHECK ||
        id == ID_GIF_EXPORT_SHOW_BRILLIANT_PATHWAY_CHECK ||
        id == ID_GIF_EXPORT_PIECE_ANIMATIONS_CHECK ||
        id == ID_GIF_EXPORT_SMOOTH_EVAL_CHECK)
    {
        if (event == UiEvent::Clicked)
            CommitGifExportPopupState(true);
        return true;
    }

    if (id >= ID_MP4_EXPORT_SETTING_EDIT_BASE && id < ID_MP4_EXPORT_SETTING_EDIT_BASE + kMp4ExportSettingEditCount)
    {
        if (event != UiEvent::Clicked)
            CommitMp4ExportPopupState(true);
        return true;
    }

    if (id == ID_MP4_EXPORT_SHOW_LINES_CHECK ||
        id == ID_MP4_EXPORT_EMBED_PGN_CHECK ||
        id == ID_MP4_EXPORT_SHOW_ELO_ACCURACY_CHECK ||
        id == ID_MP4_EXPORT_SHOW_EVAL_BAR_CHECK ||
        id == ID_MP4_EXPORT_SHOW_EVAL_GRAPH_CHECK ||
        id == ID_MP4_EXPORT_SHOW_MOVE_LIST_CHECK ||
        id == ID_MP4_EXPORT_SHOW_QUALITY_SUMMARY_CHECK ||
        id == ID_MP4_EXPORT_SHOW_ARROWS_CHECK ||
        id == ID_MP4_EXPORT_SHOW_BRILLIANT_PATHWAY_CHECK ||
        id == ID_MP4_EXPORT_INCLUDE_AUDIO_CHECK ||
        id == ID_MP4_EXPORT_YOUTUBE_SHORTS_CHECK ||
        id == ID_MP4_EXPORT_PIECE_ANIMATIONS_CHECK ||
        id == ID_MP4_EXPORT_SMOOTH_EVAL_CHECK ||
        id == ID_MP4_EXPORT_SHOW_WINNER_CHECK ||
        id == ID_MP4_EXPORT_FIND_MOVE_CHECK ||
        id == ID_MP4_EXPORT_INTRO_CHECK)
    {
        if (event == UiEvent::Clicked)
            CommitMp4ExportPopupState(true);
        return true;
    }

    return false;
}
