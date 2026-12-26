#pragma once

// String, file and evaluation-formatting helpers.

#include "Common.h"

int ClampInt(int value, int low, int high);

int EvaluationSign(int value);

int WhiteMateOutcomeSign(bool hasMate, int whiteMate, int whiteScoreCp);

int MateScoreCpForDisplay(bool hasMate, int whiteMate, int whiteScoreCp, int magnitude);

std::wstring FormatMateEvaluationText(int whiteMate, int whiteScoreCp);

std::string WideToUtf8(const std::wstring& value);

std::wstring Utf8ToWide(const std::string& value);

std::string TrimAscii(const std::string& text);

std::string LowerAsciiText(std::string text);

std::string ReadUtf8TextFile(const std::wstring& path);

bool WriteUtf8TextFile(const std::wstring& path, const std::string& text);

std::vector<std::pair<std::string, std::string>> ParseUciConfigText(const std::string& text);

bool IsStockfishErrorLine(const std::string& line);

bool FileExists(const std::wstring& path);

std::wstring DirectoryOf(const std::wstring& path);

std::wstring FileNameOf(const std::wstring& path);
