#pragma once

// Engine configuration and discovery data types.

#include "Common.h"
#include "app/AppIds.h"

struct EngineSettings
{
    int elo = 0;
    bool maximumStrength = true;
    int depth = 14;
    int timeoutMs = 0;
    int threads = 4;
    bool clockEnabled = false;
    int whiteTimeMs = 0;
    int blackTimeMs = 0;
    int timePercent = 0;
    int whiteIncrementMs = 0;
    int blackIncrementMs = 0;
    bool humanClockEnabled = false;
    int humanWhiteTimeMs = 0;
    int humanBlackTimeMs = 0;
    bool retryLowerDepth = false;
    bool humanMove = false;
    bool humanTime = false;
    bool instantReply = false;
    int moveDelayMs = 0;
    std::array<double, kHumanTimeBucketMultiplierCount> humanTimeBucketMultipliers = { 1.0, 1.0, 1.0, 1.0, 1.0 };
    std::array<double, kHumanTimeBucketMultiplierCount> humanTimeBucketMultiplierMaxes = { 0.0, 0.0, 0.0, 0.0, 0.0 };
    std::array<bool, kHumanTimeSkipCheckCount> humanTimeSkipChecks = { true, true, true, true, true, true, true };
    int humanTimeOpeningHalfMoveLimit = 6;
    int humanTimePieceCountSkipThreshold = 14;
    int humanTimeOwnClockSkipMs = 15000;
    int humanTimeOpponentClockSkipMs = 15000;
    std::array<bool, kInstantReplyConditionCount> instantReplyConditions = { true, true, true, true, true };
    bool randomizeLines = false;
    int randomizeLineCount = 1;
    std::string eloOptionName = "UCI_Elo";
    bool forceJump = true;
    bool sendForceJumpOption = false;
    bool majority = false;
    bool sendMajorityOption = false;
    int humanElo = 2400;
    int humanDepthOffset = 0;
};

struct CustomUciOption
{
    std::string name;
    std::string type;
    std::string defaultValue;
};

struct EngineCandidate
{
    std::wstring path;
    std::wstring displayName;
    bool hasEloRange = false;
    int eloMin = 0;
    int eloMax = 0;
    std::string eloOptionName = "UCI_Elo";
    bool hasForceJumpOption = false;
    // allUciOptions includes first-class client controls such as Threads and
    // MultiPV. customOptions is the filtered subset shown in the custom editor.
    std::vector<CustomUciOption> allUciOptions;
    std::vector<CustomUciOption> customOptions;
    bool startupReady = true;
};
