// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "session/documentsessionstate.h"

#include <QObject>
#include <QSize>
#include <QTest>
#include <QUrl>
#include <algorithm>
#include <memory>
#include <vector>

namespace {
kiriview::DirectMediaNavigationCandidate directMediaNavigationCandidate(
    const QUrl& url, quint64 sourceFreshness = 0)
{
    return kiriview::DirectMediaNavigationCandidate { url, url.fileName(QUrl::PrettyDecoded),
        sourceFreshness };
}

kiriview::DocumentSessionPublicSnapshotInput snapshotInputForProjection(
    const kiriview::DocumentSessionPublicProjectionInput& input)
{
    kiriview::DocumentSessionPublicSnapshotInput snapshotInput;
    snapshotInput.session.documentKind = input.documentKind;
    snapshotInput.session.directImageLoadMayUseImageDocumentSourceScope
        = input.directImageLoadMayUseImageDocumentSourceScope;
    snapshotInput.session.fileDeletionInProgress = input.fileDeletionInProgress;
    snapshotInput.session.directMediaNavigation = input.directMediaNavigation;
    snapshotInput.image.sourceMayRepresentDocument = input.imageSourceMayRepresentDocument;
    snapshotInput.image.pageNavigation = input.imageDocumentPageNavigation;
    snapshotInput.image.windowTitleFileName = input.imageWindowTitleFileName;
    snapshotInput.image.directMediaSize = input.imageDirectMediaSize;
    snapshotInput.image.readyForDeletion = input.imageReadyForDeletion;
    snapshotInput.image.directImageReplacementPending = input.directImageReplacementPending;
    snapshotInput.video.windowTitleFileName = input.videoWindowTitleFileName;
    snapshotInput.video.directMediaSize = input.videoDirectMediaSize;
    snapshotInput.video.sourcePresent = input.videoSourcePresent;
    snapshotInput.video.error = input.videoError;
    snapshotInput.operations.displayedMediaOpenWithAvailable
        = input.displayedMediaOpenWithAvailable;
    return snapshotInput;
}
}

class TestDocumentSessionState : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void sourceIdentityUpdatesInternalStateUntilSnapshotCommit();
    void documentKindUpdatesInternalStateUntilSnapshotCommit();
    void activeZoomReadoutPublishesThroughSnapshotCommit();
    void fileDeletionProgressPublishesThroughSnapshotCommit();
    void directMediaNavigationSnapshotOwnsBoundaryAndCandidates();
    void directMediaCandidateSnapshotReusesRowsWhenOnlyCurrentFactsChange();
    void publicSnapshotCommitsProjectionValuesBeforePublishing();
    void publicSnapshotOnlyNotifiesChangedProjectionOutputs();
    void publicSnapshotCommitsOneRevisionedBatch();
    void unchangedPublicSnapshotDoesNotAdvanceRevision();
    void toolbarPresentationInputsAdvancePublicRevision();
    void mediaInformationIsRetainedOnlyDuringImageReplacement();
    void publishDeduplicatesChangesInOrder();
};

void TestDocumentSessionState::sourceIdentityUpdatesInternalStateUntilSnapshotCommit()
{
    std::vector<kiriview::DocumentSessionChange> changes;
    kiriview::DocumentSessionState state(
        [&changes](const std::vector<kiriview::DocumentSessionChange>& publishedChanges) {
            changes.insert(changes.end(), publishedChanges.cbegin(), publishedChanges.cend());
        });

    const QUrl url = QUrl::fromLocalFile(QStringLiteral("/media/01.png"));
    state.setSourceIdentity(url);

    QCOMPARE(state.sourceUrl(), url);
    QCOMPARE(changes.size(), std::size_t(0));

    state.setSourceIdentity(url);
    QCOMPARE(changes.size(), std::size_t(0));
}

void TestDocumentSessionState::documentKindUpdatesInternalStateUntilSnapshotCommit()
{
    std::vector<std::vector<kiriview::DocumentSessionChange>> batches;
    kiriview::DocumentSessionState state(
        [&batches](const std::vector<kiriview::DocumentSessionChange>& changes) {
            batches.push_back(changes);
        });

    state.setDocumentKindAndActiveZoomSnapshot(kiriview::DocumentSessionKind::Video,
        kiriview::ActiveZoomSnapshot { true, true, 67, false });

    QCOMPARE(state.documentKind(), kiriview::DocumentSessionKind::Video);
    QCOMPARE(batches.size(), std::size_t(0));

    state.setDocumentKindAndActiveZoomSnapshot(kiriview::DocumentSessionKind::Video,
        kiriview::ActiveZoomSnapshot { true, true, 67, false });
    QCOMPARE(batches.size(), std::size_t(0));
}

void TestDocumentSessionState::activeZoomReadoutPublishesThroughSnapshotCommit()
{
    std::vector<kiriview::DocumentSessionChange> changes;
    kiriview::DocumentSessionState state(
        [&changes](const std::vector<kiriview::DocumentSessionChange>& publishedChanges) {
            changes.insert(changes.end(), publishedChanges.cbegin(), publishedChanges.cend());
        });

    kiriview::DocumentSessionPublicSnapshotInput input;
    input.session.documentKind = kiriview::DocumentSessionKind::Image;
    input.image.readyForInformation = true;
    input.image.completeAuthoritativeDisplayAvailable = true;
    input.image.zoomPercentKnown = true;
    input.image.zoomPercent = 125.0;
    state.updatePublicSnapshot(input);

    QVERIFY(state.activeZoomSnapshot().available);
    QVERIFY(state.activeZoomSnapshot().known);
    QCOMPARE(state.activeZoomSnapshot().percent, 125.0);
    QCOMPARE(changes.size(), std::size_t(4));
    QCOMPARE(changes.at(0), kiriview::DocumentSessionChange::PublicProjectionRevision);
    QCOMPARE(changes.at(2), kiriview::DocumentSessionChange::ActiveZoomReadout);
    QCOMPARE(changes.at(3), kiriview::DocumentSessionChange::ActiveMediaReadiness);

    state.updatePublicSnapshot(input);
    QCOMPARE(changes.size(), std::size_t(4));

    input.image.zoomPercent = 150.0;
    state.updatePublicSnapshot(input);
    QCOMPARE(changes.size(), std::size_t(6));
    QCOMPARE(changes.at(5), kiriview::DocumentSessionChange::ActiveZoomReadout);
    QCOMPARE(state.activeZoomSnapshot().percent, 150.0);
}

void TestDocumentSessionState::fileDeletionProgressPublishesThroughSnapshotCommit()
{
    std::vector<std::vector<kiriview::DocumentSessionChange>> batches;
    kiriview::DocumentSessionState state(
        [&batches](const std::vector<kiriview::DocumentSessionChange>& changes) {
            batches.push_back(changes);
        });

    state.setFileDeletionInProgress(true);

    QVERIFY(state.fileDeletionInProgress());
    QCOMPARE(batches.size(), std::size_t(0));

    kiriview::DocumentSessionPublicSnapshotInput input;
    input.session.fileDeletionInProgress = true;
    QVERIFY(state.updatePublicSnapshot(input));
    QCOMPARE(batches.size(), std::size_t(1));
    QCOMPARE(batches.back().size(), std::size_t(2));
    QCOMPARE(batches.back().at(0), kiriview::DocumentSessionChange::PublicProjectionRevision);
    QCOMPARE(batches.back().at(1), kiriview::DocumentSessionChange::FileDeletionInProgress);

    state.setFileDeletionInProgress(true);
    QCOMPARE(batches.size(), std::size_t(1));
}

void TestDocumentSessionState::directMediaNavigationSnapshotOwnsBoundaryAndCandidates()
{
    std::vector<kiriview::DocumentSessionChange> changes;
    kiriview::DocumentSessionState state(
        [&changes](const std::vector<kiriview::DocumentSessionChange>& publishedChanges) {
            changes.insert(changes.end(), publishedChanges.cbegin(), publishedChanges.cend());
        });

    kiriview::DirectMediaNavigationBoundaryState boundary {
        true,
        false,
        false,
        true,
        2,
        2,
    };
    const QUrl firstUrl = QUrl::fromLocalFile(QStringLiteral("/media/01.png"));
    const QUrl secondUrl = QUrl::fromLocalFile(QStringLiteral("/media/02.mp4"));
    state.setDirectMediaNavigation(boundary, true,
        {
            directMediaNavigationCandidate(firstUrl),
            directMediaNavigationCandidate(secondUrl),
        });

    QVERIFY(state.directMediaNavigationKnown());
    QCOMPARE(state.directMediaNavigationState().currentNumber, 2);
    QCOMPARE(state.directMediaNavigationCandidates().size(), std::size_t(2));
    QCOMPARE(state.directMediaNavigationCandidates().at(0).url, firstUrl);
    QCOMPARE(state.directMediaNavigationCandidates().at(1).url, secondUrl);
    QCOMPARE(changes.size(), std::size_t(0));

    state.setDirectMediaNavigation(boundary, true,
        {
            directMediaNavigationCandidate(firstUrl),
            directMediaNavigationCandidate(secondUrl),
        });
    QCOMPARE(changes.size(), std::size_t(0));

    boundary.canOpenNext = true;
    state.setDirectMediaNavigation(boundary, true,
        {
            directMediaNavigationCandidate(firstUrl),
            directMediaNavigationCandidate(secondUrl),
        });
    QCOMPARE(state.directMediaNavigationState().canOpenNext, true);
    QCOMPARE(changes.size(), std::size_t(0));

    state.setDirectMediaNavigation({}, false, {});
    QVERIFY(!state.directMediaNavigationKnown());
    QCOMPARE(state.directMediaNavigationState().currentNumber, 0);
    QVERIFY(state.directMediaNavigationCandidates().empty());
}

void TestDocumentSessionState::directMediaCandidateSnapshotReusesRowsWhenOnlyCurrentFactsChange()
{
    kiriview::DocumentSessionState state;

    const QUrl firstUrl = QUrl::fromLocalFile(QStringLiteral("/media/01.png"));
    const QUrl secondUrl = QUrl::fromLocalFile(QStringLiteral("/media/02.mp4"));
    QVERIFY(state.setDirectVideoCursor({ firstUrl, {}, firstUrl }));

    kiriview::DirectMediaNavigationBoundaryState boundary {
        false,
        true,
        true,
        false,
        1,
        2,
    };
    state.setDirectMediaNavigation(boundary, true,
        {
            directMediaNavigationCandidate(firstUrl),
            directMediaNavigationCandidate(secondUrl),
        });

    const kiriview::DirectMediaNavigationCandidateSnapshot firstSnapshot
        = state.directMediaNavigationCandidateSnapshot();
    QVERIFY(firstSnapshot.source == state.directMediaScope());
    QVERIFY(firstSnapshot.candidates != nullptr);
    QCOMPARE(firstSnapshot.revision, quint64(1));
    QCOMPARE(firstSnapshot.boundaryState.currentNumber, 1);
    QCOMPARE(firstSnapshot.boundaryState.count, 2);
    QVERIFY(firstSnapshot.known);

    boundary.canOpenPrevious = true;
    boundary.canOpenNext = false;
    boundary.currentNumber = 2;
    state.setDirectMediaNavigation(boundary, true,
        {
            directMediaNavigationCandidate(firstUrl),
            directMediaNavigationCandidate(secondUrl),
        });

    const kiriview::DirectMediaNavigationCandidateSnapshot currentFactsSnapshot
        = state.directMediaNavigationCandidateSnapshot();
    QCOMPARE(currentFactsSnapshot.revision, firstSnapshot.revision);
    QVERIFY(currentFactsSnapshot.candidates == firstSnapshot.candidates);
    QCOMPARE(currentFactsSnapshot.boundaryState.currentNumber, 2);

    state.setDirectMediaNavigation(boundary, true,
        {
            directMediaNavigationCandidate(firstUrl, 9),
            directMediaNavigationCandidate(secondUrl),
        });
    const kiriview::DirectMediaNavigationCandidateSnapshot freshnessSnapshot
        = state.directMediaNavigationCandidateSnapshot();
    QCOMPARE(freshnessSnapshot.revision, firstSnapshot.revision + 1);
    QVERIFY(freshnessSnapshot.candidates != firstSnapshot.candidates);

    const QUrl thirdUrl = QUrl::fromLocalFile(QStringLiteral("/media/03.png"));
    state.setDirectMediaNavigation(boundary, true,
        {
            directMediaNavigationCandidate(firstUrl),
            directMediaNavigationCandidate(thirdUrl),
        });

    const kiriview::DirectMediaNavigationCandidateSnapshot changedRowsSnapshot
        = state.directMediaNavigationCandidateSnapshot();
    QCOMPARE(changedRowsSnapshot.revision, firstSnapshot.revision + 2);
    QVERIFY(changedRowsSnapshot.candidates != firstSnapshot.candidates);
    QCOMPARE(changedRowsSnapshot.candidates->at(1).url, thirdUrl);
}

void TestDocumentSessionState::publicSnapshotCommitsProjectionValuesBeforePublishing()
{
    std::vector<std::vector<kiriview::DocumentSessionChange>> batches;
    kiriview::DocumentSessionState* stateDuringCallback = nullptr;
    kiriview::DocumentSessionState state(
        [&batches, &stateDuringCallback](
            const std::vector<kiriview::DocumentSessionChange>& publishedChanges) {
            batches.push_back(publishedChanges);
            QVERIFY(stateDuringCallback != nullptr);
            QCOMPARE(stateDuringCallback->activeNavigationSourceKind(),
                kiriview::ActiveNavigationSourceKind::ImageDocumentPages);
            QCOMPARE(stateDuringCallback->activeNavigationBoundaryScope(),
                kiriview::ActiveNavigationBoundaryScope::ImageDocumentPage);
            QCOMPARE(stateDuringCallback->activeNavigationSnapshot().currentNumber, 2);
            QCOMPARE(stateDuringCallback->activeNavigationSnapshot().count, 4);
            QCOMPARE(stateDuringCallback->windowTitleSubject(), QStringLiteral("book.cbz – 2/4"));
            QVERIFY(stateDuringCallback->displayedMediaOpenWithAvailable());
            QVERIFY(stateDuringCallback->displayedFileDeletionAvailable());
        });
    stateDuringCallback = &state;

    kiriview::DocumentSessionPublicProjectionInput input;
    input.documentKind = kiriview::DocumentSessionKind::Image;
    input.imageSourceMayRepresentDocument = true;
    input.imageDocumentPageNavigation
        = kiriview::ImageDocumentPageActiveNavigationSnapshot { .known = true,
              .canOpenPrevious = true,
              .canOpenNext = true,
              .atKnownFirst = false,
              .atKnownLast = false,
              .currentNumber = 2,
              .count = 4 };
    input.imageWindowTitleFileName = QStringLiteral("book.cbz");
    input.imageReadyForDeletion = true;
    input.displayedMediaOpenWithAvailable = true;

    state.updatePublicSnapshot(snapshotInputForProjection(input));

    QCOMPARE(batches.size(), std::size_t(1));
    QCOMPARE(batches.back().size(), std::size_t(6));
    QCOMPARE(batches.back().at(0), kiriview::DocumentSessionChange::PublicProjectionRevision);
    QCOMPARE(batches.back().at(1), kiriview::DocumentSessionChange::DocumentKind);
    QCOMPARE(batches.back().at(2), kiriview::DocumentSessionChange::ActiveNavigation);
    QCOMPARE(batches.back().at(3), kiriview::DocumentSessionChange::WindowTitleSubject);
    QCOMPARE(batches.back().at(4), kiriview::DocumentSessionChange::FileDeletionAvailability);
    QCOMPARE(batches.back().at(5), kiriview::DocumentSessionChange::OpenWithAvailability);

    state.updatePublicSnapshot(snapshotInputForProjection(input));
    QCOMPARE(batches.size(), std::size_t(1));
}

void TestDocumentSessionState::publicSnapshotOnlyNotifiesChangedProjectionOutputs()
{
    std::vector<std::vector<kiriview::DocumentSessionChange>> batches;
    kiriview::DocumentSessionState state(
        [&batches](const std::vector<kiriview::DocumentSessionChange>& changes) {
            batches.push_back(changes);
        });

    kiriview::DocumentSessionPublicProjectionInput input;
    input.documentKind = kiriview::DocumentSessionKind::Video;
    input.directMediaNavigation = kiriview::DirectMediaActiveNavigationInput {
        .boundaryState = kiriview::DirectMediaNavigationBoundaryState { .canOpenPrevious = false,
            .canOpenNext = false,
            .atKnownFirst = true,
            .atKnownLast = true,
            .currentNumber = 1,
            .count = 1 },
        .known = true,
    };
    input.videoSourcePresent = true;
    input.displayedMediaOpenWithAvailable = true;

    state.updatePublicSnapshot(snapshotInputForProjection(input));
    QCOMPARE(batches.size(), std::size_t(1));

    input.documentKind = kiriview::DocumentSessionKind::Image;
    input.directMediaNavigation = {};
    input.imageSourceMayRepresentDocument = true;
    input.imageDocumentPageNavigation
        = kiriview::ImageDocumentPageActiveNavigationSnapshot { .known = true,
              .canOpenPrevious = false,
              .canOpenNext = false,
              .atKnownFirst = true,
              .atKnownLast = true,
              .currentNumber = 1,
              .count = 1 };
    input.imageReadyForDeletion = true;
    input.videoSourcePresent = false;
    state.updatePublicSnapshot(snapshotInputForProjection(input));

    QCOMPARE(batches.size(), std::size_t(2));
    QVERIFY(std::find(batches.back().cbegin(), batches.back().cend(),
                kiriview::DocumentSessionChange::PublicProjectionRevision)
        != batches.back().cend());
    QVERIFY(std::find(batches.back().cbegin(), batches.back().cend(),
                kiriview::DocumentSessionChange::DocumentKind)
        != batches.back().cend());
    QVERIFY(std::find(batches.back().cbegin(), batches.back().cend(),
                kiriview::DocumentSessionChange::ActiveNavigation)
        != batches.back().cend());
    QCOMPARE(state.activeNavigationBoundaryScope(),
        kiriview::ActiveNavigationBoundaryScope::ImageDocumentPage);

    input.imageReadyForDeletion = false;
    state.updatePublicSnapshot(snapshotInputForProjection(input));

    QCOMPARE(batches.size(), std::size_t(3));
    QCOMPARE(batches.back().size(), std::size_t(2));
    QCOMPARE(batches.back().at(0), kiriview::DocumentSessionChange::PublicProjectionRevision);
    QCOMPARE(batches.back().at(1), kiriview::DocumentSessionChange::FileDeletionAvailability);
    QVERIFY(!state.displayedFileDeletionAvailable());

    input.displayedMediaOpenWithAvailable = false;
    state.updatePublicSnapshot(snapshotInputForProjection(input));

    QCOMPARE(batches.size(), std::size_t(4));
    QCOMPARE(batches.back().size(), std::size_t(2));
    QCOMPARE(batches.back().at(0), kiriview::DocumentSessionChange::PublicProjectionRevision);
    QCOMPARE(batches.back().at(1), kiriview::DocumentSessionChange::OpenWithAvailability);
    QVERIFY(!state.displayedMediaOpenWithAvailable());

    state.updatePublicSnapshot(snapshotInputForProjection(input));
    QCOMPARE(batches.size(), std::size_t(4));
}

void TestDocumentSessionState::publicSnapshotCommitsOneRevisionedBatch()
{
    std::vector<std::vector<kiriview::DocumentSessionChange>> batches;
    kiriview::DocumentSessionState* stateDuringCallback = nullptr;
    kiriview::DocumentSessionState state(
        [&batches, &stateDuringCallback](
            const std::vector<kiriview::DocumentSessionChange>& publishedChanges) {
            batches.push_back(publishedChanges);
            QVERIFY(stateDuringCallback != nullptr);
            QCOMPARE(stateDuringCallback->publicSnapshot().revision, quint64(1));
            QCOMPARE(stateDuringCallback->sourceUrl(),
                QUrl::fromLocalFile(QStringLiteral("/media/01.png")));
            QCOMPARE(stateDuringCallback->documentKind(), kiriview::DocumentSessionKind::Image);
            QCOMPARE(stateDuringCallback->activeZoomSnapshot().percent, 125.0);
            QCOMPARE(stateDuringCallback->activeNavigationSnapshot().currentNumber, 1);
            QCOMPARE(stateDuringCallback->windowTitleSubject(), QStringLiteral("01.png – 640×480"));
            QVERIFY(stateDuringCallback->displayedFileDeletionAvailable());
            QVERIFY(stateDuringCallback->displayedMediaOpenWithAvailable());
        });
    stateDuringCallback = &state;

    kiriview::DocumentSessionPublicSnapshotInput input;
    input.inputRevision = 12;
    input.session.sourceUrl = QUrl::fromLocalFile(QStringLiteral("/media/01.png"));
    input.session.documentKind = kiriview::DocumentSessionKind::Image;
    input.session.directImageLoadMayUseImageDocumentSourceScope = true;
    input.session.directMediaNavigation = kiriview::DirectMediaActiveNavigationInput {
        .boundaryState = kiriview::DirectMediaNavigationBoundaryState { .canOpenPrevious = false,
            .canOpenNext = false,
            .atKnownFirst = true,
            .atKnownLast = true,
            .currentNumber = 1,
            .count = 1 },
        .known = true,
    };
    input.image.windowTitleFileName = QStringLiteral("01.png");
    input.image.directMediaSize = QSize(640, 480);
    input.image.readyForInformation = true;
    input.image.completeAuthoritativeDisplayAvailable = true;
    input.image.readyForDeletion = true;
    input.image.zoomPercentKnown = true;
    input.image.zoomPercent = 125.0;
    input.operations.displayedMediaOpenWithAvailable = true;

    QVERIFY(state.updatePublicSnapshot(input));

    QCOMPARE(batches.size(), std::size_t(1));
    QCOMPARE(batches.back().size(), std::size_t(9));
    QCOMPARE(batches.back().at(0), kiriview::DocumentSessionChange::PublicProjectionRevision);
    QCOMPARE(batches.back().at(1), kiriview::DocumentSessionChange::SourceUrl);
    QCOMPARE(batches.back().at(2), kiriview::DocumentSessionChange::DocumentKind);
    QCOMPARE(batches.back().at(3), kiriview::DocumentSessionChange::ActiveZoomReadout);
    QCOMPARE(batches.back().at(4), kiriview::DocumentSessionChange::ActiveMediaReadiness);
    QCOMPARE(batches.back().at(5), kiriview::DocumentSessionChange::ActiveNavigation);
    QCOMPARE(batches.back().at(6), kiriview::DocumentSessionChange::WindowTitleSubject);
    QCOMPARE(batches.back().at(7), kiriview::DocumentSessionChange::FileDeletionAvailability);
    QCOMPARE(batches.back().at(8), kiriview::DocumentSessionChange::OpenWithAvailability);
    QCOMPARE(state.publicSnapshot().inputRevision, quint64(12));
}

void TestDocumentSessionState::unchangedPublicSnapshotDoesNotAdvanceRevision()
{
    std::vector<std::vector<kiriview::DocumentSessionChange>> batches;
    kiriview::DocumentSessionState state(
        [&batches](const std::vector<kiriview::DocumentSessionChange>& changes) {
            batches.push_back(changes);
        });

    kiriview::DocumentSessionPublicSnapshotInput input;
    input.inputRevision = 3;
    input.session.sourceUrl = QUrl::fromLocalFile(QStringLiteral("/media/clip.mp4"));
    input.session.documentKind = kiriview::DocumentSessionKind::Video;
    input.video.sourcePresent = true;

    QVERIFY(state.updatePublicSnapshot(input));
    QCOMPARE(state.publicSnapshot().revision, quint64(1));
    QVERIFY(!state.updatePublicSnapshot(input));
    QCOMPARE(state.publicSnapshot().revision, quint64(1));
    QCOMPARE(batches.size(), std::size_t(1));
}

void TestDocumentSessionState::toolbarPresentationInputsAdvancePublicRevision()
{
    std::vector<std::vector<kiriview::DocumentSessionChange>> batches;
    kiriview::DocumentSessionState state(
        [&batches](const std::vector<kiriview::DocumentSessionChange>& changes) {
            batches.push_back(changes);
        });
    kiriview::DocumentSessionPublicSnapshotInput input;
    input.session.documentKind = kiriview::DocumentSessionKind::Image;
    input.image.readyForInformation = true;
    input.image.completeAuthoritativeDisplayAvailable = true;
    input.image.zoomPercentKnown = true;
    input.image.zoomPercent = 100.0;
    input.image.minimumManualZoomPercent = 10;
    input.image.maximumManualZoomPercent = 2'000;

    QVERIFY(state.updatePublicSnapshot(input));
    QVERIFY(!state.updatePublicSnapshot(input));

    input.image.maximumManualZoomPercent = 3'000;
    QVERIFY(state.updatePublicSnapshot(input));
    QCOMPARE(state.publicSnapshot().activeZoom.maximumManualPercent, 3'000);

    input.image.fitModeSelection = kiriview::ImageFitModeSelection::FitHeight;
    QVERIFY(state.updatePublicSnapshot(input));
    QCOMPARE(state.publicSnapshot().actionState.imageFitModeSelection,
        kiriview::ImageFitModeSelection::FitHeight);

    QCOMPARE(state.publicSnapshot().revision, quint64(3));
    QCOMPARE(batches.size(), std::size_t(3));
    QCOMPARE(batches.at(1),
        (std::vector<kiriview::DocumentSessionChange> {
            kiriview::DocumentSessionChange::PublicProjectionRevision,
            kiriview::DocumentSessionChange::ActiveZoomReadout,
        }));
    QCOMPARE(batches.at(2),
        (std::vector<kiriview::DocumentSessionChange> {
            kiriview::DocumentSessionChange::PublicProjectionRevision,
        }));
}

void TestDocumentSessionState::mediaInformationIsRetainedOnlyDuringImageReplacement()
{
    kiriview::DocumentSessionState state(
        [](const std::vector<kiriview::DocumentSessionChange>&) { });
    const QUrl firstUrl = QUrl::fromLocalFile(QStringLiteral("/media/01.png"));
    const QUrl secondUrl = QUrl::fromLocalFile(QStringLiteral("/media/02.png"));
    kiriview::DocumentSessionPublicSnapshotInput ready;
    ready.session.documentKind = kiriview::DocumentSessionKind::Image;
    ready.image.sourceUrl = firstUrl;
    ready.image.displayedUrl = firstUrl;
    ready.image.readyForInformation = true;
    ready.image.completeAuthoritativeDisplayAvailable = true;
    QVERIFY(state.updatePublicSnapshot(ready));
    QVERIFY(!state.mediaInformationSnapshot().retained);
    QVERIFY(state.mediaInformationSnapshot().loadingTitle.isEmpty());

    kiriview::DocumentSessionPublicSnapshotInput loading = ready;
    loading.image.sourceUrl = secondUrl;
    loading.image.displayedUrl = {};
    loading.image.readyForInformation = false;
    loading.image.loading = true;
    // A second update while loading must not lose the retained information.
    for (const bool sourceMayRepresentDocument : { false, true }) {
        loading.image.sourceMayRepresentDocument = sourceMayRepresentDocument;
        QVERIFY(state.updatePublicSnapshot(loading));
        QVERIFY(state.mediaInformationSnapshot().available);
        QVERIFY(state.mediaInformationSnapshot().retained);
        QCOMPARE(state.mediaInformationSnapshot().title, QStringLiteral("01.png"));
        QCOMPARE(state.mediaInformationSnapshot().loadingTitle, QStringLiteral("02.png"));
    }

    kiriview::DocumentSessionPublicSnapshotInput failed = loading;
    failed.image.loading = false;
    failed.image.error = true;
    QVERIFY(state.updatePublicSnapshot(failed));
    QVERIFY(!state.mediaInformationSnapshot().available);
    QVERIFY(!state.mediaInformationSnapshot().retained);
    QVERIFY(state.mediaInformationSnapshot().loadingTitle.isEmpty());

    // The failed target left nothing to retain.
    QVERIFY(state.updatePublicSnapshot(loading));
    QVERIFY(!state.mediaInformationSnapshot().available);
    QCOMPARE(state.mediaInformationSnapshot().loadingTitle, QStringLiteral("02.png"));
}

void TestDocumentSessionState::publishDeduplicatesChangesInOrder()
{
    std::vector<kiriview::DocumentSessionChange> changes;
    kiriview::DocumentSessionState state(
        [&changes](const std::vector<kiriview::DocumentSessionChange>& publishedChanges) {
            changes = publishedChanges;
        });

    state.publish({ kiriview::DocumentSessionChange::ErrorString,
        kiriview::DocumentSessionChange::SourceUrl, kiriview::DocumentSessionChange::ErrorString });

    QCOMPARE(changes.size(), std::size_t(2));
    QCOMPARE(changes.at(0), kiriview::DocumentSessionChange::ErrorString);
    QCOMPARE(changes.at(1), kiriview::DocumentSessionChange::SourceUrl);
}

QTEST_GUILESS_MAIN(TestDocumentSessionState)

#include "tst_documentsessionstate.moc"
