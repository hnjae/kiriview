// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "framepreparation_p.h"
#include "imagesequencesource_p.h"
#include "viewportenginebuiltinframeoperations_p.h"
#include "viewportenginerenderackhelpers_p.h"
#include "viewportenginerenderoperations_p.h"
#include "viewportenginetargetspreadterminaloperations_p.h"
#include "viewportgeometryhelpers_p.h"

#include <limits>

namespace {
using namespace ImageViewportInternal;
bool hasSecondary(const RequestState& request)
{
    return request.roles[1].sequence && request.roles[1].activeRequest.target.frame >= 0;
}
bool hasDisplayable(const RequestState& request) { return request.roles[0].source.facts.present; }
bool terminalSealed(const RequestState& request)
{
    return viewportEngineHasCurrentTerminal(request);
}
bool waitingForRender(const RequestState& request)
{
    return request.status == ImageViewportRequestStatus::Loading
        && (request.reason == ImageViewportRequestReason::UploadPending
            || request.reason == ImageViewportRequestReason::RenderWaiting);
}
bool pendingSpreadReady(const DisplayState& display, const RequestState& request)
{
    return display.roles[0].pendingRenderPayload.commitPending
        && !display.roles[0].pendingRenderPayload.image.isNull()
        && (!hasSecondary(request) || !display.roles[1].pendingRenderPayload.image.isNull());
}
ViewportEngineBuiltInFrameStageResult stageBuiltIn(RequestState& request, DisplayState& display,
    ImageViewportExactnessPreference exactnessPreference, PlaybackState& playback)
{
    return stageViewportEngineBuiltInTargetSpread(request, display, exactnessPreference, playback);
}
const ProviderFactsState& providerFor(
    ViewportEngineProviderFactsView facts, ImageViewportPageRole role)
{
    return facts[role == ImageViewportPageRole::Secondary ? 1U : 0U];
}
void publishSecondary(RequestState& request, DisplayState& display)
{
    if (!hasSecondary(request)) {
        display.roles[1] = {};
        return;
    }
    auto& shown = display.roles[1];
    shown.displayedRequest.generation = request.sequenceGeneration;
    shown.displayedRequest.request = request.roles[1].activeRequest;
    const int position = request.roles[1].activeRequest.resolvedFrame.position;
    shown.displayedRequest.request.target.position = position;
    shown.displayedRequest.request.resolvedFrame.position = position;
    if (!shown.pendingRenderPayload.image.isNull())
        shown.displayedPayload = shown.pendingRenderPayload;
}
void publishReady(RequestState& request, DisplayState& display,
    const ProviderFactsState& primaryProvider, const PreparedPayload& payload)
{
    const bool provisional = payload.provisional
        || (hasSecondary(request) && display.roles[1].pendingRenderPayload.provisional);
    request.status
        = provisional ? ImageViewportRequestStatus::Loading : ImageViewportRequestStatus::Ready;
    request.reason = provisional ? ImageViewportRequestReason::ProviderWaiting
                                 : ImageViewportRequestReason::Ready;
    display.status = ImageViewportDisplayStatus::Ready;
    if (request.roles[0].source.facts.provider)
        display.commitPreparedPayloadIdentity(request.roles[0].activeRequest, payload);
    const int frame = request.roles[0].activeRequest.resolvedFrame.frame;
    const int position = request.roles[0].activeRequest.resolvedFrame.position >= 0
        ? request.roles[0].activeRequest.resolvedFrame.position
        : request.roles[0].source.facts.provider
        ? primaryProvider.timingIntervals.frameStartPosition(frame)
        : sourceFrameStartPosition(request.roles[0].source, frame);
    display.roles[0].displayedRequest = display.activeRequestSnapshot(
        request.sequenceGeneration, request.roles[0].activeRequest, position);
    display.roles[0].displayedPayload = payload;
    publishSecondary(request, display);
}
void markPlayback(ViewportChangeSet& changes, PlaybackState& playback, ImageViewportPageRole role,
    ImageViewportPlaybackPhase phase)
{
    auto& rolePlayback = playback.forRole(role);
    if (rolePlayback.phase == phase)
        return;
    rolePlayback.phase = phase;
    changes.playbackPhase = true;
    changes.requestState = true;
    changes.requestRevision = true;
}
}

ViewportEngineRenderCoordinationState::AttemptContext synchronizeViewportEngineRender(
    ViewportEngineRenderSynchronizationInput input,
    ViewportEngineRenderSynchronizationAccess& access)
{
    ViewportEngineRenderCoordinationState::AttemptContext result;
    if (access.render().nextSynchronizationAttempt == (std::numeric_limits<quint64>::max)()) {
        qFatal("ImageViewport render attempt identity exhausted");
    }
    result.attempt.attempt = ++access.render().nextSynchronizationAttempt;
    result.oldContentRect = input.oldContentRect;
    result.oldVisibleImageRect = input.oldVisibleImageRect;
    result.oldDisplayStatus = access.display().status;
    const PresentationGeometry::State currentGeometryState
        = projectViewportGeometryState(input.currentGeometry, access.presentation());
    const PresentationGeometry::State pendingGeometryState
        = projectViewportGeometryState(input.pendingGeometry, access.presentation());
    result.pendingTargetCommit = !terminalSealed(access.request())
        && waitingForRender(access.request())
        && pendingSpreadReady(access.display(), access.request()) && !input.itemBounds.isEmpty()
        && input.pendingGeometry.renderAvailable
        && PresentationGeometry::isPresentable(pendingGeometryState);
    result.pendingPrimaryRefinementCommit = !result.pendingTargetCommit
        && access.request().status == ImageViewportRequestStatus::Ready
        && access.display().status == ImageViewportDisplayStatus::Ready
        && access.display().roles[0].pendingRenderPayload.commitPending
        && !access.display().roles[0].pendingRenderPayload.image.isNull();
    result.pendingSecondaryRefinementCommit = !result.pendingTargetCommit
        && hasSecondary(access.request())
        && access.request().status == ImageViewportRequestStatus::Ready
        && access.display().status == ImageViewportDisplayStatus::Ready
        && access.display().roles[1].pendingRenderPayload.commitPending
        && !access.display().roles[1].pendingRenderPayload.image.isNull();
    result.pendingRefinementCommit
        = (result.pendingPrimaryRefinementCommit || result.pendingSecondaryRefinementCommit)
        && !input.itemBounds.isEmpty() && input.currentGeometry.renderAvailable
        && PresentationGeometry::isPresentable(currentGeometryState);
    if (result.pendingTargetCommit || result.pendingPrimaryRefinementCommit)
        result.preparedPayload = access.display().roles[0].pendingRenderPayload;
    else if (access.display().hasReadyDisplay(access.request().roles[0].source.facts.present))
        result.preparedPayload = access.display().roles[0].displayedPayload;
    const auto& renderPresentation = access.display().status == ImageViewportDisplayStatus::Retained
            && !result.pendingTargetCommit
        ? access.display().displayedPresentation
        : access.presentation();
    result.geometryState = result.pendingTargetCommit
        ? projectViewportGeometryState(input.pendingGeometry, renderPresentation)
        : projectViewportGeometryState(input.currentGeometry, renderPresentation);
    std::array<PreparedPayload, 2> payloads;
    ImageViewportRoleSet requiredRoles;
    if (result.pendingTargetCommit) {
        requiredRoles = ImageViewportRoleSet(ImageViewportRoleFlag::Primary
            | (hasSecondary(access.request()) ? ImageViewportRoleFlag::Secondary
                                              : ImageViewportRoleFlag::NoRole));
        payloads[0] = access.display().roles[0].pendingRenderPayload;
        if (requiredRoles.secondary())
            payloads[1] = access.display().roles[1].pendingRenderPayload;
    } else if (access.display().hasReadyDisplay(access.request().roles[0].source.facts.present)) {
        const bool secondaryDisplayed
            = access.display().roles[1].displayedPayload.hasPresentableContent();
        requiredRoles = ImageViewportRoleSet(ImageViewportRoleFlag::Primary
            | (secondaryDisplayed ? ImageViewportRoleFlag::Secondary
                                  : ImageViewportRoleFlag::NoRole));
        for (std::size_t index = 0; index < payloads.size(); ++index)
            payloads[index] = access.display().roles[index].displayedPayload;
        if (result.pendingPrimaryRefinementCommit)
            payloads[0] = access.display().roles[0].pendingRenderPayload;
        if (result.pendingSecondaryRefinementCommit)
            payloads[1] = access.display().roles[1].pendingRenderPayload;
    }
    for (PreparedPayload& payload : payloads)
        payload.providerFrameLeaseId = 0;
    TargetSpreadIdentity targetSpread;
    if (requiredRoles.primary()) {
        if (result.pendingTargetCommit || result.pendingRefinementCommit) {
            targetSpread = access.request().activeTargetSpreadIdentity();
        } else {
            const auto& displayed = access.display().roles[0].displayedRequest;
            targetSpread = { displayed.generation, displayed.request.identity.id };
        }
    }
    const RenderPresentationIdentity presentationIdentity {
        access.display().status == ImageViewportDisplayStatus::Retained
                && !result.pendingTargetCommit
            ? input.displayedPresentationRevision
            : input.targetPresentationRevision,
    };
    result.attempt.snapshot = projectViewportRenderSnapshot(
        { targetSpread, presentationIdentity, input.itemSize, requiredRoles, payloads,
            result.geometryState,
            access.display().status == ImageViewportDisplayStatus::Retained
                && !result.pendingTargetCommit },
        access.renderSnapshot());
    return result;
}

ViewportEngineRenderCommitReduction reduceViewportEngineRenderCommit(
    ViewportEngineRenderAcknowledgementInput input, // NOLINT(performance-unnecessary-value-param)
    ViewportEngineRenderCommitAccess& access)
{
    ViewportEngineRenderCommitReduction result;
    auto& changes = result.changes;
    if (terminalSealed(access.request()) || !input.renderedImagePresent
        || input.acknowledgement.attempt != input.attempt
        || !ViewportEngineRenderAcknowledgement::completeMatches(
            access.display(), access.request(), input.acknowledgement)) {
        const auto payload = ViewportEngineRenderAcknowledgement::acknowledgedPayload(
            input.acknowledgement, ImageViewportPageRole::Primary);
        ImageViewportInternal::InternalObservation observation;
        observation.subsystem = ImageViewportInternal::InternalObservationSubsystem::Engine;
        observation.category = ImageViewportInternal::InternalObservationCategory::StaleDrop;
        observation.cause
            = ImageViewportInternal::InternalObservationCause::StaleRenderAcknowledgement;
        observation.identity.roleValid = true;
        observation.identity.role = ImageViewportPageRole::Primary;
        observation.identity.generation = payload.generation;
        observation.identity.requestId = input.acknowledgement.targetSpread.requestId;
        observation.identity.payloadId = payload.payloadId;
        observation.identity.renderAttempt = input.acknowledgement.attempt;
        result.observations.append(observation);
        return result;
    }
    const auto oldStatus = access.display().status;
    if (input.pendingTargetCommit)
        publishReady(access.request(), access.display(),
            providerFor(access.providerFacts(), ImageViewportPageRole::Primary),
            input.preparedPayload);
    if (input.pendingRefinementCommit) {
        for (const auto role :
            { ImageViewportPageRole::Primary, ImageViewportPageRole::Secondary }) {
            const auto index = role == ImageViewportPageRole::Secondary ? 1U : 0U;
            const bool candidate = role == ImageViewportPageRole::Primary
                ? input.pendingPrimaryRefinementCommit
                : input.pendingSecondaryRefinementCommit;
            if (!candidate)
                continue;
            auto& shown = access.display().roles[index];
            shown.displayedPayload = shown.pendingRenderPayload;
            shown.displayedRequest.generation = access.request().sequenceGeneration;
            shown.displayedRequest.request = access.request().roles[index].activeRequest;
            access.playback().forRole(role).commitPendingAuthoredLoopIteration(
                { shown.displayedRequest.generation, shown.displayedRequest.request.identity.id });
        }
    }
    if (input.pendingTargetCommit) {
        access.display().commitDisplayedRequestSnapshot(access.request().sequenceGeneration,
            access.request().roles[0].activeRequest,
            access.display().roles[0].pendingRenderPayload.payloadId);
        for (const auto role :
            { ImageViewportPageRole::Primary, ImageViewportPageRole::Secondary }) {
            const auto index = role == ImageViewportPageRole::Secondary ? 1U : 0U;
            const auto& displayed = access.display().roles[index].displayedRequest;
            access.playback().forRole(role).commitPendingAuthoredLoopIteration(
                { displayed.generation, displayed.request.identity.id });
        }
    }
    access.display().clearPendingRenderPayload();
    if (access.request().status == ImageViewportRequestStatus::Ready) {
        for (const auto role :
            { ImageViewportPageRole::Primary, ImageViewportPageRole::Secondary }) {
            auto& rolePlayback = access.playback().forRole(role);
            if (rolePlayback.phase != ImageViewportPlaybackPhase::Waiting) {
                continue;
            }
            markPlayback(changes, access.playback(), role,
                rolePlayback.stopWhenRequestReady ? ImageViewportPlaybackPhase::Stopped
                                                  : ImageViewportPlaybackPhase::Playing);
            rolePlayback.stopWhenRequestReady = false;
        }
    }
    if (input.pendingTargetCommit) {
        changes.requestState = true;
        changes.requestRevision = true;
        changes.displayRevision = true;
        changes.displayState = access.display().status != oldStatus;
        changes.geometryState
            = rectsDifferExactly(
                  PresentationGeometry::contentRect(input.geometryState), input.oldContentRect)
            || rectsDifferExactly(PresentationGeometry::visibleImageRect(input.geometryState),
                input.oldVisibleImageRect);
    }
    if (input.pendingRefinementCommit) {
        changes.displayRevision = true;
        changes.scheduleUpdate = true;
    }
    return result;
}

ViewportEngineRenderFailureReduction reduceViewportEngineRenderFailure(
    ViewportEngineRenderAcknowledgementInput input, // NOLINT(performance-unnecessary-value-param)
    ViewportEngineRenderFailureAccess& access)
{
    using namespace ImageViewportInternal;
    ViewportEngineRenderFailureReduction result;
    auto& changes = result.changes;
    if (input.pendingTargetCommit && input.acknowledgement.attempt == input.attempt
        && ViewportEngineRenderAcknowledgement::failureMatches(
            access.display(), access.request(), input.acknowledgement)) {
        const auto index
            = input.acknowledgement.failedRole == ImageViewportPageRole::Secondary ? 1U : 0U;
        auto& failedCandidate = access.display().roles[index].pendingRenderPayload;
        if (failedCandidate.provisional) {
            failedCandidate = {};
            auto& active = access.request().roles[index].activeRequest;
            active.preparedPayloadId = 0;
            const bool requestChanged
                = access.request().status != ImageViewportRequestStatus::Loading
                || access.request().reason != ImageViewportRequestReason::ProviderWaiting;
            access.request().status = ImageViewportRequestStatus::Loading;
            access.request().reason = ImageViewportRequestReason::ProviderWaiting;
            changes.requestState = requestChanged;
            changes.requestRevision = requestChanged;
            return result;
        }
    }
    if (input.pendingRefinementCommit && input.acknowledgement.attempt == input.attempt) {
        const auto index
            = input.acknowledgement.failedRole == ImageViewportPageRole::Secondary ? 1U : 0U;
        const bool failedRoleIsCandidate = index == 0U ? input.pendingPrimaryRefinementCommit
                                                       : input.pendingSecondaryRefinementCommit;
        if (failedRoleIsCandidate) {
            access.display().roles[index].pendingRenderPayload = {};
            const bool siblingPending
                = access.display().roles[1U - index].pendingRenderPayload.commitPending;
            changes.scheduleUpdate = siblingPending;
            return result;
        }
    }
    const bool pending = waitingForRender(access.request())
        && pendingSpreadReady(access.display(), access.request());
    const auto failedIdentity = ViewportEngineRenderAcknowledgement::acknowledgedPayload(
        input.acknowledgement, input.acknowledgement.failedRole);
    const auto failedIndex
        = input.acknowledgement.failedRole == ImageViewportPageRole::Secondary ? 1U : 0U;
    const bool committedFailureMatches = input.committedDisplayAttempt
        && ViewportEngineRenderAcknowledgement::payloadMatches(
            failedIdentity, access.display().roles[failedIndex].displayedPayload.identity());
    if (terminalSealed(access.request()) || input.acknowledgement.attempt != input.attempt
        || (!committedFailureMatches
            && !ViewportEngineRenderAcknowledgement::failureMatches(
                access.display(), access.request(), input.acknowledgement))
        || (!committedFailureMatches && access.display().status != ImageViewportDisplayStatus::Ready
            && !pending)) {
        const auto failed = ViewportEngineRenderAcknowledgement::acknowledgedPayload(
            input.acknowledgement, input.acknowledgement.failedRole);
        InternalObservation observation;
        observation.subsystem = InternalObservationSubsystem::Engine;
        observation.category = InternalObservationCategory::StaleDrop;
        observation.cause = InternalObservationCause::StaleRenderAcknowledgement;
        observation.identity.roleValid = true;
        observation.identity.role = input.acknowledgement.failedRole;
        observation.identity.generation = failed.generation;
        observation.identity.requestId = input.acknowledgement.targetSpread.requestId;
        observation.identity.payloadId = failed.payloadId;
        observation.identity.renderAttempt = input.acknowledgement.attempt;
        observation.detail = int(input.acknowledgement.failureCause);
        result.observations.append(observation);
        return result;
    }
    const auto oldStatus = access.display().status;
    const bool retainCommittedDisplay = access.display().hasReadyDisplay(true)
        && !hasProvisionalDisplayedPayload(access.display());
    const auto failed = ViewportEngineRenderAcknowledgement::acknowledgedPayload(
        input.acknowledgement, input.acknowledgement.failedRole);
    result.diagnostic = { true, input.acknowledgement.failedRole, failed.generation,
        input.acknowledgement.targetSpread.requestId, failed.payloadId,
        input.acknowledgement.failureCause, input.acknowledgement.attempt };
    access.request().lastAcceptedRenderFailure = result.diagnostic;
    changes.renderFailureDiagnostic = result.diagnostic;
    access.display().clearPendingRenderPayload();
    if (retainCommittedDisplay) {
        access.display().status = ImageViewportDisplayStatus::Retained;
    } else {
        access.display().status = ImageViewportDisplayStatus::Empty;
        access.display().clearDisplayedDisplay();
    }
    changes = recordViewportEngineDisplayRequestTerminal(
        { input.acknowledgement.failedRole, ImageViewportRequestStatus::Error,
            ImageViewportRequestReason::RenderFailure,
            PublicDiagnosticText::fromTrusted(QStringLiteral("render commit failed")), changes },
        access.request());
    access.playback().discardPendingAuthoredLoopIterations();
    markPlayback(changes, access.playback(), ImageViewportPageRole::Primary,
        ImageViewportPlaybackPhase::Stopped);
    markPlayback(changes, access.playback(), ImageViewportPageRole::Secondary,
        ImageViewportPlaybackPhase::Stopped);
    changes.displayRevision = true;
    changes.displayState = access.display().status != oldStatus;
    changes.geometryState
        = rectsDifferExactly(
              PresentationGeometry::contentRect(input.geometryState), input.oldContentRect)
        || rectsDifferExactly(
            PresentationGeometry::visibleImageRect(input.geometryState), input.oldVisibleImageRect);
    return result;
}

ViewportEngineGeometryChangeReduction reduceViewportEngineGeometryChange(
    ViewportEngineGeometryChangeInput input, ViewportEngineGeometryChangeAccess& access)
{
    ViewportEngineGeometryChangeReduction result;
    auto& changes = result.changes;
    result.providerDemandGeometry
        = ViewportEngineGeometryInput { input.geometryState.hasReadyDisplay,
              input.geometryState.itemBounds, input.geometryState.primaryImageSize,
              input.geometryState.secondaryImageSize, input.geometryState.devicePixelRatio };

    if (hasDisplayable(access.request()) && waitingForRender(access.request())
        && !input.itemBounds.isEmpty()) {
        if (pendingSpreadReady(access.display(), access.request())) {
            changes.scheduleUpdate = true;
            return result;
        }
        if (!access.request().roles[0].source.facts.provider) {
            const auto admission = stageBuiltIn(
                access.request(), access.display(), input.exactnessPreference, access.playback());
            if (!admission.accepted) {
                changes.requestState = true;
                changes.requestRevision = true;
                changes.displayState = true;
                changes.displayRevision = true;
                changes.diagnostics = true;
                return result;
            }
            access.request().status = ImageViewportRequestStatus::Loading;
            access.request().reason = ImageViewportRequestReason::UploadPending;
            access.display().status
                = access.display().hasReadyDisplay(hasDisplayable(access.request()))
                ? ImageViewportDisplayStatus::Retained
                : ImageViewportDisplayStatus::Empty;
            changes.requestState = true;
            changes.requestRevision = true;
            changes.displayState = true;
            changes.displayRevision = true;
            changes.scheduleUpdate = true;
            return result;
        }
    } else if (access.request().roles[0].source.facts.provider
        && access.request().status == ImageViewportRequestStatus::Loading
        && access.request().reason == ImageViewportRequestReason::UploadPending
        && input.itemBounds.isEmpty()
        && !access.display().roles[0].pendingRenderPayload.image.isNull()) {
        access.request().reason = ImageViewportRequestReason::RenderWaiting;
        changes.requestState = true;
        changes.requestRevision = true;
        changes.displayRevision = true;
    } else {
        changes.displayRevision = true;
    }
    changes.geometryState
        = rectsDifferExactly(
              PresentationGeometry::contentRect(input.geometryState), input.oldContentRect)
        || rectsDifferExactly(
            PresentationGeometry::visibleImageRect(input.geometryState), input.oldVisibleImageRect);
    changes.scheduleUpdate = true;
    return result;
}
