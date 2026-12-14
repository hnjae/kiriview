// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "document/imagedocumentstate.h"
#include "document/imageopenapplicationplanapplier.h"

#include <QObject>
#include <QTest>
#include <QUrl>
#include <utility>
#include <variant>
#include <vector>

namespace {
QUrl localUrl(const QString& path) { return QUrl::fromLocalFile(path); }

kiriview::ImageDocumentSelectedTarget directTarget(
    const QUrl& url, kiriview::ImageDocumentPageKind kind = kiriview::ImageDocumentPageKind::Image)
{
    return { url, kind, {} };
}

template <typename Operation> bool hasOperation(const kiriview::ImageDocumentRuntimePlan& plan)
{
    for (const kiriview::ImageDocumentRuntimeOperation& operation : plan) {
        if (std::get_if<Operation>(&operation) != nullptr) {
            return true;
        }
    }
    return false;
}
}

class TestImageOpenApplicationPlanApplier : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void validPlanAppliesStateAndReturnsEffects();
    void invalidReadyWithErrorPlanReturnsErrorWithoutMutatingState();
    void invalidReadyWithEmptySourcePlanReturnsErrorWithoutMutatingState();
    void invalidReadyVideoSourceWithoutUnsupportedFlagReturnsErrorWithoutMutatingState();
    void invalidReadyWithUnrelatedContainerNavigationPlanReturnsErrorWithoutMutatingState();
    void invalidNullWithContainerNavigationPlanReturnsErrorWithoutMutatingState();
};

void TestImageOpenApplicationPlanApplier::validPlanAppliesStateAndReturnsEffects()
{
    kiriview::ImageDocumentState state;
    const QUrl imageUrl = localUrl(QStringLiteral("/images/page.png"));
    state.setLoading(true);
    state.setStatus(kiriview::ImageDocumentStatus::Loading);

    kiriview::ImageOpenApplicationPlan applicationPlan;
    applicationPlan.stateDelta.selectedTarget = directTarget(imageUrl);
    applicationPlan.stateDelta.displayedLocation
        = kiriview::DisplayedImageLocation::fromUrl(imageUrl);
    applicationPlan.stateDelta.containerNavigationUrl = QUrl();
    applicationPlan.stateDelta.loading = false;
    applicationPlan.stateDelta.status = kiriview::ImageDocumentStatus::Ready;
    applicationPlan.stateDelta.errorString = QString();
    applicationPlan.runtimePlan.push_back(kiriview::UpdatePageNavigationOperation {});

    const kiriview::ImageDocumentRuntimePlan plan
        = kiriview::applyImageOpenApplicationPlan(state, std::move(applicationPlan));

    QCOMPARE(state.sourceUrl(), imageUrl);
    QCOMPARE(state.displayedUrl(), imageUrl);
    QVERIFY(!state.loading());
    QCOMPARE(state.status(), kiriview::ImageDocumentStatus::Ready);
    QVERIFY(hasOperation<kiriview::UpdatePageNavigationOperation>(plan));
}

void TestImageOpenApplicationPlanApplier::
    invalidReadyWithErrorPlanReturnsErrorWithoutMutatingState()
{
    std::vector<kiriview::ImageDocumentChange> changes;
    kiriview::ImageDocumentState state(
        [&changes](kiriview::ImageDocumentChange change) { changes.push_back(change); });
    const QUrl sourceUrl = localUrl(QStringLiteral("/images/current.png"));
    state.setSelectedTarget(directTarget(sourceUrl));
    state.setLoading(true);
    state.setStatus(kiriview::ImageDocumentStatus::Loading);
    changes.clear();

    kiriview::ImageOpenApplicationPlan applicationPlan;
    applicationPlan.stateDelta.loading = false;
    applicationPlan.stateDelta.status = kiriview::ImageDocumentStatus::Ready;
    applicationPlan.stateDelta.errorString = QStringLiteral("late error");
    applicationPlan.runtimePlan.push_back(kiriview::UpdatePageNavigationOperation {});

    const kiriview::ImageOpenApplicationResult result
        = kiriview::tryApplyImageOpenApplicationPlan(state, std::move(applicationPlan));

    QCOMPARE(state.sourceUrl(), sourceUrl);
    QVERIFY(state.loading());
    QCOMPARE(state.status(), kiriview::ImageDocumentStatus::Loading);
    QVERIFY(state.errorString().isEmpty());
    QVERIFY(!result.has_value());
    QCOMPARE(result.error(), kiriview::ImageOpenApplicationError::InvalidFinalState);
    QVERIFY(changes.empty());
}

void TestImageOpenApplicationPlanApplier::
    invalidReadyWithEmptySourcePlanReturnsErrorWithoutMutatingState()
{
    std::vector<kiriview::ImageDocumentChange> changes;
    kiriview::ImageDocumentState state(
        [&changes](kiriview::ImageDocumentChange change) { changes.push_back(change); });
    const QUrl sourceUrl = localUrl(QStringLiteral("/images/current.png"));
    const QUrl displayedUrl = localUrl(QStringLiteral("/images/displayed.png"));
    state.setSelectedTarget(directTarget(sourceUrl));
    state.setDisplayedImageLocation(kiriview::DisplayedImageLocation::fromUrl(displayedUrl));
    state.setStatus(kiriview::ImageDocumentStatus::Loading);
    state.setLoading(true);
    changes.clear();

    kiriview::ImageOpenApplicationPlan applicationPlan;
    applicationPlan.stateDelta.selectedTarget = directTarget(QUrl());
    applicationPlan.stateDelta.loading = false;
    applicationPlan.stateDelta.status = kiriview::ImageDocumentStatus::Ready;
    applicationPlan.stateDelta.errorString = QString();
    applicationPlan.runtimePlan.push_back(kiriview::UpdatePageNavigationOperation {});

    const kiriview::ImageOpenApplicationResult result
        = kiriview::tryApplyImageOpenApplicationPlan(state, std::move(applicationPlan));

    QCOMPARE(state.sourceUrl(), sourceUrl);
    QCOMPARE(state.displayedUrl(), displayedUrl);
    QVERIFY(state.loading());
    QCOMPARE(state.status(), kiriview::ImageDocumentStatus::Loading);
    QVERIFY(!result.has_value());
    QCOMPARE(result.error(), kiriview::ImageOpenApplicationError::InvalidFinalState);
    QVERIFY(changes.empty());
}

void TestImageOpenApplicationPlanApplier::
    invalidReadyVideoSourceWithoutUnsupportedFlagReturnsErrorWithoutMutatingState()
{
    std::vector<kiriview::ImageDocumentChange> changes;
    kiriview::ImageDocumentState state(
        [&changes](kiriview::ImageDocumentChange change) { changes.push_back(change); });
    const QUrl sourceUrl = localUrl(QStringLiteral("/images/current.png"));
    const QUrl videoUrl = localUrl(QStringLiteral("/archive/video.mp4"));
    state.setSelectedTarget(directTarget(sourceUrl));
    state.setDisplayedImageLocation(kiriview::DisplayedImageLocation::fromUrl(sourceUrl));
    state.setStatus(kiriview::ImageDocumentStatus::Loading);
    state.setLoading(true);
    changes.clear();

    kiriview::ImageOpenApplicationPlan applicationPlan;
    applicationPlan.stateDelta.selectedTarget
        = directTarget(videoUrl, kiriview::ImageDocumentPageKind::Video);
    applicationPlan.stateDelta.displayedLocation
        = kiriview::DisplayedImageLocation::fromUrl(videoUrl);
    applicationPlan.stateDelta.loading = false;
    applicationPlan.stateDelta.status = kiriview::ImageDocumentStatus::Ready;
    applicationPlan.stateDelta.errorString = QString();
    applicationPlan.runtimePlan.push_back(kiriview::UpdatePageNavigationOperation {});

    const kiriview::ImageOpenApplicationResult result
        = kiriview::tryApplyImageOpenApplicationPlan(state, std::move(applicationPlan));

    QCOMPARE(state.sourceUrl(), sourceUrl);
    QCOMPARE(state.displayedUrl(), sourceUrl);
    QCOMPARE(state.sourceKind(), kiriview::ImageDocumentPageKind::Image);
    QVERIFY(!state.unsupportedOpenedCollectionVideo());
    QVERIFY(state.loading());
    QCOMPARE(state.status(), kiriview::ImageDocumentStatus::Loading);
    QVERIFY(!result.has_value());
    QCOMPARE(result.error(), kiriview::ImageOpenApplicationError::InvalidFinalState);
    QVERIFY(changes.empty());
}

void TestImageOpenApplicationPlanApplier::
    invalidReadyWithUnrelatedContainerNavigationPlanReturnsErrorWithoutMutatingState()
{
    std::vector<kiriview::ImageDocumentChange> changes;
    kiriview::ImageDocumentState state(
        [&changes](kiriview::ImageDocumentChange change) { changes.push_back(change); });
    const QUrl sourceUrl = localUrl(QStringLiteral("/images/current.png"));
    const QUrl nextUrl = localUrl(QStringLiteral("/images/next.png"));
    const QUrl unrelatedContainerUrl = localUrl(QStringLiteral("/books/book.cbz"));
    state.setSelectedTarget(directTarget(sourceUrl));
    state.setDisplayedImageLocation(kiriview::DisplayedImageLocation::fromUrl(sourceUrl));
    state.setStatus(kiriview::ImageDocumentStatus::Loading);
    state.setLoading(true);
    changes.clear();

    kiriview::ImageOpenApplicationPlan applicationPlan;
    applicationPlan.stateDelta.selectedTarget = directTarget(nextUrl);
    applicationPlan.stateDelta.displayedLocation
        = kiriview::DisplayedImageLocation::fromUrl(nextUrl);
    applicationPlan.stateDelta.containerNavigationUrl = unrelatedContainerUrl;
    applicationPlan.stateDelta.loading = false;
    applicationPlan.stateDelta.status = kiriview::ImageDocumentStatus::Ready;
    applicationPlan.stateDelta.errorString = QString();
    applicationPlan.runtimePlan.push_back(kiriview::UpdatePageNavigationOperation {});

    const kiriview::ImageOpenApplicationResult result
        = kiriview::tryApplyImageOpenApplicationPlan(state, std::move(applicationPlan));

    QCOMPARE(state.sourceUrl(), sourceUrl);
    QCOMPARE(state.displayedUrl(), sourceUrl);
    QVERIFY(state.containerNavigationUrl().isEmpty());
    QVERIFY(state.loading());
    QCOMPARE(state.status(), kiriview::ImageDocumentStatus::Loading);
    QVERIFY(!result.has_value());
    QCOMPARE(result.error(), kiriview::ImageOpenApplicationError::InvalidFinalState);
    QVERIFY(changes.empty());
}

void TestImageOpenApplicationPlanApplier::
    invalidNullWithContainerNavigationPlanReturnsErrorWithoutMutatingState()
{
    std::vector<kiriview::ImageDocumentChange> changes;
    kiriview::ImageDocumentState state(
        [&changes](kiriview::ImageDocumentChange change) { changes.push_back(change); });
    const QUrl sourceUrl = localUrl(QStringLiteral("/images/current.png"));
    const QUrl containerUrl = localUrl(QStringLiteral("/images/"));
    state.setSelectedTarget(directTarget(sourceUrl));
    state.setDisplayedImageLocation(kiriview::DisplayedImageLocation::fromUrl(sourceUrl));
    state.setStatus(kiriview::ImageDocumentStatus::Loading);
    state.setLoading(true);
    changes.clear();

    kiriview::ImageOpenApplicationPlan applicationPlan;
    applicationPlan.stateDelta.containerNavigationUrl = containerUrl;
    applicationPlan.stateDelta.loading = false;
    applicationPlan.stateDelta.status = kiriview::ImageDocumentStatus::Null;
    applicationPlan.stateDelta.errorString = QString();
    applicationPlan.runtimePlan.push_back(kiriview::ClearPresentationImageOperation {});

    const kiriview::ImageOpenApplicationResult result
        = kiriview::tryApplyImageOpenApplicationPlan(state, std::move(applicationPlan));

    QCOMPARE(state.sourceUrl(), sourceUrl);
    QCOMPARE(state.displayedUrl(), sourceUrl);
    QVERIFY(state.containerNavigationUrl().isEmpty());
    QVERIFY(state.loading());
    QCOMPARE(state.status(), kiriview::ImageDocumentStatus::Loading);
    QVERIFY(!result.has_value());
    QCOMPARE(result.error(), kiriview::ImageOpenApplicationError::InvalidFinalState);
    QVERIFY(changes.empty());
}

QTEST_GUILESS_MAIN(TestImageOpenApplicationPlanApplier)

#include "tst_imageopenapplicationplanapplier.moc"
