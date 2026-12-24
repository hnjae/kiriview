// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

void TestKiriDocumentSessionNavigation::emptySessionProjectsUnavailableActiveNavigation()
{
    FakeDirectMediaNavigationCandidateProvider directMediaNavigationProvider;
    std::unique_ptr<KiriDocumentSession> session = createSession(directMediaNavigationProvider);

    compareUnavailableActiveNavigation(*session);
}

void TestKiriDocumentSessionNavigation::openedEmptyDirectoryCollectionHasUnknownActiveNavigation()
{
    QTemporaryDir directory;
    QVERIFY(directory.isValid());
    FakeDirectMediaNavigationCandidateProvider directMediaNavigationProvider;
    std::unique_ptr<KiriDocumentSession> session
        = createSessionWithProvider(directMediaNavigationProvider.provider(), nullptr, nullptr, {},
            kiriview::TestSupport::staticImageDataDecoder(), {}, {}, {}, {},
            mediaEntrySourceFactoryForCandidates({}));

    session->setSourceUrl(localUrl(directory.path()));

    QTRY_COMPARE(session->imageDocument()->status(), KiriImageDocument::Status::Error);
    QVERIFY(!session->activeNavigationKnown());
    QCOMPARE(session->activeNavigationCurrentNumber(), 0);
    QCOMPARE(session->activeNavigationCount(), 0);
}

void TestKiriDocumentSessionNavigation::archiveNavigationContinuesFromDirectlyOpenedEmptyArchive()
{
    FakeDirectMediaNavigationCandidateProvider directMediaNavigationProvider;
    std::unique_ptr<KiriDocumentSession> session
        = createSessionWithProvider(directMediaNavigationProvider.provider(), nullptr, nullptr, {},
            kiriview::TestSupport::staticImageDataDecoder(), {}, {}, {}, {},
            mediaEntrySourceFactoryForCandidates({}));

    session->setSourceUrl(localUrl(QStringLiteral("/books/empty.cbz")));

    QTRY_COMPARE(session->imageDocument()->status(), KiriImageDocument::Status::Error);
    QVERIFY(session->imageDocument()->containerNavigationAvailable());
}

void TestKiriDocumentSessionNavigation::reopeningFailedArchiveReadsItAgain()
{
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/book.cbz"));
    const auto archiveReadable = std::make_shared<std::atomic_bool>(false);
    const auto mediaEntrySourceFactory
        = [archiveReadable](const kiriview::OpenedCollectionScopeLocation& openedScope,
              const kiriview::MediaEntrySourceOpenContext&)
        -> kiriview::MediaEntrySourceOpenResult {
        std::vector<kiriview::ImageDocumentPageCandidate> pages;
        if (*archiveReadable) {
            pages.push_back(kiriview::TestSupport::imageDocumentPageCandidate(
                kiriview::TestSupport::archivePageUrl(
                    openedScope.rootUrl(), QStringLiteral("page.png"))));
        }
        return kiriview::MediaEntrySourcePtr(
            std::make_shared<FakeOpenedCollectionMediaEntrySource>(std::move(pages)));
    };
    FakeDirectMediaNavigationCandidateProvider directMediaNavigationProvider;
    std::unique_ptr<KiriDocumentSession> session
        = createSessionWithProvider(directMediaNavigationProvider.provider(), nullptr, nullptr, {},
            kiriview::TestSupport::staticImageDataDecoder(), {}, {}, {}, {},
            mediaEntrySourceFactory);

    session->setSourceUrl(archiveUrl);
    QTRY_COMPARE(session->imageDocument()->status(), KiriImageDocument::Status::Error);

    *archiveReadable = true;
    session->setSourceUrl(archiveUrl);

    QTRY_VERIFY2(session->imageDocument()->status() == KiriImageDocument::Status::Ready,
        qPrintable(session->imageDocument()->errorString()));
    QCOMPARE(session->activeNavigationCount(), 1);
}

void TestKiriDocumentSessionNavigation::
    collectionNavigationContinuesPastUndecodableFirstPage_data()
{
    QTest::addColumn<bool>("reachedFromSiblingArchive");

    QTest::newRow("opened directly") << false;
    QTest::newRow("reached with Next Archive") << true;
}

void TestKiriDocumentSessionNavigation::collectionNavigationContinuesPastUndecodableFirstPage()
{
    QFETCH(bool, reachedFromSiblingArchive);

    const QUrl previousArchiveUrl = localUrl(QStringLiteral("/books/a.cbz"));
    const QUrl archiveUrl = localUrl(QStringLiteral("/books/b.cbz"));
    const std::optional<kiriview::OpenedCollectionScopeLocation> previousScope
        = kiriview::openedCollectionScopeLocationForLocalArchiveSource(
            kiriview::resolvedNavigationSource(previousArchiveUrl, {}));
    const std::optional<kiriview::OpenedCollectionScopeLocation> scope
        = kiriview::openedCollectionScopeLocationForLocalArchiveSource(
            kiriview::resolvedNavigationSource(archiveUrl, {}));
    QVERIFY(previousScope.has_value());
    QVERIFY(scope.has_value());
    const QUrl secondPageUrl
        = kiriview::TestSupport::archivePageUrl(scope->rootUrl(), QStringLiteral("page.png"));

    kiriview::TestSupport::FakeImageDocumentPageCandidateProvider pageCandidateProvider;
    pageCandidateProvider.setContainerCandidates(localUrl(QStringLiteral("/books/")),
        { kiriview::TestSupport::comicBookContainerCandidate(previousArchiveUrl),
            kiriview::TestSupport::comicBookContainerCandidate(archiveUrl) });
    const auto mediaEntrySourceFactory
        = [previousRootUrl = previousScope->rootUrl()](
              const kiriview::OpenedCollectionScopeLocation& openedScope,
              const kiriview::MediaEntrySourceOpenContext&)
        -> kiriview::MediaEntrySourceOpenResult {
        std::vector<kiriview::ImageDocumentPageCandidate> pages;
        if (openedScope.rootUrl() != previousRootUrl) {
            pages.push_back(kiriview::TestSupport::imageDocumentPageCandidate(
                kiriview::TestSupport::archivePageUrl(
                    openedScope.rootUrl(), QStringLiteral("broken.png"))));
        }
        pages.push_back(kiriview::TestSupport::imageDocumentPageCandidate(
            kiriview::TestSupport::archivePageUrl(
                openedScope.rootUrl(), QStringLiteral("page.png"))));
        return kiriview::MediaEntrySourcePtr(
            std::make_shared<FakeOpenedCollectionMediaEntrySource>(std::move(pages)));
    };
    FakeDirectMediaNavigationCandidateProvider directMediaNavigationProvider;
    std::unique_ptr<KiriDocumentSession> session
        = createSessionWithProvider(directMediaNavigationProvider.provider(), nullptr, nullptr,
            pageCandidateProvider.provider(), kiriview::TestSupport::staticImageDataDecoder(), {},
            {}, {}, {}, mediaEntrySourceFactory);

    if (reachedFromSiblingArchive) {
        session->setSourceUrl(previousArchiveUrl);
        QTRY_COMPARE(session->imageDocument()->status(), KiriImageDocument::Status::Ready);
        session->imageDocument()->openNextContainer();
    } else {
        session->setSourceUrl(archiveUrl);
    }

    QTRY_COMPARE(session->imageDocument()->status(), KiriImageDocument::Status::Error);
    QTRY_VERIFY(session->activeNavigationKnown());
    QCOMPARE(session->activeNavigationCurrentNumber(), 1);
    QCOMPARE(session->activeNavigationCount(), 2);
    QVERIFY(session->imageDocument()->containerNavigationAvailable());

    session->openNextActiveNavigation();

    QTRY_VERIFY2(session->imageDocument()->status() == KiriImageDocument::Status::Ready,
        qPrintable(session->imageDocument()->errorString()));
    QCOMPARE(session->imageDocument()->displayedUrl(), secondPageUrl);
    QCOMPARE(session->activeNavigationCurrentNumber(), 2);
}
