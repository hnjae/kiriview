// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "documentsessionstate.h"

#include <QtGlobal>
#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>

namespace {
template <typename Value> bool replaceIfChanged(Value& current, const Value& next)
{
    if (current == next) {
        return false;
    }

    current = next;
    return true;
}

bool sameDirectMediaNavigationState(kiriview::DirectMediaNavigationBoundaryState left,
    kiriview::DirectMediaNavigationBoundaryState right)
{
    return left.canOpenPrevious == right.canOpenPrevious && left.canOpenNext == right.canOpenNext
        && left.atKnownFirst == right.atKnownFirst && left.atKnownLast == right.atKnownLast
        && left.currentNumber == right.currentNumber && left.count == right.count;
}

bool sameDirectMediaNavigationCandidates(
    const std::vector<kiriview::DirectMediaNavigationCandidate>& left,
    const std::vector<kiriview::DirectMediaNavigationCandidate>& right)
{
    if (left.size() != right.size()) {
        return false;
    }

    for (std::size_t index = 0; index < left.size(); ++index) {
        if (left.at(index).url != right.at(index).url || left.at(index).name != right.at(index).name
            || left.at(index).sourceFreshness != right.at(index).sourceFreshness) {
            return false;
        }
    }

    return true;
}

bool sameActiveNavigationSnapshot(
    kiriview::ActiveNavigationSnapshot left, kiriview::ActiveNavigationSnapshot right)
{
    return left.available == right.available && left.known == right.known
        && left.editable == right.editable && left.canOpenPrevious == right.canOpenPrevious
        && left.canOpenNext == right.canOpenNext && left.atKnownFirst == right.atKnownFirst
        && left.atKnownLast == right.atKnownLast && left.currentNumber == right.currentNumber
        && left.count == right.count;
}

bool sameActiveZoomSnapshot(
    const kiriview::ActiveZoomSnapshot& left, const kiriview::ActiveZoomSnapshot& right)
{
    return left.available == right.available && left.known == right.known
        && qAbs(left.percent - right.percent) < 0.000001 && left.editable == right.editable
        && left.minimumManualPercent == right.minimumManualPercent
        && left.maximumManualPercent == right.maximumManualPercent;
}

bool sameActionAvailabilityFacts(kiriview::DocumentSessionActionAvailabilityFacts left,
    kiriview::DocumentSessionActionAvailabilityFacts right)
{
    return left.imageReady == right.imageReady
        && left.containerNavigationAvailable == right.containerNavigationAvailable
        && left.twoPageModeActive == right.twoPageModeActive
        && left.twoPageModeAvailable == right.twoPageModeAvailable
        && left.rightToLeftReadingActive == right.rightToLeftReadingActive
        && left.rightToLeftReadingAvailable == right.rightToLeftReadingAvailable
        && left.fitModeSelected == right.fitModeSelected
        && left.fitHeightModeSelected == right.fitHeightModeSelected
        && left.fitWidthModeSelected == right.fitWidthModeSelected;
}

bool sameDocumentSessionActionStateSnapshot(
    const kiriview::DocumentSessionActionStateSnapshot& left,
    const kiriview::DocumentSessionActionStateSnapshot& right)
{
    return sameActionAvailabilityFacts(left.availability, right.availability)
        && left.displayedMediaOpenWithAvailable == right.displayedMediaOpenWithAvailable
        && left.displayedFileDeletionAvailable == right.displayedFileDeletionAvailable
        && left.fileDeletionInProgress == right.fileDeletionInProgress
        && sameActiveNavigationSnapshot(left.activeNavigation, right.activeNavigation)
        && left.activeNavigationBoundaryScope == right.activeNavigationBoundaryScope
        && left.imagePannable == right.imagePannable && left.videoMode == right.videoMode
        && left.videoSeekable == right.videoSeekable && left.videoDuration == right.videoDuration
        && left.imagePresentationPhase == right.imagePresentationPhase
        && left.imageFitModeSelection == right.imageFitModeSelection
        && sameActiveZoomSnapshot(left.activeZoom, right.activeZoom)
        && left.imageCollectionControlsVisible == right.imageCollectionControlsVisible;
}

bool samePublicProjection(const kiriview::DocumentSessionPublicProjection& left,
    const kiriview::DocumentSessionPublicProjection& right)
{
    return left.sourceKind == right.sourceKind && left.boundaryScope == right.boundaryScope
        && sameActiveNavigationSnapshot(left.activeNavigation, right.activeNavigation)
        && left.windowTitleSubject == right.windowTitleSubject
        && left.displayedMediaOpenWithAvailable == right.displayedMediaOpenWithAvailable
        && left.displayedFileDeletionAvailable == right.displayedFileDeletionAvailable;
}

bool samePublicSnapshot(const kiriview::DocumentSessionPublicSnapshot& left,
    const kiriview::DocumentSessionPublicSnapshot& right)
{
    return left.sourceUrl == right.sourceUrl && left.documentKind == right.documentKind
        && left.errorString == right.errorString
        && left.fileDeletionInProgress == right.fileDeletionInProgress
        && sameActiveZoomSnapshot(left.activeZoom, right.activeZoom)
        && left.activeImageReady == right.activeImageReady
        && left.activeImageReplacementFallbackAvailable
        == right.activeImageReplacementFallbackAvailable
        && left.activeImageUnsupportedOpenedCollectionVideo
        == right.activeImageUnsupportedOpenedCollectionVideo
        && left.activeImageOpenedCollectionScopeActive
        == right.activeImageOpenedCollectionScopeActive
        && left.activeImageRightToLeftReadingActive == right.activeImageRightToLeftReadingActive
        && left.activeVideoReady == right.activeVideoReady
        && sameActionAvailabilityFacts(left.actionAvailability, right.actionAvailability)
        && samePublicProjection(left.projection, right.projection)
        && sameDocumentSessionActionStateSnapshot(left.actionState, right.actionState)
        && kiriview::sameMediaInformationProjectionSnapshot(
            left.mediaInformation, right.mediaInformation)
        && left.activeNavigationRevealIntent == right.activeNavigationRevealIntent
        && left.activeNavigationRevealDirection == right.activeNavigationRevealDirection;
}

}

namespace kiriview {
DocumentSessionState::DocumentSessionState(ChangeCallback changeCallback)
    : m_changeCallback(std::move(changeCallback))
{
    m_publicSnapshot.mediaInformation = projectMediaInformation({}, 0);
}

const QUrl& DocumentSessionState::sourceUrl() const { return m_sourceUrl; }

DocumentSessionKind DocumentSessionState::documentKind() const { return m_documentKind; }

const QString& DocumentSessionState::sessionErrorString() const { return m_sourceErrorString; }

const QString& DocumentSessionState::windowTitleSubject() const
{
    return m_publicSnapshot.projection.windowTitleSubject;
}

bool DocumentSessionState::fileDeletionInProgress() const { return m_fileDeletionInProgress; }

bool DocumentSessionState::openedCollectionVideoActive() const
{
    return m_openedCollectionVideoActive;
}

const ActiveZoomSnapshot& DocumentSessionState::activeZoomSnapshot() const
{
    return m_publicSnapshot.activeZoom;
}

bool DocumentSessionState::activeImageReady() const { return m_publicSnapshot.activeImageReady; }

bool DocumentSessionState::activeImageUnsupportedOpenedCollectionVideo() const
{
    return m_publicSnapshot.activeImageUnsupportedOpenedCollectionVideo;
}

const DirectMediaNavigationBoundaryState& DocumentSessionState::directMediaNavigationState() const
{
    return m_directMediaNavigationState;
}

bool DocumentSessionState::directMediaNavigationKnown() const
{
    return m_directMediaNavigationKnown;
}

const std::vector<DirectMediaNavigationCandidate>&
DocumentSessionState::directMediaNavigationCandidates() const
{
    return directMediaNavigationCandidateRows(m_directMediaNavigationCandidateSnapshot);
}

const DirectMediaNavigationCandidateSnapshot&
DocumentSessionState::directMediaNavigationCandidateSnapshot() const
{
    return m_directMediaNavigationCandidateSnapshot;
}

const ActiveNavigationSnapshot& DocumentSessionState::activeNavigationSnapshot() const
{
    return m_publicSnapshot.projection.activeNavigation;
}

ActiveNavigationRevealIntent DocumentSessionState::activeNavigationRevealIntent() const
{
    return m_activeNavigationRevealIntent;
}

ActiveNavigationRevealDirection DocumentSessionState::activeNavigationRevealDirection() const
{
    return m_activeNavigationRevealDirection;
}

ActiveNavigationSourceKind DocumentSessionState::activeNavigationSourceKind() const
{
    return m_publicSnapshot.projection.sourceKind;
}

ActiveNavigationBoundaryScope DocumentSessionState::activeNavigationBoundaryScope() const
{
    return m_publicSnapshot.projection.boundaryScope;
}

bool DocumentSessionState::displayedFileDeletionAvailable() const
{
    return m_publicSnapshot.projection.displayedFileDeletionAvailable;
}

bool DocumentSessionState::displayedMediaOpenWithAvailable() const
{
    return m_publicSnapshot.projection.displayedMediaOpenWithAvailable;
}

const MediaInformationProjectionSnapshot& DocumentSessionState::mediaInformationSnapshot() const
{
    return m_publicSnapshot.mediaInformation;
}

const DocumentSessionPublicSnapshot& DocumentSessionState::publicSnapshot() const
{
    return m_publicSnapshot;
}

const DirectMediaCursor& DocumentSessionState::directMediaCursor() const
{
    return m_directMediaCursor;
}

QUrl DocumentSessionState::directMediaCursorUrl() const
{
    return effectiveDirectMediaCursorUrl(m_directMediaCursor);
}

std::optional<DirectMediaScope> DocumentSessionState::directMediaScope() const
{
    return directMediaScopeForCursor(m_directMediaCursor);
}

void DocumentSessionState::setSourceIdentity(const QUrl& url)
{
    replaceIfChanged(m_sourceUrl, url);
}

void DocumentSessionState::setDocumentKind(DocumentSessionKind kind)
{
    setDocumentKindAndActiveZoomSnapshot(kind, m_activeZoomSnapshot);
}

void DocumentSessionState::setDocumentKindAndActiveZoomSnapshot(
    DocumentSessionKind kind, ActiveZoomSnapshot activeZoomSnapshot)
{
    if (!replaceIfChanged(m_documentKind, kind)) {
        m_activeZoomSnapshot = activeZoomSnapshot;
        return;
    }

    m_activeZoomSnapshot = activeZoomSnapshot;
}

void DocumentSessionState::setFileDeletionInProgress(bool inProgress)
{
    replaceIfChanged(m_fileDeletionInProgress, inProgress);
}

void DocumentSessionState::setOpenedCollectionVideoActive(bool active)
{
    replaceIfChanged(m_openedCollectionVideoActive, active);
}

void DocumentSessionState::setActiveNavigationRevealIntent(ActiveNavigationRevealIntent intent)
{
    replaceIfChanged(m_activeNavigationRevealIntent, intent);
}

void DocumentSessionState::setActiveNavigationRevealDirection(
    ActiveNavigationRevealDirection direction)
{
    replaceIfChanged(m_activeNavigationRevealDirection, direction);
}

void DocumentSessionState::setDirectMediaNavigation(DirectMediaNavigationBoundaryState state,
    bool known, std::vector<DirectMediaNavigationCandidate> candidates)
{
    const std::optional<DirectMediaScope> source = directMediaScope();
    const bool sameSource = m_directMediaNavigationCandidateSnapshot.source == source;
    const bool sameCandidates = sameDirectMediaNavigationCandidates(
        directMediaNavigationCandidateRows(m_directMediaNavigationCandidateSnapshot), candidates);
    if (m_directMediaNavigationKnown == known
        && sameDirectMediaNavigationState(m_directMediaNavigationState, state) && sameSource
        && sameCandidates) {
        return;
    }

    m_directMediaNavigationKnown = known;
    m_directMediaNavigationState = state;
    m_directMediaNavigationCandidateSnapshot.source = source;
    m_directMediaNavigationCandidateSnapshot.boundaryState = state;
    m_directMediaNavigationCandidateSnapshot.known = known;
    if (!sameSource || !sameCandidates) {
        ++m_directMediaNavigationCandidateSnapshot.revision;
        m_directMediaNavigationCandidateSnapshot.candidates
            = std::make_shared<const DirectMediaNavigationCandidateRows>(std::move(candidates));
    }
}

bool DocumentSessionState::updatePublicSnapshot(const DocumentSessionPublicSnapshotInput& input)
{
    return applyPublicSnapshot(
        projectDocumentSessionPublicSnapshot(input, m_publicSnapshot.revision + 1));
}

bool DocumentSessionState::updatePublicSnapshotForSourceKind(
    const DocumentSessionPublicSnapshotInput& input, ActiveNavigationSourceKind sourceKind)
{
    DocumentSessionPublicSnapshot snapshot
        = projectDocumentSessionPublicSnapshot(input, m_publicSnapshot.revision + 1);
    if (snapshot.projection.sourceKind != sourceKind) {
        return false;
    }

    applyPublicSnapshot(std::move(snapshot));
    return true;
}

bool DocumentSessionState::applyPublicSnapshot(DocumentSessionPublicSnapshot snapshot)
{
    if (snapshot.actionState.imagePresentationPhase
            == ImagePresentationPhase::RetainedPreviousAuthoritative
        && m_publicSnapshot.actionState.imagePresentationPhase
            != ImagePresentationPhase::Unavailable
        && m_publicSnapshot.mediaInformation.available && !snapshot.mediaInformation.available) {
        snapshot.mediaInformation = retainedMediaInformation(
            m_publicSnapshot.mediaInformation, snapshot.mediaInformation);
    }

    if (samePublicSnapshot(m_publicSnapshot, snapshot)) {
        return false;
    }

    const bool sourceUrlChanged = m_publicSnapshot.sourceUrl != snapshot.sourceUrl;
    const bool documentKindChanged = m_publicSnapshot.documentKind != snapshot.documentKind;
    const bool errorStringChanged = m_publicSnapshot.errorString != snapshot.errorString;
    const bool fileDeletionInProgressChanged
        = m_publicSnapshot.fileDeletionInProgress != snapshot.fileDeletionInProgress;
    const bool activeZoomChanged
        = !sameActiveZoomSnapshot(m_publicSnapshot.activeZoom, snapshot.activeZoom);
    const bool activeMediaReadinessChanged
        = m_publicSnapshot.activeImageReady != snapshot.activeImageReady
        || m_publicSnapshot.activeImageUnsupportedOpenedCollectionVideo
            != snapshot.activeImageUnsupportedOpenedCollectionVideo;
    const bool actionAvailabilityChanged = !sameActionAvailabilityFacts(
        m_publicSnapshot.actionAvailability, snapshot.actionAvailability);
    const bool activeNavigationChanged
        = !sameActiveNavigationSnapshot(
              m_publicSnapshot.projection.activeNavigation, snapshot.projection.activeNavigation)
        || m_publicSnapshot.projection.sourceKind != snapshot.projection.sourceKind
        || m_publicSnapshot.projection.boundaryScope != snapshot.projection.boundaryScope;
    const bool windowTitleSubjectChanged
        = m_publicSnapshot.projection.windowTitleSubject != snapshot.projection.windowTitleSubject;
    const bool displayedFileDeletionAvailabilityChanged
        = m_publicSnapshot.projection.displayedFileDeletionAvailable
        != snapshot.projection.displayedFileDeletionAvailable;
    const bool displayedMediaOpenWithAvailabilityChanged
        = m_publicSnapshot.projection.displayedMediaOpenWithAvailable
        != snapshot.projection.displayedMediaOpenWithAvailable;
    const bool activeNavigationRevealIntentChanged
        = m_publicSnapshot.activeNavigationRevealIntent != snapshot.activeNavigationRevealIntent;
    const bool activeNavigationRevealDirectionChanged
        = m_publicSnapshot.activeNavigationRevealDirection
        != snapshot.activeNavigationRevealDirection;

    m_sourceUrl = snapshot.sourceUrl;
    m_documentKind = snapshot.documentKind;
    m_fileDeletionInProgress = snapshot.fileDeletionInProgress;
    m_activeZoomSnapshot = snapshot.activeZoom;
    m_activeNavigationRevealIntent = snapshot.activeNavigationRevealIntent;
    m_activeNavigationRevealDirection = snapshot.activeNavigationRevealDirection;
    m_publicSnapshot = std::move(snapshot);

    std::vector<DocumentSessionChange> changes { DocumentSessionChange::PublicProjectionRevision };
    if (sourceUrlChanged) {
        changes.push_back(DocumentSessionChange::SourceUrl);
    }
    if (documentKindChanged) {
        changes.push_back(DocumentSessionChange::DocumentKind);
    }
    if (errorStringChanged) {
        changes.push_back(DocumentSessionChange::ErrorString);
    }
    if (fileDeletionInProgressChanged) {
        changes.push_back(DocumentSessionChange::FileDeletionInProgress);
    }
    if (activeZoomChanged) {
        changes.push_back(DocumentSessionChange::ActiveZoomReadout);
    }
    if (activeMediaReadinessChanged) {
        changes.push_back(DocumentSessionChange::ActiveMediaReadiness);
    }
    if (actionAvailabilityChanged && !activeMediaReadinessChanged) {
        changes.push_back(DocumentSessionChange::ActiveMediaReadiness);
    }
    if (activeNavigationChanged) {
        changes.push_back(DocumentSessionChange::ActiveNavigation);
    }
    if (windowTitleSubjectChanged) {
        changes.push_back(DocumentSessionChange::WindowTitleSubject);
    }
    if (displayedFileDeletionAvailabilityChanged) {
        changes.push_back(DocumentSessionChange::FileDeletionAvailability);
    }
    if (displayedMediaOpenWithAvailabilityChanged) {
        changes.push_back(DocumentSessionChange::OpenWithAvailability);
    }
    if (activeNavigationRevealIntentChanged) {
        changes.push_back(DocumentSessionChange::ActiveNavigationRevealIntent);
    }
    if (activeNavigationRevealDirectionChanged) {
        changes.push_back(DocumentSessionChange::ActiveNavigationRevealDirection);
    }

    publish(changes);
    return true;
}

void DocumentSessionState::setSessionErrorString(const QString& errorString)
{
    replaceIfChanged(m_sourceErrorString, errorString);
}

bool DocumentSessionState::clearDirectMediaCursor()
{
    return kiriview::clearDirectMediaCursor(m_directMediaCursor);
}

bool DocumentSessionState::requestDirectImageCursor(ResolvedNavigationSource source)
{
    return kiriview::requestDirectImageCursor(m_directMediaCursor, std::move(source));
}

DirectMediaConfirmation DocumentSessionState::confirmDirectImageCursor(const QUrl& url)
{
    return kiriview::confirmDirectImageCursor(m_directMediaCursor, url);
}

bool DocumentSessionState::restoreDirectImageCursorAfterFailure()
{
    return kiriview::restoreDirectImageCursorAfterFailure(m_directMediaCursor);
}

bool DocumentSessionState::setDirectVideoCursor(ResolvedNavigationSource source)
{
    return kiriview::setDirectVideoCursor(m_directMediaCursor, std::move(source));
}

void DocumentSessionState::publish(DocumentSessionChange change)
{
    publish(std::vector<DocumentSessionChange> { change });
}

void DocumentSessionState::publish(const std::vector<DocumentSessionChange>& changes)
{
    if (changes.empty()) {
        return;
    }

    std::vector<DocumentSessionChange> uniqueChanges;
    for (DocumentSessionChange change : changes) {
        if (!std::ranges::contains(uniqueChanges, change)) {
            uniqueChanges.push_back(change);
        }
    }

    const ChangeCallback changeCallback = m_changeCallback;
    if (changeCallback) {
        changeCallback(uniqueChanges);
    }
}
}
