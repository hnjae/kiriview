// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_APPLICATIONSHORTCUTPOLICY_H
#define KIRIVIEW_APPLICATIONSHORTCUTPOLICY_H

#include "application/applicationactionstatepolicy.h"
#include "application/applicationtypes.h"
#include "application/imageactionavailabilitypolicy.h"
#include "application/kiriviewapplicationactions.h"

#include <QKeySequence>
#include <QList>
#include <QString>
#include <QStringList>
#include <QtGlobal>
#include <optional>

namespace kiriview::ApplicationActions {
inline constexpr qsizetype maximumViewerLocalShortcutCount = 4;
inline constexpr qsizetype maximumViewerLocalShortcutInputEntryCount = 16;

struct ApplicationShortcutRoute
{
    QList<ActionId> actionIds;
    ApplicationShortcutActivationScope activationScope
        = ApplicationShortcutActivationScope::ProgramWide;
    ImageShortcutScope shortcutScope = ImageShortcutScope::HelpShortcutScope;
};

enum class FixedShortcutDispatchKind {
    None,
    HorizontalArrow,
    SinglePageArrow,
    VerticalPan,
    VideoSeek,
    CancelToolbarTextInput,
    CloseInfoPanel,
    ExitFullscreen,
};

struct FixedShortcutDispatchInput
{
    bool focusApplicable = true;
    bool videoMode = false;
    bool helpActionsEnabled = false;
    bool textInputFocused = false;
    bool thumbnailFocused = false;
    bool infoPanelVisible = false;
    bool fullscreen = false;
    bool viewerShortcutsEnabled = false;
    bool readyViewerShortcutsEnabled = false;
    bool videoFileDeletionInProgress = false;
    bool activeNavigationActionsAvailable = false;
    bool twoPageViewerShortcutsEnabled = false;
    bool pannableViewerShortcutsEnabled = false;
};

struct FixedShortcutDispatchOutcome
{
    FixedShortcutDispatchKind kind = FixedShortcutDispatchKind::None;
    bool previousOrUp = false;
    qint64 videoSeekDeltaMilliseconds = 0;
};

enum class GenericShortcutDispatchKind {
    None,
    TriggerAction,
    UnsupportedVideoAction,
    UnsupportedImageAction,
};

struct GenericShortcutBinding
{
    ActionId actionId = ActionId::ActionCount;
    std::optional<ImageShortcutScope> shortcutScope = std::nullopt;
    QList<QKeySequence> shortcuts;
    bool actionEnabled = false;
    ApplicationShortcutActivationScope activationScope
        = ApplicationShortcutActivationScope::ProgramWide;
};

struct GenericShortcutDispatchInput
{
    bool focusApplicable = true;
    ApplicationActionStateInput actionState;
    QList<GenericShortcutBinding> bindings;
};

struct GenericShortcutDispatchOutcome
{
    GenericShortcutDispatchKind kind = GenericShortcutDispatchKind::None;
    ActionId actionId = ActionId::ActionCount;
};

QKeySequence menuShortcut(const QList<QKeySequence>& shortcuts);
QList<QKeySequence> sanitizeProgramWideShortcuts(const QList<QKeySequence>& shortcuts);
std::optional<QList<QKeySequence>> admitViewerLocalShortcuts(const QList<QKeySequence>& shortcuts);
std::optional<QList<QKeySequence>> admitViewerLocalShortcutTexts(const QStringList& portableTexts);
QString recordedShortcutText(QKeyCombination combination);
const QList<ApplicationShortcutRoute>& shortcutRoutes();
FixedShortcutDispatchOutcome fixedShortcutDispatchOutcome(
    FixedShortcutDispatchInput input, const QKeySequence& shortcut);
bool genericShortcutBindingEnabled(
    const ApplicationActionStateInput& actionState, const GenericShortcutBinding& binding);
GenericShortcutDispatchOutcome genericShortcutDispatchOutcome(
    const GenericShortcutDispatchInput& input, const QKeySequence& shortcut);
bool videoActionUnsupported(ActionId actionId);
bool imageActionUnsupported(ActionId actionId);
}

#endif
