// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "session/documentsessionpublicprojection.h"

#include <QObject>
#include <QSize>
#include <QTest>
#include <QUrl>

class TestDocumentSessionPublicProjection : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void emptySessionProjectsUnavailableNavigationAndEmptyTitle();
    void directImageProjectsDirectMediaNavigationAndIntrinsicSizeTitle();
    void archiveImageProjectsPageNavigationAndCounterTitle();
    void openedCollectionVideoProjectsImagePageNavigationAndCollectionTitle();
    void openedCollectionVideoPublicSnapshotKeepsCollectionToolbarScope();
    void deletionMasksNavigationDispatchWithoutDroppingTitleCounter();
    void imageDeletionAvailabilityRequiresReadyImageWithoutPendingReplacement();
    void videoDeletionAvailabilityRequiresSourceWithoutError();
    void deletionProgressSuppressesDeletionAvailability();
    void pendingImageNavigationKeepsVisibleImageInformationWithoutReadyAffordances();
    void readyLeafWithoutMatchedAuthoritativeDisplayIsNotActive();
    void loadingImageProjectsAuthoritativeReplacementFallback();
    void publicSnapshotProjectsRevisionedMixedMediaState();
    void actionStateSnapshotCommitsSessionImageAndVideoFacts();
};

void TestDocumentSessionPublicProjection::emptySessionProjectsUnavailableNavigationAndEmptyTitle()
{
    const kiriview::DocumentSessionPublicProjection projection
        = kiriview::projectDocumentSessionPublicState({});

    QCOMPARE(projection.sourceKind, kiriview::ActiveNavigationSourceKind::None);
    QCOMPARE(projection.boundaryScope, kiriview::ActiveNavigationBoundaryScope::None);
    QVERIFY(!projection.activeNavigation.available);
    QCOMPARE(projection.windowTitleSubject, QString());
    QVERIFY(!projection.displayedFileDeletionAvailable);
}

void TestDocumentSessionPublicProjection::
    directImageProjectsDirectMediaNavigationAndIntrinsicSizeTitle()
{
    const kiriview::DocumentSessionPublicProjection projection
        = kiriview::projectDocumentSessionPublicState(
            kiriview::DocumentSessionPublicProjectionInput {
                kiriview::DocumentSessionKind::Image,
                true,
                false,
                false,
                kiriview::DirectMediaActiveNavigationInput {
                    .boundaryState
                    = kiriview::DirectMediaNavigationBoundaryState { .canOpenPrevious = false,
                        .canOpenNext = true,
                        .atKnownFirst = true,
                        .atKnownLast = false,
                        .currentNumber = 1,
                        .count = 3 },
                    .known = true,
                },
                {},
                QStringLiteral("01.png"),
                QSize(640, 480),
                {},
                {},
                true,
                false,
                false,
                false,
            });

    QCOMPARE(projection.sourceKind, kiriview::ActiveNavigationSourceKind::OrdinaryDirectMedia);
    QCOMPARE(projection.boundaryScope, kiriview::ActiveNavigationBoundaryScope::DirectMedia);
    QVERIFY(projection.activeNavigation.known);
    QVERIFY(projection.activeNavigation.canOpenNext);
    QCOMPARE(projection.activeNavigation.currentNumber, 1);
    QCOMPARE(projection.activeNavigation.count, 3);
    QCOMPARE(projection.windowTitleSubject, QStringLiteral("01.png – 640×480"));
    QVERIFY(projection.displayedFileDeletionAvailable);
}

void TestDocumentSessionPublicProjection::archiveImageProjectsPageNavigationAndCounterTitle()
{
    const kiriview::DocumentSessionPublicProjection projection
        = kiriview::projectDocumentSessionPublicState(
            kiriview::DocumentSessionPublicProjectionInput {
                kiriview::DocumentSessionKind::Image,
                false,
                true,
                false,
                {},
                kiriview::ImageDocumentPageActiveNavigationSnapshot { .known = true,
                    .canOpenPrevious = true,
                    .canOpenNext = true,
                    .atKnownFirst = false,
                    .atKnownLast = false,
                    .currentNumber = 2,
                    .count = 5 },
                QStringLiteral("book.cbz"),
                QSize(640, 480),
                {},
                {},
                true,
                false,
                false,
                false,
            });

    QCOMPARE(projection.sourceKind, kiriview::ActiveNavigationSourceKind::ImageDocumentPages);
    QCOMPARE(projection.boundaryScope, kiriview::ActiveNavigationBoundaryScope::ImageDocumentPage);
    QVERIFY(projection.activeNavigation.known);
    QVERIFY(projection.activeNavigation.canOpenPrevious);
    QVERIFY(projection.activeNavigation.canOpenNext);
    QCOMPARE(projection.activeNavigation.currentNumber, 2);
    QCOMPARE(projection.activeNavigation.count, 5);
    QCOMPARE(projection.windowTitleSubject, QStringLiteral("book.cbz – 2/5"));
    QVERIFY(projection.displayedFileDeletionAvailable);
}

void TestDocumentSessionPublicProjection::
    openedCollectionVideoProjectsImagePageNavigationAndCollectionTitle()
{
    kiriview::DocumentSessionPublicProjectionInput input;
    input.documentKind = kiriview::DocumentSessionKind::Video;
    input.openedCollectionVideoActive = true;
    input.imageDocumentPageNavigation = kiriview::ImageDocumentPageActiveNavigationSnapshot {
        true,
        true,
        false,
        false,
        true,
        3,
        5,
    };
    input.imageWindowTitleFileName = QStringLiteral("book.cbz");
    input.videoWindowTitleFileName = QStringLiteral("clip.mp4");
    input.videoDirectMediaSize = QSize(1920, 1080);
    input.videoSourcePresent = true;

    const kiriview::DocumentSessionPublicProjection projection
        = kiriview::projectDocumentSessionPublicState(input);

    QCOMPARE(projection.sourceKind, kiriview::ActiveNavigationSourceKind::ImageDocumentPages);
    QCOMPARE(projection.boundaryScope, kiriview::ActiveNavigationBoundaryScope::ImageDocumentPage);
    QVERIFY(projection.activeNavigation.known);
    QVERIFY(projection.activeNavigation.canOpenPrevious);
    QVERIFY(!projection.activeNavigation.canOpenNext);
    QCOMPARE(projection.activeNavigation.currentNumber, 3);
    QCOMPARE(projection.activeNavigation.count, 5);
    QCOMPARE(projection.windowTitleSubject, QStringLiteral("book.cbz – 3/5"));
    QVERIFY(projection.displayedFileDeletionAvailable);
}

void TestDocumentSessionPublicProjection::
    openedCollectionVideoPublicSnapshotKeepsCollectionToolbarScope()
{
    kiriview::DocumentSessionPublicSnapshotInput input;
    input.inputRevision = 8;
    input.session.sourceUrl = QUrl(QStringLiteral("zip:///books/book.cbz!/02.mp4"));
    input.session.documentKind = kiriview::DocumentSessionKind::Video;
    input.session.openedCollectionVideoActive = true;
    input.image.sourceUrl = input.session.sourceUrl;
    input.image.sourceKind = kiriview::ImageDocumentPageKind::Video;
    input.image.openedCollectionScopeActive = true;
    input.image.windowTitleFileName = QStringLiteral("book.cbz");
    input.image.pageNavigation = kiriview::ImageDocumentPageActiveNavigationSnapshot {
        true,
        true,
        true,
        false,
        false,
        2,
        4,
    };
    input.image.twoPageModeEnabled = true;
    input.image.twoPageModeAvailable = true;
    input.image.rightToLeftReadingEnabled = true;
    input.image.rightToLeftReadingAvailable = true;
    input.image.fitModeSelected = true;
    input.image.fitModeSelection = kiriview::ImageFitModeSelection::FitHeight;
    input.video.sourceUrl = input.session.sourceUrl;
    input.video.windowTitleFileName = QStringLiteral("02.mp4");
    input.video.sourcePresent = true;
    input.video.ready = true;
    input.video.hasVideo = true;
    input.video.zoomPercentKnown = true;
    input.video.zoomPercent = 71;

    const kiriview::DocumentSessionPublicSnapshot snapshot
        = kiriview::projectDocumentSessionPublicSnapshot(input, 4);

    QCOMPARE(snapshot.documentKind, kiriview::DocumentSessionKind::Video);
    QVERIFY(snapshot.activeImageOpenedCollectionScopeActive);
    QVERIFY(!snapshot.activeImageReady);
    QVERIFY(snapshot.activeVideoReady);
    QVERIFY(snapshot.actionAvailability.twoPageModeActive);
    QVERIFY(snapshot.actionAvailability.twoPageModeAvailable);
    QVERIFY(snapshot.actionAvailability.rightToLeftReadingActive);
    QVERIFY(snapshot.actionAvailability.rightToLeftReadingAvailable);
    QVERIFY(snapshot.activeImageRightToLeftReadingActive);
    QVERIFY(snapshot.actionAvailability.fitModeSelected);
    QCOMPARE(
        snapshot.actionState.imageFitModeSelection, kiriview::ImageFitModeSelection::FitHeight);
    QVERIFY(!snapshot.actionAvailability.imageReady);
    QVERIFY(snapshot.activeZoom.available);
    QVERIFY(snapshot.activeZoom.known);
    QCOMPARE(snapshot.activeZoom.percent, 71.0);
    QVERIFY(!snapshot.activeZoom.editable);
    QCOMPARE(
        snapshot.projection.sourceKind, kiriview::ActiveNavigationSourceKind::ImageDocumentPages);
    QCOMPARE(snapshot.projection.activeNavigation.currentNumber, 2);
    QCOMPARE(snapshot.projection.activeNavigation.count, 4);
    QCOMPARE(snapshot.projection.windowTitleSubject, QStringLiteral("book.cbz – 2/4"));
}

void TestDocumentSessionPublicProjection::
    deletionMasksNavigationDispatchWithoutDroppingTitleCounter()
{
    const kiriview::DocumentSessionPublicProjection projection
        = kiriview::projectDocumentSessionPublicState(
            kiriview::DocumentSessionPublicProjectionInput {
                kiriview::DocumentSessionKind::Video,
                false,
                false,
                true,
                kiriview::DirectMediaActiveNavigationInput {
                    .boundaryState
                    = kiriview::DirectMediaNavigationBoundaryState { .canOpenPrevious = true,
                        .canOpenNext = true,
                        .atKnownFirst = false,
                        .atKnownLast = false,
                        .currentNumber = 2,
                        .count = 4 },
                    .known = true,
                },
                {},
                {},
                {},
                QStringLiteral("clip.mp4"),
                QSize(1920, 1080),
                false,
                false,
                true,
                false,
            });

    QCOMPARE(projection.sourceKind, kiriview::ActiveNavigationSourceKind::OrdinaryDirectMedia);
    QVERIFY(projection.activeNavigation.known);
    QVERIFY(!projection.activeNavigation.editable);
    QVERIFY(!projection.activeNavigation.canOpenPrevious);
    QVERIFY(!projection.activeNavigation.canOpenNext);
    QCOMPARE(projection.activeNavigation.currentNumber, 2);
    QCOMPARE(projection.activeNavigation.count, 4);
    QCOMPARE(projection.windowTitleSubject, QStringLiteral("clip.mp4 – 1920×1080"));
    QVERIFY(!projection.displayedFileDeletionAvailable);
}

void TestDocumentSessionPublicProjection::
    imageDeletionAvailabilityRequiresReadyImageWithoutPendingReplacement()
{
    kiriview::DocumentSessionPublicProjectionInput input;
    input.documentKind = kiriview::DocumentSessionKind::Image;
    input.imageReadyForDeletion = true;

    kiriview::DocumentSessionPublicProjection projection
        = kiriview::projectDocumentSessionPublicState(input);
    QVERIFY(projection.displayedFileDeletionAvailable);

    input.imageReadyForDeletion = false;
    projection = kiriview::projectDocumentSessionPublicState(input);
    QVERIFY(!projection.displayedFileDeletionAvailable);

    input.directImageLoadMayUseImageDocumentSourceScope = true;
    input.imageReadyForDeletion = true;
    input.directImageReplacementPending = true;
    projection = kiriview::projectDocumentSessionPublicState(input);
    QVERIFY(!projection.displayedFileDeletionAvailable);
}

void TestDocumentSessionPublicProjection::videoDeletionAvailabilityRequiresSourceWithoutError()
{
    kiriview::DocumentSessionPublicProjectionInput input;
    input.documentKind = kiriview::DocumentSessionKind::Video;
    input.videoSourcePresent = true;

    kiriview::DocumentSessionPublicProjection projection
        = kiriview::projectDocumentSessionPublicState(input);
    QVERIFY(projection.displayedFileDeletionAvailable);

    input.videoSourcePresent = false;
    projection = kiriview::projectDocumentSessionPublicState(input);
    QVERIFY(!projection.displayedFileDeletionAvailable);

    input.videoSourcePresent = true;
    input.videoError = true;
    projection = kiriview::projectDocumentSessionPublicState(input);
    QVERIFY(!projection.displayedFileDeletionAvailable);
}

void TestDocumentSessionPublicProjection::deletionProgressSuppressesDeletionAvailability()
{
    kiriview::DocumentSessionPublicProjectionInput input;
    input.documentKind = kiriview::DocumentSessionKind::Image;
    input.imageReadyForDeletion = true;
    input.fileDeletionInProgress = true;

    kiriview::DocumentSessionPublicProjection projection
        = kiriview::projectDocumentSessionPublicState(input);
    QVERIFY(!projection.displayedFileDeletionAvailable);
}

void TestDocumentSessionPublicProjection::
    pendingImageNavigationKeepsVisibleImageInformationWithoutReadyAffordances()
{
    const QUrl visibleUrl = QUrl::fromLocalFile(QStringLiteral("/media/visible.png"));
    kiriview::DocumentSessionPublicSnapshotInput input;
    input.inputRevision = 11;
    input.session.documentKind = kiriview::DocumentSessionKind::Image;
    input.image.displayedUrl = visibleUrl;
    input.image.directMediaSize = QSize(640, 480);
    input.image.zoomPercentKnown = true;
    input.image.zoomPercent = 125.0;
    input.image.fitModeSelection = kiriview::ImageFitModeSelection::FitWidth;
    input.image.minimumManualZoomPercent = 10;
    input.image.maximumManualZoomPercent = 2'000;
    input.image.pageNavigation = kiriview::ImageDocumentPageActiveNavigationSnapshot {
        true,
        true,
        true,
        false,
        false,
        2,
        5,
    };

    const kiriview::DocumentSessionPublicSnapshot snapshot
        = kiriview::projectDocumentSessionPublicSnapshot(input, 4);

    QVERIFY(!snapshot.activeImageReady);
    QVERIFY(!snapshot.actionAvailability.imageReady);
    QVERIFY(!snapshot.activeZoom.available);
    QVERIFY(!snapshot.activeZoom.known);
    QVERIFY(!snapshot.activeZoom.editable);
    QCOMPARE(snapshot.activeZoom.minimumManualPercent, 0);
    QCOMPARE(snapshot.activeZoom.maximumManualPercent, 0);
    QCOMPARE(
        snapshot.actionState.imagePresentationPhase, kiriview::ImagePresentationPhase::Unavailable);
    QCOMPARE(snapshot.actionState.imageFitModeSelection, kiriview::ImageFitModeSelection::FitWidth);
    QVERIFY(snapshot.mediaInformation.available);
    QCOMPARE(snapshot.mediaInformation.kind, kiriview::MediaInformationKind::Image);
    QCOMPARE(snapshot.mediaInformation.targetUrl, visibleUrl);
    QCOMPARE(snapshot.mediaInformation.summary, QStringLiteral("Image, 640×480 px"));
    QCOMPARE(snapshot.projection.activeNavigation.currentNumber, 2);
    QCOMPARE(snapshot.projection.activeNavigation.count, 5);
}

void TestDocumentSessionPublicProjection::readyLeafWithoutMatchedAuthoritativeDisplayIsNotActive()
{
    kiriview::DocumentSessionPublicSnapshotInput input;
    input.session.documentKind = kiriview::DocumentSessionKind::Image;
    input.image.readyForInformation = true;
    input.image.zoomPercentKnown = true;
    input.image.zoomPercent = 125.0;

    kiriview::DocumentSessionPublicSnapshot snapshot
        = kiriview::projectDocumentSessionPublicSnapshot(input, 1);

    QVERIFY(!snapshot.activeImageReady);
    QVERIFY(!snapshot.actionAvailability.imageReady);
    QVERIFY(!snapshot.activeZoom.available);
    QCOMPARE(
        snapshot.actionState.imagePresentationPhase, kiriview::ImagePresentationPhase::Unavailable);

    input.image.completeAuthoritativeDisplayAvailable = true;
    snapshot = kiriview::projectDocumentSessionPublicSnapshot(input, 2);

    QVERIFY(snapshot.activeImageReady);
    QVERIFY(snapshot.actionAvailability.imageReady);
    QVERIFY(snapshot.activeZoom.available);
    QCOMPARE(snapshot.actionState.imagePresentationPhase,
        kiriview::ImagePresentationPhase::CurrentAuthoritative);
}

void TestDocumentSessionPublicProjection::loadingImageProjectsAuthoritativeReplacementFallback()
{
    kiriview::DocumentSessionPublicSnapshotInput input;
    input.session.documentKind = kiriview::DocumentSessionKind::Image;
    input.image.loading = true;
    input.image.completeAuthoritativeDisplayAvailable = true;

    kiriview::DocumentSessionPublicSnapshot snapshot
        = kiriview::projectDocumentSessionPublicSnapshot(input, 1);
    QVERIFY(snapshot.activeImageReplacementFallbackAvailable);
    QVERIFY(!snapshot.activeImageReady);
    QCOMPARE(snapshot.actionState.imagePresentationPhase,
        kiriview::ImagePresentationPhase::RetainedPreviousAuthoritative);

    input.image.completeAuthoritativeDisplayAvailable = false;
    snapshot = kiriview::projectDocumentSessionPublicSnapshot(input, 2);
    QVERIFY(!snapshot.activeImageReplacementFallbackAvailable);
    QCOMPARE(
        snapshot.actionState.imagePresentationPhase, kiriview::ImagePresentationPhase::Unavailable);

    input.image.completeAuthoritativeDisplayAvailable = true;
    input.image.loading = false;
    snapshot = kiriview::projectDocumentSessionPublicSnapshot(input, 3);
    QVERIFY(!snapshot.activeImageReplacementFallbackAvailable);
    QCOMPARE(
        snapshot.actionState.imagePresentationPhase, kiriview::ImagePresentationPhase::Unavailable);

    input.image.loading = true;
    input.session.documentKind = kiriview::DocumentSessionKind::Video;
    snapshot = kiriview::projectDocumentSessionPublicSnapshot(input, 4);
    QVERIFY(!snapshot.activeImageReplacementFallbackAvailable);
    QCOMPARE(
        snapshot.actionState.imagePresentationPhase, kiriview::ImagePresentationPhase::Unavailable);

    input.session.documentKind = kiriview::DocumentSessionKind::Image;
    input.image.unsupportedOpenedCollectionVideo = true;
    snapshot = kiriview::projectDocumentSessionPublicSnapshot(input, 5);
    QVERIFY(!snapshot.activeImageReplacementFallbackAvailable);
    QCOMPARE(
        snapshot.actionState.imagePresentationPhase, kiriview::ImagePresentationPhase::Unavailable);

    input.image.unsupportedOpenedCollectionVideo = false;
    input.image.readyForInformation = true;
    snapshot = kiriview::projectDocumentSessionPublicSnapshot(input, 6);
    QVERIFY(snapshot.activeImageReady);
    QVERIFY(snapshot.activeImageReplacementFallbackAvailable);
    QCOMPARE(snapshot.actionState.imagePresentationPhase,
        kiriview::ImagePresentationPhase::CurrentAuthoritative);
}

void TestDocumentSessionPublicProjection::publicSnapshotProjectsRevisionedMixedMediaState()
{
    kiriview::DocumentSessionPublicSnapshotInput input;
    input.inputRevision = 7;
    input.session.sourceUrl = QUrl::fromLocalFile(QStringLiteral("/media/clip.mp4"));
    input.session.documentKind = kiriview::DocumentSessionKind::Video;
    input.session.directMediaNavigation = kiriview::DirectMediaActiveNavigationInput {
        .boundaryState = kiriview::DirectMediaNavigationBoundaryState { .canOpenPrevious = true,
            .canOpenNext = false,
            .atKnownFirst = false,
            .atKnownLast = true,
            .currentNumber = 2,
            .count = 2 },
        .known = true,
    };
    input.video.windowTitleFileName = QStringLiteral("clip.mp4");
    input.video.directMediaSize = QSize(1920, 1080);
    input.video.sourcePresent = true;
    input.video.ready = true;
    input.video.hasVideo = true;
    input.video.zoomPercentKnown = true;
    input.video.zoomPercent = 75;
    input.video.errorString = QStringLiteral("decode details");
    input.operations.displayedMediaOpenWithAvailable = true;

    const kiriview::DocumentSessionPublicSnapshot snapshot
        = kiriview::projectDocumentSessionPublicSnapshot(input, 3);

    QCOMPARE(snapshot.revision, quint64(3));
    QCOMPARE(snapshot.inputRevision, quint64(7));
    QCOMPARE(snapshot.sourceUrl, input.session.sourceUrl);
    QCOMPARE(snapshot.documentKind, kiriview::DocumentSessionKind::Video);
    QCOMPARE(snapshot.errorString, QStringLiteral("decode details"));
    QVERIFY(snapshot.activeZoom.available);
    QVERIFY(snapshot.activeZoom.known);
    QCOMPARE(snapshot.activeZoom.percent, 75.0);
    QVERIFY(!snapshot.activeZoom.editable);
    QCOMPARE(
        snapshot.projection.sourceKind, kiriview::ActiveNavigationSourceKind::OrdinaryDirectMedia);
    QCOMPARE(snapshot.projection.activeNavigation.currentNumber, 2);
    QCOMPARE(snapshot.projection.activeNavigation.count, 2);
    QCOMPARE(snapshot.projection.windowTitleSubject, QStringLiteral("clip.mp4 – 1920×1080"));
    QVERIFY(snapshot.projection.displayedFileDeletionAvailable);
    QVERIFY(snapshot.projection.displayedMediaOpenWithAvailable);
}

void TestDocumentSessionPublicProjection::actionStateSnapshotCommitsSessionImageAndVideoFacts()
{
    kiriview::DocumentSessionPublicSnapshotInput input;
    input.session.documentKind = kiriview::DocumentSessionKind::Image;
    input.session.fileDeletionInProgress = true;
    input.image.readyForInformation = true;
    input.image.completeAuthoritativeDisplayAvailable = true;
    input.image.zoomPercentKnown = true;
    input.image.zoomPercent = 125.0;
    input.image.minimumManualZoomPercent = 10;
    input.image.maximumManualZoomPercent = 2'000;
    input.image.viewportPannable = true;
    input.image.openedCollectionScopeActive = true;
    input.image.pageNavigation = kiriview::ImageDocumentPageActiveNavigationSnapshot {
        true,
        true,
        false,
        true,
        false,
        1,
        3,
    };

    kiriview::DocumentSessionPublicSnapshot snapshot
        = kiriview::projectDocumentSessionPublicSnapshot(input, 12);

    QVERIFY(snapshot.actionState.availability.imageReady);
    QVERIFY(snapshot.actionState.fileDeletionInProgress);
    QVERIFY(snapshot.actionState.imagePannable);
    QVERIFY(!snapshot.actionState.videoMode);
    QCOMPARE(snapshot.actionState.imagePresentationPhase,
        kiriview::ImagePresentationPhase::CurrentAuthoritative);
    QVERIFY(snapshot.actionState.activeZoom.available);
    QVERIFY(snapshot.actionState.activeZoom.known);
    QVERIFY(snapshot.actionState.activeZoom.editable);
    QCOMPARE(snapshot.actionState.activeZoom.percent, 125.0);
    QCOMPARE(snapshot.actionState.activeZoom.minimumManualPercent, 10);
    QCOMPARE(snapshot.actionState.activeZoom.maximumManualPercent, 2'000);
    QVERIFY(snapshot.actionState.imageCollectionControlsVisible);
    QCOMPARE(snapshot.actionState.activeNavigation.currentNumber, 1);
    QCOMPARE(snapshot.actionState.activeNavigationBoundaryScope,
        kiriview::ActiveNavigationBoundaryScope::ImageDocumentPage);

    input.session.documentKind = kiriview::DocumentSessionKind::Video;
    input.session.fileDeletionInProgress = false;
    input.video.videoSeekable = true;
    input.video.videoDuration = 42'000;

    snapshot = kiriview::projectDocumentSessionPublicSnapshot(input, 13);

    QVERIFY(snapshot.actionState.videoMode);
    QVERIFY(snapshot.actionState.videoSeekable);
    QCOMPARE(snapshot.actionState.videoDuration, qint64(42'000));
    QCOMPARE(
        snapshot.actionState.imagePresentationPhase, kiriview::ImagePresentationPhase::Unavailable);
}

QTEST_GUILESS_MAIN(TestDocumentSessionPublicProjection)

#include "tst_documentsessionpublicprojection.moc"
