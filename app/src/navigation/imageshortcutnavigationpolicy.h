// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_IMAGESHORTCUTNAVIGATIONPOLICY_H
#define KIRIVIEW_IMAGESHORTCUTNAVIGATIONPOLICY_H

namespace kiriview {

struct HorizontalArrowShortcutInput
{
    bool leftArrow = false;
    bool horizontallyPannable = false;
    bool rightToLeftReadingActive = false;
};

struct SinglePageArrowShortcutInput
{
    bool leftArrow = false;
    bool rightToLeftReadingActive = false;
};

struct ScanForwardShortcutInput
{
    bool imagePannable = false;
    bool viewportMoved = false;
};

struct ScanBackwardShortcutInput
{
    bool imagePannable = false;
    bool viewportMoved = false;
    bool imageDocumentPageNavigationActive = false;
    bool atKnownFirstActiveNavigation = false;
    bool canOpenPreviousActiveNavigation = false;
};

class ImageShortcutNavigationPolicy final
{
public:
    enum class HorizontalArrowAction {
        PanLeft = 0,
        PanRight,
        RequestPreviousActiveNavigation,
        RequestNextActiveNavigation,
    };

    enum class SinglePageArrowAction {
        OpenPreviousSinglePage = 0,
        OpenNextSinglePage,
    };

    enum class ScanAction {
        NoScanAction = 0,
        RequestPreviousActiveNavigationFromScan,
        RequestNextActiveNavigationFromScan,
        OpenPreviousPageFromFinalScanStart,
        ShowFirstImageBoundary,
    };

    [[nodiscard]] ImageShortcutNavigationPolicy::HorizontalArrowAction horizontalArrowAction(
        HorizontalArrowShortcutInput input) const;
    [[nodiscard]] ImageShortcutNavigationPolicy::SinglePageArrowAction singlePageArrowAction(
        SinglePageArrowShortcutInput input) const;
    [[nodiscard]] ImageShortcutNavigationPolicy::ScanAction scanForwardAction(
        ScanForwardShortcutInput input) const;
    [[nodiscard]] ImageShortcutNavigationPolicy::ScanAction scanBackwardAction(
        ScanBackwardShortcutInput input) const;
};
}

#endif
