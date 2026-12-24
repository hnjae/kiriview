// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "facade/kiridocumentsession.h"
#include "localization/localization.h"

#include "qml_component_test_support.h"

#include <KLocalizedQmlContext>
#include <QAbstractItemModel>
#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QImage>
#include <QObject>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickView>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QtQml/qqml.h>
#include <cmath>
#include <memory>
#include <vector>

struct ThumbnailDemandReport
{
    quint64 navigationGeneration = 0;
    qsizetype demandCount = 0;
};

class RecordingKiriDocumentSession : public KiriDocumentSession
{
    Q_OBJECT

public:
    explicit RecordingKiriDocumentSession(QObject* parent = nullptr)
        : KiriDocumentSession(parent)
    {
    }

    Q_INVOKABLE bool replaceActiveNavigationThumbnailDemandSnapshot(
        quint64 navigationGeneration, const QVariantList& demands)
    {
        m_thumbnailDemandReports.push_back({ navigationGeneration, demands.size() });
        return KiriDocumentSession::replaceActiveNavigationThumbnailDemandSnapshot(
            navigationGeneration, demands);
    }

    [[nodiscard]] const std::vector<ThumbnailDemandReport>& thumbnailDemandReports() const
    {
        return m_thumbnailDemandReports;
    }

    [[nodiscard]] bool hasThumbnailDemandReport(
        std::size_t fromIndex, quint64 navigationGeneration, bool requireDemands) const
    {
        Q_ASSERT(m_thumbnailDemandReports.size() >= fromIndex);
        for (std::size_t index = fromIndex; index < m_thumbnailDemandReports.size(); ++index) {
            const ThumbnailDemandReport& report = m_thumbnailDemandReports.at(index);
            if (report.navigationGeneration == navigationGeneration
                && (report.demandCount > 0) == requireDemands) {
                return true;
            }
        }
        return false;
    }

private:
    std::vector<ThumbnailDemandReport> m_thumbnailDemandReports;
};

class TestThumbnailPanel : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void visibleMainNavigationKeepsScrollPosition();
    void adjacentMainNavigationRevealsSelectedThumbnail();
    void largeJumpNavigationRevealsSelectedThumbnail();
    void visibleThumbnailClickDispatchesWithoutScrollMovement();
    void scrolledThumbnailClickDispatchesWithoutScrollMovement();
    void delegateReportsThumbnailDemandThroughSessionModel();
    void hidingWithdrawsAndReopeningReplacesThumbnailDemandWindow();
    void arrowKeysMoveFocusAndKeepItVisible();
};

namespace {
constexpr int testImageCount = 18;
constexpr int panelWidth = 360;
constexpr int panelHeight = 96;
constexpr double fuzzyPixel = 0.75;

struct ThumbnailPanelFixture
{
    std::unique_ptr<QQmlComponent> component;
    std::unique_ptr<QQuickView> view;
    std::unique_ptr<QTemporaryDir> directory;
    KiriDocumentSession* documentSession = nullptr;
    RecordingKiriDocumentSession* recordingDocumentSession = nullptr;
    QQuickItem* root = nullptr;
    QQuickItem* thumbnailPanel = nullptr;
    QQuickItem* thumbnailStrip = nullptr;
    QString errorString;

    bool isValid() const
    {
        return view != nullptr && root != nullptr && thumbnailPanel != nullptr
            && thumbnailStrip != nullptr && documentSession != nullptr
            && recordingDocumentSession != nullptr;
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
    qmlRegisterType<KiriDocumentSession>("org.hnjae.kiriview", 1, 0, "KiriDocumentSession");
    qmlRegisterType<RecordingKiriDocumentSession>(
        "org.hnjae.kiriview.tests", 1, 0, "RecordingKiriDocumentSession");
    registered = true;
}

QString qmlSourceImport()
{
    const QString qmlPath = QDir(QStringLiteral(KIRIVIEW_TEST_SOURCE_DIR))
                                .absoluteFilePath(QStringLiteral("../../src/qml"));
    return QUrl::fromLocalFile(qmlPath).toString();
}

QString fixtureQml(const QString& sourceUrl)
{
    return QStringLiteral(R"(
import QtQuick
import org.hnjae.kiriview
import org.hnjae.kiriview.tests
import "%1" as KiriViewQml

Item {
    id: root

    width: %2
    height: %3

    RecordingKiriDocumentSession {
        id: documentSession
        objectName: "documentSession"
        sourceUrl: "%4"
    }

    KiriViewQml.ThumbnailPanel {
        id: thumbnailPanel

        anchors.fill: parent
        documentSession: documentSession
        objectName: "thumbnailPanel"
        viewerForegroundColor: "white"
        viewerSurfaceColor: "black"
    }
}
)")
        .arg(qmlSourceImport())
        .arg(panelWidth)
        .arg(panelHeight)
        .arg(sourceUrl);
}

bool writeTestImages(QTemporaryDir& directory, QString* firstImagePath, QString* errorString)
{
    QImage image(QSize(3, 2), QImage::Format_RGBA8888);
    image.fill(Qt::blue);

    for (int number = 1; number <= testImageCount; ++number) {
        const QString path
            = directory.filePath(QStringLiteral("%1.png").arg(number, 2, 10, QLatin1Char('0')));
        if (!image.save(path, "PNG")) {
            *errorString = QStringLiteral("failed to save test image %1").arg(path);
            return false;
        }
        if (number == 1) {
            *firstImagePath = path;
        }
    }

    return true;
}

ThumbnailPanelFixture createFixture()
{
    ThumbnailPanelFixture fixture;
    registerKiriViewQmlTypes();
    fixture.directory = std::make_unique<QTemporaryDir>();
    if (!fixture.directory->isValid()) {
        fixture.errorString = QStringLiteral("temporary image directory was not created");
        return fixture;
    }

    QString firstImagePath;
    if (!writeTestImages(*fixture.directory, &firstImagePath, &fixture.errorString)) {
        return fixture;
    }

    fixture.view = std::make_unique<QQuickView>();
    fixture.view->resize(panelWidth, panelHeight);
    fixture.view->setResizeMode(QQuickView::SizeRootObjectToView);
    addEnvironmentImportPaths(*fixture.view->engine());
    fixture.view->engine()->addImportPath(QDir(QStringLiteral(KIRIVIEW_TEST_SOURCE_DIR))
            .absoluteFilePath(QStringLiteral("../../src/qml")));
    KLocalization::setupLocalizedContext(fixture.view->engine());

    fixture.component = std::make_unique<QQmlComponent>(fixture.view->engine());
    fixture.component->setData(fixtureQml(QUrl::fromLocalFile(firstImagePath).toString()).toUtf8(),
        QUrl(QStringLiteral("memory:test_thumbnailpanel.qml")));
    if (!waitForQmlComponentReady(*fixture.component)) {
        fixture.errorString = QStringLiteral("QML component did not become ready");
        return fixture;
    }
    if (fixture.component->isError()) {
        fixture.errorString = fixture.component->errorString();
        return fixture;
    }

    QObject* createdRoot = fixture.component->create();
    if (createdRoot == nullptr) {
        fixture.errorString = fixture.component->errorString();
        return fixture;
    }

    fixture.root = qobject_cast<QQuickItem*>(createdRoot);
    if (fixture.root == nullptr) {
        fixture.errorString = QStringLiteral("fixture root is not a QQuickItem");
        delete createdRoot;
        return fixture;
    }

    fixture.view->setContent(QUrl(QStringLiteral("memory:test_thumbnailpanel.qml")),
        fixture.component.get(), createdRoot);
    fixture.view->show();
    QCoreApplication::processEvents();

    fixture.documentSession
        = fixture.root->findChild<KiriDocumentSession*>(QStringLiteral("documentSession"));
    fixture.recordingDocumentSession
        = fixture.root->findChild<RecordingKiriDocumentSession*>(QStringLiteral("documentSession"));
    fixture.thumbnailPanel = fixture.root->findChild<QQuickItem*>(QStringLiteral("thumbnailPanel"));
    fixture.thumbnailStrip = fixture.root->findChild<QQuickItem*>(QStringLiteral("thumbnailStrip"));
    if (!fixture.isValid()) {
        fixture.errorString = QStringLiteral("fixture did not create required objects");
    }
    return fixture;
}

double realProperty(const QObject& object, const char* name)
{
    return object.property(name).toDouble();
}

double itemStart(const QQuickItem& thumbnailStrip, int number)
{
    return (number - 1) * realProperty(thumbnailStrip, "itemPitch");
}

double contentX(const QQuickItem& thumbnailStrip)
{
    return realProperty(thumbnailStrip, "contentX");
}

bool nearlyEqual(double left, double right) { return std::abs(left - right) <= fuzzyPixel; }

bool waitForActiveNavigation(const KiriDocumentSession& documentSession, int current, int count)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < 10000) {
        if (documentSession.activeNavigationKnown()
            && documentSession.activeNavigationCurrentNumber() == current
            && documentSession.activeNavigationCount() == count) {
            return true;
        }
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    }

    return false;
}

bool waitForContentX(const QQuickItem& thumbnailStrip, double expected)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < 1000) {
        if (nearlyEqual(contentX(thumbnailStrip), expected)) {
            return true;
        }
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    }

    return false;
}

bool waitForThumbnailStripIdle(const QQuickItem& thumbnailStrip)
{
    constexpr int settledMs = 150;
    QElapsedTimer timer;
    timer.start();
    QElapsedTimer settled;
    settled.start();
    double position = contentX(thumbnailStrip);
    while (timer.elapsed() < 1000) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
        if (!nearlyEqual(contentX(thumbnailStrip), position)) {
            position = contentX(thumbnailStrip);
            settled.restart();
        } else if (settled.elapsed() >= settledMs) {
            return true;
        }
    }

    return false;
}

void setContentX(QQuickItem& thumbnailStrip, double value)
{
    thumbnailStrip.setProperty("contentX", value);
    QCoreApplication::processEvents();
}

bool currentThumbnailFullyVisible(const QQuickItem& thumbnailStrip)
{
    const int currentIndex = thumbnailStrip.property("currentIndex").toInt();
    if (currentIndex < 0) {
        return false;
    }

    const double start = currentIndex * realProperty(thumbnailStrip, "itemPitch");
    const double end = start + realProperty(thumbnailStrip, "delegateWidth");
    const double viewportStart = contentX(thumbnailStrip);
    const double viewportEnd = viewportStart + thumbnailStrip.width();
    return start >= viewportStart - fuzzyPixel && end <= viewportEnd + fuzzyPixel;
}

QQuickItem* thumbnailDelegateForNumber(QQuickItem& item, int number)
{
    if (item.objectName() == QStringLiteral("thumbnailStripItem")
        && item.property("number").toInt() == number) {
        return &item;
    }

    for (QQuickItem* child : item.childItems()) {
        if (QQuickItem* delegate = thumbnailDelegateForNumber(*child, number);
            delegate != nullptr) {
            return delegate;
        }
    }

    return nullptr;
}

int roleForName(const QAbstractItemModel& model, const QByteArray& name)
{
    return model.roleNames().key(name, -1);
}
}

void TestThumbnailPanel::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
    if (!qEnvironmentVariableIsSet("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }
}

void TestThumbnailPanel::init()
{
    QTest::failOnWarning(QRegularExpression(
        QStringLiteral(".*Created graphical object was not placed in the graphics scene.*")));
}

void TestThumbnailPanel::delegateReportsThumbnailDemandThroughSessionModel()
{
    ThumbnailPanelFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QVERIFY2(waitForActiveNavigation(*fixture.documentSession, 1, testImageCount),
        "active navigation did not become ready");

    QAbstractItemModel* model = fixture.documentSession->activeNavigationThumbnailModel();
    QVERIFY(model != nullptr);
    QCOMPARE(model->rowCount(), testImageCount);
    const int statusRole = roleForName(*model, QByteArrayLiteral("thumbnailStatus"));
    const int imageSourceRole = roleForName(*model, QByteArrayLiteral("thumbnailImageSource"));
    QVERIFY(statusRole >= 0);
    QVERIFY(imageSourceRole >= 0);

    const QModelIndex firstIndex = model->index(0, 0);
    QVERIFY(firstIndex.isValid());
    QTRY_VERIFY(model->data(firstIndex, statusRole).toInt()
        != static_cast<int>(KiriDocumentSession::ThumbnailResultStatus::NoThumbnailResult));

    const int firstStatus = model->data(firstIndex, statusRole).toInt();
    const QUrl firstThumbnailSource = model->data(firstIndex, imageSourceRole).toUrl();
    if (firstStatus
        == static_cast<int>(KiriDocumentSession::ThumbnailResultStatus::ReadyThumbnailResult)) {
        QVERIFY(firstThumbnailSource.toString().startsWith(
            QStringLiteral("image://kiriview-thumbnails/")));
    } else {
        QVERIFY(firstThumbnailSource.isEmpty());
    }

    QQuickItem* firstDelegate = nullptr;
    QTRY_VERIFY(
        (firstDelegate = thumbnailDelegateForNumber(*fixture.thumbnailStrip, 1)) != nullptr);
    QQuickItem* previewBox
        = firstDelegate->findChild<QQuickItem*>(QStringLiteral("thumbnailPreviewBox"));
    QVERIFY(previewBox != nullptr);
    QVERIFY(previewBox->width() > 0);
    QVERIFY(previewBox->height() > 0);
}

void TestThumbnailPanel::hidingWithdrawsAndReopeningReplacesThumbnailDemandWindow()
{
    ThumbnailPanelFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QVERIFY2(waitForActiveNavigation(*fixture.documentSession, 1, testImageCount),
        "active navigation did not become ready");

    QTRY_VERIFY(!fixture.recordingDocumentSession->thumbnailDemandReports().empty());
    QTRY_VERIFY(fixture.recordingDocumentSession->thumbnailDemandReports().back().demandCount > 0);

    const auto& initialReport = fixture.recordingDocumentSession->thumbnailDemandReports().back();
    const quint64 navigationGeneration = initialReport.navigationGeneration;
    QVERIFY(navigationGeneration > 0);
    const std::size_t firstHideReport
        = fixture.recordingDocumentSession->thumbnailDemandReports().size();

    fixture.thumbnailPanel->setVisible(false);

    QTRY_VERIFY(fixture.recordingDocumentSession->hasThumbnailDemandReport(
        firstHideReport, navigationGeneration, false));
    const std::size_t firstReopenReport
        = fixture.recordingDocumentSession->thumbnailDemandReports().size();

    fixture.thumbnailPanel->setVisible(true);

    QTRY_VERIFY(fixture.recordingDocumentSession->hasThumbnailDemandReport(
        firstReopenReport, navigationGeneration, true));
}

void TestThumbnailPanel::visibleMainNavigationKeepsScrollPosition()
{
    ThumbnailPanelFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QVERIFY2(waitForActiveNavigation(*fixture.documentSession, 1, testImageCount),
        "active navigation did not become ready");

    const double visibleScrollPosition = itemStart(*fixture.thumbnailStrip, 5);
    setContentX(*fixture.thumbnailStrip, visibleScrollPosition);
    QVERIFY2(waitForContentX(*fixture.thumbnailStrip, visibleScrollPosition),
        "thumbnail strip did not accept the initial scroll position");

    fixture.documentSession->openActiveNavigationAtNumber(7);
    QVERIFY2(waitForActiveNavigation(*fixture.documentSession, 7, testImageCount),
        "main-view navigation did not select the requested item");
    QVERIFY2(waitForThumbnailStripIdle(*fixture.thumbnailStrip),
        "thumbnail strip animation did not become idle");

    QVERIFY(currentThumbnailFullyVisible(*fixture.thumbnailStrip));
    QVERIFY2(nearlyEqual(contentX(*fixture.thumbnailStrip), visibleScrollPosition),
        qPrintable(QStringLiteral("contentX moved from %1 to %2")
                .arg(visibleScrollPosition)
                .arg(contentX(*fixture.thumbnailStrip))));
}

void TestThumbnailPanel::adjacentMainNavigationRevealsSelectedThumbnail()
{
    ThumbnailPanelFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QVERIFY2(waitForActiveNavigation(*fixture.documentSession, 1, testImageCount),
        "active navigation did not become ready");

    fixture.documentSession->openActiveNavigationAtNumber(10);
    QVERIFY2(waitForActiveNavigation(*fixture.documentSession, 10, testImageCount),
        "large jump did not select the setup item");
    QTRY_VERIFY(currentThumbnailFullyVisible(*fixture.thumbnailStrip));

    setContentX(*fixture.thumbnailStrip, 0.0);
    QVERIFY2(waitForContentX(*fixture.thumbnailStrip, 0.0),
        "thumbnail strip did not return to the leading edge");

    fixture.documentSession->openNextActiveNavigation();
    QVERIFY2(waitForActiveNavigation(*fixture.documentSession, 11, testImageCount),
        "adjacent navigation did not select the offscreen item");

    QTRY_VERIFY(currentThumbnailFullyVisible(*fixture.thumbnailStrip));
    QVERIFY(contentX(*fixture.thumbnailStrip) > 0.0);
}

void TestThumbnailPanel::largeJumpNavigationRevealsSelectedThumbnail()
{
    ThumbnailPanelFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QVERIFY2(waitForActiveNavigation(*fixture.documentSession, 1, testImageCount),
        "active navigation did not become ready");

    setContentX(*fixture.thumbnailStrip, 0.0);
    QVERIFY2(waitForContentX(*fixture.thumbnailStrip, 0.0),
        "thumbnail strip did not return to the leading edge");

    fixture.documentSession->openActiveNavigationAtNumber(16);
    QVERIFY2(waitForActiveNavigation(*fixture.documentSession, 16, testImageCount),
        "main-view navigation did not select the offscreen item");

    QTRY_VERIFY(currentThumbnailFullyVisible(*fixture.thumbnailStrip));
    QVERIFY(contentX(*fixture.thumbnailStrip) > 0.0);
}

void TestThumbnailPanel::visibleThumbnailClickDispatchesWithoutScrollMovement()
{
    ThumbnailPanelFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QVERIFY2(waitForActiveNavigation(*fixture.documentSession, 1, testImageCount),
        "active navigation did not become ready");

    const int clickedNumber = 6;
    const double visibleScrollPosition = itemStart(*fixture.thumbnailStrip, 4);
    setContentX(*fixture.thumbnailStrip, visibleScrollPosition);
    QVERIFY2(waitForContentX(*fixture.thumbnailStrip, visibleScrollPosition),
        "thumbnail strip did not accept the initial scroll position");

    QQuickItem* delegate = nullptr;
    QTRY_VERIFY(
        (delegate = thumbnailDelegateForNumber(*fixture.thumbnailStrip, clickedNumber)) != nullptr);
    const QPointF clickPosition
        = delegate->mapToScene(QPointF(delegate->width() / 2.0, delegate->height() / 2.0));
    QTest::mouseClick(fixture.view.get(), Qt::LeftButton, Qt::NoModifier, clickPosition.toPoint());

    QVERIFY2(waitForActiveNavigation(*fixture.documentSession, clickedNumber, testImageCount),
        "thumbnail click did not dispatch selection");
    QVERIFY2(waitForThumbnailStripIdle(*fixture.thumbnailStrip),
        "thumbnail strip animation did not become idle");

    QVERIFY(currentThumbnailFullyVisible(*fixture.thumbnailStrip));
    QVERIFY2(nearlyEqual(contentX(*fixture.thumbnailStrip), visibleScrollPosition),
        qPrintable(QStringLiteral("contentX moved from %1 to %2")
                .arg(visibleScrollPosition)
                .arg(contentX(*fixture.thumbnailStrip))));
}

void TestThumbnailPanel::scrolledThumbnailClickDispatchesWithoutScrollMovement()
{
    ThumbnailPanelFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QVERIFY2(waitForActiveNavigation(*fixture.documentSession, 1, testImageCount),
        "active navigation did not become ready");

    const int clickedNumber = 16;
    const double scrolledPosition = itemStart(*fixture.thumbnailStrip, 14);
    setContentX(*fixture.thumbnailStrip, scrolledPosition);
    QVERIFY2(waitForContentX(*fixture.thumbnailStrip, scrolledPosition),
        "thumbnail strip did not accept the user scroll position");

    QQuickItem* delegate = nullptr;
    QTRY_VERIFY(
        (delegate = thumbnailDelegateForNumber(*fixture.thumbnailStrip, clickedNumber)) != nullptr);
    const QPointF clickPosition
        = delegate->mapToScene(QPointF(delegate->width() / 2.0, delegate->height() / 2.0));
    QTest::mouseClick(fixture.view.get(), Qt::LeftButton, Qt::NoModifier, clickPosition.toPoint());

    QVERIFY2(waitForActiveNavigation(*fixture.documentSession, clickedNumber, testImageCount),
        "thumbnail click did not dispatch selection");
    QVERIFY2(waitForThumbnailStripIdle(*fixture.thumbnailStrip),
        "thumbnail strip animation did not become idle");

    QVERIFY(currentThumbnailFullyVisible(*fixture.thumbnailStrip));
    QVERIFY2(nearlyEqual(contentX(*fixture.thumbnailStrip), scrolledPosition),
        qPrintable(QStringLiteral("contentX moved from %1 to %2")
                .arg(scrolledPosition)
                .arg(contentX(*fixture.thumbnailStrip))));
}

void TestThumbnailPanel::arrowKeysMoveFocusAndKeepItVisible()
{
    ThumbnailPanelFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QVERIFY2(waitForActiveNavigation(*fixture.documentSession, 1, testImageCount),
        "active navigation did not become ready");
    fixture.view->requestActivate();
    QVERIFY(QTest::qWaitForWindowActive(fixture.view.get()));

    const auto focusedNumber = [&fixture]() {
        const QQuickItem* item = fixture.view->activeFocusItem();
        return item != nullptr && item->objectName() == QStringLiteral("thumbnailStripItem")
            ? item->property("number").toInt()
            : 0;
    };
    const auto fullyVisible = [&fixture](int number) {
        const double start
            = itemStart(*fixture.thumbnailStrip, number) - contentX(*fixture.thumbnailStrip);
        return start >= -fuzzyPixel
            && start + realProperty(*fixture.thumbnailStrip, "delegateWidth")
            <= fixture.thumbnailStrip->width() + fuzzyPixel;
    };

    QTRY_VERIFY(thumbnailDelegateForNumber(*fixture.thumbnailStrip, 1) != nullptr);
    QTRY_VERIFY(thumbnailDelegateForNumber(*fixture.thumbnailStrip, 1)->isEnabled());
    QTest::keyClick(fixture.view.get(), Qt::Key_Tab);
    QCOMPARE(focusedNumber(), 1);
    QTest::keyClick(fixture.view.get(), Qt::Key_Left);
    QCOMPARE(focusedNumber(), 1);

    for (int number = 2; number <= testImageCount; ++number) {
        QTest::keyClick(fixture.view.get(), Qt::Key_Right);
        QCOMPARE(focusedNumber(), number);
        QVERIFY(fullyVisible(number));
    }
    QTest::keyClick(fixture.view.get(), Qt::Key_Right);
    QCOMPARE(focusedNumber(), testImageCount);
    QCOMPARE(fixture.documentSession->activeNavigationCurrentNumber(), 1);

    fixture.documentSession->openActiveNavigationAtNumber(9);
    QVERIFY(waitForActiveNavigation(*fixture.documentSession, 9, testImageCount));
    QTRY_COMPARE(focusedNumber(), 9);
    QTRY_VERIFY(fullyVisible(9));
}

QTEST_MAIN(TestThumbnailPanel)

#include "tst_thumbnailpanel.moc"
