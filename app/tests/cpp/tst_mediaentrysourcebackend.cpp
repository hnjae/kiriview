// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "archive/mediaentrysourcebackend.h"

#include "archive/mediaentrysourcebackend_p.h"
#include "archive/mediaentrysourcerunner.h"
#include "archive/openedcollectionthumbnailpolicy.h"
#include "decoding/imagesourcedata.h"
#include "image_test_support.h"
#include "location/imagedocumentlocation.h"

#include <K7Zip>
#include <KTar>
#include <KZip>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QObject>
#include <QScopeGuard>
#include <QSet>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <algorithm>
#include <memory>
#include <optional>
#include <variant>
#include <vector>

namespace {
namespace Backend = kiriview::MediaEntrySourceBackendDetail;
using kiriview::TestSupport::archivePageUrl;
using kiriview::TestSupport::localUrl;

struct ArchiveEntryData
{
    QString path;
    QByteArray data;
};

void writeZipArchive(const QString& path, const std::vector<ArchiveEntryData>& entries)
{
    KZip archive(path);
    QVERIFY(archive.open(QIODevice::WriteOnly));
    for (const ArchiveEntryData& entry : entries) {
        QVERIFY(archive.writeFile(entry.path, entry.data));
    }
    QVERIFY(archive.close());
}

void writeZipArchiveWithCompression(const QString& path,
    const std::vector<ArchiveEntryData>& entries, KZip::Compression compression)
{
    KZip archive(path);
    QVERIFY(archive.open(QIODevice::WriteOnly));
    archive.setCompression(compression);
    for (const ArchiveEntryData& entry : entries) {
        QVERIFY(archive.writeFile(entry.path, entry.data));
    }
    QVERIFY(archive.close());
}

// KZip writes only UTF-8 names, so other bytes are patched into the finished archive.
void replaceArchiveBytes(const QString& path, const QByteArray& before, const QByteArray& after)
{
    QCOMPARE(before.size(), after.size());
    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadWrite));
    QByteArray bytes = file.readAll();
    QVERIFY(bytes.contains(before));
    bytes.replace(before, after);
    QVERIFY(file.seek(0));
    QCOMPARE(file.write(bytes), static_cast<qint64>(bytes.size()));
}

void writeTarArchive(const QString& path, const std::vector<ArchiveEntryData>& entries)
{
    KTar archive(path);
    QVERIFY(archive.open(QIODevice::WriteOnly));
    for (const ArchiveEntryData& entry : entries) {
        QVERIFY(archive.writeFile(entry.path, entry.data));
    }
    QVERIFY(archive.close());
}

void write7zArchive(const QString& path, const std::vector<ArchiveEntryData>& entries)
{
    K7Zip archive(path);
    QVERIFY(archive.open(QIODevice::WriteOnly));
    for (const ArchiveEntryData& entry : entries) {
        QVERIFY(archive.writeFile(entry.path, entry.data));
    }
    QVERIFY(archive.close());
}

// Written by 7-Zip, because K7Zip writes a malformed header for a non-ASCII name. Holds
// 한글/01.png, 한글/03.png, and 한글/ followed by 150 "n" characters and .png.
QByteArray sevenZipArchiveWithNonAsciiNamesData()
{
    return QByteArray::fromBase64(QByteArrayLiteral(
        "N3q8ryccAATX/kFCbAAAAAAAAAAhAAAAAAAAACGOQK4BAAtvbmV0aHJlZWxvbmcAAACBMweuD87y"
        "sgwHyEN/QbH6/duItu96PvA8k83va+7mTvG87bw0ZT8waBP51Xk50QrQ5fEkCHdzCZXQlQ0aso/3"
        "HrJDsBGcupAwqMDjbdPUt4wI6b9NEQ+QAAAXBhABCVwABwsBAAEjAwEBBV0AEAAADIGsCgF8GBtr"
        "AAA="));
}

QByteArray rarArchiveData()
{
    return QByteArray::fromBase64(QByteArrayLiteral(
        "UmFyIRoHAQAzkrXlCgEFBgAFAQGAgAATXcDkLAIDC4MABIMApIMCZorKEYAAAQ5jaGFwdGVyLzAy"
        "LmpwZwoDE+AS92n+PI8KdHdvA6j5MycCAwuEAASEAKSDAn1VdviAAAEJbm90ZXMudHh0CgMT4BL3"
        "aUJ/ngpza2lw69IrPiwCAwuDAASDAKSDAvGGbHqAAAEOY2hhcHRlci8wMS5wbmcKAxPgEvdp/jyP"
        "Cm9uZR13VlEDBQQA"));
}

// RAR 4 archive: an entry whose Unicode name libarchive cannot convert, then 01.png.
QByteArray rarArchiveDataWithUndecodableName()
{
    return QByteArray::fromBase64(QByteArrayLiteral(
        "UmFyIRoHAM+QcwAADQAAAAAAAABdRXQAgiYAAwAAAAMAAAADZorKEaFcoVwUMAYApIEAAP8yLmpw"
        "Z3R3bxicdACAJgADAAAAAwAAAAPxhmx6oVyhXBQwBgCkgQAAMDEucG5nb25lxD17AEAHAA=="));
}

void writeRarArchive(const QString& path, const QByteArray& data = rarArchiveData())
{
    QFile archive(path);
    QVERIFY(archive.open(QIODevice::WriteOnly));
    QCOMPARE(archive.write(data), static_cast<qint64>(data.size()));
    archive.close();
}

void writeFile(const QString& path, const QByteArray& data)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(data), static_cast<qint64>(data.size()));
    file.close();
}

std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollectionForPath(const QString& path)
{
    return kiriview::openedCollectionScopeLocationForLocalArchiveSource(
        kiriview::resolvedNavigationSource(localUrl(path), {}));
}

std::optional<kiriview::OpenedCollectionScopeLocation> directoryCollectionForPath(
    const QString& path)
{
    return kiriview::openedCollectionScopeLocationForResolvedExternalSource(
        kiriview::NavigationSourceResolver().resolveExternalSource(localUrl(path)));
}

const kiriview::MediaEntrySourceEntries* mediaEntrySourceEntries(
    const kiriview::MediaEntrySourceEntriesResult& result)
{
    return kiriview::mediaEntrySourceResultValue(result);
}

const kiriview::MediaEntrySourceEntry* entryNamed(
    const kiriview::MediaEntrySourceEntries& entries, const QString& name)
{
    const auto entry = std::ranges::find_if(entries.entries,
        [&name](const kiriview::MediaEntrySourceEntry& item) { return item.name == name; });
    return entry == entries.entries.cend() ? nullptr : &*entry;
}

const kiriview::MediaEntrySourceImageData* mediaEntrySourceImageData(
    const kiriview::MediaEntrySourceImageDataResult& result)
{
    return kiriview::mediaEntrySourceResultValue(result);
}

const kiriview::MediaEntrySourceThumbnailMetadata* mediaEntrySourceThumbnailMetadata(
    const kiriview::MediaEntrySourceThumbnailMetadataResult& result)
{
    return kiriview::mediaEntrySourceResultValue(result);
}

kiriview::MediaEntrySourceVideoPlaybackDevice* mediaEntrySourceVideoPlaybackDevice(
    kiriview::MediaEntrySourceVideoPlaybackDeviceResult& result)
{
    return kiriview::mediaEntrySourceResultValue(result);
}

const kiriview::MediaEntrySourceError* mediaEntrySourceError(
    const kiriview::MediaEntrySourceEntriesResult& result)
{
    return kiriview::mediaEntrySourceResultError(result);
}

const kiriview::MediaEntrySourceError* mediaEntrySourceDataError(
    const kiriview::MediaEntrySourceImageDataResult& result)
{
    return kiriview::mediaEntrySourceResultError(result);
}

class EntrySnapshotSource final : public Backend::MediaEntrySourceWithEntrySnapshot
{
public:
    EntrySnapshotSource(kiriview::OpenedCollectionScopeLocation openedCollectionScope,
        std::vector<kiriview::MediaEntrySourceEntry> entries)
        : Backend::MediaEntrySourceWithEntrySnapshot(std::move(openedCollectionScope),
              kiriview::MediaEntrySourceBackendKind::Unknown, std::move(entries))
    {
    }

    [[nodiscard]] int imageBackendCallCount() const { return m_imageBackendCallCount; }

    [[nodiscard]] int videoBackendCallCount() const { return m_videoBackendCallCount; }

    [[nodiscard]] int thumbnailMetadataBackendCallCount() const
    {
        return m_thumbnailMetadataBackendCallCount;
    }

protected:
    kiriview::MediaEntrySourceImageDataResult loadAuthorizedImageData(
        const kiriview::MediaEntrySourceEntry&, kiriview::ImageSourceDataLease) override
    {
        ++m_imageBackendCallCount;
        return kiriview::MediaEntrySourceImageData {};
    }

    kiriview::MediaEntrySourceVideoPlaybackDeviceResult loadAuthorizedVideoPlaybackDevice(
        const kiriview::MediaEntrySourceEntry&) override
    {
        ++m_videoBackendCallCount;
        return kiriview::MediaEntrySourceVideoPlaybackDevice {};
    }

    kiriview::MediaEntrySourceThumbnailMetadataResult loadAuthorizedThumbnailMetadata(
        const kiriview::MediaEntrySourceEntry&) override
    {
        ++m_thumbnailMetadataBackendCallCount;
        return kiriview::MediaEntrySourceThumbnailMetadata {};
    }

private:
    int m_imageBackendCallCount = 0;
    int m_videoBackendCallCount = 0;
    int m_thumbnailMetadataBackendCallCount = 0;
};
}

class TestMediaEntrySourceBackend : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void zipListingIncludesNestedSupportedMedia();
    void directoryListingIncludesNestedSupportedMedia();
    void directoryListingExcludesOutsideRootFileSymlinks();
    void directoryCollectionAllowsRelativeFileSymlinkWithinResolvedRoot();
    void directoryCollectionTraversesRelativeDirectorySymlinkWithinResolvedRoot();
    void directoryCollectionExcludesOutsideDirectorySymlinksAndCycles();
    void tarListingIncludesSupportedEntries();
    void rarListingUsesLibArchive();
    void enumerationEntryLimitRejectsWholeSnapshot_data();
    void enumerationEntryLimitRejectsWholeSnapshot();
    void directoryEnumerationStructuralLimitsRejectWholeSnapshot();
    void readingArchiveEntryReturnsOriginalBytes();
    void readingDirectoryEntryReturnsOriginalBytes();
    void readingRarEntryReturnsOriginalBytes();
    void rarWithUndecodableEntryNameOpensOtherEntries();
    void imageDataReadsEnforceSourceBudget();
    void standaloneHelpersMatchMediaEntrySourceResults();
    void entrySnapshotSourcesReturnEntryFactsAndOwnDefensiveListing();
    void entrySnapshotRejectsUnauthorizedOrWrongKindSelectors_data();
    void entrySnapshotRejectsUnauthorizedOrWrongKindSelectors();
    void archiveMediaEntrySourceListsAndReadsEntries_data();
    void archiveMediaEntrySourceListsAndReadsEntries();
    void libArchiveFormatsReadNonAsciiNamesInAnyOrder_data();
    void libArchiveFormatsReadNonAsciiNamesInAnyOrder();
    void zipRejectsImageReadForVideoCandidate();
    void zipLegacyEntryNameFollowsLocaleAndKeepsBytes();
    void zipEntryWithWrongChecksumStillReturnsBytes();
    void truncatedZipEntryReportsReadFailure();
    void zipVideoDeviceSeeksAndOutlivesItsSource();
    void directoryCollectionMediaEntrySourceListsAndReadsEntries();
    void directoryCollectionRequiresSnapshotAuthorizedMembership_data();
    void directoryCollectionRequiresSnapshotAuthorizedMembership();
    void directoryCollectionRejectsPostSnapshotRegularFileReplacement_data();
    void directoryCollectionRejectsPostSnapshotRegularFileReplacement();
    void directoryCollectionRejectsPostSnapshotOutsideSymlinkReplacement_data();
    void directoryCollectionRejectsPostSnapshotOutsideSymlinkReplacement();
    void libArchiveMediaEntrySourceScansOnceAndServesRandomReads();
    void libArchiveMediaEntrySourceReadsFromHeldFileDescriptorAfterPathRemoval();
    void openedCollectionThumbnailPolicyAllowsZipBackedImagesOnly();
    void cbzImageEntryReturnsThumbnailMetadata();
    void genericZipImageEntryReturnsThumbnailMetadata();
    void cb7ImageEntryDoesNotReturnThumbnailMetadata();
    void unsupportedCollectionEntriesDoNotReturnThumbnailMetadata();
    void storedZipVideoEntryReturnsPlaybackDevice();
    void deflatedZipVideoEntryDoesNotReturnPlaybackDevice();
    void directoryCollectionVideoEntryReturnsPlaybackDevice();
    void unsupportedArchiveVideosDoNotReturnPlaybackDevices_data();
    void unsupportedArchiveVideosDoNotReturnPlaybackDevices();
    void readingUrlOutsideArchiveReturnsNotFound();
    void sourceErrorsPreserveBackendOperationAndIdentity();
    void missingEmptyAndInvalidArchivesReportExpectedResults();
};

void TestMediaEntrySourceBackend::zipListingIncludesNestedSupportedMedia()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.cbz"));
    writeZipArchive(archivePath,
        {
            { QStringLiteral("chapter/02.jpg"), QByteArrayLiteral("two") },
            { QStringLiteral("notes.txt"), QByteArrayLiteral("skip") },
            { QStringLiteral("chapter/03.mp4"), QByteArrayLiteral("video") },
            { QStringLiteral("chapter/01.png"), QByteArrayLiteral("one") },
        });

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    const kiriview::MediaEntrySourceEntriesResult result
        = kiriview::loadMediaEntrySourceEntries(*archiveCollection);
    const kiriview::MediaEntrySourceEntries* success = mediaEntrySourceEntries(result);

    QVERIFY(success != nullptr);
    QCOMPARE(success->entries.size(), std::size_t(3));
    const kiriview::MediaEntrySourceEntry* first
        = entryNamed(*success, QStringLiteral("chapter/01.png"));
    const kiriview::MediaEntrySourceEntry* second
        = entryNamed(*success, QStringLiteral("chapter/02.jpg"));
    const kiriview::MediaEntrySourceEntry* video
        = entryNamed(*success, QStringLiteral("chapter/03.mp4"));
    QVERIFY(first != nullptr);
    QVERIFY(second != nullptr);
    QVERIFY(video != nullptr);
    QCOMPARE(
        first->url, archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("chapter/01.png")));
    QCOMPARE(first->kind, kiriview::MediaEntrySourceEntryKind::Image);
    QCOMPARE(second->kind, kiriview::MediaEntrySourceEntryKind::Image);
    QCOMPARE(video->kind, kiriview::MediaEntrySourceEntryKind::Video);
}

void TestMediaEntrySourceBackend::directoryListingIncludesNestedSupportedMedia()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QDir root(dir.path());
    QVERIFY(root.mkpath(QStringLiteral("chapter")));
    writeFile(dir.filePath(QStringLiteral("chapter/02.jpg")), QByteArrayLiteral("two"));
    writeFile(dir.filePath(QStringLiteral("notes.txt")), QByteArrayLiteral("skip"));
    writeFile(dir.filePath(QStringLiteral("chapter/03.m4v")), QByteArrayLiteral("video"));
    writeFile(dir.filePath(QStringLiteral("chapter/01.png")), QByteArrayLiteral("one"));

    const std::optional<kiriview::OpenedCollectionScopeLocation> directoryCollection
        = kiriview::openedCollectionScopeLocationForResolvedExternalSource(
            kiriview::NavigationSourceResolver().resolveExternalSource(localUrl(dir.path())));
    QVERIFY(directoryCollection.has_value());
    QCOMPARE(directoryCollection->kind(), kiriview::OpenedCollectionScopeKind::Directory);
    const kiriview::MediaEntrySourceEntriesResult result
        = kiriview::loadMediaEntrySourceEntries(*directoryCollection);
    const kiriview::MediaEntrySourceEntries* success = mediaEntrySourceEntries(result);

    QVERIFY(success != nullptr);
    QCOMPARE(success->entries.size(), std::size_t(3));
    const kiriview::MediaEntrySourceEntry* first
        = entryNamed(*success, QStringLiteral("chapter/01.png"));
    const kiriview::MediaEntrySourceEntry* second
        = entryNamed(*success, QStringLiteral("chapter/02.jpg"));
    const kiriview::MediaEntrySourceEntry* video
        = entryNamed(*success, QStringLiteral("chapter/03.m4v"));
    QVERIFY(first != nullptr);
    QVERIFY(second != nullptr);
    QVERIFY(video != nullptr);
    QCOMPARE(first->url,
        archivePageUrl(directoryCollection->rootUrl(), QStringLiteral("chapter/01.png")));
    QCOMPARE(first->kind, kiriview::MediaEntrySourceEntryKind::Image);
    QCOMPARE(second->kind, kiriview::MediaEntrySourceEntryKind::Image);
    QCOMPARE(video->kind, kiriview::MediaEntrySourceEntryKind::Video);
}

void TestMediaEntrySourceBackend::directoryListingExcludesOutsideRootFileSymlinks()
{
    QTemporaryDir directory;
    QTemporaryDir outside;
    QVERIFY(directory.isValid());
    QVERIFY(outside.isValid());
    QDir root(directory.path());
    QVERIFY(root.mkpath(QStringLiteral("pages")));
    writeFile(directory.filePath(QStringLiteral("pages/inside.png")), QByteArrayLiteral("inside"));
    writeFile(outside.filePath(QStringLiteral("outside.jpg")), QByteArrayLiteral("outside-image"));
    writeFile(outside.filePath(QStringLiteral("outside.mp4")), QByteArrayLiteral("outside-video"));
    const QString imageLink = directory.filePath(QStringLiteral("pages/escaped.jpg"));
    const QString videoLink = directory.filePath(QStringLiteral("pages/escaped.mp4"));
    QVERIFY(QFile::link(outside.filePath(QStringLiteral("outside.jpg")), imageLink));
    QVERIFY(QFile::link(outside.filePath(QStringLiteral("outside.mp4")), videoLink));
    QVERIFY(QFileInfo(imageLink).isSymLink());
    QVERIFY(QFileInfo(videoLink).isSymLink());

    const std::optional<kiriview::OpenedCollectionScopeLocation> directoryCollection
        = directoryCollectionForPath(directory.path());
    QVERIFY(directoryCollection.has_value());
    kiriview::MediaEntrySourceOpenResult opened
        = kiriview::openMediaEntrySource(*directoryCollection);
    auto* source = kiriview::mediaEntrySourceResultValue(opened);
    QVERIFY(source != nullptr);
    QVERIFY(*source != nullptr);
    const kiriview::MediaEntrySourceEntriesResult result = (*source)->loadEntries();
    const kiriview::MediaEntrySourceEntries* success = mediaEntrySourceEntries(result);

    QVERIFY(success != nullptr);
    QCOMPARE(success->entries.size(), std::size_t(1));
    QCOMPARE(success->entries.front().name, QStringLiteral("pages/inside.png"));
}

void TestMediaEntrySourceBackend::directoryCollectionAllowsRelativeFileSymlinkWithinResolvedRoot()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QDir root(directory.path());
    QVERIFY(root.mkpath(QStringLiteral("assets")));
    QVERIFY(root.mkpath(QStringLiteral("pages")));
    const QByteArray expected = QByteArrayLiteral("linked-image");
    writeFile(directory.filePath(QStringLiteral("assets/source.jpg")), expected);
    const QString linkPath = directory.filePath(QStringLiteral("pages/linked.jpg"));
    QVERIFY(QFile::link(QStringLiteral("../assets/source.jpg"), linkPath));
    QVERIFY(QFileInfo(linkPath).isSymLink());

    const std::optional<kiriview::OpenedCollectionScopeLocation> directoryCollection
        = directoryCollectionForPath(directory.path());
    QVERIFY(directoryCollection.has_value());
    kiriview::MediaEntrySourceOpenResult opened
        = kiriview::openMediaEntrySource(*directoryCollection);
    auto* source = kiriview::mediaEntrySourceResultValue(opened);
    QVERIFY(source != nullptr);
    QVERIFY(*source != nullptr);

    const kiriview::MediaEntrySourceEntriesResult candidatesResult = (*source)->loadEntries();
    const kiriview::MediaEntrySourceEntries* entries = mediaEntrySourceEntries(candidatesResult);
    QVERIFY(entries != nullptr);
    QSet<QString> candidateNames;
    for (const kiriview::MediaEntrySourceEntry& entry : entries->entries) {
        candidateNames.insert(entry.name);
    }
    QVERIFY(candidateNames.contains(QStringLiteral("pages/linked.jpg")));

    const kiriview::MediaEntrySourceImageDataResult dataResult = (*source)->loadImageData(
        archivePageUrl(directoryCollection->rootUrl(), QStringLiteral("pages/linked.jpg")));
    const kiriview::MediaEntrySourceImageData* data = mediaEntrySourceImageData(dataResult);
    QVERIFY(data != nullptr);
    QCOMPARE(data->data, expected);
}

void TestMediaEntrySourceBackend::
    directoryCollectionTraversesRelativeDirectorySymlinkWithinResolvedRoot()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QDir root(directory.path());
    QVERIFY(root.mkpath(QStringLiteral("assets")));
    const QByteArray expected = QByteArrayLiteral("directory-linked-image");
    writeFile(directory.filePath(QStringLiteral("assets/source.jpg")), expected);
    const QString linkPath = directory.filePath(QStringLiteral("linked-assets"));
    QVERIFY(QFile::link(QStringLiteral("assets"), linkPath));
    const QFileInfo linkInfo(linkPath);
    QVERIFY(linkInfo.isSymLink());
    QVERIFY(linkInfo.isDir());

    const std::optional<kiriview::OpenedCollectionScopeLocation> directoryCollection
        = directoryCollectionForPath(directory.path());
    QVERIFY(directoryCollection.has_value());
    kiriview::MediaEntrySourceOpenResult opened
        = kiriview::openMediaEntrySource(*directoryCollection);
    auto* source = kiriview::mediaEntrySourceResultValue(opened);
    QVERIFY(source != nullptr);
    QVERIFY(*source != nullptr);

    const kiriview::MediaEntrySourceEntriesResult candidatesResult = (*source)->loadEntries();
    const kiriview::MediaEntrySourceEntries* entries = mediaEntrySourceEntries(candidatesResult);
    QVERIFY(entries != nullptr);
    QSet<QString> candidateNames;
    for (const kiriview::MediaEntrySourceEntry& entry : entries->entries) {
        candidateNames.insert(entry.name);
    }
    QVERIFY(candidateNames.contains(QStringLiteral("linked-assets/source.jpg")));

    const kiriview::MediaEntrySourceImageDataResult dataResult = (*source)->loadImageData(
        archivePageUrl(directoryCollection->rootUrl(), QStringLiteral("linked-assets/source.jpg")));
    const kiriview::MediaEntrySourceImageData* data = mediaEntrySourceImageData(dataResult);
    QVERIFY(data != nullptr);
    QCOMPARE(data->data, expected);
}

void TestMediaEntrySourceBackend::directoryCollectionExcludesOutsideDirectorySymlinksAndCycles()
{
    QTemporaryDir directory;
    QTemporaryDir outside;
    QVERIFY(directory.isValid());
    QVERIFY(outside.isValid());
    QDir root(directory.path());
    QVERIFY(root.mkpath(QStringLiteral("loop")));
    QVERIFY(root.mkpath(QStringLiteral("pages")));
    writeFile(directory.filePath(QStringLiteral("loop/inside-loop.png")),
        QByteArrayLiteral("inside-loop"));
    writeFile(
        directory.filePath(QStringLiteral("pages/inside.png")), QByteArrayLiteral("inside-page"));
    writeFile(outside.filePath(QStringLiteral("outside.jpg")), QByteArrayLiteral("outside-image"));

    const QString outsideLink = directory.filePath(QStringLiteral("escaped"));
    QVERIFY(QFile::link(outside.path(), outsideLink));
    const QFileInfo outsideLinkInfo(outsideLink);
    QVERIFY(outsideLinkInfo.isSymLink());
    QVERIFY(outsideLinkInfo.isDir());

    const QString cycleLink = directory.filePath(QStringLiteral("loop/back"));
    QVERIFY(QFile::link(QStringLiteral(".."), cycleLink));
    const QFileInfo cycleLinkInfo(cycleLink);
    QVERIFY(cycleLinkInfo.isSymLink());
    QVERIFY(cycleLinkInfo.isDir());

    const std::optional<kiriview::OpenedCollectionScopeLocation> directoryCollection
        = directoryCollectionForPath(directory.path());
    QVERIFY(directoryCollection.has_value());
    kiriview::MediaEntrySourceOpenResult opened
        = kiriview::openMediaEntrySource(*directoryCollection);
    auto* source = kiriview::mediaEntrySourceResultValue(opened);
    QVERIFY(source != nullptr);
    QVERIFY(*source != nullptr);

    const kiriview::MediaEntrySourceEntriesResult candidatesResult = (*source)->loadEntries();
    const kiriview::MediaEntrySourceEntries* entries = mediaEntrySourceEntries(candidatesResult);
    QVERIFY(entries != nullptr);
    QSet<QString> candidateNames;
    for (const kiriview::MediaEntrySourceEntry& entry : entries->entries) {
        candidateNames.insert(entry.name);
    }
    const QSet<QString> expectedCandidateNames {
        QStringLiteral("loop/inside-loop.png"),
        QStringLiteral("pages/inside.png"),
    };
    QCOMPARE(candidateNames, expectedCandidateNames);
}

void TestMediaEntrySourceBackend::tarListingIncludesSupportedEntries()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.cbt"));
    writeTarArchive(archivePath,
        {
            { QStringLiteral("pages/02.webp"), QByteArrayLiteral("two") },
            { QStringLiteral("pages/01.png"), QByteArrayLiteral("one") },
            { QStringLiteral("pages/readme.md"), QByteArrayLiteral("skip") },
        });

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    const kiriview::MediaEntrySourceEntriesResult result
        = kiriview::loadMediaEntrySourceEntries(*archiveCollection);
    const kiriview::MediaEntrySourceEntries* success = mediaEntrySourceEntries(result);

    QVERIFY(success != nullptr);
    QCOMPARE(success->entries.size(), std::size_t(2));
    QVERIFY(entryNamed(*success, QStringLiteral("pages/01.png")) != nullptr);
    QVERIFY(entryNamed(*success, QStringLiteral("pages/02.webp")) != nullptr);
}

void TestMediaEntrySourceBackend::rarListingUsesLibArchive()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.cbr"));
    writeRarArchive(archivePath);

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    QCOMPARE(archiveCollection->rootUrl().scheme(), QStringLiteral("rar"));
    const kiriview::MediaEntrySourceEntriesResult result
        = kiriview::loadMediaEntrySourceEntries(*archiveCollection);
    const kiriview::MediaEntrySourceEntries* success = mediaEntrySourceEntries(result);

    QVERIFY(success != nullptr);
    QCOMPARE(success->entries.size(), std::size_t(2));
    const kiriview::MediaEntrySourceEntry* first
        = entryNamed(*success, QStringLiteral("chapter/01.png"));
    const kiriview::MediaEntrySourceEntry* second
        = entryNamed(*success, QStringLiteral("chapter/02.jpg"));
    QVERIFY(first != nullptr);
    QVERIFY(second != nullptr);
    QCOMPARE(
        first->url, archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("chapter/01.png")));
}

void TestMediaEntrySourceBackend::enumerationEntryLimitRejectsWholeSnapshot_data()
{
    QTest::addColumn<QString>("backend");

    QTest::newRow("directory") << QStringLiteral("directory");
    QTest::newRow("zip") << QStringLiteral("zip");
    QTest::newRow("rar") << QStringLiteral("rar");
    QTest::newRow("tar") << QStringLiteral("tar");
}

void TestMediaEntrySourceBackend::enumerationEntryLimitRejectsWholeSnapshot()
{
    QFETCH(QString, backend);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    std::optional<kiriview::OpenedCollectionScopeLocation> collection = std::nullopt;
    if (backend == QStringLiteral("directory")) {
        writeFile(dir.filePath(QStringLiteral("01.png")), QByteArrayLiteral("one"));
        writeFile(dir.filePath(QStringLiteral("02.jpg")), QByteArrayLiteral("two"));
        collection = directoryCollectionForPath(dir.path());
    } else if (backend == QStringLiteral("tar")) {
        const QString archivePath = dir.filePath(QStringLiteral("book.cbt"));
        writeTarArchive(archivePath,
            {
                { QStringLiteral("01.png"), QByteArrayLiteral("one") },
                { QStringLiteral("02.jpg"), QByteArrayLiteral("two") },
            });
        collection = archiveCollectionForPath(archivePath);
    } else if (backend == QStringLiteral("zip")) {
        const QString archivePath = dir.filePath(QStringLiteral("book.cbz"));
        writeZipArchive(archivePath,
            {
                { QStringLiteral("01.png"), QByteArrayLiteral("one") },
                { QStringLiteral("02.jpg"), QByteArrayLiteral("two") },
            });
        collection = archiveCollectionForPath(archivePath);
    } else {
        const QString archivePath = dir.filePath(QStringLiteral("book.cbr"));
        writeRarArchive(archivePath);
        collection = archiveCollectionForPath(archivePath);
    }
    QVERIFY(collection.has_value());

    kiriview::MediaEntrySourceOpenContext context;
    context.enumerationLimits.maximumEntryCount = 1;
    const kiriview::MediaEntrySourceOpenResult opened
        = kiriview::openMediaEntrySource(*collection, context);
    const kiriview::MediaEntrySourceError* error = kiriview::mediaEntrySourceResultError(opened);

    QVERIFY(error != nullptr);
    QCOMPARE(error->cause, kiriview::MediaEntrySourceErrorCause::ResourceLimitExceeded);
    QCOMPARE(error->operation, kiriview::MediaEntrySourceOperation::ListEntries);
}

void TestMediaEntrySourceBackend::directoryEnumerationStructuralLimitsRejectWholeSnapshot()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QDir root(dir.path());
    QVERIFY(root.mkpath(QStringLiteral("chapter/nested")));
    writeFile(dir.filePath(QStringLiteral("chapter/nested/page.png")), QByteArrayLiteral("image"));

    const std::optional<kiriview::OpenedCollectionScopeLocation> collection
        = directoryCollectionForPath(dir.path());
    QVERIFY(collection.has_value());

    kiriview::MediaEntrySourceOpenContext pathContext;
    pathContext.enumerationLimits.maximumPathCodeUnitCount = 4;
    const kiriview::MediaEntrySourceOpenResult pathLimited
        = kiriview::openMediaEntrySource(*collection, pathContext);
    const kiriview::MediaEntrySourceError* pathError
        = kiriview::mediaEntrySourceResultError(pathLimited);
    QVERIFY(pathError != nullptr);
    QCOMPARE(pathError->cause, kiriview::MediaEntrySourceErrorCause::ResourceLimitExceeded);

    kiriview::MediaEntrySourceOpenContext depthContext;
    depthContext.enumerationLimits.maximumNestingDepth = 1;
    const kiriview::MediaEntrySourceOpenResult depthLimited
        = kiriview::openMediaEntrySource(*collection, depthContext);
    const kiriview::MediaEntrySourceError* depthError
        = kiriview::mediaEntrySourceResultError(depthLimited);
    QVERIFY(depthError != nullptr);
    QCOMPARE(depthError->cause, kiriview::MediaEntrySourceErrorCause::ResourceLimitExceeded);
}

void TestMediaEntrySourceBackend::readingArchiveEntryReturnsOriginalBytes()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.zip"));
    const QByteArray expected = QByteArrayLiteral("image-bytes");
    writeZipArchive(archivePath,
        {
            { QStringLiteral("page.png"), expected },
        });

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    const kiriview::MediaEntrySourceImageDataResult result
        = kiriview::loadMediaEntrySourceImageData(*archiveCollection,
            archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("page.png")));
    const kiriview::MediaEntrySourceImageData* success = mediaEntrySourceImageData(result);

    QVERIFY(success != nullptr);
    QCOMPARE(success->data, expected);
}

void TestMediaEntrySourceBackend::readingDirectoryEntryReturnsOriginalBytes()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QDir root(dir.path());
    QVERIFY(root.mkpath(QStringLiteral("pages")));
    const QByteArray expected = QByteArrayLiteral("image-bytes");
    writeFile(dir.filePath(QStringLiteral("pages/page.png")), expected);

    const std::optional<kiriview::OpenedCollectionScopeLocation> directoryCollection
        = kiriview::openedCollectionScopeLocationForResolvedExternalSource(
            kiriview::NavigationSourceResolver().resolveExternalSource(localUrl(dir.path())));
    QVERIFY(directoryCollection.has_value());
    const kiriview::MediaEntrySourceImageDataResult result
        = kiriview::loadMediaEntrySourceImageData(*directoryCollection,
            archivePageUrl(directoryCollection->rootUrl(), QStringLiteral("pages/page.png")));
    const kiriview::MediaEntrySourceImageData* success = mediaEntrySourceImageData(result);

    QVERIFY(success != nullptr);
    QCOMPARE(success->data, expected);
}

void TestMediaEntrySourceBackend::rarWithUndecodableEntryNameOpensOtherEntries()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.cbr"));
    writeRarArchive(archivePath, rarArchiveDataWithUndecodableName());

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    const kiriview::MediaEntrySourceEntriesResult entriesResult
        = kiriview::loadMediaEntrySourceEntries(*archiveCollection);
    const kiriview::MediaEntrySourceEntries* entries = mediaEntrySourceEntries(entriesResult);
    QVERIFY(entries != nullptr);
    QVERIFY(entryNamed(*entries, QStringLiteral("01.png")) != nullptr);

    const kiriview::MediaEntrySourceImageDataResult dataResult
        = kiriview::loadMediaEntrySourceImageData(*archiveCollection,
            archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("01.png")));
    const kiriview::MediaEntrySourceImageData* data = mediaEntrySourceImageData(dataResult);
    QVERIFY(data != nullptr);
    QCOMPARE(data->data, QByteArrayLiteral("one"));
}

void TestMediaEntrySourceBackend::readingRarEntryReturnsOriginalBytes()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.rar"));
    writeRarArchive(archivePath);

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    QCOMPARE(archiveCollection->kind(), kiriview::OpenedCollectionScopeKind::GeneralArchive);
    const kiriview::MediaEntrySourceImageDataResult result
        = kiriview::loadMediaEntrySourceImageData(*archiveCollection,
            archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("chapter/02.jpg")));
    const kiriview::MediaEntrySourceImageData* success = mediaEntrySourceImageData(result);

    QVERIFY(success != nullptr);
    QCOMPARE(success->data, QByteArrayLiteral("two"));
}

void TestMediaEntrySourceBackend::imageDataReadsEnforceSourceBudget()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QByteArray oversizedData(32, 'x');

    const QString zipPath = dir.filePath(QStringLiteral("book.zip"));
    writeZipArchiveWithCompression(zipPath,
        {
            { QStringLiteral("page.png"), oversizedData },
        },
        KZip::DeflateCompression);
    const auto zipCollection = archiveCollectionForPath(zipPath);
    QVERIFY(zipCollection.has_value());

    kiriview::ImageSourceDataBudget zipBudget(16, 16);
    const kiriview::MediaEntrySourceImageDataResult zipResult
        = kiriview::loadMediaEntrySourceImageData(*zipCollection,
            archivePageUrl(zipCollection->rootUrl(), QStringLiteral("page.png")),
            zipBudget.startLease());
    const auto* zipError = mediaEntrySourceDataError(zipResult);
    QVERIFY(zipError != nullptr);
    QCOMPARE(zipError->cause, kiriview::MediaEntrySourceErrorCause::ResourceLimitExceeded);
    QCOMPARE(zipBudget.reservedByteCount(), qsizetype(0));

    QDir root(dir.path());
    QVERIFY(root.mkpath(QStringLiteral("pages")));
    writeFile(dir.filePath(QStringLiteral("pages/page.png")), oversizedData);
    const auto directoryCollection = directoryCollectionForPath(dir.path());
    QVERIFY(directoryCollection.has_value());

    kiriview::ImageSourceDataBudget directoryBudget(16, 16);
    const kiriview::MediaEntrySourceImageDataResult directoryResult
        = kiriview::loadMediaEntrySourceImageData(*directoryCollection,
            archivePageUrl(directoryCollection->rootUrl(), QStringLiteral("pages/page.png")),
            directoryBudget.startLease());
    const auto* directoryError = mediaEntrySourceDataError(directoryResult);
    QVERIFY(directoryError != nullptr);
    QCOMPARE(directoryError->cause, kiriview::MediaEntrySourceErrorCause::ResourceLimitExceeded);
    QCOMPARE(directoryBudget.reservedByteCount(), qsizetype(0));

    const QString rarPath = dir.filePath(QStringLiteral("book.rar"));
    writeRarArchive(rarPath);
    const auto rarCollection = archiveCollectionForPath(rarPath);
    QVERIFY(rarCollection.has_value());

    kiriview::ImageSourceDataBudget rarBudget(2, 2);
    const kiriview::MediaEntrySourceImageDataResult rarResult
        = kiriview::loadMediaEntrySourceImageData(*rarCollection,
            archivePageUrl(rarCollection->rootUrl(), QStringLiteral("chapter/02.jpg")),
            rarBudget.startLease());
    const auto* rarError = mediaEntrySourceDataError(rarResult);
    QVERIFY(rarError != nullptr);
    QCOMPARE(rarError->cause, kiriview::MediaEntrySourceErrorCause::ResourceLimitExceeded);
    QCOMPARE(rarBudget.reservedByteCount(), qsizetype(0));
}

void TestMediaEntrySourceBackend::standaloneHelpersMatchMediaEntrySourceResults()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.zip"));
    writeZipArchive(archivePath,
        {
            { QStringLiteral("pages/02.jpg"), QByteArrayLiteral("two") },
            { QStringLiteral("pages/01.png"), QByteArrayLiteral("one") },
        });

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    kiriview::MediaEntrySourceOpenResult opened
        = kiriview::openMediaEntrySource(*archiveCollection);
    auto* source = kiriview::mediaEntrySourceResultValue(opened);
    QVERIFY(source != nullptr);
    QVERIFY(*source != nullptr);

    const kiriview::MediaEntrySourceEntriesResult standaloneCandidatesResult
        = kiriview::loadMediaEntrySourceEntries(*archiveCollection);
    const kiriview::MediaEntrySourceEntriesResult sourceCandidatesResult = (*source)->loadEntries();
    const kiriview::MediaEntrySourceEntries* standaloneCandidates
        = mediaEntrySourceEntries(standaloneCandidatesResult);
    const kiriview::MediaEntrySourceEntries* sourceCandidates
        = mediaEntrySourceEntries(sourceCandidatesResult);
    QVERIFY(standaloneCandidates != nullptr);
    QVERIFY(sourceCandidates != nullptr);
    QCOMPARE(standaloneCandidates->entries.size(), sourceCandidates->entries.size());
    for (const kiriview::MediaEntrySourceEntry& standaloneEntry : standaloneCandidates->entries) {
        const kiriview::MediaEntrySourceEntry* sourceEntry
            = entryNamed(*sourceCandidates, standaloneEntry.name);
        QVERIFY(sourceEntry != nullptr);
        QCOMPARE(sourceEntry->url, standaloneEntry.url);
        QCOMPARE(sourceEntry->kind, standaloneEntry.kind);
    }

    const QUrl imageUrl
        = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("pages/01.png"));
    const kiriview::MediaEntrySourceImageDataResult standaloneDataResult
        = kiriview::loadMediaEntrySourceImageData(*archiveCollection, imageUrl);
    const kiriview::MediaEntrySourceImageDataResult sourceDataResult
        = (*source)->loadImageData(imageUrl);
    const kiriview::MediaEntrySourceImageData* standaloneData
        = mediaEntrySourceImageData(standaloneDataResult);
    const kiriview::MediaEntrySourceImageData* sourceData
        = mediaEntrySourceImageData(sourceDataResult);
    QVERIFY(standaloneData != nullptr);
    QVERIFY(sourceData != nullptr);
    QCOMPARE(standaloneData->data, sourceData->data);
}

void TestMediaEntrySourceBackend::entrySnapshotSourcesReturnEntryFactsAndOwnDefensiveListing()
{
    const QUrl archiveRootUrl(QStringLiteral("zip:///books/book.cbz/"));
    EntrySnapshotSource source(kiriview::OpenedCollectionScopeLocation::fromUrls(
                                   localUrl(QStringLiteral("/books/book.cbz")), archiveRootUrl,
                                   kiriview::OpenedCollectionScopeKind::GeneralArchive),
        {
            kiriview::MediaEntrySourceEntry {
                archivePageUrl(archiveRootUrl, QStringLiteral("pages/02.mp4")),
                QStringLiteral("pages/02.mp4"),
                kiriview::MediaEntrySourceEntryKind::Video,
            },
            kiriview::MediaEntrySourceEntry {
                archivePageUrl(archiveRootUrl, QStringLiteral("pages/01.png")),
                QStringLiteral("pages/01.png"),
            },
        });

    kiriview::MediaEntrySourceEntriesResult firstResult = source.loadEntries();
    auto* first = kiriview::mediaEntrySourceResultValue(firstResult);
    QVERIFY(first != nullptr);
    QCOMPARE(first->entries.size(), std::size_t(2));
    const kiriview::MediaEntrySourceEntry* firstVideo
        = entryNamed(*first, QStringLiteral("pages/02.mp4"));
    const kiriview::MediaEntrySourceEntry* firstImage
        = entryNamed(*first, QStringLiteral("pages/01.png"));
    QVERIFY(firstVideo != nullptr);
    QVERIFY(firstImage != nullptr);
    QCOMPARE(firstVideo->kind, kiriview::MediaEntrySourceEntryKind::Video);
    QCOMPARE(firstImage->kind, kiriview::MediaEntrySourceEntryKind::Image);

    first->entries.clear();

    const kiriview::MediaEntrySourceEntriesResult secondResult = source.loadEntries();
    const kiriview::MediaEntrySourceEntries* second = mediaEntrySourceEntries(secondResult);
    QVERIFY(second != nullptr);
    QCOMPARE(second->entries.size(), std::size_t(2));
    QVERIFY(entryNamed(*second, QStringLiteral("pages/02.mp4")) != nullptr);
    QVERIFY(entryNamed(*second, QStringLiteral("pages/01.png")) != nullptr);
}

void TestMediaEntrySourceBackend::entrySnapshotRejectsUnauthorizedOrWrongKindSelectors_data()
{
    using Operation = kiriview::MediaEntrySourceOperation;

    QTest::addColumn<int>("operation");
    QTest::addColumn<QString>("requestedEntry");

    QTest::newRow("image-not-in-snapshot")
        << static_cast<int>(Operation::ReadImageData) << QStringLiteral("pages/missing.jpg");
    QTest::newRow("image-selector-has-video-kind")
        << static_cast<int>(Operation::ReadImageData) << QStringLiteral("pages/clip.mp4");
    QTest::newRow("video-not-in-snapshot") << static_cast<int>(Operation::OpenVideoPlaybackDevice)
                                           << QStringLiteral("pages/missing.mp4");
    QTest::newRow("video-selector-has-image-kind")
        << static_cast<int>(Operation::OpenVideoPlaybackDevice) << QStringLiteral("pages/page.jpg");
    QTest::newRow("metadata-not-in-snapshot") << static_cast<int>(Operation::LoadThumbnailMetadata)
                                              << QStringLiteral("pages/missing.jpg");
    QTest::newRow("metadata-selector-has-video-kind")
        << static_cast<int>(Operation::LoadThumbnailMetadata) << QStringLiteral("pages/clip.mp4");
}

void TestMediaEntrySourceBackend::entrySnapshotRejectsUnauthorizedOrWrongKindSelectors()
{
    QFETCH(int, operation);
    QFETCH(QString, requestedEntry);

    using Operation = kiriview::MediaEntrySourceOperation;
    const QUrl archiveRootUrl(QStringLiteral("zip:///books/book.cbz/"));
    EntrySnapshotSource source(kiriview::OpenedCollectionScopeLocation::fromUrls(
                                   localUrl(QStringLiteral("/books/book.cbz")), archiveRootUrl,
                                   kiriview::OpenedCollectionScopeKind::GeneralArchive),
        {
            kiriview::MediaEntrySourceEntry {
                archivePageUrl(archiveRootUrl, QStringLiteral("pages/page.jpg")),
                QStringLiteral("pages/page.jpg"),
                kiriview::MediaEntrySourceEntryKind::Image,
            },
            kiriview::MediaEntrySourceEntry {
                archivePageUrl(archiveRootUrl, QStringLiteral("pages/clip.mp4")),
                QStringLiteral("pages/clip.mp4"),
                kiriview::MediaEntrySourceEntryKind::Video,
            },
        });
    const QUrl requestedUrl = archivePageUrl(archiveRootUrl, requestedEntry);
    const Operation requestedOperation = static_cast<Operation>(operation);

    if (requestedOperation == Operation::ReadImageData) {
        const kiriview::MediaEntrySourceImageDataResult result = source.loadImageData(requestedUrl);
        const kiriview::MediaEntrySourceError* error
            = kiriview::mediaEntrySourceResultError(result);
        QVERIFY(error != nullptr);
        QCOMPARE(error->cause, kiriview::MediaEntrySourceErrorCause::EntryNotFound);
        QCOMPARE(error->operation, requestedOperation);
        QCOMPARE(source.imageBackendCallCount(), 0);
        return;
    }

    if (requestedOperation == Operation::OpenVideoPlaybackDevice) {
        const kiriview::MediaEntrySourceVideoPlaybackDeviceResult result
            = source.loadVideoPlaybackDevice(requestedUrl);
        const kiriview::MediaEntrySourceError* error
            = kiriview::mediaEntrySourceResultError(result);
        QVERIFY(error != nullptr);
        QCOMPARE(error->cause, kiriview::MediaEntrySourceErrorCause::EntryNotFound);
        QCOMPARE(error->operation, requestedOperation);
        QCOMPARE(source.videoBackendCallCount(), 0);
        return;
    }

    if (requestedOperation == Operation::LoadThumbnailMetadata) {
        const kiriview::MediaEntrySourceThumbnailMetadataResult result
            = source.loadThumbnailMetadata(requestedUrl);
        const kiriview::MediaEntrySourceError* error
            = kiriview::mediaEntrySourceResultError(result);
        QVERIFY(error != nullptr);
        QCOMPARE(error->cause, kiriview::MediaEntrySourceErrorCause::EntryNotFound);
        QCOMPARE(error->operation, requestedOperation);
        QCOMPARE(source.thumbnailMetadataBackendCallCount(), 0);
        return;
    }

    QFAIL("unsupported entry snapshot operation");
}

void TestMediaEntrySourceBackend::archiveMediaEntrySourceListsAndReadsEntries_data()
{
    QTest::addColumn<QString>("fileName");

    QTest::newRow("zip") << QStringLiteral("book.zip");
    QTest::newRow("tar") << QStringLiteral("book.tar");
    QTest::newRow("7z") << QStringLiteral("book.7z");
}

void TestMediaEntrySourceBackend::archiveMediaEntrySourceListsAndReadsEntries()
{
    QFETCH(QString, fileName);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(fileName);
    const std::vector<ArchiveEntryData> archiveEntries {
        { QStringLiteral("pages/02.jpg"), QByteArrayLiteral("two") },
        { QStringLiteral("pages/01.png"), QByteArrayLiteral("one") },
    };
    if (fileName.endsWith(QStringLiteral(".zip"))) {
        writeZipArchive(archivePath, archiveEntries);
    } else if (fileName.endsWith(QStringLiteral(".tar"))) {
        writeTarArchive(archivePath, archiveEntries);
    } else {
        write7zArchive(archivePath, archiveEntries);
    }

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    kiriview::MediaEntrySourceOpenResult opened
        = kiriview::openMediaEntrySource(*archiveCollection);
    auto* source = kiriview::mediaEntrySourceResultValue(opened);
    QVERIFY(source != nullptr);
    QVERIFY(*source != nullptr);

    const kiriview::MediaEntrySourceEntriesResult candidatesResult = (*source)->loadEntries();
    const kiriview::MediaEntrySourceEntries* entries = mediaEntrySourceEntries(candidatesResult);
    QVERIFY(entries != nullptr);
    QCOMPARE(entries->entries.size(), std::size_t(2));
    QVERIFY(entryNamed(*entries, QStringLiteral("pages/01.png")) != nullptr);
    QVERIFY(entryNamed(*entries, QStringLiteral("pages/02.jpg")) != nullptr);

    const kiriview::MediaEntrySourceImageDataResult secondDataResult = (*source)->loadImageData(
        archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("pages/02.jpg")));
    const kiriview::MediaEntrySourceImageData* secondData
        = mediaEntrySourceImageData(secondDataResult);
    QVERIFY(secondData != nullptr);
    QCOMPARE(secondData->data, QByteArrayLiteral("two"));

    const kiriview::MediaEntrySourceImageDataResult firstDataResult = (*source)->loadImageData(
        archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("pages/01.png")));
    const kiriview::MediaEntrySourceImageData* firstData
        = mediaEntrySourceImageData(firstDataResult);
    QVERIFY(firstData != nullptr);
    QCOMPARE(firstData->data, QByteArrayLiteral("one"));
}

void TestMediaEntrySourceBackend::libArchiveFormatsReadNonAsciiNamesInAnyOrder_data()
{
    QTest::addColumn<QString>("fileName");

    QTest::newRow("tar") << QStringLiteral("book.cbt");
    QTest::newRow("7z") << QStringLiteral("book.cb7");
}

void TestMediaEntrySourceBackend::libArchiveFormatsReadNonAsciiNamesInAnyOrder()
{
    QFETCH(QString, fileName);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(fileName);
    // The long name needs a TAR extension record.
    const QString longName = QStringLiteral("한글/") + QString(150, u'n') + QStringLiteral(".png");
    const std::vector<ArchiveEntryData> archiveEntries {
        { QStringLiteral("한글/01.png"), QByteArrayLiteral("one") },
        { longName, QByteArrayLiteral("long") },
        { QStringLiteral("한글/03.png"), QByteArrayLiteral("three") },
    };
    if (fileName.endsWith(QStringLiteral(".cbt"))) {
        writeTarArchive(archivePath, archiveEntries);
    } else {
        writeFile(archivePath, sevenZipArchiveWithNonAsciiNamesData());
    }

    const std::optional<kiriview::OpenedCollectionScopeLocation> collection
        = archiveCollectionForPath(archivePath);
    QVERIFY(collection.has_value());
    kiriview::MediaEntrySourceOpenResult opened = kiriview::openMediaEntrySource(*collection);
    auto* source = kiriview::mediaEntrySourceResultValue(opened);
    QVERIFY(source != nullptr);
    for (const std::size_t index : { 2, 0, 1, 1, 0 }) {
        const ArchiveEntryData& entry = archiveEntries.at(index);
        const kiriview::MediaEntrySourceImageDataResult result
            = (*source)->loadImageData(archivePageUrl(collection->rootUrl(), entry.path));
        const kiriview::MediaEntrySourceImageData* data = mediaEntrySourceImageData(result);
        QVERIFY(data != nullptr);
        QCOMPARE(data->data, entry.data);
    }
}

void TestMediaEntrySourceBackend::zipRejectsImageReadForVideoCandidate()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.cbz"));
    writeZipArchive(archivePath,
        {
            { QStringLiteral("pages/clip.mp4"), QByteArrayLiteral("video-bytes") },
        });

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    kiriview::MediaEntrySourceOpenResult opened
        = kiriview::openMediaEntrySource(*archiveCollection);
    auto* source = kiriview::mediaEntrySourceResultValue(opened);
    QVERIFY(source != nullptr);
    QVERIFY(*source != nullptr);

    const kiriview::MediaEntrySourceEntriesResult candidatesResult = (*source)->loadEntries();
    const kiriview::MediaEntrySourceEntries* entries = mediaEntrySourceEntries(candidatesResult);
    QVERIFY(entries != nullptr);
    QCOMPARE(entries->entries.size(), std::size_t(1));
    QCOMPARE(entries->entries.front().kind, kiriview::MediaEntrySourceEntryKind::Video);

    const kiriview::MediaEntrySourceImageDataResult result = (*source)->loadImageData(
        archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("pages/clip.mp4")));
    const kiriview::MediaEntrySourceError* error = mediaEntrySourceDataError(result);
    QVERIFY(error != nullptr);
    QCOMPARE(error->cause, kiriview::MediaEntrySourceErrorCause::EntryNotFound);
    QCOMPARE(error->backend, kiriview::MediaEntrySourceBackendKind::Zip);
    QCOMPARE(error->operation, kiriview::MediaEntrySourceOperation::ReadImageData);
}

void TestMediaEntrySourceBackend::zipLegacyEntryNameFollowsLocaleAndKeepsBytes()
{
    const QLocale previousLocale;
    const auto restoreLocale
        = qScopeGuard([&previousLocale]() { QLocale::setDefault(previousLocale); });
    QLocale::setDefault(QLocale(QLocale::Korean, QLocale::SouthKorea));

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.cbz"));
    writeZipArchive(archivePath, { { QStringLiteral("QQQQ.png"), QByteArrayLiteral("one") } });
    // "한글" in code page 949.
    replaceArchiveBytes(archivePath, QByteArrayLiteral("QQQQ.png"),
        QByteArray::fromHex("c7d1b1db") + QByteArrayLiteral(".png"));

    const std::optional<kiriview::OpenedCollectionScopeLocation> collection
        = archiveCollectionForPath(archivePath);
    QVERIFY(collection.has_value());
    const kiriview::MediaEntrySourceImageDataResult result
        = kiriview::loadMediaEntrySourceImageData(
            *collection, archivePageUrl(collection->rootUrl(), QStringLiteral("한글.png")));
    const kiriview::MediaEntrySourceImageData* data = mediaEntrySourceImageData(result);
    QVERIFY(data != nullptr);
    QCOMPARE(data->data, QByteArrayLiteral("one"));
}

void TestMediaEntrySourceBackend::zipEntryWithWrongChecksumStillReturnsBytes()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.cbz"));
    writeZipArchiveWithCompression(archivePath,
        { { QStringLiteral("01.png"), QByteArrayLiteral("image-bytes") } }, KZip::NoCompression);
    replaceArchiveBytes(
        archivePath, QByteArrayLiteral("image-bytes"), QByteArrayLiteral("image-tests"));

    const std::optional<kiriview::OpenedCollectionScopeLocation> collection
        = archiveCollectionForPath(archivePath);
    QVERIFY(collection.has_value());
    const kiriview::MediaEntrySourceImageDataResult result
        = kiriview::loadMediaEntrySourceImageData(
            *collection, archivePageUrl(collection->rootUrl(), QStringLiteral("01.png")));
    const kiriview::MediaEntrySourceImageData* data = mediaEntrySourceImageData(result);
    QVERIFY(data != nullptr);
    QCOMPARE(data->data, QByteArrayLiteral("image-tests"));
}

void TestMediaEntrySourceBackend::truncatedZipEntryReportsReadFailure()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.cbz"));
    const QByteArray content(4096, 'a');
    writeZipArchiveWithCompression(
        archivePath, { { QStringLiteral("01.png"), content } }, KZip::DeflateCompression);
    const std::optional<kiriview::OpenedCollectionScopeLocation> collection
        = archiveCollectionForPath(archivePath);
    QVERIFY(collection.has_value());
    kiriview::MediaEntrySourceOpenResult opened = kiriview::openMediaEntrySource(*collection);
    auto* source = kiriview::mediaEntrySourceResultValue(opened);
    QVERIFY(source != nullptr);
    QVERIFY(QFile::resize(archivePath, 40));

    const kiriview::MediaEntrySourceImageDataResult result
        = (*source)->loadImageData(archivePageUrl(collection->rootUrl(), QStringLiteral("01.png")));
    const kiriview::MediaEntrySourceError* error = mediaEntrySourceDataError(result);
    QVERIFY(error != nullptr);
    QCOMPARE(error->cause, kiriview::MediaEntrySourceErrorCause::EntryReadFailed);
}

void TestMediaEntrySourceBackend::zipVideoDeviceSeeksAndOutlivesItsSource()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.cbz"));
    writeZipArchiveWithCompression(archivePath,
        {
            { QStringLiteral("01.mp4"), QByteArrayLiteral("0123456789") },
            { QStringLiteral("02.png"), QByteArrayLiteral("image") },
        },
        KZip::NoCompression);
    const std::optional<kiriview::OpenedCollectionScopeLocation> collection
        = archiveCollectionForPath(archivePath);
    QVERIFY(collection.has_value());

    std::unique_ptr<QIODevice> device;
    {
        kiriview::MediaEntrySourceOpenResult opened = kiriview::openMediaEntrySource(*collection);
        auto* source = kiriview::mediaEntrySourceResultValue(opened);
        QVERIFY(source != nullptr);
        kiriview::MediaEntrySourceVideoPlaybackDeviceResult result
            = (*source)->loadVideoPlaybackDevice(
                archivePageUrl(collection->rootUrl(), QStringLiteral("01.mp4")));
        QVERIFY(mediaEntrySourceVideoPlaybackDevice(result) != nullptr);
        device = std::move(mediaEntrySourceVideoPlaybackDevice(result)->device);

        QCOMPARE(device->read(3), QByteArrayLiteral("012"));
        const kiriview::MediaEntrySourceImageDataResult image = (*source)->loadImageData(
            archivePageUrl(collection->rootUrl(), QStringLiteral("02.png")));
        QVERIFY(mediaEntrySourceImageData(image) != nullptr);
        QCOMPARE(device->read(2), QByteArrayLiteral("34"));
    }

    QVERIFY(!device->isSequential());
    QCOMPARE(device->size(), qint64(10));
    QVERIFY(device->seek(8));
    QCOMPARE(device->readAll(), QByteArrayLiteral("89"));
    QVERIFY(device->atEnd());
    QVERIFY(device->seek(1));
    QCOMPARE(device->read(2), QByteArrayLiteral("12"));
    QVERIFY(!device->seek(11));
}

void TestMediaEntrySourceBackend::directoryCollectionMediaEntrySourceListsAndReadsEntries()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QDir root(dir.path());
    QVERIFY(root.mkpath(QStringLiteral("pages")));
    writeFile(dir.filePath(QStringLiteral("pages/02.jpg")), QByteArrayLiteral("two"));
    writeFile(dir.filePath(QStringLiteral("pages/01.png")), QByteArrayLiteral("one"));

    const std::optional<kiriview::OpenedCollectionScopeLocation> directoryCollection
        = kiriview::openedCollectionScopeLocationForResolvedExternalSource(
            kiriview::NavigationSourceResolver().resolveExternalSource(localUrl(dir.path())));
    QVERIFY(directoryCollection.has_value());
    kiriview::MediaEntrySourceOpenResult opened
        = kiriview::openMediaEntrySource(*directoryCollection);
    auto* source = kiriview::mediaEntrySourceResultValue(opened);
    QVERIFY(source != nullptr);
    QVERIFY(*source != nullptr);

    const kiriview::MediaEntrySourceEntriesResult candidatesResult = (*source)->loadEntries();
    const kiriview::MediaEntrySourceEntries* entries = mediaEntrySourceEntries(candidatesResult);
    QVERIFY(entries != nullptr);
    QCOMPARE(entries->entries.size(), std::size_t(2));
    QVERIFY(entryNamed(*entries, QStringLiteral("pages/01.png")) != nullptr);
    QVERIFY(entryNamed(*entries, QStringLiteral("pages/02.jpg")) != nullptr);

    const kiriview::MediaEntrySourceImageDataResult secondDataResult = (*source)->loadImageData(
        archivePageUrl(directoryCollection->rootUrl(), QStringLiteral("pages/02.jpg")));
    const kiriview::MediaEntrySourceImageData* secondData
        = mediaEntrySourceImageData(secondDataResult);
    QVERIFY(secondData != nullptr);
    QCOMPARE(secondData->data, QByteArrayLiteral("two"));
}

void TestMediaEntrySourceBackend::directoryCollectionRequiresSnapshotAuthorizedMembership_data()
{
    QTest::addColumn<bool>("video");

    QTest::newRow("image") << false;
    QTest::newRow("video") << true;
}

void TestMediaEntrySourceBackend::directoryCollectionRequiresSnapshotAuthorizedMembership()
{
    QFETCH(bool, video);

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QDir root(directory.path());
    QVERIFY(root.mkpath(QStringLiteral("pages")));
    writeFile(directory.filePath(QStringLiteral("pages/authorized.png")),
        QByteArrayLiteral("authorized"));

    const std::optional<kiriview::OpenedCollectionScopeLocation> directoryCollection
        = directoryCollectionForPath(directory.path());
    QVERIFY(directoryCollection.has_value());
    kiriview::MediaEntrySourceOpenResult opened
        = kiriview::openMediaEntrySource(*directoryCollection);
    auto* source = kiriview::mediaEntrySourceResultValue(opened);
    QVERIFY(source != nullptr);
    QVERIFY(*source != nullptr);
    const kiriview::MediaEntrySourceEntriesResult candidatesResult = (*source)->loadEntries();
    const kiriview::MediaEntrySourceEntries* entries = mediaEntrySourceEntries(candidatesResult);
    QVERIFY(entries != nullptr);
    QCOMPARE(entries->entries.size(), std::size_t(1));

    const QString lateEntry
        = video ? QStringLiteral("pages/late.mp4") : QStringLiteral("pages/late.jpg");
    writeFile(directory.filePath(lateEntry), QByteArrayLiteral("created-after-snapshot"));
    const QUrl lateUrl = archivePageUrl(directoryCollection->rootUrl(), lateEntry);

    if (video) {
        const kiriview::MediaEntrySourceVideoPlaybackDeviceResult result
            = (*source)->loadVideoPlaybackDevice(lateUrl);
        const kiriview::MediaEntrySourceError* error
            = kiriview::mediaEntrySourceResultError(result);
        QVERIFY2(error != nullptr,
            "a directory video created after the entry snapshot must not become authorized");
        QCOMPARE(error->cause, kiriview::MediaEntrySourceErrorCause::EntryNotFound);
        QCOMPARE(error->operation, kiriview::MediaEntrySourceOperation::OpenVideoPlaybackDevice);
        return;
    }

    const kiriview::MediaEntrySourceImageDataResult result = (*source)->loadImageData(lateUrl);
    const kiriview::MediaEntrySourceError* error = mediaEntrySourceDataError(result);
    QVERIFY2(error != nullptr,
        "a directory image created after the entry snapshot must not become authorized");
    QCOMPARE(error->cause, kiriview::MediaEntrySourceErrorCause::EntryNotFound);
    QCOMPARE(error->operation, kiriview::MediaEntrySourceOperation::ReadImageData);
}

void TestMediaEntrySourceBackend::
    directoryCollectionRejectsPostSnapshotRegularFileReplacement_data()
{
    QTest::addColumn<bool>("video");

    QTest::newRow("image") << false;
    QTest::newRow("video") << true;
}

void TestMediaEntrySourceBackend::directoryCollectionRejectsPostSnapshotRegularFileReplacement()
{
    QFETCH(bool, video);

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    QDir root(directory.path());
    QVERIFY(root.mkpath(QStringLiteral("pages")));
    const QString entry
        = video ? QStringLiteral("pages/clip.mp4") : QStringLiteral("pages/page.jpg");
    const QString entryPath = directory.filePath(entry);
    const QString replacementPath = directory.filePath(QStringLiteral("pages/replacement.data"));
    writeFile(entryPath, QByteArrayLiteral("snapshot-entry"));
    writeFile(replacementPath, QByteArrayLiteral("different-inode"));

    const std::optional<kiriview::OpenedCollectionScopeLocation> directoryCollection
        = directoryCollectionForPath(directory.path());
    QVERIFY(directoryCollection.has_value());
    kiriview::MediaEntrySourceOpenResult opened
        = kiriview::openMediaEntrySource(*directoryCollection);
    auto* source = kiriview::mediaEntrySourceResultValue(opened);
    QVERIFY(source != nullptr);
    QVERIFY(*source != nullptr);
    const kiriview::MediaEntrySourceEntriesResult candidatesResult = (*source)->loadEntries();
    const kiriview::MediaEntrySourceEntries* entries = mediaEntrySourceEntries(candidatesResult);
    QVERIFY(entries != nullptr);
    QCOMPARE(entries->entries.size(), std::size_t(1));

    QVERIFY(QFile::remove(entryPath));
    QVERIFY(QFile::rename(replacementPath, entryPath));
    const QUrl entryUrl = archivePageUrl(directoryCollection->rootUrl(), entry);

    if (video) {
        const kiriview::MediaEntrySourceVideoPlaybackDeviceResult result
            = (*source)->loadVideoPlaybackDevice(entryUrl);
        const kiriview::MediaEntrySourceError* error
            = kiriview::mediaEntrySourceResultError(result);
        QVERIFY(error != nullptr);
        QCOMPARE(error->cause, kiriview::MediaEntrySourceErrorCause::EntryNotFound);
        return;
    }

    const kiriview::MediaEntrySourceImageDataResult result = (*source)->loadImageData(entryUrl);
    const kiriview::MediaEntrySourceError* error = mediaEntrySourceDataError(result);
    QVERIFY(error != nullptr);
    QCOMPARE(error->cause, kiriview::MediaEntrySourceErrorCause::EntryNotFound);
}

void TestMediaEntrySourceBackend::
    directoryCollectionRejectsPostSnapshotOutsideSymlinkReplacement_data()
{
    QTest::addColumn<bool>("video");

    QTest::newRow("image") << false;
    QTest::newRow("video") << true;
}

void TestMediaEntrySourceBackend::directoryCollectionRejectsPostSnapshotOutsideSymlinkReplacement()
{
    QFETCH(bool, video);

    QTemporaryDir directory;
    QTemporaryDir outside;
    QVERIFY(directory.isValid());
    QVERIFY(outside.isValid());
    QDir root(directory.path());
    QVERIFY(root.mkpath(QStringLiteral("pages")));
    const QString entry
        = video ? QStringLiteral("pages/clip.mp4") : QStringLiteral("pages/page.jpg");
    const QString insidePath = directory.filePath(entry);
    const QString outsidePath
        = outside.filePath(video ? QStringLiteral("outside.mp4") : QStringLiteral("outside.jpg"));
    writeFile(insidePath, QByteArrayLiteral("authorized-inside"));
    writeFile(outsidePath, QByteArrayLiteral("unauthorized-outside"));

    const std::optional<kiriview::OpenedCollectionScopeLocation> directoryCollection
        = directoryCollectionForPath(directory.path());
    QVERIFY(directoryCollection.has_value());
    kiriview::MediaEntrySourceOpenResult opened
        = kiriview::openMediaEntrySource(*directoryCollection);
    auto* source = kiriview::mediaEntrySourceResultValue(opened);
    QVERIFY(source != nullptr);
    QVERIFY(*source != nullptr);
    const kiriview::MediaEntrySourceEntriesResult candidatesResult = (*source)->loadEntries();
    const kiriview::MediaEntrySourceEntries* entries = mediaEntrySourceEntries(candidatesResult);
    QVERIFY(entries != nullptr);
    QCOMPARE(entries->entries.size(), std::size_t(1));
    QCOMPARE(entries->entries.front().name, entry);

    QVERIFY(QFile::remove(insidePath));
    QVERIFY(QFile::link(outsidePath, insidePath));
    QVERIFY(QFileInfo(insidePath).isSymLink());
    const QUrl entryUrl = archivePageUrl(directoryCollection->rootUrl(), entry);

    if (video) {
        const kiriview::MediaEntrySourceVideoPlaybackDeviceResult result
            = (*source)->loadVideoPlaybackDevice(entryUrl);
        QVERIFY2(kiriview::mediaEntrySourceResultError(result) != nullptr,
            "a snapshot-authorized video replaced by an outside-root symlink must be rejected");
        return;
    }

    const kiriview::MediaEntrySourceImageDataResult result = (*source)->loadImageData(entryUrl);
    QVERIFY2(mediaEntrySourceDataError(result) != nullptr,
        "a snapshot-authorized image replaced by an outside-root symlink must be rejected");
}

void TestMediaEntrySourceBackend::libArchiveMediaEntrySourceScansOnceAndServesRandomReads()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.rar"));
    writeRarArchive(archivePath);

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    kiriview::MediaEntrySourceOpenResult opened
        = kiriview::openMediaEntrySource(*archiveCollection);
    auto* source = kiriview::mediaEntrySourceResultValue(opened);
    QVERIFY(source != nullptr);
    QVERIFY(*source != nullptr);

    const kiriview::MediaEntrySourceEntriesResult candidatesResult = (*source)->loadEntries();
    const kiriview::MediaEntrySourceEntries* entries = mediaEntrySourceEntries(candidatesResult);
    QVERIFY(entries != nullptr);
    QCOMPARE(entries->entries.size(), std::size_t(2));
    QVERIFY(entryNamed(*entries, QStringLiteral("chapter/01.png")) != nullptr);
    QVERIFY(entryNamed(*entries, QStringLiteral("chapter/02.jpg")) != nullptr);

    // The fixture stores 02.jpg before 01.png, so this read order exercises replay.
    const kiriview::MediaEntrySourceImageDataResult firstDataResult = (*source)->loadImageData(
        archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("chapter/01.png")));
    const kiriview::MediaEntrySourceImageData* firstData
        = mediaEntrySourceImageData(firstDataResult);
    QVERIFY(firstData != nullptr);
    QCOMPARE(firstData->data, QByteArrayLiteral("one"));

    const kiriview::MediaEntrySourceImageDataResult secondDataResult = (*source)->loadImageData(
        archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("chapter/02.jpg")));
    const kiriview::MediaEntrySourceImageData* secondData
        = mediaEntrySourceImageData(secondDataResult);
    QVERIFY(secondData != nullptr);
    QCOMPARE(secondData->data, QByteArrayLiteral("two"));
}

void TestMediaEntrySourceBackend::
    libArchiveMediaEntrySourceReadsFromHeldFileDescriptorAfterPathRemoval()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.rar"));
    writeRarArchive(archivePath);

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    kiriview::MediaEntrySourceOpenResult opened
        = kiriview::openMediaEntrySource(*archiveCollection);
    auto* source = kiriview::mediaEntrySourceResultValue(opened);
    QVERIFY(source != nullptr);
    QVERIFY(*source != nullptr);

    const kiriview::MediaEntrySourceEntriesResult candidatesResult = (*source)->loadEntries();
    const kiriview::MediaEntrySourceEntries* entries = mediaEntrySourceEntries(candidatesResult);
    QVERIFY(entries != nullptr);
    QCOMPARE(entries->entries.size(), std::size_t(2));

    QVERIFY(QFile::remove(archivePath));

    const kiriview::MediaEntrySourceImageDataResult firstDataResult = (*source)->loadImageData(
        archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("chapter/01.png")));
    const kiriview::MediaEntrySourceImageData* firstData
        = mediaEntrySourceImageData(firstDataResult);
    QVERIFY(firstData != nullptr);
    QCOMPARE(firstData->data, QByteArrayLiteral("one"));

    const kiriview::MediaEntrySourceImageDataResult secondDataResult = (*source)->loadImageData(
        archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("chapter/02.jpg")));
    const kiriview::MediaEntrySourceImageData* secondData
        = mediaEntrySourceImageData(secondDataResult);
    QVERIFY(secondData != nullptr);
    QCOMPARE(secondData->data, QByteArrayLiteral("two"));

    const kiriview::MediaEntrySourceImageDataResult standaloneResult
        = kiriview::loadMediaEntrySourceImageData(*archiveCollection,
            archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("chapter/01.png")));
    const kiriview::MediaEntrySourceError* standaloneError
        = mediaEntrySourceDataError(standaloneResult);
    QVERIFY(standaloneError != nullptr);
    QCOMPARE(standaloneError->cause, kiriview::MediaEntrySourceErrorCause::CollectionOpenFailed);
    QVERIFY(!standaloneError->diagnosticDetail.isEmpty());
}

void TestMediaEntrySourceBackend::openedCollectionThumbnailPolicyAllowsZipBackedImagesOnly()
{
    using Kind = kiriview::OpenedCollectionThumbnailSourcePlanKind;

    const kiriview::OpenedCollectionScopeLocation cbzScope
        = kiriview::OpenedCollectionScopeLocation::fromUrls(
            localUrl(QStringLiteral("/books/book.cbz")),
            QUrl(QStringLiteral("zip:///books/book.cbz/")),
            kiriview::OpenedCollectionScopeKind::ComicBookArchive);
    const QUrl cbzPage = archivePageUrl(cbzScope.rootUrl(), QStringLiteral("pages/001.png"));
    QCOMPARE(kiriview::openedCollectionThumbnailSourcePlan(
                 cbzScope, cbzPage, kiriview::MediaEntrySourceEntryKind::Image)
                 .kind,
        Kind::CacheableOpenedCollectionEntry);
    QCOMPARE(kiriview::openedCollectionThumbnailSourcePlan(
                 cbzScope, cbzPage, kiriview::MediaEntrySourceEntryKind::Image)
                 .openedCollectionScope,
        cbzScope);
    QCOMPARE(kiriview::openedCollectionThumbnailSourcePlan(
                 cbzScope, cbzPage, kiriview::MediaEntrySourceEntryKind::Video)
                 .kind,
        Kind::Unsupported);

    const kiriview::OpenedCollectionScopeLocation cb7Scope
        = kiriview::OpenedCollectionScopeLocation::fromUrls(
            localUrl(QStringLiteral("/books/book.cb7")),
            QUrl(QStringLiteral("sevenz:///books/book.cb7/")),
            kiriview::OpenedCollectionScopeKind::ComicBookArchive);
    QCOMPARE(kiriview::openedCollectionThumbnailSourcePlan(cb7Scope,
                 archivePageUrl(cb7Scope.rootUrl(), QStringLiteral("pages/001.jpg")),
                 kiriview::MediaEntrySourceEntryKind::Image)
                 .kind,
        Kind::Unsupported);

    const kiriview::OpenedCollectionScopeLocation cbtScope
        = kiriview::OpenedCollectionScopeLocation::fromUrls(
            localUrl(QStringLiteral("/books/book.cbt")),
            QUrl(QStringLiteral("tar:///books/book.cbt/")),
            kiriview::OpenedCollectionScopeKind::ComicBookArchive);
    QCOMPARE(kiriview::openedCollectionThumbnailSourcePlan(cbtScope,
                 archivePageUrl(cbtScope.rootUrl(), QStringLiteral("pages/001.png")),
                 kiriview::MediaEntrySourceEntryKind::Image)
                 .kind,
        Kind::Unsupported);

    const kiriview::OpenedCollectionScopeLocation genericZipScope
        = kiriview::OpenedCollectionScopeLocation::fromUrls(
            localUrl(QStringLiteral("/books/book.zip")),
            QUrl(QStringLiteral("zip:///books/book.zip/")),
            kiriview::OpenedCollectionScopeKind::GeneralArchive);
    QCOMPARE(kiriview::openedCollectionThumbnailSourcePlan(genericZipScope,
                 archivePageUrl(genericZipScope.rootUrl(), QStringLiteral("pages/001.png")),
                 kiriview::MediaEntrySourceEntryKind::Image)
                 .kind,
        Kind::CacheableOpenedCollectionEntry);

    const kiriview::OpenedCollectionScopeLocation directoryScope
        = kiriview::OpenedCollectionScopeLocation::fromUrls(localUrl(QStringLiteral("/books/dir")),
            localUrl(QStringLiteral("/books/dir/")),
            kiriview::OpenedCollectionScopeKind::Directory);
    QCOMPARE(kiriview::openedCollectionThumbnailSourcePlan(directoryScope,
                 archivePageUrl(directoryScope.rootUrl(), QStringLiteral("pages/001.png")),
                 kiriview::MediaEntrySourceEntryKind::Image)
                 .kind,
        Kind::Unsupported);

    QCOMPARE(kiriview::openedCollectionThumbnailSourcePlan(cbzScope,
                 archivePageUrl(QUrl(QStringLiteral("zip:///books/other.cbz/")),
                     QStringLiteral("pages/001.png")),
                 kiriview::MediaEntrySourceEntryKind::Image)
                 .kind,
        Kind::Unsupported);
}

void TestMediaEntrySourceBackend::cbzImageEntryReturnsThumbnailMetadata()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.cbz"));
    writeZipArchive(archivePath,
        {
            { QStringLiteral("pages/01.png"), QByteArrayLiteral("one") },
        });

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    const kiriview::MediaEntrySourceThumbnailMetadataResult result
        = kiriview::loadMediaEntrySourceThumbnailMetadata(*archiveCollection,
            archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("pages/01.png")));
    const kiriview::MediaEntrySourceThumbnailMetadata* metadata
        = mediaEntrySourceThumbnailMetadata(result);

    QVERIFY(metadata != nullptr);
    QCOMPARE(metadata->checksum.algorithm, kiriview::MediaEntryContentChecksumAlgorithm::Crc32);
    QCOMPARE(metadata->checksum.value, quint64(0x7a6c86f1));
    QCOMPARE(metadata->uncompressedSize, qint64(3));
}

void TestMediaEntrySourceBackend::genericZipImageEntryReturnsThumbnailMetadata()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.zip"));
    writeZipArchive(archivePath,
        {
            { QStringLiteral("pages/01.png"), QByteArrayLiteral("one") },
        });

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    const kiriview::MediaEntrySourceThumbnailMetadataResult result
        = kiriview::loadMediaEntrySourceThumbnailMetadata(*archiveCollection,
            archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("pages/01.png")));
    const kiriview::MediaEntrySourceThumbnailMetadata* metadata
        = mediaEntrySourceThumbnailMetadata(result);

    QVERIFY(metadata != nullptr);
    QCOMPARE(metadata->checksum.algorithm, kiriview::MediaEntryContentChecksumAlgorithm::Crc32);
    QCOMPARE(metadata->checksum.value, quint64(0x7a6c86f1));
    QCOMPARE(metadata->uncompressedSize, qint64(3));
}

void TestMediaEntrySourceBackend::cb7ImageEntryDoesNotReturnThumbnailMetadata()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.cb7"));
    write7zArchive(archivePath,
        {
            { QStringLiteral("pages/01.png"), QByteArrayLiteral("one") },
        });

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    const kiriview::MediaEntrySourceThumbnailMetadataResult result
        = kiriview::loadMediaEntrySourceThumbnailMetadata(*archiveCollection,
            archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("pages/01.png")));
    const kiriview::MediaEntrySourceError* error = kiriview::mediaEntrySourceResultError(result);
    QVERIFY(error != nullptr);
    QCOMPARE(error->cause, kiriview::MediaEntrySourceErrorCause::ThumbnailMetadataUnsupported);
}

void TestMediaEntrySourceBackend::unsupportedCollectionEntriesDoNotReturnThumbnailMetadata()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString cbtPath = dir.filePath(QStringLiteral("book.cbt"));
    const QString cbrPath = dir.filePath(QStringLiteral("book.cbr"));
    writeTarArchive(cbtPath,
        {
            { QStringLiteral("pages/01.png"), QByteArrayLiteral("one") },
        });
    writeRarArchive(cbrPath);

    const std::optional<kiriview::OpenedCollectionScopeLocation> cbtCollection
        = archiveCollectionForPath(cbtPath);
    const std::optional<kiriview::OpenedCollectionScopeLocation> cbrCollection
        = archiveCollectionForPath(cbrPath);
    QVERIFY(cbtCollection.has_value());
    QVERIFY(cbrCollection.has_value());

    const kiriview::MediaEntrySourceThumbnailMetadataResult cbtResult
        = kiriview::loadMediaEntrySourceThumbnailMetadata(*cbtCollection,
            archivePageUrl(cbtCollection->rootUrl(), QStringLiteral("pages/01.png")));
    QVERIFY(kiriview::mediaEntrySourceResultError(cbtResult) != nullptr);

    const kiriview::MediaEntrySourceThumbnailMetadataResult cbrResult
        = kiriview::loadMediaEntrySourceThumbnailMetadata(*cbrCollection,
            archivePageUrl(cbrCollection->rootUrl(), QStringLiteral("chapter/01.png")));
    QVERIFY(kiriview::mediaEntrySourceResultError(cbrResult) != nullptr);

    const std::optional<kiriview::OpenedCollectionScopeLocation> directoryCollection
        = kiriview::openedCollectionScopeLocationForResolvedExternalSource(
            kiriview::NavigationSourceResolver().resolveExternalSource(localUrl(dir.path())));
    QVERIFY(directoryCollection.has_value());
    const kiriview::MediaEntrySourceThumbnailMetadataResult directoryResult
        = kiriview::loadMediaEntrySourceThumbnailMetadata(*directoryCollection,
            archivePageUrl(directoryCollection->rootUrl(), QStringLiteral("pages/01.png")));
    QVERIFY(kiriview::mediaEntrySourceResultError(directoryResult) != nullptr);

    const QString cbzPath = dir.filePath(QStringLiteral("book.cbz"));
    writeZipArchive(cbzPath,
        {
            { QStringLiteral("pages/clip.mp4"), QByteArrayLiteral("video") },
        });
    const std::optional<kiriview::OpenedCollectionScopeLocation> cbzCollection
        = archiveCollectionForPath(cbzPath);
    QVERIFY(cbzCollection.has_value());
    const kiriview::MediaEntrySourceThumbnailMetadataResult videoResult
        = kiriview::loadMediaEntrySourceThumbnailMetadata(*cbzCollection,
            archivePageUrl(cbzCollection->rootUrl(), QStringLiteral("pages/clip.mp4")));
    QVERIFY(kiriview::mediaEntrySourceResultError(videoResult) != nullptr);
}

void TestMediaEntrySourceBackend::storedZipVideoEntryReturnsPlaybackDevice()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.cbz"));
    const QByteArray expected = QByteArrayLiteral("video-bytes");
    writeZipArchiveWithCompression(archivePath,
        {
            { QStringLiteral("pages/clip.mp4"), expected },
        },
        KZip::NoCompression);

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    kiriview::MediaEntrySourceRunner runner(*archiveCollection, {});
    kiriview::MediaEntrySourceVideoPlaybackDeviceResult result = runner.loadVideoPlaybackDevice(
        archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("pages/clip.mp4")));
    kiriview::MediaEntrySourceVideoPlaybackDevice* device
        = mediaEntrySourceVideoPlaybackDevice(result);

    QVERIFY(device != nullptr);
    QVERIFY(device->sourceOwner != nullptr);
    QVERIFY(device->device != nullptr);
    QCOMPARE(device->device->readAll(), expected);
}

void TestMediaEntrySourceBackend::deflatedZipVideoEntryDoesNotReturnPlaybackDevice()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.zip"));
    writeZipArchiveWithCompression(archivePath,
        {
            { QStringLiteral("pages/clip.mp4"), QByteArrayLiteral("video-bytes") },
        },
        KZip::DeflateCompression);

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    kiriview::MediaEntrySourceRunner runner(*archiveCollection, {});
    kiriview::MediaEntrySourceVideoPlaybackDeviceResult result = runner.loadVideoPlaybackDevice(
        archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("pages/clip.mp4")));

    const kiriview::MediaEntrySourceError* error = kiriview::mediaEntrySourceResultError(result);
    QVERIFY(error != nullptr);
    QCOMPARE(error->backend, kiriview::MediaEntrySourceBackendKind::Zip);
    QCOMPARE(error->operation, kiriview::MediaEntrySourceOperation::OpenVideoPlaybackDevice);
    QCOMPARE(error->entryPath, QStringLiteral("pages/clip.mp4"));
    QCOMPARE(error->cause, kiriview::MediaEntrySourceErrorCause::VideoPlaybackUnsupported);
}

void TestMediaEntrySourceBackend::directoryCollectionVideoEntryReturnsPlaybackDevice()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QDir root(dir.path());
    QVERIFY(root.mkpath(QStringLiteral("pages")));
    const QByteArray expected = QByteArrayLiteral("video-bytes");
    writeFile(dir.filePath(QStringLiteral("pages/clip.mp4")), expected);

    const std::optional<kiriview::OpenedCollectionScopeLocation> directoryCollection
        = kiriview::openedCollectionScopeLocationForResolvedExternalSource(
            kiriview::NavigationSourceResolver().resolveExternalSource(localUrl(dir.path())));
    QVERIFY(directoryCollection.has_value());
    kiriview::MediaEntrySourceRunner runner(*directoryCollection, {});
    kiriview::MediaEntrySourceVideoPlaybackDeviceResult directoryResult
        = runner.loadVideoPlaybackDevice(
            archivePageUrl(directoryCollection->rootUrl(), QStringLiteral("pages/clip.mp4")));
    kiriview::MediaEntrySourceVideoPlaybackDevice* device
        = mediaEntrySourceVideoPlaybackDevice(directoryResult);

    QVERIFY(device != nullptr);
    QVERIFY(device->sourceOwner != nullptr);
    QVERIFY(device->device != nullptr);
    QCOMPARE(device->device->readAll(), expected);
}

void TestMediaEntrySourceBackend::unsupportedArchiveVideosDoNotReturnPlaybackDevices_data()
{
    QTest::addColumn<QString>("fileName");

    QTest::newRow("tar") << QStringLiteral("book.cbt");
    QTest::newRow("7z") << QStringLiteral("book.cb7");
}

void TestMediaEntrySourceBackend::unsupportedArchiveVideosDoNotReturnPlaybackDevices()
{
    QFETCH(QString, fileName);

    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString archivePath = dir.filePath(fileName);
    const std::vector<ArchiveEntryData> archiveEntries {
        { QStringLiteral("pages/clip.m4v"), QByteArrayLiteral("video-bytes") },
    };
    if (fileName.endsWith(QStringLiteral(".cbt"))) {
        writeTarArchive(archivePath, archiveEntries);
    } else {
        write7zArchive(archivePath, archiveEntries);
    }
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    kiriview::MediaEntrySourceRunner runner(*archiveCollection, {});
    kiriview::MediaEntrySourceVideoPlaybackDeviceResult result = runner.loadVideoPlaybackDevice(
        archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("pages/clip.m4v")));
    const kiriview::MediaEntrySourceError* error = kiriview::mediaEntrySourceResultError(result);
    QVERIFY(error != nullptr);
    QCOMPARE(error->backend, kiriview::MediaEntrySourceBackendKind::LibArchive);
    QCOMPARE(error->operation, kiriview::MediaEntrySourceOperation::OpenVideoPlaybackDevice);
    QCOMPARE(error->cause, kiriview::MediaEntrySourceErrorCause::VideoPlaybackUnsupported);
    QCOMPARE(error->entryPath, QStringLiteral("pages/clip.m4v"));
}

void TestMediaEntrySourceBackend::readingUrlOutsideArchiveReturnsNotFound()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString archivePath = dir.filePath(QStringLiteral("book.zip"));
    writeZipArchive(archivePath,
        {
            { QStringLiteral("page.png"), QByteArrayLiteral("image-bytes") },
        });

    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = archiveCollectionForPath(archivePath);
    QVERIFY(archiveCollection.has_value());
    const kiriview::MediaEntrySourceImageDataResult result
        = kiriview::loadMediaEntrySourceImageData(
            *archiveCollection, localUrl(QStringLiteral("/outside/page.png")));
    const kiriview::MediaEntrySourceError* error = mediaEntrySourceDataError(result);

    QVERIFY(error != nullptr);
    QCOMPARE(error->cause, kiriview::MediaEntrySourceErrorCause::EntryNotFound);
    QVERIFY(!error->diagnosticDetail.isEmpty());
}

void TestMediaEntrySourceBackend::sourceErrorsPreserveBackendOperationAndIdentity()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const kiriview::OpenedCollectionScopeLocation missingArchive
        = kiriview::OpenedCollectionScopeLocation::fromUrls(
            localUrl(dir.filePath(QStringLiteral("missing.cbz"))),
            QUrl(QStringLiteral("zip:///missing.cbz/")),
            kiriview::OpenedCollectionScopeKind::ComicBookArchive);
    const kiriview::MediaEntrySourceEntriesResult missingArchiveResult
        = kiriview::loadMediaEntrySourceEntries(missingArchive);
    const kiriview::MediaEntrySourceError* missingArchiveError
        = mediaEntrySourceError(missingArchiveResult);

    QVERIFY(missingArchiveError != nullptr);
    QCOMPARE(missingArchiveError->backend, kiriview::MediaEntrySourceBackendKind::Zip);
    QCOMPARE(missingArchiveError->operation, kiriview::MediaEntrySourceOperation::OpenCollection);
    QCOMPARE(missingArchiveError->collectionUrl, missingArchive.fileUrl());
    QVERIFY(missingArchiveError->entryPath.isEmpty());
    QCOMPARE(
        missingArchiveError->cause, kiriview::MediaEntrySourceErrorCause::CollectionOpenFailed);
    QVERIFY(!missingArchiveError->diagnosticDetail.isEmpty());

    QDir root(dir.path());
    QVERIFY(root.mkpath(QStringLiteral("directory")));
    const std::optional<kiriview::OpenedCollectionScopeLocation> directoryCollection
        = kiriview::openedCollectionScopeLocationForResolvedExternalSource(
            kiriview::NavigationSourceResolver().resolveExternalSource(
                localUrl(dir.filePath(QStringLiteral("directory")))));
    QVERIFY(directoryCollection.has_value());
    const QUrl missingEntryUrl
        = archivePageUrl(directoryCollection->rootUrl(), QStringLiteral("missing.png"));
    const kiriview::MediaEntrySourceImageDataResult missingEntryResult
        = kiriview::loadMediaEntrySourceImageData(*directoryCollection, missingEntryUrl);
    const kiriview::MediaEntrySourceError* missingEntryError
        = mediaEntrySourceDataError(missingEntryResult);

    QVERIFY(missingEntryError != nullptr);
    QCOMPARE(missingEntryError->backend, kiriview::MediaEntrySourceBackendKind::Directory);
    QCOMPARE(missingEntryError->operation, kiriview::MediaEntrySourceOperation::ReadImageData);
    QCOMPARE(missingEntryError->collectionUrl, directoryCollection->fileUrl());
    QCOMPARE(missingEntryError->entryPath, QStringLiteral("missing.png"));
    QCOMPARE(missingEntryError->cause, kiriview::MediaEntrySourceErrorCause::EntryNotFound);
    QVERIFY(!missingEntryError->diagnosticDetail.isEmpty());

    const QString invalidRarPath = dir.filePath(QStringLiteral("invalid.cbr"));
    writeFile(invalidRarPath, QByteArrayLiteral("not an archive"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> invalidRarCollection
        = archiveCollectionForPath(invalidRarPath);
    QVERIFY(invalidRarCollection.has_value());
    const kiriview::MediaEntrySourceEntriesResult invalidRarResult
        = kiriview::loadMediaEntrySourceEntries(*invalidRarCollection);
    const kiriview::MediaEntrySourceError* invalidRarError
        = mediaEntrySourceError(invalidRarResult);

    QVERIFY(invalidRarError != nullptr);
    QCOMPARE(invalidRarError->backend, kiriview::MediaEntrySourceBackendKind::LibArchive);
    QCOMPARE(invalidRarError->operation, kiriview::MediaEntrySourceOperation::OpenCollection);
    QCOMPARE(invalidRarError->collectionUrl, invalidRarCollection->fileUrl());
    QVERIFY(invalidRarError->entryPath.isEmpty());
    QCOMPARE(invalidRarError->cause, kiriview::MediaEntrySourceErrorCause::CollectionOpenFailed);
    QVERIFY(!invalidRarError->diagnosticDetail.isEmpty());
}

void TestMediaEntrySourceBackend::missingEmptyAndInvalidArchivesReportExpectedResults()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const kiriview::OpenedCollectionScopeLocation missingArchive
        = kiriview::OpenedCollectionScopeLocation::fromUrls(
            localUrl(dir.filePath(QStringLiteral("missing.cbz"))),
            QUrl(QStringLiteral("zip:///missing.cbz/")),
            kiriview::OpenedCollectionScopeKind::ComicBookArchive);
    const kiriview::MediaEntrySourceEntriesResult missingResult
        = kiriview::loadMediaEntrySourceEntries(missingArchive);
    const kiriview::MediaEntrySourceError* missingError = mediaEntrySourceError(missingResult);
    QVERIFY(missingError != nullptr);
    QCOMPARE(missingError->cause, kiriview::MediaEntrySourceErrorCause::CollectionOpenFailed);
    QVERIFY(!missingError->diagnosticDetail.isEmpty());

    const QString emptyArchivePath = dir.filePath(QStringLiteral("empty.cbz"));
    writeZipArchive(emptyArchivePath, {});
    const std::optional<kiriview::OpenedCollectionScopeLocation> emptyArchiveCollection
        = archiveCollectionForPath(emptyArchivePath);
    QVERIFY(emptyArchiveCollection.has_value());
    const kiriview::MediaEntrySourceEntriesResult emptyResult
        = kiriview::loadMediaEntrySourceEntries(*emptyArchiveCollection);
    const kiriview::MediaEntrySourceEntries* emptySuccess = mediaEntrySourceEntries(emptyResult);
    QVERIFY(emptySuccess != nullptr);
    QVERIFY(emptySuccess->entries.empty());

    const QString invalidArchivePath = dir.filePath(QStringLiteral("invalid.cbz"));
    QFile invalidArchive(invalidArchivePath);
    QVERIFY(invalidArchive.open(QIODevice::WriteOnly));
    QCOMPARE(invalidArchive.write(QByteArrayLiteral("not an archive")),
        qsizetype(QByteArrayLiteral("not an archive").size()));
    invalidArchive.close();

    const std::optional<kiriview::OpenedCollectionScopeLocation> invalidArchiveCollection
        = archiveCollectionForPath(invalidArchivePath);
    QVERIFY(invalidArchiveCollection.has_value());
    const kiriview::MediaEntrySourceEntriesResult invalidResult
        = kiriview::loadMediaEntrySourceEntries(*invalidArchiveCollection);
    const kiriview::MediaEntrySourceError* invalidError = mediaEntrySourceError(invalidResult);
    QVERIFY(invalidError != nullptr);
    QCOMPARE(invalidError->cause, kiriview::MediaEntrySourceErrorCause::CollectionOpenFailed);
    QVERIFY(!invalidError->diagnosticDetail.isEmpty());
}

QTEST_GUILESS_MAIN(TestMediaEntrySourceBackend)

#include "tst_mediaentrysourcebackend.moc"
