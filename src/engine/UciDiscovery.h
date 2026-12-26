#pragma once

// Locating UCI engine executables and probing their options.

#include "Common.h"
#include "app/AppIds.h"
#include "engine/EngineTypes.h"
#include "util/Util.h"

bool SamePathNoCase(const std::wstring& a, const std::wstring& b);

std::wstring BaseFileName(const std::wstring& path);

std::wstring StripExeExtension(const std::wstring& name);

bool IsDirectXChessClientExecutable(const std::wstring& path);

int PositiveSearchDepth(int depth);

bool TryParseUciOptionLineParts(const std::string& line, std::string& name, std::string& type, std::string& defaultValue);

bool IsKnownAutomatedUciOptionName(const std::string& name);

bool TryParseUciEloRangeLine(const std::string& line, int& minElo, int& maxElo, std::string& eloOptionName);

bool TryParseCustomUciOptionLine(const std::string& line, CustomUciOption& out);

bool ReadPipeAvailable(HANDLE pipe, std::string& out);

bool TryProbeUciEngine(const std::wstring& exePath, std::wstring& displayName, bool& hasEloRange, int& eloMin, int& eloMax, std::string& eloOptionName, bool& hasForceJumpOption, std::vector<CustomUciOption>& allUciOptions, std::vector<CustomUciOption>& customOptions, DWORD timeoutMs = kUciEngineLoadTimeoutMs);

void AddDetectedUciExeMatches(const std::wstring& directory, const std::wstring& currentExe, std::vector<EngineCandidate>& out);

void AddDetectedExePathMatches(const std::wstring& directory, const std::wstring& currentExe, std::vector<std::wstring>& out);

std::vector<std::wstring> FindUciEngineExecutablePaths();

[[maybe_unused]] std::vector<EngineCandidate> FindStockfishExecutables();
