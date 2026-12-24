// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "document/imagedocumentnavigationcontroller.h"

#include "document/imagedocumentnavigationruntimeplan.h"
#include "document/imagedocumentstate.h"
#include "image_test_support.h"
#include "location/imagedocumentlocation.h"
#include "navigation/imagedocumentpagenavigationservice.h"
#include "presentation/imagespreadpresentationcontroller.h"

#include <QObject>
#include <QSize>
#include <QTest>
#include <QUrl>
#include <optional>
#include <utility>
#include <vector>

namespace {
using kiriview::TestSupport::archivePageUrl;
using kiriview::TestSupport::imageDocumentPageCandidate;
using kiriview::TestSupport::localUrl;
using kiriview::TestSupport::testImage;

using FakeCandidateProvider = kiriview::TestSupport::FakeImageDocumentPageCandidateProvider;

template <typename Operation>
const Operation* findOperation(const kiriview::ImageDocumentRuntimePlan& plan)
{
    for (const kiriview::ImageDocumentRuntimeOperation& operation : plan) {
        if (const auto* payload = std::get_if<Operation>(&operation)) {
            return payload;
        }
    }

    return nullptr;
}

class DocumentNavigationFixture
{
public:
    DocumentNavigationFixture()
        : navigation(candidateProvider.provider(),
              kiriview::ImageDocumentPageNavigationService::Callbacks {
                  [this](kiriview::ImageDocumentPageNavigationPlan plan) {
                      runtimePlans.push_back(kiriview::imageDocumentRuntimePlanForNavigationPlan(
                          plan, state.displayedOpenedCollectionScope()));
                  },
                  [this](kiriview::ImageDocumentPageNavigationCommit commit) {
                      if (commit.effects.empty()) {
                          return;
                      }
                      runtimePlans.push_back(kiriview::imageDocumentRuntimePlanForNavigationPlan(
                          commit.effects, state.displayedOpenedCollectionScope()));
                  },
                  {},
                  [](const QUrl& url) {
                      return kiriview::resolvedNavigationSource(
                          url, kiriview::NavigationSourceEntryFacts {});
                  },
              })
        , spread(state,
              kiriview::ImageSpreadPresentationController::Callbacks {
                  {},
                  {},
                  [this]() { return navigation.pageNavigationSnapshot(); },
                  {},
                  {},
                  {},
                  {},
              })
        , controller(state, navigation, spread,
              [this](kiriview::ImageDocumentRuntimeTransaction transaction) {
                  runtimePlans.push_back(std::move(transaction.plan));
              })
    {
    }

    void displayImage(const QUrl& url)
    {
        state.setSelectedTarget(kiriview::ImageDocumentSelectedTarget { url, {}, {} });
        state.setDisplayedImageLocation(kiriview::DisplayedImageLocation::fromUrl(url));
        state.setStatus(kiriview::ImageDocumentStatus::Ready);
        spread.commitPrimaryPageSlot(state.displayedImageLocation(), testImage().size());
    }

    void displayComicPage(
        const QUrl& url, const kiriview::OpenedCollectionScopeLocation& archiveCollection)
    {
        state.setSelectedTarget(
            kiriview::ImageDocumentSelectedTarget { url, {}, archiveCollection });
        state.setDisplayedImageLocation(
            kiriview::DisplayedImageLocation::fromOpenedCollectionScope(url, archiveCollection));
        state.setStatus(kiriview::ImageDocumentStatus::Ready);
        spread.commitPrimaryPageSlot(state.displayedImageLocation(), QSize(800, 1200));
    }

    QObject context;
    kiriview::ImageDocumentState state;
    FakeCandidateProvider candidateProvider;
    kiriview::ImageDocumentPageNavigationService navigation;
    kiriview::ImageSpreadPresentationController spread;
    kiriview::ImageDocumentNavigationController controller;
    std::vector<kiriview::ImageDocumentRuntimePlan> runtimePlans;
};
}

class TestImageDocumentNavigationController : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void updatePageNavigationUsesOpenedCollectionContext();
    void collectionSourceIdentityKeepsDisplayedPageNavigation();
    void updatePageNavigationIgnoresOrdinaryDirectImage();
    void updatePageNavigationRequiresPresentedImage();
    void stalePageNavigationCannotDispatchForOrdinaryDirectImage();
    void adjacentImageDocumentPageNavigationUsesOpenedCollectionContext();
    void adjacentPageNavigationContinuesWithoutReadyPage_data();
    void adjacentPageNavigationContinuesWithoutReadyPage();
    void pageSelectionDispatchesPageNavigationRuntimePlan();
    void spreadPageSelectionUsesStandardTargetLoad();
};

void TestImageDocumentNavigationController::updatePageNavigationUsesOpenedCollectionContext()
{
    DocumentNavigationFixture fixture;
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/book.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = kiriview::openedCollectionScopeLocationForLocalArchiveSource(
            kiriview::resolvedNavigationSource(archiveUrl, {}));
    QVERIFY(archiveCollection.has_value());
    const QUrl firstUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("01.png"));
    const QUrl secondUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("02.png"));
    fixture.candidateProvider.setOpenedCollectionCandidates(archiveCollection->rootUrl(),
        {
            imageDocumentPageCandidate(firstUrl),
            imageDocumentPageCandidate(secondUrl),
        });
    fixture.displayComicPage(firstUrl, *archiveCollection);

    fixture.controller.updatePageNavigation();

    QCOMPARE(fixture.controller.currentPageNumber(), 1);
    QCOMPARE(fixture.controller.pageCount(), 2);
}

void TestImageDocumentNavigationController::collectionSourceIdentityKeepsDisplayedPageNavigation()
{
    DocumentNavigationFixture fixture;
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/book.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = kiriview::openedCollectionScopeLocationForLocalArchiveSource(
            kiriview::resolvedNavigationSource(archiveUrl, {}));
    QVERIFY(archiveCollection.has_value());
    const QUrl firstUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("01.png"));
    const QUrl secondUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("02.png"));
    fixture.candidateProvider.setOpenedCollectionCandidates(archiveCollection->rootUrl(),
        {
            imageDocumentPageCandidate(firstUrl),
            imageDocumentPageCandidate(secondUrl),
        });
    fixture.state.setSelectedTarget(
        kiriview::ImageDocumentSelectedTarget { archiveUrl, {}, *archiveCollection });
    fixture.state.setDisplayedImageLocation(
        kiriview::DisplayedImageLocation::fromOpenedCollectionScope(firstUrl, *archiveCollection));
    fixture.state.setStatus(kiriview::ImageDocumentStatus::Ready);
    fixture.spread.commitPrimaryPageSlot(fixture.state.displayedImageLocation(), QSize(800, 1200));

    fixture.controller.updatePageNavigation();

    QCOMPARE(fixture.controller.currentPageNumber(), 1);
    QCOMPARE(fixture.controller.pageCount(), 2);

    fixture.controller.openImageAtPage(2);

    QCOMPARE(fixture.runtimePlans.size(), std::size_t(1));
    const auto* operation
        = findOperation<kiriview::LoadPageNavigationUrlOperation>(fixture.runtimePlans.front());
    QVERIFY(operation != nullptr);
    QCOMPARE(operation->target.url, secondUrl);
}

void TestImageDocumentNavigationController::updatePageNavigationIgnoresOrdinaryDirectImage()
{
    DocumentNavigationFixture fixture;
    const QUrl firstUrl = localUrl(QStringLiteral("/images/01.png"));
    const QUrl secondUrl = localUrl(QStringLiteral("/images/02.png"));
    fixture.candidateProvider.setDirectoryImages(localUrl(QStringLiteral("/images/")),
        {
            imageDocumentPageCandidate(firstUrl),
            imageDocumentPageCandidate(secondUrl),
        });
    fixture.displayImage(firstUrl);

    fixture.controller.updatePageNavigation();

    QCOMPARE(fixture.controller.currentPageNumber(), 0);
    QCOMPARE(fixture.controller.pageCount(), 0);
}

void TestImageDocumentNavigationController::updatePageNavigationRequiresPresentedImage()
{
    DocumentNavigationFixture fixture;
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/book.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = kiriview::openedCollectionScopeLocationForLocalArchiveSource(
            kiriview::resolvedNavigationSource(archiveUrl, {}));
    QVERIFY(archiveCollection.has_value());
    const QUrl firstUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("01.png"));
    const QUrl secondUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("02.png"));
    fixture.candidateProvider.setOpenedCollectionCandidates(archiveCollection->rootUrl(),
        {
            imageDocumentPageCandidate(firstUrl),
            imageDocumentPageCandidate(secondUrl),
        });
    fixture.state.setSelectedTarget(
        kiriview::ImageDocumentSelectedTarget { firstUrl, {}, *archiveCollection });
    fixture.state.setDisplayedImageLocation(
        kiriview::DisplayedImageLocation::fromOpenedCollectionScope(firstUrl, *archiveCollection));

    fixture.controller.updatePageNavigation();
    fixture.controller.openAdjacentPage(kiriview::NavigationDirection::Next);

    QCOMPARE(fixture.controller.currentPageNumber(), 0);
    QCOMPARE(fixture.controller.pageCount(), 0);
    QVERIFY(fixture.runtimePlans.empty());
}

void TestImageDocumentNavigationController::
    stalePageNavigationCannotDispatchForOrdinaryDirectImage()
{
    DocumentNavigationFixture fixture;
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/book.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = kiriview::openedCollectionScopeLocationForLocalArchiveSource(
            kiriview::resolvedNavigationSource(archiveUrl, {}));
    QVERIFY(archiveCollection.has_value());
    const QUrl firstPageUrl
        = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("01.png"));
    const QUrl secondPageUrl
        = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("02.png"));
    fixture.candidateProvider.setOpenedCollectionCandidates(archiveCollection->rootUrl(),
        {
            imageDocumentPageCandidate(firstPageUrl),
            imageDocumentPageCandidate(secondPageUrl),
        });
    fixture.displayComicPage(firstPageUrl, *archiveCollection);
    fixture.controller.updatePageNavigation();
    QCOMPARE(fixture.controller.pageCount(), 2);

    fixture.runtimePlans.clear();
    fixture.displayImage(localUrl(QStringLiteral("/images/01.png")));

    fixture.controller.openAdjacentPage(kiriview::NavigationDirection::Next);

    QVERIFY(fixture.runtimePlans.empty());
    QCOMPARE(fixture.controller.currentPageNumber(), 0);
    QCOMPARE(fixture.controller.pageCount(), 0);

    fixture.displayComicPage(firstPageUrl, *archiveCollection);
    fixture.controller.updatePageNavigation();
    QCOMPARE(fixture.controller.pageCount(), 2);
    fixture.runtimePlans.clear();
    fixture.displayImage(localUrl(QStringLiteral("/images/02.png")));

    fixture.controller.openImageAtPage(2);

    QVERIFY(fixture.runtimePlans.empty());
    QCOMPARE(fixture.controller.currentPageNumber(), 0);
    QCOMPARE(fixture.controller.pageCount(), 0);
}

void TestImageDocumentNavigationController::
    adjacentImageDocumentPageNavigationUsesOpenedCollectionContext()
{
    DocumentNavigationFixture fixture;
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/book.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = kiriview::openedCollectionScopeLocationForLocalArchiveSource(
            kiriview::resolvedNavigationSource(archiveUrl, {}));
    QVERIFY(archiveCollection.has_value());
    const QUrl firstUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("01.png"));
    const QUrl secondUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("02.png"));
    fixture.candidateProvider.setOpenedCollectionCandidates(archiveCollection->rootUrl(),
        {
            imageDocumentPageCandidate(firstUrl),
            imageDocumentPageCandidate(secondUrl),
        });
    fixture.displayComicPage(firstUrl, *archiveCollection);

    fixture.controller.openAdjacentPage(kiriview::NavigationDirection::Next);

    QCOMPARE(fixture.runtimePlans.size(), std::size_t(1));
    const auto* operation
        = findOperation<kiriview::LoadPageNavigationUrlOperation>(fixture.runtimePlans.front());
    QVERIFY(operation != nullptr);
    QCOMPARE(operation->target.url, secondUrl);
}

void TestImageDocumentNavigationController::adjacentPageNavigationContinuesWithoutReadyPage_data()
{
    QTest::addColumn<kiriview::ImageDocumentStatus>("status");
    QTest::addColumn<bool>("sourceIsCollection");

    QTest::newRow("loading page") << kiriview::ImageDocumentStatus::Loading << false;
    QTest::newRow("failed page") << kiriview::ImageDocumentStatus::Error << false;
    QTest::newRow("failed first page of opened collection")
        << kiriview::ImageDocumentStatus::Error << true;
}

void TestImageDocumentNavigationController::adjacentPageNavigationContinuesWithoutReadyPage()
{
    QFETCH(kiriview::ImageDocumentStatus, status);
    QFETCH(bool, sourceIsCollection);

    DocumentNavigationFixture fixture;
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/book.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = kiriview::openedCollectionScopeLocationForLocalArchiveSource(
            kiriview::resolvedNavigationSource(archiveUrl, {}));
    QVERIFY(archiveCollection.has_value());
    const QUrl firstUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("01.png"));
    const QUrl secondUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("02.png"));
    fixture.candidateProvider.setOpenedCollectionCandidates(archiveCollection->rootUrl(),
        {
            imageDocumentPageCandidate(firstUrl),
            imageDocumentPageCandidate(secondUrl),
        });
    fixture.displayComicPage(firstUrl, *archiveCollection);
    fixture.controller.updatePageNavigation();
    fixture.state.setSelectedTarget(kiriview::ImageDocumentSelectedTarget {
        sourceIsCollection ? archiveUrl : firstUrl, {}, *archiveCollection });
    fixture.state.setStatus(status);

    fixture.controller.openAdjacentPage(kiriview::NavigationDirection::Next);

    QCOMPARE(fixture.controller.currentPageNumber(), 2);
    QCOMPARE(fixture.controller.pageCount(), 2);
    QCOMPARE(fixture.runtimePlans.size(), std::size_t(1));
    const auto* operation
        = findOperation<kiriview::LoadPageNavigationUrlOperation>(fixture.runtimePlans.front());
    QVERIFY(operation != nullptr);
    QCOMPARE(operation->target.url, secondUrl);
}

void TestImageDocumentNavigationController::pageSelectionDispatchesPageNavigationRuntimePlan()
{
    DocumentNavigationFixture fixture;
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/book.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = kiriview::openedCollectionScopeLocationForLocalArchiveSource(
            kiriview::resolvedNavigationSource(archiveUrl, {}));
    QVERIFY(archiveCollection.has_value());
    const QUrl firstUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("01.png"));
    const QUrl secondUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("02.mp4"));
    fixture.candidateProvider.setOpenedCollectionCandidates(archiveCollection->rootUrl(),
        {
            imageDocumentPageCandidate(firstUrl),
            kiriview::ImageDocumentPageCandidate {
                secondUrl, QStringLiteral("02.mp4"), kiriview::ImageDocumentPageKind::Video },
        });
    fixture.displayComicPage(firstUrl, *archiveCollection);
    fixture.controller.updatePageNavigation();

    fixture.controller.openImageAtPage(2);

    QCOMPARE(fixture.runtimePlans.size(), std::size_t(1));
    const auto* operation
        = findOperation<kiriview::LoadPageNavigationUrlOperation>(fixture.runtimePlans.front());
    QVERIFY(operation != nullptr);
    QCOMPARE(operation->target.url, secondUrl);
    QCOMPARE(operation->target.kind, kiriview::ImageDocumentPageKind::Video);
    QCOMPARE(fixture.controller.currentPageNumber(), 2);
}

void TestImageDocumentNavigationController::spreadPageSelectionUsesStandardTargetLoad()
{
    DocumentNavigationFixture fixture;
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/book.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> archiveCollection
        = kiriview::openedCollectionScopeLocationForLocalArchiveSource(
            kiriview::resolvedNavigationSource(archiveUrl, {}));
    QVERIFY(archiveCollection.has_value());
    const QUrl firstUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("01.png"));
    const QUrl secondUrl = archivePageUrl(archiveCollection->rootUrl(), QStringLiteral("02.png"));
    fixture.candidateProvider.setOpenedCollectionCandidates(archiveCollection->rootUrl(),
        {
            imageDocumentPageCandidate(firstUrl),
            imageDocumentPageCandidate(secondUrl),
        });
    fixture.displayComicPage(firstUrl, *archiveCollection);
    fixture.controller.updatePageNavigation();
    fixture.spread.setTwoPageModeEnabled(true);

    fixture.controller.openImageAtPage(2);

    QCOMPARE(fixture.runtimePlans.size(), std::size_t(1));
    const auto* operation
        = findOperation<kiriview::LoadPageNavigationUrlOperation>(fixture.runtimePlans.front());
    QVERIFY(operation != nullptr);
    QCOMPARE(operation->target.url, secondUrl);
}

QTEST_GUILESS_MAIN(TestImageDocumentNavigationController)

#include "tst_imagedocumentnavigationcontroller.moc"
