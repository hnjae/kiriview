// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "session/mediainformationprojection.h"

#include "session/documentsessiontypes.h"

#include <QObject>
#include <QSize>
#include <QTest>
#include <QUrl>

namespace {
QString valueForLabel(
    const std::vector<kiriview::MediaInformationProjectionRow>& rows, const QString& label)
{
    for (const kiriview::MediaInformationProjectionRow& row : rows) {
        if (row.label == label) {
            return row.value;
        }
    }

    return {};
}

kiriview::EmbeddedMetadata cameraMetadata()
{
    kiriview::EmbeddedMetadata metadata;
    metadata.cameraMake = QStringLiteral("Kiri Camera Co.");
    metadata.cameraModel = QStringLiteral("KiriCam 1");
    metadata.taken = QStringLiteral("2026-05-31 12:34:56");
    metadata.location = QStringLiteral("37.7749, -122.4194");
    metadata.lens = QStringLiteral("35mm");
    metadata.exposure = QStringLiteral("1/125s f/2.8");
    metadata.iso = QStringLiteral("200");
    metadata.focalLength = QStringLiteral("35mm");
    metadata.software = QStringLiteral("Kiri Metadata");
    metadata.advancedRows.push_back({ QStringLiteral("Artist"), QStringLiteral("Kiri Tester") });
    return metadata;
}
}

class TestMediaInformationProjection : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void emptySessionProjectsUnavailableInformation();
    void readyImageProjectsTargetMetadataAndFileActions();
    void directVideoProjectsVideoSectionFromSessionSource();
    void unsupportedOpenedCollectionVideoProjectsVideoIdentityWithoutMetadata();
    void archiveCollectionImagePathDisplaysRelativeEntryPath();
    void archiveCollectionContainingFolderOpensFormatSpecificRoot_data();
    void archiveCollectionContainingFolderOpensFormatSpecificRoot();
    void directoryCollectionImagePathDisplaysRelativeEntryPath();
    void rarArchiveImageShowsInformationWithoutFileActions();
    void decomposedNamesAreShownComposedAndKeepTheirTarget();
};

void TestMediaInformationProjection::emptySessionProjectsUnavailableInformation()
{
    kiriview::MediaInformationProjectionInput input;
    input.inputRevision = 4;

    const kiriview::MediaInformationProjectionSnapshot snapshot
        = kiriview::projectMediaInformation(input, 2);

    QCOMPARE(snapshot.revision, quint64(2));
    QCOMPARE(snapshot.inputRevision, quint64(4));
    QVERIFY(!snapshot.available);
    QVERIFY(!snapshot.canCopyFilePath);
    QVERIFY(!snapshot.canOpenContainingFolder);
    QCOMPARE(snapshot.kind, kiriview::MediaInformationKind::Empty);
    QCOMPARE(snapshot.title, QString());
    QCOMPARE(snapshot.summary, QStringLiteral("No media selected"));
    QCOMPARE(snapshot.mediaSectionTitle, QStringLiteral("Media"));
    QVERIFY(snapshot.targetUrl.isEmpty());
    QVERIFY(snapshot.generalRows.empty());
    QVERIFY(snapshot.mediaRows.empty());
    QVERIFY(snapshot.cameraRows.empty());
    QVERIFY(snapshot.advancedRows.empty());
}

void TestMediaInformationProjection::readyImageProjectsTargetMetadataAndFileActions()
{
    kiriview::MediaInformationProjectionInput input;
    input.inputRevision = 7;
    input.documentKind = kiriview::DocumentSessionKind::Image;
    input.imageReady = true;
    input.imageDisplayedUrl = QUrl::fromLocalFile(QStringLiteral("/media/photo.png"));
    input.imageSize = QSize(640, 480);
    input.imageEmbeddedMetadata = cameraMetadata();

    const kiriview::MediaInformationProjectionSnapshot snapshot
        = kiriview::projectMediaInformation(input, 3);

    QCOMPARE(snapshot.kind, kiriview::MediaInformationKind::Image);
    QVERIFY(snapshot.available);
    QCOMPARE(snapshot.targetUrl, input.imageDisplayedUrl);
    QCOMPARE(snapshot.title, QStringLiteral("photo.png"));
    QCOMPARE(snapshot.summary, QStringLiteral("Image, 640×480 px"));
    QCOMPARE(snapshot.mediaSectionTitle, QStringLiteral("Image"));
    QVERIFY(snapshot.canCopyFilePath);
    QVERIFY(snapshot.canOpenContainingFolder);
    QVERIFY(snapshot.openContainingFolderRequest.has_value());
    QCOMPARE(snapshot.openContainingFolderRequest->kind,
        kiriview::MediaInformationOpenContainingFolderKind::RevealTarget);
    QCOMPARE(snapshot.openContainingFolderRequest->targetUrl, input.imageDisplayedUrl);
    QCOMPARE(valueForLabel(snapshot.generalRows, QStringLiteral("Type")), QStringLiteral("Image"));
    QCOMPARE(valueForLabel(snapshot.generalRows, QStringLiteral("Path")),
        QStringLiteral("/media/photo.png"));
    QCOMPARE(valueForLabel(snapshot.mediaRows, QStringLiteral("Dimensions")),
        QStringLiteral("640×480 px"));
    QCOMPARE(valueForLabel(snapshot.cameraRows, QStringLiteral("Camera")),
        QStringLiteral("Kiri Camera Co. KiriCam 1"));
    QCOMPARE(valueForLabel(snapshot.cameraRows, QStringLiteral("Taken")),
        QStringLiteral("2026-05-31 12:34:56"));
    QCOMPARE(valueForLabel(snapshot.advancedRows, QStringLiteral("Artist")),
        QStringLiteral("Kiri Tester"));
}

void TestMediaInformationProjection::directVideoProjectsVideoSectionFromSessionSource()
{
    kiriview::MediaInformationProjectionInput input;
    input.documentKind = kiriview::DocumentSessionKind::Video;
    input.videoSourceUrl = QUrl(QStringLiteral("zip:///books/book.zip!/chapter/clip.mp4"));
    input.videoSize = QSize(1920, 1080);
    input.videoEmbeddedMetadata.duration = QStringLiteral("00:01:23");

    const kiriview::MediaInformationProjectionSnapshot snapshot
        = kiriview::projectMediaInformation(input, 5);

    QCOMPARE(snapshot.kind, kiriview::MediaInformationKind::Video);
    QVERIFY(snapshot.available);
    QCOMPARE(snapshot.targetUrl, input.videoSourceUrl);
    QCOMPARE(snapshot.title, QStringLiteral("clip.mp4"));
    QCOMPARE(snapshot.summary, QStringLiteral("Video, 1920×1080 px"));
    QCOMPARE(snapshot.mediaSectionTitle, QStringLiteral("Video"));
    QCOMPARE(valueForLabel(snapshot.generalRows, QStringLiteral("Type")), QStringLiteral("Video"));
    QCOMPARE(valueForLabel(snapshot.generalRows, QStringLiteral("Path")),
        QStringLiteral("zip:///books/book.zip!/chapter/clip.mp4"));
    QCOMPARE(
        valueForLabel(snapshot.mediaRows, QStringLiteral("Duration")), QStringLiteral("00:01:23"));
    QCOMPARE(valueForLabel(snapshot.mediaRows, QStringLiteral("Frame Size")),
        QStringLiteral("1920×1080 px"));
    QVERIFY(snapshot.canCopyFilePath);
    QVERIFY(snapshot.canOpenContainingFolder);
    QVERIFY(snapshot.openContainingFolderRequest.has_value());
    QCOMPARE(snapshot.openContainingFolderRequest->kind,
        kiriview::MediaInformationOpenContainingFolderKind::RevealTarget);
    QCOMPARE(snapshot.openContainingFolderRequest->targetUrl, input.videoSourceUrl);
}

void TestMediaInformationProjection::
    unsupportedOpenedCollectionVideoProjectsVideoIdentityWithoutMetadata()
{
    kiriview::MediaInformationProjectionInput input;
    input.documentKind = kiriview::DocumentSessionKind::Image;
    input.imageReady = true;
    input.imageUnsupportedOpenedCollectionVideo = true;
    input.imageDisplayedUrl = QUrl(QStringLiteral("zip:///books/book.cbz!/chapter/clip.mp4"));
    input.imageDisplayedOpenedCollectionScope = kiriview::OpenedCollectionScopeLocation::fromUrls(
        QUrl::fromLocalFile(QStringLiteral("/books/book.cbz")),
        QUrl(QStringLiteral("zip:///books/book.cbz!/")),
        kiriview::OpenedCollectionScopeKind::ComicBookArchive);
    input.imageSize = QSize(640, 480);
    input.imageEmbeddedMetadata = cameraMetadata();

    const kiriview::MediaInformationProjectionSnapshot snapshot
        = kiriview::projectMediaInformation(input, 9);

    QCOMPARE(snapshot.kind, kiriview::MediaInformationKind::Video);
    QVERIFY(snapshot.available);
    QCOMPARE(snapshot.targetUrl, input.imageDisplayedUrl);
    QCOMPARE(snapshot.title, QStringLiteral("clip.mp4"));
    QCOMPARE(snapshot.summary, QStringLiteral("Video"));
    QCOMPARE(snapshot.mediaSectionTitle, QStringLiteral("Video"));
    QCOMPARE(valueForLabel(snapshot.generalRows, QStringLiteral("Type")), QStringLiteral("Video"));
    QCOMPARE(valueForLabel(snapshot.generalRows, QStringLiteral("Path")),
        QStringLiteral("chapter/clip.mp4"));
    QVERIFY(snapshot.mediaRows.empty());
    QVERIFY(snapshot.cameraRows.empty());
    QVERIFY(snapshot.advancedRows.empty());
    QVERIFY(snapshot.canCopyFilePath);
    QVERIFY(snapshot.canOpenContainingFolder);
}

void TestMediaInformationProjection::archiveCollectionImagePathDisplaysRelativeEntryPath()
{
    kiriview::MediaInformationProjectionInput input;
    input.documentKind = kiriview::DocumentSessionKind::Image;
    input.imageReady = true;
    input.imageDisplayedUrl
        = QUrl(QStringLiteral("zip:///books/book%20%5B2880p%5D.cbz!/chapter/01%20%5B2880p%5D.jxl"));
    input.imageDisplayedOpenedCollectionScope = kiriview::OpenedCollectionScopeLocation::fromUrls(
        QUrl::fromLocalFile(QStringLiteral("/books/book [2880p].cbz")),
        QUrl(QStringLiteral("zip:///books/book%20%5B2880p%5D.cbz!/")),
        kiriview::OpenedCollectionScopeKind::ComicBookArchive);

    const kiriview::MediaInformationProjectionSnapshot snapshot
        = kiriview::projectMediaInformation(input, 13);

    QVERIFY(snapshot.available);
    QCOMPARE(snapshot.targetUrl, input.imageDisplayedUrl);
    QCOMPARE(snapshot.title, QStringLiteral("01 [2880p].jxl"));
    QCOMPARE(valueForLabel(snapshot.generalRows, QStringLiteral("Path")),
        QStringLiteral("chapter/01 [2880p].jxl"));
}

void TestMediaInformationProjection::archiveCollectionContainingFolderOpensFormatSpecificRoot_data()
{
    QTest::addColumn<QString>("scheme");
    QTest::addColumn<QString>("extension");
    QTest::addColumn<bool>("comicBook");

    QTest::newRow("cbz") << QStringLiteral("zip") << QStringLiteral("cbz") << true;
    QTest::newRow("zip") << QStringLiteral("zip") << QStringLiteral("zip") << false;
    QTest::newRow("cbt") << QStringLiteral("tar") << QStringLiteral("cbt") << true;
    QTest::newRow("tar") << QStringLiteral("tar") << QStringLiteral("tar") << false;
    QTest::newRow("cb7") << QStringLiteral("sevenz") << QStringLiteral("cb7") << true;
    QTest::newRow("7z") << QStringLiteral("sevenz") << QStringLiteral("7z") << false;
}

void TestMediaInformationProjection::archiveCollectionContainingFolderOpensFormatSpecificRoot()
{
    QFETCH(QString, scheme);
    QFETCH(QString, extension);
    QFETCH(bool, comicBook);

    const QString archivePath = QStringLiteral("/books/[Kiri] book.%1").arg(extension);
    QUrl rootUrl;
    rootUrl.setScheme(scheme);
    rootUrl.setPath(archivePath + u'/');
    QUrl entryUrl = rootUrl;
    entryUrl.setPath(rootUrl.path() + QStringLiteral("chapter/[page].png"));

    kiriview::MediaInformationProjectionInput input;
    input.documentKind = kiriview::DocumentSessionKind::Image;
    input.imageReady = true;
    input.imageDisplayedUrl = entryUrl;
    input.imageDisplayedOpenedCollectionScope = kiriview::OpenedCollectionScopeLocation::fromUrls(
        QUrl::fromLocalFile(archivePath), rootUrl,
        comicBook ? kiriview::OpenedCollectionScopeKind::ComicBookArchive
                  : kiriview::OpenedCollectionScopeKind::GeneralArchive);

    const kiriview::MediaInformationProjectionSnapshot snapshot
        = kiriview::projectMediaInformation(input, 15);

    QVERIFY(snapshot.available);
    QVERIFY(snapshot.canOpenContainingFolder);
    QVERIFY(snapshot.openContainingFolderRequest.has_value());
    QCOMPARE(snapshot.openContainingFolderRequest->kind,
        kiriview::MediaInformationOpenContainingFolderKind::OpenLocation);
    QCOMPARE(snapshot.openContainingFolderRequest->targetUrl, rootUrl);
    QCOMPARE(snapshot.openContainingFolderRequest->targetUrl.scheme(), scheme);
    QCOMPARE(snapshot.openContainingFolderRequest->targetUrl.path(), archivePath + u'/');
    QVERIFY(!snapshot.openContainingFolderRequest->targetUrl.path().contains(
        QStringLiteral("%5B"), Qt::CaseInsensitive));
}

void TestMediaInformationProjection::directoryCollectionImagePathDisplaysRelativeEntryPath()
{
    kiriview::MediaInformationProjectionInput input;
    input.documentKind = kiriview::DocumentSessionKind::Image;
    input.imageReady = true;
    input.imageDisplayedUrl = QUrl::fromLocalFile(QStringLiteral("/books/book/chapter/01.png"));
    input.imageDisplayedOpenedCollectionScope = kiriview::OpenedCollectionScopeLocation::fromUrls(
        QUrl::fromLocalFile(QStringLiteral("/books/book")),
        QUrl::fromLocalFile(QStringLiteral("/books/book/")),
        kiriview::OpenedCollectionScopeKind::Directory);

    const kiriview::MediaInformationProjectionSnapshot snapshot
        = kiriview::projectMediaInformation(input, 14);

    QVERIFY(snapshot.available);
    QCOMPARE(snapshot.targetUrl, input.imageDisplayedUrl);
    QCOMPARE(snapshot.title, QStringLiteral("01.png"));
    QCOMPARE(valueForLabel(snapshot.generalRows, QStringLiteral("Path")),
        QStringLiteral("chapter/01.png"));
    QVERIFY(snapshot.openContainingFolderRequest.has_value());
    QCOMPARE(snapshot.openContainingFolderRequest->kind,
        kiriview::MediaInformationOpenContainingFolderKind::RevealTarget);
    QCOMPARE(snapshot.openContainingFolderRequest->targetUrl, input.imageDisplayedUrl);
}

void TestMediaInformationProjection::rarArchiveImageShowsInformationWithoutFileActions()
{
    kiriview::MediaInformationProjectionInput input;
    input.documentKind = kiriview::DocumentSessionKind::Image;
    input.imageReady = true;
    input.imageDisplayedUrl = QUrl(QStringLiteral("rar:///books/book.rar!/page.png"));
    input.imageDisplayedOpenedCollectionScope = kiriview::OpenedCollectionScopeLocation::fromUrls(
        QUrl::fromLocalFile(QStringLiteral("/books/book.rar")),
        QUrl(QStringLiteral("rar:///books/book.rar!/")),
        kiriview::OpenedCollectionScopeKind::ComicBookArchive);
    input.imageSize = QSize(640, 480);
    input.imageEmbeddedMetadata.cameraMake = QStringLiteral("Canon");

    const kiriview::MediaInformationProjectionSnapshot snapshot
        = kiriview::projectMediaInformation(input, 8);

    QVERIFY(snapshot.available);
    QCOMPARE(snapshot.title, QStringLiteral("page.png"));
    QCOMPARE(
        valueForLabel(snapshot.generalRows, QStringLiteral("Path")), QStringLiteral("page.png"));
    QCOMPARE(valueForLabel(snapshot.mediaRows, QStringLiteral("Dimensions")),
        QStringLiteral("640×480 px"));
    QCOMPARE(valueForLabel(snapshot.cameraRows, QStringLiteral("Camera")), QStringLiteral("Canon"));
    QVERIFY(!snapshot.canCopyFilePath);
    QVERIFY(!snapshot.canOpenContainingFolder);
    QVERIFY(!snapshot.openContainingFolderRequest.has_value());

    input.imageLoading = true;
    input.imageSourceUrl = QUrl(QStringLiteral("rar:///books/book.rar!/next.png"));
    input.imageDisplayedUrl = {};
    QCOMPARE(kiriview::projectMediaInformation(input, 9).loadingTitle, QStringLiteral("next.png"));
}

void TestMediaInformationProjection::decomposedNamesAreShownComposedAndKeepTheirTarget()
{
    const QString composed = QStringLiteral("한글/페이지.png");
    const QString decomposed = composed.normalized(QString::NormalizationForm_D);
    kiriview::MediaInformationProjectionInput input;
    input.documentKind = kiriview::DocumentSessionKind::Image;
    input.imageReady = true;
    input.imageDisplayedUrl.setScheme(QStringLiteral("zip"));
    input.imageDisplayedUrl.setPath(QStringLiteral("/books/book.cbz/") + decomposed);
    input.imageDisplayedOpenedCollectionScope = kiriview::OpenedCollectionScopeLocation::fromUrls(
        QUrl::fromLocalFile(QStringLiteral("/books/book.cbz")),
        QUrl(QStringLiteral("zip:///books/book.cbz/")),
        kiriview::OpenedCollectionScopeKind::ComicBookArchive);

    const kiriview::MediaInformationProjectionSnapshot snapshot
        = kiriview::projectMediaInformation(input, 1);

    QCOMPARE(snapshot.title, QStringLiteral("페이지.png"));
    QCOMPARE(valueForLabel(snapshot.generalRows, QStringLiteral("Path")), composed);
    QCOMPARE(snapshot.targetUrl, input.imageDisplayedUrl);
    QVERIFY(kiriview::mediaInformationDisplayPathForUrl(snapshot.targetUrl).endsWith(decomposed));
}

QTEST_GUILESS_MAIN(TestMediaInformationProjection)

#include "tst_mediainformationprojection.moc"
