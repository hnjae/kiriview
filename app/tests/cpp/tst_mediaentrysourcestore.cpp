// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "archive/mediaentrysourcestore.h"

#include "async/imagecallback.h"
#include "image_test_support.h"
#include "media_entry_source_test_support.h"
#include "navigation/imagedocumentpagenavigationservice.h"
#include "predecode/imagepredecodecoordinator.h"
#include "system/kiooperationfailure.h"

#include <QByteArray>
#include <QTest>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace {
using kiriview::ImageDocumentPageCandidate;
using kiriview::MediaEntrySourceEntry;
using kiriview::NavigationDirection;
using kiriview::TestSupport::addInstrumentedMediaEntrySourceFixture;
using kiriview::TestSupport::archiveCollectionForLocalArchiveUrl;
using kiriview::TestSupport::archivePageUrl;
using kiriview::TestSupport::blockInstrumentedMediaEntrySourceDataLoads;
using kiriview::TestSupport::imageDocumentPageCandidate;
using kiriview::TestSupport::instrumentedMediaEntrySourceFactory;
using kiriview::TestSupport::InstrumentedMediaEntrySourceState;
using kiriview::TestSupport::localUrl;
using kiriview::TestSupport::releaseInstrumentedMediaEntrySourceLoads;
using kiriview::TestSupport::staticDisplayTestImagePayload;
using kiriview::TestSupport::staticImageDataDecoder;
using kiriview::TestSupport::testImage;
using kiriview::TestSupport::videoCandidate;

kiriview::ImageDocumentPageCandidateProvider openedCollectionOnlyProvider()
{
    return kiriview::ImageDocumentPageCandidateProvider {
        [](QObject*, QUrl, kiriview::ImageDocumentPageCandidatesCallback,
            kiriview::ImageDocumentPageCandidateLoadErrorCallback errorCallback) {
            kiriview::invokeIfSet(errorCallback,
                kiriview::ImageDocumentPageCandidateLoadError {
                    QStringLiteral("unexpected directory listing") });
            return kiriview::ImageIoJob();
        },
        [](QObject*, QUrl, kiriview::ContainerCandidatesCallback,
            kiriview::KioOperationFailureCallback errorCallback) {
            kiriview::invokeIfSet(errorCallback,
                kiriview::kioOperationValidationFailure(
                    kiriview::KioOperationKind::DirectoryListing, {},
                    QStringLiteral("unexpected container listing")));
            return kiriview::ImageIoJob();
        },
        {},
        {},
    };
}

kiriview::ImageDocumentPageCandidateProvider candidateProviderForStore(
    kiriview::MediaEntrySourceStore* store,
    kiriview::ImageDocumentPageCandidateProvider provider = openedCollectionOnlyProvider())
{
    return kiriview::imageDocumentPageCandidateProviderWithOpenedCollectionEntryLoader(
        std::move(provider),
        [store](QObject* receiver, kiriview::OpenedCollectionScopeLocation openedCollectionScope,
            kiriview::MediaEntrySourceEntriesCallback callback,
            kiriview::MediaEntrySourceErrorCallback errorCallback) {
            return store->loadOpenedCollectionEntries(receiver, std::move(openedCollectionScope),
                std::move(callback), std::move(errorCallback));
        });
}

kiriview::ImageDocumentPageNavigationService::Callbacks navigationCallbacks(
    std::function<void(const QUrl&)> openUrl = {}, std::function<void()> pageNavigationChanged = {})
{
    return kiriview::ImageDocumentPageNavigationService::Callbacks {
        {},
        [openUrl = std::move(openUrl), pageNavigationChanged = std::move(pageNavigationChanged)](
            kiriview::ImageDocumentPageNavigationCommit commit) mutable {
            if (commit.pageNavigationChanged) {
                kiriview::invokeIfSet(pageNavigationChanged);
            }
            for (const kiriview::ImageDocumentPageNavigationEffect& effect : commit.effects) {
                if (const auto* openEffect
                    = std::get_if<kiriview::OpenImageDocumentPageUrlEffect>(&effect)) {
                    kiriview::invokeIfSet(openUrl, openEffect->target.url);
                }
            }
        },
        {},
    };
}

std::optional<kiriview::ImageDocumentPageCandidateListContext> navigationContext(
    kiriview::DisplayedImageLocation displayedImage)
{
    return kiriview::imageDocumentPageCandidateListContextForDisplayedImage(
        std::move(displayedImage));
}
}

class TestMediaEntrySourceStore : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void candidateAndDataLoadsShareOneArchiveOpen();
    void simultaneousCandidateLoadsSharePendingSourceLoad();
    void staleDataLoadCompletionIsIgnoredAfterArchiveSwitch();
    void candidateWrapperPreservesTypedFailure();
    void dataWrapperPreservesTypedFailure();
    void missingDirectDataLoaderReportsTypedValidationFailure();
    void navigationReusesCachedOpenedCollectionCandidates();
    void predecodeLoadsAdjacentOpenedCollectionImagesThroughSource();
    void videoPlaybackDeviceKeepsSourceAliveAfterStoreClear();
    void lifecycleClearsSourceForDifferentArchiveNormalImageAndClear();
};

void TestMediaEntrySourceStore::candidateAndDataLoadsShareOneArchiveOpen()
{
    auto state = std::make_shared<InstrumentedMediaEntrySourceState>();
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/book.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForLocalArchiveUrl(archiveUrl);
    QVERIFY(archiveCollection.has_value());
    const QUrl firstUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("01.png"));
    const QUrl secondUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("02.png"));
    addInstrumentedMediaEntrySourceFixture(state, *archiveCollection,
        { imageDocumentPageCandidate(firstUrl), imageDocumentPageCandidate(secondUrl) });

    kiriview::MediaEntrySourceStore store(instrumentedMediaEntrySourceFactory(state));
    std::vector<MediaEntrySourceEntry> candidates;
    QByteArray firstData;
    QByteArray secondData;
    store.loadOpenedCollectionEntries(nullptr, *archiveCollection,
        [&candidates](
            std::vector<MediaEntrySourceEntry> loaded) { candidates = std::move(loaded); },
        {});
    store.loadOpenedCollectionEntries(nullptr, *archiveCollection, [](auto) { }, {});
    store.loadOpenedCollectionImageData(nullptr,
        kiriview::ImageDecodeRequest::fromLocation(1,
            kiriview::DisplayedImageLocation::fromOpenedCollectionScope(
                firstUrl, *archiveCollection)),
        [&firstData](kiriview::ImageSourceData data) { firstData = std::move(data.data); }, {});
    store.loadOpenedCollectionImageData(nullptr,
        kiriview::ImageDecodeRequest::fromLocation(2,
            kiriview::DisplayedImageLocation::fromOpenedCollectionScope(
                secondUrl, *archiveCollection)),
        [&secondData](kiriview::ImageSourceData data) { secondData = std::move(data.data); }, {});

    QCOMPARE(candidates.size(), std::size_t(2));
    QCOMPARE(firstData, QByteArrayLiteral("image"));
    QCOMPARE(secondData, QByteArrayLiteral("image"));
    QCOMPARE(state->openCount.load(), 1);
    QCOMPARE(state->candidateLoadCount.load(), 1);
    QCOMPARE(state->dataLoadCount.load(), 2);
}

void TestMediaEntrySourceStore::simultaneousCandidateLoadsSharePendingSourceLoad()
{
    auto state = std::make_shared<InstrumentedMediaEntrySourceState>();
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/book.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForLocalArchiveUrl(archiveUrl);
    QVERIFY(archiveCollection.has_value());
    const QUrl pageUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("01.png"));
    addInstrumentedMediaEntrySourceFixture(
        state, *archiveCollection, { imageDocumentPageCandidate(pageUrl) });

    kiriview::MediaEntrySourceStore store(instrumentedMediaEntrySourceFactory(state));
    int callbackCount = 0;
    kiriview::ImageIoJob firstJob = store.loadOpenedCollectionEntries(this, *archiveCollection,
        [&callbackCount](std::vector<MediaEntrySourceEntry>) { ++callbackCount; }, {});
    kiriview::ImageIoJob secondJob = store.loadOpenedCollectionEntries(this, *archiveCollection,
        [&callbackCount](std::vector<MediaEntrySourceEntry>) { ++callbackCount; }, {});

    QTRY_COMPARE(callbackCount, 2);
    QCOMPARE(state->openCount.load(), 1);
    QCOMPARE(state->candidateLoadCount.load(), 1);
}

void TestMediaEntrySourceStore::staleDataLoadCompletionIsIgnoredAfterArchiveSwitch()
{
    auto state = std::make_shared<InstrumentedMediaEntrySourceState>();
    const QUrl firstArchiveUrl = localUrl(QStringLiteral("/books/a.cbz"));
    const QUrl secondArchiveUrl = localUrl(QStringLiteral("/books/b.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> firstArchiveCollection
        = archiveCollectionForLocalArchiveUrl(firstArchiveUrl);
    const std::optional<kiriview::OpenedCollectionScopeLocation> secondArchiveCollection
        = archiveCollectionForLocalArchiveUrl(secondArchiveUrl);
    QVERIFY(firstArchiveCollection.has_value());
    QVERIFY(secondArchiveCollection.has_value());
    const QUrl firstPageUrl
        = archivePageUrl(firstArchiveCollection->rootUrl(), QStringLiteral("01.png"));
    const QUrl secondPageUrl
        = archivePageUrl(secondArchiveCollection->rootUrl(), QStringLiteral("01.png"));
    addInstrumentedMediaEntrySourceFixture(
        state, *firstArchiveCollection, { imageDocumentPageCandidate(firstPageUrl) });
    addInstrumentedMediaEntrySourceFixture(
        state, *secondArchiveCollection, { imageDocumentPageCandidate(secondPageUrl) });
    blockInstrumentedMediaEntrySourceDataLoads(state);

    kiriview::MediaEntrySourceStore store(instrumentedMediaEntrySourceFactory(state));
    store.prepareForOpenedCollectionScope(*firstArchiveCollection);
    int staleCallbackCount = 0;
    kiriview::ImageIoJob staleJob = store.loadOpenedCollectionImageData(this,
        kiriview::ImageDecodeRequest::fromLocation(1,
            kiriview::DisplayedImageLocation::fromOpenedCollectionScope(
                firstPageUrl, *firstArchiveCollection)),
        [&staleCallbackCount](kiriview::ImageSourceData) { ++staleCallbackCount; }, {});
    QTRY_COMPARE(state->waitingDataLoadCount.load(), 1);

    store.prepareForOpenedCollectionScope(*secondArchiveCollection);
    releaseInstrumentedMediaEntrySourceLoads(state);

    QTRY_VERIFY(!staleJob.isActive());
    QCOMPARE(staleCallbackCount, 0);
    QVERIFY(store.hasCurrentOpenedCollectionScope(*secondArchiveCollection));
}

void TestMediaEntrySourceStore::candidateWrapperPreservesTypedFailure()
{
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/broken.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForLocalArchiveUrl(archiveUrl);
    QVERIFY(archiveCollection.has_value());
    const kiriview::MediaEntrySourceError expectedFailure {
        kiriview::MediaEntrySourceErrorCause::EntryListingFailed,
        kiriview::MediaEntrySourceBackendKind::LibArchive,
        kiriview::MediaEntrySourceOperation::ListEntries,
        archiveUrl,
        QStringLiteral("nested/chapter.cbz"),
        QStringLiteral("candidate traversal stopped at a malformed nested entry"),
    };
    kiriview::MediaEntrySourceStore store(
        [expectedFailure](const kiriview::OpenedCollectionScopeLocation&,
            const kiriview::MediaEntrySourceOpenContext&) -> kiriview::MediaEntrySourceOpenResult {
            return std::unexpected(expectedFailure);
        });
    kiriview::ImageDocumentPageCandidateProvider provider = candidateProviderForStore(&store);
    bool candidatesReported = false;
    std::optional<kiriview::MediaEntrySourceError> preservedFailure = std::nullopt;

    provider.openedCollectionCandidates(
        nullptr, *archiveCollection,
        [&candidatesReported](
            std::vector<kiriview::ImageDocumentPageCandidate>) { candidatesReported = true; },
        [&preservedFailure](
            kiriview::MediaEntrySourceError failure) { preservedFailure = std::move(failure); });

    QVERIFY(!candidatesReported);
    QVERIFY(preservedFailure.has_value());
    QCOMPARE(preservedFailure->cause, expectedFailure.cause);
    QCOMPARE(preservedFailure->backend, expectedFailure.backend);
    QCOMPARE(preservedFailure->operation, expectedFailure.operation);
    QCOMPARE(preservedFailure->collectionUrl, expectedFailure.collectionUrl);
    QCOMPARE(preservedFailure->entryPath, expectedFailure.entryPath);
    QCOMPARE(preservedFailure->diagnosticDetail, expectedFailure.diagnosticDetail);
}

void TestMediaEntrySourceStore::dataWrapperPreservesTypedFailure()
{
    auto state = std::make_shared<InstrumentedMediaEntrySourceState>();
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/book.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForLocalArchiveUrl(archiveUrl);
    QVERIFY(archiveCollection.has_value());
    const QUrl existingUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("01.png"));
    const QUrl missingUrl
        = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("missing.png"));
    addInstrumentedMediaEntrySourceFixture(
        state, *archiveCollection, { imageDocumentPageCandidate(existingUrl) });

    kiriview::MediaEntrySourceStore store(instrumentedMediaEntrySourceFactory(state));
    store.prepareForOpenedCollectionScope(*archiveCollection);
    kiriview::ImageDecodeDependencies dependencies = store.wrapDecodeDependencies({});
    bool dataReported = false;
    std::optional<kiriview::ImageDataLoadError> loadError = std::nullopt;

    dependencies.dataLoader(
        nullptr,
        kiriview::ImageDecodeRequest::fromLocation(1,
            kiriview::DisplayedImageLocation::fromOpenedCollectionScope(
                missingUrl, *archiveCollection)),
        [&dataReported](kiriview::ImageSourceData) { dataReported = true; },
        [&loadError](kiriview::ImageDataLoadError error) { loadError = std::move(error); });

    QVERIFY(!dataReported);
    QVERIFY(loadError.has_value());
    const auto* preservedFailure = std::get_if<kiriview::MediaEntrySourceError>(&*loadError);
    QVERIFY(preservedFailure != nullptr);
    QCOMPARE(preservedFailure->cause, kiriview::MediaEntrySourceErrorCause::EntryNotFound);
    QCOMPARE(preservedFailure->backend, kiriview::MediaEntrySourceBackendKind::Unknown);
    QCOMPARE(preservedFailure->operation, kiriview::MediaEntrySourceOperation::ReadImageData);
    QCOMPARE(preservedFailure->collectionUrl, archiveCollection->fileUrl());
    QCOMPARE(preservedFailure->entryPath, missingUrl.toString());
    QCOMPARE(preservedFailure->diagnosticDetail,
        QStringLiteral("missing fake media entry source image data"));
}

void TestMediaEntrySourceStore::missingDirectDataLoaderReportsTypedValidationFailure()
{
    auto state = std::make_shared<InstrumentedMediaEntrySourceState>();
    kiriview::MediaEntrySourceStore store(instrumentedMediaEntrySourceFactory(state));
    kiriview::ImageDecodeDependencies dependencies = store.wrapDecodeDependencies({});
    const QUrl imageUrl = localUrl(QStringLiteral("/images/direct.png"));
    bool dataReported = false;
    std::optional<kiriview::ImageDataLoadError> loadError = std::nullopt;

    dependencies.dataLoader(
        nullptr, kiriview::ImageDecodeRequest::fromUrl(1, imageUrl),
        [&dataReported](kiriview::ImageSourceData) { dataReported = true; },
        [&loadError](kiriview::ImageDataLoadError error) { loadError = std::move(error); });

    QVERIFY(!dataReported);
    QVERIFY(loadError.has_value());
    const auto* failure = std::get_if<kiriview::KioOperationFailure>(&*loadError);
    QVERIFY(failure != nullptr);
    QCOMPARE(failure->operationKind, kiriview::KioOperationKind::ImageDataRead);
    QCOMPARE(failure->targetUrl, imageUrl);
    QCOMPARE(failure->cause, kiriview::KioOperationFailureCause::Validation);
    QVERIFY(!failure->rawErrorCode.has_value());
    QVERIFY(!failure->canceled);
    QVERIFY(failure->userMessage.isEmpty());
    QVERIFY(!failure->diagnosticDetail.isEmpty());
    QVERIFY(!failure->retryable);
}

void TestMediaEntrySourceStore::navigationReusesCachedOpenedCollectionCandidates()
{
    auto state = std::make_shared<InstrumentedMediaEntrySourceState>();
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/book.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForLocalArchiveUrl(archiveUrl);
    QVERIFY(archiveCollection.has_value());
    const QUrl firstUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("01.png"));
    const QUrl secondUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("02.png"));
    const QUrl thirdUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("03.png"));
    addInstrumentedMediaEntrySourceFixture(state, *archiveCollection,
        { imageDocumentPageCandidate(firstUrl), imageDocumentPageCandidate(secondUrl),
            imageDocumentPageCandidate(thirdUrl) });

    kiriview::MediaEntrySourceStore store(instrumentedMediaEntrySourceFactory(state));
    QUrl openedUrl;
    kiriview::ImageDocumentPageNavigationService service(candidateProviderForStore(&store),
        navigationCallbacks([&openedUrl](const QUrl& url) { openedUrl = url; }));

    service.updatePageNavigation(navigationContext(
        kiriview::DisplayedImageLocation::fromOpenedCollectionScope(firstUrl, *archiveCollection)));
    QTRY_COMPARE(service.pageCount(), 3);
    QCOMPARE(service.currentPageNumber(), 1);
    QCOMPARE(state->openCount.load(), 1);
    QCOMPARE(state->candidateLoadCount.load(), 1);

    service.openAdjacentPage(
        navigationContext(kiriview::DisplayedImageLocation::fromOpenedCollectionScope(
            firstUrl, *archiveCollection)),
        NavigationDirection::Next);
    QCOMPARE(openedUrl, secondUrl);
    QCOMPARE(state->openCount.load(), 1);
    QCOMPARE(state->candidateLoadCount.load(), 1);

    service.updatePageNavigation(
        navigationContext(kiriview::DisplayedImageLocation::fromOpenedCollectionScope(
            secondUrl, *archiveCollection)));
    QCOMPARE(service.currentPageNumber(), 2);
    QCOMPARE(service.pageCount(), 3);
    QCOMPARE(state->openCount.load(), 1);
    QCOMPARE(state->candidateLoadCount.load(), 1);
}

void TestMediaEntrySourceStore::predecodeLoadsAdjacentOpenedCollectionImagesThroughSource()
{
    auto state = std::make_shared<InstrumentedMediaEntrySourceState>();
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/book.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForLocalArchiveUrl(archiveUrl);
    QVERIFY(archiveCollection.has_value());
    const QUrl firstUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("01.png"));
    const QUrl displayedUrl
        = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("02.png"));
    const QUrl thirdUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("03.png"));
    addInstrumentedMediaEntrySourceFixture(state, *archiveCollection,
        { imageDocumentPageCandidate(firstUrl), imageDocumentPageCandidate(displayedUrl),
            imageDocumentPageCandidate(thirdUrl) });

    kiriview::MediaEntrySourceStore store(instrumentedMediaEntrySourceFactory(state));
    kiriview::ImageDocumentPageNavigationService navigationService(
        candidateProviderForStore(&store), navigationCallbacks());
    kiriview::ImageDocumentPageCandidateListSnapshot candidateSnapshot;
    bool candidateSnapshotReady = false;
    const std::optional<kiriview::ImageDocumentPageCandidateListContext> candidateContext
        = navigationContext(kiriview::DisplayedImageLocation::fromOpenedCollectionScope(
            displayedUrl, *archiveCollection));
    QVERIFY(candidateContext.has_value());
    navigationService.ensurePageCandidateSnapshot(
        *candidateContext, [&candidateSnapshot, &candidateSnapshotReady](auto result) {
            candidateSnapshot = std::move(result.snapshot);
            candidateSnapshotReady = result.succeeded;
        });
    QTRY_VERIFY(candidateSnapshotReady);

    kiriview::ImageDecodeDependencies imageDecodeDependencies;
    imageDecodeDependencies.dataPlanner
        = kiriview::TestSupport::imageDataDecodePlanner(staticImageDataDecoder());
    kiriview::ImagePredecodeCoordinator coordinator(
        store.wrapDecodeDependencies(std::move(imageDecodeDependencies)),
        kiriview::PowerSaverProvider {}, 1024 * 1024);

    kiriview::DisplayedPredecodeImage displayedImage {
        kiriview::DisplayedImageLocation::fromOpenedCollectionScope(
            displayedUrl, *archiveCollection),
        true,
        staticDisplayTestImagePayload(testImage()),
    };
    coordinator.schedule(kiriview::ImagePredecodeCoordinator::Context {
        displayedImage.location,
        { std::move(displayedImage) },
        {},
        -1,
        {},
        false,
        std::move(candidateSnapshot),
    });

    QTRY_VERIFY(coordinator
            .findPredecodedImage(kiriview::DisplayedImageLocation::fromOpenedCollectionScope(
                thirdUrl, *archiveCollection))
            .has_value());
    QTRY_VERIFY(coordinator
            .findPredecodedImage(kiriview::DisplayedImageLocation::fromOpenedCollectionScope(
                firstUrl, *archiveCollection))
            .has_value());
    QCOMPARE(state->openCount.load(), 1);
    QCOMPARE(state->candidateLoadCount.load(), 1);
    QCOMPARE(state->dataLoadCount.load(), 2);
}

void TestMediaEntrySourceStore::videoPlaybackDeviceKeepsSourceAliveAfterStoreClear()
{
    auto state = std::make_shared<InstrumentedMediaEntrySourceState>();
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/book.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForLocalArchiveUrl(archiveUrl);
    QVERIFY(archiveCollection.has_value());
    const QUrl videoUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("01.mp4"));
    addInstrumentedMediaEntrySourceFixture(state, *archiveCollection, { videoCandidate(videoUrl) });

    std::optional<kiriview::MediaEntrySourceVideoPlaybackDeviceResult> retainedResult
        = std::nullopt;
    {
        kiriview::MediaEntrySourceStore store(instrumentedMediaEntrySourceFactory(state));
        store.prepareForOpenedCollectionScope(*archiveCollection);
        retainedResult.emplace(
            store.loadOpenedCollectionVideoPlaybackDevice(*archiveCollection, videoUrl));
        auto* device = kiriview::mediaEntrySourceResultValue(*retainedResult);
        QVERIFY(device != nullptr);
        QVERIFY(device->sourceOwner != nullptr);
        QVERIFY(device->device != nullptr);
        QCOMPARE(device->device->readAll(), QByteArrayLiteral("image"));
        QCOMPARE(state->openCount.load(), 1);
        QCOMPARE(state->playbackDeviceLoadCount.load(), 1);

        store.clear();
        QCOMPARE(state->sourceDestructionCount.load(), 0);
    }

    QCOMPARE(state->sourceDestructionCount.load(), 0);
    retainedResult.reset();
    QCOMPARE(state->sourceDestructionCount.load(), 1);
}

void TestMediaEntrySourceStore::lifecycleClearsSourceForDifferentArchiveNormalImageAndClear()
{
    auto state = std::make_shared<InstrumentedMediaEntrySourceState>();
    const QUrl firstArchiveUrl = localUrl(QStringLiteral("/books/a.cbz"));
    const QUrl secondArchiveUrl = localUrl(QStringLiteral("/books/b.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> firstArchiveCollection
        = archiveCollectionForLocalArchiveUrl(firstArchiveUrl);
    const std::optional<kiriview::OpenedCollectionScopeLocation> secondArchiveCollection
        = archiveCollectionForLocalArchiveUrl(secondArchiveUrl);
    QVERIFY(firstArchiveCollection.has_value());
    QVERIFY(secondArchiveCollection.has_value());
    const QUrl firstPageUrl
        = archivePageUrl(firstArchiveCollection->rootUrl(), QStringLiteral("01.png"));
    const QUrl secondPageUrl
        = archivePageUrl(secondArchiveCollection->rootUrl(), QStringLiteral("01.png"));
    addInstrumentedMediaEntrySourceFixture(
        state, *firstArchiveCollection, { imageDocumentPageCandidate(firstPageUrl) });
    addInstrumentedMediaEntrySourceFixture(
        state, *secondArchiveCollection, { imageDocumentPageCandidate(secondPageUrl) });

    kiriview::MediaEntrySourceStore store(instrumentedMediaEntrySourceFactory(state));
    store.loadOpenedCollectionEntries(nullptr, *firstArchiveCollection, [](auto) { }, {});
    QCOMPARE(state->openCount.load(), 1);
    QVERIFY(store.hasCurrentOpenedCollectionScope(*firstArchiveCollection));

    store.prepareForOpenedCollectionScope(*secondArchiveCollection);
    QVERIFY(store.hasCurrentOpenedCollectionScope(*secondArchiveCollection));
    store.loadOpenedCollectionEntries(nullptr, *secondArchiveCollection, [](auto) { }, {});
    QCOMPARE(state->openCount.load(), 2);

    store.prepareForOpenedCollectionScope(kiriview::OpenedCollectionScopeLocation::none());
    QVERIFY(!store.hasCurrentOpenedCollectionScope());

    store.loadOpenedCollectionEntries(nullptr, *secondArchiveCollection, [](auto) { }, {});
    QCOMPARE(state->openCount.load(), 3);
    store.clear();
    QVERIFY(!store.hasCurrentOpenedCollectionScope());
}

QTEST_GUILESS_MAIN(TestMediaEntrySourceStore)

#include "tst_mediaentrysourcestore.moc"
