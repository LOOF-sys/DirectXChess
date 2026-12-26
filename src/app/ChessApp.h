#pragma once

// The DirectXChess application class: game state, engines, analysis, export and
// the controller logic behind the Qt user interface. Member functions are
// implemented across the feature folders; each block of declarations below
// names its source file. The Qt widgets in gui/ are friends that read state
// directly and call back through the public entry points.

#include "Common.h"
#include "app/AppIds.h"
#include "util/DebugLog.h"
#include "util/Util.h"
#include "audio/CachedDirectSound.h"
#include "engine/EngineTypes.h"
#include "engine/UciDiscovery.h"
#include "engine/StockfishEngine.h"
#include "chess/ChessTypes.h"
#include "app/AppTypes.h"
#include "analysis/AccuracyModel.h"
#include "analysis/AnalysisRunner.h"
#include "analysis/PositionAnalysis.h"
#include "app/AppView.h"
#include "app/ViewTypes.h"
#include "export/ExportFrame.h"
#include "gui/UiControls.h"
#include "puzzles/PuzzleSession.h"

class QTabWidget;

class FramePainter;

class ChessApp
{

public:
    // Where the setup controls and navigation actions live in the window.
    struct ControlHosts
    {
        QWidget* modePicker = nullptr;
        QTabWidget* setupTabs = nullptr;
        QObject* firstMove = nullptr;
        QObject* previousMove = nullptr;
        QObject* nextMove = nullptr;
        QObject* lastMove = nullptr;
    };

    ChessApp() = default;
    ~ChessApp();
    ChessApp(const ChessApp&) = delete;
    ChessApp& operator=(const ChessApp&) = delete;

    // --- implemented in app/ChessApp.cpp ---
    HRESULT Initialize(AppView* view, const ControlHosts& hosts);
    void StartRuntime();
    void ForceTerminateEverythingNow();
    void BeginApplicationShutdown(bool forceSelfExit);

    // --- implemented in app/MessageHandling.cpp ---
    void RequestRepaint();
    HWND MainWindowHandle() const;
    void OnControlCommand(int id, UiEvent event);
    void OnBoardLeftDown(int x, int y);
    void OnBoardLeftUp(int x, int y);
    void OnBoardDoubleClick(int x, int y);
    void OnBoardRightDown(int x, int y);
    bool OnBoardMouseMove(int x, int y);
    void OnBoardMouseLeave();
    void OnBoardEscape();
    void NewGameFromUi();

    // --- implemented in ui/Controls.cpp ---
    void SetCheckFromUi(QWidget* check, int id, bool checked);

    // --- implemented in app/Modes.cpp ---
    void SelectModeFromUi(AppMode mode);
    void TogglePause();
    void FlipBoardFromUi();

    // --- implemented in puzzles/PuzzleMode.cpp ---
    void SetPuzzleSettings(int rating, const puzzles::PuzzleGenerator::Kinds& kinds);
    void NextPuzzle();
    void StopPuzzleSearch();
    void RetryPuzzle();
    void AnalyzePuzzle();
    void GivePuzzleHint();
    void ShowPuzzleSolution();
    PuzzlePanelView CurrentPuzzlePanelView() const;
    // The piece to move (hint 1) and, from hint 2 on, where it goes.
    bool GetPuzzleHint(Square& from, Square& to) const;

    // --- implemented in ui/OptionsPopups.cpp ---
    void ShowHumanTimeOptionsPopup();
    void ShowInstantReplyOptionsPopup();
    void ShowGifExportOptionsPopup();
    void ShowMp4ExportOptionsPopup();

    // --- implemented in app/Resources.cpp ---
    void ToggleSoundsEnabled();

    // --- implemented in game/History.cpp ---
    void NavigateMoveHistory(int direction);
    void JumpMoveHistoryToStart();
    void JumpMoveHistoryToEnd();

private:
    friend class MainWindow;
    friend class BoardView;
    friend class AnalysisPanel;
    friend class EngineLinesWidget;
    friend class MoveVerdictWidget;
    friend class VariationLineWidget;
    friend class WhyBoxWidget;
    friend class MoveListWidget;
    friend class ReviewWidget;
    friend class EvalGraphWidget;

    using Board = std::array<std::array<Piece, 8>, 8>;

    struct GifDecodedFrame
    {
        UINT width = 0;
        UINT height = 0;
        UINT delayMs = 0;
        std::vector<BYTE> pixels;
    };

    struct GifBoardRect
    {
        int left = 0;
        int top = 0;
        int squareSize = 0;

        bool valid() const
        {
            return squareSize > 0;
        }
    };

    using GifObservedBoard = std::array<std::array<PieceColor, 8>, 8>;
    using FogVisibilityMask = std::array<std::array<bool, 8>, 8>;

    struct CheckersMove
    {
        std::vector<Square> path;
        std::vector<Square> captured;
        bool capture = false;
        bool promotes = false;

        bool valid() const
        {
            return path.size() >= 2 && path.front().valid() && path.back().valid();
        }

        Square from() const { return path.empty() ? Square{} : path.front(); }
        Square to() const { return path.empty() ? Square{} : path.back(); }
    };

    enum class BrilliantPathwayOutcome
    {
        None,
        Checkmate,
        MaterialWin,
        PositionalAdvantage
    };

    struct BrilliantPathwayCandidate
    {
        std::vector<std::string> moves;
        bool directTopEnginePv = false;
        int sourceOrder = 0;
    };

    struct BrilliantPathwayPlan
    {
        std::vector<std::string> moves;
        BrilliantPathwayOutcome outcome = BrilliantPathwayOutcome::None;
        int materialGainUnits = 0;
        bool directTopEnginePv = false;
        int sourceOrder = 0;
        long long rankScore = std::numeric_limits<long long>::min();
    };

    struct BestLineStats
    {
        int brilliantMoves = 0;
        int shown = 0;
    };

    struct ExportMomentStats
    {
        bool intro = false;
        bool findMove = false;
        bool result = false;
        bool findMoveOutsideRange = false;
        bool resultUnavailable = false;
    };

    // Called before every frame with its number; false cancels the export.
    using ExportProgress = std::function<bool(int)>;

    struct Mp4PcmClip
    {
        UINT sampleRate = 48000;
        std::vector<int16_t> stereoSamples;

        size_t FrameCount() const { return stereoSamples.size() / 2u; }
        bool valid() const { return sampleRate > 0 && FrameCount() > 0; }
    };

    struct Mp4AudioEvent
    {
        LONGLONG startSample = 0;
        const Mp4PcmClip* clip = nullptr;
    };

    struct Mp4WriteResult
    {
        bool ok = false;
        bool soundMissing = false;
        HRESULT failureHr = S_OK;
    };

    enum class OptionsPopupKind
    {
        None,
        HumanTime,
        InstantReply,
        GifExport,
        Mp4Export
    };

    enum GifExportSettingEditIndex
    {
        kGifSettingWidth = 0,
        kGifSettingHeight,
        kGifSettingMoveDelayMs,
        kGifSettingStartDelayMs,
        kGifSettingFinalDelayMs,
        kGifSettingBrilliantPauseMultiplier,
        kGifSettingBlunderPauseMultiplier
    };

    enum Mp4ExportSettingEditIndex
    {
        kMp4SettingWidth = 0,
        kMp4SettingHeight,
        kMp4SettingFps,
        kMp4SettingBitrateMbps,
        kMp4SettingMoveDelayMs,
        kMp4SettingStartDelayMs,
        kMp4SettingFinalDelayMs,
        kMp4SettingPlaybackSpeed,
        kMp4SettingBoardScalePercent,
        kMp4SettingBrilliantPauseMultiplier,
        kMp4SettingBlunderPauseMultiplier,
        kMp4SettingGreyboardMoveDelayMs,
        kMp4SettingFindMoveNumber,
        kMp4SettingFindMoveSeconds,
        kMp4SettingStartPly,
        kMp4SettingEndPly
    };

    enum HumanTimeSkipCheckIndex
    {
        kHtSkipLowPieceCount = 0,
        kHtSkipInCheck,
        kHtSkipOpeningPgn,
        kHtSkipCapture,
        kHtSkipSafety,
        kHtSkipOwnClock,
        kHtSkipOpponentClock
    };

    enum HumanTimeThresholdEditIndex
    {
        kHtThresholdOpeningHalfMoves = 0,
        kHtThresholdPieceCount,
        kHtThresholdOwnClockSeconds,
        kHtThresholdOpponentClockSeconds
    };

    enum InstantReplyConditionIndex
    {
        kInstantReplyConditionRecapture = 0,
        kInstantReplyConditionMate,
        kInstantReplyConditionPromotion,
        kInstantReplyConditionBlockInCheck,
        kInstantReplyConditionBlockGivesCheck
    };

    // Accuracy, estimated rating and classification counts of the game.
    struct ReviewSummary
    {
        struct Side
        {
            int moves = 0;             // classified moves
            double accuracy = 0.0;     // percent
            int elo = 0;               // 0 = too few moves to tell
            double averageLossCp = 0.0;
            std::array<int, kMoveQualityCount> counts{};
        };
        Side white;
        Side black;
    };

    // --- implemented in app/MessageHandling.cpp ---
    void HandleControlCommand(int id, UiEvent event);

    // --- implemented in ui/Controls.cpp ---
    void CreateControls(const ControlHosts& hosts);
    QWidget* WireControl(QWidget* control, int id);
    void BuildModePicker(QWidget* host);
    QWidget* BuildGamePage();
    QWidget* BuildEnginePage();
    QWidget* BuildAnalysisPage();
    QWidget* BuildEngineOptionsPage();
    void UpdateContextualControls();

    // --- implemented in ui/OptionsPopups.cpp ---
    QWidget* MakePopupEdit(const std::wstring& text, int id);
    QWidget* MakePopupSpin(int value, int minimum, int maximum, int id, const QString& suffix = QString());
    QWidget* MakePopupCheck(const wchar_t* text, int id, bool checked);
    void RunOptionsDialog(OptionsPopupKind kind, const QString& title, const std::function<void(QVBoxLayout&)>& build);
    void OnOptionsPopupDestroyed();
    bool HandleOptionsPopupCommand(int id, UiEvent event);

    // --- implemented in app/ViewModel.cpp ---
    static std::wstring ToDisplayEvalText(const std::wstring& raw, bool* whiteBetter);
    static constexpr int kMaxShownLines = 8;
    static double EvalShare(bool hasMate, int whiteMate, int whiteCp);
    static EvalBarView EvalBarFor(bool hasMate, int whiteMate, int whiteCp, int depth);
    EvalBarView CurrentEvalBarView() const;
    std::vector<EvalGraphPoint> CurrentEvalGraph() const;
    AnalysisLinesView AnalysisLinesFor(const std::string& fen) const;
    AnalysisLinesView CurrentAnalysisLinesView() const;
    WhyBoxView WhyBoxFor(const MoveRecord& record) const;
    WhyBoxView CurrentWhyBoxView() const;
    static std::wstring FormatClockMs(int ms);
    PlayerHeaderView PlayerHeaderFor(PieceColor side, const Board& board) const;
    PlayerHeaderView CurrentPlayerHeaderView(PieceColor side) const;

    // --- implemented in analysis/PvNotation.cpp ---
    std::vector<std::string> PvToSan(const std::string& fen, const std::vector<std::string>& uciMoves) const;

    // --- implemented in app/MessageHandling.cpp ---
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT message, WPARAM wParam, LPARAM lParam);

    // --- implemented in app/Resources.cpp ---
    HRESULT CreateDeviceIndependentResources();
    static std::wstring AssetPath(const std::wstring& relative);
    bool InitializeDirectSound();
    void LoadSoundAssets();
    void PlayMoveSound(bool capture);
    void PlayInvalidSound();

    // --- implemented in ui/Controls.cpp ---
    int EngineSlotForSide(PieceColor color) const;
    PieceColor EngineSideForSlot(int slot) const;
    std::wstring EngineSideAssignmentText() const;
    void UpdateEngineSideLabels();

    // --- implemented in engine/EngineLifecycle.cpp ---
    void ScheduleMaybeStartEngineMove();
    bool AppModeUsesPlayingEngine(AppMode mode) const;
    bool EngineLifecycleWorkersIdle() const;
    void HandleEngineThreadsChanged(DWORD settleDelayMs);
    void RequestPlayEngineRestartDeferred(
        const std::wstring& reason,
        DWORD settleDelayMs = 150,
        bool restartWhenIdle = true);
    void RequestFullEngineRestartDeferred(
        const std::wstring& reason,
        bool cancelStartupDiscovery = true,
        DWORD settleDelayMs = 0,
        bool resumePlay = true);
    void TryApplyPendingFullEngineRestart();
    void TryApplyPendingPlayEngineRestart();
    void OnPlayEngineWorkerIdle();
    void SwapEngineSides();

    // --- implemented in remote/RemotePlay.cpp ---
    static std::string JsonStringValue(const std::string& body, const std::string& key, const std::string& fallback = std::string());
    static bool JsonBoolValue(const std::string& body, const std::string& key, bool fallback = false);
    static unsigned long long JsonUnsignedLongLongValue(const std::string& body, const std::string& key, unsigned long long fallback = 0);
    static std::string JsonEscape(const std::string& value);
    static std::string HttpJson(const std::string& json, int code = 200, const char* status = "OK");
    bool RemoteShouldEvaluate() const;
    bool IsRemotePlayAsEngineEnabled() const;
    static const char* PieceColorJson(PieceColor color);
    bool ShouldReuseRemoteEngineMoveSearchForEval() const;
    bool IsRemoteExtensionReady() const;
    bool HasRemoteMoveInFlight() const;
    bool IsRemoteMoveInFlightStale(DWORD staleMs = 30000) const;
    void ClearRemoteMoveInFlight();
    bool BeginRemoteLocalMove(const std::string& uci, const std::string& beforeFen);
    void ClearStaleRemoteMoveIfPlayersTurn();
    void MarkRemoteLocalMoveAppliedLocally(const std::string& afterFen);
    std::string RemoteMoveForPoll();
    unsigned long long RemoteMoveIdForPoll() const;
    std::string RemotePollDiagnosticJson();
    bool CompleteRemoteMoveAck(const std::string& uci, unsigned long long moveId);
    bool RemoteMoveAckMatches(const std::string& uci, unsigned long long moveId) const;
    bool TryApplyRemoteMoveFailedAsApplied(const std::string& uci, unsigned long long moveId, const std::string& browserFen, const std::string& body);
    void FailRemoteMoveAck(const std::string& uci, unsigned long long moveId, const std::string& reason, const std::string& browserFen);
    void ResetRemotePlayTransportState(const std::string& reason, bool clearTerminalState = false);
    std::string HandleRemoteHttpRequest(const std::string& method, const std::string& path, const std::string& body);
    void HandleRemoteClient(SOCKET client);
    void StartRemoteServer();
    void StopRemoteServer();

    // --- implemented in export/ExportCommon.cpp ---
    int ReadExportThreadCount();
    bool RunExport(const QString& title, int steps, const std::function<bool(const ExportProgress&)>& write);
    static std::wstring ExportFileSummary(const std::wstring& path);

    // --- implemented in game/OpeningBook.cpp ---
    static std::string NormalizeOpeningSan(std::string san);
    void LoadOpeningBook();
    bool OpeningEntryMatchesThroughPly(const OpeningEntry& entry, int plyCount) const;
    bool IsMoveByBookIndex(int historyIndex) const;
    std::wstring OpeningTextThroughPly(int limit) const;
    std::wstring CurrentOpeningText() const;

    // --- implemented in ui/Controls.cpp ---
    void UpdateControlEnabledState();
    int ReadIntEdit(QWidget* edit, int fallback, int minValue, int maxValue);
    int ReadIntEditNoWrite(QWidget* edit, int fallback, int minValue, int maxValue) const;
    double ReadDoubleEditNoWrite(QWidget* edit, double fallback, double minValue, double maxValue) const;
    static std::wstring FormatPopupDouble(double value);
    bool TryReadDoubleEditNoWrite(QWidget* edit, double& value, double minValue, double maxValue) const;
    static std::wstring FormatMultiplierText(double value);
    static std::wstring FormatOptionalMultiplierText(double value);

    // --- implemented in settings/Settings.cpp ---
    std::wstring HumanTimeInstantSettingsFilePath() const;
    void FlushHumanTimeInstantPopupControls();
    void SaveHumanTimeInstantSettingsFile();
    void LoadHumanTimeInstantSettingsFile();


    // --- implemented in ui/CustomOptions.cpp ---
    bool IsCustomOptionEditId(int id, int* outSlot = nullptr, int* outIndex = nullptr) const;
    bool IsCustomOptionCheckId(int id, int* outSlot = nullptr, int* outIndex = nullptr) const;
    bool IsCustomOptionButtonId(int id, int* outSlot = nullptr, int* outIndex = nullptr) const;
    static bool CustomOptionIsType(const CustomUciOption& option, const char* type);
    static bool CustomOptionIsForceJump(const CustomUciOption& option);
    static bool CustomOptionIsMajority(const CustomUciOption& option);
    static bool ParseUciCheckValue(const std::string& text, bool fallback);
    std::string CustomOptionOverrideKey(int slot, const CustomUciOption& option) const;
    std::string CustomOptionValueForRefresh(int slot, const CustomUciOption& option) const;
    void StoreCustomOptionOverride(int slot, const CustomUciOption& option, const std::string& value);
    const EngineCandidate* SelectedEngineCandidateForSlot(int slot) const;
    static std::wstring CompactCustomOptionLabel(const CustomUciOption& option);

    // --- implemented in ui/OptionsPopups.cpp ---
    void CommitGifExportPopupState(bool updateStatus);
    void CommitMp4ExportPopupState(bool updateStatus);
    void CloseOptionsPopup();

    // --- implemented in ui/CustomOptions.cpp ---
    std::vector<std::pair<std::string, std::string>> UciConfigOptionsForSlot(int slot) const;
    void RefreshCustomOptionControls();
    void SyncForceJumpCustomOptionControls();
    void SyncMajorityCustomOptionControls();
    void ApplyCustomOptionValueChange(int slot, int index);
    void ApplyCustomOptionEditChange(int slot, int index);
    void ApplyCustomOptionCheckChange(int slot, int index);
    void ApplyCustomOptionButton(int slot, int index);

    // --- implemented in engine/EngineLifecycle.cpp ---
    void ApplyUciConfigToEngineSlot(int slot);
    void ApplyUciConfigToAnalysisEngine();


    // --- implemented in engine/EngineLifecycle.cpp ---
    void RestartEnginesAfterEngineProblemKeepingBoard(const std::wstring& message);

    // --- implemented in engine/EngineSettings.cpp ---
    EngineSettings ReadPrimaryEngineSettings();
    EngineSettings ReadSecondaryEngineSettings();
    bool UseSecondaryForAnalysisSelection() const;
    bool AnalysisEngineReady() const;
    EngineSettings ReadAnalysisEngineSettings();
    std::wstring SelectedAnalysisEnginePath() const;
    std::wstring SelectedAnalysisEngineDisplayName() const;

    // --- implemented in engine/EngineLifecycle.cpp ---
    bool StartAnalysisEngine();
    void RequestAnalysisEngineRestartDeferred(const std::wstring& reason);
    void TryApplyPendingAnalysisEngineRestart();

    // --- implemented in engine/EngineSettings.cpp ---
    int ComboSelectedIndex(QWidget* combo) const;
    int EngineIndexForPath(const std::wstring& path) const;
    int FirstReadyEngineIndex() const;
    int ReadyEngineCount() const;
    bool HaveReadyEngines() const;
    const EngineCandidate* SelectedEngineCandidateIncludingLoading(QWidget* combo) const;
    std::wstring SelectedEnginePathIncludingLoading(QWidget* combo) const;
    bool SelectedEngineIsStartupLoading(QWidget* combo) const;
    std::wstring SelectedEnginePath(QWidget* combo) const;
    std::wstring SelectedEngineDisplayName(int slot) const;
    static bool ContainsCaseInsensitive(const std::wstring& haystack, const std::wstring& needle);
    static bool CandidateIs4Checkers(const EngineCandidate* candidate);
    static bool CandidateSupportsForceJump(const EngineCandidate* candidate);
    bool SelectedEngineSupportsForceJump(QWidget* combo) const;
    static bool CandidateSupportsMajority(const EngineCandidate* candidate);
    bool SelectedEngineSupportsMajority(QWidget* combo) const;
    bool EngineSlotSupportsBoardVariant(int slot, BoardVariant variant) const;
    bool AnalysisSelectionSupportsBoardVariant(BoardVariant variant) const;
    const EngineCandidate* SelectedEngineCandidate(QWidget* combo) const;
    bool SelectedEngineSupportsElo(QWidget* combo) const;
    int SelectedEngineMaxElo(QWidget* combo) const;
    std::string SelectedEngineEloOptionName(QWidget* combo) const;
    void SetEloEditToSelectedEngineMax(QWidget* edit, QWidget* combo);
    int ReadEloEditForEngine(QWidget* edit, QWidget* combo) const;
    bool EnforceMaxStrengthForEnginesWithoutElo(bool updateStatus);
    int ReadDepthEditForEngine(QWidget* edit) const;
    int ReadEngineTimeoutMs() const;
    int ReadEngineThreads() const;
    int ReadMoveDelayMs() const;
    bool IsHumanMoveEnabled() const;
    bool IsHumanTimeEnabled() const;
    bool IsInstantReplyEnabled() const;
    void FillHumanTimingAndInstantSettings(EngineSettings& settings) const;
    bool IsRandomizeLinesEnabled() const;
    int ReadHumanElo() const;
    int ReadHumanDepthOffset() const;

    // --- implemented in game/GameClock.cpp ---
    int ClockInputSecondsNoWrite() const;
    int ClockInputMsNoWrite() const;
    int TimePercentNoWrite() const;
    int ReadTimePercent();
    static int DynamicIncrementFromRemainingMs(int remainingMs, int timePercent);
    bool IsClockEnabled() const;
    bool IsGameClockExpired() const;
    void ResetGameClockFromInput(bool clearStatus);
    void StartGameClockIfNeeded();
    void StampLatestMoveClockSnapshot();
    std::wstring CurrentGameResultDisplayText() const;
    static std::wstring TurnStatusForColor(PieceColor turn);
    void ApplyRemoteClockSyncFromJson(const std::string& body, bool resetAndStartIfMissing);
    void UpdateGameClockFromTick();
    void FillClockSettings(EngineSettings& settings);

    // --- implemented in engine/EngineSettings.cpp ---
    bool IsRepetitionDrawEnabled() const;
    bool IsFiftyMoveDrawEnabled() const;
    bool IsMaterialDrawEnabled() const;
    void ApplyEngineEloRangesToEdits();

    // --- implemented in engine/EngineStartup.cpp ---
    void PopulateEngineCombosSelectingPaths(const std::wstring& primaryPath, const std::wstring& secondaryPath);
    void PopulateEngineCombosLoadingPlaceholdersForPaths(const std::vector<std::wstring>& paths);
    void PopulateEngineCombosNoEnginePlaceholder();
    void ReplaceEngineComboString(QWidget* combo, int index, const std::wstring& text);
    void RemoveUnreadyStartupEngineRows();
    void StartStartupEngineSlotAsync(int slot, const std::wstring& path, unsigned int token);
    void StartStartupDefaultEnginesAsync(const std::wstring& path);
    void OnStartupEngineCandidateReady(const EngineCandidate& candidate);
    std::wstring ReadyEnginesText() const;
    void OnStartupEngineDiscoveryDone();
    void OnStartupEngineSlotReady(const StartupEngineSlotResult& result);
    void StartAsyncEngineStartup();
    void InitializeStockfish();
    bool StartEngineSlot(int slot);
    void OnEngineSelectionCommitted(int comboId);
    void HardCancelAndTerminateEnginesForSwitch(bool cancelStartupDiscovery = true);
    void RestartSelectedEnginesNow(bool cancelStartupDiscovery, bool resumePlay);
    void RestartSelectedEngines(bool cancelStartupDiscovery = true);

    // --- implemented in app/ViewModel.cpp ---
    static int StandardPieceCount(PieceType type);
    static int MaterialDisplayValue(PieceType type);
    static int PieceCountOnBoard(const Board& board, PieceColor color, PieceType type);
    static int CapturedPieceCountOnBoard(const Board& board, PieceColor color, PieceType type);
    static int BoardMaterialScoreForColor(const Board& board, PieceColor color);
    static int BoardMaterialAdvantageForSide(const Board& board, PieceColor side, BoardVariant variant = BoardVariant::Standard);
    static std::string StoredBlunderLinePv(const MoveRecord& record);
    static std::wstring TrimBlunderWhyTextForUi(std::wstring text);
    static std::wstring StoredBlunderWhyText(const MoveRecord& record);
    static std::wstring MoveQualityWhyText(const MoveRecord& record);
    static std::wstring MoveLabel(const MoveRecord& record);
    std::wstring MoveRecordPgnLabel(int historyIndex) const;
    static std::vector<MoveQualityKind> MoveQualityNavigationKinds();
    int DashboardActivePly() const;
    std::wstring GraphCaption() const;
    MoveVerdictView VerdictFor(const MoveRecord& record) const;
    MoveVerdictView CurrentMoveVerdict() const;
    // The engine's best move for the shown position, unless it was played.
    bool GetHintArrow(Square& from, Square& to) const;
    bool HintsAvailable() const;
    static std::wstring ShortScoreText(bool hasMate, int whiteMate, int whiteCp, bool* whiteBetter);
    bool GetDisplayedLastMoveSquares(Square& from, Square& to) const;
    D2D1_RECT_F InterpolatedLivePieceRect() const;
    int BoardToDisplayRow(int row) const;
    int BoardToDisplayCol(int col) const;
    int DisplayToBoardRow(int row) const;
    int DisplayToBoardCol(int col) const;
    D2D1_RECT_F SquareRect(int row, int col) const;
    Square PointToSquare(float x, float y) const;
    static bool PointInD2DRect(float x, float y, const D2D1_RECT_F& rect);

    // --- implemented in puzzles/PuzzleMode.cpp ---
    void EnterPuzzleMode();
    void LeavePuzzleMode();
    void RefreshPuzzleEngines();
    void PollPuzzleGenerator();
    void BeginPuzzle(puzzles::Puzzle puzzle);
    void SetUpPuzzleBoard();
    void PlaySetupMove();
    bool PuzzleAcceptsMoves() const;
    void PlayPuzzleMove(const Move& move, MoveQualityKind mark);
    void OnPuzzleMove(const Move& move);
    void TakeBackPuzzleMove();
    void FinishPuzzle();
    void UpdatePuzzleTimeline();
    std::wstring PuzzleStatusText() const;

    // --- implemented in input/PromotionPremove.cpp ---
    static PieceType PromotionPieceForPickerIndex(int index);
    bool IsHumanPromotionChoiceMove(const Move& move) const;
    D2D1_RECT_F PromotionPickerRectForIndex(int index) const;
    void BeginPromotionChoice(const Move& move);
    void ClearPendingPromotionChoice();
    void ApplyHumanChosenMove(const Move& chosen);
    void PrepareBoardConfiguratorMoveOverride();
    void ApplyHumanChosenCheckersMove(const CheckersMove& chosen);
    bool HandlePromotionPickerClick(float x, float y);
    bool IsPremoveInputWindow() const;
    bool IsPremoveSourcePiece(Square square) const;
    bool FindLegalPremoveMove(Square from, Square to, Move& outMove) const;
    void ClearPendingPremove();
    void SetPendingPremove(const Move& move);
    void BeginPremoveSelection(Square from);
    bool HandlePremoveClick(Square clicked);
    bool QueuePremoveFromDrag(Square destination);
    bool TryApplyPendingPremove();

    // --- implemented in input/MouseInput.cpp ---
    void ClearPlayableDrag();
    bool CanStartPlayableDragFrom(Square square) const;
    void OnPlayableLeftDown(int x, int y);
    void OnPlayableMouseMove(int x, int y);
    bool DragSourceStillHeld() const;
    bool CanCommitPlayableDrag(std::wstring& reason);
    bool ApplyPlayableDragMove(Square destination);
    void OnPlayableLeftUp(int x, int y);
    void OnAnalysisBoardClick(Square clicked);
    bool OnShownPosition(const std::function<void()>& ask);
    std::vector<Move> LegalMovesOnShownBoard(Square from);
    bool MovesBranchOff() const;
    void PlayBranchMove(const Move& move);
    void OnLeftClick(int x, int y);

    // --- implemented in input/BoardEditor.cpp ---
    static Piece EditorPieceFromMenuId(int id);
    void MarkBoardEdited(const std::wstring& message);
    void ClearBoardEditCopyMode(bool redraw = true);
    void OnBoardEditDoubleClick(int x, int y);
    void OnBoardEditLeftDown(int x, int y);
    void OnBoardEditMouseMove(int x, int y);
    void OnBoardEditLeftUp(int x, int y);

    // --- implemented in input/MouseInput.cpp ---
    void OnRightClick(int x, int y);
    void TrySelect(Square square);
    void ClearSelection();
    const Move* FindSelectedMove(Square destination) const;

    // --- implemented in variants/Checkers.cpp ---
    static std::wstring TrimWideText(const std::wstring& text);
    static std::wstring LowerWideText(std::wstring text);
    static bool TryParseBoardCoordinate(const std::wstring& token, Square& out);
    static bool IsCheckersPlayableSquare(Square square);
    static int CheckersSquareNumber(Square square);
    static Square CheckersSquareFromNumber(int number);
    static std::string CheckersCoordinate(Square square);
    static std::string CheckersPlacementToken(Square square);
    static bool TryParseCheckersPlacementToken(const std::wstring& rawToken, Square& square);
    static int CheckersMaterialValue(PieceType type);
    static bool IsCheckersPiece(const Piece& piece);
    static int CheckersPieceCountOnBoard(const Board& state, PieceColor color);
    static bool CheckersSquareColorComplexContested(const Board& state, bool standardPdnComplex);
    static bool IsCheckersDisconnectedComplexDraw(const Board& state);
    static PieceColor CheckersMaterialLeader(const Board& state);
    void SetCheckersDrawOutcome(const std::wstring& reason);
    static std::string CheckersMoveToPdn(const CheckersMove& move);
    static bool TryParseCheckersPathToken(const std::wstring& text, std::vector<Square>& path, bool& capture);
    static std::string NormalizeVariantMoveToken(std::string move);
    static bool TryVariantMovePath(const std::string& moveText, BoardVariant variant,
        std::vector<Square>& path, bool* captureOut = nullptr);
    static bool TryVariantMoveEndpoints(const std::string& moveText, BoardVariant variant,
        Square& from, Square& to);
    static bool VariantMoveTextEqual(const std::string& a, const std::string& b, BoardVariant variant);
    void CollectCheckersCapturesRecursive(
        const Board& state,
        Square from,
        Piece moving,
        std::vector<Square> path,
        std::vector<Square> captured,
        std::vector<CheckersMove>& output) const;
    std::vector<CheckersMove> GenerateAllCheckersMoves(PieceColor color, const Board& state) const;
    std::vector<CheckersMove> GenerateCheckersMovesFrom(Square from) const;
    const CheckersMove* FindSelectedCheckersMove(Square destination) const;
    bool BuildCustomCheckersJumpFromEndpoints(Square from, Square to, CheckersMove& out) const;
    bool ApplyCustomCheckersMove(const CheckersMove& move);
    const CheckersMove* FindLegalCheckersMoveByPath(const std::vector<Square>& path) const;
    static void ApplyCheckersMoveToBoard(Board& state, const CheckersMove& move);
    std::string BuildCheckersPdnFen(const Board& state, PieceColor turn) const;
    static bool ParseCheckersPdnFen(const std::string& text, Board& outBoard, PieceColor& outTurn);

    // --- implemented in render/Animation.cpp ---
    void StartLivePieceAnimation(
        const Board& finalBoard,
        Piece piece,
        const std::vector<Square>& path,
        const Board* animationBaseOverride = nullptr);
    void CancelLivePieceAnimation();

    // --- implemented in variants/Fog.cpp ---
    FogVisibilityMask BuildFogVisibilityMask(const Board& state, PieceColor perspective) const;
    Board FogMaskedBoard(const Board& state, PieceColor perspective) const;
    std::string MaskChessFenForFog(const std::string& fen, PieceColor perspective) const;
    bool FogHidesPieces() const;
    std::string PositionForPlayingEngine() const;

    // --- implemented in game/CustomBoard.cpp ---
    bool CustomMutationCommandsAllowed() const;
    void BeginCustomBoardMutation();
    void RecordCustomBoardAction(
        const Board& beforeBoard,
        PieceColor mover,
        Square from,
        Square to,
        const std::string& notation,
        const std::string& beforePosition,
        int materialBefore,
        Piece animatedPiece,
        const std::vector<Square>& animationPath);
    bool ApplyArbitraryMove(Square from, Square to, const std::string& notation);
    bool ApplySpawnOrDelete(Piece piece, Square target, bool remove, const std::string& notation);
    void MakeCheckersMove(const CheckersMove& move, bool recordHistory = true, bool playFeedback = true);
    bool ApplyTypedBoardCommand(const std::wstring& rawCommand);

    // --- implemented in render/Animation.cpp ---
    double EvalBarShare() const;
    void SnapSmoothEvalToCurrentTarget();
    void UpdateLiveAnimations();

    // --- implemented in game/CustomBoard.cpp ---
    void ApplyBoardConfiguratorMoveText();
    bool ApplyBoardConfiguratorCommand(const std::wstring& command);

    // --- implemented in game/GameState.cpp ---
    void SetBoardVariant(BoardVariant variant, bool resetPosition);
    void ResetBoard(bool invalidatePlayingSearch = true);
    bool IsStandardStartingBoardPosition() const;
    void EnsureWhiteToMoveForStandardRemoteStart();
    void MakeMove(const Move& move, bool recordHistory = true);
    void ApplyMoveToBoard(Board& board, const Move& move) const;
    void UpdateCastlingRightsAfterMove(const Move& move, const Piece& moving, const Piece& captured);
    void DisableRookCastlingRight(PieceColor color, Square rookSquare);
    void UpdateGameStatus();

    // --- implemented in game/MoveGen.cpp ---
    std::vector<Move> GenerateLegalMovesFrom(Square from) const;
    bool HasAnyLegalMoves(PieceColor color) const;
    std::vector<Move> GeneratePseudoMovesFrom(Square from) const;
    void AddPawnMoves(std::vector<Move>& moves, Square from, PieceColor color) const;
    void AddPawnMoveWithPromotion(std::vector<Move>& moves, Square from, Square to, int promotionRow) const;
    void AddKnightMoves(std::vector<Move>& moves, Square from, PieceColor color) const;
    void AddSlidingMoves(std::vector<Move>& moves, Square from, PieceColor color, const int directions[][2], int count) const;
    void AddKingMoves(std::vector<Move>& moves, Square from, PieceColor color) const;
    void AddCastlingMoves(std::vector<Move>& moves, Square from, PieceColor color) const;
    bool IsKingInCheck(const Board& board, PieceColor color) const;
    Square FindKing(const Board& board, PieceColor color) const;
    bool IsSquareAttacked(const Board& board, Square square, PieceColor byColor) const;
    bool IsAttackedBySlider(const Board& board, Square square, PieceColor byColor, const int directions[][2], int count, PieceType sliderA, PieceType sliderB) const;
    bool CanMoveTo(int row, int col, PieceColor movingColor) const;
    static char PieceLetter(PieceType type);
    static int PieceValue(PieceType type);
    int MaterialScoreFor(PieceColor color) const;

    // --- implemented in game/Notation.cpp ---
    std::string MoveToUci(const Move& move) const;
    std::string BuildSanPrefix(const Move& move) const;
    static std::string NormalizeSanToken(std::string token);
    bool FindLegalMoveFromSan(const std::string& sanToken, Move& outMove) const;
    static bool SplitExplicitColorPgnToken(const std::string& rawToken, PieceColor& mover, std::string& body);
    static PieceType CustomPgnPieceTypeFromLetter(char ch);
    static bool CustomPgnFindSquares(const std::string& text, std::vector<std::pair<size_t, Square>>& out);
    static std::string StripCustomPgnDecorations(std::string body);
    bool IsExplicitColorCustomPgn(const std::string& pgn, const std::vector<std::string>& tokens) const;
    Square FindCustomPgnSource(
        PieceColor mover,
        PieceType requestedType,
        Square target,
        const std::string& notation,
        const std::vector<std::pair<size_t, Square>>& squares,
        bool hasExplicitSource,
        Square explicitSource) const;
    bool ApplyExplicitColorCustomPgnToken(const std::string& rawToken, std::wstring& errorText);
    static char CustomPgnPieceLetter(PieceType type);
    std::string BuildExplicitColorCustomPgnToken(const MoveRecord& record) const;
    std::string BuildFen() const;

    // --- implemented in game/GameState.cpp ---
    static std::string RepetitionKeyFromFen(const std::string& fen);
    bool RepetitionDrawModeApplies() const;
    int CountPositionRepetitions(const std::string& key) const;
    int CurrentPositionRepetitionCount() const;
    void ClearOptionalDrawState();
    static bool IsInsufficientMaterial(const Board& board);
    static bool HasMatingMaterial(const Board& board, PieceColor color);
    void CreditMoveIncrement(PieceColor mover);
    bool AnyOptionalDrawActive() const;
    void ClearRemoteTerminalStateForNewPosition(const std::string& reason = "");
    bool CheckEnabledDrawRulesAfterMove();

    // --- implemented in game/Notation.cpp ---
    static char PieceFenChar(PieceType type);
    static std::string SquareToUci(Square square);
    static Square UciToSquare(const std::string& move, size_t offset);
    static PieceType PromotionFromUciChar(char ch);
    bool FindLegalMoveFromUci(const std::string& uci, Move& outMove) const;
    std::string BoardPlacementFen(const Board& board) const;
    bool TryTrustedWebsiteCastleMoveFromUci(const std::string& uci, const std::string& browserAfterFen, Move& outMove) const;
    bool TryTrustedWebsiteMoveFromUci(const std::string& uci, const std::string& browserAfterFen, Move& outMove) const;

    // --- implemented in analysis/MoveQuality.cpp ---
    static std::wstring FormatEvalText(const StockfishAnalysisResult& result);
    static std::wstring FormatAnalysisLineText(const StockfishAnalysisLine& line);
    static std::wstring FormatAnalysisLineText(const StockfishSearchLine& line);
    static std::string FirstMoveFromPv(const std::string& pv);
    static int ScoreForComparison(bool hasMate, int whiteMate, int whiteScoreCp);
    static MoveQualityKind ChesskitBasicClassification(double winPercentageDiffForMover);
    static std::wstring FormatSearchEvalText(bool hasScore, bool hasMate, int whiteMate, int whiteScoreCp);
    static double ChesskitWinPercentageFromCp(int cp);
    static double ChesskitApproxWinPercentageLossFromCpLoss(int lossCp);
    static accuracy::Score MoverScore(bool hasMate, int whiteMate, int whiteScoreCp, PieceColor mover);
    static MoveQualityKind MoveQualityKindFromLoss(int lossCp, bool engineTopMove);
    static double ChesskitLineWinPercentage(bool hasMate, int whiteMate, int whiteScoreCp);
    static double ChesskitLineWinPercentage(const StockfishAnalysisLine& line);
    static double ChesskitPositionWinPercentage(const StockfishAnalysisResult& position);
    static bool TryGetChesskitAlternativeLineWinPercentage(const StockfishAnalysisResult& before, const std::string& playedUci, double& outWinPercentage);
    static int ChesskitMoveAccuracyLossCp(const StockfishAnalysisResult& before, const StockfishAnalysisResult& after, PieceColor mover);
    static int ChesskitMoveEvalGainCp(const StockfishAnalysisResult& before, const StockfishAnalysisResult& after, PieceColor mover);

    static constexpr int kPerfectTopEngineMoveEvalGainCp = 125;

    // --- implemented in analysis/MoveQuality.cpp ---
    static bool ChesskitTopEngineMoveIsPerfectByEvalGain(const StockfishAnalysisResult& before, const StockfishAnalysisResult& after, PieceColor mover, bool engineTopMove);

    // --- implemented in analysis/ChesskitBoard.cpp ---
    static int ChesskitPieceUnitValue(PieceType type);
    static PieceType ChesskitPieceTypeFromFenChar(char ch);
    static bool ChesskitParseFenBoard(const std::string& fen, Board& outBoard, PieceColor& outTurn, Square& outEnPassant);
    static int ChesskitMaterialDifference(const Board& board);
    static void ChesskitApplyUciMoveToBoard(Board& board, const std::string& uci, Square& enPassant);
    static bool ChesskitMoveCaptures(Board& board, const std::string& uci, Square enPassant, PieceColor& outCapturingColor, PieceType& outCapturedType);
    static bool IsUciMoveTokenText(const std::string& token);
    static std::vector<std::string> ExtractUciMoveTokens(const std::string& text);
    static std::vector<std::string> SplitUciPvMoves(const std::string& pv);
    static bool ChesskitSquareIsOnBoard(int row, int col);
    static bool ChesskitSlidingPathClear(const Board& board, Square from, Square to);
    static bool ChesskitPieceAttacksSquare(const Board& board, Square from, Square target);
    static int ChesskitCountAttackers(const Board& board, Square target, PieceColor attackerColor, Square ignoredSquare = {});
    static int ChesskitMaterialForMover(const Board& board, PieceColor mover);
    static std::string ChesskitBuildFenFromBoard(const Board& board, PieceColor sideToMove, Square enPassant = {}, int halfmove = 0, int fullmove = 1);
    static std::vector<std::string> ChesskitPossibleCapturesOfTarget(const Board& board, Square target, PieceColor capturer, Square enPassant = {});
    static bool ChesskitTopEngineSacrificeMainLineKeepsMoverBehindMaterial(
        const std::string& afterFen,
        const StockfishAnalysisResult& afterAnalysis,
        PieceColor mover,
        std::wstring* reason = nullptr);
    static bool ChesskitAnalyzedCaptureContinuationHasBrilliantOutcome(
        const std::string& afterCaptureFen,
        const StockfishAnalysisResult& captureAnalysis,
        PieceColor mover,
        int materialBeforeOpponentCapture,
        int minimumPlyForMaterialGoal = 0,
        std::wstring* outcomeNote = nullptr);
    static bool ChesskitInitialMoveCaptureInfo(
        const std::string& beforeFen,
        const std::string& playedUci,
        PieceColor mover,
        bool* outCapturedOpponentPiece = nullptr,
        int* outMovingValue = nullptr,
        int* outCapturedValue = nullptr,
        PieceType* outCapturedType = nullptr);
    static bool ChesskitMoveMatchesAnyByFromTo(const std::string& move, const std::vector<std::string>& moves);
    static int ChesskitCaptureAttackerValue(const Board& board, const std::string& captureUci);
    static bool ChesskitSliderCanAttackAlongDelta(PieceType type, int dr, int dc);
    static bool ChesskitFindFirstPieceInDirection(const Board& board, Square origin, int dr, int dc, Square& outSquare, Piece& outPiece);
    static bool ChesskitCaptureWouldUnpinHigherValuePiece(const Board& board, const std::string& captureUci, PieceColor mover, std::string* why = nullptr);
    std::vector<std::string> ChesskitLegalUciMovesFromBoard(const Board& board, PieceColor turn, Square enPassant) const;
    // True for a standard-chess FEN with one king per side and no legal moves;
    // checkmate is set when the side to move is in check. Thread-safe.
    bool IsFinishedChessFen(const std::string& fen, bool& checkmate) const;
    // False for boards no engine can deal with: a king is missing or could be
    // captured, or a pawn stands on the first or last rank.
    bool IsSearchablePosition(const std::string& fen) const;
    static bool ChesskitAnalyzedDeclinedLowerValueCaptureHasBrilliantOutcome(
        const std::string& afterFen,
        const StockfishAnalysisResult& afterAnalysis,
        PieceColor mover,
        int materialBeforeInitialMove,
        const std::vector<std::string>& legalCaptureUcis,
        int minimumPlyForMaterialGoal = 0,
        std::wstring* outcomeNote = nullptr,
        std::string* outDeclineMove = nullptr,
        std::string* outPv = nullptr);
    static bool ChesskitSacrificeBaitCandidate(
        const std::string& beforeFen,
        const std::string& afterFen,
        const std::string& playedUci,
        PieceColor mover,
        bool* outLowerValueCapture = nullptr,
        bool* outHangingAfterMove = nullptr,
        bool* outHigherValueCapturableByLower = nullptr);
    static bool ChesskitIsSimplePieceRecapture(const std::string& fenTwoMovesAgo, const std::string& previousUci, const std::string& currentUci);
    static bool ChesskitIsLosingOrAlternateCompletelyWinning(double positionWinPercentage, double alternativeWinPercentage, bool isWhiteMove);
    static bool ChesskitHasChangedGameOutcome(double lastWinPercentage, double positionWinPercentage, bool isWhiteMove);
    static bool ChesskitIsOnlyGoodMove(double positionWinPercentage, double alternativeWinPercentage, bool isWhiteMove);
    static bool ChesskitIsPerfectMove(double lastWinPercentage, double positionWinPercentage, bool isWhiteMove, bool hasAlternative, double alternativeWinPercentage, const std::string& fenTwoMovesAgo, const std::string& previousUci, const std::string& currentUci);

    // --- implemented in analysis/MoveQuality.cpp ---
    static MoveQualityResult EvaluateMoveQuality(const StockfishAnalysisResult& before, const StockfishAnalysisResult& after, PieceColor mover, const std::string& playedUci, const std::string& beforeFen, const std::string& fenTwoMovesAgo, const std::string& previousUci);
    static MoveQualityResult EvaluateVariantMoveQualitySimple(
        const StockfishAnalysisResult& before,
        const StockfishAnalysisResult& playedResult,
        PieceColor mover,
        const std::string& playedMove,
        BoardVariant variant);
    static bool IsPotentialBrilliantCandidateFromBoardOnly(const std::string& beforeFen, const std::string& afterFen, const std::string& playedUci, PieceColor mover);
    static std::wstring MoveQualityKindText(MoveQualityKind kind);
    static std::wstring FormatMoveQualityText(const MoveQualityResult& result);
    static std::string FenBoardAndSideKey(const std::string& fen);
    static std::string FenBoardKey(const std::string& fen);

    struct HumanEloSpec
    {
        int elo = 2400;
        int multiPv = 12;
        int baseDepth = 14;
        int allowedLossCp = 120;
        double temperatureCp = 32.0;
        int strictRank = 8;
        int softLossCp = 90;
        double softLossMultiplier = 0.45;
        int hardLossCp = 180;
        double hardLossMultiplier = 0.12;
    };

    // --- implemented in engine/HumanMove.cpp ---
    static HumanEloSpec HumanSpecForElo(int elo);
    static int HumanMultiPvForElo(int elo);
    static int HumanBaseDepthForElo(int elo);
    static int HumanDepthForElo(int elo, int offset);
    static int FullmoveNumberFromFen(const std::string& fen);
    bool HumanApplyUciMoveToBoard(Board& board, PieceColor mover, const std::string& uci) const;
    static int HumanLineScoreForMover(const StockfishSearchLine& line, PieceColor mover);
    static DWORD HumanRandomSeed();
    static double HumanMajorLineChanceForCount(int lineCount);
    static void HumanShiftLineWeightsWhenLosing(std::vector<double>& weights, int bestMoverScoreCp);

    enum class HumanDelayBucket
    {
        Obvious,
        Routine,
        Trade,
        Tactical,
        Critical
    };

    // --- implemented in engine/HumanMove.cpp ---
    static const char* HumanDelayBucketName(HumanDelayBucket bucket);
    static int HumanDelayBucketIndex(HumanDelayBucket bucket);
    static double HumanDelayEloMultiplier(int elo, HumanDelayBucket bucket);
    static double HumanDelaySkew(std::mt19937& rng);
    bool HumanBestMoveIsObviousCapture(const Board& board, PieceColor turn, const std::string& uci) const;
    bool HumanUciCapturesPiece(const Board& board, Square enPassant, PieceColor turn, const std::string& uci, int* capturedValue = nullptr) const;
    int HumanPseudoCaptureCount(const Board& board, PieceColor turn) const;
    bool HumanMoveGivesCheckCheap(const Board& board, PieceColor turn, const std::string& uci) const;
    bool HumanMoveEscapesPieceDanger(const Board& board, PieceColor turn, const std::string& uci) const;
    int HumanLowestAttackerValueToSquare(const Board& board, Square square, PieceColor byColor) const;
    bool HumanPieceLooksLooseOrHanging(const Board& board, Square square, PieceColor owner) const;
    bool HumanMainLineTakesHangingPiece(const Board& board, PieceColor turn, const std::string& uci) const;
    bool HumanMainLinePreventsOwnPieceLoss(const Board& board, PieceColor turn, const std::string& uci) const;
    static int HumanBoardPieceCount(const Board& board);
    static int HumanMateForceLimitForElo(int elo);
    static bool HumanMainLineMateWithinEloLimit(const StockfishSearchLine& line, int elo);
    StockfishSearchResult ApplyHumanMoveSelection(const std::string& fen, StockfishSearchResult result, int humanElo, bool selectHumanMove, bool humanTime, const EngineSettings& settings) const;
    StockfishSearchResult SearchBestMoveWithPolicy(StockfishEngine* searchEngine, const std::string& fen, EngineSettings settings, int multiPv);
    StockfishAnalysisResult AnalyzePositionWithPolicy(StockfishEngine* analysisEngine, const std::string& fen, EngineSettings settings, int multiPv, bool ignoreRetry);

    // --- implemented in game/History.cpp ---
    bool IsViewingHistory() const;
    const Board& DisplayBoardForDrawing() const;
    PieceColor DisplayTurnForDrawing() const;
    bool GetDisplayedMoveBadge(Square& square, MoveQualityKind& kind, bool& topMove) const;
    void RefreshViewedBoard();

    // --- implemented in analysis/Variations.cpp ---
    static std::vector<std::string> SplitPvMoves(const std::string& pv);
    static PieceType PieceTypeFromFenChar(char ch);
    bool SetVariationBaseFromFen(const std::string& fen);
    void RestoreVariationBase();
    bool SetCurrentBoardFromFen(const std::string& fen, bool resetHistory);
    void SaveVariationReturnState();
    void RestoreVariationReturnState();
    bool BeginVariation(const std::string& baseFen);
    void DropVariation();
    void LeaveVariation();
    void ExitVariationView();
    void ShowVariationPly(int ply);
    bool PlayUciOnBoard(const std::string& uci);
    bool AppendVariationMove(const std::string& uci);
    bool PlayInVariation(const std::vector<std::string>& moves, int shownMoves);
    void EnterVariationFromPv(const std::string& pv, int moveCount, const std::string& baseFen = std::string());
    std::string BestMoveForShownPosition() const;
    bool HandleVariationForward();
    bool HandleVariationBack();

    // --- implemented in analysis/AnalysisPlanner.cpp ---
    std::string DisplayedFen() const;
    std::string AnalysisKey(const std::string& fen) const;
    const PositionAnalysis* FindAnalysis(const std::string& fen) const;
    int AnalysisBaseDepth() const;
    bool GradesMoves() const;
    bool AnalysisEngineWanted() const;
    bool ShownPositionWanted() const;
    // The move that led to the shown position, in the game or a what-if line.
    const MoveRecord* DisplayedMove() const;
    std::vector<MoveRecord*> MovesToGrade();
    std::optional<AnalysisRequest> PlanAnalysis();
    bool AnalysisStillWanted(const AnalysisRequest& request);
    // Makes the engine work on whatever matters most right now. Cheap to call.
    void RefreshAnalysis();
    void StopAnalysisSearch();
    void StartAnalysisSearch(const AnalysisRequest& request);
    void RunAnalysisSearch(const EngineSettings& settings, bool fixedDepth, AnalysisReply& reply);
    bool PostAnalysisReply(const AnalysisReply& reply);
    void OnAnalysisReply(const AnalysisReply& reply);
    void OnAnalysisEngineFailure(const std::wstring& reason);
    void ForgetAnalysis();
    void UpdateShownEvaluation();
    void SetEnginesPaused(bool paused);

    // --- implemented in analysis/MoveExplanation.cpp ---
    static bool ChesskitMateIsForMover(bool hasMate, int whiteMate, int whiteScoreCp, PieceColor mover);
    static std::string JoinMoveTokensAscii(const std::vector<std::string>& moves);
    static std::vector<std::string> BlunderContinuationMoves(
        const StockfishAnalysisResult& playedAnalysis,
        const std::string& playedUci,
        BoardVariant variant);
    static bool PrimaryAnalysisMateForMover(
        const StockfishAnalysisResult& analysis,
        PieceColor mover,
        int* distance = nullptr);
    static bool ApplyChessExplanationMove(Board& state, const std::string& token, Square& enPassant);
    static bool ApplyCheckersExplanationMove(Board& state, const std::string& token);
    static void BuildBlunderExplanation(
        BoardVariant variant,
        const std::string& beforeFen,
        const std::string& afterFen,
        const std::string& playedUci,
        PieceColor mover,
        const StockfishAnalysisResult& beforeAnalysis,
        const StockfishAnalysisResult& playedAnalysis,
        int materialBefore,
        int materialAfter,
        const MoveQualityResult& quality,
        std::wstring& outWhy,
        std::string& outLinePv);
    static bool ChesskitQualityTooWeakForBrilliant(const MoveQualityResult& quality);
    static std::string ChesskitPieceTypeDebugName(PieceType type);
    static std::string ChesskitColorDebugName(PieceColor color);
    static int ChesskitFullmoveNumberFromFen(const std::string& fen);
    static std::string ChesskitBrilliantMoveLogContext(const std::string& beforeFen, const std::string& playedUci, PieceColor mover);
    static std::string ChesskitAnalysisPvForDebug(const StockfishAnalysisResult& result);
    static std::string ChesskitCompactMoveSequenceForWhy(const std::string& firstMove, const std::string& pv, int maxMoves = 8);
    static std::wstring StripLeadingSeparatorForUi(std::wstring text);
    static size_t FindStandaloneLineKeyword(const std::wstring& text, size_t start = 0);
    static std::string ChesskitBoolFlagText(bool value);
    static int ChesskitLineScoreForComparison(const StockfishAnalysisLine& line);
    static int ChesskitScoreForMover(int whiteScore, PieceColor mover);
    static bool ChesskitBrilliantBlockedByBetterEngineMove(
        const StockfishAnalysisResult& before,
        const StockfishAnalysisResult& after,
        PieceColor mover,
        const std::string& playedUci,
        std::wstring* note = nullptr);
    bool TryClassifyHangingAllCaptureTrapBrilliant(
        StockfishEngine* analysisEngine,
        const StockfishAnalysisResult& before,
        const StockfishAnalysisResult& after,
        const std::string& beforeFen,
        const std::string& afterFen,
        PieceColor mover,
        const std::string& playedUci,
        const EngineSettings& settings,
        bool fixedDepth,
        MoveQualityResult& quality,
        std::wstring* note = nullptr,
        std::wstring* whyText = nullptr);



    // --- implemented in game/History.cpp ---
    void ShowPly(int ply);
    bool ViewMoveQualityHistoryIndex(int historyIndex);
    bool JumpToFirstMoveWithQuality(MoveQualityKind kind, PieceColor side);
    bool NavigateSelectedMoveQuality(int direction);
    void UpdateMoveNavButtons();

    // --- implemented in analysis/GameReview.cpp ---
    int AnalysisLineCount() const;
    int AnalysisMultiPvCount() const;
    bool IsMoveEvaluationEnabled() const;
    bool IsFullContinuousAnalysisEnabled() const;
    bool IsFixedDepthAnalysisEnabled() const;
    static void KeepEvaluation(MoveRecord& move, const StockfishAnalysisResult& result);
    void KeepEvaluationWithMoves(const std::string& key, const StockfishAnalysisResult& result);
    void GradeOutstandingMoves();
    bool GradeMove(MoveRecord& move, const MoveRecord* previous, bool book);
    static void ApplyQuality(MoveRecord& move, const MoveQualityResult& quality);
    static MoveQualityResult QualityFromRecord(const MoveRecord& move);
    void ApplySacrificeVerdict(const AnalysisReply& reply);
    static int AccuracySummaryLossCp(int lossCp);
    void UpdateReviewSummary();
    ReviewProgressView CurrentReviewProgress() const;

    // --- implemented in app/Modes.cpp ---
    void OnAppModeChanged(AppMode mode);
    void OnPlayerColorChanged(PieceColor color);


    // --- implemented in pgn/PlayerNames.cpp ---
    static std::string NormalizeConfiguredPlayerName(std::string value);
    std::string EnginePlayerNameForSlot(int slot) const;
    std::string DynamicPgnPlayerName(PieceColor side) const;
    std::string PgnHeaderName(PieceColor side) const;
    void KeepPlayerNamesWithGame();
    void LoadPgnPlayerNamesFromTags(const std::string& text);
    void UpdatePlayerNameFields();
    void CommitPlayerNameFields();
    std::wstring ConfiguredPlayerNamesFilePath() const;
    void SaveConfiguredPlayerNamesFile() const;
    void LoadConfiguredPlayerNamesFile();

    // --- implemented in pgn/Pgn.cpp ---
    static std::string PgnEscapeTagValue(const std::string& value);
    static bool PgnTagNameEquals(const std::string& a, const std::string& b);
    static std::string PgnTagValue(const std::string& pgn, const std::string& tagName);

    // --- implemented in pgn/AnalysisResume.cpp ---
    static std::string Base64Encode(const std::string& input);
    static bool Base64Decode(const std::string& input, std::string& output);
    static std::vector<std::string> SplitTabFields(const std::string& line);
    static int ResumeInt(const std::vector<std::string>& fields, size_t index, int fallback = 0);
    static double ResumeDouble(const std::vector<std::string>& fields, size_t index, double fallback = 0.0);
    std::string BuildAnalysisResumePayload() const;
    std::string BuildPositionText() const;
    int RestoreAnalysisResumePayload(const std::string& pgnOrPdn);

    // --- implemented in pgn/Pgn.cpp ---
    static std::string BuildFenFromBoardFields(const Board& board, const std::string& side, const std::string& castling, const std::string& ep, int halfmove, int fullmove);
    static bool IsNormalPgnStartFen(const std::string& fen);
    std::string PgnStartingFen() const;
    static std::string BuildCompressedCustomStartFromFen(const std::string& fen);
    static bool ParseCompressedCustomStartToFen(const std::string& custom, std::string& outFen);
    std::string PgnCustomStartFen(const std::string& pgn) const;
    bool IsStandardCheckersStartingBoard(const Board& state) const;
    bool IsComplexCheckersStartingBoard(const Board& state) const;
    std::string BuildPdnText() const;
    std::string BuildPgnText() const;
    std::string CurrentPgnResult() const;
    void ClearRecordedResult();
    void LoadRecordedResultFromTags(const std::string& pgn);
    std::wstring RecordedResultText() const;
    // The game is over on the board, or a loaded game came with a result.
    bool HasFinalResult() const { return gameOver_ || !recordedResult_.empty(); }
    void CopyPgnToClipboard();
    void SavePgnToFileDialog();
    void SavePositionToFileDialog();

    // --- implemented in export/ExportFrames.cpp ---
    ExportScene BuildExportScene(const std::vector<ExportFrame>& frames) const;
    std::vector<ExportFrame> BuildExportFrames() const;
    void DescribeExportPosition(ExportFrame& frame) const;
    static void SetExportClocks(ExportFrame& frame, int whiteMs, int blackMs);
    static std::vector<ExportFrame::Traveller> ExportTravellers(const ExportFrame& frame);
    static int ExportSlideSteps(int framesPerSecond, double speed);
    static void AddExportAnimation(std::vector<ExportFrame>& frames, bool slidePieces, bool smoothEval, int steps, int repeatFrames);
    std::pair<std::wstring, std::wstring> ExportResultTexts() const;
    std::wstring ExportEventText() const;
    static void HideExportAnswer(ExportFrame& frame);
    ExportMomentStats InsertExportMoments(std::vector<ExportFrame>& frames, int& startFrame, int& endFrame, int startPly, int endPly) const;
    static int ExportStartFrameForPly(const std::vector<ExportFrame>& frames, int ply);
    static int ExportEndFrameForPly(const std::vector<ExportFrame>& frames, int ply);

    // --- implemented in export/BrilliantPathway.cpp ---
    static std::string ExportLowerAscii(std::string value);
    static void AddUniqueBrilliantPathwayCandidate(
        std::vector<BrilliantPathwayCandidate>& candidates,
        std::vector<std::string> moves,
        bool directTopEnginePv);
    std::vector<BrilliantPathwayCandidate> BrilliantPathwayCandidates(const ExportFrame& frame) const;
    std::vector<std::string> ValidateBrilliantPathwayMoves(
        const ExportFrame& frame,
        const std::vector<std::string>& candidate) const;
    int BrilliantMaterialBeforeMove(const ExportFrame& frame) const;
    BrilliantPathwayPlan EvaluateBrilliantPathwayCandidate(
        const ExportFrame& frame,
        const BrilliantPathwayCandidate& candidate,
        int materialBeforeBrilliant) const;
    std::vector<BrilliantPathwayPlan> BuildBrilliantPathwayPlans(const ExportFrame& frame) const;
    static bool MainLineCompletesBrilliantPathwayPlan(
        const std::vector<ExportFrame>& frames,
        size_t brilliantFrameIndex,
        const BrilliantPathwayPlan& plan);
    static std::wstring BrilliantPathwayOutcomeText(const BrilliantPathwayPlan& plan);
    void AppendBestLineFrames(std::vector<ExportFrame>& destination, const ExportFrame& source, const BrilliantPathwayPlan& plan) const;
    BestLineStats InsertBestLines(std::vector<ExportFrame>& frames) const;

    // --- implemented in export/Mp4Writer.cpp ---
    int Mp4HoldMillisecondsForFrame(const std::vector<ExportFrame>& frames, int frameIndex, int startFrame, int endFrame) const;
    HRESULT CreateMp4FrameBuffer(const QImage& image, ComPtr<IMFMediaBuffer>& buffer) const;
    HRESULT WriteMp4Sample(
        IMFSinkWriter* writer,
        DWORD streamIndex,
        IMFMediaBuffer* frameBuffer,
        LONGLONG sampleTime,
        LONGLONG sampleDuration) const;
    bool LoadMp4PcmClip(const std::wstring& path, UINT targetSampleRate, Mp4PcmClip& clip) const;
    static void BuildFallbackMp4PcmClip(bool capture, UINT sampleRate, Mp4PcmClip& clip);
    bool ExportFrameMoveWasCapture(const ExportFrame& frame) const;
    bool WriteAnalysisMp4Attempt(
        const std::wstring& path,
        const FramePainter& painter,
        const std::vector<ExportFrame>& frames,
        int startFrame,
        int endFrame,
        int renderThreads,
        bool includeAudio,
        const ExportProgress& progress,
        bool& usedSynthesizedAudio,
        HRESULT& failureHr) const;
    Mp4WriteResult WriteAnalysisMp4(const std::wstring& path, const FramePainter& painter, const std::vector<ExportFrame>& frames,
        int startFrame, int endFrame, int renderThreads, const ExportProgress& progress) const;
    static bool AppendPgnMetadataToMp4(const std::wstring& mp4Path, const std::string& pgn);
    bool ExportMp4(const std::wstring& path);
    void ExportMp4ToFileDialog();

    // --- implemented in export/GifWriter.cpp ---
    static void GifSetLoopMetadata(IWICBitmapEncoder* encoder);
    static void GifSetPgnMetadata(IWICBitmapEncoder* encoder, const std::string& pgn);
    static void GifSetFrameMetadata(IWICBitmapFrameEncode* frame, UINT delayCentiseconds, const QPoint& position);
    int GifFrameDelayMs(const std::vector<ExportFrame>& frames, size_t index) const;
    bool BuildGifPalette(const FramePainter& painter, const std::vector<ExportFrame>& frames, ComPtr<IWICPalette>& palette) const;
    static QRect ChangedArea(const QImage& before, const QImage& after);
    bool WriteAnimatedGif(const std::wstring& path, const FramePainter& painter, const std::vector<ExportFrame>& frames,
        const std::string& pgn, int threads, const ExportProgress& progress) const;
    bool ExportGif(const std::wstring& path);
    void ExportGifToFileDialog();

    // --- implemented in pgn/Pgn.cpp ---
    void PastePgnFromClipboard();

    // --- implemented in export/GifImport.cpp ---
    static bool GifReadMetadataUInt(IWICMetadataQueryReader* reader, const wchar_t* query, UINT& value);
    static bool GifReadDirectXChessPgn(IWICBitmapDecoder* decoder, std::string& pgn);
    bool DecodeGifFrames(const std::wstring& path, std::vector<GifDecodedFrame>& frames, std::string& embeddedPgn);
    static uint32_t GifPackedRgb(const BYTE* pixel);
    static int GifRgbDistanceSquared(uint32_t a, uint32_t b);
    static uint32_t GifDominantSquareColor(const GifDecodedFrame& frame, int left, int top, int squareSize);
    static double GifBoardCandidateScore(const GifDecodedFrame& frame, const GifBoardRect& rect);
    GifBoardRect DetectGifBoardRect(const GifDecodedFrame& frame) const;
    static bool GifPiecesEqual(const Piece& a, const Piece& b);
    static Board GifStandardStartBoard();
    static CastlingRights GifInferCastlingRights(const Board& board);
    double GifDirectXPieceTemplateError(
        const GifDecodedFrame& frame,
        int left,
        int top,
        int squareSize,
        const Piece& candidate,
        uint32_t background) const;
    Piece ClassifyDirectXChessGifPiece(
        const GifDecodedFrame& frame,
        int left,
        int top,
        int squareSize,
        bool& confident) const;
    static int GifBoardStandardMatchCount(const Board& board);
    static int GifBoardOrientationHeuristic(const Board& board);
    bool TryExtractDirectXChessInitialBoard(
        const GifDecodedFrame& frame,
        const GifBoardRect& rect,
        Board& outBoard,
        bool& whiteAtBottom) const;
    static PieceColor ClassifyGifSquare(const GifDecodedFrame& frame, int left, int top, int squareSize);
    static GifObservedBoard ExtractGifObservedBoard(const GifDecodedFrame& frame, const GifBoardRect& rect, bool whiteAtBottom);
    static bool GifObservedBoardsEqual(const GifObservedBoard& a, const GifObservedBoard& b);
    static int GifObservationMismatch(const Board& board, const GifObservedBoard& observed);
    std::vector<Move> AllLegalMovesForCurrentGifPosition() const;
    int BestGifTransitionMismatch(const GifObservedBoard& observed, Move* bestMove, bool* onlyOne = nullptr) const;
    bool LoadGifVisualFrames(const std::vector<GifDecodedFrame>& frames, int& loadedPly, std::wstring& errorText, bool& usedLegacyDirectXChess);
    void LoadGifFromFileDialog();

    // --- implemented in pgn/PgnLoad.cpp ---
    void LoadPgnFromFileDialog();
    static std::vector<std::string> TokenizePgnMoves(const std::string& pgn);
    bool LoadRemoteMoveListText(const std::string& movesText, const std::string& expectedFen, int& loaded, std::wstring& errorText);
    static std::vector<std::string> TokenizePdnMoves(const std::string& pdn);
    static bool LooksLikePdnText(const std::string& text);
    void LoadPdnText(const std::string& pdn);
    void LoadPgnText(const std::string& pgn);
    void FinishLoadingGame();
    void KeepLoadedTags(const std::string& pgn);

    // --- implemented in engine/EngineMoves.cpp ---
    bool LastMoveWasOpponentCaptureOfCurrentSide(Square* capturedSquare = nullptr) const;
    static bool UciMoveEndsOnSquare(const std::string& uci, Square square);
    static bool UciMoveIsPromotion(const std::string& uci);
    static bool PvContainsPromotionWithinPlies(const std::string& pv, int maxPlies);
    static bool InstantProbeMainLineHasMate(const StockfishSearchResult& probe);
    static bool InstantProbeMainLineHasPromotion(const StockfishSearchResult& probe);
    void MaybeStartEngineMove();

    // --- implemented in remote/RemotePlay.cpp ---
    bool ApplyRemoteEngineMoveSearchToCurrentAnalysis(const EngineReply* reply);

    // --- implemented in engine/EngineMoves.cpp ---
    void MarkEngineMoveQualityFast(int historyIndex, const EngineReply* reply);
    void OnStockfishMove(const EngineReply* reply);

    // --- implemented in game/MoveGen.cpp ---
    static bool InBounds(int row, int col);
    static PieceColor Opponent(PieceColor color);

private:
    HINSTANCE instance_ = nullptr;
    AppView* view_ = nullptr;
    // Hidden message-only window that receives worker-thread messages and timers.
    HWND hwnd_ = nullptr;
    QWidget* remoteGroup_ = nullptr;
    QWidget* customPrimaryEmptyLabel_ = nullptr;
    QWidget* customSecondaryEmptyLabel_ = nullptr;
    DWORD lastPeriodicRepaintTick_ = 0;
    mutable std::unordered_map<std::string, std::vector<std::string>> pvSanCache_;

    // Dashboard/group containers and shared Win32 visual resources.

    QWidget* primaryEngineLabel_ = nullptr;
    QWidget* primaryEngineCombo_ = nullptr;
    QWidget* eloLabel_ = nullptr;
    QWidget* eloEdit_ = nullptr;
    QWidget* maxStrengthCheck_ = nullptr;
    QWidget* depthLabel_ = nullptr;
    QWidget* depthEdit_ = nullptr;

    QWidget* secondaryEngineLabel_ = nullptr;
    QWidget* secondaryEngineCombo_ = nullptr;
    QWidget* secondaryEloLabel_ = nullptr;
    QWidget* secondaryEloEdit_ = nullptr;
    QWidget* secondaryMaxStrengthCheck_ = nullptr;
    QWidget* secondaryDepthLabel_ = nullptr;
    QWidget* secondaryDepthEdit_ = nullptr;
    QWidget* secondaryUseForAnalysisCheck_ = nullptr;

    QWidget* playWhiteRadio_ = nullptr;
    QWidget* playBlackRadio_ = nullptr;
    QWidget* moveDelayLabel_ = nullptr;
    QWidget* moveDelayEdit_ = nullptr;
    QWidget* swapEngineSidesButton_ = nullptr;
    QWidget* exportThreadsLabel_ = nullptr;
    QWidget* exportThreadsEdit_ = nullptr;
    int exportThreadCount_ = 8;
    QWidget* humanMoveCheck_ = nullptr;
    QWidget* humanEloLabel_ = nullptr;
    QWidget* humanEloEdit_ = nullptr;
    QWidget* humanTimeCheck_ = nullptr;
    QWidget* instantReplyCheck_ = nullptr;
    QPointer<QWidget> optionsPopup_;
    OptionsPopupKind optionsPopupKind_ = OptionsPopupKind::None;
    std::array<double, kHumanTimeBucketMultiplierCount> humanTimeBucketMultipliers_ = { 1.0, 1.0, 1.0, 1.0, 1.0 };
    std::array<double, kHumanTimeBucketMultiplierCount> humanTimeBucketMultiplierMaxes_ = { 0.0, 0.0, 0.0, 0.0, 0.0 };
    std::array<bool, kHumanTimeSkipCheckCount> humanTimeSkipChecks_ = { true, true, true, true, true, true, true };
    int humanTimeOpeningHalfMoveLimit_ = 6;
    int humanTimePieceCountSkipThreshold_ = 14;
    int humanTimeOwnClockSkipSeconds_ = 15;
    int humanTimeOpponentClockSkipSeconds_ = 15;
    std::array<bool, kInstantReplyConditionCount> instantReplyConditions_ = { true, true, true, true, true };
    std::array<QWidget*, kHumanTimeBucketMultiplierCount> humanTimeMultiplierEdits_{};
    std::array<QWidget*, kHumanTimeBucketMultiplierCount> humanTimeMultiplierMaxEdits_{};
    std::array<QWidget*, kHumanTimeThresholdEditCount> humanTimeThresholdEdits_{};
    std::array<QWidget*, kHumanTimeSkipCheckCount> humanTimeSkipChecksControls_{};
    std::array<QWidget*, kInstantReplyConditionCount> instantReplyConditionChecks_{};
    std::array<QWidget*, kGifExportSettingEditCount> gifExportSettingEdits_{};
    QWidget* gifExportShowLinesCheck_ = nullptr;
    QWidget* gifExportEmbedPgnCheck_ = nullptr;
    QWidget* gifExportShowEloAccuracyCheck_ = nullptr;
    QWidget* gifExportShowBrilliantPathwayCheck_ = nullptr;
    QWidget* gifExportPieceAnimationsCheck_ = nullptr;
    QWidget* gifExportSmoothEvalCheck_ = nullptr;
    int gifExportWidth_ = 640;
    int gifExportHeight_ = 720;
    int gifExportMoveDelayMs_ = 650;
    int gifExportStartDelayMs_ = 1000;
    int gifExportFinalDelayMs_ = 1800;
    double gifExportBrilliantPauseMultiplier_ = 2.0;
    double gifExportBlunderPauseMultiplier_ = 1.0;
    bool gifExportShowLines_ = false;
    bool gifExportEmbedPgn_ = true;
    bool gifExportShowEloAccuracy_ = true;
    bool gifExportShowBrilliantPathway_ = false;
    bool gifExportPieceAnimations_ = true;
    bool gifExportSmoothEval_ = true;

    // MP4 exporter mirrors every GIF setting and adds video/layout controls.
    std::array<QWidget*, kMp4ExportSettingEditCount> mp4ExportSettingEdits_{};
    QWidget* mp4ExportShowLinesCheck_ = nullptr;
    QWidget* mp4ExportEmbedPgnCheck_ = nullptr;
    QWidget* mp4ExportShowEloAccuracyCheck_ = nullptr;
    QWidget* mp4ExportShowEvalBarCheck_ = nullptr;
    QWidget* mp4ExportShowEvalGraphCheck_ = nullptr;
    QWidget* mp4ExportShowMoveListCheck_ = nullptr;
    QWidget* mp4ExportShowQualitySummaryCheck_ = nullptr;
    QWidget* mp4ExportShowArrowsCheck_ = nullptr;
    QWidget* mp4ExportShowBrilliantPathwayCheck_ = nullptr;
    QWidget* mp4ExportIncludeAudioCheck_ = nullptr;
    QWidget* mp4ExportYoutubeShortsCheck_ = nullptr;
    QWidget* mp4ExportPieceAnimationsCheck_ = nullptr;
    QWidget* mp4ExportSmoothEvalCheck_ = nullptr;
    QWidget* mp4ExportShowWinnerCheck_ = nullptr;
    QWidget* mp4ExportFindMoveCheck_ = nullptr;
    QWidget* mp4ExportIntroCheck_ = nullptr;
    int mp4ExportWidth_ = 1920;
    int mp4ExportHeight_ = 1080;
    int mp4ExportFps_ = 60;
    int mp4ExportBitrateMbps_ = 10;
    int mp4ExportMoveDelayMs_ = 650;
    int mp4ExportStartDelayMs_ = 1000;
    int mp4ExportFinalDelayMs_ = 1800;
    double mp4ExportPlaybackSpeed_ = 1.0;
    int mp4ExportBoardScalePercent_ = 100;
    double mp4ExportBrilliantPauseMultiplier_ = 2.0;
    double mp4ExportBlunderPauseMultiplier_ = 1.0;
    int mp4ExportGreyboardMoveDelayMs_ = 650;
    int mp4ExportFindMoveNumber_ = 1;
    int mp4ExportFindMoveSeconds_ = 5;
    int mp4ExportStartPly_ = 0;
    int mp4ExportEndPly_ = -1;
    bool mp4ExportShowLines_ = true;
    bool mp4ExportEmbedPgn_ = true;
    bool mp4ExportShowEloAccuracy_ = true;
    bool mp4ExportShowEvalBar_ = true;
    bool mp4ExportShowEvalGraph_ = true;
    bool mp4ExportShowMoveList_ = true;
    bool mp4ExportShowQualitySummary_ = true;
    bool mp4ExportShowArrows_ = true;
    bool mp4ExportShowBrilliantPathway_ = false;
    bool mp4ExportIncludeAudio_ = true;
    bool mp4ExportYoutubeShorts_ = false;
    bool mp4ExportPieceAnimations_ = true;
    bool mp4ExportSmoothEval_ = true;
    bool mp4ExportShowWinner_ = false;
    bool mp4ExportFindMove_ = false;
    bool mp4ExportIntro_ = false;

    QWidget* humanDepthOffsetLabel_ = nullptr;
    QWidget* humanDepthOffsetEdit_ = nullptr;
    std::map<AppMode, QWidget*> modeButtons_;
    QWidget* boardConfigMoveLabel_ = nullptr;
    QWidget* boardConfigMoveEdit_ = nullptr;
    QWidget* boardConfigApplyButton_ = nullptr;
    QWidget* boardConfigWhiteNameLabel_ = nullptr;
    QWidget* boardConfigWhiteNameEdit_ = nullptr;
    QWidget* boardConfigBlackNameLabel_ = nullptr;
    QWidget* boardConfigBlackNameEdit_ = nullptr;
    QWidget* boardVariantStandardRadio_ = nullptr;
    QWidget* boardVariantFogRadio_ = nullptr;
    QWidget* boardVariantCheckersRadio_ = nullptr;
    QWidget* boardVariantComplexCheckersRadio_ = nullptr;
    QWidget* pieceAnimationsCheck_ = nullptr;
    QWidget* smoothEvalCheck_ = nullptr;
    QWidget* forceJumpCheck_ = nullptr;
    QWidget* majorityCheck_ = nullptr;
    QWidget* showLinesCheck_ = nullptr;
    QWidget* linesCountEdit_ = nullptr;
    QWidget* randomizeLinesCheck_ = nullptr;
    QWidget* evaluateMovesCheck_ = nullptr;
    QWidget* fullContinuousAnalysisCheck_ = nullptr;
    QWidget* fixedDepthAnalysisCheck_ = nullptr;
    QWidget* hintsCheck_ = nullptr;
    QWidget* remoteEvalCheck_ = nullptr;
    QWidget* remotePlayAsEngineCheck_ = nullptr;
    QWidget* clockLabel_ = nullptr;
    QWidget* clockEdit_ = nullptr;
    QWidget* timePercentLabel_ = nullptr;
    QWidget* timePercentEdit_ = nullptr;
    QWidget* engineTimeoutLabel_ = nullptr;
    QWidget* engineTimeoutEdit_ = nullptr;
    QWidget* engineThreadsLabel_ = nullptr;
    QWidget* engineThreadsEdit_ = nullptr;
    int primaryCustomOptionCount_ = 0;
    int secondaryCustomOptionCount_ = 0;
    DWORD lastEngineSelectionRestartTick_ = 0;
    std::atomic<unsigned int> startupEngineLoadToken_{ 0 };
    std::atomic<unsigned int> startupEngineSlotToken_{ 0 };
    std::atomic<int> startupPendingEngineLoads_{ 0 };
    std::atomic<int> startupEngineSlotJobCount_{ 0 };
    bool engineControlEventsArmed_ = false;
    bool engineStartupLoading_ = false;
    bool startupDefaultEnginesStarted_ = false;
    bool startupLoadingSelectionRequested_ = false;
    std::wstring startupPendingPrimarySelectionPath_;
    std::wstring startupPendingSecondarySelectionPath_;
    std::array<QWidget*, kMaxCustomOptionInputs> primaryCustomOptionLabels_{};
    std::array<QWidget*, kMaxCustomOptionInputs> primaryCustomOptionEdits_{};
    std::array<QWidget*, kMaxCustomOptionInputs> primaryCustomOptionChecks_{};
    std::array<QWidget*, kMaxCustomOptionInputs> primaryCustomOptionButtons_{};
    std::array<QWidget*, kMaxCustomOptionInputs> secondaryCustomOptionLabels_{};
    std::array<QWidget*, kMaxCustomOptionInputs> secondaryCustomOptionEdits_{};
    std::array<QWidget*, kMaxCustomOptionInputs> secondaryCustomOptionChecks_{};
    std::array<QWidget*, kMaxCustomOptionInputs> secondaryCustomOptionButtons_{};
    std::unordered_map<std::string, std::string> customOptionOverrides_;
    QWidget* repetitionDrawCheck_ = nullptr;
    QWidget* fiftyMoveDrawCheck_ = nullptr;
    QWidget* materialDrawCheck_ = nullptr;
    QWidget* pauseEnginesButton_ = nullptr;
    QObject* firstMoveButton_ = nullptr;
    QObject* prevMoveButton_ = nullptr;
    QObject* nextMoveButton_ = nullptr;
    QObject* lastMoveButton_ = nullptr;

    ComPtr<IWICImagingFactory> wicFactory_;






    ReviewSummary review_;

    std::string pgnWhiteName_;
    std::string pgnBlackName_;
    // How a loaded game ended if the final position does not show it
    // (resignation, time, abandoned): "1-0", "0-1", "1/2-1/2" or empty.
    std::string recordedResult_;
    std::vector<std::pair<std::string, std::string>> loadedTags_;  // PGN tags to keep when saving
    std::string recordedTermination_;

    std::string configuredWhiteName_;
    std::string configuredBlackName_;

    ComPtr<IDirectSound8> directSound_;
    CachedDirectSound moveSound_;
    CachedDirectSound captureSound_;

    Board board_{};
    Board initialBoard_{};
    Board viewedBoard_{};
    int viewedPly_ = -1;
    PieceColor currentTurn_ = PieceColor::White;
    CastlingRights castlingRights_{};
    Square enPassantTarget_{};
    Square selected_{};
    Square hover_{};
    Square boardEditDragFrom_{};
    bool boardEditDragging_ = false;
    Piece boardEditDragPiece_{};
    bool boardEditCopyActive_ = false;
    Square boardEditCopySource_{};
    Piece boardEditCopyPiece_{};
    bool pendingPremoveActive_ = false;
    bool pendingPremoveAwaitingConfirmation_ = false;
    Move pendingPremoveMove_{};
    PieceColor pendingPremoveColor_ = PieceColor::None;
    float boardEditDragX_ = 0.0f;
    float boardEditDragY_ = 0.0f;
    float boardEditCopyX_ = 0.0f;
    float boardEditCopyY_ = 0.0f;
    bool playableDragging_ = false;
    bool playableDragMoved_ = false;
    bool playableDragStartedWaitingForTurn_ = false;
    Square playableDragFrom_{};
    Piece playableDragPiece_{};
    float playableDragStartX_ = 0.0f;
    float playableDragStartY_ = 0.0f;
    float playableDragX_ = 0.0f;
    float playableDragY_ = 0.0f;
    bool pendingPromotionActive_ = false;
    Move pendingPromotionMove_{};
    PieceColor pendingPromotionColor_ = PieceColor::None;
    std::vector<Move> selectedMoves_;
    std::vector<CheckersMove> selectedCheckersMoves_;
    mutable CheckersMove checkersMoveScratch_{};
    std::vector<MoveRecord> history_;
    std::vector<OpeningEntry> openingBook_;
    std::wstring statusText_ = L"White to move";
    Square lastMoveFromSquare_{};
    Square lastMoveToSquare_{};
    AppMode appMode_ = AppMode::PlayStockfish;
    BoardVariant boardVariant_ = BoardVariant::Standard;
    bool fogEngineSeesAll_ = false;
    bool pieceAnimationsEnabled_ = true;
    bool smoothEvalEnabled_ = true;
    bool forceJumpEnabled_ = true;
    bool majorityEnabled_ = false;
    bool livePieceAnimationActive_ = false;
    DWORD livePieceAnimationStartTick_ = 0;
    DWORD livePieceAnimationDurationMs_ = 220;
    Board livePieceAnimationBaseBoard_{};
    Piece livePieceAnimationPiece_{};
    Square livePieceAnimationFrom_{};
    Square livePieceAnimationTo_{};
    std::vector<Square> livePieceAnimationPath_;
    bool smoothEvalAnimating_ = false;
    double smoothEvalShare_ = 0.5;      // White's share of the bar as it is drawn
    DWORD smoothEvalLastTick_ = 0;
    bool remoteEvalEnabled_ = false;
    bool remoteExtensionConnected_ = false;
    DWORD remoteLastPollTick_ = 0;
    bool remoteMoveInFlight_ = false;
    bool remoteMoveDelivered_ = false;
    DWORD remoteMoveInFlightStartedTick_ = 0;
    unsigned long long remoteMoveInFlightId_ = 0;
    unsigned long long remoteNextMoveId_ = 1;
    std::string remoteMoveInFlightUci_;
    std::string remoteMoveBeforeFen_;
    std::string remoteMoveAfterFen_;
    bool remoteLastClickFailureBlocked_ = false;
    std::string remoteLastClickFailureMove_;
    std::string remoteLastClickFailureReason_;
    std::atomic<bool> remoteServerRunning_{ false };
    // Closed by whichever of the UI thread (StopRemoteServer) or the server
    // thread gets there first; exchange() makes sure it is closed exactly once.
    std::atomic<SOCKET> remoteListenSocket_{ INVALID_SOCKET };
    std::thread remoteServerThread_;
    std::mutex remoteOutMutex_;
    std::deque<std::string> remoteOutboundMoves_;
    MoveQualityKind selectedMoveQualityKind_ = MoveQualityKind::None;

    bool variationActive_ = false;
    Board variationBaseBoard_{};
    BoardVariant variationBaseVariant_ = BoardVariant::Standard;
    PieceColor variationBaseTurn_ = PieceColor::White;
    CastlingRights variationBaseCastling_{};
    Square variationBaseEnPassant_{};
    int variationBaseHalfmove_ = 0;
    int variationBaseFullmove_ = 1;
    std::vector<MoveRecord> variationLine_;   // the moves tried out
    int variationPly_ = 0;                    // how many of them are on the board

    Board variationReturnBoard_{};
    BoardVariant variationReturnVariant_ = BoardVariant::Standard;
    PieceColor variationReturnTurn_ = PieceColor::White;
    CastlingRights variationReturnCastling_{};
    Square variationReturnEnPassant_{};
    int variationReturnHalfmove_ = 0;
    int variationReturnFullmove_ = 1;
    int variationReturnViewedPly_ = -1;
    bool variationReturnWasHistory_ = false;

    // The evaluation shown in the bar.
    int evalWhiteCp_ = 0;
    bool evalHasMate_ = false;
    int evalWhiteMate_ = 0;
    int evalDepth_ = 0;
    bool evalValid_ = false;

    // What the analysis engine knows, by position (see AnalysisPlanner.cpp).
    std::unordered_map<std::string, PositionAnalysis> positionAnalyses_;
    AnalysisRequest runningAnalysis_;
    unsigned int analysisGeneration_ = 0;
    DWORD analysisFailureTick_ = 0;
    int analysisFailureCount_ = 0;
    DWORD analysisRefreshTick_ = 0;
    bool enginesPaused_ = false;
    bool gameOver_ = false;
    bool gameEndedOnTime_ = false;
    PieceColor gameWinner_ = PieceColor::None;
    PieceColor timedOutColor_ = PieceColor::None;
    std::wstring gameResultText_;
    bool boardEditedPosition_ = false;

    int halfmoveClock_ = 0;
    int fullmoveNumber_ = 1;

    puzzles::PuzzleGenerator puzzleGenerator_;
    PuzzleSession puzzle_;
    int puzzleRating_ = 1500;
    puzzles::PuzzleGenerator::Kinds puzzleKinds_{ true, true, true, true };
    DWORD puzzleHousekeepingTick_ = 0;

    StockfishEngine engine_;
    StockfishEngine secondaryEngine_;
    StockfishEngine analysisEngine_;
    AnalysisRunner analysisRunner_;
    std::vector<EngineCandidate> detectedEngines_;
    std::wstring stockfishPath_;
    std::wstring secondaryStockfishPath_;
    std::wstring analysisStockfishPath_;
    std::wstring engineStatusText_ = L"Stockfish not started";
    bool primaryEnginePlaysWhite_ = true;
    bool soundsEnabled_ = true;
    PieceColor playerColor_ = PieceColor::White;
    PieceColor engineColor_ = PieceColor::Black;
    PieceColor boardSide_ = PieceColor::White;     // the side at the bottom of the board
    bool engineReady_ = false;
    bool secondaryEngineReady_ = false;
    bool analysisEngineReady_ = false;
    bool engineThinking_ = false;
    std::atomic<int> playEngineJobCount_{ 0 };
    bool playEngineRestartPending_ = false;
    DWORD playEngineRestartNotBeforeTick_ = 0;
    DWORD playEngineRestartStopRequestedTick_ = 0;
    std::wstring playEngineRestartReason_;
    bool fullEngineRestartPending_ = false;
    bool fullEngineRestartCancelStartupDiscovery_ = true;
    bool fullEngineRestartResumePlay_ = false;
    DWORD fullEngineRestartNotBeforeTick_ = 0;
    DWORD fullEngineRestartForceKillTick_ = 0;
    bool fullEngineRestartForceKillIssued_ = false;
    std::wstring fullEngineRestartReason_;
    bool engineStartQueued_ = false;
    bool maybeStartEngineMoveActive_ = false;
    bool updateGameStatusActive_ = false;
    bool gameClockStarted_ = false;
    bool gameClockExpired_ = false;
    DWORD gameClockLastTick_ = 0;
    int whiteClockMs_ = 0;
    int blackClockMs_ = 0;
    bool drawByRepetition_ = false;
    int repetitionDrawCount_ = 0;
    bool drawByFiftyMoveRule_ = false;
    bool drawByInsufficientMaterial_ = false;
    bool analysisEngineRestartPending_ = false;
    bool suppressControlChangeRestart_ = false;
    std::atomic<bool> closing_{ false };
    std::atomic<bool> shutdownStarted_{ false };
    std::atomic<bool> forcedSelfExitQueued_{ false };
    std::atomic<unsigned int> engineSearchToken_{ 0 };


    float boardLeft_ = 0.0f;
    float boardTop_ = 0.0f;
    float boardSize_ = 0.0f;
    float squareSize_ = 0.0f;
    float evalBarLeft_ = 0.0f;
    float evalBarTop_ = 0.0f;
    float evalBarWidth_ = 22.0f;
    float evalBarHeight_ = 0.0f;

    static constexpr int bishopDirections_[4][2] = {
        { -1, -1 }, { -1, 1 }, { 1, -1 }, { 1, 1 }
    };

    static constexpr int rookDirections_[4][2] = {
        { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 }
    };

    static constexpr int queenDirections_[8][2] = {
        { -1, -1 }, { -1, 1 }, { 1, -1 }, { 1, 1 },
        { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 }
    };
};
