// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "applicationactionstatepolicy.h"

#include "applicationzoompresets.h"
#include "imageactionavailabilitypolicy.h"

#include <KLocalizedString>

namespace {
using ActionId = kiriview::ApplicationActions::ActionId;

bool activeNavigationActionEnabled(
    const kiriview::ApplicationActions::ApplicationActionStateInput& input)
{
    return input.helpActionsEnabled && input.activeNavigationAvailable
        && input.activeNavigationKnown && input.activeNavigationHasTargets
        && !input.fileDeletionInProgress;
}

bool videoSeekActionEnabled(const kiriview::ApplicationActions::ApplicationActionStateInput& input)
{
    return input.videoMode && input.helpActionsEnabled && input.videoSeekable
        && !input.fileDeletionInProgress;
}

kiriview::ApplicationActions::ApplicationActionState state(bool enabled)
{
    return kiriview::ApplicationActions::ApplicationActionState { .actionEnabled = enabled };
}

struct CheckableStateValues
{
    bool enabled = false;
    bool checked = false;
};

kiriview::ApplicationActions::ApplicationActionState checkableState(CheckableStateValues values)
{
    return kiriview::ApplicationActions::ApplicationActionState {
        .actionEnabled = values.enabled, .checkable = true, .checked = values.checked
    };
}

QString emptyText() { return {}; }
}

namespace kiriview::ApplicationActions {
ApplicationActionState applicationActionState(
    ActionId actionId, const ApplicationActionStateInput& input)
{
    switch (actionId) {
    case ActionId::FileOpenAction:
    case ActionId::HelpShortcutsAction:
        return state(input.helpActionsEnabled);
    case ActionId::FileOpenWithAction:
        return state(input.helpActionsEnabled && input.displayedMediaOpenWithAvailable);
    case ActionId::FileMoveToTrashAction:
    case ActionId::FileDeleteAction:
        return state(input.helpActionsEnabled && input.displayedFileDeletionAvailable);
    case ActionId::GoPreviousArchiveAction:
    case ActionId::GoNextArchiveAction:
        return state(input.containerNavigationActionsEnabled);
    case ActionId::GoPreviousImageAction: {
        ApplicationActionState actionState = state(activeNavigationActionEnabled(input));
        actionState.placementEnabled
            = actionState.actionEnabled && input.canOpenPreviousActiveNavigation;
        return actionState;
    }
    case ActionId::GoNextImageAction: {
        ApplicationActionState actionState = state(activeNavigationActionEnabled(input));
        actionState.placementEnabled
            = actionState.actionEnabled && input.canOpenNextActiveNavigation;
        return actionState;
    }
    case ActionId::GoToPageAction:
        return state(activeNavigationActionEnabled(input) && input.activeNavigationEditable);
    case ActionId::GoFirstImageAction:
        return state(activeNavigationActionEnabled(input) && !input.atKnownFirstActiveNavigation);
    case ActionId::GoLastImageAction:
        return state(activeNavigationActionEnabled(input) && !input.atKnownLastActiveNavigation);
    case ActionId::ViewZoomAction:
        return state(input.readyActionsEnabled && input.zoomInputEditable);
    case ActionId::ViewZoomInAction:
    case ActionId::ViewZoomOutAction:
    case ActionId::ViewZoom50PercentAction:
    case ActionId::ViewZoom100PercentAction:
    case ActionId::ViewZoom200PercentAction:
        return state(input.readyActionsEnabled);
    case ActionId::ViewScanForwardAction:
    case ActionId::ViewScanBackwardAction:
        return state(activeNavigationActionEnabled(input)
            || (!input.videoMode && input.readyActionsEnabled));
    case ActionId::ViewToggleVideoPlaybackAction:
        return state(input.videoMode && input.helpActionsEnabled && !input.fileDeletionInProgress);
    case ActionId::ViewGoToContentStartAction:
        return input.videoMode ? state(videoSeekActionEnabled(input))
                               : state(input.readyActionsEnabled);
    case ActionId::ViewGoToContentEndAction:
        return input.videoMode ? state(videoSeekActionEnabled(input) && input.videoDuration > 0)
                               : state(input.readyActionsEnabled);
    case ActionId::ViewFitAction:
        return checkableState(
            { .enabled = input.readyActionsEnabled, .checked = input.fitModeSelected });
    case ActionId::ViewFitHeightAction:
        return checkableState(
            { .enabled = input.readyActionsEnabled, .checked = input.fitHeightModeSelected });
    case ActionId::ViewFitWidthAction:
        return checkableState(
            { .enabled = input.readyActionsEnabled, .checked = input.fitWidthModeSelected });
    case ActionId::ViewRotateClockwiseAction:
    case ActionId::ViewRotateCounterclockwiseAction:
    case ActionId::ViewFlipHorizontallyAction:
    case ActionId::ViewFlipVerticallyAction:
        return state(input.transformActionsEnabled);
    case ActionId::ViewToggleTwoPageModeAction:
        return checkableState(
            { .enabled = input.twoPageModeActionsEnabled, .checked = input.twoPageModeActive });
    case ActionId::ViewToggleRightToLeftReadingAction:
        return checkableState({ .enabled = input.rightToLeftReadingActionsEnabled,
            .checked = input.rightToLeftReadingActive });
    case ActionId::ViewToggleSolidBackgroundAction:
        return checkableState(
            { .enabled = input.readyActionsEnabled, .checked = input.solidBackgroundEnabled });
    case ActionId::ViewToggleInfoPanelAction:
        return checkableState(
            { .enabled = input.helpActionsEnabled, .checked = input.infoPanelVisible });
    case ActionId::ViewToggleThumbnailPanelAction:
        return checkableState(
            { .enabled = input.helpActionsEnabled, .checked = input.thumbnailPanelVisible });
    case ActionId::WindowFullscreenAction:
        return checkableState({ .enabled = input.helpActionsEnabled, .checked = input.fullscreen });
    case ActionId::OptionsConfigureKeybindingAction:
        return state(true);
    case ActionId::OptionsShowMenubarAction:
        return state(input.showMenubarActionEnabled);
    case ActionId::OpenApplicationMenuAction:
        return state(input.applicationMenuShortcutEnabled);
    case ActionId::FileQuitAction:
        return state(true);
    case ActionId::ActionCount:
        return state(false);
    }

    return state(false);
}

QString applicationActionMenuText(ActionId actionId, const ApplicationActionStateInput& input)
{
    switch (actionId) {
    case ActionId::FileOpenAction:
        return i18nc("@action:inmenu", "&Open");
    case ActionId::FileOpenWithAction:
        return i18nc("@action:inmenu", "Open &With...");
    case ActionId::FileMoveToTrashAction:
        return i18nc("@action:inmenu", "Move to &Trash");
    case ActionId::FileDeleteAction:
        return i18nc("@action:inmenu", "&Delete Permanently");
    case ActionId::GoPreviousArchiveAction:
        return i18nc("@action:inmenu", "Previous &Archive");
    case ActionId::GoNextArchiveAction:
        return i18nc("@action:inmenu", "Ne&xt Archive");
    case ActionId::GoPreviousImageAction:
        return i18nc("@action:inmenu", "&Previous");
    case ActionId::GoNextImageAction:
        return i18nc("@action:inmenu", "&Next");
    case ActionId::GoToPageAction:
        return i18nc("@action:inmenu", "&Go to Page...");
    case ActionId::GoFirstImageAction:
        return input.directMediaNavigationBoundaryActive
            ? i18nc("@action:inmenu", "&First Media Item")
            : i18nc("@action:inmenu", "&First Image");
    case ActionId::GoLastImageAction:
        return input.directMediaNavigationBoundaryActive
            ? i18nc("@action:inmenu", "&Last Media Item")
            : i18nc("@action:inmenu", "&Last Image");
    case ActionId::ViewZoomAction:
        return i18nc("@action:inmenu", "&Zoom...");
    case ActionId::ViewZoomInAction:
        return i18nc("@action:inmenu", "Zoom I&n");
    case ActionId::ViewZoomOutAction:
        return i18nc("@action:inmenu", "Zoom &Out");
    case ActionId::ViewZoom50PercentAction:
    case ActionId::ViewZoom100PercentAction:
    case ActionId::ViewZoom200PercentAction:
        if (const kiriview::ApplicationActions::ZoomPresetDescriptor* preset
            = zoomPresetDescriptorForAction(actionId)) {
            return preset->menuText.toString();
        }

        return emptyText();
    case ActionId::ViewFitAction:
        return i18nc("@action:inmenu", "Fit to &Window");
    case ActionId::ViewFitHeightAction:
        return i18nc("@action:inmenu", "Fit &Height");
    case ActionId::ViewFitWidthAction:
        return i18nc("@action:inmenu", "Fit Wi&dth");
    case ActionId::ViewRotateClockwiseAction:
        return i18nc("@action:inmenu", "Rotate &Clockwise");
    case ActionId::ViewRotateCounterclockwiseAction:
        return i18nc("@action:inmenu", "Rotate Count&erclockwise");
    case ActionId::ViewFlipHorizontallyAction:
        return i18nc("@action:inmenu", "Flip &Horizontally");
    case ActionId::ViewFlipVerticallyAction:
        return i18nc("@action:inmenu", "Flip &Vertically");
    case ActionId::ViewToggleTwoPageModeAction:
        return i18nc("@action:inmenu", "Two-Page &Spread");
    case ActionId::ViewToggleRightToLeftReadingAction:
        return i18nc("@action:inmenu", "&Right-to-Left Reading");
    case ActionId::ViewToggleSolidBackgroundAction:
        return i18nc("@action:inmenu", "So&lid Color Background");
    case ActionId::ViewToggleInfoPanelAction:
        return i18nc("@action:inmenu", "Show &Info Panel");
    case ActionId::ViewToggleThumbnailPanelAction:
        return i18nc("@action:inmenu", "Show Thu&mbnail Panel");
    case ActionId::ViewToggleVideoPlaybackAction:
        return i18nc("@action:inmenu", "&Play/Pause");
    case ActionId::WindowFullscreenAction:
        return i18nc("@action:inmenu", "F&ullscreen");
    case ActionId::HelpShortcutsAction:
        return i18nc("@action:inmenu", "&Keyboard Shortcuts");
    case ActionId::OptionsConfigureKeybindingAction:
        return i18nc("@action:inmenu", "&Configure Shortcuts...");
    case ActionId::OptionsShowMenubarAction:
        return i18nc("@action:inmenu", "Show Menu&bar");
    case ActionId::FileQuitAction:
        return i18nc("@action:inmenu", "&Quit");
    default:
        return emptyText();
    }
}

QString applicationActionToolbarText(ActionId actionId)
{
    switch (actionId) {
    case ActionId::ViewToggleTwoPageModeAction:
        return i18nc("@action:button", "Two-Page &Spread");
    case ActionId::ViewToggleRightToLeftReadingAction:
        return i18nc("@action:button", "&Right-to-Left");
    default:
        return emptyText();
    }
}

QString applicationActionToolbarTooltipText(ActionId actionId)
{
    switch (actionId) {
    case ActionId::ViewToggleTwoPageModeAction:
        return i18nc("@action", "Two-Page Spread");
    case ActionId::ViewToggleRightToLeftReadingAction:
        return i18nc("@action", "Right-to-Left Reading");
    default:
        return emptyText();
    }
}

bool applicationShortcutsEnabledForScope(
    const ApplicationActionStateInput& input, ImageShortcutScope scope)
{
    const ImageActionAvailabilityProjection projection {
        input.readyActionsEnabled,
        input.transformActionsEnabled,
        input.twoPageModeActionsEnabled,
        input.rightToLeftReadingActionsEnabled,
        input.rightToLeftReadingActive,
        input.twoPageModeActive,
        input.helpActionsEnabled,
        input.viewerShortcutsEnabled,
        input.readyShortcutsEnabled,
        input.readyViewerShortcutsEnabled,
        input.twoPageViewerShortcutsEnabled,
        input.collectionReadingShortcutsEnabled,
        input.collectionReadingViewerShortcutsEnabled,
        input.transformShortcutsEnabled,
        input.transformViewerShortcutsEnabled,
        input.pannableShortcutsEnabled,
        input.pannableViewerShortcutsEnabled,
        input.containerNavigationActionsEnabled,
        input.containerViewerShortcutsEnabled,
    };

    return activeMediaShortcutsEnabledForScope(
        ActiveMediaShortcutAvailabilityInput {
            projection,
            input.videoMode,
            input.activeNavigationActionsAvailable,
            input.videoFileDeletionInProgress,
        },
        scope);
}
}
