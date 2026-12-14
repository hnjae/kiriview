// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "imageshortcutnavigationpolicy.h"

namespace kiriview {
ImageShortcutNavigationPolicy::HorizontalArrowAction
ImageShortcutNavigationPolicy::horizontalArrowAction(HorizontalArrowShortcutInput input) const
{
    if (input.horizontallyPannable) {
        return input.leftArrow ? HorizontalArrowAction::PanLeft : HorizontalArrowAction::PanRight;
    }

    if (input.leftArrow == input.rightToLeftReadingActive) {
        return HorizontalArrowAction::RequestNextActiveNavigation;
    }

    return HorizontalArrowAction::RequestPreviousActiveNavigation;
}

ImageShortcutNavigationPolicy::SinglePageArrowAction
ImageShortcutNavigationPolicy::singlePageArrowAction(SinglePageArrowShortcutInput input) const
{
    if (input.leftArrow == input.rightToLeftReadingActive) {
        return SinglePageArrowAction::OpenNextSinglePage;
    }

    return SinglePageArrowAction::OpenPreviousSinglePage;
}

ImageShortcutNavigationPolicy::ScanAction ImageShortcutNavigationPolicy::scanForwardAction(
    ScanForwardShortcutInput input) const
{
    if (input.imagePannable && input.viewportMoved) {
        return ScanAction::NoScanAction;
    }

    return ScanAction::RequestNextActiveNavigationFromScan;
}

ImageShortcutNavigationPolicy::ScanAction ImageShortcutNavigationPolicy::scanBackwardAction(
    ScanBackwardShortcutInput input) const
{
    if (!input.imagePannable) {
        return ScanAction::RequestPreviousActiveNavigationFromScan;
    }

    if (input.viewportMoved) {
        return ScanAction::NoScanAction;
    }

    if (input.imageDocumentPageNavigationActive && input.atKnownFirstActiveNavigation) {
        return ScanAction::ShowFirstImageBoundary;
    }

    if (input.imageDocumentPageNavigationActive && input.canOpenPreviousActiveNavigation) {
        return ScanAction::OpenPreviousPageFromFinalScanStart;
    }

    return ScanAction::RequestPreviousActiveNavigationFromScan;
}
}
