// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "imagedocumentnavigationcontroller.h"

#include "async/imagecallback.h"
#include "imagedocumentstate.h"
#include "location/imagedocumentlocation.h"
#include "location/imageurl.h"
#include "navigation/imagedocumentpagecandidatelistsource.h"
#include "navigation/imagedocumentpagenavigationservice.h"
#include "presentation/imagespreadpresentationcontroller.h"

#include <QUrl>
#include <optional>
#include <utility>

namespace {
bool imageDocumentPageNavigationScopeActive(const kiriview::ImageDocumentState& state)
{
    const kiriview::DisplayedImageLocation& location = state.displayedImageLocation();
    if (!kiriview::displayedLocationIsInsideOpenedCollectionScope(location)) {
        return false;
    }

    const kiriview::OpenedCollectionScopeLocation& selectedScope
        = state.selectedOpenedCollectionScope();
    return !state.sourceUrl().isEmpty() && !selectedScope.isEmpty()
        && kiriview::sameOpenedCollectionScopeSnapshot(
            location.openedCollectionScope(), selectedScope);
}

bool pageNavigationContextMatchesSelectedScope(
    const kiriview::ImageDocumentPageCandidateListContext& context,
    const kiriview::ImageDocumentState& state)
{
    const kiriview::OpenedCollectionScopeLocation contextScope = context.openedCollectionScope();
    const kiriview::OpenedCollectionScopeLocation& selectedScope
        = state.selectedOpenedCollectionScope();
    return !contextScope.isEmpty() && !selectedScope.isEmpty()
        && kiriview::sameOpenedCollectionScopeSnapshot(contextScope, selectedScope);
}

bool imageDocumentPageNavigationSurfaceActive(const kiriview::ImageDocumentState& state)
{
    return (state.status() == kiriview::ImageDocumentStatus::Ready
               && !state.displayedUrl().isEmpty())
        || state.unsupportedOpenedCollectionVideo()
        || state.sourceKind() == kiriview::ImageDocumentPageKind::Video;
}

std::optional<kiriview::ImageDocumentPageCandidateListContext> navigationCandidateContext(
    const kiriview::ImageDocumentState& state)
{
    if (!imageDocumentPageNavigationSurfaceActive(state)) {
        return std::nullopt;
    }

    if (!imageDocumentPageNavigationScopeActive(state)) {
        return std::nullopt;
    }

    return kiriview::imageDocumentPageCandidateListContextForDisplayedImage(
        state.displayedImageLocation());
}
}

namespace kiriview {
ImageDocumentNavigationController::ImageDocumentNavigationController(ImageDocumentState& state,
    ImageDocumentPageNavigationService& navigationService,
    ImageSpreadPresentationController& spreadController,
    RuntimeTransactionCallback runtimeTransactionCallback)
    : m_state(state)
    , m_navigationService(navigationService)
    , m_spreadController(spreadController)
    , m_runtimeTransactionCallback(std::move(runtimeTransactionCallback))
{
}

int ImageDocumentNavigationController::currentPageNumber() const
{
    return m_navigationService.currentPageNumber();
}

int ImageDocumentNavigationController::pageCount() const { return m_navigationService.pageCount(); }

ImageDocumentPageNavigationSnapshot
ImageDocumentNavigationController::pageNavigationSnapshot() const
{
    return m_navigationService.pageNavigationSnapshot();
}

const ImageDocumentPageCandidateListSnapshot&
ImageDocumentNavigationController::confirmedPageCandidateSnapshot() const
{
    return m_navigationService.confirmedPageCandidateSnapshot();
}

std::optional<ImageDocumentPageCandidateListContext>
ImageDocumentNavigationController::pageOpeningContext() const
{
    std::optional<ImageDocumentPageCandidateListContext> context
        = navigationCandidateContext(m_state);
    if (!context.has_value()) {
        // A page that is loading or failed to load is not displayed, but it stays selected.
        context = m_navigationService.selectedPageCandidateContext();
    }
    if (!context.has_value() || !pageNavigationContextMatchesSelectedScope(*context, m_state)) {
        return std::nullopt;
    }
    return context;
}

void ImageDocumentNavigationController::openAdjacentPage(NavigationDirection direction)
{
    const std::optional<ImageDocumentPageCandidateListContext> context = pageOpeningContext();
    if (!context.has_value()) {
        m_navigationService.clearPageNavigation();
        return;
    }

    const ImageSpreadPageNavigationTarget target
        = m_spreadController.imageDocumentPageNavigationTarget(direction);
    if (!target.handledBySpread) {
        m_navigationService.openAdjacentPage(context, direction);
        return;
    }

    if (target.pageNumber <= 0) {
        return;
    }

    openImageAtPage(target.pageNumber);
}

void ImageDocumentNavigationController::openAdjacentContainer(NavigationDirection direction)
{
    m_navigationService.openAdjacentContainer(m_state.containerNavigationUrl(), direction);
}

void ImageDocumentNavigationController::openImageAtPage(int pageNumber)
{
    const std::optional<ImageDocumentPageCandidateListContext> context = pageOpeningContext();
    if (!context.has_value()) {
        m_navigationService.clearPageNavigation();
        return;
    }

    ImageDocumentPageSelectionResult selection = m_navigationService.selectPage(pageNumber);
    if (!selection.target.has_value()) {
        return;
    }

    invokeIfSet(m_runtimeTransactionCallback,
        ImageDocumentRuntimeTransaction {
            selection.pageNavigationChanged
                ? std::vector<ImageDocumentChange> { ImageDocumentChange::PageNavigation }
                : std::vector<ImageDocumentChange> {},
            ImageDocumentRuntimePlan {
                ScheduleAdjacentImagePredecodeOperation { selection.target, pageNumber - 1 },
                LoadPageNavigationUrlOperation {
                    *selection.target, context->openedCollectionScope() },
            },
        });
}

void ImageDocumentNavigationController::openImageAtRelativePageOffset(int offset)
{
    const int targetPage = m_spreadController.relativePageNavigationTarget(offset);
    if (targetPage <= 0) {
        return;
    }

    openImageAtPage(targetPage);
}

void ImageDocumentNavigationController::updatePageNavigation()
{
    m_navigationService.updatePageNavigation(navigationCandidateContext(m_state));
}

void ImageDocumentNavigationController::updatePageNavigationForFailedPage(
    const QUrl& pageUrl, const OpenedCollectionScopeLocation& openedCollectionScope)
{
    m_navigationService.updatePageNavigation(
        ImageDocumentPageCandidateListContext::forOpenedCollectionScope(
            normalizedImageUrl(pageUrl), openedCollectionScope));
}

void ImageDocumentNavigationController::cancelNavigation()
{
    m_navigationService.cancelNavigation();
}

void ImageDocumentNavigationController::cancelContainerNavigation()
{
    m_navigationService.cancelContainerNavigation();
}

void ImageDocumentNavigationController::cancelPageNavigationUpdate()
{
    m_navigationService.cancelPageNavigationUpdate();
}

void ImageDocumentNavigationController::cancelAllNavigation()
{
    m_navigationService.cancelAllNavigation();
}

void ImageDocumentNavigationController::clearPageNavigation()
{
    m_navigationService.clearPageNavigation();
}
}
