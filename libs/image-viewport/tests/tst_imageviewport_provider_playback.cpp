// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "imageviewport_provider_test_support.h"

class ImageViewportProviderPlaybackTest : public QObject
{
    Q_OBJECT

public:
    explicit ImageViewportProviderPlaybackTest(QObject* parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:
    void providerRuntimeAutoplayStartsAfterMetadata();
    void providerSpreadAutoplayWaitsForEveryRole_data();
    void providerSpreadAutoplayWaitsForEveryRole();
    void explicitPlaySuppressesLateProviderAutoplay();
    void providerTimedPlaybackCommandsUpdatePhase();
    void providerTimedPlayCommandPreservesElapsedPosition();
    void providerTimedPlaybackAdvancesDeterministically();
    void twoProviderSpreadPlaybackReusesUnchangedSibling();
    void providerTimedPlaybackAdvancesFromRuntimeTimer();
    void providerTimedPlaybackFrameReadyWaitsForRenderCommit();
    void providerTimedPausedPlaybackFrameCommitStaysPaused();
    void providerTimedPlaybackEndOfSequenceRequestsFinalFrame();
    void providerTimedStopWhileWaitingForMetadataRestoresExplicitSeek();
    void providerTimedStopWhileWaitingForMetadataRestoresExplicitPositionSeek();
    void providerTimedStopAfterMetadataPlaybackCreatesNonPlaybackRequest();
    void providerTimedStopAfterMetadataPlaybackRestoresStaleExplicitSeek();
    void providerTimedStopCancelsPlaybackRequest();
    void providerTimedStopRetiresPlaybackRequest();
    void providerTimedSeekWhilePlayingWaitsForFrame();
    void providerTimedPlaybackEndOfSequenceDoesNotPromoteRetainedPreviousGeneration();
    void providerTimedPlaybackEndOfSequenceFinalUsesPlaybackEntryPoint();
    void providerTimedPlaybackEndOfSequenceUsesAuthoredInfiniteLoop();
    void providerTimedPlaybackEndOfSequenceUsesAuthoredFiniteLoop();
    void providerTimedSupersededWrapDoesNotConsumeFiniteIteration();
    void providerTimedSiblingRequestRekeysInFlightFiniteWrap();
    void providerTimedSiblingRequestPreservesQueuedFrameWork();
    void providerTimedLoopingPlaybackWrapsToFirstFrame();
    void providerTimedPlaybackAdvancementUsesPlaybackEntryPoint();
    void providerTimedPlaybackWaitsForMetadata();
    void providerTimedPlaybackBeforeMetadataRetiresExplicitSeek();
    void providerTimedPlaybackAfterMetadataUsesPlaybackEntryPoint();
    void providerTimedPausedPlaybackAfterMetadataUsesPlaybackEntryPoint();
    void secondaryProviderTimedPlaybackWaitsForMetadata();
    void secondaryProviderTimedPlaybackKnownFalseRejectsBeforeMetadata();
    void secondaryProviderTimedPlaybackWaitingStopsOnUnsupportedMetadata();
    void secondaryProviderTimedPlaybackWaitingStopsOnConstructionFactContradiction();
    void secondaryProviderTimedPlaybackUsesRoleLocalEntryPoint();
    void secondaryProviderTimedPlaybackVisibleFinalStopsWithoutProviderWork();
    void secondaryProviderTimedPlaybackEndOfSequenceStopsAfterFinalFrameCommits();
    void secondaryProviderTimedStopCancelsPlaybackRequest();
    void providerTimedStopAfterPausedMetadataWaitRestoresInitialRequest();
    void providerTimedStopWhileWaitingForMetadataRestoresInitialRequest();
};

void ImageViewportProviderPlaybackTest::providerRuntimeAutoplayStartsAfterMetadata()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    useSynchronousProviderEventDeliveryForTest(item);
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(result->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(item.state().primary().request().playbackPhase(), ImageViewportPlaybackPhase::Stopped);

    ImageSequenceProviderMetadata metadata
        = ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 });
    ImageSequenceAuthoredAnimationFacts autoplay;
    autoplay.setAutoplay(true);
    metadata.setAuthoredAnimationFacts(autoplay);
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(), metadata);

    QCOMPARE(item.state().primary().request().playbackPhase(), ImageViewportPlaybackPhase::Waiting);
    QCOMPARE(*fixture.frameRequestCount, 1);

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);
    QCOMPARE(item.state().primary().request().playbackPhase(), ImageViewportPlaybackPhase::Playing);
}

void ImageViewportProviderPlaybackTest::providerSpreadAutoplayWaitsForEveryRole_data()
{
    QTest::addColumn<bool>("primaryMetadataFirst");
    QTest::addColumn<bool>("primaryAutoplay");

    QTest::newRow("primary-first-primary-autoplay") << true << true;
    QTest::newRow("secondary-first-primary-autoplay") << false << true;
    QTest::newRow("secondary-first-no-primary-autoplay") << false << false;
}

void ImageViewportProviderPlaybackTest::providerSpreadAutoplayWaitsForEveryRole()
{
    QFETCH(bool, primaryMetadataFirst);
    QFETCH(bool, primaryAutoplay);

    const auto makeFactory = [] {
        return std::make_shared<CountingProviderSessionFactory>(std::make_shared<int>(0),
            std::make_shared<int>(0), std::make_shared<int>(0), std::make_shared<int>(-1),
            std::make_shared<int>(0));
    };
    auto primaryFactory = makeFactory();
    auto secondaryFactory = makeFactory();
    CountingProviderAdapter primaryAdapter(primaryFactory);
    CountingProviderAdapter secondaryAdapter(secondaryFactory);
    ImageSequenceFactory factory;
    std::unique_ptr<ImageSequenceFactoryResult> primary(factory.fromProvider(&primaryAdapter));
    std::unique_ptr<ImageSequenceFactoryResult> secondary(factory.fromProvider(&secondaryAdapter));
    QVERIFY(primary->sequence());
    QVERIFY(secondary->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    useSynchronousProviderEventDeliveryForTest(item);
    QCOMPARE(item.setPresentationTarget(
                     ImageViewportPresentationTarget(primary->sequence(), secondary->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);

    const auto metadata = [](bool autoplayEnabled) {
        ImageSequenceProviderMetadata value
            = ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 });
        ImageSequenceAuthoredAnimationFacts facts;
        facts.setAutoplay(autoplayEnabled);
        value.setAuthoredAnimationFacts(facts);
        return value;
    };
    const auto emitPrimary = [&] {
        emitProviderMetadataReady(primaryFactory->lastSession(),
            primaryFactory->lastSession()->lastMetadataToken(), metadata(primaryAutoplay));
    };
    const auto emitSecondary = [&] {
        emitProviderMetadataReady(secondaryFactory->lastSession(),
            secondaryFactory->lastSession()->lastMetadataToken(), metadata(true));
    };

    if (primaryMetadataFirst) {
        emitPrimary();
    } else {
        emitSecondary();
    }
    QCOMPARE(item.state().primary().request().playbackPhase(),
        primaryMetadataFirst && primaryAutoplay ? ImageViewportPlaybackPhase::Waiting
                                                : ImageViewportPlaybackPhase::Stopped);
    QCOMPARE(item.state().secondary().request().playbackPhase(),
        primaryMetadataFirst ? ImageViewportPlaybackPhase::Stopped
                             : ImageViewportPlaybackPhase::Waiting);

    if (primaryMetadataFirst) {
        emitSecondary();
    } else {
        emitPrimary();
    }
    QCOMPARE(item.state().primary().request().playbackPhase(),
        primaryAutoplay ? ImageViewportPlaybackPhase::Waiting
                        : ImageViewportPlaybackPhase::Stopped);
    QCOMPARE(
        item.state().secondary().request().playbackPhase(), ImageViewportPlaybackPhase::Waiting);
}

void ImageViewportProviderPlaybackTest::explicitPlaySuppressesLateProviderAutoplay()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    useSynchronousProviderEventDeliveryForTest(item);
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(result->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(
        item.stop(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(item.state().primary().request().playbackPhase(), ImageViewportPlaybackPhase::Stopped);

    ImageSequenceProviderMetadata metadata
        = ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 });
    ImageSequenceAuthoredAnimationFacts autoplay;
    autoplay.setAutoplay(true);
    metadata.setAuthoredAnimationFacts(autoplay);
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(), metadata);

    QCOMPARE(item.state().primary().request().playbackPhase(), ImageViewportPlaybackPhase::Stopped);
}

void ImageViewportProviderPlaybackTest::providerTimedPlaybackCommandsUpdatePhase()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Playing"));

    QCOMPARE(item.pause(ImageViewportPageRole::Primary).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Paused"));

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Playing"));

    QCOMPARE(
        item.stop(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
}

void ImageViewportProviderPlaybackTest::providerTimedPlayCommandPreservesElapsedPosition()
{
    ImageSequenceFactory factory;
    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 80);
    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 20);

    QCOMPARE(*fixture.playbackRequestCount, 1);
    QCOMPARE(*fixture.lastPlaybackFrame, 1);
    QCOMPARE(*fixture.lastPlaybackPosition, 100);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);
}

void ImageViewportProviderPlaybackTest::providerTimedPlaybackAdvancesDeterministically()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 99);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Playing"));
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(*fixture.frameRequestCount, 1);

    advancePlaybackForTest(item, 1);

    QCOMPARE(*fixture.frameRequestCount, 2);
    QCOMPARE(*fixture.lastRequestedFrame, 1);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);

    advancePlaybackForTest(item, 1000);
    QCOMPARE(*fixture.frameRequestCount, 2);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);

    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 1, 100);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Playing"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryDisplayedPosition(item), 100);

    advancePlaybackForTest(item, 249);
    QCOMPARE(*fixture.frameRequestCount, 2);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Playing"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryDisplayedPosition(item), 100);

    advancePlaybackForTest(item, 1);
    QCOMPARE(*fixture.frameRequestCount, 2);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryDisplayedPosition(item), 100);
}

void ImageViewportProviderPlaybackTest::twoProviderSpreadPlaybackReusesUnchangedSibling()
{
    ImageSequenceFactory factory;
    const auto primaryFrameRequestCount = std::make_shared<int>(0);
    const auto secondaryFrameRequestCount = std::make_shared<int>(0);
    const auto makeProviderFactory = [](const std::shared_ptr<int>& frameRequestCount) {
        return std::make_shared<CountingProviderSessionFactory>(std::make_shared<int>(0),
            std::make_shared<int>(0), frameRequestCount, std::make_shared<int>(-1),
            std::make_shared<int>(0));
    };
    auto primaryFactory = makeProviderFactory(primaryFrameRequestCount);
    auto secondaryFactory = makeProviderFactory(secondaryFrameRequestCount);
    CountingProviderAdapter primaryAdapter(primaryFactory);
    CountingProviderAdapter secondaryAdapter(secondaryFactory);
    std::unique_ptr<ImageSequenceFactoryResult> primaryResult(
        factory.fromProvider(&primaryAdapter));
    std::unique_ptr<ImageSequenceFactoryResult> secondaryResult(
        factory.fromProvider(&secondaryAdapter));
    QVERIFY(primaryResult->sequence());
    QVERIFY(secondaryResult->sequence());

    ImageViewport item;
    useSynchronousProviderEventDeliveryForTest(item);
    item.setSize(QSizeF(100.0, 100.0));
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(
                                            primaryResult->sequence(), secondaryResult->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);

    const ImageSequenceProviderMetadata metadata
        = ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 });
    emitProviderMetadataReady(primaryFactory->lastSession(),
        primaryFactory->lastSession()->lastMetadataToken(), metadata);
    emitProviderMetadataReady(secondaryFactory->lastSession(),
        secondaryFactory->lastSession()->lastMetadataToken(), metadata);

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(primaryFactory->lastSession(), &frame, 0, 0);
    emitTimedProviderFrameReady(secondaryFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);
    QCOMPARE(requestStatus(item), ImageViewportRequestStatus::Ready);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 100);
    QCOMPARE(playbackPhase(item), ImageViewportPlaybackPhase::Waiting);
    QCOMPARE(*primaryFrameRequestCount, 2);
    QCOMPARE(*secondaryFrameRequestCount, 1);

    emitTimedProviderFrameReady(primaryFactory->lastSession(), &frame, 1, 100);

    QCOMPARE(requestReason(item), ImageViewportRequestReason::RenderWaiting);
    QVERIFY(hasPendingRenderCommitForTest(item));
    QVERIFY(secondaryPendingRenderPayloadIdForTest(item) != 0);
    acknowledgePendingRenderCommitForTest(item);
    QCOMPARE(requestStatus(item), ImageViewportRequestStatus::Ready);
    QCOMPARE(playbackPhase(item), ImageViewportPlaybackPhase::Playing);
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(secondaryDisplayedFrame(item), 0);
}

void ImageViewportProviderPlaybackTest::providerTimedPlaybackAdvancesFromRuntimeTimer()
{
    ImageSequenceFactory factory;
    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 20, 1000 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0, 20);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Playing"));

    QTRY_COMPARE(*fixture.playbackRequestCount, 1);

    QCOMPARE(*fixture.playbackRequestCount, 1);
    QCOMPARE(*fixture.lastPlaybackFrame, 1);
    QCOMPARE(*fixture.lastPlaybackPosition, 20);
    QCOMPARE(*fixture.frameRequestCount, 2);
    QCOMPARE(*fixture.lastRequestedFrame, 1);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 20);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);
}

void ImageViewportProviderPlaybackTest::providerTimedPlaybackFrameReadyWaitsForRenderCommit()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 100);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryDisplayedFrame(item), 0);

    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 1, 100);

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "RenderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);

    advancePlaybackForTest(item, 1000);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "RenderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);

    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryDisplayedPosition(item), 100);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Playing"));

    advancePlaybackForTest(item, 249);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Playing"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryDisplayedPosition(item), 100);

    advancePlaybackForTest(item, 1);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryDisplayedPosition(item), 100);
}

void ImageViewportProviderPlaybackTest::providerTimedPausedPlaybackFrameCommitStaysPaused()
{
    ImageSequenceFactory factory;
    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 100);
    const ImageSequenceProviderRequestToken playbackToken
        = fixture.sessionFactory->lastSession()->lastFrameToken();

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);

    QCOMPARE(item.pause(ImageViewportPageRole::Primary).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Paused"));

    emitTimedProviderFrameReady(
        fixture.sessionFactory->lastSession(), playbackToken, &frame, 1, 100);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Paused"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryDisplayedPosition(item), 100);
    QCOMPARE(*fixture.playbackRequestCount, 1);
}

void ImageViewportProviderPlaybackTest::providerTimedPlaybackEndOfSequenceRequestsFinalFrame()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 350);

    const ImageSequenceProviderRequestToken playbackToken
        = fixture.sessionFactory->lastSession()->lastFrameToken();
    QCOMPARE(*fixture.frameRequestCount, 2);
    QCOMPARE(*fixture.lastRequestedFrame, 1);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);

    emitProviderEndOfSequence(fixture.sessionFactory->lastSession(), playbackToken);
    drainQueuedProviderResults();

    QCOMPARE(*fixture.frameRequestCount, 3);
    QCOMPARE(*fixture.lastRequestedFrame, 1);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);

    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 1, 100);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryDisplayedPosition(item), 100);
}

void ImageViewportProviderPlaybackTest::
    providerTimedStopWhileWaitingForMetadataRestoresExplicitSeek()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(item.seek(ImageViewportPageRole::Primary, 3).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(primaryRequestedFrame(item), 3);
    QCOMPARE(primaryRequestedPosition(item), -1);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(primaryRequestedFrame(item), -1);
    QCOMPARE(primaryRequestedPosition(item), -1);
    const ImageViewportRevisionToken playbackRequestRevision
        = revisionTokenProperty(item, "requestRevision");

    QCOMPARE(
        item.stop(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), 3);
    QCOMPARE(primaryRequestedPosition(item), -1);
    verifyRevisionChanged(item, "requestRevision", playbackRequestRevision);
    QCOMPARE(*fixture.frameRequestCount, 0);

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250, 300, 400 }));
    drainQueuedProviderResults();

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), 3);
    QCOMPARE(primaryRequestedPosition(item), 650);
    QCOMPARE(*fixture.frameRequestCount, 1);
    QCOMPARE(*fixture.lastRequestedFrame, 3);
}

void ImageViewportProviderPlaybackTest::
    providerTimedStopWhileWaitingForMetadataRestoresExplicitPositionSeek()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(item.seekToPosition(ImageViewportPageRole::Primary, 250).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(primaryRequestedFrame(item), -1);
    QCOMPARE(primaryRequestedPosition(item), 250);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(primaryRequestedFrame(item), -1);
    QCOMPARE(primaryRequestedPosition(item), -1);
    const ImageViewportRevisionToken playbackRequestRevision
        = revisionTokenProperty(item, "requestRevision");

    QCOMPARE(
        item.stop(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), -1);
    QCOMPARE(primaryRequestedPosition(item), 250);
    verifyRevisionChanged(item, "requestRevision", playbackRequestRevision);
    QCOMPARE(*fixture.frameRequestCount, 0);

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250, 300, 400 }));
    drainQueuedProviderResults();

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 250);
    QCOMPARE(*fixture.frameRequestCount, 1);
    QCOMPARE(*fixture.lastRequestedFrame, 1);
}

void ImageViewportProviderPlaybackTest::
    providerTimedStopAfterMetadataPlaybackCreatesNonPlaybackRequest()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    const auto playbackRequestCount = std::make_shared<int>(0);
    const auto lastPlaybackFrame = std::make_shared<int>(-1);
    const auto lastPlaybackPosition = std::make_shared<int>(-1);
    const auto cancelRequestCount = std::make_shared<int>(0);
    auto sessionFactory = fixture.sessionFactoryWith({ .playbackRequestCount = playbackRequestCount,
        .lastPlaybackFrame = lastPlaybackFrame,
        .lastPlaybackPosition = lastPlaybackPosition,
        .cancelRequestCount = cancelRequestCount });
    CountingProviderAdapter adapter(sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QVERIFY(sessionFactory->lastSession());
    emitProviderMetadataReady(sessionFactory->lastSession(),
        sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    const ImageSequenceProviderRequestToken playbackToken
        = sessionFactory->lastSession()->lastFrameToken();
    const quint64 playbackRequestId = activeRequestIdForTest(item);
    QVERIFY(playbackRequestId > 0);
    QCOMPARE(*playbackRequestCount, 1);
    QCOMPARE(*fixture.frameRequestCount, 1);

    QCOMPARE(
        item.stop(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    const quint64 stopRequestId = activeRequestIdForTest(item);
    const ImageSequenceProviderRequestToken nonPlaybackToken
        = sessionFactory->lastSession()->lastFrameToken();

    QVERIFY(stopRequestId > playbackRequestId);
    QCOMPARE(*cancelRequestCount, 1);
    QCOMPARE(sessionFactory->lastSession()->lastCancelledToken(), playbackToken);
    QVERIFY(nonPlaybackToken != playbackToken);
    QCOMPARE(*fixture.frameRequestCount, 2);
    QCOMPARE(*fixture.lastRequestedFrame, 0);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), 0);
    QCOMPARE(primaryRequestedPosition(item), 0);

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(sessionFactory->lastSession(), playbackToken, &frame, 0, 0);

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));

    emitTimedProviderFrameReady(sessionFactory->lastSession(), nonPlaybackToken, &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);
}

void ImageViewportProviderPlaybackTest::
    providerTimedStopAfterMetadataPlaybackRestoresStaleExplicitSeek()
{
    ImageSequenceFactory factory;

    QImage previousImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    previousImage.fill(Qt::transparent);
    ImageFrame previousFrame(previousImage);
    TimedImageFrameList previousList;
    QVERIFY(previousList.appendFrame(&previousFrame, 100));
    QVERIFY(previousList.appendFrame(&previousFrame, 250));
    std::unique_ptr<ImageSequenceFactoryResult> previousResult(
        factory.fromTimedFrameList(&previousList));
    QVERIFY(previousResult->sequence());

    CountingProviderFixture fixture;
    const auto playbackRequestCount = std::make_shared<int>(0);
    const auto lastPlaybackFrame = std::make_shared<int>(-1);
    const auto lastPlaybackPosition = std::make_shared<int>(-1);
    const auto cancelRequestCount = std::make_shared<int>(0);
    auto sessionFactory = fixture.sessionFactoryWith({ .playbackRequestCount = playbackRequestCount,
        .lastPlaybackFrame = lastPlaybackFrame,
        .lastPlaybackPosition = lastPlaybackPosition,
        .cancelRequestCount = cancelRequestCount });
    CountingProviderAdapter adapter(sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> providerResult(factory.fromProvider(&adapter));
    QVERIFY(providerResult->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(ImageViewportPresentationTarget(previousResult->sequence()),
        PresentationTargetTransitionPolicy {});
    acknowledgePendingRenderCommitForTest(item);
    const QMetaObject* metaObject = item.metaObject();
    QCOMPARE(item.seek(ImageViewportPageRole::Primary, 1).outcome(),
        ImageViewportCommandOutcome::Accepted);
    acknowledgePendingRenderCommitForTest(item);
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryDisplayedPosition(item), 100);

    item.setPresentationTarget(ImageViewportPresentationTarget(providerResult->sequence()),
        PresentationTargetTransitionPolicy {});
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(item.seek(ImageViewportPageRole::Primary, 1).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), -1);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(primaryRequestedFrame(item), -1);
    QCOMPARE(primaryRequestedPosition(item), -1);

    QVERIFY(sessionFactory->lastSession());
    emitProviderMetadataReady(sessionFactory->lastSession(),
        sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    const ImageSequenceProviderRequestToken playbackToken
        = sessionFactory->lastSession()->lastFrameToken();
    QCOMPARE(*playbackRequestCount, 1);
    QCOMPARE(*lastPlaybackFrame, 0);
    QCOMPARE(*lastPlaybackPosition, 0);
    QCOMPARE(primaryRequestedFrame(item), 0);
    QCOMPARE(primaryRequestedPosition(item), 0);
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));

    QCOMPARE(
        item.stop(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    const ImageSequenceProviderRequestToken nonPlaybackToken
        = sessionFactory->lastSession()->lastFrameToken();

    QCOMPARE(*cancelRequestCount, 1);
    QCOMPARE(sessionFactory->lastSession()->lastCancelledToken(), playbackToken);
    QVERIFY(nonPlaybackToken != playbackToken);
    QCOMPARE(*fixture.frameRequestCount, 2);
    QCOMPARE(*fixture.lastRequestedFrame, 1);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryDisplayedPosition(item), 100);
}

void ImageViewportProviderPlaybackTest::providerTimedStopCancelsPlaybackRequest()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    const auto cancelRequestCount = std::make_shared<int>(0);
    auto sessionFactory = fixture.sessionFactoryWith({ .cancelRequestCount = cancelRequestCount });
    CountingProviderAdapter adapter(sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});

    QVERIFY(sessionFactory->lastSession());
    emitProviderMetadataReady(sessionFactory->lastSession(),
        sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 100);
    const ImageSequenceProviderRequestToken playbackToken
        = sessionFactory->lastSession()->lastFrameToken();

    QCOMPARE(
        item.stop(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);

    QCOMPARE(*cancelRequestCount, 1);
    QCOMPARE(sessionFactory->lastSession()->lastCancelledToken(), playbackToken);
}

void ImageViewportProviderPlaybackTest::providerTimedStopRetiresPlaybackRequest()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 100);
    const ImageSequenceProviderRequestToken playbackToken
        = fixture.sessionFactory->lastSession()->lastFrameToken();
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(primaryRequestedFrame(item), 1);

    QCOMPARE(
        item.stop(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryRequestedFrame(item), 0);
    QCOMPARE(primaryRequestedPosition(item), 0);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);

    emitTimedProviderFrameReady(
        fixture.sessionFactory->lastSession(), playbackToken, &frame, 1, 100);

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);

    emitProviderEndOfSequence(fixture.sessionFactory->lastSession(), playbackToken);
    drainQueuedProviderResults();

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);
    QCOMPARE(viewportErrorString(item), QString());

    emitProviderUnsupported(fixture.sessionFactory->lastSession(), playbackToken,
        ImageSequenceProviderUnsupportedCause::PayloadRejection,
        QStringLiteral("stopped playback unsupported late"));
    drainQueuedProviderResults();

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);
    QCOMPARE(viewportErrorString(item), QString());

    emitProviderCancelled(fixture.sessionFactory->lastSession(), playbackToken,
        QStringLiteral("stopped playback cancelled late"));
    drainQueuedProviderResults();

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);
    QCOMPARE(viewportErrorString(item), QString());

    emitProviderFailed(fixture.sessionFactory->lastSession(), playbackToken,
        QStringLiteral("stopped playback failed late"));
    drainQueuedProviderResults();

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);
    QCOMPARE(viewportErrorString(item), QString());
}

void ImageViewportProviderPlaybackTest::providerTimedSeekWhilePlayingWaitsForFrame()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Playing"));

    QCOMPARE(item.seek(ImageViewportPageRole::Primary, 1).outcome(),
        ImageViewportCommandOutcome::Accepted);

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);

    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 1, 100);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Playing"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryDisplayedPosition(item), 100);
}

void ImageViewportProviderPlaybackTest::
    providerTimedPlaybackEndOfSequenceDoesNotPromoteRetainedPreviousGeneration()
{
    ImageSequenceFactory factory;

    QImage previousImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    previousImage.fill(Qt::transparent);
    ImageFrame previousFrame(previousImage);
    TimedImageFrameList previousList;
    QVERIFY(previousList.appendFrame(&previousFrame, 100));
    QVERIFY(previousList.appendFrame(&previousFrame, 250));
    std::unique_ptr<ImageSequenceFactoryResult> previousResult(
        factory.fromTimedFrameList(&previousList));
    QVERIFY(previousResult->sequence());

    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> providerResult(factory.fromProvider(&adapter));
    QVERIFY(providerResult->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(ImageViewportPresentationTarget(previousResult->sequence()),
        PresentationTargetTransitionPolicy {});
    acknowledgePendingRenderCommitForTest(item);
    QCOMPARE(item.seek(ImageViewportPageRole::Primary, 1).outcome(),
        ImageViewportCommandOutcome::Accepted);
    acknowledgePendingRenderCommitForTest(item);
    const QMetaObject* metaObject = item.metaObject();
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryDisplayedFrame(item), 1);

    item.setPresentationTarget(ImageViewportPresentationTarget(providerResult->sequence()),
        PresentationTargetTransitionPolicy {});
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryRequestedFrame(item), -1);
    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(primaryRequestedFrame(item), -1);

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QCOMPARE(*fixture.playbackRequestCount, 1);
    QCOMPARE(*fixture.lastPlaybackFrame, 0);
    QCOMPARE(*fixture.lastPlaybackPosition, 0);
    const ImageSequenceProviderRequestToken playbackToken
        = fixture.sessionFactory->lastSession()->lastFrameToken();
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(primaryDisplayedFrame(item), 1);

    emitProviderEndOfSequence(fixture.sessionFactory->lastSession(), playbackToken);
    drainQueuedProviderResults();

    QCOMPARE(*fixture.playbackRequestCount, 2);
    QCOMPARE(*fixture.lastPlaybackFrame, 1);
    QCOMPARE(*fixture.lastPlaybackPosition, 100);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryDisplayedPosition(item), 100);
}

void ImageViewportProviderPlaybackTest::
    providerTimedPlaybackEndOfSequenceFinalUsesPlaybackEntryPoint()
{
    ImageSequenceFactory factory;
    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 350);
    const ImageSequenceProviderRequestToken playbackToken
        = fixture.sessionFactory->lastSession()->lastFrameToken();
    QCOMPARE(*fixture.playbackRequestCount, 1);
    QCOMPARE(*fixture.lastPlaybackFrame, 1);
    QCOMPARE(*fixture.lastPlaybackPosition, 100);

    emitProviderEndOfSequence(fixture.sessionFactory->lastSession(), playbackToken);
    drainQueuedProviderResults();

    QCOMPARE(*fixture.playbackRequestCount, 2);
    QCOMPARE(*fixture.lastPlaybackFrame, 1);
    QCOMPARE(*fixture.lastPlaybackPosition, 100);
    QCOMPARE(*fixture.frameRequestCount, 3);
    QCOMPARE(*fixture.lastRequestedFrame, 1);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);
}

void ImageViewportProviderPlaybackTest::providerTimedPlaybackEndOfSequenceUsesAuthoredInfiniteLoop()
{
    ImageSequenceFactory factory;
    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    adapter.setAuthoredAnimationFacts(ImageSequenceAuthoredAnimationFacts::infiniteLoop());
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(item.state().presentation().looping(), false);
    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 100);
    const ImageSequenceProviderRequestToken playbackToken
        = fixture.sessionFactory->lastSession()->lastFrameToken();
    QCOMPARE(*fixture.playbackRequestCount, 1);
    QCOMPARE(*fixture.lastPlaybackFrame, 1);
    QCOMPARE(*fixture.lastPlaybackPosition, 100);

    emitProviderEndOfSequence(fixture.sessionFactory->lastSession(), playbackToken);
    drainQueuedProviderResults();

    QCOMPARE(*fixture.playbackRequestCount, 2);
    QCOMPARE(*fixture.lastPlaybackFrame, 0);
    QCOMPARE(*fixture.lastPlaybackPosition, 0);
    QCOMPARE(*fixture.frameRequestCount, 3);
    QCOMPARE(*fixture.lastRequestedFrame, 0);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), 0);
    QCOMPARE(primaryRequestedPosition(item), 0);
}

void ImageViewportProviderPlaybackTest::providerTimedPlaybackEndOfSequenceUsesAuthoredFiniteLoop()
{
    ImageSequenceFactory factory;
    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    adapter.setAuthoredAnimationFacts(ImageSequenceAuthoredAnimationFacts::finiteLoop(2));
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(item.state().presentation().looping(), false);
    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 100);
    const ImageSequenceProviderRequestToken playbackToken
        = fixture.sessionFactory->lastSession()->lastFrameToken();
    QCOMPARE(*fixture.playbackRequestCount, 1);
    QCOMPARE(*fixture.lastPlaybackFrame, 1);
    QCOMPARE(*fixture.lastPlaybackPosition, 100);

    emitProviderEndOfSequence(fixture.sessionFactory->lastSession(), playbackToken);
    drainQueuedProviderResults();

    QCOMPARE(*fixture.playbackRequestCount, 2);
    QCOMPARE(*fixture.lastPlaybackFrame, 0);
    QCOMPARE(*fixture.lastPlaybackPosition, 0);
    QCOMPARE(*fixture.frameRequestCount, 3);
    QCOMPARE(*fixture.lastRequestedFrame, 0);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), 0);
    QCOMPARE(primaryRequestedPosition(item), 0);
}

void ImageViewportProviderPlaybackTest::providerTimedSupersededWrapDoesNotConsumeFiniteIteration()
{
    ImageSequenceFactory factory;
    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    adapter.setAuthoredAnimationFacts(ImageSequenceAuthoredAnimationFacts::finiteLoop(2));
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    useSynchronousProviderEventDeliveryForTest(item);
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 100 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0, 100);
    acknowledgePendingRenderCommitForTest(item);
    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);

    advancePlaybackForTest(item, 100);
    const ImageSequenceProviderRequestToken endToken
        = fixture.sessionFactory->lastSession()->lastFrameToken();
    emitProviderEndOfSequence(fixture.sessionFactory->lastSession(), endToken);
    drainQueuedProviderResults();
    QCOMPARE(*fixture.playbackRequestCount, 2);
    QCOMPARE(*fixture.lastPlaybackFrame, 0);

    QCOMPARE(item.seek(ImageViewportPageRole::Primary, 1).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(primaryRequestedFrame(item), 1);
    drainQueuedProviderResults();
    CountingProviderSession* session = fixture.sessionFactory->lastSession();
    auto* handle = new ImageSequenceProviderFrameHandle(&frame, [](ImageFrame*) { });
    std::unique_ptr<ImageSequenceProviderFrameHandle> owner(handle);
    QCOMPARE(session->submitEvent(ImageSequenceProviderEvent::frameReady(session->lastFrameToken(),
                 handle, providerTimedFrameEnvelope(session->lastFrameDemand(), 1, 100, 100))),
        ImageSequenceProviderEventSubmissionOutcome::Accepted);
    [[maybe_unused]] auto* const transferredHandle = owner.release();
    QVERIFY(hasPendingRenderCommitForTest(item));
    acknowledgePendingRenderCommitForTest(item);
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(rolePlaybackPhase(item, ImageViewportPageRole::Primary),
        ImageViewportPlaybackPhase::Playing);

    advancePlaybackForTest(item, 200);

    QCOMPARE(*fixture.playbackRequestCount, 3);
    QCOMPARE(*fixture.lastPlaybackFrame, 0);
    QCOMPARE(primaryRequestedFrame(item), 0);
    QCOMPARE(rolePlaybackPhase(item, ImageViewportPageRole::Primary),
        ImageViewportPlaybackPhase::Waiting);
}

void ImageViewportProviderPlaybackTest::providerTimedSiblingRequestRekeysInFlightFiniteWrap()
{
    ImageSequenceFactory factory;
    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    adapter.setAuthoredAnimationFacts(ImageSequenceAuthoredAnimationFacts::finiteLoop(2));
    std::unique_ptr<ImageSequenceFactoryResult> primary(factory.fromProvider(&adapter));
    QVERIFY(primary->sequence());

    QImage firstImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    firstImage.fill(Qt::transparent);
    QImage secondImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    secondImage.fill(Qt::black);
    ImageFrame firstFrame(firstImage);
    ImageFrame secondFrame(secondImage);
    TimedImageFrameList secondaryFrames;
    QVERIFY(secondaryFrames.appendFrame(&firstFrame, 100));
    QVERIFY(secondaryFrames.appendFrame(&secondFrame, 100));
    std::unique_ptr<ImageSequenceFactoryResult> secondary(
        factory.fromTimedFrameList(&secondaryFrames));
    QVERIFY(secondary->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    useSynchronousProviderEventDeliveryForTest(item);
    item.setPresentationTarget(
        ImageViewportPresentationTarget(primary->sequence(), secondary->sequence()),
        PresentationTargetTransitionPolicy {});
    CountingProviderSession* session = fixture.sessionFactory->lastSession();
    QVERIFY(session);
    emitProviderMetadataReady(session, session->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 100 }));

    emitTimedProviderFrameReady(session, &firstFrame, 0, 0, 100);
    acknowledgePendingRenderCommitForTest(item);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(secondaryDisplayedFrame(item), 0);
    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);

    advancePlaybackForTest(item, 100, ImageViewportPageRole::Primary);
    emitTimedProviderFrameReady(session, &secondFrame, 1, 100, 100);
    acknowledgePendingRenderCommitForTest(item);
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(rolePlaybackPhase(item, ImageViewportPageRole::Primary),
        ImageViewportPlaybackPhase::Playing);

    advancePlaybackForTest(item, 100, ImageViewportPageRole::Primary);
    QCOMPARE(*fixture.lastPlaybackFrame, 0);
    QCOMPARE(rolePlaybackPhase(item, ImageViewportPageRole::Primary),
        ImageViewportPlaybackPhase::Waiting);

    QCOMPARE(item.seek(ImageViewportPageRole::Secondary, 1).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(secondaryRequestedFrame(item), 1);
    emitTimedProviderFrameReady(session, &firstFrame, 0, 0, 100);

    QVERIFY(hasPendingRenderCommitForTest(item));
    acknowledgePendingRenderCommitForTest(item);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(secondaryDisplayedFrame(item), 1);
    QCOMPARE(rolePlaybackPhase(item, ImageViewportPageRole::Primary),
        ImageViewportPlaybackPhase::Playing);

    advancePlaybackForTest(item, 200, ImageViewportPageRole::Primary);

    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(rolePlaybackPhase(item, ImageViewportPageRole::Primary),
        ImageViewportPlaybackPhase::Waiting);
}

void ImageViewportProviderPlaybackTest::providerTimedSiblingRequestPreservesQueuedFrameWork()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> primary(factory.fromProvider(&adapter));
    QVERIFY(primary->sequence());

    QImage firstImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    firstImage.fill(Qt::transparent);
    QImage secondImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    secondImage.fill(Qt::black);
    ImageFrame firstFrame(firstImage);
    ImageFrame secondFrame(secondImage);
    TimedImageFrameList secondaryFrames;
    QVERIFY(secondaryFrames.appendFrame(&firstFrame, 100));
    QVERIFY(secondaryFrames.appendFrame(&secondFrame, 100));
    std::unique_ptr<ImageSequenceFactoryResult> secondary(
        factory.fromTimedFrameList(&secondaryFrames));
    QVERIFY(secondary->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(primary->sequence(), secondary->sequence()),
        PresentationTargetTransitionPolicy {});
    CountingProviderSession* session = fixture.sessionFactory->lastSession();
    QVERIFY(session);
    emitProviderMetadataReady(session, session->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 100 }));
    drainQueuedProviderResults();
    QCOMPARE(*fixture.frameRequestCount, 1);

    QCOMPARE(item.seek(ImageViewportPageRole::Primary, 0).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(*fixture.frameRequestCount, 1);
    QCOMPARE(item.seek(ImageViewportPageRole::Secondary, 1).outcome(),
        ImageViewportCommandOutcome::Accepted);

    drainQueuedProviderResults();
    QCOMPARE(*fixture.frameRequestCount, 2);
    QCOMPARE(*fixture.lastRequestedFrame, 0);

    emitTimedProviderFrameReady(session, &firstFrame, 0, 0, 100);
    drainQueuedProviderResults();
    QVERIFY(hasPendingRenderCommitForTest(item));
    acknowledgePendingRenderCommitForTest(item);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(secondaryDisplayedFrame(item), 1);
}

void ImageViewportProviderPlaybackTest::providerTimedLoopingPlaybackWrapsToFirstFrame()
{
    ImageSequenceFactory factory;
    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    ImageViewportPresentationCommand loopingCommand;
    loopingCommand.setLooping(true);
    QCOMPARE(item.setPresentation(loopingCommand).outcome(), ImageViewportCommandOutcome::Accepted);
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 100);
    QCOMPARE(*fixture.playbackRequestCount, 1);
    QCOMPARE(*fixture.lastPlaybackFrame, 1);
    QCOMPARE(*fixture.lastPlaybackPosition, 100);
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryRequestedPosition(item), 100);

    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 1, 100);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Playing"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryDisplayedPosition(item), 100);

    advancePlaybackForTest(item, 250);

    QCOMPARE(*fixture.playbackRequestCount, 2);
    QCOMPARE(*fixture.lastPlaybackFrame, 0);
    QCOMPARE(*fixture.lastPlaybackPosition, 0);
    QCOMPARE(*fixture.frameRequestCount, 3);
    QCOMPARE(*fixture.lastRequestedFrame, 0);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(primaryRequestedFrame(item), 0);
    QCOMPARE(primaryRequestedPosition(item), 0);
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryDisplayedPosition(item), 100);

    QCOMPARE(item.seek(ImageViewportPageRole::Primary, -1).outcome(),
        ImageViewportCommandOutcome::Invalid);
    QCOMPARE(commandReasonValue(item), enumValue(metaObject, "CommandReason", "InvalidRequest"));
    QCOMPARE(*fixture.playbackRequestCount, 2);
    QCOMPARE(*fixture.lastPlaybackFrame, 0);
    QCOMPARE(*fixture.lastPlaybackPosition, 0);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(primaryRequestedFrame(item), 0);
    QCOMPARE(primaryRequestedPosition(item), 0);
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(primaryDisplayedPosition(item), 100);

    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Playing"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);
}

void ImageViewportProviderPlaybackTest::providerTimedPlaybackAdvancementUsesPlaybackEntryPoint()
{
    ImageSequenceFactory factory;
    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(*fixture.playbackRequestCount, 0);
    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 100);

    QCOMPARE(*fixture.playbackRequestCount, 1);
    QCOMPARE(*fixture.lastPlaybackFrame, 1);
    QCOMPARE(*fixture.lastPlaybackPosition, 100);
    QCOMPARE(*fixture.frameRequestCount, 2);
    QCOMPARE(*fixture.lastRequestedFrame, 1);
}

void ImageViewportProviderPlaybackTest::providerTimedPlaybackWaitsForMetadata()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), -1);
    QCOMPARE(*fixture.frameRequestCount, 0);

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QCOMPARE(*fixture.frameRequestCount, 1);
    QCOMPARE(*fixture.lastRequestedFrame, 0);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), 0);
    QCOMPARE(primaryRequestedPosition(item), 0);

    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    ImageFrame frame(image);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &frame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Playing"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(primaryDisplayedPosition(item), 0);
}

void ImageViewportProviderPlaybackTest::providerTimedPlaybackBeforeMetadataRetiresExplicitSeek()
{
    ImageSequenceFactory factory;
    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(item.seek(ImageViewportPageRole::Primary, 2).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), 2);
    QCOMPARE(primaryRequestedPosition(item), -1);

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);

    QCOMPARE(*fixture.frameRequestCount, 0);
    QCOMPARE(*fixture.playbackRequestCount, 0);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), -1);
    QCOMPARE(primaryRequestedPosition(item), -1);

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250, 300 }));
    drainQueuedProviderResults();

    QCOMPARE(*fixture.playbackRequestCount, 1);
    QCOMPARE(*fixture.lastPlaybackFrame, 0);
    QCOMPARE(*fixture.lastPlaybackPosition, 0);
    QCOMPARE(*fixture.frameRequestCount, 1);
    QCOMPARE(*fixture.lastRequestedFrame, 0);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), 0);
    QCOMPARE(primaryRequestedPosition(item), 0);
}

void ImageViewportProviderPlaybackTest::providerTimedPlaybackAfterMetadataUsesPlaybackEntryPoint()
{
    ImageSequenceFactory factory;
    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QCOMPARE(*fixture.playbackRequestCount, 1);
    QCOMPARE(*fixture.lastPlaybackFrame, 0);
    QCOMPARE(*fixture.lastPlaybackPosition, 0);
    QCOMPARE(*fixture.frameRequestCount, 1);
    QCOMPARE(*fixture.lastRequestedFrame, 0);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(primaryRequestedFrame(item), 0);
    QCOMPARE(primaryRequestedPosition(item), 0);
}

void ImageViewportProviderPlaybackTest::
    providerTimedPausedPlaybackAfterMetadataUsesPlaybackEntryPoint()
{
    ImageSequenceFactory factory;
    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(item.pause(ImageViewportPageRole::Primary).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Paused"));

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QCOMPARE(*fixture.playbackRequestCount, 1);
    QCOMPARE(*fixture.lastPlaybackFrame, 0);
    QCOMPARE(*fixture.lastPlaybackPosition, 0);
    QCOMPARE(*fixture.frameRequestCount, 1);
    QCOMPARE(*fixture.lastRequestedFrame, 0);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Paused"));
    QCOMPARE(primaryRequestedFrame(item), 0);
    QCOMPARE(primaryRequestedPosition(item), 0);
}

void ImageViewportProviderPlaybackTest::secondaryProviderTimedPlaybackWaitsForMetadata()
{
    ImageSequenceFactory factory;
    QImage primaryImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    primaryImage.fill(Qt::transparent);
    ImageFrame primaryFrame(primaryImage);
    std::unique_ptr<ImageSequenceFactoryResult> primaryResult(factory.fromFrame(&primaryFrame));
    QVERIFY(primaryResult->sequence());

    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> secondaryResult(factory.fromProvider(&adapter));
    QVERIFY(secondaryResult->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(
                                            primaryResult->sequence(), secondaryResult->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(item.play(ImageViewportPageRole::Secondary).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(secondaryRequestedFrame(item), -1);
    QCOMPARE(secondaryRequestedPosition(item), -1);
    QCOMPARE(*fixture.frameRequestCount, 0);
    QCOMPARE(*fixture.playbackRequestCount, 0);

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QCOMPARE(*fixture.playbackRequestCount, 1);
    QCOMPARE(*fixture.lastPlaybackFrame, 0);
    QCOMPARE(*fixture.lastPlaybackPosition, 0);
    QCOMPARE(*fixture.frameRequestCount, 1);
    QCOMPARE(*fixture.lastRequestedFrame, 0);
    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(secondaryRequestedFrame(item), 0);
    QCOMPARE(secondaryRequestedPosition(item), 0);

    QImage secondaryImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    secondaryImage.fill(Qt::black);
    ImageFrame secondaryFrame(secondaryImage);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &secondaryFrame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Playing"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(secondaryDisplayedFrame(item), 0);
    QCOMPARE(secondaryDisplayedPosition(item), 0);
}

void ImageViewportProviderPlaybackTest::
    secondaryProviderTimedPlaybackKnownFalseRejectsBeforeMetadata()
{
    ImageSequenceFactory factory;
    QImage primaryImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    primaryImage.fill(Qt::transparent);
    ImageFrame primaryFrame(primaryImage);
    std::unique_ptr<ImageSequenceFactoryResult> primaryResult(factory.fromFrame(&primaryFrame));
    QVERIFY(primaryResult->sequence());

    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory, ImageSequenceProviderMetadata {},
        ImageViewportCapabilitySupport::False);
    std::unique_ptr<ImageSequenceFactoryResult> secondaryResult(factory.fromProvider(&adapter));
    QVERIFY(secondaryResult->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(
                                            primaryResult->sequence(), secondaryResult->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(item.play(ImageViewportPageRole::Secondary).outcome(),
        ImageViewportCommandOutcome::Unsupported);
    QCOMPARE(
        commandReasonValue(item), enumValue(metaObject, "CommandReason", "UnsupportedRequest"));
    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(secondaryRequestedFrame(item), -1);
    QCOMPARE(secondaryRequestedPosition(item), -1);
    QCOMPARE(*fixture.frameRequestCount, 0);
    QCOMPARE(*fixture.playbackRequestCount, 0);
}

void ImageViewportProviderPlaybackTest::
    secondaryProviderTimedPlaybackWaitingStopsOnUnsupportedMetadata()
{
    ImageSequenceFactory factory;
    QImage primaryImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    primaryImage.fill(Qt::transparent);
    ImageFrame primaryFrame(primaryImage);
    std::unique_ptr<ImageSequenceFactoryResult> primaryResult(factory.fromFrame(&primaryFrame));
    QVERIFY(primaryResult->sequence());

    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> secondaryResult(factory.fromProvider(&adapter));
    QVERIFY(secondaryResult->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(
                                            primaryResult->sequence(), secondaryResult->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(item.play(ImageViewportPageRole::Secondary).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Waiting"));

    ImageSequenceProviderMetadata metadata
        = ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 });
    metadata.setTimedPlaybackSupport(ImageViewportCapabilitySupport::False);
    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(), metadata);
    drainQueuedProviderResults();

    QCOMPARE(*fixture.playbackRequestCount, 0);
    QCOMPARE(*fixture.frameRequestCount, 0);
    QCOMPARE(*fixture.closeCount, 0);
    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Unsupported"));
    QCOMPARE(
        requestReasonValue(item), enumValue(metaObject, "RequestReason", "UnsupportedRequest"));
    QCOMPARE(secondaryRequestedFrame(item), -1);
    QCOMPARE(secondaryRequestedPosition(item), -1);
}

void ImageViewportProviderPlaybackTest::
    secondaryProviderTimedPlaybackWaitingStopsOnConstructionFactContradiction()
{
    ImageSequenceFactory factory;
    QImage primaryImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    primaryImage.fill(Qt::transparent);
    ImageFrame primaryFrame(primaryImage);
    std::unique_ptr<ImageSequenceFactoryResult> primaryResult(factory.fromFrame(&primaryFrame));
    QVERIFY(primaryResult->sequence());

    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory,
        ImageSequenceProviderMetadata::withSourceLogicalSize(QSizeF(16.0, 8.0)));
    std::unique_ptr<ImageSequenceFactoryResult> secondaryResult(factory.fromProvider(&adapter));
    QVERIFY(secondaryResult->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(
                                            primaryResult->sequence(), secondaryResult->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(item.play(ImageViewportPageRole::Secondary).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Waiting"));

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::still(QSizeF(8.0, 16.0)));
    drainQueuedProviderResults();

    QCOMPARE(*fixture.playbackRequestCount, 0);
    QCOMPARE(*fixture.frameRequestCount, 0);
    QCOMPARE(*fixture.closeCount, 1);
    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Error"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "PayloadRejection"));
    QCOMPARE(secondaryRequestedFrame(item), -1);
    QCOMPARE(secondaryRequestedPosition(item), -1);
    QVERIFY(viewportErrorString(item).contains(QStringLiteral("construction-time")));
}

void ImageViewportProviderPlaybackTest::secondaryProviderTimedPlaybackUsesRoleLocalEntryPoint()
{
    ImageSequenceFactory factory;
    QImage primaryImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    primaryImage.fill(Qt::transparent);
    ImageFrame primaryFrame(primaryImage);
    std::unique_ptr<ImageSequenceFactoryResult> primaryResult(factory.fromFrame(&primaryFrame));
    QVERIFY(primaryResult->sequence());

    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> secondaryResult(factory.fromProvider(&adapter));
    QVERIFY(secondaryResult->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(
                                            primaryResult->sequence(), secondaryResult->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage secondaryImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    secondaryImage.fill(Qt::black);
    ImageFrame secondaryFrame(secondaryImage);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &secondaryFrame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(item.play(ImageViewportPageRole::Secondary).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Playing"));

    advancePlaybackForTest(item, 100, ImageViewportPageRole::Secondary);

    QCOMPARE(*fixture.playbackRequestCount, 1);
    QCOMPARE(*fixture.lastPlaybackFrame, 1);
    QCOMPARE(*fixture.lastPlaybackPosition, 100);
    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(primaryRequestedFrame(item), 0);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(secondaryRequestedFrame(item), 1);
    QCOMPARE(secondaryRequestedPosition(item), 100);
}

void ImageViewportProviderPlaybackTest::
    secondaryProviderTimedPlaybackVisibleFinalStopsWithoutProviderWork()
{
    ImageSequenceFactory factory;
    QImage primaryImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    primaryImage.fill(Qt::transparent);
    ImageFrame primaryFrame(primaryImage);
    std::unique_ptr<ImageSequenceFactoryResult> primaryResult(factory.fromFrame(&primaryFrame));
    QVERIFY(primaryResult->sequence());

    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> secondaryResult(factory.fromProvider(&adapter));
    QVERIFY(secondaryResult->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(
                                            primaryResult->sequence(), secondaryResult->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage secondaryImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    secondaryImage.fill(Qt::black);
    ImageFrame secondaryFrame(secondaryImage);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &secondaryFrame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(item.seek(ImageViewportPageRole::Secondary, 1).outcome(),
        ImageViewportCommandOutcome::Accepted);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &secondaryFrame, 1, 100);
    acknowledgePendingRenderCommitForTest(item);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(secondaryDisplayedFrame(item), 1);
    QCOMPARE(secondaryDisplayedPosition(item), 100);
    const int frameRequestsBeforePlayback = *fixture.frameRequestCount;

    QCOMPARE(item.play(ImageViewportPageRole::Secondary).outcome(),
        ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 250, ImageViewportPageRole::Secondary);

    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        static_cast<int>(ImageViewportPlaybackPhase::Stopped));
    QCOMPARE(*fixture.playbackRequestCount, 0);
    QCOMPARE(*fixture.frameRequestCount, frameRequestsBeforePlayback);
    QCOMPARE(*fixture.lastPlaybackFrame, -1);
    QCOMPARE(*fixture.lastPlaybackPosition, -1);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(secondaryDisplayedFrame(item), 1);
    QCOMPARE(secondaryDisplayedPosition(item), 100);
}

void ImageViewportProviderPlaybackTest::
    secondaryProviderTimedPlaybackEndOfSequenceStopsAfterFinalFrameCommits()
{
    ImageSequenceFactory factory;
    QImage primaryImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    primaryImage.fill(Qt::transparent);
    ImageFrame primaryFrame(primaryImage);
    std::unique_ptr<ImageSequenceFactoryResult> primaryResult(factory.fromFrame(&primaryFrame));
    QVERIFY(primaryResult->sequence());

    CountingProviderPlaybackFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> secondaryResult(factory.fromProvider(&adapter));
    QVERIFY(secondaryResult->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(
                                            primaryResult->sequence(), secondaryResult->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage secondaryImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    secondaryImage.fill(Qt::black);
    ImageFrame secondaryFrame(secondaryImage);
    emitTimedProviderFrameReady(fixture.sessionFactory->lastSession(), &secondaryFrame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(item.play(ImageViewportPageRole::Secondary).outcome(),
        ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 350, ImageViewportPageRole::Secondary);

    const ImageSequenceProviderRequestToken playbackToken
        = fixture.sessionFactory->lastSession()->lastFrameToken();
    QCOMPARE(*fixture.playbackRequestCount, 1);
    QCOMPARE(*fixture.lastPlaybackFrame, 1);
    QCOMPARE(*fixture.lastPlaybackPosition, 100);
    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(secondaryRequestedFrame(item), 1);
    QCOMPARE(secondaryRequestedPosition(item), 100);
    QCOMPARE(secondaryDisplayedFrame(item), 0);

    emitProviderEndOfSequence(fixture.sessionFactory->lastSession(), playbackToken);
    drainQueuedProviderResults();

    QCOMPARE(*fixture.playbackRequestCount, 2);
    QCOMPARE(*fixture.lastPlaybackFrame, 1);
    QCOMPARE(*fixture.lastPlaybackPosition, 100);
    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(secondaryRequestedFrame(item), 1);
    QCOMPARE(secondaryRequestedPosition(item), 100);
    QCOMPARE(secondaryDisplayedFrame(item), 0);
    const ImageSequenceProviderRequestToken finalFrameToken
        = fixture.sessionFactory->lastSession()->lastFrameToken();
    QVERIFY(finalFrameToken.isValid());
    QVERIFY(finalFrameToken != playbackToken);

    emitTimedProviderFrameReady(
        fixture.sessionFactory->lastSession(), playbackToken, &secondaryFrame, 1, 100);

    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(secondaryRequestedFrame(item), 1);
    QCOMPARE(secondaryRequestedPosition(item), 100);
    QCOMPARE(secondaryDisplayedFrame(item), 0);

    emitTimedProviderFrameReady(
        fixture.sessionFactory->lastSession(), finalFrameToken, &secondaryFrame, 1, 100);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QCOMPARE(secondaryDisplayedFrame(item), 1);
    QCOMPARE(secondaryDisplayedPosition(item), 100);
}

void ImageViewportProviderPlaybackTest::secondaryProviderTimedStopCancelsPlaybackRequest()
{
    ImageSequenceFactory factory;
    QImage primaryImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    primaryImage.fill(Qt::transparent);
    ImageFrame primaryFrame(primaryImage);
    std::unique_ptr<ImageSequenceFactoryResult> primaryResult(factory.fromFrame(&primaryFrame));
    QVERIFY(primaryResult->sequence());

    CountingProviderFixture fixture;
    const auto playbackRequestCount = std::make_shared<int>(0);
    const auto lastPlaybackFrame = std::make_shared<int>(-1);
    const auto lastPlaybackPosition = std::make_shared<int>(-1);
    const auto cancelRequestCount = std::make_shared<int>(0);
    const auto lastCancelledToken = std::make_shared<ImageSequenceProviderRequestToken>();
    auto sessionFactory = fixture.sessionFactoryWith({ .playbackRequestCount = playbackRequestCount,
        .lastPlaybackFrame = lastPlaybackFrame,
        .lastPlaybackPosition = lastPlaybackPosition,
        .cancelRequestCount = cancelRequestCount,
        .lastCancelledToken = lastCancelledToken });
    CountingProviderAdapter adapter(sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> secondaryResult(factory.fromProvider(&adapter));
    QVERIFY(secondaryResult->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(
                                            primaryResult->sequence(), secondaryResult->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(sessionFactory->lastSession());
    emitProviderMetadataReady(sessionFactory->lastSession(),
        sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage secondaryImage(16, 8, QImage::Format_ARGB32_Premultiplied);
    secondaryImage.fill(Qt::black);
    ImageFrame secondaryFrame(secondaryImage);
    emitTimedProviderFrameReady(sessionFactory->lastSession(), &secondaryFrame, 0, 0);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(item.play(ImageViewportPageRole::Secondary).outcome(),
        ImageViewportCommandOutcome::Accepted);
    advancePlaybackForTest(item, 100, ImageViewportPageRole::Secondary);

    const ImageSequenceProviderRequestToken playbackToken
        = sessionFactory->lastSession()->lastFrameToken();
    QCOMPARE(*playbackRequestCount, 1);
    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Waiting"));
    QCOMPARE(secondaryRequestedFrame(item), 1);

    QCOMPARE(item.stop(ImageViewportPageRole::Secondary).outcome(),
        ImageViewportCommandOutcome::Accepted);
    acknowledgePendingRenderCommitForTest(item);

    QCOMPARE(*cancelRequestCount, 1);
    QCOMPARE(*lastCancelledToken, playbackToken);
    QCOMPARE(playbackPhaseValue(item, ImageViewportPageRole::Secondary),
        enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(secondaryRequestedFrame(item), 0);
    QCOMPARE(secondaryDisplayedFrame(item), 0);

    emitTimedProviderFrameReady(
        sessionFactory->lastSession(), playbackToken, &secondaryFrame, 1, 100);

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(secondaryDisplayedFrame(item), 0);
}

void ImageViewportProviderPlaybackTest::
    providerTimedStopAfterPausedMetadataWaitRestoresInitialRequest()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    const auto playbackRequestCount = std::make_shared<int>(0);
    auto sessionFactory
        = fixture.sessionFactoryWith({ .playbackRequestCount = playbackRequestCount });
    CountingProviderAdapter adapter(sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(item.pause(ImageViewportPageRole::Primary).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Paused"));
    QCOMPARE(
        item.stop(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(primaryRequestedFrame(item), -1);
    QCOMPARE(primaryRequestedPosition(item), -1);

    QVERIFY(sessionFactory->lastSession());
    emitProviderMetadataReady(sessionFactory->lastSession(),
        sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QCOMPARE(*playbackRequestCount, 0);
    QCOMPARE(*fixture.frameRequestCount, 1);
    QCOMPARE(*fixture.lastRequestedFrame, 0);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), 0);
    QCOMPARE(primaryRequestedPosition(item), 0);
}

void ImageViewportProviderPlaybackTest::
    providerTimedStopWhileWaitingForMetadataRestoresInitialRequest()
{
    ImageSequenceFactory factory;
    CountingProviderFixture fixture;
    CountingProviderAdapter adapter(fixture.sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    ImageViewport item;
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(
        item.play(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);
    const ImageViewportRevisionToken playbackRequestRevision
        = revisionTokenProperty(item, "requestRevision");

    QCOMPARE(
        item.stop(ImageViewportPageRole::Primary).outcome(), ImageViewportCommandOutcome::Accepted);

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), -1);
    QCOMPARE(primaryRequestedPosition(item), -1);
    verifyRevisionChanged(item, "requestRevision", playbackRequestRevision);
    QCOMPARE(*fixture.frameRequestCount, 0);

    QVERIFY(fixture.sessionFactory->lastSession());
    emitProviderMetadataReady(fixture.sessionFactory->lastSession(),
        fixture.sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(16.0, 8.0), { 100, 250 }));
    drainQueuedProviderResults();

    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(primaryRequestedFrame(item), 0);
    QCOMPARE(primaryRequestedPosition(item), 0);
    QCOMPARE(*fixture.frameRequestCount, 1);
    QCOMPARE(*fixture.lastRequestedFrame, 0);
}

QTEST_MAIN(ImageViewportProviderPlaybackTest)

#include "tst_imageviewport_provider_playback.moc"
