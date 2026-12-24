// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_IMAGEDOCUMENTNAVIGATIONCONTROLLER_H
#define KIRIVIEW_IMAGEDOCUMENTNAVIGATIONCONTROLLER_H

#include "imagedocumentruntimeplan.h"
#include "navigation/imagedocumentpagecandidatelistsource.h"
#include "navigation/imagedocumentpagenavigationtypes.h"

#include <functional>
#include <optional>

namespace kiriview {
class ImageDocumentState;
class ImageDocumentPageNavigationService;
class ImageSpreadPresentationController;

class ImageDocumentNavigationController final
{
public:
    using RuntimeTransactionCallback = std::function<void(ImageDocumentRuntimeTransaction)>;

    ImageDocumentNavigationController(ImageDocumentState& state,
        ImageDocumentPageNavigationService& navigationService,
        ImageSpreadPresentationController& spreadController,
        RuntimeTransactionCallback runtimeTransactionCallback);

    [[nodiscard]] int currentPageNumber() const;
    [[nodiscard]] int pageCount() const;
    [[nodiscard]] ImageDocumentPageNavigationSnapshot pageNavigationSnapshot() const;
    [[nodiscard]] const ImageDocumentPageCandidateListSnapshot&
    confirmedPageCandidateSnapshot() const;

    void openAdjacentPage(NavigationDirection direction);
    void openAdjacentContainer(NavigationDirection direction);
    void openImageAtPage(int pageNumber);
    void openImageAtRelativePageOffset(int offset);

    void updatePageNavigation();
    void updatePageNavigationForFailedPage(
        const QUrl& pageUrl, const OpenedCollectionScopeLocation& openedCollectionScope);
    void cancelNavigation();
    void cancelContainerNavigation();
    void cancelPageNavigationUpdate();
    void cancelAllNavigation();
    void clearPageNavigation();

private:
    [[nodiscard]] std::optional<ImageDocumentPageCandidateListContext> pageOpeningContext() const;

    ImageDocumentState& m_state;
    ImageDocumentPageNavigationService& m_navigationService;
    ImageSpreadPresentationController& m_spreadController;
    RuntimeTransactionCallback m_runtimeTransactionCallback;
};
}

#endif
