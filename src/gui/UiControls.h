#pragma once

// Small, type-tolerant helpers for reading and writing Qt controls.
//
// The engine/game code stores its controls as plain QWidget* (or QObject* for
// actions) handles and talks to them through these functions, the same way it
// used to talk to Win32 child windows. Every setter blocks the control's
// signals, so a programmatic update never looks like a user edit.

#include "Common.h"

// What a control reports back to ChessApp::OnControlCommand.
enum class UiEvent
{
    Clicked,    // button / check box / radio pressed by the user
    Changed,    // user changed a value (spin box committed, text edited)
    Committed,  // editing finished (focus left the field or Enter pressed)
    Selected,   // user picked a combo box entry
};

QString ToQString(const std::wstring& text);
QString ToQString(const wchar_t* text);
std::wstring FromQString(const QString& text);

bool UiIsChecked(const QObject* control);
void UiSetChecked(QObject* control, bool checked);

std::wstring UiGetText(const QObject* control);
void UiSetText(QObject* control, const std::wstring& text);
void UiSetText(QObject* control, const wchar_t* text);

bool UiIsEnabled(const QObject* control);
void UiSetEnabled(QObject* control, bool enabled);
bool UiIsVisible(const QObject* control);
void UiSetVisible(QObject* control, bool visible);
void UiSetFocus(QObject* control);
bool UiHasFocus(const QObject* control);
void UiSetMaxLength(QObject* control, int length);
void UiSetToolTip(QObject* control, const std::wstring& text);

int UiComboCount(const QObject* combo);
int UiComboIndex(const QObject* combo);
void UiComboSetIndex(QObject* combo, int index);
void UiComboClear(QObject* combo);
int UiComboAdd(QObject* combo, const std::wstring& text);
void UiComboInsert(QObject* combo, int index, const std::wstring& text);
void UiComboRemove(QObject* combo, int index);
std::wstring UiComboItemText(const QObject* combo, int index);
