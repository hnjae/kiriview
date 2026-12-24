// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "thumbnail/thumbnailgeneration.h"

#include "decoding/imagedecodeworkspace.h"
#include "decoding/imagesourcedata.h"

#include <QBuffer>
#include <QColor>
#include <QCoreApplication>
#include <QFile>
#include <QImage>
#include <QImageWriter>
#include <QMetaObject>
#include <QObject>
#include <QSize>
#include <QString>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <memory>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace {
using Bucket = kiriview::ActiveNavigationThumbnailDemandBucket;
using Status = kiriview::ThumbnailGenerationStatus;

class ThumbnailStaticDisplaySource final : public kiriview::StaticImageDisplaySource
{
public:
    QSize imageSize() const override { return QSize(4, 4); }
    qsizetype byteCost() const override { return 1; }
    bool supportsRasterDisplayRefinement() const override { return true; }
    std::optional<qsizetype> rasterDisplayRefinementPeakByteCost(const QSize& size) const override
    {
        return size == imageSize() ? std::optional<qsizetype>(80) : std::nullopt;
    }
    kiriview::StaticImageDisplayDecodeResult decodeRasterDisplayImage(
        const QSize& size) const override
    {
        return decodeImage(size);
    }
    kiriview::StaticImageDisplayDecodeResult decodeBlockingDisplayImage(int) const override
    {
        return decodeImage(imageSize());
    }

    mutable int decodeCount = 0;

private:
    kiriview::StaticImageDisplayDecodeResult decodeImage(const QSize& size) const
    {
        ++decodeCount;
        QImage image(size, QImage::Format_RGBA8888_Premultiplied);
        image.fill(Qt::green);
        return { std::move(image), {} };
    }
};

void drainQueuedCalls()
{
    QCoreApplication::sendPostedEvents();
    QCoreApplication::processEvents();
}

QByteArray encodedPngData()
{
    QImage image(QSize(4, 3), QImage::Format_RGBA8888);
    image.fill(QColor(Qt::green));

    QByteArray data;
    QBuffer buffer(&data);
    if (!buffer.open(QIODevice::WriteOnly)) {
        qFatal("cannot open in-memory image buffer");
    }
    QImageWriter writer(&buffer, QByteArrayLiteral("png"));
    if (!writer.write(image)) {
        return {};
    }
    return data;
}

QByteArray animatedTwoPixelGifData()
{
    return QByteArray::fromHex("47494638396102000100800000000000ffffff"
                               "21ff0b4e45545343415045322e300301000000"
                               "21f904000a000000"
                               "2c0000000002000100000202040a00"
                               "21f904000a000000"
                               "2c0000000002000100000202040a00"
                               "3b");
}

QByteArray fixtureData(const QString& fileName)
{
    QFile file(QStringLiteral(KIRIVIEW_TEST_SOURCE_DIR "/../fixtures/") + fileName);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray {};
}

kiriview::ThumbnailGenerationRequest generationRequest(Bucket bucket = Bucket::Normal)
{
    kiriview::ThumbnailGenerationRequest request;
    request.localPathBytes = QByteArrayLiteral("/missing/source.png");
    request.sourceUrl = QUrl::fromLocalFile(QStringLiteral("/missing/source.png"));
    request.sourceLabel = QStringLiteral("source.png");
    request.requestedBucket = bucket;
    request.cacheInstallEnabled = false;
    return request;
}

struct ImageCleanupObservation
{
    std::shared_ptr<kiriview::ImageDecodeWorkspaceBudget> budget;
    uchar* pixels = nullptr;
    bool cleanupCalled = false;
    bool reservationHeldDuringCleanup = false;

    ~ImageCleanupObservation() { delete[] pixels; }
};

void observeImageCleanup(void* context)
{
    auto* observation = static_cast<ImageCleanupObservation*>(context);
    observation->cleanupCalled = true;
    observation->reservationHeldDuringCleanup = observation->budget->reservedByteCount() > 0;
    delete[] observation->pixels;
    observation->pixels = nullptr;
}

class ScopedEnvironmentVariable final
{
public:
    ScopedEnvironmentVariable(const char* name, QByteArray value)
        : m_name(name)
        , m_wasSet(qEnvironmentVariableIsSet(name))
        , m_original(qgetenv(name))
    {
        qputenv(m_name, std::move(value));
    }

    ~ScopedEnvironmentVariable()
    {
        if (m_wasSet) {
            qputenv(m_name, m_original);
        } else {
            qunsetenv(m_name);
        }
    }

    Q_DISABLE_COPY_MOVE(ScopedEnvironmentVariable)

private:
    const char* m_name;
    bool m_wasSet = false;
    QByteArray m_original;
};

}

class TestThumbnailGeneration : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void injectedBytesLoaderProvidesGenerationBytes();
    void injectedDecoderReceivesLoadedBytesAndBucketEdge();
    void injectedScalingPolicySuppliesDecoderEdge();
    void openedCollectionIdentityFailureSkipsBytesLoader();
    void injectedCacheHitSkipsBytesLoader();
    void injectedCacheInstallPublishesInstalledPath();
    void directVideoInvalidRequestPublishesFailureWithoutLoadingBytes();
    void directVideoFailurePreservesTypedCategory_data();
    void directVideoFailurePreservesTypedCategory();
    void directVideoFailureRetainsWorkspaceUntilProviderRetires();
    void directVideoReadyWaitsForProviderRetirementBeforePostprocess();
    void directVideoRequiresWorkspaceAdmissionBeforeProviderStart();
    void directVideoRetainsOutputWorkspaceUntilLastAliasRetires();
    void defaultImageBytesLoaderRejectsSourceOverBudget();
    void defaultImageDecoderRejectsApngOverWorkspaceBudget();
    void defaultImageDecoderRejectsGifScaleWorkspaceOverBudget();
    void staticThumbnailProducerRequiresFullPeakAdmission();
    void generatedApngRetainsWorkspaceUntilLastImageAliasRetires();
    void defaultCacheHitRequiresWorkspaceAndRetainsItThroughAliases();
    void outdatedCacheEntryIsRegenerated();
    void defaultCacheLookupWaitsForPriorityAdmissionBeforeWorkerSubmission();
    void cancelingPendingDefaultCacheLookupSuppressesWorkerSubmission();
    void destroyingPendingDefaultCacheLookupReceiverRetiresExactlyOnce();
    void cacheInstallFailureRetainsUsableImageAndDiagnostic();
};

void TestThumbnailGeneration::defaultCacheLookupWaitsForPriorityAdmissionBeforeWorkerSubmission()
{
    constexpr qsizetype budgetByteCount = qsizetype { 64 } * 1024 * 1024;
    auto budget
        = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(budgetByteCount, budgetByteCount);
    kiriview::ImageDecodeWorkspaceLease occupancy
        = kiriview::ImageDecodeWorkspaceDetail::startLease(*budget);
    QVERIFY(kiriview::ImageDecodeWorkspaceDetail::tryReserve(occupancy, budgetByteCount));

    int workerSubmissionCount = 0;
    std::vector<kiriview::ImageDecodeWorkspacePriority> completionOrder;
    kiriview::ImageWorkerScheduler scheduler(
        [&workerSubmissionCount](QObject*, kiriview::ImageWorkerOperation operation,
            kiriview::ImageWorkerCompletion completion) {
            ++workerSubmissionCount;
            operation();
            completion();
            return kiriview::ImageWorkerTask {};
        });
    const kiriview::ThumbnailCacheLookupProvider provider
        = kiriview::defaultThumbnailCacheLookupProvider(scheduler, budget);

    auto startLookup = [&](kiriview::ImageDecodeWorkspacePriority priority) {
        kiriview::ThumbnailCacheLookupRequest request;
        request.localPathBytes = QByteArrayLiteral("/missing/thumbnail-source.png");
        request.originalIdentity
            = kiriview::ThumbnailOriginalIdentity::fromLocalPathBytes(request.localPathBytes);
        request.requestedBucket = Bucket::Normal;
        request.workspacePriority = priority;
        return provider(this, std::move(request),
            [&completionOrder, priority](
                kiriview::ThumbnailCacheLookupResult) { completionOrder.push_back(priority); });
    };

    kiriview::ImageIoJob speculative
        = startLookup(kiriview::ImageDecodeWorkspacePriority::Speculative);
    kiriview::ImageIoJob demanded = startLookup(kiriview::ImageDecodeWorkspacePriority::Demanded);
    QCOMPARE(workerSubmissionCount, 0);
    QVERIFY(completionOrder.empty());

    occupancy = {};
    drainQueuedCalls();

    QCOMPARE(workerSubmissionCount, 2);
    const std::vector expectedOrder {
        kiriview::ImageDecodeWorkspacePriority::Demanded,
        kiriview::ImageDecodeWorkspacePriority::Speculative,
    };
    QCOMPARE(completionOrder, expectedOrder);
    QVERIFY(!demanded.isActive());
    QVERIFY(!speculative.isActive());
}

void TestThumbnailGeneration::cancelingPendingDefaultCacheLookupSuppressesWorkerSubmission()
{
    constexpr qsizetype budgetByteCount = qsizetype { 64 } * 1024 * 1024;
    auto budget
        = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(budgetByteCount, budgetByteCount);
    kiriview::ImageDecodeWorkspaceLease occupancy
        = kiriview::ImageDecodeWorkspaceDetail::startLease(*budget);
    QVERIFY(kiriview::ImageDecodeWorkspaceDetail::tryReserve(occupancy, budgetByteCount));

    int workerSubmissionCount = 0;
    kiriview::ImageWorkerScheduler scheduler(
        [&workerSubmissionCount](
            QObject*, kiriview::ImageWorkerOperation, kiriview::ImageWorkerCompletion) {
            ++workerSubmissionCount;
            return kiriview::ImageWorkerTask {};
        });
    const kiriview::ThumbnailCacheLookupProvider provider
        = kiriview::defaultThumbnailCacheLookupProvider(scheduler, budget);
    kiriview::ThumbnailCacheLookupRequest request;
    request.localPathBytes = QByteArrayLiteral("/missing/thumbnail-source.png");
    request.originalIdentity
        = kiriview::ThumbnailOriginalIdentity::fromLocalPathBytes(request.localPathBytes);
    request.requestedBucket = Bucket::Normal;
    request.workspacePriority = kiriview::ImageDecodeWorkspacePriority::Speculative;
    bool delivered = false;
    kiriview::ImageIoJob job = provider(this, std::move(request),
        [&delivered](kiriview::ThumbnailCacheLookupResult) { delivered = true; });

    QVERIFY(job.isActive());
    QCOMPARE(workerSubmissionCount, 0);
    job.cancel();
    occupancy = {};
    drainQueuedCalls();

    QCOMPARE(workerSubmissionCount, 0);
    QVERIFY(!delivered);
    QCOMPARE(budget->reservedByteCount(), qsizetype(0));
}

void TestThumbnailGeneration::destroyingPendingDefaultCacheLookupReceiverRetiresExactlyOnce()
{
    constexpr qsizetype budgetByteCount = qsizetype { 64 } * 1024 * 1024;
    auto budget
        = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(budgetByteCount, budgetByteCount);
    kiriview::ImageDecodeWorkspaceLease occupancy
        = kiriview::ImageDecodeWorkspaceDetail::startLease(*budget);
    QVERIFY(kiriview::ImageDecodeWorkspaceDetail::tryReserve(occupancy, budgetByteCount));

    int workerSubmissionCount = 0;
    kiriview::ImageWorkerScheduler scheduler(
        [&workerSubmissionCount](
            QObject*, kiriview::ImageWorkerOperation, kiriview::ImageWorkerCompletion) {
            ++workerSubmissionCount;
            return kiriview::ImageWorkerTask {};
        });
    const kiriview::ThumbnailCacheLookupProvider provider
        = kiriview::defaultThumbnailCacheLookupProvider(scheduler, budget);
    kiriview::ThumbnailCacheLookupRequest request;
    request.localPathBytes = QByteArrayLiteral("/missing/thumbnail-source.png");
    request.originalIdentity
        = kiriview::ThumbnailOriginalIdentity::fromLocalPathBytes(request.localPathBytes);
    request.requestedBucket = Bucket::Normal;
    request.workspacePriority = kiriview::ImageDecodeWorkspacePriority::Speculative;

    auto receiver = std::make_unique<QObject>();
    bool delivered = false;
    int retirementCount = 0;
    kiriview::ImageIoJob job = provider(receiver.get(), std::move(request),
        [&delivered](kiriview::ThumbnailCacheLookupResult) { delivered = true; });
    job.setRetirementCallback([&retirementCount]() { ++retirementCount; });

    QVERIFY(job.isActive());
    QCOMPARE(workerSubmissionCount, 0);
    receiver.reset();

    QVERIFY(!job.isActive());
    QCOMPARE(retirementCount, 1);
    job.cancel();
    occupancy = {};
    drainQueuedCalls();

    QCOMPARE(retirementCount, 1);
    QCOMPARE(workerSubmissionCount, 0);
    QVERIFY(!delivered);
    QCOMPARE(budget->reservedByteCount(), qsizetype(0));
}

void TestThumbnailGeneration::injectedBytesLoaderProvidesGenerationBytes()
{
    kiriview::ThumbnailGenerationDependencies dependencies;
    int bytesLoadCount = 0;
    dependencies.bytesLoader
        = [&bytesLoadCount](const kiriview::ThumbnailGenerationRequest&, QString*) {
              ++bytesLoadCount;
              return encodedPngData();
          };

    const kiriview::ThumbnailGenerationResult result
        = kiriview::generateThumbnail(generationRequest(), std::move(dependencies));

    QCOMPARE(bytesLoadCount, 1);
    QCOMPARE(result.status, Status::Ready);
    QCOMPARE(result.requestedBucket, Bucket::Normal);
    QCOMPARE(result.image.size(), QSize(4, 3));
    QCOMPARE(result.image.format(), QImage::Format_RGBA8888);
    QVERIFY(result.installedCachePath.isEmpty());
}

void TestThumbnailGeneration::defaultImageBytesLoaderRejectsSourceOverBudget()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("oversized.png"));
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(QByteArray(32, 'x')), qint64(32));
    file.close();

    auto budget = std::make_shared<kiriview::ImageSourceDataBudget>(16, 16);
    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.sourceDataBudget = budget;
    int decodeCount = 0;
    dependencies.imageDecoder = [&decodeCount](QByteArray, int) {
        ++decodeCount;
        return kiriview::ThumbnailGenerationImageDecodeResult {
            {},
            {},
            QImage(QSize(1, 1), QImage::Format_RGBA8888),
        };
    };
    kiriview::ThumbnailGenerationRequest request = generationRequest();
    request.localPathBytes = QFile::encodeName(path);
    request.sourceUrl = QUrl::fromLocalFile(path);

    const kiriview::ThumbnailGenerationResult result
        = kiriview::generateThumbnail(std::move(request), std::move(dependencies));

    QCOMPARE(result.status, Status::Failed);
    QVERIFY(!result.errorString.isEmpty());
    QCOMPARE(decodeCount, 0);
    QCOMPARE(budget->reservedByteCount(), qsizetype(0));
}

void TestThumbnailGeneration::defaultImageDecoderRejectsApngOverWorkspaceBudget()
{
    const QByteArray apng = fixtureData(QStringLiteral("animated-smoke.apng"));
    QVERIFY(!apng.isEmpty());
    auto budget = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(1, 1);
    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.bytesLoader = [apng](const kiriview::ThumbnailGenerationRequest&, QString*) {
        return kiriview::ImageSourceData(apng);
    };
    dependencies.workspaceBudget = budget;

    const kiriview::ThumbnailGenerationResult result
        = kiriview::generateThumbnail(generationRequest(), std::move(dependencies));

    QCOMPARE(result.status, kiriview::ThumbnailGenerationStatus::ResourceLimitExceeded);
    QVERIFY(!result.errorString.isEmpty());
    QCOMPARE(budget->reservedByteCount(), qsizetype(0));
}

void TestThumbnailGeneration::defaultImageDecoderRejectsGifScaleWorkspaceOverBudget()
{
    const QByteArray gif = animatedTwoPixelGifData();
    auto budget = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(1050000, 1050000);
    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.bytesLoader = [gif](const kiriview::ThumbnailGenerationRequest&, QString*) {
        return kiriview::ImageSourceData(gif);
    };
    dependencies.maximumLongEdgeForBucket = [](Bucket) { return 1; };
    dependencies.workspaceBudget = budget;

    const kiriview::ThumbnailGenerationResult result
        = kiriview::generateThumbnail(generationRequest(), std::move(dependencies));

    QCOMPARE(result.status, kiriview::ThumbnailGenerationStatus::ResourceLimitExceeded);
    QVERIFY(!result.errorString.isEmpty());
    QCOMPARE(budget->reservedByteCount(), qsizetype(0));
}

void TestThumbnailGeneration::staticThumbnailProducerRequiresFullPeakAdmission()
{
    constexpr qsizetype retainedBasisByteCount = 4;
    constexpr qsizetype producerPeakByteCount = 80;
    auto source = std::make_shared<ThumbnailStaticDisplaySource>();
    kiriview::StaticDisplayImagePayload payload;
    payload.originalSize = source->imageSize();
    payload.image = QImage(QSize(1, 1), QImage::Format_RGBA8888_Premultiplied);
    payload.image.fill(Qt::blue);
    payload.quality = kiriview::DisplayImageQuality::FirstDisplay;
    payload.refinementSource = source;
    const kiriview::DecodedImage decoded = kiriview::StaticDecodedImage { std::move(payload), {} };
    QCOMPARE(std::get<kiriview::StaticDecodedImage>(decoded).displayImage.retainedRasterByteCost(),
        retainedBasisByteCount);

    auto insufficientBudget = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(
        retainedBasisByteCount + producerPeakByteCount - 1,
        retainedBasisByteCount + producerPeakByteCount - 1);
    {
        const kiriview::ThumbnailGenerationImageDecodeResult rejected
            = kiriview::renderDecodedThumbnailImage(decoded, 4, insufficientBudget);
        QVERIFY(rejected.image.isNull());
        QCOMPARE(rejected.failureCause, kiriview::DecodedImageFailureCause::ResourceLimitExceeded);
        QCOMPARE(source->decodeCount, 0);
        QCOMPARE(insufficientBudget->reservedByteCount(), qsizetype(0));
    }

    auto exactBudget = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(
        retainedBasisByteCount + producerPeakByteCount,
        retainedBasisByteCount + producerPeakByteCount);
    {
        const kiriview::ThumbnailGenerationImageDecodeResult admitted
            = kiriview::renderDecodedThumbnailImage(decoded, 4, exactBudget);
        QVERIFY(!admitted.image.isNull());
        QCOMPARE(source->decodeCount, 1);
        QCOMPARE(admitted.transformationLease.reservedByteCount(), qsizetype(64));
        QCOMPARE(exactBudget->reservedByteCount(), qsizetype(64));
    }
    QCOMPARE(exactBudget->reservedByteCount(), qsizetype(0));
}

void TestThumbnailGeneration::generatedApngRetainsWorkspaceUntilLastImageAliasRetires()
{
    const QByteArray apng = fixtureData(QStringLiteral("animated-smoke.apng"));
    QVERIFY(!apng.isEmpty());
    auto budget = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(
        256 * 1024 * 1024, 256 * 1024 * 1024);
    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.bytesLoader = [apng](const kiriview::ThumbnailGenerationRequest&, QString*) {
        return kiriview::ImageSourceData(apng);
    };
    dependencies.workspaceBudget = budget;

    QImage retainedAlias;
    {
        kiriview::ThumbnailGenerationResult result
            = kiriview::generateThumbnail(generationRequest(), dependencies);
        QCOMPARE(result.status, kiriview::ThumbnailGenerationStatus::Ready);
        QVERIFY(!result.image.isNull());
        QCOMPARE(budget->reservedByteCount(), result.image.sizeInBytes());

        retainedAlias = result.image;
    }
    QCOMPARE(budget->reservedByteCount(), retainedAlias.sizeInBytes());
    retainedAlias = {};
    QCOMPARE(budget->reservedByteCount(), qsizetype(0));
}

void TestThumbnailGeneration::defaultCacheHitRequiresWorkspaceAndRetainsItThroughAliases()
{
    QTemporaryDir cacheDirectory;
    QVERIFY(cacheDirectory.isValid());
    const ScopedEnvironmentVariable cacheRoot(
        "XDG_CACHE_HOME", QFile::encodeName(cacheDirectory.path()));

    kiriview::ThumbnailGenerationRequest request = generationRequest();
    request.openedCollectionScope = kiriview::OpenedCollectionScopeLocation::fromUrls(
        QUrl::fromLocalFile(QStringLiteral("/books/book.cbz")),
        QUrl(QStringLiteral("zip:///books/book.cbz")),
        kiriview::OpenedCollectionScopeKind::ComicBookArchive);
    request.sourceUrl = QUrl(QStringLiteral("zip:///books/book.cbz/page.png"));
    request.cacheInstallEnabled = true;

    const kiriview::ThumbnailOriginalIdentity identity
        = kiriview::ThumbnailOriginalIdentity::fromNonFileUri(
            QStringLiteral("x-kiriview-test://cache/workspace"), 7, 48,
            QStringLiteral("image/png"));
    int bytesLoadCount = 0;
    auto budget = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(
        64 * 1024 * 1024, 64 * 1024 * 1024);
    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.workspaceBudget = budget;
    dependencies.bytesLoader
        = [&bytesLoadCount](const kiriview::ThumbnailGenerationRequest&, QString*) {
              ++bytesLoadCount;
              return kiriview::ImageSourceData(encodedPngData());
          };
    dependencies.openedCollectionOriginalIdentityLoader
        = [identity](const kiriview::ThumbnailGenerationRequest&, QString*) {
              return std::optional<kiriview::ThumbnailOriginalIdentity>(identity);
          };

    {
        const kiriview::ThumbnailGenerationResult installed
            = kiriview::generateThumbnail(request, dependencies);
        QCOMPARE(installed.status, Status::Ready);
        QVERIFY(!installed.installedCachePath.isEmpty());
        QCOMPARE(bytesLoadCount, 1);
    }
    QCOMPARE(budget->reservedByteCount(), qsizetype(0));

    QImage retainedAlias;
    {
        kiriview::ThumbnailGenerationResult cached
            = kiriview::generateThumbnail(request, dependencies);
        QCOMPARE(cached.status, Status::Ready);
        QCOMPARE(bytesLoadCount, 1);
        QCOMPARE(budget->reservedByteCount(), cached.image.sizeInBytes());
        retainedAlias = cached.image;
    }
    QCOMPARE(budget->reservedByteCount(), retainedAlias.sizeInBytes());
    retainedAlias = {};
    QCOMPARE(budget->reservedByteCount(), qsizetype(0));

    auto insufficientBudget = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(1, 1);
    dependencies.workspaceBudget = insufficientBudget;
    const kiriview::ThumbnailGenerationResult rejected
        = kiriview::generateThumbnail(request, dependencies);
    QCOMPARE(rejected.status, Status::ResourceLimitExceeded);
    QCOMPARE(bytesLoadCount, 1);
    QCOMPARE(insufficientBudget->reservedByteCount(), qsizetype(0));
}

void TestThumbnailGeneration::outdatedCacheEntryIsRegenerated()
{
    QTemporaryDir cacheDirectory;
    QVERIFY(cacheDirectory.isValid());
    const ScopedEnvironmentVariable cacheRoot(
        "XDG_CACHE_HOME", QFile::encodeName(cacheDirectory.path()));

    kiriview::ThumbnailGenerationRequest request = generationRequest();
    request.openedCollectionScope = kiriview::OpenedCollectionScopeLocation::fromUrls(
        QUrl::fromLocalFile(QStringLiteral("/books/book.cbz")),
        QUrl(QStringLiteral("zip:///books/book.cbz")),
        kiriview::OpenedCollectionScopeKind::ComicBookArchive);
    request.sourceUrl = QUrl(QStringLiteral("zip:///books/book.cbz/page.png"));
    request.cacheInstallEnabled = true;

    int modificationTime = 7;
    int bytesLoadCount = 0;
    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.bytesLoader
        = [&bytesLoadCount](const kiriview::ThumbnailGenerationRequest&, QString*) {
              ++bytesLoadCount;
              return kiriview::ImageSourceData(encodedPngData());
          };
    dependencies.openedCollectionOriginalIdentityLoader
        = [&modificationTime](const kiriview::ThumbnailGenerationRequest&, QString*) {
              return std::optional<kiriview::ThumbnailOriginalIdentity>(
                  kiriview::ThumbnailOriginalIdentity::fromNonFileUri(
                      QStringLiteral("x-kiriview-test://cache/outdated"), modificationTime, 48,
                      QStringLiteral("image/png")));
          };

    const kiriview::ThumbnailGenerationResult installed
        = kiriview::generateThumbnail(request, dependencies);
    QCOMPARE(installed.status, Status::Ready);
    QVERIFY(!installed.installedCachePath.isEmpty());
    QCOMPARE(bytesLoadCount, 1);

    modificationTime = 8;
    const kiriview::ThumbnailGenerationResult regenerated
        = kiriview::generateThumbnail(request, dependencies);
    QCOMPARE(regenerated.status, Status::Ready);
    QCOMPARE(regenerated.installedCachePath, installed.installedCachePath);
    QCOMPARE(bytesLoadCount, 2);

    modificationTime = 9;
    QObject owner;
    std::optional<kiriview::ThumbnailGenerationResult> delivered = std::nullopt;
    const kiriview::ThumbnailGenerationProvider provider
        = kiriview::defaultThumbnailGenerationProvider({}, dependencies);
    const kiriview::ImageIoJob job
        = provider(&owner, request, [&delivered](kiriview::ThumbnailGenerationResult result) {
              delivered = std::move(result);
          });
    QTRY_VERIFY(delivered.has_value());
    QCOMPARE(delivered->status, Status::Ready);
    QCOMPARE(delivered->installedCachePath, installed.installedCachePath);
    QCOMPARE(bytesLoadCount, 3);
}

void TestThumbnailGeneration::cacheInstallFailureRetainsUsableImageAndDiagnostic()
{
    auto budget = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(16, 16);
    ImageCleanupObservation observation { budget, new uchar[4] { 0, 255, 0, 255 } };
    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.workspaceBudget = budget;
    dependencies.bytesLoader = [](const kiriview::ThumbnailGenerationRequest&, QString*) {
        return kiriview::ImageSourceData(QByteArrayLiteral("synthetic"));
    };
    dependencies.imageDecoder = [budget, &observation](QByteArray, int) {
        kiriview::ImageDecodeWorkspaceLease lease
            = kiriview::ImageDecodeWorkspaceDetail::startLease(*budget);
        if (!kiriview::ImageDecodeWorkspaceDetail::tryReserve(lease, 4)) {
            return kiriview::ThumbnailGenerationImageDecodeResult {};
        }
        QImage image(observation.pixels, 1, 1, 4, QImage::Format_RGBA8888, observeImageCleanup,
            &observation);
        return kiriview::ThumbnailGenerationImageDecodeResult {
            { lease.retainOnly(4), {} },
            {},
            std::move(image),
        };
    };
    dependencies.cacheRepository.install
        = [](const kiriview::ThumbnailOriginalIdentity&, Bucket bucket, const QImage&) {
              return kiriview::ThumbnailGenerationCacheInstallResult {
                  false,
                  bucket,
                  {},
                  QStringLiteral("cache install failed"),
              };
          };
    kiriview::ThumbnailGenerationRequest request = generationRequest();
    request.cacheInstallEnabled = true;

    {
        const kiriview::ThumbnailGenerationResult result
            = kiriview::generateThumbnail(request, std::move(dependencies));
        QCOMPARE(result.status, Status::Ready);
        QVERIFY(!result.image.isNull());
        QCOMPARE(result.image.pixelColor(0, 0), QColor(Qt::green));
        QCOMPARE(result.requestedBucket, Bucket::Normal);
        QVERIFY(result.installedCachePath.isEmpty());
        QCOMPARE(result.errorString, QStringLiteral("cache install failed"));
        QCOMPARE(
            result.diagnosticKind, kiriview::ThumbnailGenerationDiagnosticKind::CacheInstallFailed);
        QVERIFY(!observation.cleanupCalled);
        QCOMPARE(budget->reservedByteCount(), result.image.sizeInBytes());
    }

    QVERIFY(observation.cleanupCalled);
    QVERIFY(observation.reservationHeldDuringCleanup);
    QCOMPARE(budget->reservedByteCount(), qsizetype(0));
}

void TestThumbnailGeneration::injectedDecoderReceivesLoadedBytesAndBucketEdge()
{
    const QByteArray bytes("synthetic bytes");
    QByteArray decodedBytes;
    int decodedMaximumLongEdge = 0;

    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.bytesLoader
        = [&bytes](const kiriview::ThumbnailGenerationRequest&, QString*) { return bytes; };
    dependencies.imageDecoder
        = [&decodedBytes, &decodedMaximumLongEdge](QByteArray data, int maximumLongEdge) {
              decodedBytes = std::move(data);
              decodedMaximumLongEdge = maximumLongEdge;
              QImage image(QSize(9, 7), QImage::Format_RGB32);
              image.fill(QColor(Qt::yellow));
              return kiriview::ThumbnailGenerationImageDecodeResult { {}, {}, std::move(image) };
          };

    const kiriview::ThumbnailGenerationResult result
        = kiriview::generateThumbnail(generationRequest(Bucket::Large), std::move(dependencies));

    QCOMPARE(decodedBytes, bytes);
    QCOMPARE(decodedMaximumLongEdge, 256);
    QCOMPARE(result.status, Status::Ready);
    QCOMPARE(result.requestedBucket, Bucket::Large);
    QCOMPARE(result.image.size(), QSize(9, 7));
    QCOMPARE(result.image.format(), QImage::Format_RGBA8888);
}

void TestThumbnailGeneration::injectedScalingPolicySuppliesDecoderEdge()
{
    const QByteArray bytes("synthetic bytes");
    Bucket policyBucket = Bucket::None;
    int decodedMaximumLongEdge = 0;

    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.bytesLoader
        = [&bytes](const kiriview::ThumbnailGenerationRequest&, QString*) { return bytes; };
    dependencies.maximumLongEdgeForBucket = [&policyBucket](Bucket bucket) {
        policyBucket = bucket;
        return 777;
    };
    dependencies.imageDecoder = [&decodedMaximumLongEdge](QByteArray, int maximumLongEdge) {
        decodedMaximumLongEdge = maximumLongEdge;
        QImage image(QSize(6, 5), QImage::Format_RGB32);
        image.fill(QColor(Qt::cyan));
        return kiriview::ThumbnailGenerationImageDecodeResult { {}, {}, std::move(image) };
    };

    const kiriview::ThumbnailGenerationResult result
        = kiriview::generateThumbnail(generationRequest(Bucket::XLarge), std::move(dependencies));

    QCOMPARE(policyBucket, Bucket::XLarge);
    QCOMPARE(decodedMaximumLongEdge, 777);
    QCOMPARE(result.status, Status::Ready);
    QCOMPARE(result.requestedBucket, Bucket::XLarge);
}

void TestThumbnailGeneration::openedCollectionIdentityFailureSkipsBytesLoader()
{
    kiriview::ThumbnailGenerationRequest request = generationRequest();
    request.openedCollectionScope = kiriview::OpenedCollectionScopeLocation::fromUrls(
        QUrl::fromLocalFile(QStringLiteral("/books/book.cbz")),
        QUrl(QStringLiteral("zip:///books/book.cbz")),
        kiriview::OpenedCollectionScopeKind::ComicBookArchive);
    request.sourceUrl = QUrl(QStringLiteral("zip:///books/book.cbz/page.png"));
    request.cacheInstallEnabled = true;

    kiriview::ThumbnailGenerationDependencies dependencies;
    int bytesLoadCount = 0;
    dependencies.bytesLoader
        = [&bytesLoadCount](const kiriview::ThumbnailGenerationRequest&, QString*) {
              ++bytesLoadCount;
              return encodedPngData();
          };
    dependencies.openedCollectionOriginalIdentityLoader
        = [](const kiriview::ThumbnailGenerationRequest&, QString* errorString) {
              if (errorString != nullptr) {
                  *errorString = QStringLiteral("synthetic identity failure");
              }
              return std::optional<kiriview::ThumbnailOriginalIdentity>();
          };

    const kiriview::ThumbnailGenerationResult result
        = kiriview::generateThumbnail(std::move(request), std::move(dependencies));

    QCOMPARE(bytesLoadCount, 0);
    QCOMPARE(result.status, Status::Failed);
    QCOMPARE(result.requestedBucket, Bucket::Normal);
    QCOMPARE(result.errorString, QStringLiteral("synthetic identity failure"));
}

void TestThumbnailGeneration::injectedCacheHitSkipsBytesLoader()
{
    kiriview::ThumbnailGenerationRequest request = generationRequest();
    request.openedCollectionScope = kiriview::OpenedCollectionScopeLocation::fromUrls(
        QUrl::fromLocalFile(QStringLiteral("/books/book.cbz")),
        QUrl(QStringLiteral("zip:///books/book.cbz")),
        kiriview::OpenedCollectionScopeKind::ComicBookArchive);
    request.sourceUrl = QUrl(QStringLiteral("zip:///books/book.cbz/page.png"));
    request.cacheInstallEnabled = true;

    QImage cachedImage(QSize(16, 12), QImage::Format_RGBA8888);
    cachedImage.fill(QColor(Qt::blue));

    kiriview::ThumbnailGenerationDependencies dependencies;
    int bytesLoadCount = 0;
    dependencies.bytesLoader
        = [&bytesLoadCount](const kiriview::ThumbnailGenerationRequest&, QString*) {
              ++bytesLoadCount;
              return encodedPngData();
          };
    dependencies.openedCollectionOriginalIdentityLoader
        = [](const kiriview::ThumbnailGenerationRequest&, QString*) {
              return std::optional<kiriview::ThumbnailOriginalIdentity>(
                  kiriview::ThumbnailOriginalIdentity::fromNonFileUri(
                      QStringLiteral("x-kiriview://thumbnail/test"), 0, 8, QString()));
          };
    dependencies.cacheRepository.lookup
        = [cachedImage](const kiriview::ThumbnailOriginalIdentity&, Bucket bucket) {
              return std::optional<kiriview::ThumbnailCacheLookupResult>(
                  kiriview::ThumbnailCacheLookupResult {
                      kiriview::ThumbnailCacheLookupStatus::Ready,
                      cachedImage,
                      bucket,
                      bucket,
                      QStringLiteral("/cache/hit.png"),
                      {},
                  });
          };

    const kiriview::ThumbnailGenerationResult result
        = kiriview::generateThumbnail(std::move(request), std::move(dependencies));

    QCOMPARE(bytesLoadCount, 0);
    QCOMPARE(result.status, Status::Ready);
    QCOMPARE(result.requestedBucket, Bucket::Normal);
    QCOMPARE(result.image.size(), cachedImage.size());
    QCOMPARE(result.installedCachePath, QStringLiteral("/cache/hit.png"));
}

void TestThumbnailGeneration::injectedCacheInstallPublishesInstalledPath()
{
    kiriview::ThumbnailGenerationRequest request = generationRequest(Bucket::Large);
    request.cacheInstallEnabled = true;

    kiriview::ThumbnailOriginalIdentity installedIdentity;
    QImage installedImage;

    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.bytesLoader
        = [](const kiriview::ThumbnailGenerationRequest&, QString*) { return encodedPngData(); };
    dependencies.cacheRepository.install
        = [&installedIdentity, &installedImage](const kiriview::ThumbnailOriginalIdentity& identity,
              Bucket bucket, const QImage& image) {
              installedIdentity = identity;
              installedImage = image.copy();
              return kiriview::ThumbnailGenerationCacheInstallResult {
                  true,
                  bucket,
                  QStringLiteral("/cache/generated.png"),
                  {},
              };
          };

    const kiriview::ThumbnailGenerationResult result
        = kiriview::generateThumbnail(std::move(request), std::move(dependencies));

    QCOMPARE(result.status, Status::Ready);
    QCOMPARE(result.requestedBucket, Bucket::Large);
    QCOMPARE(result.installedCachePath, QStringLiteral("/cache/generated.png"));
    QCOMPARE(installedIdentity.mode, kiriview::ThumbnailOriginalIdentityMode::LocalPath);
    QCOMPARE(installedIdentity.localPathBytes, QByteArrayLiteral("/missing/source.png"));
    QCOMPARE(installedImage.size(), QSize(4, 3));
    QCOMPARE(installedImage.format(), QImage::Format_RGBA8888);
}

void TestThumbnailGeneration::directVideoInvalidRequestPublishesFailureWithoutLoadingBytes()
{
    QObject owner;
    kiriview::ThumbnailGenerationRequest request = generationRequest(Bucket::Large);
    request.localPathBytes = QByteArrayLiteral("/media/clip.mp4");
    request.sourceUrl = {};
    request.sourceLabel = QStringLiteral("clip.mp4");
    request.sourceKind = kiriview::ThumbnailSourceKind::DirectVideo;
    request.cacheInstallEnabled = true;

    int bytesLoadCount = 0;
    int cacheInstallCount = 0;
    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.bytesLoader
        = [&bytesLoadCount](const kiriview::ThumbnailGenerationRequest&, QString*) {
              ++bytesLoadCount;
              return encodedPngData();
          };
    dependencies.cacheRepository.install
        = [&cacheInstallCount](const kiriview::ThumbnailOriginalIdentity&, Bucket, const QImage&) {
              ++cacheInstallCount;
              return kiriview::ThumbnailGenerationCacheInstallResult {};
          };

    kiriview::ThumbnailGenerationResult delivered;
    bool deliveredResult = false;
    kiriview::ThumbnailGenerationProvider provider
        = kiriview::defaultThumbnailGenerationProvider({}, std::move(dependencies));
    kiriview::ImageIoJob job = provider(&owner, std::move(request),
        [&delivered, &deliveredResult](kiriview::ThumbnailGenerationResult result) {
            delivered = std::move(result);
            deliveredResult = true;
        });

    QCOMPARE(bytesLoadCount, 0);
    QVERIFY(job.isActive());

    QTRY_VERIFY(deliveredResult);
    QVERIFY(!job.isActive());
    QCOMPARE(delivered.status, Status::VideoExtractionInvalidRequest);
    QCOMPARE(delivered.requestedBucket, Bucket::Large);
    QVERIFY(!delivered.errorString.isEmpty());
    QCOMPARE(cacheInstallCount, 0);
}

void TestThumbnailGeneration::directVideoFailurePreservesTypedCategory_data()
{
    QTest::addColumn<kiriview::VideoThumbnailExtractionFailureCause>("extractionCause");
    QTest::addColumn<Status>("expectedStatus");

    QTest::newRow("invalid-request")
        << kiriview::VideoThumbnailExtractionFailureCause::InvalidRequest
        << Status::VideoExtractionInvalidRequest;
    QTest::newRow("source-unavailable")
        << kiriview::VideoThumbnailExtractionFailureCause::SourceUnavailable
        << Status::VideoSourceUnavailable;
    QTest::newRow("unsupported-media")
        << kiriview::VideoThumbnailExtractionFailureCause::UnsupportedMedia
        << Status::VideoUnsupportedMedia;
    QTest::newRow("backend-failure")
        << kiriview::VideoThumbnailExtractionFailureCause::BackendFailure
        << Status::VideoBackendFailure;
    QTest::newRow("timed-out") << kiriview::VideoThumbnailExtractionFailureCause::TimedOut
                               << Status::VideoExtractionTimedOut;
    QTest::newRow("no-representative-image")
        << kiriview::VideoThumbnailExtractionFailureCause::NoRepresentativeImage
        << Status::VideoNoRepresentativeImage;
    QTest::newRow("resource-limit") << kiriview::VideoThumbnailExtractionFailureCause::ResourceLimit
                                    << Status::ResourceLimitExceeded;
}

void TestThumbnailGeneration::directVideoFailurePreservesTypedCategory()
{
    QFETCH(kiriview::VideoThumbnailExtractionFailureCause, extractionCause);
    QFETCH(Status, expectedStatus);

    QObject owner;
    kiriview::ThumbnailGenerationRequest request = generationRequest(Bucket::Large);
    request.localPathBytes = QByteArrayLiteral("/media/clip.mp4");
    request.sourceUrl = QUrl(QStringLiteral("https://example.invalid/media/clip.mp4"));
    request.sourceLabel = QStringLiteral("clip.mp4");
    request.sourceKind = kiriview::ThumbnailSourceKind::DirectVideo;
    request.cacheInstallEnabled = true;

    constexpr int requestedMaximumLongEdge = 913;
    constexpr qsizetype requiredWorkspaceByteCount
        = kiriview::VideoThumbnailExtractionLimits::maximumWorkingBytes;
    auto workspaceBudget = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(
        requiredWorkspaceByteCount, requiredWorkspaceByteCount);
    int bytesLoadCount = 0;
    int cacheInstallCount = 0;
    std::optional<kiriview::VideoThumbnailExtractionRequest> deliveredExtractionRequest
        = std::nullopt;
    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.workspaceBudget = workspaceBudget;
    dependencies.maximumLongEdgeForBucket = [](Bucket) { return requestedMaximumLongEdge; };
    dependencies.bytesLoader
        = [&bytesLoadCount](const kiriview::ThumbnailGenerationRequest&, QString*) {
              ++bytesLoadCount;
              return encodedPngData();
          };
    dependencies.cacheRepository.install
        = [&cacheInstallCount](const kiriview::ThumbnailOriginalIdentity&, Bucket, const QImage&) {
              ++cacheInstallCount;
              return kiriview::ThumbnailGenerationCacheInstallResult {};
          };
    dependencies.videoExtractionProvider
        = [&deliveredExtractionRequest, extractionCause](QObject* receiver,
              kiriview::VideoThumbnailExtractionRequest extractionRequest,
              kiriview::VideoThumbnailExtractionCallback callback) {
              deliveredExtractionRequest = std::move(extractionRequest);
              auto* token = new QObject(receiver);
              kiriview::ImageIoJob job(token, [](QObject* object) { object->deleteLater(); });
              const kiriview::ImageIoJobCompletion completion = job.completion();
              const bool queued = QMetaObject::invokeMethod(
                  token,
                  [completion, callback = std::move(callback), extractionCause]() mutable {
                      kiriview::VideoThumbnailExtractionResult result;
                      result.failure = kiriview::VideoThumbnailExtractionFailure {
                          extractionCause,
                          QStringLiteral("provider diagnostic unrelated to the typed cause"),
                      };
                      completion.claimAndDelete([&callback, result = std::move(result)]() mutable {
                          callback(std::move(result));
                      });
                  },
                  Qt::QueuedConnection);
              Q_ASSERT(queued);
              return job;
          };

    kiriview::ThumbnailGenerationResult delivered;
    bool deliveredResult = false;
    int retirementCount = 0;
    qsizetype reservedByteCountAtRetirement = -1;
    kiriview::ThumbnailGenerationProvider provider
        = kiriview::defaultThumbnailGenerationProvider({}, std::move(dependencies));
    kiriview::ImageIoJob job = provider(&owner, request,
        [&delivered, &deliveredResult](kiriview::ThumbnailGenerationResult result) {
            delivered = std::move(result);
            deliveredResult = true;
        });
    job.setRetirementCallback([&]() {
        ++retirementCount;
        reservedByteCountAtRetirement = workspaceBudget->reservedByteCount();
    });

    QVERIFY(job.isActive());
    QVERIFY(!deliveredExtractionRequest.has_value());
    QTRY_VERIFY(deliveredExtractionRequest.has_value());
    QCOMPARE(deliveredExtractionRequest->sourceUrl, request.sourceUrl);
    QCOMPARE(deliveredExtractionRequest->maximumLongEdge, requestedMaximumLongEdge);
    QCOMPARE(bytesLoadCount, 0);

    QTRY_VERIFY(deliveredResult);
    QVERIFY(!job.isActive());
    QCOMPARE(delivered.status, expectedStatus);
    QCOMPARE(delivered.requestedBucket, Bucket::Large);
    QVERIFY(!delivered.errorString.isEmpty());
    QCOMPARE(cacheInstallCount, 0);
    QTRY_COMPARE(retirementCount, 1);
    QCOMPARE(reservedByteCountAtRetirement, qsizetype(0));
    QCOMPARE(workspaceBudget->reservedByteCount(), qsizetype(0));
}

void TestThumbnailGeneration::directVideoFailureRetainsWorkspaceUntilProviderRetires()
{
    QObject owner;
    kiriview::ThumbnailGenerationRequest request = generationRequest(Bucket::Normal);
    request.localPathBytes = QByteArrayLiteral("/media/clip.mp4");
    request.sourceUrl = QUrl::fromLocalFile(QStringLiteral("/media/clip.mp4"));
    request.sourceKind = kiriview::ThumbnailSourceKind::DirectVideo;

    constexpr qsizetype requiredWorkspaceByteCount
        = kiriview::VideoThumbnailExtractionLimits::maximumWorkingBytes;
    auto workspaceBudget = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(
        requiredWorkspaceByteCount, requiredWorkspaceByteCount);
    kiriview::ImageIoJobCompletion providerCompletion;
    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.workspaceBudget = workspaceBudget;
    dependencies.videoExtractionProvider
        = [&providerCompletion](QObject* receiver, kiriview::VideoThumbnailExtractionRequest,
              kiriview::VideoThumbnailExtractionCallback callback) {
              auto* token = new QObject(receiver);
              kiriview::ImageIoJob job(
                  token, [](QObject* object) { object->deleteLater(); },
                  kiriview::ImageIoJobCancellationRetirement::Explicit);
              providerCompletion = job.completion();
              const kiriview::ImageIoJobCompletion delivery = providerCompletion;
              const bool queued = QMetaObject::invokeMethod(
                  token,
                  [delivery, callback = std::move(callback)]() mutable {
                      kiriview::VideoThumbnailExtractionResult result;
                      result.failure = kiriview::VideoThumbnailExtractionFailure {
                          kiriview::VideoThumbnailExtractionFailureCause::BackendFailure,
                          QStringLiteral("provider failure"),
                      };
                      delivery.claimAndDelete([&callback, result = std::move(result)]() mutable {
                          callback(std::move(result));
                      });
                  },
                  Qt::QueuedConnection);
              Q_ASSERT(queued);
              return job;
          };

    bool delivered = false;
    qsizetype reservedByteCountAtDelivery = -1;
    int retirementCount = 0;
    qsizetype reservedByteCountAtRetirement = -1;
    kiriview::ThumbnailGenerationProvider provider
        = kiriview::defaultThumbnailGenerationProvider({}, std::move(dependencies));
    kiriview::ImageIoJob job
        = provider(&owner, std::move(request), [&](kiriview::ThumbnailGenerationResult result) {
              QCOMPARE(result.status, Status::VideoBackendFailure);
              reservedByteCountAtDelivery = workspaceBudget->reservedByteCount();
              delivered = true;
          });
    job.setRetirementCallback([&]() {
        ++retirementCount;
        reservedByteCountAtRetirement = workspaceBudget->reservedByteCount();
    });

    QTRY_VERIFY(delivered);
    QCOMPARE(reservedByteCountAtDelivery, requiredWorkspaceByteCount);
    QCOMPARE(workspaceBudget->reservedByteCount(), requiredWorkspaceByteCount);
    QCOMPARE(retirementCount, 0);

    providerCompletion.retire();

    QCOMPARE(retirementCount, 1);
    QCOMPARE(reservedByteCountAtRetirement, qsizetype(0));
    QCOMPARE(workspaceBudget->reservedByteCount(), qsizetype(0));
    providerCompletion.retire();
    QCOMPARE(retirementCount, 1);
}

void TestThumbnailGeneration::directVideoReadyWaitsForProviderRetirementBeforePostprocess()
{
    QObject owner;
    kiriview::ThumbnailGenerationRequest request = generationRequest(Bucket::Normal);
    request.localPathBytes = QByteArrayLiteral("/media/clip.mp4");
    request.sourceUrl = QUrl::fromLocalFile(QStringLiteral("/media/clip.mp4"));
    request.sourceKind = kiriview::ThumbnailSourceKind::DirectVideo;

    constexpr qsizetype requiredWorkspaceByteCount
        = kiriview::VideoThumbnailExtractionLimits::maximumWorkingBytes;
    auto workspaceBudget = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(
        requiredWorkspaceByteCount, requiredWorkspaceByteCount);
    kiriview::ImageIoJobCompletion providerCompletion;
    kiriview::VideoThumbnailExtractionCallback providerCallback;
    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.workspaceBudget = workspaceBudget;
    dependencies.videoExtractionProvider
        = [&providerCompletion, &providerCallback](QObject* receiver,
              kiriview::VideoThumbnailExtractionRequest,
              kiriview::VideoThumbnailExtractionCallback callback) {
              auto* token = new QObject(receiver);
              kiriview::ImageIoJob job(
                  token, [](QObject* object) { object->deleteLater(); },
                  kiriview::ImageIoJobCancellationRetirement::Explicit);
              providerCompletion = job.completion();
              providerCallback = std::move(callback);
              return job;
          };

    int workerSubmissionCount = 0;
    kiriview::ImageWorkerScheduler workerScheduler(
        [&workerSubmissionCount](QObject*, kiriview::ImageWorkerOperation operation,
            kiriview::ImageWorkerCompletion completion) {
            ++workerSubmissionCount;
            operation();
            completion();
            return kiriview::ImageWorkerTask {};
        });
    bool delivered = false;
    kiriview::ThumbnailGenerationResult deliveredResult;
    kiriview::ThumbnailGenerationProvider provider
        = kiriview::defaultThumbnailGenerationProvider(workerScheduler, std::move(dependencies));
    kiriview::ImageIoJob job
        = provider(&owner, std::move(request), [&](kiriview::ThumbnailGenerationResult result) {
              deliveredResult = std::move(result);
              delivered = true;
          });

    QTRY_VERIFY(providerCallback);
    QCOMPARE(workspaceBudget->reservedByteCount(), requiredWorkspaceByteCount);

    kiriview::VideoThumbnailExtractionResult extractionResult;
    extractionResult.status = kiriview::VideoThumbnailExtractionStatus::Ready;
    extractionResult.image = QImage(QSize(8, 6), QImage::Format_RGBA8888);
    extractionResult.image.fill(Qt::green);
    const kiriview::ImageIoJobCompletion delivery = providerCompletion;
    QVERIFY(delivery.claimAndDelete(
        [&providerCallback, extractionResult = std::move(extractionResult)]() mutable {
            providerCallback(std::move(extractionResult));
        }));

    QCOMPARE(workerSubmissionCount, 0);
    QVERIFY(!delivered);
    QCOMPARE(workspaceBudget->reservedByteCount(), requiredWorkspaceByteCount);

    providerCompletion.retire();

    QCOMPARE(workerSubmissionCount, 1);
    QVERIFY(delivered);
    QCOMPARE(deliveredResult.status, Status::Ready);
    QVERIFY(!deliveredResult.image.isNull());
    QVERIFY(!job.isActive());
}

void TestThumbnailGeneration::directVideoRequiresWorkspaceAdmissionBeforeProviderStart()
{
    QObject owner;
    kiriview::ThumbnailGenerationRequest request = generationRequest(Bucket::Normal);
    request.localPathBytes = QByteArrayLiteral("/media/clip.mp4");
    request.sourceUrl = QUrl::fromLocalFile(QStringLiteral("/media/clip.mp4"));
    request.sourceKind = kiriview::ThumbnailSourceKind::DirectVideo;

    const qsizetype required = kiriview::VideoThumbnailExtractionLimits::maximumWorkingBytes;
    auto budget
        = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(required - 1, required - 1);
    int providerStartCount = 0;
    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.workspaceBudget = budget;
    dependencies.videoExtractionProvider
        = [&providerStartCount](QObject*, kiriview::VideoThumbnailExtractionRequest,
              kiriview::VideoThumbnailExtractionCallback) {
              ++providerStartCount;
              return kiriview::ImageIoJob {};
          };

    kiriview::ThumbnailGenerationResult delivered;
    bool deliveredResult = false;
    kiriview::ThumbnailGenerationProvider provider
        = kiriview::defaultThumbnailGenerationProvider({}, std::move(dependencies));
    const kiriview::ImageIoJob job = provider(&owner, std::move(request),
        [&delivered, &deliveredResult](kiriview::ThumbnailGenerationResult result) {
            delivered = std::move(result);
            deliveredResult = true;
        });

    QVERIFY(deliveredResult);
    QVERIFY(!job.isActive());
    QCOMPARE(providerStartCount, 0);
    QCOMPARE(delivered.status, Status::ResourceLimitExceeded);
    QCOMPARE(budget->reservedByteCount(), qsizetype(0));
}

void TestThumbnailGeneration::directVideoRetainsOutputWorkspaceUntilLastAliasRetires()
{
    QObject owner;
    kiriview::ThumbnailGenerationRequest request = generationRequest(Bucket::Normal);
    request.localPathBytes = QByteArrayLiteral("/media/clip.mp4");
    request.sourceUrl = QUrl::fromLocalFile(QStringLiteral("/media/clip.mp4"));
    request.sourceKind = kiriview::ThumbnailSourceKind::DirectVideo;

    const qsizetype required = kiriview::VideoThumbnailExtractionLimits::maximumWorkingBytes;
    auto budget = std::make_shared<kiriview::ImageDecodeWorkspaceBudget>(required, required);
    int providerStartCount = 0;
    kiriview::ThumbnailGenerationDependencies dependencies;
    dependencies.workspaceBudget = budget;
    dependencies.videoExtractionProvider
        = [&providerStartCount](QObject* receiver, kiriview::VideoThumbnailExtractionRequest,
              kiriview::VideoThumbnailExtractionCallback callback) {
              ++providerStartCount;
              auto* token = new QObject(receiver);
              kiriview::ImageIoJob job(token, [](QObject* object) { object->deleteLater(); });
              const kiriview::ImageIoJobCompletion completion = job.completion();
              const bool queued = QMetaObject::invokeMethod(
                  token,
                  [completion, callback = std::move(callback)]() mutable {
                      QImage image(QSize(2, 1), QImage::Format_RGB32);
                      image.fill(Qt::green);
                      completion.claimAndDelete([&callback, image = std::move(image)]() mutable {
                          callback({ kiriview::VideoThumbnailExtractionStatus::Ready,
                              std::move(image), std::nullopt });
                      });
                  },
                  Qt::QueuedConnection);
              Q_ASSERT(queued);
              return job;
          };

    kiriview::ThumbnailGenerationResult delivered;
    bool deliveredResult = false;
    kiriview::ThumbnailGenerationProvider provider
        = kiriview::defaultThumbnailGenerationProvider({}, std::move(dependencies));
    kiriview::ImageIoJob job = provider(&owner, std::move(request),
        [&delivered, &deliveredResult](kiriview::ThumbnailGenerationResult result) {
            delivered = std::move(result);
            deliveredResult = true;
        });

    QCOMPARE(providerStartCount, 0);
    QTRY_COMPARE(providerStartCount, 1);
    QTRY_VERIFY(deliveredResult);
    QVERIFY(!job.isActive());
    QCOMPARE(delivered.status, Status::Ready);
    QCOMPARE(budget->reservedByteCount(), delivered.image.sizeInBytes());
    QImage retainedAlias = delivered.image;
    delivered = {};
    QCOMPARE(budget->reservedByteCount(), retainedAlias.sizeInBytes());
    retainedAlias = {};
    QCOMPARE(budget->reservedByteCount(), qsizetype(0));
}

QTEST_GUILESS_MAIN(TestThumbnailGeneration)

#include "tst_thumbnailgeneration.moc"
