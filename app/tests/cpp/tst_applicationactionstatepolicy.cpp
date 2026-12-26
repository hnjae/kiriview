// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "application/applicationactionstatepolicy.h"

#include <QObject>
#include <QTest>

namespace {
using ActionId = kiriview::ApplicationActions::ActionId;

kiriview::ApplicationActions::ApplicationActionStateInput readyImageInput()
{
    kiriview::ApplicationActions::ApplicationActionStateInput input;
    input.helpActionsEnabled = true;
    input.readyActionsEnabled = true;
    input.zoomInputEditable = true;
    input.transformActionsEnabled = true;
    input.twoPageModeActionsEnabled = true;
    input.rightToLeftReadingActionsEnabled = true;
    input.containerNavigationActionsEnabled = true;
    input.displayedMediaOpenWithAvailable = true;
    input.displayedFileDeletionAvailable = true;
    input.activeNavigationAvailable = true;
    input.activeNavigationKnown = true;
    input.activeNavigationHasTargets = true;
    input.activeNavigationEditable = true;
    input.canOpenPreviousActiveNavigation = true;
    input.canOpenNextActiveNavigation = true;
    return input;
}

kiriview::ApplicationActions::ApplicationActionState stateFor(
    ActionId actionId, const kiriview::ApplicationActions::ApplicationActionStateInput& input)
{
    return kiriview::ApplicationActions::applicationActionState(actionId, input);
}
}

class TestApplicationActionStatePolicy : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void visiblePreviousNextPlacementsDisableAtBoundaries();
    void firstLastActionsDisableAtKnownBoundaries();
    void goToPageRequiresEditableActiveNavigation();
    void zoomRequiresEditableZoomInput();
    void sharedActionEnabledStateUsesRuntimeGates();
    void videoPlaybackActionUsesVideoModeGates();
    void contentBoundaryActionsUseImageAndVideoGates();
    void scanActionsNeedReadyImageOrKnownNavigation();
    void disabledStableActionsKeepPlacement();
    void checkedStateComesFromRuntimeInputs();
};

void TestApplicationActionStatePolicy::visiblePreviousNextPlacementsDisableAtBoundaries()
{
    auto input = readyImageInput();
    input.canOpenPreviousActiveNavigation = false;
    input.canOpenNextActiveNavigation = true;

    const kiriview::ApplicationActions::ApplicationActionState previousState
        = stateFor(ActionId::GoPreviousImageAction, input);
    const kiriview::ApplicationActions::ApplicationActionState nextState
        = stateFor(ActionId::GoNextImageAction, input);

    QVERIFY(previousState.actionEnabled);
    QVERIFY(!previousState.placementEnabled);
    QVERIFY(nextState.actionEnabled);
    QVERIFY(nextState.placementEnabled);

    input.activeNavigationKnown = false;
    QCOMPARE(stateFor(ActionId::GoPreviousImageAction, input).actionEnabled, false);
    QCOMPARE(stateFor(ActionId::GoPreviousImageAction, input).placementEnabled, false);
}

void TestApplicationActionStatePolicy::firstLastActionsDisableAtKnownBoundaries()
{
    auto input = readyImageInput();

    QVERIFY(stateFor(ActionId::GoFirstImageAction, input).actionEnabled);
    QVERIFY(stateFor(ActionId::GoLastImageAction, input).actionEnabled);

    input.atKnownFirstActiveNavigation = true;
    input.canOpenPreviousActiveNavigation = false;
    QVERIFY(!stateFor(ActionId::GoFirstImageAction, input).actionEnabled);
    QVERIFY(stateFor(ActionId::GoLastImageAction, input).actionEnabled);
    QVERIFY(stateFor(ActionId::GoPreviousImageAction, input).actionEnabled);
    QVERIFY(!stateFor(ActionId::GoPreviousImageAction, input).placementEnabled);

    input.atKnownFirstActiveNavigation = false;
    input.atKnownLastActiveNavigation = true;
    input.canOpenPreviousActiveNavigation = true;
    input.canOpenNextActiveNavigation = false;
    QVERIFY(stateFor(ActionId::GoFirstImageAction, input).actionEnabled);
    QVERIFY(!stateFor(ActionId::GoLastImageAction, input).actionEnabled);
    QVERIFY(stateFor(ActionId::GoNextImageAction, input).actionEnabled);
    QVERIFY(!stateFor(ActionId::GoNextImageAction, input).placementEnabled);

    input.atKnownFirstActiveNavigation = true;
    input.canOpenPreviousActiveNavigation = false;
    QVERIFY(!stateFor(ActionId::GoFirstImageAction, input).actionEnabled);
    QVERIFY(!stateFor(ActionId::GoLastImageAction, input).actionEnabled);
    QVERIFY(stateFor(ActionId::GoPreviousImageAction, input).actionEnabled);
    QVERIFY(stateFor(ActionId::GoNextImageAction, input).actionEnabled);

    input.activeNavigationKnown = false;
    input.atKnownFirstActiveNavigation = false;
    input.atKnownLastActiveNavigation = false;
    QVERIFY(!stateFor(ActionId::GoFirstImageAction, input).actionEnabled);
    QVERIFY(!stateFor(ActionId::GoLastImageAction, input).actionEnabled);
}

void TestApplicationActionStatePolicy::goToPageRequiresEditableActiveNavigation()
{
    auto input = readyImageInput();

    QVERIFY(stateFor(ActionId::GoToPageAction, input).actionEnabled);

    input.activeNavigationEditable = false;
    QVERIFY(!stateFor(ActionId::GoToPageAction, input).actionEnabled);

    input.activeNavigationEditable = true;
    input.activeNavigationKnown = false;
    QVERIFY(!stateFor(ActionId::GoToPageAction, input).actionEnabled);
}

void TestApplicationActionStatePolicy::zoomRequiresEditableZoomInput()
{
    auto input = readyImageInput();

    QVERIFY(stateFor(ActionId::ViewZoomAction, input).actionEnabled);

    input.zoomInputEditable = false;
    QVERIFY(!stateFor(ActionId::ViewZoomAction, input).actionEnabled);

    input.zoomInputEditable = true;
    input.readyActionsEnabled = false;
    QVERIFY(!stateFor(ActionId::ViewZoomAction, input).actionEnabled);
}

void TestApplicationActionStatePolicy::sharedActionEnabledStateUsesRuntimeGates()
{
    auto input = readyImageInput();

    QVERIFY(stateFor(ActionId::FileOpenAction, input).actionEnabled);
    QVERIFY(stateFor(ActionId::FileOpenWithAction, input).actionEnabled);
    QVERIFY(stateFor(ActionId::FileMoveToTrashAction, input).actionEnabled);
    QVERIFY(stateFor(ActionId::ViewZoomInAction, input).actionEnabled);
    QVERIFY(stateFor(ActionId::ViewRotateClockwiseAction, input).actionEnabled);
    QVERIFY(stateFor(ActionId::ViewFlipHorizontallyAction, input).actionEnabled);
    QVERIFY(stateFor(ActionId::ViewFlipVerticallyAction, input).actionEnabled);
    QVERIFY(stateFor(ActionId::ViewToggleSolidBackgroundAction, input).actionEnabled);
    QVERIFY(!stateFor(ActionId::ViewFlipHorizontallyAction, input).checkable);
    QVERIFY(!stateFor(ActionId::ViewFlipVerticallyAction, input).checkable);
    QVERIFY(stateFor(ActionId::ViewToggleSolidBackgroundAction, input).checkable);
    QVERIFY(stateFor(ActionId::GoPreviousArchiveAction, input).actionEnabled);

    input.helpActionsEnabled = false;
    QVERIFY(!stateFor(ActionId::FileOpenAction, input).actionEnabled);
    QVERIFY(!stateFor(ActionId::FileOpenWithAction, input).actionEnabled);
    QVERIFY(!stateFor(ActionId::GoPreviousImageAction, input).actionEnabled);

    input.transformActionsEnabled = false;
    QVERIFY(!stateFor(ActionId::ViewRotateClockwiseAction, input).actionEnabled);
    QVERIFY(!stateFor(ActionId::ViewFlipHorizontallyAction, input).actionEnabled);
    QVERIFY(!stateFor(ActionId::ViewFlipVerticallyAction, input).actionEnabled);

    input.readyActionsEnabled = false;
    QVERIFY(!stateFor(ActionId::ViewToggleSolidBackgroundAction, input).actionEnabled);
}

void TestApplicationActionStatePolicy::videoPlaybackActionUsesVideoModeGates()
{
    auto input = readyImageInput();

    QVERIFY(!stateFor(ActionId::ViewToggleVideoPlaybackAction, input).actionEnabled);

    input.videoMode = true;
    QVERIFY(stateFor(ActionId::ViewToggleVideoPlaybackAction, input).actionEnabled);

    input.fileDeletionInProgress = true;
    QVERIFY(!stateFor(ActionId::ViewToggleVideoPlaybackAction, input).actionEnabled);

    input.fileDeletionInProgress = false;
    input.helpActionsEnabled = false;
    QVERIFY(!stateFor(ActionId::ViewToggleVideoPlaybackAction, input).actionEnabled);
}

void TestApplicationActionStatePolicy::contentBoundaryActionsUseImageAndVideoGates()
{
    auto input = readyImageInput();

    QVERIFY(stateFor(ActionId::ViewGoToContentStartAction, input).actionEnabled);
    QVERIFY(stateFor(ActionId::ViewGoToContentEndAction, input).actionEnabled);

    input.readyActionsEnabled = false;
    QVERIFY(!stateFor(ActionId::ViewGoToContentStartAction, input).actionEnabled);
    QVERIFY(!stateFor(ActionId::ViewGoToContentEndAction, input).actionEnabled);

    input = readyImageInput();
    input.videoMode = true;
    input.readyActionsEnabled = false;
    input.videoSeekable = true;
    input.videoDuration = 120000;
    QVERIFY(stateFor(ActionId::ViewGoToContentStartAction, input).actionEnabled);
    QVERIFY(stateFor(ActionId::ViewGoToContentEndAction, input).actionEnabled);

    input.videoDuration = 0;
    QVERIFY(stateFor(ActionId::ViewGoToContentStartAction, input).actionEnabled);
    QVERIFY(!stateFor(ActionId::ViewGoToContentEndAction, input).actionEnabled);

    input.videoSeekable = false;
    input.videoDuration = 120000;
    QVERIFY(!stateFor(ActionId::ViewGoToContentStartAction, input).actionEnabled);
    QVERIFY(!stateFor(ActionId::ViewGoToContentEndAction, input).actionEnabled);

    input.videoSeekable = true;
    input.fileDeletionInProgress = true;
    QVERIFY(!stateFor(ActionId::ViewGoToContentStartAction, input).actionEnabled);
    QVERIFY(!stateFor(ActionId::ViewGoToContentEndAction, input).actionEnabled);
}

void TestApplicationActionStatePolicy::scanActionsNeedReadyImageOrKnownNavigation()
{
    for (const ActionId actionId :
        { ActionId::ViewScanForwardAction, ActionId::ViewScanBackwardAction }) {
        auto input = readyImageInput();
        input.activeNavigationKnown = false;
        QVERIFY(stateFor(actionId, input).actionEnabled);

        input.readyActionsEnabled = false;
        QVERIFY(!stateFor(actionId, input).actionEnabled);

        input = readyImageInput();
        input.readyActionsEnabled = false;
        QVERIFY(stateFor(actionId, input).actionEnabled);

        input.fileDeletionInProgress = true;
        QVERIFY(!stateFor(actionId, input).actionEnabled);
    }
}

void TestApplicationActionStatePolicy::disabledStableActionsKeepPlacement()
{
    auto input = readyImageInput();
    input.helpActionsEnabled = false;
    input.readyActionsEnabled = false;
    input.twoPageModeActionsEnabled = false;
    input.rightToLeftReadingActionsEnabled = false;

    const kiriview::ApplicationActions::ApplicationActionState rightToLeftState
        = stateFor(ActionId::ViewToggleRightToLeftReadingAction, input);
    const kiriview::ApplicationActions::ApplicationActionState twoPageState
        = stateFor(ActionId::ViewToggleTwoPageModeAction, input);
    const kiriview::ApplicationActions::ApplicationActionState openState
        = stateFor(ActionId::FileOpenAction, input);

    QVERIFY(!rightToLeftState.actionEnabled);
    QVERIFY(rightToLeftState.placementEnabled);
    QVERIFY(!twoPageState.actionEnabled);
    QVERIFY(twoPageState.placementEnabled);
    QVERIFY(!openState.actionEnabled);
    QVERIFY(openState.placementEnabled);
}

void TestApplicationActionStatePolicy::checkedStateComesFromRuntimeInputs()
{
    auto input = readyImageInput();
    input.fitModeSelected = true;
    input.twoPageModeActive = true;
    input.rightToLeftReadingActive = true;
    input.infoPanelVisible = true;
    input.solidBackgroundEnabled = true;
    input.fullscreen = true;

    QCOMPARE(stateFor(ActionId::ViewFitAction, input).checked, true);
    QCOMPARE(stateFor(ActionId::ViewFitHeightAction, input).checked, false);
    QCOMPARE(stateFor(ActionId::ViewToggleTwoPageModeAction, input).checked, true);
    QCOMPARE(stateFor(ActionId::ViewToggleRightToLeftReadingAction, input).checked, true);
    QCOMPARE(stateFor(ActionId::ViewToggleSolidBackgroundAction, input).checked, true);
    QCOMPARE(stateFor(ActionId::ViewToggleInfoPanelAction, input).checked, true);
    QCOMPARE(stateFor(ActionId::WindowFullscreenAction, input).checked, true);
}

QTEST_GUILESS_MAIN(TestApplicationActionStatePolicy)

#include "tst_applicationactionstatepolicy.moc"
