// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "application/applicationruntime.h"
#include "facade/kiridocumentsession.h"
#include "facade/kiridocumentsessioncomposition.h"
#include "facade/kiriimagedocument.h"
#include "facade/kiriimageviewportsurface.h"
#include "facade/kirimediainformation.h"
#include "facade/kirivideodocument.h"
#include "facade/kiriviewapplication.h"
#include "facade/kiriwindowshell.h"
#include "facade/menuaccesskeyrouter.h"
#include "facade/siblingfocusorder.h"
#include "image_async_test_support.h"
#include "kiriviewstate.h"
#include "localization/localization.h"
#include "video/videomediabackend.h"

#include <ImageViewport/imageviewport.h>
#include <KLocalizedQmlContext>
#include <KSharedConfig>
#include <KZip>
#include <QAccessible>
#include <QBuffer>
#include <QDir>
#include <QDragEnterEvent>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QHash>
#include <QIcon>
#include <QImage>
#include <QKeySequence>
#include <QMetaEnum>
#include <QMetaProperty>
#include <QMimeData>
#include <QNativeGestureEvent>
#include <QObject>
#include <QPalette>
#include <QPointer>
#include <QPointingDevice>
#include <QQmlApplicationEngine>
#include <QQmlProperty>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QSet>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QStringList>
#include <QStyleHints>
#include <QTemporaryDir>
#include <QTest>
#include <QTextDocumentFragment>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QWheelEvent>
#include <QtQml/qqml.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <optional>

class TestMainWindowToolBar : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();
    void startupCreatesOneVisibleToolbarWithDisabledMediaControls();
    void shellOwnsFinalWindowTitleProjection();
    void toolbarPageReadoutUsesSystemFixedWidthFont();
    void startupInitialDirectImageRendersMainViewport();
    void startupInitialComicArchiveRendersAndNavigatesMainViewport();
    void outsideScopePresentationCommitResetsFitSelection();
    void siblingContainerNavigationPreservesZoomState();
    void comicPageReplacementKeepsRightToolbarPresentationStable();
    void loadingFeedbackUpdatesZoomControlsAndInfoPanel_data();
    void loadingFeedbackUpdatesZoomControlsAndInfoPanel();
    void failedReplacementClearsZoomControlsAndInfoPanel();
    void spreadPageReplacementKeepsRightToolbarPresentationStable();
    void dropOpensFirstUrlOnly();
    void draggedFilesShowDropIndicator();
    void droppingSeveralFilesTellsThatOnlyTheFirstOpens();
    void fileDialogUsesSingleSelectionMode();
    void directImageShowsMediaPositionAfterSiblingListing();
    void goToPageShortcutFocusesPageNumberInput();
    void zoomShortcutFocusesZoomInput();
    void zoomInputAppliesOnlyEditedValue_data();
    void zoomInputAppliesOnlyEditedValue();
    void pageNumberInputAppliesOnlyEditedValue();
    void choosingTheCurrentFitModeKeepsItChecked();
    void fullscreenZoomShortcutRevealsToolbarAndFocusesInput();
    void directoryImageDocumentShowsPagePosition();
    void pageNumberWheelNavigatesSemantically();
    void mediaViewportHostLoadsOnlyActiveDelegate();
    void viewerMessagesAreLegibleInEveryColorScheme_data();
    void viewerMessagesAreLegibleInEveryColorScheme();
    void panelActionsToggleResizablePanels();
    void infoPanelAdvancedMetadataSectionFoldsRows();
    void infoPanelUsesFixedWidthFontForFileAndValues();
    void infoPanelTooltipShowsMarkupInFileNameLiterally();
    void infoPanelUsesOverlayDrawerOnNarrowWindows();
    void infoPanelOverlayDrawerKeepsKeyboardFocus();
    void escapeClosesInfoPanelBeforeLeavingFullscreen();
    void panelShortcutsToggleResizablePanels();
    void commandFixedShortcutsUseApplicationActions();
    void configureShortcutActionOpensApplicationOwnedDialog();
    void viewerRightClickOpensContextMenuOnlyFromMediaViewport();
    void toolbarZoomWheelAppliesFineManualStep_data();
    void toolbarZoomWheelAppliesFineManualStep();
    void zoomSteppersAreLargeEnoughToClick();
    void collapsedZoomControlOpensInsideWindow();
    void narrowToolbarKeepsZoomPercentageThenFitTheLongest();
    void overflowedFitButtonOpensFitMenu();
    void overflowMenuNamesEveryControl();
    void rightButtonWheelSuppressesContextMenuTap();
    void menusGroupRelatedCommandsInSubmenus();
    void submenuCommandsRunFromTheirMenus();
    void menusFollowTheReadingDirection();
    void menuAccessKeysAreUniqueWithinEachMenu();
    void zoomFieldFollowsTheColorScheme();
    void openButtonFitsInTheSmallestWindow_data();
    void openButtonFitsInTheSmallestWindow();
    void nativeTouchpadPinchFromFitModes_data();
    void nativeTouchpadPinchFromFitModes();
    void touchscreenPinchZoomsAndTranslates();
    void viewportPinchRuntimeBoundaryBehavior();
    void staleTouchscreenPinchCannotMutateReplacementImage();
    void fullscreenChromeProjectionRendersImmediately();
    void fullscreenCursorShowsThatImageCanBeDragged();
    void fullscreenPointerMovementRevealsVideoControls();
    void fullscreenReusesSingleToolbarAndHidesApplicationMenuButton();
    void fullscreenToolbarStaysWhileFitMenuIsOpen();
    void spaceActivatesControlWithKeyboardFocus();
    void toolbarControlsShowKeyboardFocusInEveryColorScheme_data();
    void toolbarControlsShowKeyboardFocusInEveryColorScheme();
    void toolbarInputsExposeAccessibleNamesAndValues();
    void currentThumbnailIsAccessiblySelected();
    void shortcutConfigurationControlsHaveDistinctAccessibleNames();
    void tabKeepsFocusedShortcutConfigurationRowInView();
    void shortcutEditorKeepsRejectedAndUnconfirmedInput();
    void shortcutEditorRecordsKeysAndRestoresDefaults();
    void toastStaysAboveVideoPlaybackControls_data();
    void toastStaysAboveVideoPlaybackControls();
    void tabFollowsVisualOrder_data();
    void tabFollowsVisualOrder();
    void tabReentersVideoBeforePlaybackControls();
    void hiddenVideoControlsStayReachable();
    void videoTimelineTellsAssistiveTechnologyTheTime();
    void toastIsAnnouncedToAssistiveTechnology();
    void toastShowsMarkupInFileNameLiterally();
    void viewportsNameTheCurrentMediaItem();
    void scanShortcutsNavigateFromVideo_data();
    void scanShortcutsNavigateFromVideo();
    void altArrowShortcutsSeekInVideo();
    void thumbnailStripIsOneTabStopThatOpensThumbnails();
    void thumbnailsShowKeyboardFocusInEveryColorScheme_data();
    void thumbnailsShowKeyboardFocusInEveryColorScheme();
    void secondaryTextIsLegibleInEveryColorScheme_data();
    void secondaryTextIsLegibleInEveryColorScheme();
};

namespace {
std::optional<kiriview::ImageWorkerScheduler> toolbarImageWorkerSchedulerOverride = std::nullopt;
kiriview::VideoMediaBackendFactory toolbarVideoMediaBackendFactoryOverride;

class ReadyVideoMediaBackend final : public kiriview::VideoMediaBackend
{
public:
    enum class Playback {
        StaysPaused,
        FollowsCommands,
    };

    explicit ReadyVideoMediaBackend(Playback playback = Playback::StaysPaused)
        : m_playback(playback)
    {
    }

    void setCallbacks(kiriview::VideoMediaBackendCallbacks callbacks) override
    {
        m_callbacks = std::move(callbacks);
    }
    void setSource(const QUrl& sourceUrl) override { m_loaded = !sourceUrl.isEmpty(); }
    void setSourceDevice(QIODevice*, const QUrl& sourceUrl) override { setSource(sourceUrl); }
    void play() override
    {
        m_callbacks.mediaStatusChanged();
        m_callbacks.hasVideoChanged();
        setPlaying(m_playback == Playback::FollowsCommands);
    }
    void pause() override { setPlaying(false); }
    void stop() override { }
    void setPosition(qint64 position) override
    {
        m_position = position;
        m_callbacks.positionChanged();
    }
    void setMuted(bool) override { }
    void setVideoOutput(QObject* videoOutput) override { m_videoOutput = videoOutput; }
    [[nodiscard]] QObject* videoOutput() const override { return m_videoOutput; }
    [[nodiscard]] kiriview::VideoMediaStatus mediaStatus() const override
    {
        return m_loaded ? kiriview::VideoMediaStatus::Loaded : kiriview::VideoMediaStatus::Null;
    }
    [[nodiscard]] qint64 duration() const override { return 20000; }
    [[nodiscard]] qint64 position() const override { return m_position; }
    [[nodiscard]] bool playing() const override { return m_playing; }
    [[nodiscard]] bool seekable() const override { return true; }
    [[nodiscard]] bool hasVideo() const override { return m_loaded; }
    [[nodiscard]] bool hasAudio() const override { return false; }
    [[nodiscard]] QSize videoSize() const override { return QSize(320, 180); }
    [[nodiscard]] bool muted() const override { return false; }

private:
    void setPlaying(bool playing)
    {
        if (m_playing != playing) {
            m_playing = playing;
            m_callbacks.playingChanged();
        }
    }

    Playback m_playback;
    bool m_playing = false;
    qint64 m_position = 0;
    kiriview::VideoMediaBackendCallbacks m_callbacks;
    QPointer<QObject> m_videoOutput;
    bool m_loaded = false;
};

kiriview::ThumbnailGenerationProvider disabledThumbnailGenerationProvider()
{
    return [](QObject*, kiriview::ThumbnailGenerationRequest request,
               kiriview::ThumbnailGenerationCallback callback) {
        if (callback) {
            callback(kiriview::ThumbnailGenerationResult {
                kiriview::ThumbnailGenerationStatus::Failed,
                {},
                {},
                request.requestedBucket,
                {},
                QStringLiteral("toolbar test thumbnail generation disabled"),
            });
        }
        return kiriview::ImageIoJob();
    };
}

kiriview::KiriDocumentSessionDependencies toolbarTestDocumentSessionDependencies()
{
    kiriview::KiriDocumentSessionDependencies dependencies;
    dependencies.sessionRuntime.activeNavigationThumbnails.generationProvider
        = disabledThumbnailGenerationProvider();
    if (toolbarImageWorkerSchedulerOverride.has_value()) {
        dependencies.imageDocument.imageDecode.workerScheduler
            = *toolbarImageWorkerSchedulerOverride;
    }
    if (toolbarVideoMediaBackendFactoryOverride) {
        dependencies.videoMediaBackendFactory = toolbarVideoMediaBackendFactoryOverride;
    }
    return dependencies;
}

class ScopedToolbarImageWorkerSchedulerOverride final
{
public:
    explicit ScopedToolbarImageWorkerSchedulerOverride(
        kiriview::ImageWorkerScheduler workerScheduler)
    {
        Q_ASSERT(!toolbarImageWorkerSchedulerOverride.has_value());
        toolbarImageWorkerSchedulerOverride = std::move(workerScheduler);
    }

    ~ScopedToolbarImageWorkerSchedulerOverride() { toolbarImageWorkerSchedulerOverride.reset(); }

    Q_DISABLE_COPY_MOVE(ScopedToolbarImageWorkerSchedulerOverride)
};

class ToolbarTestDocumentSession : public KiriDocumentSession
{
    Q_OBJECT

public:
    explicit ToolbarTestDocumentSession(QObject* parent = nullptr)
        : KiriDocumentSession(toolbarTestDocumentSessionDependencies(), parent)
    {
    }
};

struct MainWindowFixture
{
    std::unique_ptr<QQmlApplicationEngine> engine;
    KiriViewApplication* application = nullptr;
    KiriWindowShell* windowShell = nullptr;
    QQuickWindow* window = nullptr;
    QString errorString;

    bool isValid() const
    {
        return engine != nullptr && application != nullptr && windowShell != nullptr
            && window != nullptr;
    }
};

void addEnvironmentImportPaths(QQmlEngine& engine)
{
    const QString paths = qEnvironmentVariable("NIXPKGS_QML_SEARCH_PATHS");
    for (const QString& path : paths.split(QLatin1Char(':'), Qt::SkipEmptyParts)) {
        engine.addImportPath(path);
    }
}

void registerKiriViewQmlTypes()
{
    static bool registered = false;
    if (registered) {
        return;
    }

    kiriview::initializeLocalization();
    qmlRegisterType<KiriViewApplication>("org.hnjae.kiriview", 1, 0, "KiriViewApplication");
    qmlRegisterUncreatableType<KiriWindowShell>("org.hnjae.kiriview", 1, 0, "KiriWindowShell",
        "KiriWindowShell is created by the application runtime");
    qmlRegisterType<ToolbarTestDocumentSession>("org.hnjae.kiriview", 1, 0, "KiriDocumentSession");
    qmlRegisterType<KiriImageDocument>("org.hnjae.kiriview", 1, 0, "KiriImageDocument");
    qmlRegisterType<KiriImageViewportSurface>(
        "org.hnjae.kiriview", 1, 0, "KiriImageViewportSurface");
    qmlRegisterUncreatableType<KiriMediaInformation>("org.hnjae.kiriview", 1, 0,
        "KiriMediaInformation", "KiriMediaInformation is owned by KiriDocumentSession");
    qmlRegisterType<KiriVideoDocument>("org.hnjae.kiriview", 1, 0, "KiriVideoDocument");
    qmlRegisterType<MenuAccessKeyRouter>("org.hnjae.kiriview", 1, 0, "MenuAccessKeyRouter");
    qmlRegisterType<SiblingFocusOrder>("org.hnjae.kiriview", 1, 0, "SiblingFocusOrder");
    registered = true;
}

void resetConfig()
{
    KiriViewState* state = KiriViewState::self();
    state->config()->deleteGroup(QStringLiteral("Interface"));
    state->config()->sync();
    state->config()->reparseConfiguration();
    state->read();

    // The window size that an earlier test or run left here decides which toolbar controls fit.
    KSharedConfig::Ptr windowState = KSharedConfig::openStateConfig();
    windowState->deleteGroup(QStringLiteral("Main"));
    windowState->sync();

    KSharedConfig::Ptr appConfig = KSharedConfig::openConfig();
    appConfig->deleteGroup(QStringLiteral("Shortcuts"));
    appConfig->deleteGroup(QStringLiteral("ViewerLocalShortcuts"));
    appConfig->sync();
    appConfig->reparseConfiguration();
}

QUrl mainQmlUrl()
{
    return QUrl::fromLocalFile(QDir(QStringLiteral(KIRIVIEW_TEST_SOURCE_DIR))
            .absoluteFilePath(QStringLiteral("../../src/qml/Main.qml")));
}

QList<QQuickItem*> controlToolBars(QObject* root)
{
    QList<QQuickItem*> toolbars;
    const QList<QQuickItem*> items
        = root->findChildren<QQuickItem*>(QString(), Qt::FindChildrenRecursively);
    for (QQuickItem* item : items) {
        if (item->inherits("QQuickToolBar")) {
            toolbars.append(item);
        }
    }
    return toolbars;
}

bool effectivelyVisible(QQuickItem* item)
{
    for (QQuickItem* current = item; current != nullptr; current = current->parentItem()) {
        if (!current->isVisible()) {
            return false;
        }
    }

    return item != nullptr;
}

QList<QQuickItem*> visibleItemsByObjectName(QObject* root, const QString& objectName)
{
    QList<QQuickItem*> visibleItems;
    const QList<QQuickItem*> items
        = root->findChildren<QQuickItem*>(objectName, Qt::FindChildrenRecursively);
    for (QQuickItem* item : items) {
        if (effectivelyVisible(item)) {
            visibleItems.append(item);
        }
    }
    return visibleItems;
}

void appendVisualItemsByObjectName(
    QQuickItem* root, const QString& objectName, QList<QQuickItem*>* items)
{
    if (root == nullptr) {
        return;
    }
    if (root->objectName() == objectName) {
        items->append(root);
    }
    const QList<QQuickItem*> children = root->childItems();
    for (QQuickItem* child : children) {
        appendVisualItemsByObjectName(child, objectName, items);
    }
}

QList<QQuickItem*> visualItemsByObjectName(QObject* root, const QString& objectName)
{
    QList<QQuickItem*> items;
    if (QQuickWindow* window = qobject_cast<QQuickWindow*>(root)) {
        appendVisualItemsByObjectName(window->contentItem(), objectName, &items);
    } else {
        if (QQuickItem* item = qobject_cast<QQuickItem*>(root)) {
            appendVisualItemsByObjectName(item, objectName, &items);
        }
    }
    return items;
}

// Repeater and ListView delegates are not QObject descendants of the window.
QList<QQuickItem*> visibleDelegatesByObjectName(QQuickWindow* window, const QString& objectName)
{
    QList<QQuickItem*> items = visualItemsByObjectName(window, objectName);
    items.removeIf([](QQuickItem* item) { return !effectivelyVisible(item); });
    return items;
}

void appendVisibleItemsByText(QQuickItem* root, const QString& text, QList<QQuickItem*>* items)
{
    if (root == nullptr) {
        return;
    }
    if (root->property("text").toString() == text && effectivelyVisible(root)) {
        items->append(root);
    }
    const QList<QQuickItem*> children = root->childItems();
    for (QQuickItem* child : children) {
        appendVisibleItemsByText(child, text, items);
    }
}

QList<QQuickItem*> visibleItemsByText(QObject* root, const QString& text)
{
    QList<QQuickItem*> items;
    if (QQuickWindow* window = qobject_cast<QQuickWindow*>(root)) {
        appendVisibleItemsByText(window->contentItem(), text, &items);
    } else {
        if (QQuickItem* item = qobject_cast<QQuickItem*>(root)) {
            appendVisibleItemsByText(item, text, &items);
        }
    }
    return items;
}

QQuickItem* findQuickItem(QObject* root, const QString& objectName)
{
    return root->findChild<QQuickItem*>(objectName, Qt::FindChildrenRecursively);
}

QObject* findObject(QObject* root, const QString& objectName)
{
    return root->findChild<QObject*>(objectName, Qt::FindChildrenRecursively);
}

QString fontFamily(QQuickItem* item)
{
    return qvariant_cast<QFont>(item->property("font")).family();
}

KiriDocumentSession* findDocumentSession(QObject* root)
{
    KiriDocumentSession* documentSession
        = qvariant_cast<KiriDocumentSession*>(root->property("documentSession"));
    if (documentSession != nullptr) {
        return documentSession;
    }
    return root->findChild<KiriDocumentSession*>(
        QStringLiteral("documentSession"), Qt::FindChildrenRecursively);
}

KiriViewApplication* findApplication(QObject* root)
{
    return root->property("kiriApplication").value<KiriViewApplication*>();
}

bool writeTestPng(const QString& path)
{
    QImage image(QSize(2, 2), QImage::Format_RGBA8888);
    image.fill(Qt::red);
    return image.save(path, "PNG");
}

void appendLe16(QByteArray* data, quint16 value)
{
    data->append(static_cast<char>(value & 0xff));
    data->append(static_cast<char>((value >> 8) & 0xff));
}

void appendLe32(QByteArray* data, quint32 value)
{
    appendLe16(data, static_cast<quint16>(value & 0xffff));
    appendLe16(data, static_cast<quint16>((value >> 16) & 0xffff));
}

void appendBe16(QByteArray* data, quint16 value)
{
    data->append(static_cast<char>((value >> 8) & 0xff));
    data->append(static_cast<char>(value & 0xff));
}

QByteArray testExifSegmentWithArtist()
{
    constexpr quint16 artistTag = 0x013b;
    const QByteArray artist = QByteArrayLiteral("Kiri Tester\0");
    QByteArray tiff;
    tiff.append("II", 2);
    appendLe16(&tiff, 42);
    appendLe32(&tiff, 8);
    appendLe16(&tiff, 1);
    appendLe16(&tiff, artistTag);
    appendLe16(&tiff, 2);
    appendLe32(&tiff, artist.size());
    appendLe32(&tiff, 26);
    appendLe32(&tiff, 0);
    tiff.append(artist);

    const QByteArray payload = QByteArrayLiteral("Exif\0\0") + tiff;
    QByteArray segment;
    segment.append(static_cast<char>(0xff));
    segment.append(static_cast<char>(0xe1));
    appendBe16(&segment, static_cast<quint16>(payload.size() + 2));
    segment.append(payload);
    return segment;
}

bool writeAdvancedMetadataJpeg(const QString& path)
{
    QImage image(QSize(2, 2), QImage::Format_RGB888);
    image.fill(Qt::red);

    QByteArray jpegData;
    QBuffer buffer(&jpegData);
    if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "JPEG")) {
        return false;
    }
    if (jpegData.size() < 2 || static_cast<uchar>(jpegData.at(0)) != 0xff
        || static_cast<uchar>(jpegData.at(1)) != 0xd8) {
        return false;
    }

    jpegData.insert(2, testExifSegmentWithArtist());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    return file.write(jpegData) == jpegData.size();
}

QByteArray encodedTestPng(Qt::GlobalColor color, QSize size = QSize(2, 2))
{
    QImage image(size, QImage::Format_RGBA8888);
    image.fill(color);

    QByteArray data;
    QBuffer buffer(&data);
    if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG")) {
        return {};
    }

    return data;
}

bool writeEmptyFile(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly);
}

std::unique_ptr<QTemporaryDir> createMediaDirectory(
    QString* imageSourcePath, QString* videoSourcePath, QString* errorString)
{
    auto directory = std::make_unique<QTemporaryDir>();
    if (!directory->isValid()) {
        *errorString = QStringLiteral("temporary media directory was not created");
        return nullptr;
    }

    const QString firstImage = directory->filePath(QStringLiteral("01.png"));
    const QString secondVideo = directory->filePath(QStringLiteral("02.mp4"));
    const QString thirdImage = directory->filePath(QStringLiteral("03.png"));
    if (!writeTestPng(firstImage) || !writeEmptyFile(secondVideo) || !writeTestPng(thirdImage)) {
        *errorString = QStringLiteral("failed to create test media files");
        return nullptr;
    }

    *imageSourcePath = thirdImage;
    *videoSourcePath = secondVideo;
    return directory;
}

std::unique_ptr<QTemporaryDir> createDirectoryCollection(QString* sourcePath, QString* errorString)
{
    auto directory = std::make_unique<QTemporaryDir>();
    if (!directory->isValid()) {
        *errorString = QStringLiteral("temporary image document directory was not created");
        return nullptr;
    }

    for (int index = 1; index <= 3; ++index) {
        const QString path
            = directory->filePath(QStringLiteral("%1.png").arg(index, 2, 10, QLatin1Char('0')));
        if (!writeTestPng(path)) {
            *errorString = QStringLiteral("failed to write test image %1").arg(path);
            return nullptr;
        }
    }

    *sourcePath = directory->path();
    return directory;
}

std::unique_ptr<QTemporaryDir> createComicBookArchive(QString* sourcePath, QString* errorString)
{
    auto directory = std::make_unique<QTemporaryDir>();
    if (!directory->isValid()) {
        *errorString = QStringLiteral("temporary comic archive directory was not created");
        return nullptr;
    }

    const QByteArray firstPage = encodedTestPng(Qt::blue);
    const QByteArray secondPage = encodedTestPng(Qt::green);
    if (firstPage.isEmpty() || secondPage.isEmpty()) {
        *errorString = QStringLiteral("failed to encode test archive pages");
        return nullptr;
    }

    const QString archivePath = directory->filePath(QStringLiteral("book.cbz"));
    KZip archive(archivePath);
    if (!archive.open(QIODevice::WriteOnly)) {
        *errorString = QStringLiteral("failed to open test comic archive for writing");
        return nullptr;
    }
    if (!archive.writeFile(QStringLiteral("01.png"), firstPage)
        || !archive.writeFile(QStringLiteral("02.png"), secondPage)) {
        *errorString = QStringLiteral("failed to write test comic archive pages");
        return nullptr;
    }
    archive.close();

    *sourcePath = archivePath;
    return directory;
}

std::unique_ptr<QTemporaryDir> createPortraitComicBookArchive(
    QString* sourcePath, QString* errorString)
{
    auto directory = std::make_unique<QTemporaryDir>();
    if (!directory->isValid()) {
        *errorString = QStringLiteral("temporary portrait comic archive directory was not created");
        return nullptr;
    }

    const QSize portraitSize(60, 80);
    const QList<QByteArray> pages {
        encodedTestPng(Qt::blue, portraitSize),
        encodedTestPng(Qt::green, portraitSize),
        encodedTestPng(Qt::red, portraitSize),
        encodedTestPng(Qt::cyan, portraitSize),
        encodedTestPng(Qt::magenta, portraitSize),
    };
    for (const QByteArray& page : pages) {
        if (page.isEmpty()) {
            *errorString = QStringLiteral("failed to encode portrait comic archive pages");
            return nullptr;
        }
    }

    const QString archivePath = directory->filePath(QStringLiteral("portrait-book.cbz"));
    KZip archive(archivePath);
    if (!archive.open(QIODevice::WriteOnly)) {
        *errorString = QStringLiteral("failed to open portrait comic archive for writing");
        return nullptr;
    }
    for (qsizetype index = 0; index < pages.size(); ++index) {
        if (!archive.writeFile(QStringLiteral("%1.png").arg(index + 1, 2, 10, QLatin1Char('0')),
                pages.at(index))) {
            *errorString = QStringLiteral("failed to write portrait comic archive pages");
            archive.close();
            return nullptr;
        }
    }
    archive.close();

    *sourcePath = archivePath;
    return directory;
}

MainWindowFixture createMainWindowFixture(
    const QUrl& initialSourceUrl, kiriview::TimerScheduler timerScheduler);

MainWindowFixture createMainWindowFixture(const QUrl& initialSourceUrl)
{
    return createMainWindowFixture(initialSourceUrl, {});
}

MainWindowFixture createMainWindowFixture() { return createMainWindowFixture(QUrl()); }

MainWindowFixture createMainWindowFixture(
    const QUrl& initialSourceUrl, kiriview::TimerScheduler timerScheduler)
{
    MainWindowFixture fixture;
    registerKiriViewQmlTypes();
    fixture.engine = std::make_unique<QQmlApplicationEngine>();
    addEnvironmentImportPaths(*fixture.engine);
    fixture.engine->addImportPath(QDir(QStringLiteral(KIRIVIEW_TEST_SOURCE_DIR))
            .absoluteFilePath(QStringLiteral("../../src/qml")));
    KLocalization::setupLocalizedContext(fixture.engine.get());
    kiriview::registerApplicationImageProviders(*fixture.engine);
    auto* documentSession = new ToolbarTestDocumentSession(fixture.engine.get());
    documentSession->setObjectName(QStringLiteral("documentSession"));
    fixture.windowShell = new KiriWindowShell(std::move(timerScheduler), fixture.engine.get());
    fixture.application = new KiriViewApplication(fixture.engine.get());
    kiriview::composeApplicationRuntimeGraph(
        *fixture.application, *documentSession, *fixture.windowShell);
    QVariantMap initialProperties;
    initialProperties.insert(
        QStringLiteral("kiriApplication"), QVariant::fromValue(fixture.application));
    initialProperties.insert(
        QStringLiteral("documentSession"), QVariant::fromValue(documentSession));
    initialProperties.insert(
        QStringLiteral("windowShell"), QVariant::fromValue(fixture.windowShell));
    fixture.engine->setInitialProperties(initialProperties);

    fixture.engine->load(mainQmlUrl());
    if (fixture.engine->rootObjects().isEmpty()) {
        fixture.errorString = QStringLiteral("Main.qml did not create a root object");
        return fixture;
    }

    fixture.window = qobject_cast<QQuickWindow*>(fixture.engine->rootObjects().constFirst());
    if (fixture.window == nullptr) {
        fixture.errorString = QStringLiteral("Main.qml root object is not a QQuickWindow");
        return fixture;
    }
    kiriview::attachApplicationRuntimeWindow(
        *fixture.application, *fixture.windowShell, *fixture.window);
    if (!initialSourceUrl.isEmpty()) {
        documentSession->setSourceUrl(initialSourceUrl);
    }

    if (!QTest::qWaitForWindowExposed(fixture.window)) {
        fixture.errorString = QStringLiteral("main window was not exposed");
        return fixture;
    }

    return fixture;
}

KiriImageViewportSurface* readyImageViewportSurface(QObject* root)
{
    const QList<KiriImageViewportSurface*> surfaces = root->findChildren<KiriImageViewportSurface*>(
        QStringLiteral("imageViewportSurface"), Qt::FindChildrenRecursively);
    for (KiriImageViewportSurface* surface : surfaces) {
        if (effectivelyVisible(surface) && surface->viewport() != nullptr
            && surface->viewport()->state().request().status() == ImageViewportRequestStatus::Ready
            && surface->width() > 0 && surface->height() > 0) {
            return surface;
        }
    }
    return nullptr;
}

QString imageViewportStateReport(QObject* root)
{
    QStringList states;
    KiriDocumentSession* documentSession = findDocumentSession(root);
    if (documentSession != nullptr && documentSession->imageDocument() != nullptr) {
        KiriImageDocument* imageDocument = documentSession->imageDocument();
        states.append(QStringLiteral("document status=%1 displayed=%2")
                .arg(static_cast<int>(imageDocument->status()))
                .arg(imageDocument->displayedUrl().toString()));
    }
    const QList<KiriImageViewportSurface*> surfaces = root->findChildren<KiriImageViewportSurface*>(
        QStringLiteral("imageViewportSurface"), Qt::FindChildrenRecursively);
    for (KiriImageViewportSurface* surface : surfaces) {
        QStringList ancestors;
        for (QQuickItem* ancestor = surface->parentItem(); ancestor != nullptr;
            ancestor = ancestor->parentItem()) {
            ancestors.append(QStringLiteral("%1:%2x%3")
                    .arg(ancestor->objectName())
                    .arg(ancestor->width())
                    .arg(ancestor->height()));
        }
        const int status = surface->viewport() == nullptr
            ? -1
            : static_cast<int>(surface->viewport()->state().request().status());
        states.append(QStringLiteral("visible=%1 effectiveVisible=%2 status=%3 size=%4x%5 "
                                     "ancestors=%6")
                .arg(surface->isVisible())
                .arg(effectivelyVisible(surface))
                .arg(status)
                .arg(surface->width())
                .arg(surface->height())
                .arg(ancestors.join(QStringLiteral(" > "))));
    }
    return states.join(QStringLiteral("; "));
}

void openSourceUrl(MainWindowFixture& fixture, const QString& sourcePath)
{
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    documentSession->setSourceUrl(QUrl::fromLocalFile(sourcePath));
}

void resizeWindow(MainWindowFixture& fixture, const QSize& size)
{
    fixture.window->resize(size);
    QTRY_COMPARE(fixture.window->size(), size);
    QCoreApplication::processEvents();
}

void compareToolbarPageReadout(
    MainWindowFixture& fixture, const QString& currentText, const QString& countText, bool enabled)
{
    QQuickItem* pageNumberField = findQuickItem(fixture.window, QStringLiteral("pageNumberField"));
    QQuickItem* pageCountLabel = findQuickItem(fixture.window, QStringLiteral("pageCountLabel"));
    QQuickItem* leftPageButton
        = findQuickItem(fixture.window, QStringLiteral("leftPageNavigationButton"));
    QQuickItem* rightPageButton
        = findQuickItem(fixture.window, QStringLiteral("rightPageNavigationButton"));
    QVERIFY(pageNumberField != nullptr);
    QVERIFY(pageCountLabel != nullptr);
    QVERIFY(leftPageButton != nullptr);
    QVERIFY(rightPageButton != nullptr);

    QTRY_COMPARE(pageNumberField->property("text").toString(), currentText);
    QTRY_COMPARE(pageCountLabel->property("text").toString(), countText);
    QCOMPARE(pageNumberField->isEnabled(), enabled);
}

bool popupOpen(QObject* popup)
{
    return popup->property("visible").toBool() || popup->property("opened").toBool();
}

bool invokeBool(QObject* object, const char* method)
{
    QVariant result;
    const bool invoked = QMetaObject::invokeMethod(
        object, method, Qt::DirectConnection, Q_RETURN_ARG(QVariant, result));
    return invoked && result.toBool();
}

void invokeWithVariant(QObject* object, const char* method, const QVariant& argument)
{
    QVERIFY(
        QMetaObject::invokeMethod(object, method, Qt::DirectConnection, Q_ARG(QVariant, argument)));
}

QPoint itemCenter(QQuickItem* item)
{
    if (item == nullptr || item->width() <= 0 || item->height() <= 0) {
        return QPoint(-1, -1);
    }

    return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
}

void clickItem(QQuickWindow* window, QQuickItem* item, Qt::MouseButton button)
{
    const QPoint point = itemCenter(item);
    QVERIFY(point.x() >= 0);
    QVERIFY(point.y() >= 0);
    QTest::mouseClick(window, button, Qt::NoModifier, point);
    QCoreApplication::processEvents();
}

void wheelItem(QQuickWindow* window, QQuickItem* item, int angleDeltaY)
{
    const QPoint point = itemCenter(item);
    QVERIFY(point.x() >= 0);
    QVERIFY(point.y() >= 0);

    QWheelEvent event(QPointF(point), window->mapToGlobal(point), QPoint(), QPoint(0, angleDeltaY),
        Qt::NoButton, Qt::NoModifier, Qt::ScrollUpdate, false);
    QCoreApplication::sendEvent(window, &event);
    QCoreApplication::processEvents();
}

void rightButtonWheelItem(QQuickWindow* window, QQuickItem* item, int angleDeltaY)
{
    const QPoint point = itemCenter(item);
    QVERIFY(point.x() >= 0);
    QVERIFY(point.y() >= 0);

    QTest::mousePress(window, Qt::RightButton, Qt::NoModifier, point);
    QWheelEvent event(QPointF(point), window->mapToGlobal(point), QPoint(), QPoint(0, angleDeltaY),
        Qt::RightButton, Qt::NoModifier, Qt::ScrollUpdate, false);
    QCoreApplication::sendEvent(window, &event);
    QTest::mouseRelease(window, Qt::RightButton, Qt::NoModifier, point);
    QCoreApplication::processEvents();
}

ImageViewportCoordinateResult mapViewportPointToDisplayedSpread(
    const ImageViewport& viewport, QPointF viewportPoint)
{
    ImageViewportCoordinateInput input;
    input.setSourceSpace(ImageViewportCoordinateSpace::Item);
    input.setTargetSpace(ImageViewportCoordinateSpace::DisplayedSpread);
    input.setPoint(viewportPoint);
    return viewport.mapPoint(input);
}

bool pointsApproximatelyEqual(QPointF left, QPointF right, qreal tolerance = 0.001)
{
    return std::abs(left.x() - right.x()) <= tolerance
        && std::abs(left.y() - right.y()) <= tolerance;
}

bool valuesApproximatelyEqual(double left, double right, double relativeTolerance = 0.000001)
{
    const double scale = (std::max)({ 1.0, std::abs(left), std::abs(right) });
    return std::abs(left - right) <= relativeTolerance * scale;
}

void sendNativeGesture(QQuickWindow* window, const QPointingDevice* device,
    Qt::NativeGestureType type, QPointF scenePosition, qreal value, quint64 sequenceId)
{
    const QPointF globalPosition(window->mapToGlobal(scenePosition.toPoint()));
    QNativeGestureEvent event(type, device, 2, scenePosition, scenePosition, globalPosition, value,
        QPointF(), sequenceId);
    QCoreApplication::sendEvent(window, &event);
    QCoreApplication::processEvents();
}

void flushTouchEvents(QQuickWindow& window)
{
    window.update();
    static_cast<void>(window.grabWindow());
    QCoreApplication::processEvents();
}

void moveMouse(QQuickWindow* window, const QPoint& point)
{
    QTest::mouseMove(window, point);
    QCoreApplication::processEvents();
}

QString menuItemText(const QQuickItem* item)
{
    return item->property("text").toString().remove(QLatin1Char('&'));
}

QList<QQuickItem*> menuItems(QObject* menu)
{
    QList<QQuickItem*> items;
    const int count = menu->property("count").toInt();
    for (int index = 0; index < count; ++index) {
        QQuickItem* item = nullptr;
        QMetaObject::invokeMethod(
            menu, "itemAt", Q_RETURN_ARG(QQuickItem*, item), Q_ARG(int, index));
        if (item != nullptr && !menuItemText(item).isEmpty()) {
            items.append(item);
        }
    }
    return items;
}

QStringList menuItemTexts(QObject* menu)
{
    QStringList texts;
    const QList<QQuickItem*> items = menuItems(menu);
    for (const QQuickItem* item : items) {
        texts.append(menuItemText(item));
    }
    return texts;
}

QQuickItem* menuItemByText(QObject* menu, const QString& text)
{
    const QList<QQuickItem*> items = menuItems(menu);
    const auto item = std::find_if(items.cbegin(), items.cend(),
        [&text](const QQuickItem* candidate) { return menuItemText(candidate) == text; });
    return item == items.cend() ? nullptr : *item;
}

QObject* submenuByTitle(QObject* menu, const QString& title)
{
    const QQuickItem* item = menuItemByText(menu, title);
    return item == nullptr ? nullptr : item->property("subMenu").value<QObject*>();
}

// Named icons resolve only from an installed theme, which the test environment lacks.
bool createIconTheme(const QString& themesPath, const QString& themeName, const QStringList& icons)
{
    const QDir theme(themesPath + QLatin1Char('/') + themeName);
    if (!theme.mkpath(QStringLiteral("16x16/actions"))) {
        return false;
    }
    QFile index(theme.filePath(QStringLiteral("index.theme")));
    if (!index.open(QIODevice::WriteOnly)) {
        return false;
    }
    index.write("[Icon Theme]\nName=Test\nDirectories=16x16/actions\n\n"
                "[16x16/actions]\nSize=16\nContext=Actions\nType=Fixed\n");
    QImage image(16, 16, QImage::Format_ARGB32);
    image.fill(Qt::black);
    return std::ranges::all_of(icons, [&](const QString& icon) {
        return image.save(theme.filePath(QStringLiteral("16x16/actions/%1.png").arg(icon)));
    });
}

void closePopup(QObject* popup)
{
    popup->setProperty("visible", false);
    QCoreApplication::processEvents();
}

// KDE styles read the color scheme file, while other styles read the application palette.
bool applyColorScheme(const QString& path, const QColor& background, const QColor& text)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return false;
    }
    const auto rgb = [](const QColor& color) {
        return QStringLiteral("%1,%2,%3").arg(color.red()).arg(color.green()).arg(color.blue());
    };
    const QStringList colorSets { QStringLiteral("View"), QStringLiteral("Window"),
        QStringLiteral("Button"), QStringLiteral("Header"), QStringLiteral("Tooltip"),
        QStringLiteral("Complementary") };
    for (const QString& colorSet : colorSets) {
        const QString group = QStringLiteral("[Colors:%1]\nBackgroundNormal=%2\n"
                                             "BackgroundAlternate=%2\nForegroundNormal=%3\n")
                                  .arg(colorSet, rgb(background), rgb(text));
        if (file.write(group.toUtf8()) < 0) {
            return false;
        }
    }
    file.close();

    qApp->setProperty("KDE_COLOR_SCHEME_PATH", path);
    QPalette palette;
    for (const QPalette::ColorRole role : { QPalette::Window, QPalette::Base, QPalette::Button }) {
        palette.setColor(role, background);
    }
    for (const QPalette::ColorRole role :
        { QPalette::WindowText, QPalette::Text, QPalette::ButtonText }) {
        palette.setColor(role, text);
    }
    QGuiApplication::setPalette(palette);
    return true;
}

// WCAG 2 relative luminance and contrast ratio.
double relativeLuminance(QRgb color)
{
    const auto linear = [](int channel) {
        const double value = channel / 255.0;
        return value <= 0.04045 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(qRed(color)) + 0.7152 * linear(qGreen(color))
        + 0.0722 * linear(qBlue(color));
}

double contrastRatio(QRgb left, QRgb right)
{
    const double leftLuminance = relativeLuminance(left);
    const double rightLuminance = relativeLuminance(right);
    return (std::max(leftLuminance, rightLuminance) + 0.05)
        / (std::min(leftLuminance, rightLuminance) + 0.05);
}

void appendVisibleTextItems(QQuickItem* root, QList<QQuickItem*>* items)
{
    if (root->inherits("QQuickText") && effectivelyVisible(root)
        && !root->property("text").toString().isEmpty()) {
        items->append(root);
    }
    const QList<QQuickItem*> children = root->childItems();
    for (QQuickItem* child : children) {
        appendVisibleTextItems(child, items);
    }
}

QRect renderedPixels(const QImage& frame, const QQuickItem& item)
{
    const double scale = frame.width() / item.window()->contentItem()->width();
    const QRectF sceneRect = item.mapRectToScene(QRectF(0, 0, item.width(), item.height()));
    return QRectF(sceneRect.topLeft() * scale, sceneRect.size() * scale)
        .toAlignedRect()
        .intersected(frame.rect());
}

// Rendered pixels cover every source of illegibility: theme colors, opacity, and overlaps.
double renderedTextContrast(const QImage& frame, const QQuickItem& textItem)
{
    const QRect pixels = renderedPixels(frame, textItem);
    if (pixels.isEmpty()) {
        return 0.0;
    }
    const QRgb background = frame.pixel(pixels.topLeft());
    double contrast = 1.0;
    for (int y = pixels.top(); y <= pixels.bottom(); ++y) {
        for (int x = pixels.left(); x <= pixels.right(); ++x) {
            contrast = std::max(contrast, contrastRatio(background, frame.pixel(x, y)));
        }
    }
    return contrast;
}

// The strongest per-pixel contrast between two renderings of the same item.
double strongestRenderedChange(const QImage& before, const QImage& after, const QQuickItem& item)
{
    const QRect area = renderedPixels(after, item);
    double contrast = 1.0;
    for (int y = area.top(); y <= area.bottom(); ++y) {
        for (int x = area.left(); x <= area.right(); ++x) {
            contrast = std::max(contrast, contrastRatio(before.pixel(x, y), after.pixel(x, y)));
        }
    }
    return contrast;
}

QString illegibleTextReport(QQuickWindow& window, QQuickItem& root)
{
    constexpr double minimumContrast = 4.5;
    QList<QQuickItem*> textItems;
    appendVisibleTextItems(&root, &textItems);
    if (textItems.isEmpty()) {
        return QStringLiteral("no visible text");
    }
    const QImage frame = window.grabWindow();
    QStringList illegible;
    for (const QQuickItem* textItem : std::as_const(textItems)) {
        const double contrast = renderedTextContrast(frame, *textItem);
        if (contrast < minimumContrast) {
            illegible.append(QStringLiteral("\"%1\" contrast %2")
                    .arg(textItem->property("text").toString())
                    .arg(contrast, 0, 'f', 2));
        }
    }
    return illegible.join(QStringLiteral("; "));
}

bool zoomApproximatelyEqual(double left, double right) { return std::abs(left - right) < 0.001; }
}

void TestMainWindowToolBar::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    QGuiApplication::setApplicationDisplayName(QStringLiteral("KiriView"));
    resetConfig();

    if (!qEnvironmentVariableIsSet("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }
}

void TestMainWindowToolBar::cleanup() { resetConfig(); }

void TestMainWindowToolBar::init()
{
    resetConfig();
    QTest::failOnWarning(QRegularExpression(
        QStringLiteral(".*Created graphical object was not placed in the graphics scene.*")));
}

void TestMainWindowToolBar::startupCreatesOneVisibleToolbarWithDisabledMediaControls()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    QTRY_COMPARE(controlToolBars(fixture.window).size(), 1);
    QQuickItem* toolbar = controlToolBars(fixture.window).constFirst();
    QVERIFY(toolbar->isVisible());
    QCOMPARE(toolbar->objectName(), QStringLiteral("mainImageToolBar"));

    QQuickItem* leftPageButton
        = findQuickItem(fixture.window, QStringLiteral("leftPageNavigationButton"));
    QQuickItem* rightPageButton
        = findQuickItem(fixture.window, QStringLiteral("rightPageNavigationButton"));
    QVERIFY(leftPageButton != nullptr);
    QVERIFY(rightPageButton != nullptr);
    QVERIFY(!leftPageButton->isEnabled());
    QVERIFY(!rightPageButton->isEnabled());
    compareToolbarPageReadout(fixture, QStringLiteral("–"), QStringLiteral("–"), false);

    QQuickItem* zoomSpinBox = findQuickItem(fixture.window, QStringLiteral("zoomSpinBox"));
    QQuickItem* zoomTextInput = findQuickItem(fixture.window, QStringLiteral("zoomTextInput"));
    QVERIFY(zoomSpinBox != nullptr);
    QVERIFY(zoomTextInput != nullptr);
    QVERIFY(!zoomSpinBox->isEnabled());
    QTRY_COMPARE(zoomSpinBox->property("value").toInt(), 0);
    QTRY_COMPARE(zoomTextInput->property("text").toString(), QStringLiteral("    -"));

    const QList<QQuickItem*> visibleApplicationMenuButtons
        = visibleItemsByObjectName(fixture.window, QStringLiteral("toolbarApplicationMenuButton"));
    QCOMPARE(visibleApplicationMenuButtons.size(), 1);
    QVERIFY(visibleApplicationMenuButtons.constFirst()->isEnabled());
}

void TestMainWindowToolBar::shellOwnsFinalWindowTitleProjection()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString imagePath = directory.filePath(QStringLiteral("title.png"));
    QVERIFY(writeTestPng(imagePath));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QCOMPARE(fixture.windowShell->property("windowTitle").toString(), QStringLiteral("KiriView"));
    QCOMPARE(fixture.window->title(), fixture.windowShell->property("windowTitle").toString());

    openSourceUrl(fixture, imagePath);
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    QTRY_VERIFY(documentSession->activeImageReady());
    QTRY_VERIFY(fixture.windowShell->property("windowTitle")
            .toString()
            .contains(QStringLiteral("title.png")));
    QTRY_COMPARE(fixture.window->title(), fixture.windowShell->property("windowTitle").toString());
}

void TestMainWindowToolBar::toolbarPageReadoutUsesSystemFixedWidthFont()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    QQuickItem* pageNumberField = findQuickItem(fixture.window, QStringLiteral("pageNumberField"));
    QQuickItem* pageCountLabel = findQuickItem(fixture.window, QStringLiteral("pageCountLabel"));
    const QList<QQuickItem*> pageCountSeparatorLabels
        = visibleItemsByText(fixture.window, QStringLiteral("/"));
    QVERIFY(pageNumberField != nullptr);
    QVERIFY(pageCountLabel != nullptr);
    QCOMPARE(pageCountSeparatorLabels.size(), 1);

    const QString fixedWidthFamily = QFontDatabase::systemFont(QFontDatabase::FixedFont).family();
    QVERIFY(!fixedWidthFamily.isEmpty());
    QCOMPARE(fontFamily(pageNumberField), fixedWidthFamily);
    QCOMPARE(fontFamily(pageCountSeparatorLabels.constFirst()), fixedWidthFamily);
    QCOMPARE(fontFamily(pageCountLabel), fixedWidthFamily);
}

void TestMainWindowToolBar::startupInitialDirectImageRendersMainViewport()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString imagePath = directory.filePath(QStringLiteral("startup.png"));
    QVERIFY(writeTestPng(imagePath));

    MainWindowFixture fixture = createMainWindowFixture(QUrl::fromLocalFile(imagePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    QTRY_VERIFY(documentSession->activeImageReady());
    QTRY_COMPARE(documentSession->imageDocument()->status(), KiriImageDocument::Status::Ready);

    QQuickItem* thumbnailPanel = findQuickItem(fixture.window, QStringLiteral("thumbnailPanel"));
    QVERIFY(thumbnailPanel != nullptr);
    QVERIFY(!thumbnailPanel->isVisible());

    KiriImageViewportSurface* viewportSurface = nullptr;
    QTRY_VERIFY2((viewportSurface = readyImageViewportSurface(fixture.window)) != nullptr,
        qPrintable(imageViewportStateReport(fixture.window)));
    QVERIFY(viewportSurface->document() == documentSession->imageDocument());
    QVERIFY(viewportSurface->width() > 0);
    QVERIFY(viewportSurface->height() > 0);
}

void TestMainWindowToolBar::startupInitialComicArchiveRendersAndNavigatesMainViewport()
{
    QString archivePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createComicBookArchive(&archivePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture(QUrl::fromLocalFile(archivePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    QTRY_VERIFY(documentSession->activeImageReady());
    QTRY_COMPARE(documentSession->imageDocument()->status(), KiriImageDocument::Status::Ready);
    compareToolbarPageReadout(fixture, QStringLiteral("1"), QStringLiteral("2"), true);

    QQuickItem* thumbnailPanel = findQuickItem(fixture.window, QStringLiteral("thumbnailPanel"));
    QVERIFY(thumbnailPanel != nullptr);
    QVERIFY(!thumbnailPanel->isVisible());

    KiriImageViewportSurface* viewportSurface = nullptr;
    QTRY_VERIFY2((viewportSurface = readyImageViewportSurface(fixture.window)) != nullptr,
        qPrintable(imageViewportStateReport(fixture.window)));
    const QUrl firstPageSource = documentSession->imageDocument()->displayedUrl();
    QVERIFY(!firstPageSource.isEmpty());

    documentSession->imageDocument()->openNextPage();
    compareToolbarPageReadout(fixture, QStringLiteral("2"), QStringLiteral("2"), true);
    QTRY_VERIFY(readyImageViewportSurface(fixture.window) == viewportSurface
        && documentSession->imageDocument()->displayedUrl() != firstPageSource);
    const QUrl secondPageSource = documentSession->imageDocument()->displayedUrl();
    QVERIFY(!secondPageSource.isEmpty());

    documentSession->imageDocument()->openPreviousPage();
    compareToolbarPageReadout(fixture, QStringLiteral("1"), QStringLiteral("2"), true);
    QTRY_VERIFY(readyImageViewportSurface(fixture.window) == viewportSurface
        && documentSession->imageDocument()->displayedUrl() != secondPageSource);
    QVERIFY(!documentSession->imageDocument()->displayedUrl().isEmpty());
    QVERIFY(!thumbnailPanel->isVisible());
}

void TestMainWindowToolBar::outsideScopePresentationCommitResetsFitSelection()
{
    kiriview::TestSupport::ManualImageWorkerScheduler workerScheduler;
    ScopedToolbarImageWorkerSchedulerOverride workerSchedulerOverride(workerScheduler.scheduler());
    QString archivePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createComicBookArchive(&archivePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));
    QTemporaryDir directImageDirectory;
    QVERIFY(directImageDirectory.isValid());
    const QString directImagePath
        = directImageDirectory.filePath(QStringLiteral("outside-scope.png"));
    const QString missingImagePath
        = directImageDirectory.filePath(QStringLiteral("missing-outside-scope.png"));
    QVERIFY(writeTestPng(directImagePath));

    MainWindowFixture fixture = createMainWindowFixture(QUrl::fromLocalFile(archivePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    KiriImageDocument* imageDocument = documentSession->imageDocument();
    QVERIFY(imageDocument != nullptr);
    QObject* toolbar = findObject(fixture.window, QStringLiteral("mainImageToolBar"));
    QVERIFY(toolbar != nullptr);

    std::size_t nextWorkerSchedule = 0;
    const auto driveUntilReady = [&]() {
        for (int attempt = 0; attempt < 2'000 && !documentSession->activeImageReady(); ++attempt) {
            kiriview::TestSupport::runOutstandingImageWorkerSchedules(
                workerScheduler, nextWorkerSchedule);
            fixture.window->update();
            static_cast<void>(fixture.window->grabWindow());
            QCoreApplication::processEvents();
            QTest::qWait(1);
        }
        QVERIFY2(documentSession->activeImageReady(),
            qPrintable(imageViewportStateReport(fixture.window)));
    };

    driveUntilReady();
    QVERIFY(imageDocument->requestFitMode(KiriImageDocument::ZoomMode::FitWidth));
    QTRY_COMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::FitWidth);
    QCOMPARE(imageDocument->fitModeSelection(), KiriImageDocument::ZoomMode::FitWidth);
    QTRY_COMPARE(toolbar->property("presentedFitModeSelection").toInt(),
        static_cast<int>(KiriImageDocument::ZoomMode::FitWidth));

    QVERIFY(imageDocument->requestManualZoomPercent(150.0));
    QTRY_COMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::Manual);
    QCOMPARE(imageDocument->fitModeSelection(), KiriImageDocument::ZoomMode::FitWidth);
    QCOMPARE(toolbar->property("presentedFitModeSelection").toInt(),
        static_cast<int>(KiriImageDocument::ZoomMode::FitWidth));

    imageDocument->openNextPage();
    driveUntilReady();
    QCOMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::Manual);
    QCOMPARE(imageDocument->fitModeSelection(), KiriImageDocument::ZoomMode::FitWidth);
    QCOMPARE(toolbar->property("presentedFitModeSelection").toInt(),
        static_cast<int>(KiriImageDocument::ZoomMode::FitWidth));

    openSourceUrl(fixture, missingImagePath);
    for (int attempt = 0;
        attempt < 2'000 && imageDocument->status() != KiriImageDocument::Status::Error; ++attempt) {
        kiriview::TestSupport::runOutstandingImageWorkerSchedules(
            workerScheduler, nextWorkerSchedule);
        fixture.window->update();
        static_cast<void>(fixture.window->grabWindow());
        QCoreApplication::processEvents();
        QTest::qWait(1);
    }
    QCOMPARE(imageDocument->status(), KiriImageDocument::Status::Error);
    QCOMPARE(imageDocument->fitModeSelection(), KiriImageDocument::ZoomMode::FitWidth);
    QTRY_COMPARE(toolbar->property("presentedFitModeSelection").toInt(),
        static_cast<int>(KiriImageDocument::ZoomMode::FitWidth));

    openSourceUrl(fixture, directImagePath);
    QCOMPARE(imageDocument->status(), KiriImageDocument::Status::Loading);
    QCOMPARE(imageDocument->fitModeSelection(), KiriImageDocument::ZoomMode::FitWidth);
    QCOMPARE(toolbar->property("presentedFitModeSelection").toInt(),
        static_cast<int>(KiriImageDocument::ZoomMode::FitWidth));
    driveUntilReady();
    QCOMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::Fit);
    QCOMPARE(imageDocument->fitModeSelection(), KiriImageDocument::ZoomMode::Fit);
    QTRY_COMPARE(toolbar->property("presentedFitModeSelection").toInt(),
        static_cast<int>(KiriImageDocument::ZoomMode::Fit));
}
void TestMainWindowToolBar::siblingContainerNavigationPreservesZoomState()
{
    kiriview::TestSupport::ManualImageWorkerScheduler workerScheduler;
    ScopedToolbarImageWorkerSchedulerOverride workerSchedulerOverride(workerScheduler.scheduler());
    QTemporaryDir booksDirectory;
    QVERIFY(booksDirectory.isValid());
    const QByteArray firstPage = encodedTestPng(Qt::blue);
    const QByteArray secondPage = encodedTestPng(Qt::green);
    QVERIFY(!firstPage.isEmpty());
    QVERIFY(!secondPage.isEmpty());
    for (const QString& archiveName : { QStringLiteral("a.cbz"), QStringLiteral("b.cbz") }) {
        KZip archive(booksDirectory.filePath(archiveName));
        QVERIFY(archive.open(QIODevice::WriteOnly));
        QVERIFY(archive.writeFile(QStringLiteral("01.png"), firstPage));
        QVERIFY(archive.writeFile(QStringLiteral("02.png"), secondPage));
        archive.close();
    }

    MainWindowFixture fixture = createMainWindowFixture(
        QUrl::fromLocalFile(booksDirectory.filePath(QStringLiteral("a.cbz"))));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    KiriImageDocument* imageDocument = documentSession->imageDocument();
    QVERIFY(imageDocument != nullptr);

    std::size_t nextWorkerSchedule = 0;
    const auto driveUntilReady = [&]() {
        for (int attempt = 0; attempt < 2'000 && !documentSession->activeImageReady(); ++attempt) {
            kiriview::TestSupport::runOutstandingImageWorkerSchedules(
                workerScheduler, nextWorkerSchedule);
            fixture.window->update();
            static_cast<void>(fixture.window->grabWindow());
            QCoreApplication::processEvents();
            QTest::qWait(1);
        }
        QVERIFY2(documentSession->activeImageReady(),
            qPrintable(imageViewportStateReport(fixture.window)));
    };

    driveUntilReady();
    QVERIFY(imageDocument->requestFitMode(KiriImageDocument::ZoomMode::FitWidth));
    QTRY_COMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::FitWidth);
    QCOMPARE(imageDocument->fitModeSelection(), KiriImageDocument::ZoomMode::FitWidth);
    QVERIFY(imageDocument->requestManualZoomPercent(150.0));
    QTRY_COMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::Manual);

    imageDocument->openNextContainer();
    driveUntilReady();
    QCOMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::Manual);
    QCOMPARE(imageDocument->fitModeSelection(), KiriImageDocument::ZoomMode::FitWidth);
}

void TestMainWindowToolBar::comicPageReplacementKeepsRightToolbarPresentationStable()
{
    kiriview::TestSupport::ManualImageWorkerScheduler workerScheduler;
    ScopedToolbarImageWorkerSchedulerOverride workerSchedulerOverride(workerScheduler.scheduler());
    QString archivePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createComicBookArchive(&archivePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture(QUrl::fromLocalFile(archivePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);

    std::size_t nextWorkerSchedule = 0;
    for (int attempt = 0; attempt < 2'000 && !documentSession->activeImageReady(); ++attempt) {
        if (nextWorkerSchedule < workerScheduler.scheduleCount()) {
            workerScheduler.runWork(nextWorkerSchedule);
            workerScheduler.finish(nextWorkerSchedule);
            ++nextWorkerSchedule;
        }
        fixture.window->update();
        static_cast<void>(fixture.window->grabWindow());
        QCoreApplication::processEvents();
        QTest::qWait(1);
    }
    QVERIFY2(
        documentSession->activeImageReady(), qPrintable(imageViewportStateReport(fixture.window)));

    QObject* toolbar = findObject(fixture.window, QStringLiteral("mainImageToolBar"));
    QVERIFY(toolbar != nullptr);
    const auto toolbarAction = [toolbar](const char* propertyName) {
        return qvariant_cast<QObject*>(toolbar->property(propertyName));
    };
    const QList<QObject*> presentedActions {
        toolbarAction("rightToLeftToolbarAction"),
        toolbarAction("twoPageToolbarAction"),
        toolbarAction("fitMenuAction"),
        toolbarAction("zoomLevelAction"),
    };
    for (QObject* action : presentedActions) {
        QVERIFY(action != nullptr);
        QVERIFY(action->property("presentationEnabled").toBool());
        QVERIFY(action->property("enabled").toBool());
    }

    QQuickItem* zoomTextInput = findQuickItem(fixture.window, QStringLiteral("zoomTextInput"));
    QVERIFY(zoomTextInput != nullptr);
    const QString readyZoomText = zoomTextInput->property("text").toString();
    QVERIFY(!readyZoomText.isEmpty());
    const QColor readyZoomColor = zoomTextInput->property("color").value<QColor>();
    QVERIFY(toolbar->property("presentedZoomPercentAvailable").toBool());
    QVERIFY(toolbar->property("presentedZoomPercentKnown").toBool());
    QVERIFY(documentSession->imageDocument()->completeAuthoritativeDisplayAvailable());
    QVERIFY(!documentSession->activeImageReplacementFallbackAvailable());

    const QUrl firstPageUrl = documentSession->imageDocument()->displayedUrl();
    documentSession->imageDocument()->openNextPage();

    QCOMPARE(documentSession->imageDocument()->status(), KiriImageDocument::Status::Loading);
    QVERIFY(!documentSession->activeImageReady());
    QVERIFY(documentSession->activeImageReplacementFallbackAvailable());
    fixture.window->update();
    static_cast<void>(fixture.window->grabWindow());
    for (QObject* action : presentedActions) {
        QVERIFY(action->property("presentationEnabled").toBool());
        QVERIFY(!action->property("enabled").toBool());
    }
    QCOMPARE(zoomTextInput->property("text").toString(), readyZoomText);
    QCOMPARE(zoomTextInput->property("color").value<QColor>(), readyZoomColor);

    QVERIFY(!documentSession->activeZoomEditable());
    KiriImageDocument* imageDocument = documentSession->imageDocument();
    const KiriImageDocument::ZoomMode replacementZoomModeBefore = imageDocument->zoomMode();
    const double replacementZoomPercentBefore = imageDocument->zoomPercent();
    QVERIFY(
        !imageDocument->requestViewportPinchUpdate(1.25, QPointF(10.0, 10.0), QPointF(10.0, 10.0)));
    QCOMPARE(imageDocument->status(), KiriImageDocument::Status::Loading);
    QVERIFY(documentSession->activeImageReplacementFallbackAvailable());
    QCOMPARE(imageDocument->zoomMode(), replacementZoomModeBefore);
    QCOMPARE(imageDocument->zoomPercent(), replacementZoomPercentBefore);
    const bool rightToLeftBefore = imageDocument->rightToLeftReadingEnabled();
    const bool twoPageBefore = imageDocument->twoPageModeEnabled();
    const KiriImageDocument::ZoomMode fitModeBefore = imageDocument->fitModeSelection();
    QVERIFY(QMetaObject::invokeMethod(presentedActions.at(0), "trigger", Qt::DirectConnection));
    QVERIFY(QMetaObject::invokeMethod(presentedActions.at(1), "trigger", Qt::DirectConnection));
    invokeWithVariant(
        toolbar, "triggerFitMode", static_cast<int>(KiriImageDocument::ZoomMode::FitWidth));
    QCOMPARE(imageDocument->rightToLeftReadingEnabled(), rightToLeftBefore);
    QCOMPARE(imageDocument->twoPageModeEnabled(), twoPageBefore);
    QCOMPARE(imageDocument->fitModeSelection(), fitModeBefore);

    for (int attempt = 0; attempt < 2'000 && !documentSession->activeImageReady(); ++attempt) {
        if (nextWorkerSchedule < workerScheduler.scheduleCount()) {
            workerScheduler.runWork(nextWorkerSchedule);
            workerScheduler.finish(nextWorkerSchedule);
            ++nextWorkerSchedule;
        }
        fixture.window->update();
        static_cast<void>(fixture.window->grabWindow());
        QCoreApplication::processEvents();
        QTest::qWait(1);
    }

    QVERIFY(documentSession->activeImageReady());
    QVERIFY(documentSession->imageDocument()->displayedUrl() != firstPageUrl);
    for (QObject* action : presentedActions) {
        QVERIFY(action->property("presentationEnabled").toBool());
        QVERIFY(action->property("enabled").toBool());
    }
}

void TestMainWindowToolBar::loadingFeedbackUpdatesZoomControlsAndInfoPanel_data()
{
    QTest::addColumn<bool>("comicBook");
    QTest::newRow("comic book page") << true;
    QTest::newRow("image in folder") << false;
}

void TestMainWindowToolBar::loadingFeedbackUpdatesZoomControlsAndInfoPanel()
{
    QFETCH(bool, comicBook);
    kiriview::TestSupport::ManualImageWorkerScheduler workerScheduler;
    ScopedToolbarImageWorkerSchedulerOverride workerSchedulerOverride(workerScheduler.scheduler());
    QString archivePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createComicBookArchive(&archivePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    QTemporaryDir imageDirectory;
    QVERIFY(imageDirectory.isValid());
    const QString imagePath = imageDirectory.filePath(QStringLiteral("01.png"));
    QVERIFY(writeTestPng(imagePath));
    QVERIFY(writeTestPng(imageDirectory.filePath(QStringLiteral("02.png"))));

    MainWindowFixture fixture
        = createMainWindowFixture(QUrl::fromLocalFile(comicBook ? archivePath : imagePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);

    std::size_t nextWorkerSchedule = 0;
    const auto finishLoading = [&]() {
        for (int attempt = 0; attempt < 2'000 && !documentSession->activeImageReady(); ++attempt) {
            if (nextWorkerSchedule < workerScheduler.scheduleCount()) {
                workerScheduler.runWork(nextWorkerSchedule);
                workerScheduler.finish(nextWorkerSchedule);
                ++nextWorkerSchedule;
            }
            fixture.window->update();
            static_cast<void>(fixture.window->grabWindow());
            QCoreApplication::processEvents();
            QTest::qWait(1);
        }
        return documentSession->activeImageReady();
    };
    QVERIFY2(finishLoading(), qPrintable(imageViewportStateReport(fixture.window)));

    KiriViewApplication* application = findApplication(fixture.window);
    QVERIFY(application != nullptr);
    QAction* infoPanelAction
        = application->actionForId(KiriViewApplication::ViewToggleInfoPanelAction);
    QVERIFY(infoPanelAction != nullptr);
    infoPanelAction->trigger();
    QQuickItem* infoPanel = findQuickItem(fixture.window, QStringLiteral("infoPanel"));
    QVERIFY(infoPanel != nullptr);
    QTRY_VERIFY(infoPanel->isVisible());
    QQuickItem* title = findQuickItem(infoPanel, QStringLiteral("infoPanelTitle"));
    QQuickItem* summary = findQuickItem(infoPanel, QStringLiteral("infoPanelSummary"));
    QQuickItem* copyButton = findQuickItem(infoPanel, QStringLiteral("infoPanelCopyPathButton"));
    QQuickItem* folderButton
        = findQuickItem(infoPanel, QStringLiteral("infoPanelOpenFolderButton"));
    QVERIFY(title != nullptr && summary != nullptr);
    QVERIFY(copyButton != nullptr && folderButton != nullptr);

    QObject* toolbar = findObject(fixture.window, QStringLiteral("mainImageToolBar"));
    QVERIFY(toolbar != nullptr);
    const auto appearanceEnabled = [toolbar](const char* actionProperty) {
        return qvariant_cast<QObject*>(toolbar->property(actionProperty))
            ->property("presentationEnabled")
            .toBool();
    };
    QQuickItem* zoomTextInput = findQuickItem(fixture.window, QStringLiteral("zoomTextInput"));
    QVERIFY(zoomTextInput != nullptr);
    const QString readyZoomText = zoomTextInput->property("text").toString();
    const QColor readyZoomColor = zoomTextInput->property("color").value<QColor>();
    const QString firstTitle = title->property("text").toString();
    const QString firstSummary = summary->property("text").toString();
    QCOMPARE(firstTitle, QStringLiteral("01.png"));

    QTRY_VERIFY(documentSession->activeNavigationKnown());
    const bool readyRightToLeftAppearance = appearanceEnabled("rightToLeftToolbarAction");
    const bool readyTwoPageAppearance = appearanceEnabled("twoPageToolbarAction");

    int unavailableInformationCount = 0;
    connect(documentSession->mediaInformation(), &KiriMediaInformation::changed, this, [&]() {
        if (!documentSession->mediaInformation()->available()) {
            ++unavailableInformationCount;
        }
    });

    documentSession->openNextActiveNavigation();

    QCOMPARE(documentSession->imageDocument()->status(), KiriImageDocument::Status::Loading);
    QVERIFY(title->isVisible());
    QCOMPARE(title->property("text").toString(), firstTitle);
    QCOMPARE(summary->property("text").toString(), firstSummary);
    QVERIFY(copyButton->isEnabled());
    QVERIFY(folderButton->isEnabled());
    QVERIFY(appearanceEnabled("fitMenuAction"));
    QVERIFY(appearanceEnabled("zoomLevelAction"));

    QTRY_COMPARE(title->property("text").toString(), QStringLiteral("02.png"));
    QCOMPARE(documentSession->imageDocument()->status(), KiriImageDocument::Status::Loading);
    QVERIFY(title->isVisible());
    QVERIFY(summary->isVisible());
    QVERIFY(summary->property("text").toString() != firstSummary);
    QVERIFY(!copyButton->isEnabled());
    QVERIFY(!folderButton->isEnabled());
    for (QQuickItem* value :
        visualItemsByObjectName(infoPanel, QStringLiteral("infoPanelMetadataValue"))) {
        QVERIFY(!value->isVisible());
    }
    QVERIFY(!appearanceEnabled("fitMenuAction"));
    QVERIFY(!appearanceEnabled("zoomLevelAction"));
    QVERIFY(!appearanceEnabled("rightToLeftToolbarAction"));
    QVERIFY(!appearanceEnabled("twoPageToolbarAction"));
    QCOMPARE(zoomTextInput->property("text").toString(), readyZoomText);
    QVERIFY(zoomTextInput->property("color").value<QColor>() != readyZoomColor);

    QVERIFY(finishLoading());
    QCOMPARE(title->property("text").toString(), QStringLiteral("02.png"));
    QCOMPARE(summary->property("text").toString(), firstSummary);
    QVERIFY(copyButton->isEnabled());
    QVERIFY(folderButton->isEnabled());
    QVERIFY(appearanceEnabled("fitMenuAction"));
    QVERIFY(appearanceEnabled("zoomLevelAction"));
    QCOMPARE(zoomTextInput->property("color").value<QColor>(), readyZoomColor);
    QCOMPARE(appearanceEnabled("rightToLeftToolbarAction"), readyRightToLeftAppearance);
    QCOMPARE(appearanceEnabled("twoPageToolbarAction"), readyTwoPageAppearance);
    QCOMPARE(unavailableInformationCount, 0);
}

void TestMainWindowToolBar::failedReplacementClearsZoomControlsAndInfoPanel()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString imagePath = directory.filePath(QStringLiteral("01.png"));
    QVERIFY(writeTestPng(imagePath));
    QVERIFY(writeEmptyFile(directory.filePath(QStringLiteral("02.png"))));

    MainWindowFixture fixture = createMainWindowFixture(QUrl::fromLocalFile(imagePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    QObject* toolbar = findObject(fixture.window, QStringLiteral("mainImageToolBar"));
    QVERIFY(toolbar != nullptr);
    QObject* zoomAction = qvariant_cast<QObject*>(toolbar->property("zoomLevelAction"));
    QVERIFY(zoomAction != nullptr);

    QTRY_VERIFY(documentSession->activeImageReady());
    QTRY_VERIFY(documentSession->activeNavigationKnown());
    QVERIFY(zoomAction->property("presentationEnabled").toBool());
    QVERIFY(documentSession->mediaInformation()->available());

    documentSession->openNextActiveNavigation();
    QTRY_COMPARE(documentSession->imageDocument()->status(), KiriImageDocument::Status::Error);

    QVERIFY(!zoomAction->property("presentationEnabled").toBool());
    QVERIFY(!toolbar->property("presentedZoomPercentKnown").toBool());
    QVERIFY(!documentSession->mediaInformation()->available());
    QVERIFY(documentSession->mediaInformation()->loadingTitle().isEmpty());
}

void TestMainWindowToolBar::spreadPageReplacementKeepsRightToolbarPresentationStable()
{
    QString archivePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createPortraitComicBookArchive(&archivePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture(QUrl::fromLocalFile(archivePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    KiriViewApplication* application = findApplication(fixture.window);
    QVERIFY(documentSession != nullptr);
    QVERIFY(application != nullptr);

    const auto renderFrame = [&fixture]() {
        fixture.window->update();
        static_cast<void>(fixture.window->grabWindow());
        QCoreApplication::processEvents();
    };

    QTRY_VERIFY2(
        documentSession->activeImageReady(), qPrintable(imageViewportStateReport(fixture.window)));
    QTRY_COMPARE(documentSession->imageDocument()->currentPageNumber(), 1);

    documentSession->imageDocument()->openNextPage();
    QTRY_VERIFY2(
        documentSession->activeImageReady(), qPrintable(imageViewportStateReport(fixture.window)));
    QTRY_COMPARE(documentSession->imageDocument()->currentPageNumber(), 2);

    documentSession->imageDocument()->requestToggleTwoPageMode();
    QTRY_VERIFY2(documentSession->activeImageReady()
            && documentSession->imageDocument()->secondaryPageVisible()
            && documentSession->imageDocument()->currentPageNumber() == 2
            && documentSession->imageDocument()->currentLastPageNumber() == 3,
        qPrintable(imageViewportStateReport(fixture.window)));
    QTRY_COMPARE(application->imageToolbarPresentationPhase(),
        KiriViewApplication::ImageToolbarPresentationCurrent);

    QObject* toolbar = findObject(fixture.window, QStringLiteral("mainImageToolBar"));
    QVERIFY(toolbar != nullptr);
    const auto toolbarAction = [toolbar](const char* propertyName) {
        return qvariant_cast<QObject*>(toolbar->property(propertyName));
    };
    const QList<QObject*> presentedActions {
        toolbarAction("rightToLeftToolbarAction"),
        toolbarAction("twoPageToolbarAction"),
        toolbarAction("fitMenuAction"),
        toolbarAction("zoomLevelAction"),
    };
    for (QObject* action : presentedActions) {
        QVERIFY(action != nullptr);
        QVERIFY(action->property("presentationEnabled").toBool());
        QVERIFY(action->property("enabled").toBool());
    }
    QObject* twoPageAction = presentedActions.at(1);
    QVERIFY(twoPageAction->property("presentationChecked").toBool());
    QVERIFY(application->imageToolbarCollectionControlsVisible());

    QQuickItem* zoomTextInput = findQuickItem(fixture.window, QStringLiteral("zoomTextInput"));
    QVERIFY(zoomTextInput != nullptr);
    const QString spreadZoomText = zoomTextInput->property("text").toString();
    const qreal spreadZoomPercent = toolbar->property("presentedZoomPercent").toReal();
    QVERIFY(!spreadZoomText.isEmpty());
    QVERIFY(toolbar->property("presentedZoomPercentAvailable").toBool());
    QVERIFY(toolbar->property("presentedZoomPercentKnown").toBool());

    bool observedUnavailablePresentation = false;
    bool observedRightActionPresentationLoss = false;
    bool observedCollectionControlsHidden = false;
    bool observedZoomPresentationChange = false;
    bool observedRetainedPreviousPresentation = false;
    const auto observePresentation = [&]() {
        observedUnavailablePresentation = observedUnavailablePresentation
            || application->imageToolbarPresentationPhase()
                == KiriViewApplication::ImageToolbarPresentationUnavailable;
        observedRetainedPreviousPresentation = observedRetainedPreviousPresentation
            || application->imageToolbarPresentationPhase()
                == KiriViewApplication::ImageToolbarPresentationRetainedPrevious;
        observedRightActionPresentationLoss = observedRightActionPresentationLoss
            || !application->imageToolbarActionAppearanceEnabled(
                KiriViewApplication::ViewToggleRightToLeftReadingAction)
            || !application->imageToolbarActionAppearanceEnabled(
                KiriViewApplication::ViewToggleTwoPageModeAction)
            || !application->imageToolbarActionAppearanceEnabled(KiriViewApplication::ViewFitAction)
            || !application->imageToolbarZoomAppearanceEnabled()
            || std::ranges::any_of(presentedActions,
                [](QObject* action) { return !action->property("presentationEnabled").toBool(); });
        observedCollectionControlsHidden = observedCollectionControlsHidden
            || !application->imageToolbarCollectionControlsVisible();
        observedZoomPresentationChange = observedZoomPresentationChange
            || !toolbar->property("presentedZoomPercentAvailable").toBool()
            || !toolbar->property("presentedZoomPercentKnown").toBool()
            || zoomTextInput->property("text").toString() != spreadZoomText
            || !zoomApproximatelyEqual(
                toolbar->property("presentedZoomPercent").toReal(), spreadZoomPercent);
    };
    const QMetaObject::Connection presentationObservation = QObject::connect(application,
        &KiriViewApplication::actionStateRevisionChanged, application, observePresentation);

    documentSession->imageDocument()->openNextPage();
    observePresentation();
    for (int attempt = 0; attempt < 2'000
        && !(documentSession->activeImageReady()
            && documentSession->imageDocument()->secondaryPageVisible()
            && documentSession->imageDocument()->currentPageNumber() == 4
            && documentSession->imageDocument()->currentLastPageNumber() == 5
            && application->imageToolbarPresentationPhase()
                == KiriViewApplication::ImageToolbarPresentationCurrent);
        ++attempt) {
        renderFrame();
        observePresentation();
        QTest::qWait(1);
    }
    observePresentation();
    QObject::disconnect(presentationObservation);

    QVERIFY2(documentSession->activeImageReady()
            && documentSession->imageDocument()->secondaryPageVisible()
            && documentSession->imageDocument()->currentPageNumber() == 4
            && documentSession->imageDocument()->currentLastPageNumber() == 5,
        qPrintable(imageViewportStateReport(fixture.window)));
    QVERIFY(!documentSession->activeImageReplacementFallbackAvailable());
    QVERIFY(observedRetainedPreviousPresentation);
    QVERIFY(!observedUnavailablePresentation);
    QVERIFY(!observedRightActionPresentationLoss);
    QVERIFY(!observedCollectionControlsHidden);
    QVERIFY(!observedZoomPresentationChange);
    QVERIFY(application->imageToolbarCollectionControlsVisible());
    for (QObject* action : presentedActions) {
        QVERIFY(action->property("presentationEnabled").toBool());
        QVERIFY(action->property("enabled").toBool());
    }
    QVERIFY(twoPageAction->property("presentationChecked").toBool());
}

void TestMainWindowToolBar::dropOpensFirstUrlOnly()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    const QUrl firstUrl = QUrl::fromLocalFile(QStringLiteral("/tmp/kiriview/drop-first.png"));
    const QUrl secondUrl = QUrl::fromLocalFile(QStringLiteral("/tmp/kiriview/drop-second.png"));

    QVariantList urls;
    urls.append(firstUrl);
    urls.append(secondUrl);
    invokeWithVariant(fixture.window, "openDroppedUrls", urls);

    QTRY_COMPARE(documentSession->sourceUrl(), firstUrl);
}

void TestMainWindowToolBar::draggedFilesShowDropIndicator()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    const QPoint center(fixture.window->width() / 2, fixture.window->height() / 2);
    QQuickItem* indicator = findQuickItem(fixture.window, QStringLiteral("dropIndicator"));
    QVERIFY(indicator != nullptr);
    QVERIFY(!effectivelyVisible(indicator));

    QMimeData text;
    text.setText(QStringLiteral("text"));
    QDragEnterEvent textEnter(center, Qt::CopyAction, &text, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(fixture.window, &textEnter);
    QVERIFY(!effectivelyVisible(indicator));
    QDragLeaveEvent textLeave;
    QCoreApplication::sendEvent(fixture.window, &textLeave);

    QMimeData files;
    files.setUrls({ QUrl::fromLocalFile(QStringLiteral("/tmp/kiriview/drop-first.png")) });
    QDragEnterEvent fileEnter(center, Qt::CopyAction, &files, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(fixture.window, &fileEnter);
    QVERIFY(effectivelyVisible(indicator));
    QDragLeaveEvent fileLeave;
    QCoreApplication::sendEvent(fixture.window, &fileLeave);
    QVERIFY(!effectivelyVisible(indicator));
}

void TestMainWindowToolBar::droppingSeveralFilesTellsThatOnlyTheFirstOpens()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    const QPoint center(fixture.window->width() / 2, fixture.window->height() / 2);
    const QUrl firstUrl = QUrl::fromLocalFile(QStringLiteral("/tmp/kiriview/drop-first.png"));
    const QUrl secondUrl = QUrl::fromLocalFile(QStringLiteral("/tmp/kiriview/drop-second.png"));
    const auto drop = [&](const QList<QUrl>& urls) {
        QMimeData files;
        files.setUrls(urls);
        QDragEnterEvent enter(center, Qt::CopyAction, &files, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(fixture.window, &enter);
        QDropEvent event(center, Qt::CopyAction, &files, Qt::LeftButton, Qt::NoModifier);
        QCoreApplication::sendEvent(fixture.window, &event);
    };

    drop({ secondUrl });
    QTRY_COMPARE(documentSession->sourceUrl(), secondUrl);
    QVERIFY(!fixture.windowShell->notificationActive());

    drop({ firstUrl, secondUrl });
    QTRY_COMPARE(documentSession->sourceUrl(), firstUrl);
    QTRY_VERIFY(fixture.windowShell->notificationActive());
    QVERIFY(fixture.windowShell->notificationMessage().contains(QLatin1Char('2')));
    QVERIFY(!effectivelyVisible(findQuickItem(fixture.window, QStringLiteral("dropIndicator"))));
}

void TestMainWindowToolBar::fileDialogUsesSingleSelectionMode()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    QObject* fileDialog = findObject(fixture.window, QStringLiteral("openFileDialog"));
    QVERIFY(fileDialog != nullptr);

    const int propertyIndex = fileDialog->metaObject()->indexOfProperty("fileMode");
    QVERIFY(propertyIndex >= 0);
    const QMetaProperty fileModeProperty = fileDialog->metaObject()->property(propertyIndex);
    const QMetaEnum fileModeEnum = fileModeProperty.enumerator();
    QVERIFY(fileModeEnum.isValid());

    bool ok = false;
    const int openFileMode = fileModeEnum.keyToValue("OpenFile", &ok);
    QVERIFY(ok);
    QCOMPARE(fileDialog->property("fileMode").toInt(), openFileMode);
}

void TestMainWindowToolBar::directImageShowsMediaPositionAfterSiblingListing()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    openSourceUrl(fixture, imageSourcePath);

    compareToolbarPageReadout(fixture, QStringLiteral("3"), QStringLiteral("3"), true);
}

void TestMainWindowToolBar::goToPageShortcutFocusesPageNumberInput()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    openSourceUrl(fixture, imageSourcePath);
    compareToolbarPageReadout(fixture, QStringLiteral("3"), QStringLiteral("3"), true);

    QQuickItem* pageNumberField = findQuickItem(fixture.window, QStringLiteral("pageNumberField"));
    QVERIFY(pageNumberField != nullptr);
    QVERIFY(!pageNumberField->hasActiveFocus());

    QTest::keyClick(fixture.window, Qt::Key_G, Qt::ControlModifier);

    QTRY_VERIFY(pageNumberField->hasActiveFocus());
    QCOMPARE(pageNumberField->property("selectedText").toString(), QStringLiteral("3"));
}

void TestMainWindowToolBar::zoomShortcutFocusesZoomInput()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    openSourceUrl(fixture, imageSourcePath);

    QQuickItem* zoomTextInput = findQuickItem(fixture.window, QStringLiteral("zoomTextInput"));
    QVERIFY(zoomTextInput != nullptr);
    QTRY_VERIFY(zoomTextInput->isEnabled());
    QVERIFY(!zoomTextInput->hasActiveFocus());

    QTest::keyClick(fixture.window, Qt::Key_Y, Qt::ControlModifier);

    QTRY_VERIFY(zoomTextInput->hasActiveFocus());
    QCOMPARE(zoomTextInput->property("selectedText").toString(),
        zoomTextInput->property("text").toString());
}

void TestMainWindowToolBar::zoomInputAppliesOnlyEditedValue_data()
{
    QTest::addColumn<int>("leaveKey");

    QTest::newRow("tab") << int(Qt::Key_Tab);
    QTest::newRow("return") << int(Qt::Key_Return);
}

void TestMainWindowToolBar::zoomInputAppliesOnlyEditedValue()
{
    QFETCH(int, leaveKey);

    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    openSourceUrl(fixture, imageSourcePath);

    QQuickItem* zoomTextInput = findQuickItem(fixture.window, QStringLiteral("zoomTextInput"));
    QVERIFY(zoomTextInput != nullptr);
    QTRY_VERIFY(zoomTextInput->isEnabled());
    KiriImageDocument* document = findDocumentSession(fixture.window)->imageDocument();
    const auto text = [zoomTextInput] { return zoomTextInput->property("text").toString(); };
    const auto percentText
        = [document] { return QString::number(std::lround(document->zoomPercent())); };
    const auto focusInput = [&] {
        QTest::keyClick(fixture.window, Qt::Key_Y, Qt::ControlModifier);
        return zoomTextInput->hasActiveFocus();
    };
    const auto leaveInput = [&] {
        QTest::keyClick(fixture.window, Qt::Key(leaveKey));
        return !zoomTextInput->hasActiveFocus();
    };

    QCOMPARE(document->zoomMode(), KiriImageDocument::ZoomMode::Fit);
    const qreal fitPercent = document->zoomPercent();
    QVERIFY(focusInput());
    QVERIFY(leaveInput());
    QCOMPARE(document->zoomMode(), KiriImageDocument::ZoomMode::Fit);
    QCOMPARE(document->zoomPercent(), fitPercent);

    QVERIFY(focusInput());
    QTest::keyClick(fixture.window, Qt::Key_5);
    QTest::keyClick(fixture.window, Qt::Key_0);
    QVERIFY(leaveInput());
    QCOMPARE(document->zoomMode(), KiriImageDocument::ZoomMode::Manual);
    QCOMPARE(document->zoomPercent(), 50.0);

    QVERIFY(focusInput());
    QTest::keyClick(fixture.window, Qt::Key_Up);
    const qreal steppedPercent = document->zoomPercent();
    QVERIFY(steppedPercent > 50.0);
    QCOMPARE(text(), percentText());
    QVERIFY(leaveInput());
    QCOMPARE(document->zoomPercent(), steppedPercent);

    QVERIFY(focusInput());
    QTest::keyClick(fixture.window, Qt::Key_8);
    QTest::keyClick(fixture.window, Qt::Key_0);
    QTest::keyClick(fixture.window, Qt::Key_Up);
    QVERIFY(document->zoomPercent() > 80.0);
    QCOMPARE(text(), percentText());

    QVERIFY(focusInput());
    QTest::keyClick(fixture.window, Qt::Key_Backspace);
    QCOMPARE(text(), QString());
    QVERIFY(leaveInput());
    QCOMPARE(text().trimmed(), percentText());
}

void TestMainWindowToolBar::pageNumberInputAppliesOnlyEditedValue()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory
        = createDirectoryCollection(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    openSourceUrl(fixture, sourcePath);
    KiriDocumentSession* session = findDocumentSession(fixture.window);
    QTRY_VERIFY(session->activeNavigationEditable());
    QTRY_COMPARE(session->activeNavigationCurrentNumber(), 1);
    QQuickItem* pageNumberField = findQuickItem(fixture.window, QStringLiteral("pageNumberField"));
    QVERIFY(pageNumberField != nullptr);
    const auto text = [pageNumberField] { return pageNumberField->property("text").toString(); };
    const auto focusInput = [&] {
        QTest::keyClick(fixture.window, Qt::Key_G, Qt::ControlModifier);
        return QTest::qWaitFor([&] { return pageNumberField->hasActiveFocus(); });
    };

    QVERIFY(focusInput());
    session->openActiveNavigationAtNumber(3);
    QTRY_COMPARE(session->activeNavigationCurrentNumber(), 3);
    QCOMPARE(text(), QStringLiteral("3"));
    QTest::keyClick(fixture.window, Qt::Key_Tab);
    QVERIFY(!pageNumberField->hasActiveFocus());
    QCOMPARE(session->activeNavigationCurrentNumber(), 3);

    QVERIFY(focusInput());
    QTest::keyClick(fixture.window, Qt::Key_Backspace);
    QCOMPARE(text(), QString());
    QTest::keyClick(fixture.window, Qt::Key_Tab);
    QVERIFY(!pageNumberField->hasActiveFocus());
    QCOMPARE(text(), QStringLiteral("3"));

    QVERIFY(focusInput());
    QTest::keyClick(fixture.window, Qt::Key_2);
    QTest::keyClick(fixture.window, Qt::Key_Tab);
    QTRY_COMPARE(session->activeNavigationCurrentNumber(), 2);
}

void TestMainWindowToolBar::choosingTheCurrentFitModeKeepsItChecked()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    openSourceUrl(fixture, imageSourcePath);

    QAction* fitAction = fixture.application->actionForId(KiriViewApplication::ViewFitAction);
    QVERIFY(fitAction != nullptr);
    QTRY_VERIFY(fitAction->isEnabled());
    QVERIFY(fitAction->isChecked());
    fitAction->trigger();
    QVERIFY(fitAction->isChecked());

    QQuickItem* fitButton = findQuickItem(fixture.window, QStringLiteral("fitModeMenuButton"));
    QVERIFY(fitButton != nullptr);
    clickItem(fixture.window, fitButton, Qt::LeftButton);
    const auto menuItem = [&fixture](const QString& objectName) {
        const QList<QQuickItem*> items = visibleItemsByObjectName(fixture.window, objectName);
        return items.isEmpty() ? nullptr : items.first();
    };
    const auto fitItem = [&menuItem] { return menuItem(QStringLiteral("fitToWindowMenuItem")); };
    QTRY_VERIFY(fitItem() != nullptr);
    QTRY_VERIFY(menuItem(QStringLiteral("fitWidthMenuItem"))->y() >= fitItem()->height());
    QVERIFY(fitItem()->property("checked").toBool());
    clickItem(fixture.window, fitItem(), Qt::LeftButton);
    QTRY_VERIFY(fitItem() == nullptr);

    clickItem(fixture.window, fitButton, Qt::LeftButton);
    QTRY_VERIFY(fitItem() != nullptr);
    QVERIFY(fitItem()->property("checked").toBool());
}

void TestMainWindowToolBar::fullscreenZoomShortcutRevealsToolbarAndFocusesInput()
{
    kiriview::TestSupport::ManualTimerScheduler timerScheduler;
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture(QUrl(), timerScheduler.scheduler());
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    openSourceUrl(fixture, imageSourcePath);

    QQuickItem* toolbar = findQuickItem(fixture.window, QStringLiteral("mainImageToolBar"));
    QQuickItem* zoomTextInput = findQuickItem(fixture.window, QStringLiteral("zoomTextInput"));
    QVERIFY(toolbar != nullptr);
    QVERIFY(zoomTextInput != nullptr);
    QTRY_VERIFY(zoomTextInput->isEnabled());

    fixture.window->setVisibility(QWindow::FullScreen);
    QTRY_COMPARE(fixture.window->visibility(), QWindow::FullScreen);
    QTRY_VERIFY(fixture.windowShell->fullscreen());
    QVERIFY(fixture.windowShell->toolbarRevealed());
    moveMouse(fixture.window, QPoint(fixture.window->width() / 2, fixture.window->height() / 2));
    fixture.windowShell->reportToolbarInteractionActive(false);
    fixture.windowShell->reportPointerMoved(false);
    QVERIFY(timerScheduler.timerCount() > 0);
    {
        kiriview::TestSupport::ManualRuntimeTimer& toolbarHideTimer
            = timerScheduler.timerAt(timerScheduler.timerCount() - 1);
        QVERIFY(toolbarHideTimer.active());
        toolbarHideTimer.fire();
    }
    QTRY_VERIFY(!fixture.windowShell->toolbarRevealed());
    QVERIFY(!toolbar->isVisible());

    QTest::keyClick(fixture.window, Qt::Key_Y, Qt::ControlModifier);

    QTRY_VERIFY(fixture.windowShell->toolbarRevealed());
    QTRY_VERIFY(toolbar->isVisible());
    QTRY_VERIFY(zoomTextInput->hasActiveFocus());
    QCOMPARE(zoomTextInput->property("selectedText").toString(),
        zoomTextInput->property("text").toString());
}

void TestMainWindowToolBar::directoryImageDocumentShowsPagePosition()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory
        = createDirectoryCollection(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    openSourceUrl(fixture, sourcePath);

    compareToolbarPageReadout(fixture, QStringLiteral("1"), QStringLiteral("3"), true);
}

void TestMainWindowToolBar::pageNumberWheelNavigatesSemantically()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory
        = createDirectoryCollection(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    openSourceUrl(fixture, sourcePath);
    compareToolbarPageReadout(fixture, QStringLiteral("1"), QStringLiteral("3"), true);

    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QQuickItem* pageNumberField = findQuickItem(fixture.window, QStringLiteral("pageNumberField"));
    QVERIFY(documentSession != nullptr);
    QVERIFY(pageNumberField != nullptr);

    wheelItem(fixture.window, pageNumberField, -120);
    QTRY_COMPARE(documentSession->activeNavigationCurrentNumber(), 2);
    QTRY_COMPARE(pageNumberField->property("text").toString(), QStringLiteral("2"));
    QTRY_VERIFY(documentSession->activeImageReady());

    wheelItem(fixture.window, pageNumberField, 120);
    QTRY_COMPARE(documentSession->activeNavigationCurrentNumber(), 1);
    QTRY_COMPARE(pageNumberField->property("text").toString(), QStringLiteral("1"));
    QTRY_VERIFY(documentSession->activeImageReady());

    wheelItem(fixture.window, pageNumberField, 120);
    QCOMPARE(documentSession->activeNavigationCurrentNumber(), 1);
}

void TestMainWindowToolBar::mediaViewportHostLoadsOnlyActiveDelegate()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    QVERIFY(findQuickItem(fixture.window, QStringLiteral("mediaViewportSlot")) != nullptr);
    QVERIFY(findQuickItem(fixture.window, QStringLiteral("imageViewport")) == nullptr);
    QVERIFY(findQuickItem(fixture.window, QStringLiteral("videoViewport")) == nullptr);

    openSourceUrl(fixture, imageSourcePath);
    QTRY_VERIFY(findQuickItem(fixture.window, QStringLiteral("imageViewport")) != nullptr);
    QVERIFY(findQuickItem(fixture.window, QStringLiteral("videoViewport")) == nullptr);

    openSourceUrl(fixture, videoSourcePath);
    QTRY_VERIFY(findQuickItem(fixture.window, QStringLiteral("videoViewport")) != nullptr);
    QTRY_VERIFY(findQuickItem(fixture.window, QStringLiteral("imageViewport")) == nullptr);

    openSourceUrl(fixture, imageSourcePath);
    QTRY_VERIFY(findQuickItem(fixture.window, QStringLiteral("imageViewport")) != nullptr);
    QTRY_VERIFY(findQuickItem(fixture.window, QStringLiteral("videoViewport")) == nullptr);
}

void TestMainWindowToolBar::viewerMessagesAreLegibleInEveryColorScheme_data()
{
    QTest::addColumn<QColor>("background");
    QTest::addColumn<QColor>("text");

    QTest::newRow("light") << QColor(0xff, 0xff, 0xff) << QColor(0x23, 0x26, 0x29);
    QTest::newRow("dark") << QColor(0x1b, 0x1e, 0x20) << QColor(0xfc, 0xfc, 0xfc);
}

void TestMainWindowToolBar::viewerMessagesAreLegibleInEveryColorScheme()
{
    QFETCH(QColor, background);
    QFETCH(QColor, text);

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QPalette previousPalette = QGuiApplication::palette();
    const QVariant previousColorScheme = qApp->property("KDE_COLOR_SCHEME_PATH");
    const auto restoreColors = qScopeGuard([&]() {
        qApp->setProperty("KDE_COLOR_SCHEME_PATH", previousColorScheme);
        QGuiApplication::setPalette(previousPalette);
    });
    QVERIFY(applyColorScheme(directory.filePath(QStringLiteral("test.colors")), background, text));

    const QString brokenImagePath = directory.filePath(QStringLiteral("broken.png"));
    const QString brokenVideoPath = directory.filePath(QStringLiteral("broken.mp4"));
    QVERIFY(writeEmptyFile(brokenImagePath));
    QVERIFY(writeEmptyFile(brokenVideoPath));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QQuickItem* viewport = findQuickItem(fixture.window, QStringLiteral("mediaViewportSlot"));
    QVERIFY(viewport != nullptr);
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);

    QTRY_COMPARE(illegibleTextReport(*fixture.window, *viewport), QString());

    openSourceUrl(fixture, brokenImagePath);
    QTRY_COMPARE(documentSession->imageDocument()->status(), KiriImageDocument::Status::Error);
    QTRY_COMPARE(illegibleTextReport(*fixture.window, *viewport), QString());

    openSourceUrl(fixture, brokenVideoPath);
    QTRY_COMPARE(documentSession->videoDocument()->status(), KiriVideoDocument::Status::Error);
    QTRY_COMPARE(illegibleTextReport(*fixture.window, *viewport), QString());
}

void TestMainWindowToolBar::panelActionsToggleResizablePanels()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));

    KiriViewApplication* application = findApplication(fixture.window);
    QVERIFY(application != nullptr);
    QAction* infoPanelAction
        = application->actionForId(KiriViewApplication::ViewToggleInfoPanelAction);
    QAction* thumbnailPanelAction
        = application->actionForId(KiriViewApplication::ViewToggleThumbnailPanelAction);
    QVERIFY(infoPanelAction != nullptr);
    QVERIFY(thumbnailPanelAction != nullptr);

    QQuickItem* contentSplitView
        = findQuickItem(fixture.window, QStringLiteral("contentSplitView"));
    QQuickItem* mediaPanelSplitView
        = findQuickItem(fixture.window, QStringLiteral("mediaPanelSplitView"));
    QQuickItem* infoPanel = findQuickItem(fixture.window, QStringLiteral("infoPanel"));
    QQuickItem* infoPanelOverlay
        = findQuickItem(fixture.window, QStringLiteral("infoPanelOverlayContent"));
    QQuickItem* thumbnailPanel = findQuickItem(fixture.window, QStringLiteral("thumbnailPanel"));
    QVERIFY(contentSplitView != nullptr);
    QVERIFY(mediaPanelSplitView != nullptr);
    QVERIFY(infoPanel != nullptr);
    QVERIFY(infoPanelOverlay != nullptr);
    QVERIFY(thumbnailPanel != nullptr);
    QVERIFY(!infoPanel->isVisible());
    QVERIFY(!infoPanelOverlay->isVisible());
    QVERIFY(!thumbnailPanel->isVisible());

    infoPanelAction->trigger();
    QTRY_VERIFY(infoPanel->isVisible());
    QVERIFY(!infoPanelOverlay->isVisible());
    QVERIFY(!thumbnailPanel->isVisible());
    QVERIFY(infoPanel->width() > 0);
    QVERIFY(infoPanel->width() >= 16 * 16);
    QVERIFY(infoPanel->width() <= 20 * 32);
    QTRY_VERIFY(qAbs(infoPanel->height() - contentSplitView->height()) <= 1.0);

    thumbnailPanelAction->trigger();
    QTRY_VERIFY(thumbnailPanel->isVisible());
    QVERIFY(thumbnailPanel->height() > 0);
    QVERIFY(thumbnailPanel->width() <= mediaPanelSplitView->width());

    fixture.window->setVisibility(QWindow::FullScreen);
    QTRY_COMPARE(fixture.window->visibility(), QWindow::FullScreen);
    QTRY_VERIFY(infoPanel->isVisible());
    QTRY_VERIFY(thumbnailPanel->isVisible());

    infoPanelAction->trigger();
    thumbnailPanelAction->trigger();
    QTRY_VERIFY(!infoPanel->isVisible());
    QTRY_VERIFY(!infoPanelOverlay->isVisible());
    QTRY_VERIFY(!thumbnailPanel->isVisible());
}

void TestMainWindowToolBar::infoPanelAdvancedMetadataSectionFoldsRows()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString imagePath = directory.filePath(QStringLiteral("metadata.jpg"));
    QVERIFY(writeAdvancedMetadataJpeg(imagePath));

    MainWindowFixture fixture = createMainWindowFixture(QUrl::fromLocalFile(imagePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));

    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    QTRY_VERIFY(documentSession->activeImageReady());
    QTRY_VERIFY(documentSession->mediaInformation()->hasAdvancedSection());
    QTRY_COMPARE(documentSession->mediaInformation()->advancedRows()->rowCount(), 1);

    KiriViewApplication* application = findApplication(fixture.window);
    QVERIFY(application != nullptr);
    QAction* infoPanelAction
        = application->actionForId(KiriViewApplication::ViewToggleInfoPanelAction);
    QVERIFY(infoPanelAction != nullptr);
    infoPanelAction->trigger();

    QQuickItem* infoPanel = findQuickItem(fixture.window, QStringLiteral("infoPanel"));
    QVERIFY(infoPanel != nullptr);
    QTRY_VERIFY(infoPanel->isVisible());

    QTRY_COMPARE(visibleItemsByText(infoPanel, QStringLiteral("Advanced Metadata")).size(), 1);
    QCOMPARE(visibleItemsByText(infoPanel, QStringLiteral("Kiri Tester")).size(), 0);

    QQuickItem* toggleButton
        = visibleItemsByObjectName(infoPanel, QStringLiteral("infoPanelSectionToggleButton"))
              .value(0);
    QVERIFY(toggleButton != nullptr);
    const auto toggleName = [toggleButton]() {
        return QAccessible::queryAccessibleInterface(toggleButton)->text(QAccessible::Name);
    };
    const QString collapsedName = toggleName();
    QVERIFY(collapsedName.contains(QStringLiteral("Advanced Metadata")));

    clickItem(fixture.window, toggleButton, Qt::LeftButton);
    QTRY_COMPARE(visibleItemsByText(infoPanel, QStringLiteral("Kiri Tester")).size(), 1);
    QVERIFY(toggleName().contains(QStringLiteral("Advanced Metadata")));
    QVERIFY(toggleName() != collapsedName);

    clickItem(fixture.window, toggleButton, Qt::LeftButton);
    QTRY_COMPARE(visibleItemsByText(infoPanel, QStringLiteral("Kiri Tester")).size(), 0);
}

void TestMainWindowToolBar::infoPanelUsesFixedWidthFontForFileAndValues()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString imagePath = directory.filePath(QStringLiteral("fixed-width-info.png"));
    QVERIFY(writeTestPng(imagePath));

    MainWindowFixture fixture = createMainWindowFixture(QUrl::fromLocalFile(imagePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));

    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    QTRY_VERIFY(documentSession->mediaInformation()->available());

    KiriViewApplication* application = findApplication(fixture.window);
    QVERIFY(application != nullptr);
    QAction* infoPanelAction
        = application->actionForId(KiriViewApplication::ViewToggleInfoPanelAction);
    QVERIFY(infoPanelAction != nullptr);
    infoPanelAction->trigger();

    QQuickItem* infoPanel = findQuickItem(fixture.window, QStringLiteral("infoPanel"));
    QVERIFY(infoPanel != nullptr);
    QTRY_VERIFY(infoPanel->isVisible());

    const QString fixedWidthFamily = infoPanel->property("fixedWidthFontFamily").toString();
    QVERIFY(!fixedWidthFamily.isEmpty());

    QQuickItem* title = findQuickItem(infoPanel, QStringLiteral("infoPanelTitle"));
    QQuickItem* summary = findQuickItem(infoPanel, QStringLiteral("infoPanelSummary"));
    QVERIFY(title != nullptr);
    QVERIFY(summary != nullptr);
    QCOMPARE(fontFamily(title), fixedWidthFamily);
    QCOMPARE(fontFamily(summary), fixedWidthFamily);

    QList<QQuickItem*> valueLabels;
    QTRY_VERIFY(!(
        valueLabels = visualItemsByObjectName(infoPanel, QStringLiteral("infoPanelMetadataValue")))
            .isEmpty());
    for (QQuickItem* valueLabel : valueLabels) {
        QCOMPARE(fontFamily(valueLabel), fixedWidthFamily);
    }
}

void TestMainWindowToolBar::infoPanelTooltipShowsMarkupInFileNameLiterally()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString fileName
        = QStringLiteral("a & <u>") + QString(100, QLatin1Char('b')) + QStringLiteral(".png");
    const QString imagePath = directory.filePath(fileName);
    QVERIFY(writeTestPng(imagePath));

    MainWindowFixture fixture = createMainWindowFixture(QUrl::fromLocalFile(imagePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    QTRY_VERIFY(findDocumentSession(fixture.window)->mediaInformation()->available());
    findApplication(fixture.window)
        ->actionForId(KiriViewApplication::ViewToggleInfoPanelAction)
        ->trigger();

    QList<QQuickItem*> titles;
    QTRY_COMPARE(
        (titles = visibleItemsByObjectName(fixture.window, QStringLiteral("infoPanelTitle")))
            .size(),
        1);
    const QQuickItem* title = titles.constFirst();
    QTRY_VERIFY(title->property("truncated").toBool());
    QTRY_VERIFY(title->mapToScene(QPointF()).x() > fixture.window->width() / 2.0);
    const QPoint titleCenter = title->mapToScene(title->boundingRect().center()).toPoint();
    moveMouse(fixture.window, titleCenter);
    moveMouse(fixture.window, titleCenter + QPoint(1, 0));

    const auto shownTexts = [&fixture]() {
        QStringList texts;
        QList<QQuickItem*> items;
        appendVisibleTextItems(fixture.window->contentItem(), &items);
        for (const QQuickItem* item : std::as_const(items)) {
            const QString text = item->property("text").toString();
            const bool rich
                = item->property("textFormat").toInt() == Qt::AutoText && Qt::mightBeRichText(text);
            texts.append(rich ? QTextDocumentFragment::fromHtml(text).toPlainText() : text);
        }
        return texts;
    };
    QTRY_COMPARE(shownTexts().count(fileName), 2);
}

void TestMainWindowToolBar::infoPanelOverlayDrawerKeepsKeyboardFocus()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(520, 720));
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));
    openSourceUrl(fixture, imageSourcePath);
    QTRY_VERIFY(findDocumentSession(fixture.window)->activeImageReady());

    QObject* drawer = findObject(fixture.window, QStringLiteral("infoPanelOverlayDrawer"));
    QQuickItem* panel = findQuickItem(fixture.window, QStringLiteral("infoPanelOverlayContent"));
    QVERIFY(drawer != nullptr);
    QVERIFY(panel != nullptr);
    const QQuickItem* focusBeforeOpening = fixture.window->activeFocusItem();

    QTest::keyClick(fixture.window, Qt::Key_I);
    QTRY_VERIFY(drawer->property("opened").toBool());
    QSet<QString> focusedNames;
    for (const auto modifiers :
        { Qt::KeyboardModifiers(), Qt::KeyboardModifiers(Qt::ShiftModifier) }) {
        for (int step = 0; step < 6; ++step) {
            QTest::keyClick(fixture.window, Qt::Key_Tab, modifiers);
            const QQuickItem* focusedItem = fixture.window->activeFocusItem();
            QVERIFY(focusedItem != nullptr);
            QVERIFY2(panel->isAncestorOf(focusedItem), qPrintable(focusedItem->objectName()));
            focusedNames.insert(focusedItem->objectName());
        }
    }
    QVERIFY(focusedNames.contains(QStringLiteral("infoPanelCloseButton")));
    QVERIFY(focusedNames.contains(QStringLiteral("infoPanelCopyPathButton")));

    QTest::keyClick(fixture.window, Qt::Key_Escape);
    QTRY_VERIFY(!drawer->property("visible").toBool());
    QCOMPARE(fixture.window->activeFocusItem(), focusBeforeOpening);

    QTest::keyClick(fixture.window, Qt::Key_I);
    QTRY_VERIFY(drawer->property("opened").toBool());
    QTest::keyClick(fixture.window, Qt::Key_I);
    QTRY_VERIFY(!drawer->property("visible").toBool());
}

void TestMainWindowToolBar::infoPanelUsesOverlayDrawerOnNarrowWindows()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(520, 420));

    KiriViewApplication* application = findApplication(fixture.window);
    QVERIFY(application != nullptr);
    QAction* infoPanelAction
        = application->actionForId(KiriViewApplication::ViewToggleInfoPanelAction);
    QVERIFY(infoPanelAction != nullptr);

    QQuickItem* mediaViewportSlot
        = findQuickItem(fixture.window, QStringLiteral("mediaViewportSlot"));
    QQuickItem* inlineInfoPanel = findQuickItem(fixture.window, QStringLiteral("infoPanel"));
    QQuickItem* overlayInfoPanel
        = findQuickItem(fixture.window, QStringLiteral("infoPanelOverlayContent"));
    QObject* overlayDrawer = findObject(fixture.window, QStringLiteral("infoPanelOverlayDrawer"));
    QVERIFY(mediaViewportSlot != nullptr);
    QVERIFY(inlineInfoPanel != nullptr);
    QVERIFY(overlayInfoPanel != nullptr);
    QVERIFY(overlayDrawer != nullptr);
    const qreal viewportWidthBeforeOpen = mediaViewportSlot->width();

    infoPanelAction->trigger();

    QTRY_VERIFY(!inlineInfoPanel->isVisible());
    QTRY_VERIFY(overlayInfoPanel->isVisible());
    QVERIFY(overlayDrawer->property("drawerOpen").toBool());
    QVERIFY(qAbs(mediaViewportSlot->width() - viewportWidthBeforeOpen) <= 1.0);

    const QList<QQuickItem*> closeButtons
        = visibleItemsByObjectName(fixture.window, QStringLiteral("infoPanelCloseButton"));
    QCOMPARE(closeButtons.size(), 1);
    QTRY_VERIFY(itemCenter(closeButtons.constFirst()).x() < fixture.window->width());
    clickItem(fixture.window, closeButtons.constFirst(), Qt::LeftButton);
    QTRY_VERIFY(!overlayInfoPanel->isVisible());
    QVERIFY(!overlayDrawer->property("drawerOpen").toBool());
}

void TestMainWindowToolBar::escapeClosesInfoPanelBeforeLeavingFullscreen()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));

    KiriViewApplication* application = findApplication(fixture.window);
    QVERIFY(application != nullptr);
    QAction* infoPanelAction
        = application->actionForId(KiriViewApplication::ViewToggleInfoPanelAction);
    QVERIFY(infoPanelAction != nullptr);

    fixture.window->setVisibility(QWindow::FullScreen);
    QTRY_COMPARE(fixture.window->visibility(), QWindow::FullScreen);

    QQuickItem* infoPanel = findQuickItem(fixture.window, QStringLiteral("infoPanel"));
    QVERIFY(infoPanel != nullptr);
    infoPanelAction->trigger();
    QTRY_VERIFY(infoPanel->isVisible());

    QTest::keyClick(fixture.window, Qt::Key_Escape);
    QTRY_VERIFY(!infoPanel->isVisible());
    QCOMPARE(fixture.window->visibility(), QWindow::FullScreen);

    QTest::keyClick(fixture.window, Qt::Key_Escape);
    QTRY_COMPARE(fixture.window->visibility(), QWindow::Windowed);
}

void TestMainWindowToolBar::panelShortcutsToggleResizablePanels()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));

    openSourceUrl(fixture, imageSourcePath);
    QTRY_VERIFY(findQuickItem(fixture.window, QStringLiteral("imageViewport")) != nullptr);

    QQuickItem* infoPanel = findQuickItem(fixture.window, QStringLiteral("infoPanel"));
    QQuickItem* thumbnailPanel = findQuickItem(fixture.window, QStringLiteral("thumbnailPanel"));
    QVERIFY(infoPanel != nullptr);
    QVERIFY(thumbnailPanel != nullptr);
    QVERIFY(!infoPanel->isVisible());
    QVERIFY(!thumbnailPanel->isVisible());

    QTest::keyClick(fixture.window, Qt::Key_I, Qt::ControlModifier);
    QCoreApplication::processEvents();
    QVERIFY(!infoPanel->isVisible());

    QTest::keyClick(fixture.window, Qt::Key_T, Qt::ControlModifier);
    QCoreApplication::processEvents();
    QVERIFY(!thumbnailPanel->isVisible());

    QTest::keyClick(fixture.window, Qt::Key_I);
    QTRY_VERIFY(infoPanel->isVisible());

    QTest::keyClick(fixture.window, Qt::Key_T);
    QTRY_VERIFY(thumbnailPanel->isVisible());

    QTest::keyClick(fixture.window, Qt::Key_I);
    QTRY_VERIFY(!infoPanel->isVisible());

    QTest::keyClick(fixture.window, Qt::Key_T);
    QTRY_VERIFY(!thumbnailPanel->isVisible());
}

void TestMainWindowToolBar::commandFixedShortcutsUseApplicationActions()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    KiriViewApplication* application = findApplication(fixture.window);
    QQuickItem* toolbar = findQuickItem(fixture.window, QStringLiteral("mainImageToolBar"));
    QVERIFY(application != nullptr);
    QVERIFY(toolbar != nullptr);

    QAction* showMenubarAction
        = application->actionForId(KiriViewApplication::OptionsShowMenubarAction);
    QAction* openApplicationMenuAction
        = application->actionForId(KiriViewApplication::OpenApplicationMenuAction);
    QVERIFY(showMenubarAction != nullptr);
    QVERIFY(openApplicationMenuAction != nullptr);
    QSignalSpy showMenubarSpy(showMenubarAction, &QAction::triggered);
    QSignalSpy openApplicationMenuSpy(openApplicationMenuAction, &QAction::triggered);

    QCOMPARE(application->menuPresentation(), KiriViewApplication::HamburgerMenu);
    QVERIFY(!invokeBool(toolbar, "applicationMenuOpen"));

    QTest::keyClick(fixture.window, Qt::Key_M);
    QCoreApplication::processEvents();
    QCOMPARE(showMenubarSpy.size(), 0);
    QCOMPARE(application->menuPresentation(), KiriViewApplication::HamburgerMenu);

    QTest::keyClick(fixture.window, Qt::Key_M, Qt::ControlModifier);
    QTRY_COMPARE(showMenubarSpy.size(), 1);
    QCOMPARE(application->menuPresentation(), KiriViewApplication::MenuBar);

    QTest::keyClick(fixture.window, Qt::Key_F10);
    QCoreApplication::processEvents();
    QCOMPARE(openApplicationMenuSpy.size(), 0);
    QVERIFY(!invokeBool(toolbar, "applicationMenuOpen"));

    QTest::keyClick(fixture.window, Qt::Key_M, Qt::ControlModifier);
    QTRY_COMPARE(showMenubarSpy.size(), 2);
    QCOMPARE(application->menuPresentation(), KiriViewApplication::HamburgerMenu);

    QTest::keyClick(fixture.window, Qt::Key_F10);
    QTRY_COMPARE(openApplicationMenuSpy.size(), 1);
    QTRY_VERIFY(invokeBool(toolbar, "applicationMenuOpen"));
}

void TestMainWindowToolBar::configureShortcutActionOpensApplicationOwnedDialog()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    QObject* dialog = fixture.window->findChild<QObject*>(
        QStringLiteral("shortcutConfigurationDialog"), Qt::FindChildrenRecursively);
    QVERIFY(dialog != nullptr);
    QVERIFY(!popupOpen(dialog));

    QAction* configureAction
        = fixture.application->actionForId(KiriViewApplication::OptionsConfigureKeybindingAction);
    QVERIFY(configureAction != nullptr);
    configureAction->trigger();

    QTRY_VERIFY(popupOpen(dialog));
    QTRY_VERIFY(fixture.window->property("helpDialogOpen").toBool());
}

void TestMainWindowToolBar::viewerRightClickOpensContextMenuOnlyFromMediaViewport()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    openSourceUrl(fixture, imageSourcePath);
    compareToolbarPageReadout(fixture, QStringLiteral("3"), QStringLiteral("3"), true);

    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    KiriImageDocument* imageDocument = documentSession->imageDocument();
    QVERIFY(imageDocument != nullptr);
    QTRY_COMPARE(imageDocument->status(), KiriImageDocument::Status::Ready);
    QTRY_VERIFY(documentSession->activeImageReady());

    QObject* contextMenu = findObject(fixture.window, QStringLiteral("viewerContextMenu"));
    QQuickItem* mediaViewportSlot
        = findQuickItem(fixture.window, QStringLiteral("mediaViewportSlot"));
    QQuickItem* toolbar = findQuickItem(fixture.window, QStringLiteral("mainImageToolBar"));
    QVERIFY(contextMenu != nullptr);
    QVERIFY(mediaViewportSlot != nullptr);
    QVERIFY(toolbar != nullptr);
    QVERIFY(!popupOpen(contextMenu));

    clickItem(fixture.window, toolbar, Qt::RightButton);
    QTRY_VERIFY(!popupOpen(contextMenu));

    clickItem(fixture.window, mediaViewportSlot, Qt::RightButton);
    QTRY_VERIFY(popupOpen(contextMenu));
    closePopup(contextMenu);
    QTRY_VERIFY(!popupOpen(contextMenu));

    KiriViewApplication* application = findApplication(fixture.window);
    QVERIFY(application != nullptr);
    QAction* infoPanelAction
        = application->actionForId(KiriViewApplication::ViewToggleInfoPanelAction);
    QAction* thumbnailPanelAction
        = application->actionForId(KiriViewApplication::ViewToggleThumbnailPanelAction);
    QVERIFY(infoPanelAction != nullptr);
    QVERIFY(thumbnailPanelAction != nullptr);
    infoPanelAction->trigger();
    thumbnailPanelAction->trigger();

    QQuickItem* infoPanel = findQuickItem(fixture.window, QStringLiteral("infoPanel"));
    QQuickItem* thumbnailPanel = findQuickItem(fixture.window, QStringLiteral("thumbnailPanel"));
    QVERIFY(infoPanel != nullptr);
    QVERIFY(thumbnailPanel != nullptr);
    QTRY_VERIFY(infoPanel->isVisible());
    QTRY_VERIFY(thumbnailPanel->isVisible());

    clickItem(fixture.window, infoPanel, Qt::RightButton);
    QTRY_VERIFY(!popupOpen(contextMenu));
    clickItem(fixture.window, thumbnailPanel, Qt::RightButton);
    QTRY_VERIFY(!popupOpen(contextMenu));

    infoPanelAction->trigger();
    thumbnailPanelAction->trigger();
    QTRY_VERIFY(!infoPanel->isVisible());
    QTRY_VERIFY(!thumbnailPanel->isVisible());

    resizeWindow(fixture, QSize(520, 420));
    fixture.window->setVisibility(QWindow::FullScreen);
    QTRY_COMPARE(fixture.window->visibility(), QWindow::FullScreen);
    clickItem(fixture.window, mediaViewportSlot, Qt::RightButton);
    QTRY_VERIFY(popupOpen(contextMenu));
}

void TestMainWindowToolBar::menusGroupRelatedCommandsInSubmenus()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createPortraitComicBookArchive(&sourcePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    openSourceUrl(fixture, sourcePath);
    QTRY_VERIFY(findDocumentSession(fixture.window)->activeImageReady());

    const QStringList goCommands { QStringLiteral("Previous"), QStringLiteral("Next"),
        QStringLiteral("Go to Page..."), QStringLiteral("First Image"),
        QStringLiteral("Last Image"), QStringLiteral("Previous Archive"),
        QStringLiteral("Next Archive") };
    const QStringList transformCommands { QStringLiteral("Rotate Clockwise"),
        QStringLiteral("Rotate Counterclockwise"), QStringLiteral("Flip Horizontally"),
        QStringLiteral("Flip Vertically") };
    const QStringList zoomCommands { QStringLiteral("Zoom In"), QStringLiteral("Zoom Out"),
        QStringLiteral("Zoom to 50%"), QStringLiteral("Zoom to 100%"),
        QStringLiteral("Zoom to 200%") };
    const QStringList fitCommands { QStringLiteral("Fit to Window"), QStringLiteral("Fit Height"),
        QStringLiteral("Fit Width") };
    const QString go = QStringLiteral("Go");
    const QString transform = QStringLiteral("Rotate and Flip");
    const QString zoom = QStringLiteral("Zoom");
    const QString fit = QStringLiteral("Fit");

    const auto compareSubmenu
        = [](QObject* menu, const QString& title, const QStringList& commands) {
              QObject* submenu = submenuByTitle(menu, title);
              QVERIFY2(submenu != nullptr, qPrintable(title));
              QCOMPARE(menuItemTexts(submenu), commands);
              const QStringList topLevel = menuItemTexts(menu);
              for (const QString& command : commands) {
                  QVERIFY2(!topLevel.contains(command), qPrintable(command));
              }
          };

    QObject* applicationMenu = findObject(fixture.window, QStringLiteral("toolbarApplicationMenu"));
    QVERIFY(applicationMenu != nullptr);
    compareSubmenu(applicationMenu, go, goCommands);
    compareSubmenu(applicationMenu, transform, transformCommands);
    QVERIFY(menuItemTexts(applicationMenu).contains(QStringLiteral("Quit")));

    QObject* contextMenu = findObject(fixture.window, QStringLiteral("viewerContextMenu"));
    QVERIFY(contextMenu != nullptr);
    compareSubmenu(contextMenu, zoom, zoomCommands);
    compareSubmenu(contextMenu, fit, fitCommands);
    compareSubmenu(contextMenu, transform, transformCommands);
    QVERIFY(menuItemTexts(contextMenu).contains(QStringLiteral("Next")));
}

void TestMainWindowToolBar::submenuCommandsRunFromTheirMenus()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    openSourceUrl(fixture, imageSourcePath);
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    QTRY_VERIFY(documentSession->activeImageReady());
    QCOMPARE(documentSession->imageDocument()->zoomMode(), KiriImageDocument::ZoomMode::Fit);

    QObject* contextMenu = findObject(fixture.window, QStringLiteral("viewerContextMenu"));
    QVERIFY(contextMenu != nullptr);
    clickItem(fixture.window, findQuickItem(fixture.window, QStringLiteral("mediaViewportSlot")),
        Qt::RightButton);
    QTRY_VERIFY(popupOpen(contextMenu));
    QQuickItem* fitItem = menuItemByText(contextMenu, QStringLiteral("Fit"));
    QVERIFY(fitItem != nullptr);
    clickItem(fitItem->window(), fitItem, Qt::LeftButton);
    QObject* fitMenu = submenuByTitle(contextMenu, QStringLiteral("Fit"));
    QVERIFY(fitMenu != nullptr);
    QTRY_VERIFY(popupOpen(fitMenu));
    QQuickItem* fitWidthItem = menuItemByText(fitMenu, QStringLiteral("Fit Width"));
    QVERIFY(fitWidthItem != nullptr);
    QTRY_VERIFY(fitWidthItem->isVisible());
    clickItem(fitWidthItem->window(), fitWidthItem, Qt::LeftButton);

    QTRY_COMPARE(
        documentSession->imageDocument()->zoomMode(), KiriImageDocument::ZoomMode::FitWidth);
    QTRY_VERIFY(!popupOpen(fitMenu));
    QTRY_VERIFY(!popupOpen(contextMenu));

    openSourceUrl(fixture, videoSourcePath);
    QTRY_VERIFY(!menuItemByText(contextMenu, QStringLiteral("Zoom"))->isEnabled());
    QVERIFY(!menuItemByText(contextMenu, QStringLiteral("Fit"))->isEnabled());
    QVERIFY(!menuItemByText(contextMenu, QStringLiteral("Rotate and Flip"))->isEnabled());
}

void TestMainWindowToolBar::menusFollowTheReadingDirection()
{
    QTemporaryDir themesDirectory;
    QVERIFY(themesDirectory.isValid());
    const QString themeName = QStringLiteral("kiriview-test");
    QVERIFY(createIconTheme(themesDirectory.path(), themeName,
        { QStringLiteral("go-previous"), QStringLiteral("go-next"),
            QStringLiteral("go-first-symbolic"), QStringLiteral("go-last-symbolic"),
            QStringLiteral("go-previous-use"), QStringLiteral("go-next-use") }));
    const auto restoreTheme
        = qScopeGuard([themeName = QIcon::themeName(), searchPaths = QIcon::themeSearchPaths()] {
              QIcon::setThemeSearchPaths(searchPaths);
              QIcon::setThemeName(themeName);
          });
    QIcon::setThemeSearchPaths({ themesDirectory.path() });
    QIcon::setThemeName(themeName);

    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createPortraitComicBookArchive(&sourcePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    openSourceUrl(fixture, sourcePath);
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    QTRY_VERIFY(documentSession->activeImageReady());
    QVERIFY(!documentSession->activeImageRightToLeftReadingActive());

    QObject* applicationMenu = findObject(fixture.window, QStringLiteral("toolbarApplicationMenu"));
    QVERIFY(applicationMenu != nullptr);
    QObject* contextMenu = findObject(fixture.window, QStringLiteral("viewerContextMenu"));
    QVERIFY(contextMenu != nullptr);
    const auto goMenu = [&] { return submenuByTitle(applicationMenu, QStringLiteral("Go")); };
    const auto iconName = [](QObject* menu, const QString& command) {
        const QQuickItem* item = menuItemByText(menu, command);
        return item == nullptr ? QString() : QQmlProperty::read(item, "icon.name").toString();
    };

    const QString previous = QStringLiteral("Previous");
    const QString next = QStringLiteral("Next");
    const QString first = QStringLiteral("First Image");
    const QString last = QStringLiteral("Last Image");
    const QString previousArchive = QStringLiteral("Previous Archive");
    const QString nextArchive = QStringLiteral("Next Archive");
    const auto pageCommands = [&](QObject* menu) {
        QStringList texts = menuItemTexts(menu);
        texts.removeIf([&](const QString& text) {
            return text != previous && text != next && text != first && text != last;
        });
        return texts;
    };

    QCOMPARE(pageCommands(goMenu()), QStringList({ previous, next, first, last }));
    QCOMPARE(pageCommands(contextMenu), QStringList({ previous, next, first, last }));
    const QString previousIcon = iconName(goMenu(), previous);
    const QString nextIcon = iconName(goMenu(), next);
    const QString firstIcon = iconName(goMenu(), first);
    const QString lastIcon = iconName(goMenu(), last);
    const QString previousArchiveIcon = iconName(goMenu(), previousArchive);
    const QString nextArchiveIcon = iconName(goMenu(), nextArchive);
    QVERIFY(!previousIcon.isEmpty() && !nextIcon.isEmpty());
    QVERIFY(previousIcon != nextIcon);
    QVERIFY(firstIcon != lastIcon);

    documentSession->imageDocument()->requestToggleRightToLeftReading();
    QTRY_VERIFY(documentSession->activeImageRightToLeftReadingActive());

    for (QObject* menu : { goMenu(), contextMenu }) {
        QCOMPARE(pageCommands(menu), QStringList({ next, previous, first, last }));
        QCOMPARE(iconName(menu, next), previousIcon);
        QCOMPARE(iconName(menu, previous), nextIcon);
        QCOMPARE(iconName(menu, first), lastIcon);
        QCOMPARE(iconName(menu, last), firstIcon);
    }
    QCOMPARE(iconName(goMenu(), nextArchive), previousArchiveIcon);
    QCOMPARE(iconName(goMenu(), previousArchive), nextArchiveIcon);
}

void TestMainWindowToolBar::menuAccessKeysAreUniqueWithinEachMenu()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createPortraitComicBookArchive(&sourcePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    openSourceUrl(fixture, sourcePath);
    QTRY_VERIFY(findDocumentSession(fixture.window)->activeImageReady());

    int checkedMenus = 0;
    QStringList clashes;
    const QList<QObject*> objects
        = fixture.window->findChildren<QObject*>(Qt::FindChildrenRecursively);
    for (QObject* menu : objects) {
        if (!menu->inherits("QQuickMenu")) {
            continue;
        }
        ++checkedMenus;
        QHash<QString, QString> commandsByKey;
        const QList<QQuickItem*> items = menuItems(menu);
        for (const QQuickItem* item : items) {
            const QString text = item->property("text").toString();
            const QString key = QKeySequence::mnemonic(text).toString();
            if (key.isEmpty()) {
                continue;
            }
            if (commandsByKey.contains(key)) {
                clashes.append(QStringLiteral("%1: %2, %3").arg(key, commandsByKey[key], text));
            }
            commandsByKey.insert(key, text);
        }
    }
    QVERIFY(checkedMenus >= 10);
    QVERIFY2(clashes.isEmpty(), qPrintable(clashes.join(QStringLiteral("; "))));
}

void TestMainWindowToolBar::zoomFieldFollowsTheColorScheme()
{
    const QColor background(0x20, 0x20, 0x20);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QVariant previousSchemePath = qApp->property("KDE_COLOR_SCHEME_PATH");
    const QPalette previousPalette = QGuiApplication::palette();
    const auto restoreColors = qScopeGuard([&] {
        qApp->setProperty("KDE_COLOR_SCHEME_PATH", previousSchemePath);
        QGuiApplication::setPalette(previousPalette);
    });
    QVERIFY(applyColorScheme(
        directory.filePath(QStringLiteral("test.colors")), background, QColor(Qt::white)));

    QString archivePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createPortraitComicBookArchive(&archivePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));
    MainWindowFixture fixture = createMainWindowFixture(QUrl::fromLocalFile(archivePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    QTRY_VERIFY(findDocumentSession(fixture.window)->activeImageReady());

    // Outside a Plasma session the application palette need not match the color scheme.
    QGuiApplication::setPalette(QPalette(QColor(Qt::white)));
    QTRY_COMPARE(
        QQmlProperty::read(findQuickItem(fixture.window, QStringLiteral("zoomPresentationSurface")),
            "palette.base")
            .value<QColor>(),
        QColor(Qt::white));

    const auto fieldBackground = [&](const QString& objectName) {
        const QList<QQuickItem*> fields = visibleItemsByObjectName(fixture.window, objectName);
        if (fields.size() != 1) {
            return QColor();
        }
        const QQuickItem* field = fields.constFirst();
        const QImage window = fixture.window->grabWindow();
        const QPointF inside = field->mapToScene(QPointF(4, field->height() / 2));
        const double scale = double(window.width()) / fixture.window->width();
        return window.pixelColor((inside * scale).toPoint());
    };
    QTRY_COMPARE(fieldBackground(QStringLiteral("pageNumberField")), background);
    QTRY_COMPARE(fieldBackground(QStringLiteral("zoomPresentationSurface")), background);
}

void TestMainWindowToolBar::openButtonFitsInTheSmallestWindow_data()
{
    QTest::addColumn<QString>("fileName");

    QTest::newRow("no file") << QString();
    QTest::newRow("broken image") << QStringLiteral("broken.png");
    QTest::newRow("broken video") << QStringLiteral("broken.mp4");
}

void TestMainWindowToolBar::openButtonFitsInTheSmallestWindow()
{
    QFETCH(QString, fileName);
    QTemporaryDir directory;
    QVERIFY(directory.isValid());

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, fixture.window->minimumSize());
    if (!fileName.isEmpty()) {
        QFile file(directory.filePath(fileName));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(QByteArray(512, '\0'));
        file.close();
        openSourceUrl(fixture, file.fileName());
    }

    QQuickItem* viewport = findQuickItem(fixture.window, QStringLiteral("mediaViewportSlot"));
    QVERIFY(viewport != nullptr);
    const QString openText
        = findApplication(fixture.window)->actionForId(KiriViewApplication::FileOpenAction)->text();
    const auto openButton = [&]() -> QQuickItem* {
        QList<QQuickItem*> items;
        appendVisibleItemsByText(viewport, openText, &items);
        const auto button = std::ranges::find_if(
            items, [](const QQuickItem* item) { return item->inherits("QQuickAbstractButton"); });
        return button == items.cend() ? nullptr : *button;
    };
    const auto openButtonFits = [&] {
        const QQuickItem* button = openButton();
        return button != nullptr
            && QRectF(0, 0, viewport->width(), viewport->height())
                   .contains(button->mapRectToItem(viewport, button->boundingRect()));
    };

    QTRY_VERIFY(openButton() != nullptr);
    QTRY_VERIFY(openButtonFits());
}

void TestMainWindowToolBar::toolbarZoomWheelAppliesFineManualStep_data()
{
    QTest::addColumn<int>("zoomMode");

    QTest::newRow("fit") << static_cast<int>(KiriImageDocument::ZoomMode::Fit);
    QTest::newRow("fit width") << static_cast<int>(KiriImageDocument::ZoomMode::FitWidth);
    QTest::newRow("fit height") << static_cast<int>(KiriImageDocument::ZoomMode::FitHeight);
}

void TestMainWindowToolBar::toolbarZoomWheelAppliesFineManualStep()
{
    QFETCH(int, zoomMode);
    const auto requestedZoomMode = static_cast<KiriImageDocument::ZoomMode>(zoomMode);
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    openSourceUrl(fixture, imageSourcePath);

    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    KiriImageDocument* imageDocument = documentSession->imageDocument();
    QVERIFY(imageDocument != nullptr);
    QTRY_COMPARE(imageDocument->status(), KiriImageDocument::Status::Ready);

    QQuickItem* zoomSpinBox = findQuickItem(fixture.window, QStringLiteral("zoomSpinBox"));
    QVERIFY(zoomSpinBox != nullptr);
    QTRY_VERIFY(zoomSpinBox->isEnabled());

    QVERIFY(imageDocument->requestManualZoomPercent(100.0));
    QTRY_VERIFY(zoomApproximatelyEqual(imageDocument->zoomPercent(), 100.0));
    QVERIFY(imageDocument->requestFitMode(requestedZoomMode));
    QTRY_COMPARE(imageDocument->zoomMode(), requestedZoomMode);
    const double fitZoomPercent = imageDocument->zoomPercent();
    QVERIFY(!zoomApproximatelyEqual(fitZoomPercent, 100.0));
    const double zoomedInPercent = imageDocument->steppedManualZoomPercent(0.5);

    wheelItem(fixture.window, zoomSpinBox, 120);
    QTRY_COMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::Manual);
    QTRY_VERIFY(zoomApproximatelyEqual(imageDocument->zoomPercent(), zoomedInPercent));

    wheelItem(fixture.window, zoomSpinBox, -120);
    QTRY_VERIFY(zoomApproximatelyEqual(imageDocument->zoomPercent(), fitZoomPercent));
}

void TestMainWindowToolBar::zoomSteppersAreLargeEnoughToClick()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    openSourceUrl(fixture, imageSourcePath);
    KiriImageDocument* imageDocument = findDocumentSession(fixture.window)->imageDocument();
    QTRY_COMPARE(imageDocument->status(), KiriImageDocument::Status::Ready);
    QVERIFY(imageDocument->requestManualZoomPercent(100.0));
    QTRY_VERIFY(zoomApproximatelyEqual(imageDocument->zoomPercent(), 100.0));

    const auto stepper = [&fixture](const QString& objectName) {
        return visibleDelegatesByObjectName(fixture.window, objectName).value(0);
    };
    QQuickItem* zoomOut = stepper(QStringLiteral("zoomDecreaseStepper"));
    QQuickItem* zoomIn = stepper(QStringLiteral("zoomIncreaseStepper"));
    QVERIFY(zoomOut != nullptr);
    QVERIFY(zoomIn != nullptr);
    QTRY_VERIFY(zoomOut->isEnabled() && zoomIn->isEnabled());

    // WCAG 2.2 success criterion 2.5.8.
    constexpr qreal minimumTargetSize = 24.0;
    for (const QQuickItem* target : { zoomOut, zoomIn }) {
        QVERIFY2(target->width() >= minimumTargetSize && target->height() >= minimumTargetSize,
            qPrintable(QStringLiteral("%1 is %2 by %3")
                    .arg(target->objectName())
                    .arg(target->width())
                    .arg(target->height())));
    }
    QVERIFY(itemCenter(zoomOut).x() < itemCenter(zoomIn).x());

    const double zoomedInPercent = imageDocument->steppedManualZoomPercent(1.0);
    clickItem(fixture.window, zoomIn, Qt::LeftButton);
    QTRY_VERIFY(zoomApproximatelyEqual(imageDocument->zoomPercent(), zoomedInPercent));
    clickItem(fixture.window, zoomOut, Qt::LeftButton);
    QTRY_VERIFY(zoomApproximatelyEqual(imageDocument->zoomPercent(), 100.0));
}

void TestMainWindowToolBar::collapsedZoomControlOpensInsideWindow()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createPortraitComicBookArchive(&sourcePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(290, 800));
    openSourceUrl(fixture, sourcePath);
    QTRY_VERIFY(findDocumentSession(fixture.window)->activeImageReady());

    const auto visibleItem = [&fixture](const QString& objectName) {
        return visibleDelegatesByObjectName(fixture.window, objectName).value(0);
    };
    QTRY_VERIFY(visibleItem(QStringLiteral("zoomToolbarIconButton")) != nullptr);
    clickItem(fixture.window, visibleItem(QStringLiteral("zoomToolbarIconButton")), Qt::LeftButton);
    QTRY_VERIFY(visibleItem(QStringLiteral("zoomPresentationSurface")) != nullptr);

    const QQuickItem* zoomControl = visibleItem(QStringLiteral("zoomPresentationSurface"));
    const QRectF windowRect(QPointF(0, 0), QSizeF(fixture.window->size()));
    QTRY_VERIFY(windowRect.contains(
        zoomControl->mapRectToScene(QRectF(0, 0, zoomControl->width(), zoomControl->height()))));
}

void TestMainWindowToolBar::overflowedFitButtonOpensFitMenu()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createPortraitComicBookArchive(&sourcePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    constexpr int widestWindow = 500;
    constexpr int widthStep = 10;
    resizeWindow(fixture, QSize(widestWindow, 800));
    openSourceUrl(fixture, sourcePath);
    QTRY_VERIFY(findDocumentSession(fixture.window)->activeImageReady());

    const auto visibleItem = [&fixture](const QString& objectName) {
        return visibleItemsByObjectName(fixture.window, objectName).value(0);
    };
    QTRY_VERIFY(visibleItem(QStringLiteral("fitModeMenuButton")) != nullptr);
    for (int width = widestWindow; visibleItem(QStringLiteral("fitModeMenuButton")) != nullptr;
        width -= widthStep) {
        QVERIFY(width >= fixture.window->minimumWidth());
        resizeWindow(fixture, QSize(width, 800));
        static_cast<void>(fixture.window->grabWindow());
    }
    QVERIFY(visibleItem(QStringLiteral("toolbarOverflowButton")) != nullptr);

    // A pointer resting over the menu would also move its selection.
    visibleItem(QStringLiteral("toolbarOverflowButton"))->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(fixture.window, Qt::Key_Space);
    QTRY_VERIFY(visibleItem(QStringLiteral("fitModeMenuButton")) != nullptr);
    visibleItem(QStringLiteral("fitModeMenuButton"))->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(fixture.window, Qt::Key_Space);

    QTRY_VERIFY(visibleItem(QStringLiteral("fitModeMenuButton")) == nullptr);
    QTRY_VERIFY(visibleItem(QStringLiteral("fitWidthMenuItem")) != nullptr);
    const auto menuHasFocus = [&fixture, &visibleItem]() {
        const QQuickItem* menuItem = visibleItem(QStringLiteral("fitWidthMenuItem"));
        const QQuickItem* focusItem = fixture.window->activeFocusItem();
        return menuItem != nullptr && focusItem != nullptr
            && focusItem != fixture.window->contentItem() && focusItem->isAncestorOf(menuItem);
    };
    QTRY_VERIFY(menuHasFocus());
    QTest::keyClick(fixture.window, Qt::Key_Down);
    QTest::keyClick(fixture.window, Qt::Key_Down);
    QTest::keyClick(fixture.window, Qt::Key_Return);
    QTRY_VERIFY(visibleItem(QStringLiteral("fitWidthMenuItem")) == nullptr);
    QTRY_COMPARE(findDocumentSession(fixture.window)->imageDocument()->zoomMode(),
        KiriImageDocument::ZoomMode::FitWidth);
}

void TestMainWindowToolBar::overflowMenuNamesEveryControl()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createPortraitComicBookArchive(&sourcePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(330, 800));
    openSourceUrl(fixture, sourcePath);
    QTRY_VERIFY(findDocumentSession(fixture.window)->activeImageReady());

    const auto visibleItem = [&fixture](const QString& objectName) {
        return visibleItemsByObjectName(fixture.window, objectName).value(0);
    };
    QTRY_VERIFY(visibleItem(QStringLiteral("toolbarOverflowButton")) != nullptr);
    const QStringList overflowedControls { QStringLiteral("rightToLeftToolbarButton"),
        QStringLiteral("twoPageToolbarButton"), QStringLiteral("fitModeMenuButton"),
        QStringLiteral("toolbarApplicationMenuButton") };
    for (const QString& control : overflowedControls) {
        QTRY_VERIFY2(visibleItem(control) == nullptr, qPrintable(control));
    }

    visibleItem(QStringLiteral("toolbarOverflowButton"))->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(fixture.window, Qt::Key_Space);
    for (const QString& control : overflowedControls) {
        QTRY_VERIFY2(visibleItem(control) != nullptr, qPrintable(control));
        QVERIFY2(
            visibleItem(control)->property("display").toInt() == int(Qt::ToolButtonTextBesideIcon),
            qPrintable(control));
    }
}

void TestMainWindowToolBar::narrowToolbarKeepsZoomPercentageThenFitTheLongest()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createPortraitComicBookArchive(&sourcePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    constexpr int widestWindow = 900;
    constexpr int widthStep = 10;
    resizeWindow(fixture, QSize(widestWindow, 600));
    openSourceUrl(fixture, sourcePath);
    QTRY_VERIFY(findDocumentSession(fixture.window)->activeImageReady());

    const auto shows = [&fixture](const QString& objectName) {
        return !visibleDelegatesByObjectName(fixture.window, objectName).isEmpty();
    };
    const auto showsPercentage
        = [&shows]() { return shows(QStringLiteral("zoomPresentationSurface")); };
    const auto showsFit = [&shows]() { return shows(QStringLiteral("fitModeMenuButton")); };
    const auto showsCollectionControl = [&shows]() {
        return shows(QStringLiteral("rightToLeftToolbarButton"))
            || shows(QStringLiteral("rightToLeftToolbarIconButton"))
            || shows(QStringLiteral("twoPageToolbarButton"))
            || shows(QStringLiteral("twoPageToolbarIconButton"));
    };
    QTRY_VERIFY(showsPercentage() && showsFit() && showsCollectionControl());

    int narrowestWithCollectionControl = widestWindow;
    int narrowestWithFit = widestWindow;
    int narrowestWithPercentage = widestWindow;
    for (int width = widestWindow; width >= fixture.window->minimumWidth(); width -= widthStep) {
        resizeWindow(fixture, QSize(width, 600));
        static_cast<void>(fixture.window->grabWindow());
        if (showsCollectionControl()) {
            narrowestWithCollectionControl = width;
        }
        if (!showsPercentage()) {
            continue;
        }
        QCOMPARE(narrowestWithPercentage - width, width == widestWindow ? 0 : widthStep);
        narrowestWithPercentage = width;
        if (showsFit()) {
            narrowestWithFit = width;
        }
    }
    const QString report = QStringLiteral("narrowest with percentage %1, fit %2, collection %3")
                               .arg(narrowestWithPercentage)
                               .arg(narrowestWithFit)
                               .arg(narrowestWithCollectionControl);
    QVERIFY2(narrowestWithPercentage < narrowestWithFit, qPrintable(report));
    QVERIFY2(narrowestWithFit < narrowestWithCollectionControl, qPrintable(report));
}

void TestMainWindowToolBar::rightButtonWheelSuppressesContextMenuTap()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    openSourceUrl(fixture, imageSourcePath);
    compareToolbarPageReadout(fixture, QStringLiteral("3"), QStringLiteral("3"), true);

    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    KiriImageDocument* imageDocument = documentSession->imageDocument();
    QVERIFY(imageDocument != nullptr);
    QTRY_COMPARE(imageDocument->status(), KiriImageDocument::Status::Ready);
    QTRY_VERIFY(documentSession->activeImageReady());

    QObject* contextMenu = findObject(fixture.window, QStringLiteral("viewerContextMenu"));
    QQuickItem* mediaViewportSlot
        = findQuickItem(fixture.window, QStringLiteral("mediaViewportSlot"));
    QVERIFY(contextMenu != nullptr);
    QVERIFY(mediaViewportSlot != nullptr);
    QVERIFY(!popupOpen(contextMenu));

    rightButtonWheelItem(fixture.window, mediaViewportSlot, 120);
    QTRY_VERIFY(!popupOpen(contextMenu));

    clickItem(fixture.window, mediaViewportSlot, Qt::RightButton);
    QTRY_VERIFY(popupOpen(contextMenu));
}

void TestMainWindowToolBar::nativeTouchpadPinchFromFitModes_data()
{
    QTest::addColumn<int>("zoomMode");

    QTest::newRow("fit") << static_cast<int>(KiriImageDocument::ZoomMode::Fit);
    QTest::newRow("fit width") << static_cast<int>(KiriImageDocument::ZoomMode::FitWidth);
    QTest::newRow("fit height") << static_cast<int>(KiriImageDocument::ZoomMode::FitHeight);
}

void TestMainWindowToolBar::nativeTouchpadPinchFromFitModes()
{
    QFETCH(int, zoomMode);
    const auto requestedZoomMode = static_cast<KiriImageDocument::ZoomMode>(zoomMode);
    auto touchpad = std::unique_ptr<QPointingDevice>(
        QTest::createTouchDevice(QInputDevice::DeviceType::TouchPad));
    QVERIFY(touchpad != nullptr);

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString imagePath = directory.filePath(QStringLiteral("native-pinch.png"));
    QVERIFY(writeTestPng(imagePath));

    MainWindowFixture fixture = createMainWindowFixture(QUrl::fromLocalFile(imagePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));

    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    KiriImageDocument* imageDocument = documentSession->imageDocument();
    QVERIFY(imageDocument != nullptr);
    QTRY_COMPARE(imageDocument->status(), KiriImageDocument::Status::Ready);

    KiriImageViewportSurface* viewportSurface = nullptr;
    QTRY_VERIFY2((viewportSurface = readyImageViewportSurface(fixture.window)) != nullptr,
        qPrintable(imageViewportStateReport(fixture.window)));
    ImageViewport* viewport = viewportSurface->viewport();
    QVERIFY(viewport != nullptr);

    QVERIFY(imageDocument->requestFitMode(requestedZoomMode));
    QTRY_COMPARE(imageDocument->zoomMode(), requestedZoomMode);
    const double initialZoomPercent = imageDocument->zoomPercent();
    QVERIFY(initialZoomPercent > 0.0);

    const QRectF contentRect = viewport->state().display().contentRect();
    QVERIFY(!contentRect.isEmpty());
    const QPointF sceneCentroid = viewport->mapToScene(contentRect.center().toPoint());
    const QPointF viewportCentroid = viewport->mapFromScene(sceneCentroid);
    const ImageViewportCoordinateResult anchoredSpreadPoint
        = mapViewportPointToDisplayedSpread(*viewport, viewportCentroid);
    QVERIFY(anchoredSpreadPoint.isValid());

    constexpr qreal nativeZoomValue = 0.25;
    constexpr double expectedScaleFactor = 1.0 + nativeZoomValue;
    const double expectedZoomPercent = initialZoomPercent * expectedScaleFactor;
    QVERIFY(expectedZoomPercent < imageDocument->maximumManualZoomPercent());

    constexpr quint64 gestureSequence = 17;
    sendNativeGesture(fixture.window, touchpad.get(), Qt::BeginNativeGesture, sceneCentroid, 0.0,
        gestureSequence);
    sendNativeGesture(fixture.window, touchpad.get(), Qt::RotateNativeGesture, sceneCentroid, 30.0,
        gestureSequence);
    QCOMPARE(imageDocument->zoomMode(), requestedZoomMode);
    QVERIFY(valuesApproximatelyEqual(imageDocument->zoomPercent(), initialZoomPercent));
    QCOMPARE(viewport->state().presentation().rotationDegrees(), 0);

    sendNativeGesture(fixture.window, touchpad.get(), Qt::ZoomNativeGesture, sceneCentroid,
        nativeZoomValue, gestureSequence);

    QTRY_COMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::Manual);
    QTRY_VERIFY(valuesApproximatelyEqual(imageDocument->zoomPercent(), expectedZoomPercent));
    const ImageViewportCoordinateResult spreadPointAfterZoom
        = mapViewportPointToDisplayedSpread(*viewport, viewport->mapFromScene(sceneCentroid));
    QVERIFY(spreadPointAfterZoom.isValid());
    QVERIFY(pointsApproximatelyEqual(spreadPointAfterZoom.point(), anchoredSpreadPoint.point()));

    constexpr qreal secondNativeZoomValue = -0.1;
    const double expectedSecondZoomPercent = expectedZoomPercent * (1.0 + secondNativeZoomValue);
    sendNativeGesture(fixture.window, touchpad.get(), Qt::ZoomNativeGesture, sceneCentroid,
        secondNativeZoomValue, gestureSequence);
    QTRY_VERIFY(valuesApproximatelyEqual(imageDocument->zoomPercent(), expectedSecondZoomPercent));
    const ImageViewportCoordinateResult spreadPointAfterSecondZoom
        = mapViewportPointToDisplayedSpread(*viewport, viewport->mapFromScene(sceneCentroid));
    QVERIFY(spreadPointAfterSecondZoom.isValid());
    QVERIFY(
        pointsApproximatelyEqual(spreadPointAfterSecondZoom.point(), anchoredSpreadPoint.point()));

    sendNativeGesture(
        fixture.window, touchpad.get(), Qt::EndNativeGesture, sceneCentroid, 0.0, gestureSequence);
}

void TestMainWindowToolBar::touchscreenPinchZoomsAndTranslates()
{
    auto touchscreen = std::unique_ptr<QPointingDevice>(QTest::createTouchDevice());
    QVERIFY(touchscreen != nullptr);

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString imagePath = directory.filePath(QStringLiteral("touchscreen-pinch.png"));
    QVERIFY(writeTestPng(imagePath));

    MainWindowFixture fixture = createMainWindowFixture(QUrl::fromLocalFile(imagePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));

    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    KiriImageDocument* imageDocument = documentSession->imageDocument();
    QVERIFY(imageDocument != nullptr);
    QTRY_COMPARE(imageDocument->status(), KiriImageDocument::Status::Ready);

    KiriImageViewportSurface* viewportSurface = nullptr;
    QTRY_VERIFY2((viewportSurface = readyImageViewportSurface(fixture.window)) != nullptr,
        qPrintable(imageViewportStateReport(fixture.window)));
    ImageViewport* viewport = viewportSurface->viewport();
    QVERIFY(viewport != nullptr);

    QVERIFY(imageDocument->requestFitMode(KiriImageDocument::ZoomMode::FitWidth));
    QTRY_COMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::FitWidth);
    const double initialZoomPercent = imageDocument->zoomPercent();
    QVERIFY(initialZoomPercent > 0.0);

    const QPoint sceneCenter
        = viewport->mapToScene(QPointF(viewport->width() / 2.0, viewport->height() / 2.0))
              .toPoint();
    QPoint firstPoint = sceneCenter - QPoint(80, 0);
    QPoint secondPoint = sceneCenter + QPoint(80, 0);
    QTest::QTouchEventSequence sequence
        = QTest::touchEvent(fixture.window, touchscreen.get(), false);
    QVERIFY(sequence.press(0, firstPoint, fixture.window)
            .press(1, secondPoint, fixture.window)
            .commit());
    flushTouchEvents(*fixture.window);

    const int activationExpansion
        = (std::max)(48, QGuiApplication::styleHints()->startDragDistance() * 4 + 8);
    firstPoint -= QPoint(activationExpansion, 0);
    secondPoint += QPoint(activationExpansion, 0);
    QVERIFY(sequence.stationary(0)
            .stationary(1)
            .move(0, firstPoint, fixture.window)
            .move(1, secondPoint, fixture.window)
            .commit());
    flushTouchEvents(*fixture.window);
    QCOMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::FitWidth);
    QVERIFY(valuesApproximatelyEqual(imageDocument->zoomPercent(), initialZoomPercent));

    const QPoint previousSceneCentroid = (firstPoint + secondPoint) / 2;
    const ImageViewportCoordinateResult anchoredSpreadPoint = mapViewportPointToDisplayedSpread(
        *viewport, viewport->mapFromScene(QPointF(previousSceneCentroid)));
    QVERIFY(anchoredSpreadPoint.isValid());
    const int gestureBaselineSeparation = secondPoint.x() - firstPoint.x();

    const QPoint translation(30, 24);
    constexpr int expansion = 20;
    firstPoint += translation - QPoint(expansion, 0);
    secondPoint += translation + QPoint(expansion, 0);
    const QPoint currentSceneCentroid = (firstPoint + secondPoint) / 2;
    const int currentSeparation = secondPoint.x() - firstPoint.x();
    const double expectedScaleFactor
        = static_cast<double>(currentSeparation) / static_cast<double>(gestureBaselineSeparation);
    QVERIFY(sequence.stationary(0)
            .stationary(1)
            .move(0, firstPoint, fixture.window)
            .move(1, secondPoint, fixture.window)
            .commit());
    flushTouchEvents(*fixture.window);

    QTRY_COMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::Manual);
    QTRY_VERIFY(valuesApproximatelyEqual(
        imageDocument->zoomPercent(), initialZoomPercent * expectedScaleFactor));
    const ImageViewportCoordinateResult spreadPointAfterUpdate = mapViewportPointToDisplayedSpread(
        *viewport, viewport->mapFromScene(QPointF(currentSceneCentroid)));
    QVERIFY(spreadPointAfterUpdate.isValid());
    QVERIFY2(
        pointsApproximatelyEqual(spreadPointAfterUpdate.point(), anchoredSpreadPoint.point(), 0.01),
        qPrintable(QStringLiteral("expected anchored spread point %1,%2; got %3,%4")
                .arg(anchoredSpreadPoint.point().x())
                .arg(anchoredSpreadPoint.point().y())
                .arg(spreadPointAfterUpdate.point().x())
                .arg(spreadPointAfterUpdate.point().y())));

    const QPoint secondTranslation(-18, 12);
    constexpr int secondExpansion = 16;
    firstPoint += secondTranslation - QPoint(secondExpansion, 0);
    secondPoint += secondTranslation + QPoint(secondExpansion, 0);
    const QPoint secondSceneCentroid = (firstPoint + secondPoint) / 2;
    const int secondSeparation = secondPoint.x() - firstPoint.x();
    const double expectedTotalScaleFactor
        = static_cast<double>(secondSeparation) / static_cast<double>(gestureBaselineSeparation);
    QVERIFY(sequence.stationary(0)
            .stationary(1)
            .move(0, firstPoint, fixture.window)
            .move(1, secondPoint, fixture.window)
            .commit());
    flushTouchEvents(*fixture.window);

    QTRY_VERIFY(valuesApproximatelyEqual(
        imageDocument->zoomPercent(), initialZoomPercent * expectedTotalScaleFactor));
    const ImageViewportCoordinateResult spreadPointAfterSecondUpdate
        = mapViewportPointToDisplayedSpread(
            *viewport, viewport->mapFromScene(QPointF(secondSceneCentroid)));
    QVERIFY(spreadPointAfterSecondUpdate.isValid());
    QVERIFY2(pointsApproximatelyEqual(
                 spreadPointAfterSecondUpdate.point(), anchoredSpreadPoint.point(), 0.01),
        qPrintable(QStringLiteral("expected anchored spread point %1,%2; got %3,%4")
                .arg(anchoredSpreadPoint.point().x())
                .arg(anchoredSpreadPoint.point().y())
                .arg(spreadPointAfterSecondUpdate.point().x())
                .arg(spreadPointAfterSecondUpdate.point().y())));

    QVERIFY(sequence.stationary(0)
            .stationary(1)
            .release(0, firstPoint, fixture.window)
            .release(1, secondPoint, fixture.window)
            .commit());
    flushTouchEvents(*fixture.window);
}

void TestMainWindowToolBar::viewportPinchRuntimeBoundaryBehavior()
{
    MainWindowFixture emptyFixture = createMainWindowFixture();
    QVERIFY2(emptyFixture.isValid(), qPrintable(emptyFixture.errorString));
    KiriDocumentSession* emptySession = findDocumentSession(emptyFixture.window);
    QVERIFY(emptySession != nullptr);
    KiriImageDocument* emptyDocument = emptySession->imageDocument();
    QVERIFY(emptyDocument != nullptr);
    QCOMPARE(emptyDocument->status(), KiriImageDocument::Status::Null);
    const double emptyZoomPercent = emptyDocument->zoomPercent();
    const KiriImageDocument::ZoomMode emptyZoomMode = emptyDocument->zoomMode();
    QVERIFY(
        !emptyDocument->requestViewportPinchUpdate(1.25, QPointF(10.0, 10.0), QPointF(10.0, 10.0)));
    QCOMPARE(emptyDocument->zoomPercent(), emptyZoomPercent);
    QCOMPARE(emptyDocument->zoomMode(), emptyZoomMode);

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QString imagePath = directory.filePath(QStringLiteral("runtime-pinch.png"));
    QVERIFY(writeTestPng(imagePath));

    MainWindowFixture fixture = createMainWindowFixture(QUrl::fromLocalFile(imagePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    KiriImageDocument* imageDocument = documentSession->imageDocument();
    QVERIFY(imageDocument != nullptr);
    QTRY_COMPARE(imageDocument->status(), KiriImageDocument::Status::Ready);

    KiriImageViewportSurface* viewportSurface = nullptr;
    QTRY_VERIFY2((viewportSurface = readyImageViewportSurface(fixture.window)) != nullptr,
        qPrintable(imageViewportStateReport(fixture.window)));
    ImageViewport* viewport = viewportSurface->viewport();
    QVERIFY(viewport != nullptr);

    QVERIFY(imageDocument->requestFitMode(KiriImageDocument::ZoomMode::FitWidth));
    QTRY_COMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::FitWidth);
    QTRY_VERIFY(imageDocument->viewportVerticallyPannable());
    const double fitZoomPercent = imageDocument->zoomPercent();
    const QPointF previousCentroid(viewport->width() / 2.0, viewport->height() / 2.0);
    const QPointF currentCentroid = previousCentroid - QPointF(0.0, 40.0);
    const QPointF contentPositionBeforeTranslation = viewport->state().display().contentPosition();
    QVERIFY(imageDocument->requestViewportPinchUpdate(1.0, previousCentroid, currentCentroid));
    QCOMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::FitWidth);
    QVERIFY(valuesApproximatelyEqual(imageDocument->zoomPercent(), fitZoomPercent));
    QVERIFY(viewport->state().display().contentPosition() != contentPositionBeforeTranslation);

    for (int margin = 0; margin < 4; ++margin) {
        QVERIFY(imageDocument->requestManualZoomPercent(imageDocument->minimumManualZoomPercent()));
        QTRY_COMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::Manual);
        QTRY_VERIFY(valuesApproximatelyEqual(
            imageDocument->zoomPercent(), imageDocument->minimumManualZoomPercent()));
        const QRectF contentRect = viewport->state().display().contentRect();
        QVERIFY(!contentRect.isEmpty());
        QPointF outsideCentroid = contentRect.center();
        switch (margin) {
        case 0:
            outsideCentroid.setX(contentRect.left() - 50.0);
            break;
        case 1:
            outsideCentroid.setX(contentRect.right() + 50.0);
            break;
        case 2:
            outsideCentroid.setY(contentRect.top() - 50.0);
            break;
        case 3:
            outsideCentroid.setY(contentRect.bottom() + 50.0);
            break;
        }

        const QPointF nearestViewportAnchor
            = imageDocument->nearestImageViewportPoint(outsideCentroid);
        QVERIFY(std::isfinite(nearestViewportAnchor.x()));
        QVERIFY(std::isfinite(nearestViewportAnchor.y()));
        const ImageViewportCoordinateResult nearestAnchoredSpreadPoint
            = mapViewportPointToDisplayedSpread(*viewport, nearestViewportAnchor);
        QVERIFY(nearestAnchoredSpreadPoint.isValid());
        const double zoomBeforeOutsideAnchoredUpdate = imageDocument->zoomPercent();
        QVERIFY(imageDocument->requestViewportPinchUpdate(1.1, outsideCentroid, outsideCentroid));
        QVERIFY(valuesApproximatelyEqual(
            imageDocument->zoomPercent(), zoomBeforeOutsideAnchoredUpdate * 1.1));
    }

    QVERIFY(imageDocument->requestFitMode(KiriImageDocument::ZoomMode::FitWidth));
    QTRY_COMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::FitWidth);
    const QPointF batchedPreviousCentroid(viewport->width() / 2.0, viewport->height() / 2.0);
    const QPointF batchedCurrentCentroid = batchedPreviousCentroid - QPointF(20.0, 20.0);
    const ImageViewportCoordinateResult batchedAnchoredSpreadPoint
        = mapViewportPointToDisplayedSpread(*viewport, batchedPreviousCentroid);
    QVERIFY(batchedAnchoredSpreadPoint.isValid());
    const double zoomBeforeBatchedUpdate = imageDocument->zoomPercent();
    int zoomPublicationCount = 0;
    KiriImageDocument::ZoomMode observedZoomMode = imageDocument->zoomMode();
    double observedZoomPercent = 0.0;
    ImageViewportCoordinateResult observedSpreadPoint;
    const QMetaObject::Connection zoomPublicationConnection
        = connect(imageDocument, &KiriImageDocument::zoomPercentChanged, this, [&]() {
              ++zoomPublicationCount;
              observedZoomMode = imageDocument->zoomMode();
              observedZoomPercent = imageDocument->zoomPercent();
              observedSpreadPoint
                  = mapViewportPointToDisplayedSpread(*viewport, batchedCurrentCentroid);
          });
    QVERIFY(imageDocument->requestViewportPinchUpdate(
        1.1, batchedPreviousCentroid, batchedCurrentCentroid));
    disconnect(zoomPublicationConnection);
    QCOMPARE(zoomPublicationCount, 1);
    QCOMPARE(observedZoomMode, KiriImageDocument::ZoomMode::Manual);
    QVERIFY(valuesApproximatelyEqual(observedZoomPercent, zoomBeforeBatchedUpdate * 1.1));
    QVERIFY(observedSpreadPoint.isValid());
    QVERIFY(pointsApproximatelyEqual(
        observedSpreadPoint.point(), batchedAnchoredSpreadPoint.point(), 0.01));

    const double maximumZoomPercent = imageDocument->maximumManualZoomPercent();
    const double minimumZoomPercent = imageDocument->minimumManualZoomPercent();
    QVERIFY(maximumZoomPercent >= minimumZoomPercent);
    QVERIFY(imageDocument->requestViewportPinchUpdate(
        (std::numeric_limits<double>::max)(), previousCentroid, previousCentroid));
    QCOMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::Manual);
    QVERIFY(valuesApproximatelyEqual(imageDocument->zoomPercent(), maximumZoomPercent));

    QVERIFY(imageDocument->requestViewportPinchUpdate(
        (std::numeric_limits<double>::min)(), previousCentroid, previousCentroid));
    QCOMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::Manual);
    QVERIFY(valuesApproximatelyEqual(imageDocument->zoomPercent(), minimumZoomPercent));

    const auto verifyRejected = [&](double scaleFactor, QPointF previous, QPointF current) {
        const KiriImageDocument::ZoomMode zoomModeBefore = imageDocument->zoomMode();
        const double zoomPercentBefore = imageDocument->zoomPercent();
        const QPointF contentPositionBefore = viewport->state().display().contentPosition();

        QVERIFY(!imageDocument->requestViewportPinchUpdate(scaleFactor, previous, current));
        QCOMPARE(imageDocument->zoomMode(), zoomModeBefore);
        QCOMPARE(imageDocument->zoomPercent(), zoomPercentBefore);
        QCOMPARE(viewport->state().display().contentPosition(), contentPositionBefore);
    };

    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double infinity = std::numeric_limits<double>::infinity();
    verifyRejected(nan, previousCentroid, previousCentroid);
    verifyRejected(infinity, previousCentroid, previousCentroid);
    verifyRejected(0.0, previousCentroid, previousCentroid);
    verifyRejected(-1.0, previousCentroid, previousCentroid);
    verifyRejected(1.25, QPointF(nan, previousCentroid.y()), previousCentroid);
    verifyRejected(1.25, previousCentroid, QPointF(previousCentroid.x(), infinity));
}

void TestMainWindowToolBar::staleTouchscreenPinchCannotMutateReplacementImage()
{
    auto touchscreen = std::unique_ptr<QPointingDevice>(QTest::createTouchDevice());
    QVERIFY(touchscreen != nullptr);

    QString archivePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createComicBookArchive(&archivePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture(QUrl::fromLocalFile(archivePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    KiriImageDocument* imageDocument = documentSession->imageDocument();
    QVERIFY(imageDocument != nullptr);
    QTRY_COMPARE(imageDocument->status(), KiriImageDocument::Status::Ready);

    KiriImageViewportSurface* viewportSurface = nullptr;
    QTRY_VERIFY2((viewportSurface = readyImageViewportSurface(fixture.window)) != nullptr,
        qPrintable(imageViewportStateReport(fixture.window)));
    ImageViewport* viewport = viewportSurface->viewport();
    QVERIFY(viewport != nullptr);
    QVERIFY(imageDocument->requestFitMode(KiriImageDocument::ZoomMode::FitWidth));
    QTRY_COMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::FitWidth);

    const QPoint sceneCenter
        = viewport->mapToScene(QPointF(viewport->width() / 2.0, viewport->height() / 2.0))
              .toPoint();
    QPoint firstPoint = sceneCenter - QPoint(80, 0);
    QPoint secondPoint = sceneCenter + QPoint(80, 0);
    QTest::QTouchEventSequence sequence
        = QTest::touchEvent(fixture.window, touchscreen.get(), false);
    QVERIFY(sequence.press(0, firstPoint, fixture.window)
            .press(1, secondPoint, fixture.window)
            .commit());
    flushTouchEvents(*fixture.window);

    const QPointF contentPositionBeforeActivation = viewport->state().display().contentPosition();
    const int activationDistance
        = (std::max)(48, QGuiApplication::styleHints()->startDragDistance() * 4 + 8);
    const QPoint activationTranslation(0, activationDistance);
    firstPoint += activationTranslation;
    secondPoint += activationTranslation;
    QVERIFY(sequence.stationary(0)
            .stationary(1)
            .move(0, firstPoint, fixture.window)
            .move(1, secondPoint, fixture.window)
            .commit());
    flushTouchEvents(*fixture.window);
    QCOMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::FitWidth);
    QCOMPARE(viewport->state().display().contentPosition(), contentPositionBeforeActivation);
    firstPoint -= QPoint(20, 0);
    secondPoint += QPoint(20, 0);
    QVERIFY(sequence.stationary(0)
            .stationary(1)
            .move(0, firstPoint, fixture.window)
            .move(1, secondPoint, fixture.window)
            .commit());
    flushTouchEvents(*fixture.window);
    QTRY_COMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::Manual);

    const QUrl firstPageUrl = imageDocument->displayedUrl();
    imageDocument->openNextPage();
    QTRY_VERIFY2(imageDocument->status() == KiriImageDocument::Status::Ready
            && imageDocument->displayedUrl() != firstPageUrl,
        qPrintable(imageViewportStateReport(fixture.window)));
    QTRY_VERIFY2((viewportSurface = readyImageViewportSurface(fixture.window)) != nullptr,
        qPrintable(imageViewportStateReport(fixture.window)));
    viewport = viewportSurface->viewport();
    QVERIFY(viewport != nullptr);

    const QUrl replacementUrl = imageDocument->displayedUrl();
    const KiriImageDocument::ZoomMode replacementZoomMode = imageDocument->zoomMode();
    const double replacementZoomPercent = imageDocument->zoomPercent();
    const QPointF replacementContentPosition = viewport->state().display().contentPosition();

    firstPoint -= QPoint(30, 10);
    secondPoint += QPoint(50, 10);
    QVERIFY(sequence.stationary(0)
            .stationary(1)
            .move(0, firstPoint, fixture.window)
            .move(1, secondPoint, fixture.window)
            .commit());
    flushTouchEvents(*fixture.window);

    QCOMPARE(imageDocument->displayedUrl(), replacementUrl);
    QCOMPARE(imageDocument->zoomMode(), replacementZoomMode);
    QCOMPARE(imageDocument->zoomPercent(), replacementZoomPercent);
    QCOMPARE(viewport->state().display().contentPosition(), replacementContentPosition);

    firstPoint -= QPoint(15, 5);
    secondPoint += QPoint(25, 5);
    QVERIFY(sequence.stationary(0)
            .stationary(1)
            .move(0, firstPoint, fixture.window)
            .move(1, secondPoint, fixture.window)
            .commit());
    flushTouchEvents(*fixture.window);

    QCOMPARE(imageDocument->displayedUrl(), replacementUrl);
    QCOMPARE(imageDocument->zoomMode(), replacementZoomMode);
    QCOMPARE(imageDocument->zoomPercent(), replacementZoomPercent);
    QCOMPARE(viewport->state().display().contentPosition(), replacementContentPosition);

    QVERIFY(sequence.stationary(0)
            .stationary(1)
            .release(0, firstPoint, fixture.window)
            .release(1, secondPoint, fixture.window)
            .commit());
    flushTouchEvents(*fixture.window);

    firstPoint = sceneCenter - QPoint(80, 0);
    secondPoint = sceneCenter + QPoint(80, 0);
    QTest::QTouchEventSequence freshSequence
        = QTest::touchEvent(fixture.window, touchscreen.get(), false);
    QVERIFY(freshSequence.press(0, firstPoint, fixture.window)
            .press(1, secondPoint, fixture.window)
            .commit());
    flushTouchEvents(*fixture.window);

    firstPoint -= QPoint(activationDistance, 0);
    secondPoint += QPoint(activationDistance, 0);
    QVERIFY(freshSequence.stationary(0)
            .stationary(1)
            .move(0, firstPoint, fixture.window)
            .move(1, secondPoint, fixture.window)
            .commit());
    flushTouchEvents(*fixture.window);

    const double replacementZoomPercentBeforeFreshUpdate = imageDocument->zoomPercent();
    firstPoint -= QPoint(20, 0);
    secondPoint += QPoint(20, 0);
    QVERIFY(freshSequence.stationary(0)
            .stationary(1)
            .move(0, firstPoint, fixture.window)
            .move(1, secondPoint, fixture.window)
            .commit());
    flushTouchEvents(*fixture.window);

    QVERIFY(!valuesApproximatelyEqual(
        imageDocument->zoomPercent(), replacementZoomPercentBeforeFreshUpdate));
    QCOMPARE(imageDocument->zoomMode(), KiriImageDocument::ZoomMode::Manual);

    QVERIFY(freshSequence.stationary(0)
            .stationary(1)
            .release(0, firstPoint, fixture.window)
            .release(1, secondPoint, fixture.window)
            .commit());
    flushTouchEvents(*fixture.window);
}

void TestMainWindowToolBar::fullscreenChromeProjectionRendersImmediately()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));

    QQuickItem* toolbar = findQuickItem(fixture.window, QStringLiteral("mainImageToolBar"));
    QVERIFY(toolbar != nullptr);

    fixture.window->setVisibility(QWindow::FullScreen);
    QTRY_COMPARE(fixture.window->visibility(), QWindow::FullScreen);
    QTRY_VERIFY(fixture.windowShell->fullscreen());
    QTRY_VERIFY(fixture.windowShell->pointerHidden());
    QTRY_VERIFY(fixture.windowShell->toolbarRevealed());
    QTRY_VERIFY(toolbar->isVisible());

    moveMouse(fixture.window, QPoint(fixture.window->width() / 2, fixture.window->height() / 2));
    QTRY_VERIFY(!fixture.windowShell->pointerHidden());
}

void TestMainWindowToolBar::fullscreenCursorShowsThatImageCanBeDragged()
{
    kiriview::TestSupport::ManualTimerScheduler timerScheduler;
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture(QUrl(), timerScheduler.scheduler());
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(480, 360));
    openSourceUrl(fixture, imageSourcePath);
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    QTRY_VERIFY(documentSession->activeImageReady());
    KiriImageDocument* imageDocument = documentSession->imageDocument();

    fixture.window->setVisibility(QWindow::FullScreen);
    QTRY_VERIFY(fixture.windowShell->fullscreen());
    imageDocument->requestManualZoomPercent(imageDocument->maximumManualZoomPercent());
    QTRY_VERIFY(imageDocument->viewportPannable());

    const QPoint center(fixture.window->width() / 2, fixture.window->height() / 2);
    moveMouse(fixture.window, center);
    moveMouse(fixture.window, center + QPoint(5, 5));
    QTRY_VERIFY(!fixture.windowShell->pointerHidden());
    QTRY_COMPARE(fixture.window->cursor().shape(), Qt::OpenHandCursor);

    // Rescheduling destroys older timers, so only the timers this movement creates are safe to use.
    const std::size_t firstNewTimer = timerScheduler.timerCount();
    moveMouse(fixture.window, center);
    for (std::size_t index = firstNewTimer; index < timerScheduler.timerCount(); ++index) {
        timerScheduler.timerAt(index).fire();
    }
    QVERIFY(fixture.windowShell->pointerHidden());
    QTRY_COMPARE(fixture.window->cursor().shape(), Qt::BlankCursor);
    QVERIFY(fixture.windowShell->pointerHidden());

    moveMouse(fixture.window, center + QPoint(5, 5));
    QTRY_VERIFY(!fixture.windowShell->pointerHidden());
    QTRY_COMPARE(fixture.window->cursor().shape(), Qt::OpenHandCursor);
}

void TestMainWindowToolBar::fullscreenPointerMovementRevealsVideoControls()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    toolbarVideoMediaBackendFactoryOverride = []() {
        return std::make_unique<ReadyVideoMediaBackend>(
            ReadyVideoMediaBackend::Playback::FollowsCommands);
    };
    const auto restoreBackend = qScopeGuard([]() { toolbarVideoMediaBackendFactoryOverride = {}; });
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    openSourceUrl(fixture, videoSourcePath);
    const KiriVideoPlaybackControls* playback
        = findDocumentSession(fixture.window)->videoDocument()->playbackControls();
    QTRY_VERIFY(playback->playing());

    fixture.window->setVisibility(QWindow::FullScreen);
    QTRY_VERIFY(fixture.windowShell->fullscreen());
    QTest::qWait(0);
    if (playback->fixedMode()) {
        QSKIP("The screen is too narrow for floating playback controls.");
    }
    moveMouse(fixture.window, QPoint(300, 300));
    QTRY_VERIFY(!playback->shown());

    moveMouse(fixture.window, QPoint(310, 310));
    QVERIFY(playback->shown());
}

void TestMainWindowToolBar::fullscreenReusesSingleToolbarAndHidesApplicationMenuButton()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_COMPARE(controlToolBars(fixture.window).size(), 1);
    QQuickItem* windowedToolbar = controlToolBars(fixture.window).constFirst();

    fixture.window->setVisibility(QWindow::FullScreen);
    QTRY_COMPARE(fixture.window->visibility(), QWindow::FullScreen);

    QTRY_COMPARE(controlToolBars(fixture.window).size(), 1);
    QCOMPARE(controlToolBars(fixture.window).constFirst(), windowedToolbar);
    QVERIFY(windowedToolbar->isVisible());

    const QList<QQuickItem*> visibleApplicationMenuButtons
        = visibleItemsByObjectName(fixture.window, QStringLiteral("toolbarApplicationMenuButton"));
    QVERIFY(visibleApplicationMenuButtons.isEmpty());
}

void TestMainWindowToolBar::fullscreenToolbarStaysWhileFitMenuIsOpen()
{
    kiriview::TestSupport::ManualTimerScheduler timerScheduler;
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture(QUrl(), timerScheduler.scheduler());
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    openSourceUrl(fixture, imageSourcePath);
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    QTRY_VERIFY(documentSession->activeImageReady());

    fixture.window->setVisibility(QWindow::FullScreen);
    QTRY_VERIFY(fixture.windowShell->fullscreen());
    QVERIFY(fixture.windowShell->toolbarRevealed());

    QList<QQuickItem*> buttons;
    QTRY_COMPARE(
        (buttons = visibleItemsByObjectName(fixture.window, QStringLiteral("fitModeMenuButton")))
            .size(),
        1);
    clickItem(fixture.window, buttons.constFirst(), Qt::LeftButton);
    const auto openMenuItems = [&fixture]() {
        return visibleItemsByObjectName(fixture.window, QStringLiteral("fitWidthMenuItem"));
    };
    QTRY_COMPARE(openMenuItems().size(), 1);

    // Rescheduling destroys older timers, so only the timers this movement creates are safe to use.
    const auto letPointerIdle = [&]() {
        const std::size_t firstNewTimer = timerScheduler.timerCount();
        fixture.windowShell->reportPointerMoved(false);
        for (std::size_t index = firstNewTimer; index < timerScheduler.timerCount(); ++index) {
            timerScheduler.timerAt(index).fire();
        }
        QCoreApplication::processEvents();
    };
    letPointerIdle();
    QVERIFY(fixture.windowShell->toolbarRevealed());
    QCOMPARE(openMenuItems().size(), 1);

    clickItem(fixture.window, openMenuItems().constFirst(), Qt::LeftButton);
    QTRY_COMPARE(openMenuItems().size(), 0);
    letPointerIdle();
    QTRY_VERIFY(!fixture.windowShell->toolbarRevealed());
}

void TestMainWindowToolBar::spaceActivatesControlWithKeyboardFocus()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory
        = createDirectoryCollection(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    openSourceUrl(fixture, sourcePath);
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    const auto showsPage = [documentSession](int number) {
        return documentSession->activeImageReady()
            && documentSession->activeNavigationCurrentNumber() == number;
    };
    QTRY_VERIFY(showsPage(1));
    QQuickItem* viewport = findQuickItem(fixture.window, QStringLiteral("imageViewport"));
    QQuickItem* previousButton
        = findQuickItem(fixture.window, QStringLiteral("leftPageNavigationButton"));
    QVERIFY(viewport != nullptr);
    QVERIFY(previousButton != nullptr);

    viewport->forceActiveFocus(Qt::OtherFocusReason);
    QTest::keyClick(fixture.window, Qt::Key_Space);
    QTRY_VERIFY(showsPage(2));

    previousButton->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(fixture.window, Qt::Key_Space);
    QTRY_VERIFY(showsPage(1));

    viewport->forceActiveFocus(Qt::OtherFocusReason);
    QTest::keyClick(fixture.window, Qt::Key_Space);
    QTRY_VERIFY(showsPage(2));

    previousButton->forceActiveFocus(Qt::MouseFocusReason);
    QTest::keyClick(fixture.window, Qt::Key_Space);
    QTRY_VERIFY(showsPage(3));

    const QList<QQuickItem*> fitButtons
        = visibleItemsByObjectName(fixture.window, QStringLiteral("fitModeMenuButton"));
    QCOMPARE(fitButtons.size(), 1);
    fitButtons.constFirst()->forceActiveFocus(Qt::TabFocusReason);
    QTest::keyClick(fixture.window, Qt::Key_Space);
    QTRY_COMPARE(
        visibleItemsByObjectName(fixture.window, QStringLiteral("fitWidthMenuItem")).size(), 1);
    QVERIFY(showsPage(3));
}

void TestMainWindowToolBar::toolbarControlsShowKeyboardFocusInEveryColorScheme_data()
{
    viewerMessagesAreLegibleInEveryColorScheme_data();
}

void TestMainWindowToolBar::toolbarControlsShowKeyboardFocusInEveryColorScheme()
{
    QFETCH(QColor, background);
    QFETCH(QColor, text);

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QPalette previousPalette = QGuiApplication::palette();
    const QVariant previousColorScheme = qApp->property("KDE_COLOR_SCHEME_PATH");
    const auto restoreColors = qScopeGuard([&]() {
        qApp->setProperty("KDE_COLOR_SCHEME_PATH", previousColorScheme);
        QGuiApplication::setPalette(previousPalette);
    });
    QVERIFY(applyColorScheme(directory.filePath(QStringLiteral("test.colors")), background, text));

    QString archivePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createPortraitComicBookArchive(&archivePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));
    MainWindowFixture fixture = createMainWindowFixture(QUrl::fromLocalFile(archivePath));
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    QTRY_VERIFY(documentSession->activeImageReady());
    documentSession->imageDocument()->requestToggleTwoPageMode();
    QTRY_VERIFY(findQuickItem(fixture.window, QStringLiteral("imageViewport")) != nullptr);
    QQuickItem* viewport = findQuickItem(fixture.window, QStringLiteral("imageViewport"));

    const auto compareFocusRendering = [&](const QString& objectName) {
        constexpr double minimumContrast = 3.0;
        QList<QQuickItem*> controls;
        QTRY_COMPARE((controls = visibleItemsByObjectName(fixture.window, objectName)).size(), 1);
        QQuickItem* control = controls.constFirst();
        viewport->forceActiveFocus(Qt::OtherFocusReason);
        const QImage unfocused = fixture.window->grabWindow();
        control->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(control->hasActiveFocus());
        const double contrast
            = strongestRenderedChange(unfocused, fixture.window->grabWindow(), *control);
        QVERIFY2(contrast >= minimumContrast,
            qPrintable(QStringLiteral("%1 focus contrast %2").arg(objectName).arg(contrast)));
    };

    resizeWindow(fixture, QSize(1200, 800));
    QQuickItem* twoPageButton
        = findQuickItem(fixture.window, QStringLiteral("twoPageToolbarButton"));
    QVERIFY(twoPageButton != nullptr);
    QTRY_VERIFY(twoPageButton->property("checked").toBool());
    compareFocusRendering(QStringLiteral("twoPageToolbarButton"));
    compareFocusRendering(QStringLiteral("rightToLeftToolbarButton"));
    compareFocusRendering(QStringLiteral("fitModeMenuButton"));
}

void TestMainWindowToolBar::toolbarInputsExposeAccessibleNamesAndValues()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory
        = createDirectoryCollection(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    openSourceUrl(fixture, sourcePath);
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    QTRY_VERIFY(documentSession->activeImageReady());

    const auto visibleInterface = [&fixture](const QString& objectName) -> QAccessibleInterface* {
        const QList<QQuickItem*> items = visibleItemsByObjectName(fixture.window, objectName);
        return items.size() == 1 ? QAccessible::queryAccessibleInterface(items.constFirst())
                                 : nullptr;
    };
    QAccessibleInterface* pageNumber = visibleInterface(QStringLiteral("pageNumberField"));
    QAccessibleInterface* zoom = visibleInterface(QStringLiteral("zoomTextInput"));
    QAccessibleInterface* fitButton = visibleInterface(QStringLiteral("fitModeMenuButton"));
    QVERIFY(pageNumber != nullptr);
    QVERIFY(zoom != nullptr);
    QVERIFY(fitButton != nullptr);

    QVERIFY(!pageNumber->text(QAccessible::Name).isEmpty());
    const QString itemCount = findQuickItem(fixture.window, QStringLiteral("pageCountLabel"))
                                  ->property("text")
                                  .toString();
    QVERIFY(itemCount.toInt() > 1);
    QVERIFY(pageNumber->text(QAccessible::Description).contains(itemCount));
    const QAccessibleInterface* pageNavigation = pageNumber->parent();
    QVERIFY(pageNavigation != nullptr);
    for (int index = 0; index < pageNavigation->childCount(); ++index) {
        QVERIFY(pageNavigation->child(index)->text(QAccessible::Name) != QStringLiteral("/"));
    }

    KiriImageDocument* imageDocument = documentSession->imageDocument();
    const QString zoomName = zoom->text(QAccessible::Name);
    QVERIFY(!zoomName.isEmpty());
    for (const int percent : { 100, 150 }) {
        imageDocument->requestManualZoomPercent(percent);
        QTRY_COMPARE(qRound(imageDocument->zoomPercent()), percent);
        QCOMPARE(zoom->text(QAccessible::Name), zoomName);
        QVERIFY(zoom->valueInterface() != nullptr);
        QCOMPARE(zoom->valueInterface()->currentValue().toInt(), percent);
        QVERIFY(zoom->valueInterface()->minimumValue().toInt() < percent);
        QVERIFY(zoom->valueInterface()->maximumValue().toInt() > percent);
    }

    QSet<QString> fitNames;
    for (const KiriViewApplication::ActionId actionId : { KiriViewApplication::ViewFitAction,
             KiriViewApplication::ViewFitWidthAction, KiriViewApplication::ViewFitHeightAction }) {
        QAction* action = fixture.application->actionForId(actionId);
        QVERIFY(action != nullptr);
        action->trigger();
        const qsizetype previousCount = fitNames.size();
        QTRY_VERIFY((fitNames.insert(fitButton->text(QAccessible::Name)),
            fitNames.size() == previousCount + 1));
    }
}

void TestMainWindowToolBar::currentThumbnailIsAccessiblySelected()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory
        = createDirectoryCollection(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    openSourceUrl(fixture, sourcePath);
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    QTRY_VERIFY(documentSession->activeImageReady());
    fixture.application->actionForId(KiriViewApplication::ViewToggleThumbnailPanelAction)
        ->trigger();

    const auto thumbnail = [&fixture](int number) -> QAccessibleInterface* {
        const QList<QQuickItem*> items
            = visibleDelegatesByObjectName(fixture.window, QStringLiteral("thumbnailStripItem"));
        for (QQuickItem* item : items) {
            if (item->property("number").toInt() == number) {
                return QAccessible::queryAccessibleInterface(item);
            }
        }
        return nullptr;
    };
    const auto onlySelected = [&thumbnail](int selectedNumber) {
        for (int number = 1; number <= 3; ++number) {
            QAccessibleInterface* item = thumbnail(number);
            if (item == nullptr || !item->state().selectable
                || bool(item->state().selected) != (number == selectedNumber)) {
                return false;
            }
        }
        return true;
    };
    QTRY_VERIFY(onlySelected(1));

    QAccessibleActionInterface* thirdThumbnail = thumbnail(3)->actionInterface();
    QVERIFY(thirdThumbnail != nullptr);
    QVERIFY(thirdThumbnail->actionNames().contains(QAccessibleActionInterface::pressAction()));
    thirdThumbnail->doAction(QAccessibleActionInterface::pressAction());
    QTRY_COMPARE(documentSession->activeNavigationCurrentNumber(), 3);
    QTRY_VERIFY(onlySelected(3));
}

void TestMainWindowToolBar::shortcutConfigurationControlsHaveDistinctAccessibleNames()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    fixture.application->actionForId(KiriViewApplication::OptionsConfigureKeybindingAction)
        ->trigger();

    for (const QString& objectName : { QStringLiteral("shortcutConfigurationRow"),
             QStringLiteral("shortcutConfigurationEditButton") }) {
        QList<QQuickItem*> controls;
        QTRY_VERIFY(
            (controls = visibleDelegatesByObjectName(fixture.window, objectName)).size() > 1);
        QSet<QString> names;
        for (QQuickItem* control : std::as_const(controls)) {
            const QString name
                = QAccessible::queryAccessibleInterface(control)->text(QAccessible::Name);
            QVERIFY(!name.isEmpty());
            QVERIFY2(!names.contains(name), qPrintable(name));
            names.insert(name);
        }
    }

    QQuickItem* shortcutInput
        = findQuickItem(fixture.window, QStringLiteral("shortcutConfigurationTextArea"));
    clickItem(fixture.window,
        visibleDelegatesByObjectName(fixture.window, QStringLiteral("shortcutConfigurationRow"))
            .constFirst(),
        Qt::LeftButton);
    QVERIFY(shortcutInput != nullptr);
    QTRY_VERIFY(shortcutInput->isVisible());
    QVERIFY(
        !QAccessible::queryAccessibleInterface(shortcutInput)->text(QAccessible::Name).isEmpty());
}

void TestMainWindowToolBar::tabKeepsFocusedShortcutConfigurationRowInView()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    fixture.application->actionForId(KiriViewApplication::OptionsConfigureKeybindingAction)
        ->trigger();
    QObject* configurationDialog
        = findObject(fixture.window, QStringLiteral("shortcutConfigurationDialog"));
    QVERIFY(configurationDialog != nullptr);
    QTRY_VERIFY(configurationDialog->property("opened").toBool());
    QQuickItem* scrollView
        = findQuickItem(fixture.window, QStringLiteral("shortcutConfigurationScrollView"));
    QVERIFY(scrollView != nullptr);
    const auto sceneBounds = [](const QQuickItem* item) {
        return item->mapRectToScene(QRectF(0.0, 0.0, item->width(), item->height()));
    };

    qsizetype focusedRowCount = 0;
    for (int step = 0; step < 40; ++step) {
        QTest::keyClick(fixture.window, Qt::Key_Tab);
        const QQuickItem* focusedItem = fixture.window->activeFocusItem();
        QVERIFY(focusedItem != nullptr);
        if (!scrollView->isAncestorOf(focusedItem)) {
            continue;
        }
        ++focusedRowCount;
        const QRectF viewport = sceneBounds(scrollView).adjusted(-1.0, -1.0, 1.0, 1.0);
        QVERIFY(viewport.contains(sceneBounds(focusedItem)));
    }
    QVERIFY(focusedRowCount > 20);
}

void TestMainWindowToolBar::shortcutEditorKeepsRejectedAndUnconfirmedInput()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    fixture.application->actionForId(KiriViewApplication::OptionsConfigureKeybindingAction)
        ->trigger();
    QObject* configurationDialog
        = findObject(fixture.window, QStringLiteral("shortcutConfigurationDialog"));
    QObject* editorDialog = findObject(fixture.window, QStringLiteral("shortcutSlotEditorDialog"));
    QVERIFY(configurationDialog != nullptr);
    QVERIFY(editorDialog != nullptr);
    QTRY_VERIFY(configurationDialog->property("opened").toBool());

    const auto shortcuts = [&fixture]() {
        return fixture.application->programWideShortcutsForId(KiriViewApplication::FileOpenAction);
    };
    const QList<QKeySequence> originalShortcuts = shortcuts();
    clickItem(fixture.window,
        visibleDelegatesByObjectName(fixture.window, QStringLiteral("shortcutConfigurationRow"))
            .constFirst(),
        Qt::LeftButton);
    QTRY_VERIFY(editorDialog->property("opened").toBool());
    QQuickItem* input
        = findQuickItem(fixture.window, QStringLiteral("shortcutConfigurationTextArea"));
    QQuickItem* applyButton
        = findQuickItem(fixture.window, QStringLiteral("shortcutConfigurationApplyButton"));
    QQuickItem* message
        = findQuickItem(fixture.window, QStringLiteral("shortcutConfigurationMessage"));
    QVERIFY(input != nullptr);
    QVERIFY(applyButton != nullptr);
    QVERIFY(message != nullptr);
    QVERIFY(input->property("text").toString().startsWith(
        originalShortcuts.constFirst().toString(QKeySequence::PortableText)));
    QVERIFY(!message->isVisible());

    const auto applyKeepsEditorOpen = [&](const QString& text) {
        input->setProperty("text", text);
        QVERIFY(!message->isVisible());
        clickItem(fixture.window, applyButton, Qt::LeftButton);
        QTRY_VERIFY(message->isVisible());
        QVERIFY(editorDialog->property("opened").toBool());
        QCOMPARE(shortcuts(), originalShortcuts);
    };
    applyKeepsEditorOpen(QStringLiteral("Ctrl+"));
    applyKeepsEditorOpen(QStringLiteral("Ctrl+Q\nF1\nCtrl+G"));
    const auto sceneBottom
        = [](const QQuickItem* item) { return item->mapToScene(QPointF(0.0, item->height())).y(); };
    QTRY_VERIFY(sceneBottom(message) <= applyButton->mapToScene(QPointF()).y());
    applyKeepsEditorOpen(QStringLiteral("Ctrl+Q"));
    QVERIFY(message->property("text").toString().contains(QStringLiteral("Ctrl+Q")));
    applyKeepsEditorOpen(QStringLiteral("F1"));
    QVERIFY(message->property("text").toString().contains(QStringLiteral("F1")));

    clickItem(fixture.window, applyButton, Qt::LeftButton);
    QTRY_VERIFY(!editorDialog->property("visible").toBool());
    QCOMPARE(shortcuts(), QList<QKeySequence>({ QKeySequence(Qt::Key_F1) }));
}

void TestMainWindowToolBar::shortcutEditorRecordsKeysAndRestoresDefaults()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    fixture.application->actionForId(KiriViewApplication::OptionsConfigureKeybindingAction)
        ->trigger();
    QObject* configurationDialog
        = findObject(fixture.window, QStringLiteral("shortcutConfigurationDialog"));
    QObject* editorDialog = findObject(fixture.window, QStringLiteral("shortcutSlotEditorDialog"));
    QVERIFY(configurationDialog != nullptr);
    QVERIFY(editorDialog != nullptr);
    QTRY_VERIFY(configurationDialog->property("opened").toBool());
    clickItem(fixture.window,
        visibleDelegatesByObjectName(fixture.window, QStringLiteral("shortcutConfigurationRow"))
            .constFirst(),
        Qt::LeftButton);
    QTRY_VERIFY(editorDialog->property("opened").toBool());

    QQuickItem* input
        = findQuickItem(fixture.window, QStringLiteral("shortcutConfigurationTextArea"));
    QQuickItem* message
        = findQuickItem(fixture.window, QStringLiteral("shortcutConfigurationMessage"));
    QQuickItem* recordButton
        = findQuickItem(fixture.window, QStringLiteral("shortcutConfigurationRecordButton"));
    QQuickItem* defaultButton
        = findQuickItem(fixture.window, QStringLiteral("shortcutConfigurationDefaultButton"));
    QQuickItem* applyButton
        = findQuickItem(fixture.window, QStringLiteral("shortcutConfigurationApplyButton"));
    QVERIFY(input != nullptr);
    QVERIFY(message != nullptr);
    QVERIFY(recordButton != nullptr);
    QVERIFY(defaultButton != nullptr);
    QVERIFY(applyButton != nullptr);
    const auto text = [input]() { return input->property("text").toString(); };
    const QString defaultText = text();
    QVERIFY(!defaultButton->isEnabled());
    QCOMPARE(fixture.window->activeFocusItem(), recordButton);

    input->setProperty("text", QString());
    QVERIFY(defaultButton->isEnabled());
    QTest::keyClick(fixture.window, Qt::Key_Space);
    QTest::keyClick(fixture.window, Qt::Key_Control, Qt::ControlModifier);
    QCOMPARE(text(), QString());
    QTest::keyClick(fixture.window, Qt::Key_K, Qt::ControlModifier);
    QCOMPARE(text(), QStringLiteral("Ctrl+K"));
    QTest::keyClick(fixture.window, Qt::Key_J, Qt::ControlModifier);
    QCOMPARE(text(), QStringLiteral("Ctrl+K"));

    clickItem(fixture.window, recordButton, Qt::LeftButton);
    QTest::keyClick(fixture.window, Qt::Key_Q, Qt::ControlModifier);
    QCOMPARE(text(), QStringLiteral("Ctrl+K\nCtrl+Q"));
    clickItem(fixture.window, recordButton, Qt::LeftButton);
    QTest::keyClick(fixture.window, Qt::Key_K, Qt::ControlModifier);
    QCOMPARE(text(), QStringLiteral("Ctrl+K\nCtrl+Q"));

    clickItem(fixture.window, recordButton, Qt::LeftButton);
    QTest::keyClick(fixture.window, Qt::Key_Escape);
    QTest::keyClick(fixture.window, Qt::Key_J, Qt::ControlModifier);
    QCOMPARE(text(), QStringLiteral("Ctrl+K\nCtrl+Q"));
    QVERIFY(editorDialog->property("opened").toBool());

    clickItem(fixture.window, recordButton, Qt::LeftButton);
    QTest::keyClick(fixture.window, Qt::Key_Tab);
    QVERIFY(fixture.window->activeFocusItem() != recordButton);
    QCOMPARE(text(), QStringLiteral("Ctrl+K\nCtrl+Q"));

    for (const auto modifiers :
        { Qt::KeyboardModifiers(), Qt::KeyboardModifiers(Qt::ShiftModifier) }) {
        clickItem(fixture.window, input, Qt::LeftButton);
        QCOMPARE(fixture.window->activeFocusItem(), input);
        QTest::keyClick(fixture.window, Qt::Key_Tab, modifiers);
        QVERIFY(fixture.window->activeFocusItem() != input);
        QCOMPARE(text(), QStringLiteral("Ctrl+K\nCtrl+Q"));
    }

    QVERIFY(!message->isVisible());
    clickItem(fixture.window, recordButton, Qt::LeftButton);
    QTest::keyClick(fixture.window, Qt::Key_J);
    QTRY_VERIFY(message->isVisible());

    clickItem(fixture.window, defaultButton, Qt::LeftButton);
    QCOMPARE(text(), defaultText);
    QTRY_VERIFY(!message->isVisible());
    clickItem(fixture.window, recordButton, Qt::LeftButton);
    QTest::keyClick(fixture.window, Qt::Key_K, Qt::ControlModifier);
    clickItem(fixture.window, applyButton, Qt::LeftButton);
    QTRY_VERIFY(!editorDialog->property("visible").toBool());
    QVERIFY(fixture.application->programWideShortcutsForId(KiriViewApplication::FileOpenAction)
            .contains(QKeySequence(Qt::ControlModifier | Qt::Key_K)));
}

void TestMainWindowToolBar::toastStaysAboveVideoPlaybackControls_data()
{
    QTest::addColumn<QSize>("windowSize");
    QTest::addColumn<bool>("fixedControls");

    QTest::newRow("floating controls") << QSize(1200, 800) << false;
    QTest::newRow("fixed controls") << QSize(450, 600) << true;
}

void TestMainWindowToolBar::toastStaysAboveVideoPlaybackControls()
{
    QFETCH(QSize, windowSize);
    QFETCH(bool, fixedControls);

    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    toolbarVideoMediaBackendFactoryOverride
        = []() { return std::make_unique<ReadyVideoMediaBackend>(); };
    const auto restoreBackend = qScopeGuard([]() { toolbarVideoMediaBackendFactoryOverride = {}; });
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, windowSize);
    openSourceUrl(fixture, videoSourcePath);

    QQuickItem* controls = nullptr;
    QTRY_VERIFY((controls = visibleItemsByObjectName(
                     fixture.window, QStringLiteral("videoPlaybackControls"))
                        .value(0))
        != nullptr);
    QTRY_COMPARE(controls->property("fixedMode").toBool(), fixedControls);

    QTest::keyClick(fixture.window, Qt::Key_R);
    QTRY_VERIFY(fixture.windowShell->notificationActive());
    QQuickItem* toast = findQuickItem(fixture.window, QStringLiteral("toastNotification"));
    QVERIFY(toast != nullptr);
    QTRY_VERIFY(effectivelyVisible(toast));

    const auto sceneRect = [](const QQuickItem* item) {
        return item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
    };
    QTRY_VERIFY2(sceneRect(toast).bottom() <= sceneRect(controls).top(),
        qPrintable(QStringLiteral("toast bottom %1, controls top %2")
                .arg(sceneRect(toast).bottom())
                .arg(sceneRect(controls).top())));
    QVERIFY(sceneRect(toast).top() >= 0.0);
}

void TestMainWindowToolBar::tabFollowsVisualOrder_data()
{
    QTest::addColumn<int>("windowWidth");
    QTest::addColumn<Qt::LayoutDirection>("layoutDirection");

    QTest::newRow("labeled controls") << 1200 << Qt::LeftToRight;
    QTest::newRow("collapsed controls") << 360 << Qt::LeftToRight;
    QTest::newRow("overflowing controls") << 290 << Qt::LeftToRight;
    QTest::newRow("right-to-left layout") << 1200 << Qt::RightToLeft;
}

void TestMainWindowToolBar::tabFollowsVisualOrder()
{
    QFETCH(int, windowWidth);
    QFETCH(Qt::LayoutDirection, layoutDirection);

    const Qt::LayoutDirection previousDirection = QGuiApplication::layoutDirection();
    const auto restoreDirection = qScopeGuard(
        [previousDirection]() { QGuiApplication::setLayoutDirection(previousDirection); });
    QGuiApplication::setLayoutDirection(layoutDirection);

    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createPortraitComicBookArchive(&sourcePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(windowWidth, 800));
    openSourceUrl(fixture, sourcePath);
    const KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    QTRY_VERIFY(documentSession->activeImageReady());
    fixture.application->actionForId(KiriViewApplication::ViewToggleThumbnailPanelAction)
        ->trigger();
    QTRY_VERIFY(!visibleDelegatesByObjectName(fixture.window, QStringLiteral("thumbnailStripItem"))
            .isEmpty());

    QQuickItem* viewport = findQuickItem(fixture.window, QStringLiteral("imageViewport"));
    const QQuickItem* toolbar = findQuickItem(fixture.window, QStringLiteral("mainImageToolBar"));
    QVERIFY(viewport != nullptr);
    QVERIFY(toolbar != nullptr);
    viewport->forceActiveFocus(Qt::OtherFocusReason);
    QTest::keyClick(fixture.window, Qt::Key_Tab);
    QCOMPARE(fixture.window->activeFocusItem()->objectName(), QStringLiteral("thumbnailStripItem"));

    QStringList stops;
    QList<qreal> positions;
    constexpr int maximumTabStops = 20;
    for (int stop = 0; stop < maximumTabStops; ++stop) {
        QTest::keyClick(fixture.window, Qt::Key_Tab);
        const QQuickItem* item = fixture.window->activeFocusItem();
        QVERIFY(item != nullptr);
        if (item == viewport) {
            break;
        }
        QVERIFY2(toolbar->isAncestorOf(item), qPrintable(item->objectName()));
        stops.append(item->objectName());
        const qreal center = item->mapToScene(QPointF(item->width() / 2, 0)).x();
        positions.append(layoutDirection == Qt::LeftToRight ? center : -center);
    }
    QCOMPARE(fixture.window->activeFocusItem(), viewport);
    QVERIFY2(positions.size() >= 4, qPrintable(stops.join(QStringLiteral(", "))));
    QVERIFY2(std::is_sorted(positions.cbegin(), positions.cend()),
        qPrintable(stops.join(QStringLiteral(", "))));
}

void TestMainWindowToolBar::tabReentersVideoBeforePlaybackControls()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    toolbarVideoMediaBackendFactoryOverride
        = []() { return std::make_unique<ReadyVideoMediaBackend>(); };
    const auto restoreBackend = qScopeGuard([]() { toolbarVideoMediaBackendFactoryOverride = {}; });
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    openSourceUrl(fixture, videoSourcePath);

    QQuickItem* playButton = nullptr;
    QTRY_VERIFY((playButton = visibleItemsByObjectName(
                     fixture.window, QStringLiteral("videoPlaybackPlayPauseButton"))
                        .value(0))
        != nullptr);
    const QQuickItem* viewport = findQuickItem(fixture.window, QStringLiteral("videoViewport"));
    const QQuickItem* controls
        = findQuickItem(fixture.window, QStringLiteral("videoPlaybackControls"));
    QTRY_VERIFY(playButton->isEnabled());
    playButton->forceActiveFocus(Qt::TabFocusReason);

    QList<const QQuickItem*> stops;
    constexpr int maximumTabStops = 20;
    do {
        stops.append(fixture.window->activeFocusItem());
        QTest::keyClick(fixture.window, Qt::Key_Tab);
    } while (fixture.window->activeFocusItem() != playButton && stops.size() < maximumTabStops);
    QCOMPARE(fixture.window->activeFocusItem(), playButton);

    QCOMPARE(stops.value(1)->objectName(), QStringLiteral("videoPlaybackSlider"));
    QCOMPARE(stops.value(2)->objectName(), QStringLiteral("videoPlaybackMuteButton"));
    QVERIFY(viewport->contains(viewport->mapFromItem(stops.constLast(), QPointF(1, 1))));
    QVERIFY(!controls->isAncestorOf(stops.constLast()));
}

void TestMainWindowToolBar::videoTimelineTellsAssistiveTechnologyTheTime()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    toolbarVideoMediaBackendFactoryOverride
        = []() { return std::make_unique<ReadyVideoMediaBackend>(); };
    const auto restoreBackend = qScopeGuard([]() { toolbarVideoMediaBackendFactoryOverride = {}; });
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    openSourceUrl(fixture, videoSourcePath);
    KiriVideoPlaybackControls* playback
        = findDocumentSession(fixture.window)->videoDocument()->playbackControls();
    QTRY_VERIFY(playback->ready());
    playback->requestSeek(5000);

    QAccessibleInterface* slider = QAccessible::queryAccessibleInterface(
        findQuickItem(fixture.window, QStringLiteral("videoPlaybackSlider")));
    QVERIFY(slider != nullptr);
    QVERIFY(slider->valueInterface() != nullptr);
    QTRY_COMPARE(slider->valueInterface()->currentValue().toDouble(), 5.0);
    QCOMPARE(slider->valueInterface()->maximumValue().toDouble(), 20.0);
    const QString description = slider->text(QAccessible::Description);
    QVERIFY2(description.contains(playback->currentTimeText()), qPrintable(description));
    QVERIFY2(description.contains(playback->durationText()), qPrintable(description));
}

void TestMainWindowToolBar::toastIsAnnouncedToAssistiveTechnology()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    static QStringList announcements;
    announcements.clear();
    QAccessible::setActive(true);
    const auto previousHandler = QAccessible::installUpdateHandler([](QAccessibleEvent* event) {
        if (event->type() == QAccessible::Announcement) {
            announcements.append(static_cast<QAccessibleAnnouncementEvent*>(event)->message());
        }
    });
    const auto restoreHandler = qScopeGuard([previousHandler]() {
        QAccessible::installUpdateHandler(previousHandler);
        QAccessible::setActive(false);
    });

    fixture.windowShell->reportItemsDropped(2);
    const QString message = fixture.windowShell->notificationMessage();
    QVERIFY(!message.isEmpty());
    QTRY_COMPARE(announcements, QStringList({ message }));
    fixture.windowShell->reportItemsDropped(2);
    QTRY_COMPARE(announcements, QStringList({ message, message }));
}

void TestMainWindowToolBar::toastShowsMarkupInFileNameLiterally()
{
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);

    const auto shownTextWidth = [&](const QString& message) {
        Q_EMIT documentSession->fileDeletionFailed(message);
        QCoreApplication::processEvents();
        const QList<QQuickItem*> labels = visibleItemsByText(fixture.window, message);
        return labels.size() == 1 ? labels.constFirst()->property("contentWidth").toReal() : -1.0;
    };
    const qreal plainWidth = shownTextWidth(QStringLiteral("Cannot access a b.png"));
    QVERIFY(plainWidth > 0);
    QVERIFY(shownTextWidth(QStringLiteral("Cannot access a <u>b.png")) > plainWidth);
}

void TestMainWindowToolBar::viewportsNameTheCurrentMediaItem()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    const auto verifyViewport = [&fixture](const QString& sourcePath, const QString& objectName) {
        openSourceUrl(fixture, sourcePath);
        QQuickItem* viewport = nullptr;
        QTRY_VERIFY((viewport = findQuickItem(fixture.window, objectName)) != nullptr);
        QAccessibleInterface* accessible = QAccessible::queryAccessibleInterface(viewport);
        QVERIFY(accessible != nullptr);
        QCOMPARE(accessible->role(), QAccessible::Graphic);
        QTRY_VERIFY(
            accessible->text(QAccessible::Name).startsWith(QFileInfo(sourcePath).fileName()));
    };
    verifyViewport(imageSourcePath, QStringLiteral("imageViewport"));
    verifyViewport(videoSourcePath, QStringLiteral("videoSurface"));
}

void TestMainWindowToolBar::hiddenVideoControlsStayReachable()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    toolbarVideoMediaBackendFactoryOverride = []() {
        return std::make_unique<ReadyVideoMediaBackend>(
            ReadyVideoMediaBackend::Playback::FollowsCommands);
    };
    const auto restoreBackend = qScopeGuard([]() { toolbarVideoMediaBackendFactoryOverride = {}; });
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    openSourceUrl(fixture, videoSourcePath);
    const KiriVideoPlaybackControls* playback
        = findDocumentSession(fixture.window)->videoDocument()->playbackControls();
    QTRY_VERIFY(playback->playing());
    QTRY_VERIFY(!playback->fixedMode());

    QQuickItem* playButton
        = findQuickItem(fixture.window, QStringLiteral("videoPlaybackPlayPauseButton"));
    QVERIFY(playButton != nullptr);

    // A click leaves the focus on the button but must not keep the controls visible.
    clickItem(fixture.window, playButton, Qt::LeftButton);
    QTRY_VERIFY(!playback->playing());
    clickItem(fixture.window, playButton, Qt::LeftButton);
    QTRY_VERIFY(playback->playing());
    moveMouse(fixture.window, QPoint(600, 300));
    QTRY_VERIFY(!playback->shown());

    const QQuickItem* videoSurface = findQuickItem(fixture.window, QStringLiteral("videoSurface"));
    QTRY_COMPARE(fixture.window->activeFocusItem(), videoSurface);

    QTest::keyClick(fixture.window, Qt::Key_Tab);
    QVERIFY(playback->shown());
    QCOMPARE(fixture.window->activeFocusItem(), playButton);
}

void TestMainWindowToolBar::scanShortcutsNavigateFromVideo_data()
{
    QTest::addColumn<Qt::Key>("key");
    QTest::addColumn<Qt::KeyboardModifiers>("modifiers");
    QTest::addColumn<int>("expectedNumber");

    QTest::newRow("period") << Qt::Key_Period << Qt::KeyboardModifiers() << 3;
    QTest::newRow("space") << Qt::Key_Space << Qt::KeyboardModifiers() << 3;
    QTest::newRow("comma") << Qt::Key_Comma << Qt::KeyboardModifiers() << 1;
    QTest::newRow("shift space") << Qt::Key_Space << Qt::KeyboardModifiers(Qt::ShiftModifier) << 1;
}

void TestMainWindowToolBar::scanShortcutsNavigateFromVideo()
{
    QFETCH(Qt::Key, key);
    QFETCH(Qt::KeyboardModifiers, modifiers);
    QFETCH(int, expectedNumber);

    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    toolbarVideoMediaBackendFactoryOverride
        = []() { return std::make_unique<ReadyVideoMediaBackend>(); };
    const auto restoreBackend = qScopeGuard([]() { toolbarVideoMediaBackendFactoryOverride = {}; });
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    openSourceUrl(fixture, videoSourcePath);
    const KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QTRY_VERIFY(documentSession->activeVideoReady());
    QTRY_COMPARE(documentSession->activeNavigationCurrentNumber(), 2);

    QTest::keyClick(fixture.window, key, modifiers);
    QTRY_COMPARE(documentSession->activeNavigationCurrentNumber(), expectedNumber);
}

void TestMainWindowToolBar::altArrowShortcutsSeekInVideo()
{
    QString imageSourcePath;
    QString videoSourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> mediaDirectory
        = createMediaDirectory(&imageSourcePath, &videoSourcePath, &errorString);
    QVERIFY2(mediaDirectory != nullptr, qPrintable(errorString));

    toolbarVideoMediaBackendFactoryOverride
        = []() { return std::make_unique<ReadyVideoMediaBackend>(); };
    const auto restoreBackend = qScopeGuard([]() { toolbarVideoMediaBackendFactoryOverride = {}; });
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    openSourceUrl(fixture, videoSourcePath);
    const KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QTRY_VERIFY(documentSession->activeVideoReady());
    const KiriVideoPlaybackControls* playback
        = documentSession->videoDocument()->playbackControls();
    QTRY_VERIFY(playback->timelineInteractive());
    QCOMPARE(playback->sliderValueMsec(), 0.0);

    QTest::keyClick(fixture.window, Qt::Key_Right, Qt::AltModifier);
    QTRY_COMPARE(playback->sliderValueMsec(), 5000.0);
    QTest::keyClick(fixture.window, Qt::Key_Left, Qt::AltModifier);
    QTRY_COMPARE(playback->sliderValueMsec(), 0.0);
    QTest::keyClick(fixture.window, Qt::Key_Up, Qt::AltModifier);
    QTRY_COMPARE(playback->sliderValueMsec(), playback->sliderMaximumMsec());
    QTest::keyClick(fixture.window, Qt::Key_Down, Qt::AltModifier);
    QTRY_COMPARE(playback->sliderValueMsec(), 0.0);
}

void TestMainWindowToolBar::thumbnailStripIsOneTabStopThatOpensThumbnails()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory
        = createDirectoryCollection(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    openSourceUrl(fixture, sourcePath);
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    const auto showsPage = [documentSession](int number) {
        return documentSession->activeImageReady()
            && documentSession->activeNavigationCurrentNumber() == number;
    };
    QTRY_VERIFY(showsPage(1));
    fixture.application->actionForId(KiriViewApplication::ViewToggleThumbnailPanelAction)
        ->trigger();
    QTRY_COMPARE(
        visibleDelegatesByObjectName(fixture.window, QStringLiteral("thumbnailStripItem")).size(),
        3);

    const auto focusedThumbnail = [&fixture]() {
        const QQuickItem* item = fixture.window->activeFocusItem();
        return item != nullptr && item->objectName() == QStringLiteral("thumbnailStripItem")
            ? item->property("number").toInt()
            : 0;
    };
    QQuickItem* viewport = findQuickItem(fixture.window, QStringLiteral("imageViewport"));
    QVERIFY(viewport != nullptr);
    viewport->forceActiveFocus(Qt::OtherFocusReason);

    constexpr int maximumTabStops = 60;
    for (int stop = 0; stop < maximumTabStops && focusedThumbnail() == 0; ++stop) {
        QTest::keyClick(fixture.window, Qt::Key_Tab);
    }
    QCOMPARE(focusedThumbnail(), 1);

    QTest::keyClick(fixture.window, Qt::Key_Right);
    QCOMPARE(focusedThumbnail(), 2);
    QVERIFY(showsPage(1));
    QTest::keyClick(fixture.window, Qt::Key_Return);
    QTRY_VERIFY(showsPage(2));
    QCOMPARE(focusedThumbnail(), 2);

    QTest::keyClick(fixture.window, Qt::Key_Right);
    QCOMPARE(focusedThumbnail(), 3);
    QTest::keyClick(fixture.window, Qt::Key_Space);
    QTRY_VERIFY(showsPage(3));
    QCOMPARE(focusedThumbnail(), 3);

    QTest::keyClick(fixture.window, Qt::Key_Home);
    QTRY_VERIFY(showsPage(1));
    QTRY_COMPARE(focusedThumbnail(), 1);
    QTest::keyClick(fixture.window, Qt::Key_Space);
    QVERIFY(showsPage(1));

    QTest::keyClick(fixture.window, Qt::Key_Right);
    QCOMPARE(focusedThumbnail(), 2);
    QTest::keyClick(fixture.window, Qt::Key_Tab);
    QCOMPARE(focusedThumbnail(), 0);
    QTest::keyClick(fixture.window, Qt::Key_Backtab, Qt::ShiftModifier);
    QCOMPARE(focusedThumbnail(), 1);
    QTest::keyClick(fixture.window, Qt::Key_Right);
    QTest::keyClick(fixture.window, Qt::Key_Backtab, Qt::ShiftModifier);
    QCOMPARE(focusedThumbnail(), 0);

    viewport->forceActiveFocus(Qt::OtherFocusReason);
    QTest::keyClick(fixture.window, Qt::Key_Right);
    QTRY_VERIFY(showsPage(2));
}

void TestMainWindowToolBar::thumbnailsShowKeyboardFocusInEveryColorScheme_data()
{
    viewerMessagesAreLegibleInEveryColorScheme_data();
}

void TestMainWindowToolBar::thumbnailsShowKeyboardFocusInEveryColorScheme()
{
    QFETCH(QColor, background);
    QFETCH(QColor, text);

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QPalette previousPalette = QGuiApplication::palette();
    const QVariant previousColorScheme = qApp->property("KDE_COLOR_SCHEME_PATH");
    const auto restoreColors = qScopeGuard([&]() {
        qApp->setProperty("KDE_COLOR_SCHEME_PATH", previousColorScheme);
        QGuiApplication::setPalette(previousPalette);
    });
    QVERIFY(applyColorScheme(directory.filePath(QStringLiteral("test.colors")), background, text));

    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory
        = createDirectoryCollection(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));
    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    openSourceUrl(fixture, sourcePath);
    KiriDocumentSession* documentSession = findDocumentSession(fixture.window);
    QVERIFY(documentSession != nullptr);
    QTRY_VERIFY(documentSession->activeImageReady());
    fixture.application->actionForId(KiriViewApplication::ViewToggleThumbnailPanelAction)
        ->trigger();
    QList<QQuickItem*> thumbnails;
    QTRY_COMPARE((thumbnails = visibleDelegatesByObjectName(
                      fixture.window, QStringLiteral("thumbnailStripItem")))
                     .size(),
        3);
    QQuickItem* viewport = findQuickItem(fixture.window, QStringLiteral("imageViewport"));
    QVERIFY(viewport != nullptr);
    constexpr int thumbnailLoadMilliseconds = 500;
    QTest::qWait(thumbnailLoadMilliseconds);

    for (QQuickItem* thumbnail : std::as_const(thumbnails)) {
        constexpr double minimumContrast = 3.0;
        viewport->forceActiveFocus(Qt::OtherFocusReason);
        const QImage unfocused = fixture.window->grabWindow();
        thumbnail->forceActiveFocus(Qt::TabFocusReason);
        QVERIFY(thumbnail->hasActiveFocus());
        const double contrast
            = strongestRenderedChange(unfocused, fixture.window->grabWindow(), *thumbnail);
        QVERIFY2(contrast >= minimumContrast,
            qPrintable(QStringLiteral("thumbnail %1 focus contrast %2")
                    .arg(thumbnail->property("number").toInt())
                    .arg(contrast)));
    }
}

void TestMainWindowToolBar::secondaryTextIsLegibleInEveryColorScheme_data()
{
    viewerMessagesAreLegibleInEveryColorScheme_data();
}

void TestMainWindowToolBar::secondaryTextIsLegibleInEveryColorScheme()
{
    QFETCH(QColor, background);
    QFETCH(QColor, text);

    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    const QPalette previousPalette = QGuiApplication::palette();
    const QVariant previousColorScheme = qApp->property("KDE_COLOR_SCHEME_PATH");
    const auto restoreColors = qScopeGuard([&]() {
        qApp->setProperty("KDE_COLOR_SCHEME_PATH", previousColorScheme);
        QGuiApplication::setPalette(previousPalette);
    });
    QVERIFY(applyColorScheme(directory.filePath(QStringLiteral("test.colors")), background, text));
    const QString imagePath = directory.filePath(QStringLiteral("image.png"));
    QVERIFY(writeTestPng(imagePath));

    MainWindowFixture fixture = createMainWindowFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    resizeWindow(fixture, QSize(1200, 800));
    const auto firstVisibleItem = [&fixture](const QString& objectName) {
        const QList<QQuickItem*> items = visibleDelegatesByObjectName(fixture.window, objectName);
        return items.isEmpty() ? nullptr : items.constFirst();
    };
    const auto report = [&](const QString& objectName) {
        QQuickItem* item = firstVisibleItem(objectName);
        return item == nullptr ? QStringLiteral("not visible")
                               : illegibleTextReport(*fixture.window, *item);
    };

    fixture.application->actionForId(KiriViewApplication::ViewToggleInfoPanelAction)->trigger();
    QTRY_COMPARE(report(QStringLiteral("infoPanel")), QString());
    openSourceUrl(fixture, imagePath);
    QTRY_VERIFY(findDocumentSession(fixture.window)->activeImageReady());
    QTRY_COMPARE(report(QStringLiteral("infoPanel")), QString());

    fixture.application->actionForId(KiriViewApplication::OptionsConfigureKeybindingAction)
        ->trigger();
    QTRY_COMPARE(report(QStringLiteral("shortcutConfigurationRow")), QString());
    QVERIFY(QMetaObject::invokeMethod(
        findObject(fixture.window, QStringLiteral("shortcutConfigurationDialog")), "close"));
    QTRY_VERIFY(!fixture.window->property("helpDialogOpen").toBool());

    fixture.application->actionForId(KiriViewApplication::HelpShortcutsAction)->trigger();
    QTRY_COMPARE(report(QStringLiteral("shortcutDelegate")), QString());
}

QTEST_MAIN(TestMainWindowToolBar)

#include "tst_mainwindowtoolbar.moc"
