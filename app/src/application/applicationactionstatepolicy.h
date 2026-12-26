// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_APPLICATIONACTIONSTATEPOLICY_H
#define KIRIVIEW_APPLICATIONACTIONSTATEPOLICY_H

#include "application/applicationtypes.h"

#include <QString>
#include <QtGlobal>

namespace kiriview::ApplicationActions {
struct ApplicationActionStateInput
{
    quint64 uiGateRevision = 0;
    bool helpActionsEnabled = false;
    bool readyActionsEnabled = false;
    bool zoomInputEditable = false;
    bool transformActionsEnabled = false;
    bool twoPageModeActionsEnabled = false;
    bool rightToLeftReadingActionsEnabled = false;
    bool containerNavigationActionsEnabled = false;
    bool displayedMediaOpenWithAvailable = false;
    bool displayedFileDeletionAvailable = false;
    bool fileDeletionInProgress = false;
    bool activeNavigationAvailable = false;
    bool activeNavigationKnown = false;
    bool activeNavigationHasTargets = false;
    bool activeNavigationEditable = false;
    bool canOpenPreviousActiveNavigation = false;
    bool canOpenNextActiveNavigation = false;
    bool atKnownFirstActiveNavigation = false;
    bool atKnownLastActiveNavigation = false;
    bool fitModeSelected = false;
    bool fitHeightModeSelected = false;
    bool fitWidthModeSelected = false;
    bool twoPageModeActive = false;
    bool rightToLeftReadingActive = false;
    bool textInputFocused = false;
    bool keyboardControlFocused = false;
    bool thumbnailFocused = false;
    bool infoPanelVisible = false;
    bool solidBackgroundEnabled = false;
    bool thumbnailPanelVisible = false;
    bool fullscreen = false;
    bool applicationMenuShortcutEnabled = false;
    bool showMenubarActionEnabled = true;
    bool directMediaNavigationBoundaryActive = false;
    bool viewerShortcutsEnabled = false;
    bool readyShortcutsEnabled = false;
    bool readyViewerShortcutsEnabled = false;
    bool twoPageViewerShortcutsEnabled = false;
    bool collectionReadingShortcutsEnabled = false;
    bool collectionReadingViewerShortcutsEnabled = false;
    bool transformShortcutsEnabled = false;
    bool transformViewerShortcutsEnabled = false;
    bool pannableShortcutsEnabled = false;
    bool pannableViewerShortcutsEnabled = false;
    bool containerViewerShortcutsEnabled = false;
    bool activeNavigationActionsAvailable = false;
    bool videoMode = false;
    bool videoFileDeletionInProgress = false;
    bool videoSeekable = false;
    qint64 videoDuration = 0;
};

struct ApplicationActionState
{
    bool actionEnabled = true;
    bool placementEnabled = true;
    bool checkable = false;
    bool checked = false;
};

ApplicationActionState applicationActionState(
    ActionId actionId, const ApplicationActionStateInput& input);
QString applicationActionMenuText(ActionId actionId, const ApplicationActionStateInput& input);
QString applicationActionToolbarText(ActionId actionId);
QString applicationActionToolbarTooltipText(ActionId actionId);
bool applicationShortcutsEnabledForScope(
    const ApplicationActionStateInput& input, ImageShortcutScope scope);
}

#endif
