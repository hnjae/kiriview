// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "imageopenworkflow.h"

#include "imagedocumentsourceloadscope.h"
#include "location/imagedocumentlocation.h"
#include "location/sourcekey.h"

#include <iterator>
#include <utility>

namespace {
using namespace kiriview;

bool shouldResetRightToLeftReading(
    const ImageDocumentSourceLoadSnapshot& snapshot, const ImageDocumentSourceLoadRequest& request)
{
    return snapshot.rightToLeftReadingEnabled && request.containerNavigationUrl().isEmpty()
        && !(snapshot.displayedOpenedCollectionScope.isComicBook()
            && openedCollectionScopeContainsUrl(
                snapshot.displayedOpenedCollectionScope, request.sourceUrl()));
}

void appendClearImage(ImageDocumentRuntimePlan& plan)
{
    ImageDocumentRuntimePlan clearPlan = imageDocumentClearImagePlan();
    plan.insert(plan.end(), std::make_move_iterator(clearPlan.begin()),
        std::make_move_iterator(clearPlan.end()));
}

void appendClearPresentation(ImageDocumentRuntimePlan& plan)
{
    ImageDocumentRuntimePlan clearPlan = imageDocumentClearPresentationPlan();
    plan.insert(plan.end(), std::make_move_iterator(clearPlan.begin()),
        std::make_move_iterator(clearPlan.end()));
}

ImageDocumentSelectedTarget selectedTargetForSession(const ImageLoadSession& session)
{
    return {
        session.kind() == ImageDocumentPageKind::Video ? session.imageUrl()
                                                       : session.request().sourceUrl(),
        session.kind(),
        session.location().openedCollectionScope(),
    };
}

ImageOpenApplicationPlan openedCollectionVideoPlan(
    const ImageLoadSession& session, bool unsupported)
{
    ImageOpenApplicationPlan plan;
    plan.stateDelta.selectedTarget = selectedTargetForSession(session);
    plan.stateDelta.displayedLocation = session.location();
    plan.stateDelta.containerNavigationUrl = containerNavigationUrlForLocation(session.location());
    plan.stateDelta.loading = false;
    plan.stateDelta.status = ImageDocumentStatus::Ready;
    plan.stateDelta.errorString = QString();
    plan.stateDelta.unsupportedOpenedCollectionVideo = unsupported;
    plan.stateDelta.embeddedMetadata = EmbeddedMetadata {};
    plan.stateDelta.clearLoadingContainerNavigationUrl = true;
    plan.stateDelta.advancePresentationLifecycle = true;
    plan.runtimePlan.emplace_back(RetireViewportPresentationOperation {});
    plan.runtimePlan.emplace_back(ClearSecondaryPageOperation {});
    plan.runtimePlan.emplace_back(UpdatePageNavigationOperation {});
    return plan;
}

ImageOpenApplicationPlan successfulImageLoadPlan(ImageOpenSuccessfulImageLoadSnapshot snapshot,
    const ImageLoadSession& session, std::optional<EmbeddedMetadata> metadata)
{
    ImageOpenApplicationPlan plan;
    plan.stateDelta.selectedTarget = selectedTargetForSession(session);
    plan.stateDelta.displayedLocation = session.location();
    plan.stateDelta.containerNavigationUrl = snapshot.hasRequestContainerNavigationTarget
        ? session.containerNavigationUrl()
        : containerNavigationUrlForLocation(session.location());
    plan.stateDelta.loading = false;
    plan.stateDelta.status = ImageDocumentStatus::Ready;
    plan.stateDelta.errorString = QString();
    plan.stateDelta.unsupportedOpenedCollectionVideo = false;
    plan.stateDelta.embeddedMetadata = std::move(metadata);
    plan.stateDelta.clearLoadingContainerNavigationUrl = true;
    plan.stateDelta.advancePresentationLifecycle = true;
    plan.runtimePlan.emplace_back(UpdatePageNavigationOperation {});
    plan.runtimePlan.emplace_back(ScheduleAdjacentImagePredecodeOperation {});
    return plan;
}
}

namespace kiriview::ImageOpenWorkflow {
ImageDocumentRuntimePlan sourceLoadPlan(
    const ImageDocumentSourceLoadSnapshot& snapshot, const ImageDocumentSourceLoadRequest& request)
{
    ImageDocumentRuntimePlan plan;
    const OpenedCollectionScopeLocation requestedOpenedCollectionScope
        = openedCollectionScopeForImageDocumentSourceLoad(request);
    const bool currentSourceLoad = !snapshot.currentSourceLoadFailed
        && sameSourceKey(
            sourceKeyForUrl(snapshot.currentSourceUrl), sourceKeyForUrl(request.sourceUrl()))
        && (request.externalSource() == nullptr || requestedOpenedCollectionScope.isEmpty()
            || sameOpenedCollectionScopeSnapshot(
                snapshot.displayedOpenedCollectionScope, requestedOpenedCollectionScope));
    if (!currentSourceLoad) {
        plan.emplace_back(CancelOpenOperation {});
    }
    plan.emplace_back(CancelFileDeletionOperation {});
    const bool resetReading = shouldResetRightToLeftReading(snapshot, request);

    if (currentSourceLoad) {
        if (resetReading) {
            plan.emplace_back(ResetRightToLeftReadingOperation {});
            plan.emplace_back(NotifyRightToLeftReadingChangedOperation {});
        }
        plan.emplace_back(ClearLoadingContainerNavigationUrlOperation {});
        plan.emplace_back(SelectImageTargetOperation {
            ImageDocumentSelectedTarget {
                request.sourceUrl(),
                request.sourceKind(),
                openedCollectionScopeForImageDocumentSourceLoad(request),
            },
        });
        if (!request.containerNavigationUrl().isEmpty()) {
            plan.emplace_back(
                SetContainerNavigationUrlOperation { request.containerNavigationUrl() });
        }
        return plan;
    }

    if (request.sameScopePageNavigation()) {
        if (resetReading) {
            plan.emplace_back(ResetRightToLeftReadingOperation {});
            plan.emplace_back(NotifyRightToLeftReadingChangedOperation {});
        }
        plan.emplace_back(ClearLoadingContainerNavigationUrlOperation {});
        plan.emplace_back(PrepareSourceLoadOperation { request });
        plan.emplace_back(SelectImageTargetOperation {
            ImageDocumentSelectedTarget {
                request.sourceUrl(),
                request.sourceKind(),
                openedCollectionScopeForImageDocumentSourceLoad(request),
            },
        });
        plan.emplace_back(BeginOpenOperation {});
        return plan;
    }

    plan.emplace_back(CancelAllNavigationOperation {});
    plan.emplace_back(CancelPredecodeOperation {});
    if (resetReading) {
        plan.emplace_back(ResetRightToLeftReadingOperation {});
    }
    plan.emplace_back(ClearSecondaryPageOperation {});
    if (snapshot.currentSourceLoadFailed) {
        plan.emplace_back(ClearMediaEntrySourceOperation {});
    }
    plan.emplace_back(
        SetLoadingContainerNavigationUrlOperation { request.containerNavigationUrl() });
    plan.emplace_back(PrepareSourceLoadOperation { request });
    plan.emplace_back(SelectImageTargetOperation {
        ImageDocumentSelectedTarget {
            request.sourceUrl(),
            request.sourceKind(),
            openedCollectionScopeForImageDocumentSourceLoad(request),
        },
    });
    plan.emplace_back(BeginOpenOperation {});
    if (resetReading) {
        plan.emplace_back(NotifyRightToLeftReadingChangedOperation {});
    }
    return plan;
}

ImageOpenApplicationPlan beginSourceLoadPlan(ImageOpenBeginSourceLoadSnapshot snapshot)
{
    ImageOpenApplicationPlan plan;
    plan.stateDelta.unsupportedOpenedCollectionVideo = false;
    plan.stateDelta.embeddedMetadata = EmbeddedMetadata {};
    plan.stateDelta.errorString = QString();
    if (!snapshot.hasImage && !snapshot.hasLoadingContainerNavigationTarget) {
        plan.stateDelta.containerNavigationUrl = QUrl();
    }
    plan.stateDelta.loading = true;
    plan.stateDelta.status = ImageDocumentStatus::Loading;
    plan.stateDelta.advancePresentationLifecycle = true;
    if (snapshot.hasImage || snapshot.sameScopePageNavigation) {
        plan.runtimePlan.emplace_back(StopPresentationPlaybackOperation {});
    } else {
        appendClearPresentation(plan.runtimePlan);
    }
    return plan;
}

ImageOpenApplicationPlan finishEmptySourceLoadPlan()
{
    ImageOpenApplicationPlan plan;
    appendClearImage(plan.runtimePlan);
    plan.stateDelta.unsupportedOpenedCollectionVideo = false;
    plan.stateDelta.embeddedMetadata = EmbeddedMetadata {};
    plan.stateDelta.errorString = QString();
    plan.stateDelta.loading = false;
    plan.stateDelta.containerNavigationUrl = QUrl();
    plan.stateDelta.status = ImageDocumentStatus::Null;
    plan.stateDelta.clearLoadingContainerNavigationUrl = true;
    plan.stateDelta.advancePresentationLifecycle = true;
    return plan;
}

ImageOpenApplicationPlan resolveSourceImagePlan(const ImageLoadSession& session)
{
    ImageOpenApplicationPlan plan;
    plan.stateDelta.selectedTarget = selectedTargetForSession(session);
    return plan;
}

ImageOpenApplicationPlan finishUnsupportedOpenedCollectionVideoLoadPlan(
    const ImageLoadSession& session)
{
    return openedCollectionVideoPlan(session, true);
}

ImageOpenApplicationPlan finishPlayableOpenedCollectionVideoLoadPlan(
    const ImageLoadSession& session)
{
    return openedCollectionVideoPlan(session, false);
}

ImageOpenApplicationPlan finishSuccessfulImageLoadPlan(
    ImageOpenSuccessfulImageLoadSnapshot snapshot, const ImageLoadSession& session)
{
    return successfulImageLoadPlan(snapshot, session, std::nullopt);
}

ImageOpenApplicationPlan finishSuccessfulImageLoadPlan(
    ImageOpenSuccessfulImageLoadSnapshot snapshot, const ImageLoadSession& session,
    EmbeddedMetadata metadata)
{
    return successfulImageLoadPlan(snapshot, session, std::move(metadata));
}

ImageOpenApplicationPlan finishLoadWithErrorPlan(
    const ImageLoadSession& session, ImageLoadFailure failure)
{
    ImageOpenApplicationPlan plan;
    plan.stateDelta.loading = false;
    plan.stateDelta.errorString = failure.userMessage;
    plan.stateDelta.loadFailure = std::move(failure);
    plan.stateDelta.unsupportedOpenedCollectionVideo = false;
    plan.stateDelta.status = ImageDocumentStatus::Error;
    plan.stateDelta.clearLoadingContainerNavigationUrl = true;
    plan.stateDelta.advancePresentationLifecycle = true;
    if (session.hasContainerNavigationTarget()) {
        appendClearImage(plan.runtimePlan);
        plan.stateDelta.containerNavigationUrl = session.containerNavigationUrl();
        ImageDocumentSelectedTarget selectedTarget = selectedTargetForSession(session);
        selectedTarget.url = session.containerNavigationUrl();
        plan.stateDelta.selectedTarget = std::move(selectedTarget);
    } else {
        plan.stateDelta.containerNavigationUrl
            = containerNavigationUrlForScope(session.location().openedCollectionScope());
        plan.stateDelta.embeddedMetadata = EmbeddedMetadata {};
        plan.runtimePlan.emplace_back(ClearPresentationImageOperation {});
    }
    if (displayedLocationIsInsideOpenedCollectionScope(session.location())) {
        plan.runtimePlan.emplace_back(UpdatePageNavigationForFailedPageOperation {
            session.imageUrl(), session.location().openedCollectionScope() });
    }
    return plan;
}

ImageOpenApplicationPlan finishContainerNavigationLoadWithErrorPlan(
    ImageDocumentSelectedTarget selectedTarget, const QString& errorString)
{
    ImageOpenApplicationPlan plan;
    appendClearImage(plan.runtimePlan);
    plan.stateDelta.containerNavigationUrl = selectedTarget.url;
    plan.stateDelta.selectedTarget = std::move(selectedTarget);
    plan.stateDelta.loading = false;
    plan.stateDelta.status = ImageDocumentStatus::Error;
    plan.stateDelta.errorString = errorString;
    plan.stateDelta.unsupportedOpenedCollectionVideo = false;
    plan.stateDelta.clearLoadingContainerNavigationUrl = true;
    plan.stateDelta.advancePresentationLifecycle = true;
    return plan;
}
}
