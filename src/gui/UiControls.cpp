#include "gui/UiControls.h"

#include <QtWidgets/QDoubleSpinBox>

QString ToQString(const std::wstring& text)
{
    return QString::fromStdWString(text);
}

QString ToQString(const wchar_t* text)
{
    return text ? QString::fromWCharArray(text) : QString();
}

std::wstring FromQString(const QString& text)
{
    return text.toStdWString();
}

bool UiIsChecked(const QObject* control)
{
    if (const auto* button = qobject_cast<const QAbstractButton*>(control))
        return button->isChecked();
    if (const auto* action = qobject_cast<const QAction*>(control))
        return action->isChecked();
    if (const auto* group = qobject_cast<const QGroupBox*>(control))
        return group->isCheckable() && group->isChecked();
    return false;
}

void UiSetChecked(QObject* control, bool checked)
{
    if (!control)
        return;
    const QSignalBlocker blocker(control);
    if (auto* button = qobject_cast<QAbstractButton*>(control))
    {
        if (button->isChecked() == checked)
            return;
        // An auto-exclusive button cannot be unchecked directly.
        const bool exclusive = button->autoExclusive();
        if (!checked && exclusive)
            button->setAutoExclusive(false);
        button->setChecked(checked);
        if (!checked && exclusive)
            button->setAutoExclusive(true);
        return;
    }
    if (auto* action = qobject_cast<QAction*>(control))
    {
        action->setChecked(checked);
        return;
    }
    if (auto* group = qobject_cast<QGroupBox*>(control))
        group->setChecked(checked);
}

std::wstring UiGetText(const QObject* control)
{
    if (!control)
        return {};
    if (const auto* spin = qobject_cast<const QSpinBox*>(control))
        return std::to_wstring(spin->value());
    if (const auto* spin = qobject_cast<const QDoubleSpinBox*>(control))
        return FromQString(QString::number(spin->value(), 'g', 6));
    if (const auto* edit = qobject_cast<const QLineEdit*>(control))
        return FromQString(edit->text());
    if (const auto* edit = qobject_cast<const QPlainTextEdit*>(control))
        return FromQString(edit->toPlainText());
    if (const auto* combo = qobject_cast<const QComboBox*>(control))
        return FromQString(combo->currentText());
    if (const auto* label = qobject_cast<const QLabel*>(control))
        return FromQString(label->text());
    if (const auto* button = qobject_cast<const QAbstractButton*>(control))
        return FromQString(button->text());
    if (const auto* group = qobject_cast<const QGroupBox*>(control))
        return FromQString(group->title());
    if (const auto* action = qobject_cast<const QAction*>(control))
        return FromQString(action->text());
    return {};
}

void UiSetText(QObject* control, const std::wstring& text)
{
    if (!control)
        return;
    const QSignalBlocker blocker(control);
    const QString value = ToQString(text);
    if (auto* spin = qobject_cast<QSpinBox*>(control))
    {
        bool ok = false;
        const int parsed = value.trimmed().toInt(&ok);
        if (ok)
            spin->setValue(parsed);
        return;
    }
    if (auto* spin = qobject_cast<QDoubleSpinBox*>(control))
    {
        bool ok = false;
        const double parsed = value.trimmed().toDouble(&ok);
        if (ok)
            spin->setValue(parsed);
        return;
    }
    if (auto* edit = qobject_cast<QLineEdit*>(control))
    {
        // Rewriting identical text would reset the caret while typing.
        if (edit->text() != value)
            edit->setText(value);
        return;
    }
    if (auto* edit = qobject_cast<QPlainTextEdit*>(control))
    {
        if (edit->toPlainText() != value)
            edit->setPlainText(value);
        return;
    }
    if (auto* combo = qobject_cast<QComboBox*>(control))
    {
        const int index = combo->findText(value);
        if (index >= 0)
            combo->setCurrentIndex(index);
        return;
    }
    if (auto* label = qobject_cast<QLabel*>(control))
    {
        label->setText(value);
        return;
    }
    if (auto* button = qobject_cast<QAbstractButton*>(control))
    {
        button->setText(value);
        return;
    }
    if (auto* group = qobject_cast<QGroupBox*>(control))
    {
        group->setTitle(value);
        return;
    }
    if (auto* action = qobject_cast<QAction*>(control))
        action->setText(value);
}

void UiSetText(QObject* control, const wchar_t* text)
{
    UiSetText(control, std::wstring(text ? text : L""));
}

bool UiIsEnabled(const QObject* control)
{
    if (const auto* widget = qobject_cast<const QWidget*>(control))
        return widget->isEnabled();
    if (const auto* action = qobject_cast<const QAction*>(control))
        return action->isEnabled();
    return false;
}

void UiSetEnabled(QObject* control, bool enabled)
{
    if (auto* widget = qobject_cast<QWidget*>(control))
    {
        if (widget->isEnabled() != enabled)
            widget->setEnabled(enabled);
        return;
    }
    if (auto* action = qobject_cast<QAction*>(control))
        action->setEnabled(enabled);
}

bool UiIsVisible(const QObject* control)
{
    if (const auto* widget = qobject_cast<const QWidget*>(control))
        return !widget->isHidden();
    if (const auto* action = qobject_cast<const QAction*>(control))
        return action->isVisible();
    return false;
}

void UiSetVisible(QObject* control, bool visible)
{
    if (auto* widget = qobject_cast<QWidget*>(control))
    {
        // isHidden() reflects the explicit flag even before the parent is shown.
        if (widget->isHidden() == visible)
            widget->setVisible(visible);
        return;
    }
    if (auto* action = qobject_cast<QAction*>(control))
        action->setVisible(visible);
}

void UiSetFocus(QObject* control)
{
    if (auto* widget = qobject_cast<QWidget*>(control))
        widget->setFocus(Qt::OtherFocusReason);
}

bool UiHasFocus(const QObject* control)
{
    const auto* widget = qobject_cast<const QWidget*>(control);
    return widget && widget->hasFocus();
}

void UiSetMaxLength(QObject* control, int length)
{
    if (auto* edit = qobject_cast<QLineEdit*>(control))
        edit->setMaxLength(std::max(1, length));
}

void UiSetToolTip(QObject* control, const std::wstring& text)
{
    if (auto* widget = qobject_cast<QWidget*>(control))
        widget->setToolTip(ToQString(text));
    else if (auto* action = qobject_cast<QAction*>(control))
        action->setToolTip(ToQString(text));
}

int UiComboCount(const QObject* combo)
{
    const auto* box = qobject_cast<const QComboBox*>(combo);
    return box ? box->count() : 0;
}

int UiComboIndex(const QObject* combo)
{
    const auto* box = qobject_cast<const QComboBox*>(combo);
    return box ? box->currentIndex() : -1;
}

void UiComboSetIndex(QObject* combo, int index)
{
    auto* box = qobject_cast<QComboBox*>(combo);
    if (!box)
        return;
    const QSignalBlocker blocker(box);
    box->setCurrentIndex(index >= 0 && index < box->count() ? index : -1);
}

void UiComboClear(QObject* combo)
{
    auto* box = qobject_cast<QComboBox*>(combo);
    if (!box)
        return;
    const QSignalBlocker blocker(box);
    box->clear();
}

int UiComboAdd(QObject* combo, const std::wstring& text)
{
    auto* box = qobject_cast<QComboBox*>(combo);
    if (!box)
        return -1;
    const QSignalBlocker blocker(box);
    box->addItem(ToQString(text));
    return box->count() - 1;
}

void UiComboInsert(QObject* combo, int index, const std::wstring& text)
{
    auto* box = qobject_cast<QComboBox*>(combo);
    if (!box)
        return;
    const QSignalBlocker blocker(box);
    box->insertItem(index, ToQString(text));
}

void UiComboRemove(QObject* combo, int index)
{
    auto* box = qobject_cast<QComboBox*>(combo);
    if (!box || index < 0 || index >= box->count())
        return;
    const QSignalBlocker blocker(box);
    box->removeItem(index);
}

std::wstring UiComboItemText(const QObject* combo, int index)
{
    const auto* box = qobject_cast<const QComboBox*>(combo);
    if (!box || index < 0 || index >= box->count())
        return {};
    return FromQString(box->itemText(index));
}
