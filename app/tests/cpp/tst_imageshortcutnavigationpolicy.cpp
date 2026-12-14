// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "navigation/imageshortcutnavigationpolicy.h"

#include <QObject>
#include <QTest>

namespace {
using Policy = kiriview::ImageShortcutNavigationPolicy;
using HorizontalAction = kiriview::ImageShortcutNavigationPolicy::HorizontalArrowAction;
using ScanAction = kiriview::ImageShortcutNavigationPolicy::ScanAction;
using SinglePageAction = kiriview::ImageShortcutNavigationPolicy::SinglePageArrowAction;
}

class TestImageShortcutNavigationPolicy : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void horizontalArrowsPanBeforeNavigating();
    void horizontalNavigationFollowsReadingDirection();
    void singlePageArrowsFollowReadingDirection();
    void scanForwardFallsThroughToNextImageOnlyAtViewportEnd();
    void scanBackwardSelectsBoundaryPageOrPreviousImage();
};

void TestImageShortcutNavigationPolicy::horizontalArrowsPanBeforeNavigating()
{
    Policy policy;

    QCOMPARE(
        policy.horizontalArrowAction(
            { .leftArrow = true, .horizontallyPannable = true, .rightToLeftReadingActive = false }),
        HorizontalAction::PanLeft);
    QCOMPARE(
        policy.horizontalArrowAction(
            { .leftArrow = false, .horizontallyPannable = true, .rightToLeftReadingActive = true }),
        HorizontalAction::PanRight);
}

void TestImageShortcutNavigationPolicy::horizontalNavigationFollowsReadingDirection()
{
    Policy policy;

    QCOMPARE(policy.horizontalArrowAction({ .leftArrow = true,
                 .horizontallyPannable = false,
                 .rightToLeftReadingActive = false }),
        HorizontalAction::RequestPreviousActiveNavigation);
    QCOMPARE(policy.horizontalArrowAction({ .leftArrow = false,
                 .horizontallyPannable = false,
                 .rightToLeftReadingActive = false }),
        HorizontalAction::RequestNextActiveNavigation);
    QCOMPARE(
        policy.horizontalArrowAction(
            { .leftArrow = true, .horizontallyPannable = false, .rightToLeftReadingActive = true }),
        HorizontalAction::RequestNextActiveNavigation);
    QCOMPARE(policy.horizontalArrowAction({ .leftArrow = false,
                 .horizontallyPannable = false,
                 .rightToLeftReadingActive = true }),
        HorizontalAction::RequestPreviousActiveNavigation);
}

void TestImageShortcutNavigationPolicy::singlePageArrowsFollowReadingDirection()
{
    Policy policy;

    QCOMPARE(policy.singlePageArrowAction({ .leftArrow = true, .rightToLeftReadingActive = false }),
        SinglePageAction::OpenPreviousSinglePage);
    QCOMPARE(
        policy.singlePageArrowAction({ .leftArrow = false, .rightToLeftReadingActive = false }),
        SinglePageAction::OpenNextSinglePage);
    QCOMPARE(policy.singlePageArrowAction({ .leftArrow = true, .rightToLeftReadingActive = true }),
        SinglePageAction::OpenNextSinglePage);
    QCOMPARE(policy.singlePageArrowAction({ .leftArrow = false, .rightToLeftReadingActive = true }),
        SinglePageAction::OpenPreviousSinglePage);
}

void TestImageShortcutNavigationPolicy::scanForwardFallsThroughToNextImageOnlyAtViewportEnd()
{
    Policy policy;

    QCOMPARE(policy.scanForwardAction({ .imagePannable = false, .viewportMoved = false }),
        ScanAction::RequestNextActiveNavigationFromScan);
    QCOMPARE(policy.scanForwardAction({ .imagePannable = true, .viewportMoved = true }),
        ScanAction::NoScanAction);
    QCOMPARE(policy.scanForwardAction({ .imagePannable = true, .viewportMoved = false }),
        ScanAction::RequestNextActiveNavigationFromScan);
}

void TestImageShortcutNavigationPolicy::scanBackwardSelectsBoundaryPageOrPreviousImage()
{
    Policy policy;

    QCOMPARE(policy.scanBackwardAction({ .imagePannable = false,
                 .viewportMoved = false,
                 .imageDocumentPageNavigationActive = false,
                 .atKnownFirstActiveNavigation = false,
                 .canOpenPreviousActiveNavigation = true }),
        ScanAction::RequestPreviousActiveNavigationFromScan);
    QCOMPARE(policy.scanBackwardAction({ .imagePannable = true,
                 .viewportMoved = true,
                 .imageDocumentPageNavigationActive = true,
                 .atKnownFirstActiveNavigation = false,
                 .canOpenPreviousActiveNavigation = true }),
        ScanAction::NoScanAction);
    QCOMPARE(policy.scanBackwardAction({ .imagePannable = true,
                 .viewportMoved = false,
                 .imageDocumentPageNavigationActive = true,
                 .atKnownFirstActiveNavigation = true,
                 .canOpenPreviousActiveNavigation = false }),
        ScanAction::ShowFirstImageBoundary);
    QCOMPARE(policy.scanBackwardAction({ .imagePannable = true,
                 .viewportMoved = false,
                 .imageDocumentPageNavigationActive = true,
                 .atKnownFirstActiveNavigation = false,
                 .canOpenPreviousActiveNavigation = true }),
        ScanAction::OpenPreviousPageFromFinalScanStart);
    QCOMPARE(policy.scanBackwardAction({ .imagePannable = true,
                 .viewportMoved = false,
                 .imageDocumentPageNavigationActive = false,
                 .atKnownFirstActiveNavigation = false,
                 .canOpenPreviousActiveNavigation = true }),
        ScanAction::RequestPreviousActiveNavigationFromScan);
}

QTEST_GUILESS_MAIN(TestImageShortcutNavigationPolicy)

#include "tst_imageshortcutnavigationpolicy.moc"
