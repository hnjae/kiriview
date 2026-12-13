// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_APPLICATION_IMAGEACTIONAVAILABILITYPOLICY_H
#define KIRIVIEW_APPLICATION_IMAGEACTIONAVAILABILITYPOLICY_H

#include "application/applicationtypes.h"

namespace kiriview::ApplicationActions {
struct VideoShortcutAvailabilityInput
{
    bool videoMode = false;
    bool helpShortcutsEnabled = false;
    bool viewerShortcutsEnabled = false;
    bool fileDeletionInProgress = false;
    bool directMediaNavigationActive = false;
    bool imageReadyViewerShortcutsEnabled = false;
};
}

struct ImageActionAvailabilityInput
{
    bool imageReady = false;
    bool fileDeletionInProgress = false;
    bool helpDialogOpen = false;
    bool textInputFocused = false;
    bool imagePannable = false;
    bool containerNavigationAvailable = false;
    bool twoPageModeEnabled = false;
    bool twoPageModeAvailable = false;
    bool rightToLeftReadingEnabled = false;
    bool rightToLeftReadingAvailable = false;
};

struct ImageActionAvailabilityProjection
{
    bool canUseReadyActions = false;
    bool canUseTransformActions = false;
    bool canUseTwoPageModeActions = false;
    bool canUseRightToLeftReadingActions = false;
    bool rightToLeftReadingActive = false;
    bool twoPageModeActive = false;
    bool helpShortcutsEnabled = false;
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
    bool containerShortcutsEnabled = false;
    bool containerViewerShortcutsEnabled = false;
};

struct ActiveMediaShortcutAvailabilityInput
{
    ImageActionAvailabilityProjection imageProjection;
    bool videoMode = false;
    bool activeNavigationActionsAvailable = false;
    bool videoFileDeletionInProgress = false;
};

ImageActionAvailabilityProjection imageActionAvailabilityProjection(
    ImageActionAvailabilityInput input);
bool imageActionAvailabilityShortcutsEnabledForScope(
    const ImageActionAvailabilityProjection& projection,
    kiriview::ApplicationActions::ImageShortcutScope scope);
bool activeMediaShortcutsEnabledForScope(const ActiveMediaShortcutAvailabilityInput& input,
    kiriview::ApplicationActions::ImageShortcutScope scope);

namespace kiriview::ApplicationActions {
bool videoShortcutsEnabledForScope(VideoShortcutAvailabilityInput input, ImageShortcutScope scope);
bool mediaHorizontalArrowShortcutsEnabled(VideoShortcutAvailabilityInput input);
}

#endif
