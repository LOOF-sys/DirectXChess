#pragma once

// Application-level records (move history, engine and analysis replies).

#include "Common.h"
#include "chess/ChessTypes.h"
#include "engine/StockfishEngine.h"

struct EngineReply
{
    std::string uciMove;
    unsigned int token = 0;
    int engineSlot = 1;
    int reachedDepth = 0;
    int requestedDepth = 0;
    int requestedElo = 0;
    bool hasScore = false;
    int whiteScoreCp = 0;
    bool hasMate = false;
    int whiteMate = 0;
    std::string pv;
    std::vector<StockfishSearchLine> lines;
    long long nodes = 0;
    long long nps = 0;
    DWORD elapsedMs = 0;
    bool maximumStrength = false;
    bool engineError = false;
    bool engineRecovered = false;
    bool timedOut = false;
    bool abandoned = false;
    int retryAttempts = 0;
    std::wstring engineErrorText;
    bool humanMoveSelected = false;
    int humanTargetElo = 0;
    int humanMultiPv = 0;
    int humanDelayMs = 0;
    int humanDelayTargetMs = 0;
    int extraMoveDelayMs = 0;
    bool instantReply = false;
    std::string humanDelayBucket;
    bool randomizeMoveSelected = false;
    int randomizeChosenLine = 0;
    std::string engineRawBestMove;
    std::string searchedPosition;
    PieceColor searchedTurn = PieceColor::None;
    int searchedVariant = 0;
};

enum class AppMode
{
    PlayStockfish,
    AnalyzePosition,
    EngineVsEngine,
    RemotePlay,
    CustomPlay,
    NoOperation,
    Puzzles
};

enum class MoveQualityKind
{
    None,
    Brilliant,          // Brilliant / custom trap
    Great,              // Perfect
    Best,
    Excellent,
    Good,               // Okay
    ByTheBook,          // Opening
    Inaccuracy,
    Mistake,
    Blunder,
    AnalysisUnavailable
};

// Whether a possible sacrifice has been examined for being brilliant.
enum class SacrificeCheck
{
    None,
    Pending,
    Passed,
    Failed
};

struct MoveRecord
{
    BoardVariant boardVariant = BoardVariant::Standard;
    std::string san;
    std::string uci;
    PieceColor mover = PieceColor::None;
    // True for unrestricted Custom Play chess actions. These records are serialized
    // with explicit W:/B: mover prefixes instead of relying on alternating PGN ply order.
    bool customAction = false;
    Square from{};
    Square to{};
    std::array<std::array<Piece, 8>, 8> boardAfter{};
    PieceColor turnAfter = PieceColor::White;
    std::string beforeFen;
    std::string afterFen;
    int materialBefore = 0;
    int materialAfter = 0;
    // Evaluation of the position after the move.
    bool hasEval = false;
    int evalWhiteCp = 0;
    bool evalHasMate = false;
    int evalWhiteMate = 0;
    int evalDepth = 0;
    std::wstring evalText;
    // Best lines from the position before the move.
    bool hasTopLines = false;
    int topLinesDepth = 0;
    std::vector<std::wstring> topLineTexts;
    std::vector<std::string> topLinePvs;
    std::string bestMoveUci;
    bool hasSuggestedArrow = false;
    int suggestedArrowDepth = 0;
    Square suggestedArrowFrom{};
    Square suggestedArrowTo{};
    MoveQualityKind qualityKind = MoveQualityKind::None;
    bool engineTopMove = false;
    bool hasQualityMarker = false;
    int gradedDepth = 0;          // depth behind the classification, 0 = not graded
    SacrificeCheck sacrifice = SacrificeCheck::None;
    bool hasAccuracyLoss = false;
    int accuracyLossCp = 0;
    double winPercentageLoss = 0.0;   // on the scale the classification uses
    double accuracyLoss = 0.0;        // on the scale of the accuracy model
    std::wstring analysisEngineName;
    bool hasClockSnapshot = false;
    int whiteClockAfterMs = 0;
    int blackClockAfterMs = 0;
    std::wstring qualityText;
    std::wstring brilliantWhyText;
    std::wstring blunderWhyText;
    std::string blunderLinePv;
};

struct MoveQualityResult
{
    MoveQualityKind kind = MoveQualityKind::None;
    bool engineTopMove = false;
    int lossCp = 0;
    double winPercentageLoss = 0.0;
    double accuracyLoss = 0.0;
    double beforeWinPercentage = 50.0;
    double afterWinPercentage = 50.0;
    double alternativeWinPercentage = 50.0;
    bool hasAlternative = false;
    bool trapSacrifice = false;
};

struct OpeningEntry
{
    std::wstring name;
    std::vector<std::string> moves;
};

struct RemoteHttpRequest
{
    std::string method;
    std::string path;
    std::string body;
    std::string response;
};

struct StartupEngineSlotResult
{
    int slot = 0; // 1 = primary, 2 = secondary, 3 = dedicated analysis
    bool ok = false;
    std::wstring path;
};

inline constexpr int kMoveQualityCount = 10;

inline int QualityStatsIndex(MoveQualityKind kind)
{
    // UI/stat order mirrors Chesskit's visible classification order:
    // Brilliant, Perfect, Best, Excellent, Okay, Opening, Inaccuracy, Mistake, Blunder.
    switch (kind)
    {
    case MoveQualityKind::Brilliant: return 0;       // Brilliant / Chesskit Splendid
    case MoveQualityKind::Great: return 1;           // Perfect
    case MoveQualityKind::Best: return 2;
    case MoveQualityKind::Excellent: return 3;
    case MoveQualityKind::Good: return 4;            // Okay
    case MoveQualityKind::ByTheBook: return 5;       // Opening
    case MoveQualityKind::Inaccuracy: return 6;
    case MoveQualityKind::Mistake: return 7;
    case MoveQualityKind::Blunder: return 8;
    case MoveQualityKind::AnalysisUnavailable: return 9;
    default: return -1;
    }
}
