// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "imageviewport_paint_test_support.h"
#include "imageviewport_provider_test_support.h"
#include "renderadapter_p.h"
#include "renderadapter_scenegraph_p.h"

#include <QtCore/QElapsedTimer>
#include <QtGui/QMatrix4x4>
#include <QtQuick/QSGSimpleTextureNode>

#include <cmath>
#include <limits>
#include <memory>
#include <utility>

class ImageViewportRenderSceneGraphTest : public QObject
{
    Q_OBJECT

public:
    explicit ImageViewportRenderSceneGraphTest(QObject* parent = nullptr)
        : QObject(parent)
    {
    }

private Q_SLOTS:
    void transparentBackgroundDoesNotCreatePaintNode();
    void solidBackgroundCreatesPaintNode();
    void backgroundOnlyPaintDoesNotAdvanceProviderRequest();
    void checkerboardBackgroundCreatesPaintNode();
    void stillImageCreatesTexturePaintNode();
    void twoPageStillSpreadCreatesRoleTextureNodes();
    void retainedTwoPageSpreadKeepsSecondaryLayerAfterPrimaryReplacement();
    void secondaryProviderFrameCompletesSpreadTextureNodes();
    void primaryAndSecondaryProviderFramesCommitOneSpread();
    void deviceIndependentStillImageUsesPhysicalTextureSourceRect();
    void lowerDetailStillImageUsesSourceLogicalGeometryOnFirstRender();
    void fractionalScaleLowerDetailStillImageRendersFullPayloadBounds();
    void solidBackgroundRendersBehindImageNode();
    void qualityAndMirroringConfigureTextureNode();
    void rotatedImageTextureNodeUsesTransform_data();
    void rotatedImageTextureNodeUsesTransform();
    void renderAdapterDefersMissingWindow();
    void renderAdapterReportsTextureCreationFailureCause();
    void renderAdapterReportsImageNodeCreationFailureCause();
    void renderAdapterReportsInvalidRolePayloadFailureCause();
    void presentationOnlyUpdateReusesPayloadTexture();
    void payloadReplacementRetiresSupersededTextureOnce();
    void textureOptionChangeReplacesPayloadTexture();
    void windowChangeReplacesPayloadTexture();
    void sceneGraphInvalidationRecreatesPayloadTexture();
    void replacementFailurePreservesOldPayloadResourceAtomically();
    void initialRenderFailureWithoutRetainedContentReturnsNullNode();
    void retainedRenderFailureKeepsOldPaintNode();
    void renderPlanBuildsBackgroundPrimitivesWithoutSceneGraph();
    void renderPlanRejectsNonFiniteGeometryBeforeMaterialization();
    void renderPlanBuildsRoleLayerMappingWithoutSceneGraph();
    void renderPlanMapsCompleteLogicalFrameToExactRasterBounds();
    void renderPlanPreservesFractionalCropAtRasterBoundary();
    void renderPlanCanonicalizesRepresentationalBoundaryDrift();
    void renderPlanRejectsMateriallyOutOfBoundsSourceGeometry();
    void renderPlanDerivesPayloadMappingInsteadOfUsingImageDevicePixelRatio();
    void renderPlanReportsPreMaterializationFailureIntent();
    void coverImageTextureNodeUsesVisibleSourceRect();
    void providerStillFrameCreatesTexturePaintNode();
    void providerStillFrameWaitingForGeometryCreatesTexturePaintNode();
    void providerRetainedFrameWaitingForGeometryIgnoresEmptyPaint();
};

namespace {

ImageViewportInternal::PreparedPayload renderAdapterPayload(QImage image)
{
    const QSizeF logicalSize = image.deviceIndependentSize();
    const QSizeF rasterSize = image.size();
    return { true, 1, 1, std::move(image), logicalSize, rasterSize };
}

RenderAdapter::Input renderAdapterInputForPayload(
    const ImageViewportInternal::PreparedPayload& payload)
{
    RenderAdapter::Input input;
    input.itemSize = QSizeF(10.0, 10.0);
    input.requiredRoleSet = ImageViewportRoleSet(true, false);
    input.imageLayers.append({ ImageViewportPageRole::Primary, payload,
        QRectF(0.0, 0.0, 10.0, 10.0), QRectF(0.0, 0.0, 2.0, 2.0) });
    return input;
}

QSGImageNode* imageNodeInSubtree(QSGNode* node)
{
    if (auto* imageNode = dynamic_cast<QSGImageNode*>(node)) {
        return imageNode;
    }
    for (QSGNode* child = node == nullptr ? nullptr : node->firstChild(); child != nullptr;
        child = child->nextSibling()) {
        if (QSGImageNode* imageNode = imageNodeInSubtree(child)) {
            return imageNode;
        }
    }
    return nullptr;
}

ImageViewportCommandOutcome setPageGapCommand(ImageViewport& item, double gap)
{
    ImageViewportPresentationCommand command;
    command.setPageGap(gap);
    return item.setPresentation(command).outcome();
}

ImageViewportCommandOutcome setFitModeCommand(ImageViewport& item, ImageViewportFitMode mode)
{
    ImageViewportPresentationCommand command;
    command.setFitMode(mode);
    return item.setPresentation(command).outcome();
}

ImageViewportCommandOutcome setQualityTogglesCommand(
    ImageViewport& item, bool smoothing, bool mipmap)
{
    ImageViewportPresentationCommand command;
    command.setSmoothing(smoothing);
    command.setMipmap(mipmap);
    return item.setPresentation(command).outcome();
}

ImageViewportCommandOutcome setMirrorCommand(
    ImageViewport& item, bool mirrorHorizontally, bool mirrorVertically)
{
    ImageViewportPresentationCommand command;
    command.setMirrorHorizontally(mirrorHorizontally);
    command.setMirrorVertically(mirrorVertically);
    return item.setPresentation(command).outcome();
}

ImageViewportCommandOutcome setBackgroundModeCommand(
    ImageViewport& item, ImageViewportBackgroundMode mode)
{
    ImageViewportPresentationCommand command;
    command.setBackgroundMode(mode);
    return item.setPresentation(command).outcome();
}

ImageViewportCommandOutcome setBackgroundCommand(
    ImageViewport& item, ImageViewportBackgroundMode mode, QColor color)
{
    ImageViewportPresentationCommand command;
    command.setBackgroundMode(mode);
    command.setBackgroundColor(color);
    return item.setPresentation(command).outcome();
}

class NullTextureSceneGraphFactory final : public RenderAdapterSceneGraph::Factory
{
public:
    QSGTexture* createTexture(
        QQuickWindow*, const QImage&, QQuickWindow::CreateTextureOptions) const override
    {
        return nullptr;
    }

    QSGImageNode* createImageNode(QQuickWindow* window) const override
    {
        return window->createImageNode();
    }
};

class NullImageNodeSceneGraphFactory final : public RenderAdapterSceneGraph::Factory
{
public:
    QSGTexture* createTexture(QQuickWindow* window, const QImage& image,
        QQuickWindow::CreateTextureOptions options) const override
    {
        return window->createTextureFromImage(image, options);
    }

    QSGImageNode* createImageNode(QQuickWindow*) const override { return nullptr; }
};

struct TextureLifetimeObservation
{
    int requests = 0;
    int created = 0;
    int destroyed = 0;
};

class ObservedTexture final : public QSGTexture
{
public:
    ObservedTexture(QSize size, bool alpha, bool mipmaps,
        std::shared_ptr<TextureLifetimeObservation> observation)
        : m_size(size)
        , m_alpha(alpha)
        , m_mipmaps(mipmaps)
        , m_observation(std::move(observation))
    {
        m_comparisonKey = ++m_observation->created;
    }

    ~ObservedTexture() override { ++m_observation->destroyed; }

    [[nodiscard]] qint64 comparisonKey() const override { return m_comparisonKey; }
    [[nodiscard]] QSize textureSize() const override { return m_size; }
    [[nodiscard]] bool hasAlphaChannel() const override { return m_alpha; }
    [[nodiscard]] bool hasMipmaps() const override { return m_mipmaps; }

private:
    Q_DISABLE_COPY_MOVE(ObservedTexture)

    QSize m_size;
    bool m_alpha = false;
    bool m_mipmaps = false;
    qint64 m_comparisonKey = 0;
    std::shared_ptr<TextureLifetimeObservation> m_observation;
};

class ObservingSceneGraphFactory final : public RenderAdapterSceneGraph::Factory
{
public:
    [[nodiscard]] std::shared_ptr<TextureLifetimeObservation> observation() const
    {
        return m_observation;
    }

    void failTextureRequestAfter(int successfulRequests)
    {
        Q_ASSERT(successfulRequests >= 0);
        m_successfulRequestsBeforeFailure = successfulRequests;
    }

    QSGTexture* createTexture(QQuickWindow*, const QImage& image,
        QQuickWindow::CreateTextureOptions options) const override
    {
        ++m_observation->requests;
        if (m_successfulRequestsBeforeFailure == 0) {
            m_successfulRequestsBeforeFailure = -1;
            return nullptr;
        }
        if (m_successfulRequestsBeforeFailure > 0) {
            --m_successfulRequestsBeforeFailure;
        }
        return new ObservedTexture(image.size(), image.hasAlphaChannel(),
            options.testFlag(QQuickWindow::TextureHasMipmaps), m_observation);
    }

    QSGImageNode* createImageNode(QQuickWindow* window) const override
    {
        return window == nullptr ? nullptr : window->createImageNode();
    }

private:
    std::shared_ptr<TextureLifetimeObservation> m_observation
        = std::make_shared<TextureLifetimeObservation>();
    mutable int m_successfulRequestsBeforeFailure = -1;
};
}

void ImageViewportRenderSceneGraphTest::transparentBackgroundDoesNotCreatePaintNode()
{
    PaintProbeViewport item;
    item.setSize(QSizeF(24.0, 12.0));
    QCOMPARE(setBackgroundModeCommand(item, ImageViewportBackgroundMode::Transparent),
        ImageViewportCommandOutcome::Accepted);

    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(!root);
}

void ImageViewportRenderSceneGraphTest::solidBackgroundCreatesPaintNode()
{
    PaintProbeViewport item;
    item.setSize(QSizeF(24.0, 12.0));
    QCOMPARE(setBackgroundCommand(
                 item, ImageViewportBackgroundMode::SolidColor, QColor(20, 40, 60, 255)),
        ImageViewportCommandOutcome::Accepted);

    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(root);
    QCOMPARE(root->childCount(), 1);

    auto* background = dynamic_cast<QSGSimpleRectNode*>(root->firstChild());
    QVERIFY(background);
    QCOMPARE(background->rect(), QRectF(0.0, 0.0, 24.0, 12.0));
    QCOMPARE(background->color(), QColor(20, 40, 60, 255));
}

void ImageViewportRenderSceneGraphTest::backgroundOnlyPaintDoesNotAdvanceProviderRequest()
{
    ImageSequenceFactory factory;
    const auto sessionCount = std::make_shared<int>(0);
    const auto metadataRequestCount = std::make_shared<int>(0);
    const auto frameRequestCount = std::make_shared<int>(0);
    const auto lastRequestedFrame = std::make_shared<int>(-1);
    const auto closeCount = std::make_shared<int>(0);
    auto sessionFactory = std::make_shared<CountingProviderSessionFactory>(
        sessionCount, metadataRequestCount, frameRequestCount, lastRequestedFrame, closeCount);
    CountingProviderAdapter adapter(sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    PaintProbeViewport item;
    item.setSize(QSizeF(24.0, 12.0));
    QCOMPARE(setBackgroundCommand(
                 item, ImageViewportBackgroundMode::SolidColor, QColor(20, 40, 60, 255)),
        ImageViewportCommandOutcome::Accepted);
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(*metadataRequestCount, 1);
    QCOMPARE(*frameRequestCount, 0);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Empty"));
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));

    std::unique_ptr<QSGNode> root(item.takePaintNode());

    QVERIFY(root);
    QCOMPARE(root->childCount(), 1);
    auto* background = dynamic_cast<QSGSimpleRectNode*>(root->firstChild());
    QVERIFY(background);
    QCOMPARE(background->rect(), QRectF(0.0, 0.0, 24.0, 12.0));
    QCOMPARE(background->color(), QColor(20, 40, 60, 255));
    QCOMPARE(*frameRequestCount, 0);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Empty"));
    QCOMPARE(primaryDisplayedFrame(item), -1);
    QCOMPARE(primaryDisplayedPosition(item), -1);
    QCOMPARE(playbackPhaseValue(item), enumValue(metaObject, "PlaybackPhase", "Stopped"));
}

void ImageViewportRenderSceneGraphTest::checkerboardBackgroundCreatesPaintNode()
{
    QQuickWindow window;
    window.resize(12, 7);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(12.0, 7.0));
    ImageViewportPresentationCommand command;
    command.setBackgroundMode(ImageViewportBackgroundMode::Checkerboard);
    command.setCheckerboardLightColor(QColor(QStringLiteral("#102030")));
    command.setCheckerboardDarkColor(QColor(QStringLiteral("#405060")));
    command.setCheckerboardCellSize(5.0);
    QCOMPARE(item.setPresentation(command).outcome(), ImageViewportCommandOutcome::Accepted);

    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(root);
    QCOMPARE(root->childCount(), 1);

    auto* checkerboard = dynamic_cast<QSGSimpleTextureNode*>(root->firstChild());
    QVERIFY(checkerboard);
    QCOMPARE(checkerboard->rect(), QRectF(0.0, 0.0, 12.0, 7.0));
    QCOMPARE(checkerboard->sourceRect(), QRectF(0.0, 0.0, 12.0 / 5.0, 7.0 / 5.0));
    QVERIFY(checkerboard->texture());
    QCOMPARE(checkerboard->texture()->textureSize(), QSize(2, 2));
    QCOMPARE(checkerboard->texture()->horizontalWrapMode(), QSGTexture::Repeat);
    QCOMPARE(checkerboard->texture()->verticalWrapMode(), QSGTexture::Repeat);
}

void ImageViewportRenderSceneGraphTest::stillImageCreatesTexturePaintNode()
{
    ImageSequenceFactory factory;
    QImage image(4, 2, QImage::Format_ARGB32_Premultiplied);
    image.fill(QColor(255, 0, 0, 255));
    ImageFrame frame(image);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromFrame(&frame));
    QVERIFY(result->sequence());

    QQuickWindow window;
    window.resize(40, 20);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(40.0, 20.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});

    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(root);

    auto* imageNode = imageNodeInSubtree(root->lastChild());
    QVERIFY(imageNode);
    QVERIFY(imageNode->texture());
    QCOMPARE(imageNode->rect(), contentRect(item));
}

void ImageViewportRenderSceneGraphTest::twoPageStillSpreadCreatesRoleTextureNodes()
{
    ImageSequenceFactory factory;
    QImage primaryImage(10, 8, QImage::Format_ARGB32_Premultiplied);
    primaryImage.fill(QColor(255, 0, 0, 255));
    QImage secondaryImage(30, 20, QImage::Format_ARGB32_Premultiplied);
    secondaryImage.fill(QColor(0, 255, 0, 255));
    ImageFrame primaryFrame(primaryImage);
    ImageFrame secondaryFrame(secondaryImage);
    std::unique_ptr<ImageSequenceFactoryResult> primaryResult(factory.fromFrame(&primaryFrame));
    std::unique_ptr<ImageSequenceFactoryResult> secondaryResult(factory.fromFrame(&secondaryFrame));
    QVERIFY(primaryResult->sequence());
    QVERIFY(secondaryResult->sequence());

    QQuickWindow window;
    window.resize(88, 44);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(88.0, 44.0));
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(
                                            primaryResult->sequence(), secondaryResult->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(setPageGapCommand(item, 4.0), ImageViewportCommandOutcome::Accepted);

    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(root);
    QCOMPARE(root->childCount(), 2);

    auto* primaryNode = imageNodeInSubtree(root->firstChild());
    QVERIFY(primaryNode);
    QVERIFY(primaryNode->texture());
    QCOMPARE(primaryNode->rect(), primaryItemRect(item));
    QCOMPARE(primaryNode->rect(), QRectF(0.0, 14.0, 20.0, 16.0));
    QCOMPARE(primaryNode->sourceRect(), visiblePrimaryPageRect(item));

    auto* secondaryNode = imageNodeInSubtree(root->firstChild()->nextSibling());
    QVERIFY(secondaryNode);
    QVERIFY(secondaryNode->texture());
    QCOMPARE(secondaryNode->rect(), secondaryItemRect(item));
    QCOMPARE(secondaryNode->rect(), QRectF(28.0, 2.0, 60.0, 40.0));
    QCOMPARE(secondaryNode->sourceRect(), visibleSecondaryPageRect(item));
}

void ImageViewportRenderSceneGraphTest::
    retainedTwoPageSpreadKeepsSecondaryLayerAfterPrimaryReplacement()
{
    ImageSequenceFactory factory;
    QImage primaryImage(10, 20, QImage::Format_ARGB32_Premultiplied);
    primaryImage.fill(QColor(255, 0, 0, 255));
    QImage secondaryImage(30, 20, QImage::Format_ARGB32_Premultiplied);
    secondaryImage.fill(QColor(0, 255, 0, 255));
    ImageFrame primaryFrame(primaryImage);
    ImageFrame secondaryFrame(secondaryImage);
    std::unique_ptr<ImageSequenceFactoryResult> primaryResult(factory.fromFrame(&primaryFrame));
    std::unique_ptr<ImageSequenceFactoryResult> secondaryResult(factory.fromFrame(&secondaryFrame));
    QVERIFY(primaryResult->sequence());
    QVERIFY(secondaryResult->sequence());

    QQuickWindow window;
    window.resize(88, 44);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(88.0, 44.0));
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(
                                            primaryResult->sequence(), secondaryResult->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(setPageGapCommand(item, 4.0), ImageViewportCommandOutcome::Accepted);
    const QMetaObject* metaObject = item.metaObject();

    std::unique_ptr<QSGNode> readyRoot(item.takePaintNode());
    QVERIFY(readyRoot);
    QCOMPARE(readyRoot->childCount(), 2);
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));

    const auto sessionCount = std::make_shared<int>(0);
    const auto metadataRequestCount = std::make_shared<int>(0);
    const auto frameRequestCount = std::make_shared<int>(0);
    const auto lastRequestedFrame = std::make_shared<int>(-1);
    const auto closeCount = std::make_shared<int>(0);
    auto sessionFactory = std::make_shared<CountingProviderSessionFactory>(
        sessionCount, metadataRequestCount, frameRequestCount, lastRequestedFrame, closeCount);
    CountingProviderAdapter adapter(sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> loadingResult(factory.fromProvider(&adapter));
    QVERIFY(loadingResult->sequence());

    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(loadingResult->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);

    QCOMPARE(*metadataRequestCount, 1);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(secondaryDisplayedImageSize(item), QSizeF(30.0, 20.0));

    std::unique_ptr<QSGNode> retainedRoot(item.takePaintNode());
    QVERIFY(retainedRoot);
    QCOMPARE(retainedRoot->childCount(), 2);

    auto* primaryNode = imageNodeInSubtree(retainedRoot->firstChild());
    QVERIFY(primaryNode);
    QCOMPARE(primaryNode->rect(), primaryItemRect(item));

    auto* secondaryNode = imageNodeInSubtree(retainedRoot->firstChild()->nextSibling());
    QVERIFY(secondaryNode);
    QCOMPARE(secondaryNode->rect(), secondaryItemRect(item));
    QCOMPARE(secondaryNode->sourceRect(), visibleSecondaryPageRect(item));

    QCOMPARE(item.clear().outcome(), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "NoRequest"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Empty"));
    std::unique_ptr<QSGNode> clearedRoot(item.takePaintNode());
    QVERIFY(clearedRoot == nullptr);
}

void ImageViewportRenderSceneGraphTest::secondaryProviderFrameCompletesSpreadTextureNodes()
{
    ImageSequenceFactory factory;
    QImage primaryImage(10, 20, QImage::Format_ARGB32_Premultiplied);
    primaryImage.fill(QColor(255, 0, 0, 255));
    ImageFrame primaryFrame(primaryImage);
    std::unique_ptr<ImageSequenceFactoryResult> primaryResult(factory.fromFrame(&primaryFrame));
    QVERIFY(primaryResult->sequence());

    const auto sessionCount = std::make_shared<int>(0);
    const auto metadataRequestCount = std::make_shared<int>(0);
    const auto frameRequestCount = std::make_shared<int>(0);
    const auto lastRequestedFrame = std::make_shared<int>(-1);
    const auto closeCount = std::make_shared<int>(0);
    auto sessionFactory = std::make_shared<CountingProviderSessionFactory>(
        sessionCount, metadataRequestCount, frameRequestCount, lastRequestedFrame, closeCount);
    CountingProviderAdapter adapter(sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> secondaryResult(factory.fromProvider(&adapter));
    QVERIFY(secondaryResult->sequence());

    QQuickWindow window;
    window.resize(88, 44);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(88.0, 44.0));
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(
                                            primaryResult->sequence(), secondaryResult->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(setPageGapCommand(item, 4.0), ImageViewportCommandOutcome::Accepted);
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(*sessionCount, 1);
    QCOMPARE(*metadataRequestCount, 1);
    QCOMPARE(*frameRequestCount, 0);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));

    QVERIFY(sessionFactory->lastSession());
    emitProviderMetadataReady(sessionFactory->lastSession(),
        sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::still(QSizeF(30.0, 20.0)));
    drainQueuedProviderResults();

    QCOMPARE(*frameRequestCount, 1);
    QCOMPARE(*lastRequestedFrame, 0);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));

    QImage secondaryImage(30, 20, QImage::Format_ARGB32_Premultiplied);
    secondaryImage.fill(QColor(0, 255, 0, 255));
    ImageFrame secondaryFrame(secondaryImage);
    emitProviderFrameReady(sessionFactory->lastSession(),
        sessionFactory->lastSession()->lastFrameToken(), &secondaryFrame);
    drainQueuedProviderResults();

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "UploadPending"));

    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(root);
    QCOMPARE(root->childCount(), 2);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));

    auto* primaryNode = imageNodeInSubtree(root->firstChild());
    QVERIFY(primaryNode);
    QCOMPARE(primaryNode->rect(), primaryItemRect(item));

    auto* secondaryNode = imageNodeInSubtree(root->firstChild()->nextSibling());
    QVERIFY(secondaryNode);
    QCOMPARE(secondaryNode->rect(), secondaryItemRect(item));
}

void ImageViewportRenderSceneGraphTest::primaryAndSecondaryProviderFramesCommitOneSpread()
{
    ImageSequenceFactory factory;
    const auto primarySessionCount = std::make_shared<int>(0);
    const auto primaryMetadataRequestCount = std::make_shared<int>(0);
    const auto primaryFrameRequestCount = std::make_shared<int>(0);
    const auto primaryLastRequestedFrame = std::make_shared<int>(-1);
    const auto primaryCloseCount = std::make_shared<int>(0);
    auto primarySessionFactory = std::make_shared<CountingProviderSessionFactory>(
        primarySessionCount, primaryMetadataRequestCount, primaryFrameRequestCount,
        primaryLastRequestedFrame, primaryCloseCount);
    CountingProviderAdapter primaryAdapter(primarySessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> primaryResult(
        factory.fromProvider(&primaryAdapter));
    QVERIFY(primaryResult->sequence());

    const auto secondarySessionCount = std::make_shared<int>(0);
    const auto secondaryMetadataRequestCount = std::make_shared<int>(0);
    const auto secondaryFrameRequestCount = std::make_shared<int>(0);
    const auto secondaryLastRequestedFrame = std::make_shared<int>(-1);
    const auto secondaryCloseCount = std::make_shared<int>(0);
    auto secondarySessionFactory = std::make_shared<CountingProviderSessionFactory>(
        secondarySessionCount, secondaryMetadataRequestCount, secondaryFrameRequestCount,
        secondaryLastRequestedFrame, secondaryCloseCount);
    CountingProviderAdapter secondaryAdapter(secondarySessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> secondaryResult(
        factory.fromProvider(&secondaryAdapter));
    QVERIFY(secondaryResult->sequence());

    QQuickWindow window;
    window.resize(88, 44);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(88.0, 44.0));
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(
                                            primaryResult->sequence(), secondaryResult->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(setPageGapCommand(item, 4.0), ImageViewportCommandOutcome::Accepted);
    const QMetaObject* metaObject = item.metaObject();

    QCOMPARE(*primarySessionCount, 1);
    QCOMPARE(*secondarySessionCount, 1);
    QCOMPARE(*primaryMetadataRequestCount, 1);
    QCOMPARE(*secondaryMetadataRequestCount, 1);

    emitProviderMetadataReady(primarySessionFactory->lastSession(),
        primarySessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::still(QSizeF(10.0, 20.0)));
    drainQueuedProviderResults();

    QCOMPARE(*primaryFrameRequestCount, 0);
    QCOMPARE(*secondaryFrameRequestCount, 0);

    emitProviderMetadataReady(secondarySessionFactory->lastSession(),
        secondarySessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::still(QSizeF(30.0, 20.0)));
    drainQueuedProviderResults();

    QCOMPARE(*primaryFrameRequestCount, 1);
    QCOMPARE(*primaryLastRequestedFrame, 0);
    QCOMPARE(*secondaryFrameRequestCount, 1);
    QCOMPARE(*secondaryLastRequestedFrame, 0);

    QImage primaryImage(10, 20, QImage::Format_ARGB32_Premultiplied);
    primaryImage.fill(QColor(255, 0, 0, 255));
    ImageFrame primaryFrame(primaryImage);
    emitProviderFrameReady(primarySessionFactory->lastSession(),
        primarySessionFactory->lastSession()->lastFrameToken(), &primaryFrame);
    drainQueuedProviderResults();

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));
    QVERIFY(!hasPendingRenderCommitForTest(item));
    std::unique_ptr<QSGNode> partialRoot(item.takePaintNode());
    QVERIFY(partialRoot == nullptr);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "ProviderWaiting"));

    QImage secondaryImage(30, 20, QImage::Format_ARGB32_Premultiplied);
    secondaryImage.fill(QColor(0, 255, 0, 255));
    ImageFrame secondaryFrame(secondaryImage);
    emitProviderFrameReady(secondarySessionFactory->lastSession(),
        secondarySessionFactory->lastSession()->lastFrameToken(), &secondaryFrame);
    drainQueuedProviderResults();

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "UploadPending"));

    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(root);
    QCOMPARE(root->childCount(), 2);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
}

void ImageViewportRenderSceneGraphTest::deviceIndependentStillImageUsesPhysicalTextureSourceRect()
{
    ImageSequenceFactory factory;
    QImage image(4, 2, QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(2.0);
    image.fill(QColor(255, 0, 0, 255));
    ImageFrame frame(image);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromFrame(&frame));
    QVERIFY(result->sequence());

    QQuickWindow window;
    window.resize(20, 20);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(20.0, 20.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});

    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(root);

    auto* imageNode = imageNodeInSubtree(root->lastChild());
    QVERIFY(imageNode);
    QVERIFY(imageNode->texture());
    QCOMPARE(visibleImageRect(item), QRectF(0.0, 0.0, 2.0, 1.0));
    QCOMPARE(imageNode->sourceRect(), QRectF(0.0, 0.0, 4.0, 2.0));
}

void ImageViewportRenderSceneGraphTest::
    lowerDetailStillImageUsesSourceLogicalGeometryOnFirstRender()
{
    ImageSequenceFactory factory;
    QImage image(8, 4, QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(3.0);
    image.fill(QColor(255, 0, 0, 255));
    ImageFrame frame(image, QSizeF(16.0, 8.0), image.sizeInBytes(),
        ImageViewportPayloadQuality::Preview, ImageViewportPayloadExactness::NotExact,
        ImageFrame::OrientationPolicy::Identity, QStringLiteral("argb32"));
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromFrame(&frame));
    QVERIFY(result->sequence());

    QQuickWindow window;
    window.resize(32, 16);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(32.0, 16.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});

    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(root);

    auto* imageNode = imageNodeInSubtree(root->lastChild());
    QVERIFY(imageNode);
    QVERIFY(imageNode->texture());
    QCOMPARE(visibleImageRect(item), QRectF(0.0, 0.0, 16.0, 8.0));
    QCOMPARE(imageNode->sourceRect(), QRectF(0.0, 0.0, 8.0, 4.0));
}

void ImageViewportRenderSceneGraphTest::
    fractionalScaleLowerDetailStillImageRendersFullPayloadBounds()
{
    ImageSequenceFactory factory;
    QImage image(7, 7, QImage::Format_ARGB32_Premultiplied);
    image.fill(QColor(255, 0, 0, 255));
    ImageFrame frame(image, QSizeF(25.0, 25.0), image.sizeInBytes(),
        ImageViewportPayloadQuality::BoundedDetail, ImageViewportPayloadExactness::NotExact,
        ImageFrame::OrientationPolicy::Identity, QStringLiteral("argb32"));
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromFrame(&frame));
    QVERIFY(result->sequence());

    QQuickWindow window;
    window.resize(50, 50);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(50.0, 50.0));
    QCOMPARE(item.setPresentationTarget(ImageViewportPresentationTarget(result->sequence()),
                     PresentationTargetTransitionPolicy {})
                 .outcome(),
        ImageViewportCommandOutcome::Accepted);
    const QMetaObject* metaObject = item.metaObject();

    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(root);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));

    auto* imageNode = imageNodeInSubtree(root->lastChild());
    QVERIFY(imageNode);
    QVERIFY(imageNode->texture());
    QCOMPARE(imageNode->sourceRect(), QRectF(0.0, 0.0, 7.0, 7.0));
}

void ImageViewportRenderSceneGraphTest::solidBackgroundRendersBehindImageNode()
{
    ImageSequenceFactory factory;
    QImage image(4, 2, QImage::Format_ARGB32_Premultiplied);
    image.fill(QColor(255, 0, 0, 255));
    ImageFrame frame(image);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromFrame(&frame));
    QVERIFY(result->sequence());

    QQuickWindow window;
    window.resize(40, 20);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(40.0, 20.0));
    QCOMPARE(setBackgroundCommand(
                 item, ImageViewportBackgroundMode::SolidColor, QColor(20, 40, 60, 255)),
        ImageViewportCommandOutcome::Accepted);
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});

    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(root);
    QCOMPARE(root->childCount(), 2);

    auto* background = dynamic_cast<QSGSimpleRectNode*>(root->firstChild());
    QVERIFY(background);
    QCOMPARE(background->rect(), QRectF(0.0, 0.0, 40.0, 20.0));
    QCOMPARE(background->color(), QColor(20, 40, 60, 255));

    auto* imageNode = imageNodeInSubtree(root->lastChild());
    QVERIFY(imageNode);
    QVERIFY(imageNode->texture());
    QCOMPARE(imageNode->rect(), contentRect(item));
}

void ImageViewportRenderSceneGraphTest::qualityAndMirroringConfigureTextureNode()
{
    ImageSequenceFactory factory;
    QImage image(4, 2, QImage::Format_ARGB32_Premultiplied);
    image.fill(QColor(255, 0, 0, 255));
    ImageFrame frame(image);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromFrame(&frame));
    QVERIFY(result->sequence());

    QQuickWindow window;
    window.resize(40, 20);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(40.0, 20.0));
    QCOMPARE(setQualityTogglesCommand(item, false, true), ImageViewportCommandOutcome::Accepted);
    QCOMPARE(setMirrorCommand(item, true, true), ImageViewportCommandOutcome::Accepted);
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});

    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(root);

    auto* imageNode = imageNodeInSubtree(root->lastChild());
    QVERIFY(imageNode);
    QVERIFY(imageNode->texture());
    QCOMPARE(imageNode->filtering(), QSGTexture::Nearest);
    if (imageNode->texture()->hasMipmaps()) {
        QCOMPARE(imageNode->mipmapFiltering(), QSGTexture::Linear);
        QVERIFY(viewportWarningString(item).isEmpty());
    } else {
        QCOMPARE(imageNode->mipmapFiltering(), QSGTexture::None);
        QVERIFY(!viewportWarningString(item).isEmpty());
    }
    QVERIFY(imageNode->textureCoordinatesTransform() & QSGImageNode::MirrorHorizontally);
    QVERIFY(imageNode->textureCoordinatesTransform() & QSGImageNode::MirrorVertically);
}

void ImageViewportRenderSceneGraphTest::rotatedImageTextureNodeUsesTransform_data()
{
    QTest::addColumn<int>("rotationDegrees");
    QTest::addColumn<bool>("mirrorHorizontally");
    QTest::addColumn<bool>("mirrorVertically");

    for (int rotationDegrees : { 90, 180, 270 }) {
        QTest::addRow("rotate-%d", rotationDegrees) << rotationDegrees << false << false;
        QTest::addRow("rotate-%d-mirror-h", rotationDegrees) << rotationDegrees << true << false;
        QTest::addRow("rotate-%d-mirror-v", rotationDegrees) << rotationDegrees << false << true;
        QTest::addRow("rotate-%d-mirror-both", rotationDegrees) << rotationDegrees << true << true;
    }
}

void ImageViewportRenderSceneGraphTest::rotatedImageTextureNodeUsesTransform()
{
    QFETCH(int, rotationDegrees);
    QFETCH(bool, mirrorHorizontally);
    QFETCH(bool, mirrorVertically);

    ImageSequenceFactory factory;
    QImage image(10, 20, QImage::Format_ARGB32_Premultiplied);
    image.fill(QColor(255, 0, 0, 255));
    image.setPixelColor(2, 3, Qt::magenta);
    ImageFrame frame(image);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromFrame(&frame));
    QVERIFY(result->sequence());

    QQuickWindow window;
    window.resize(100, 100);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(100.0, 100.0));
    QCOMPARE(setMirrorCommand(item, mirrorHorizontally, mirrorVertically),
        ImageViewportCommandOutcome::Accepted);
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    ImageViewportPresentationCommand rotationCommand;
    rotationCommand.setRotationDegrees(rotationDegrees);
    QCOMPARE(
        item.setPresentation(rotationCommand).outcome(), ImageViewportCommandOutcome::Accepted);

    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(root);
    QCOMPARE(root->childCount(), 1);

    auto* transformNode = dynamic_cast<QSGTransformNode*>(root->firstChild());
    QVERIFY(transformNode);
    QCOMPARE(transformNode->childCount(), 1);

    auto* imageNode = dynamic_cast<QSGImageNode*>(transformNode->firstChild());
    QVERIFY(imageNode);
    QVERIFY(imageNode->texture());

    const QRectF targetRect = contentRect(item);
    const bool swapsAxes = rotationDegrees == 90 || rotationDegrees == 270;
    const QSizeF unrotatedSize
        = swapsAxes ? QSizeF(targetRect.height(), targetRect.width()) : targetRect.size();
    const QRectF unrotatedRect(targetRect.center().x() - unrotatedSize.width() / 2.0,
        targetRect.center().y() - unrotatedSize.height() / 2.0, unrotatedSize.width(),
        unrotatedSize.height());
    QCOMPARE(imageNode->rect(), unrotatedRect);
    QCOMPARE(imageNode->sourceRect(), visibleImageRect(item));
    const bool expectedTextureMirrorHorizontally
        = swapsAxes ? mirrorVertically : mirrorHorizontally;
    const bool expectedTextureMirrorVertically = swapsAxes ? mirrorHorizontally : mirrorVertically;
    QCOMPARE(bool(imageNode->textureCoordinatesTransform() & QSGImageNode::MirrorHorizontally),
        expectedTextureMirrorHorizontally);
    QCOMPARE(bool(imageNode->textureCoordinatesTransform() & QSGImageNode::MirrorVertically),
        expectedTextureMirrorVertically);

    QMatrix4x4 expectedTransform;
    expectedTransform.translate(targetRect.center().x(), targetRect.center().y());
    expectedTransform.rotate(rotationDegrees, 0.0f, 0.0f, 1.0f);
    expectedTransform.translate(-targetRect.center().x(), -targetRect.center().y());
    const QMatrix4x4 actualTransform = transformNode->matrix();
    for (int row = 0; row < 4; ++row) {
        for (int column = 0; column < 4; ++column) {
            QVERIFY(qFuzzyCompare(
                actualTransform(row, column) + 1.0f, expectedTransform(row, column) + 1.0f));
        }
    }

    QCOMPARE(image.pixelColor(2, 3), QColor(Qt::magenta));
    const QPointF sourcePixelCenter(2.5, 3.5);
    QPointF normalizedPixel(
        sourcePixelCenter.x() / image.width(), sourcePixelCenter.y() / image.height());
    if (expectedTextureMirrorHorizontally) {
        normalizedPixel.setX(1.0 - normalizedPixel.x());
    }
    if (expectedTextureMirrorVertically) {
        normalizedPixel.setY(1.0 - normalizedPixel.y());
    }
    const QPointF nodePixelCenter(
        imageNode->rect().x() + normalizedPixel.x() * imageNode->rect().width(),
        imageNode->rect().y() + normalizedPixel.y() * imageNode->rect().height());
    const QPointF sceneGraphPixelCenter = actualTransform.map(nodePixelCenter);
    const ImageViewportCoordinateResult publicPixelCenter
        = mapPrimaryPageToItem(item, sourcePixelCenter.x(), sourcePixelCenter.y());
    QVERIFY(publicPixelCenter.isValid());
    QVERIFY(qAbs(sceneGraphPixelCenter.x() - publicPixelCenter.point().x()) < 0.000001);
    QVERIFY(qAbs(sceneGraphPixelCenter.y() - publicPixelCenter.point().y()) < 0.000001);
}

void ImageViewportRenderSceneGraphTest::renderAdapterDefersMissingWindow()
{
    QImage image(2, 2, QImage::Format_ARGB32_Premultiplied);
    image.fill(QColor(255, 0, 0, 255));

    RenderAdapter adapter;
    const RenderAdapterSceneGraph::Output output = RenderAdapterSceneGraph::createNode(
        adapter, nullptr, { renderAdapterInputForPayload(renderAdapterPayload(image)), nullptr });

    QCOMPARE(output.result, RenderAdapter::CommitResult::Empty);
    QCOMPARE(output.failureCause, RenderFailureCause::None);
}

void ImageViewportRenderSceneGraphTest::renderAdapterReportsTextureCreationFailureCause()
{
    QImage image(2, 2, QImage::Format_ARGB32_Premultiplied);
    image.fill(QColor(255, 0, 0, 255));
    QQuickWindow window;
    NullTextureSceneGraphFactory sceneGraphFactory;
    RenderAdapter::Input input = renderAdapterInputForPayload(renderAdapterPayload(image));

    RenderAdapter adapter;
    const RenderAdapterSceneGraph::Output output = RenderAdapterSceneGraph::createNode(
        adapter, nullptr, { input, &window, &sceneGraphFactory });

    QCOMPARE(output.result, RenderAdapter::CommitResult::Failed);
    QCOMPARE(output.failureCause, RenderFailureCause::TextureCreationFailure);
}

void ImageViewportRenderSceneGraphTest::renderAdapterReportsImageNodeCreationFailureCause()
{
    QImage image(2, 2, QImage::Format_ARGB32_Premultiplied);
    image.fill(QColor(255, 0, 0, 255));
    QQuickWindow window;
    NullImageNodeSceneGraphFactory sceneGraphFactory;
    RenderAdapter::Input input = renderAdapterInputForPayload(renderAdapterPayload(image));

    RenderAdapter adapter;
    const RenderAdapterSceneGraph::Output output = RenderAdapterSceneGraph::createNode(
        adapter, nullptr, { input, &window, &sceneGraphFactory });

    QCOMPARE(output.result, RenderAdapter::CommitResult::Failed);
    QCOMPARE(output.failureCause, RenderFailureCause::ImageNodeCreationFailure);
}

void ImageViewportRenderSceneGraphTest::renderAdapterReportsInvalidRolePayloadFailureCause()
{
    QQuickWindow window;
    RenderAdapter::Input input;
    input.itemSize = QSizeF(10.0, 10.0);
    input.requiredRoleSet = ImageViewportRoleSet(true, false);
    input.imageLayers.append({ ImageViewportPageRole::Primary, renderAdapterPayload({}),
        QRectF(0.0, 0.0, 10.0, 10.0), QRectF(0.0, 0.0, 2.0, 2.0) });

    RenderAdapter adapter;
    const RenderAdapterSceneGraph::Output output
        = RenderAdapterSceneGraph::createNode(adapter, nullptr, { input, &window });

    QCOMPARE(output.result, RenderAdapter::CommitResult::Failed);
    QCOMPARE(output.failureCause, RenderFailureCause::InvalidRolePayload);
}

void ImageViewportRenderSceneGraphTest::presentationOnlyUpdateReusesPayloadTexture()
{
    QImage image(8, 4, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::red);
    const ImageViewportInternal::PreparedPayload payload = renderAdapterPayload(std::move(image));
    RenderAdapter::Input input = renderAdapterInputForPayload(payload);
    QQuickWindow window;
    ObservingSceneGraphFactory factory;
    const std::shared_ptr<TextureLifetimeObservation> observation = factory.observation();

    RenderAdapter adapter;
    RenderAdapterSceneGraph::Output first
        = RenderAdapterSceneGraph::createNode(adapter, nullptr, { input, &window, &factory });
    QCOMPARE(first.result, RenderAdapter::CommitResult::Committed);
    std::unique_ptr<QSGNode> root(first.node);
    QVERIFY(root);
    QCOMPARE(observation->requests, 1);
    QCOMPARE(observation->created, 1);
    QCOMPARE(observation->destroyed, 0);

    input.imageLayers.first().targetRect = QRectF(-4.0, -2.0, 20.0, 10.0);
    input.imageLayers.first().sourceRect = QRectF(1.0, 0.5, 4.0, 2.0);
    input.imageLayers.first().mirrorHorizontally = true;
    input.smoothing = false;
    RenderAdapterSceneGraph::Output updated = RenderAdapterSceneGraph::createNode(
        adapter, root.release(), { input, &window, &factory });
    root.reset(updated.node);

    QCOMPARE(updated.result, RenderAdapter::CommitResult::Committed);
    QVERIFY(root);
    QCOMPARE(observation->requests, 1);
    QCOMPARE(observation->created, 1);
    QCOMPARE(observation->destroyed, 0);
    root.reset();
    QCOMPARE(observation->destroyed, 1);
}

void ImageViewportRenderSceneGraphTest::payloadReplacementRetiresSupersededTextureOnce()
{
    QImage image(8, 4, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::red);
    RenderAdapter::Input input
        = renderAdapterInputForPayload(renderAdapterPayload(std::move(image)));
    QQuickWindow window;
    ObservingSceneGraphFactory factory;
    const std::shared_ptr<TextureLifetimeObservation> observation = factory.observation();

    RenderAdapter adapter;
    RenderAdapterSceneGraph::Output first
        = RenderAdapterSceneGraph::createNode(adapter, nullptr, { input, &window, &factory });
    std::unique_ptr<QSGNode> root(first.node);
    QCOMPARE(first.result, RenderAdapter::CommitResult::Committed);
    QVERIFY(root);

    QImage replacementImage(8, 4, QImage::Format_ARGB32_Premultiplied);
    replacementImage.fill(Qt::green);
    ImageViewportInternal::PreparedPayload replacement
        = renderAdapterPayload(std::move(replacementImage));
    replacement.payloadId = 2;
    input.imageLayers.first().preparedPayload = std::move(replacement);
    RenderAdapterSceneGraph::Output replaced = RenderAdapterSceneGraph::createNode(
        adapter, root.release(), { input, &window, &factory });
    root.reset(replaced.node);

    QCOMPARE(replaced.result, RenderAdapter::CommitResult::Committed);
    QCOMPARE(observation->requests, 2);
    QCOMPARE(observation->created, 2);
    QCOMPARE(observation->destroyed, 1);
    root.reset();
    QCOMPARE(observation->destroyed, 2);
}

void ImageViewportRenderSceneGraphTest::textureOptionChangeReplacesPayloadTexture()
{
    QImage image(8, 4, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::red);
    RenderAdapter::Input input
        = renderAdapterInputForPayload(renderAdapterPayload(std::move(image)));
    QQuickWindow window;
    ObservingSceneGraphFactory factory;
    const std::shared_ptr<TextureLifetimeObservation> observation = factory.observation();

    RenderAdapter adapter;
    RenderAdapterSceneGraph::Output first
        = RenderAdapterSceneGraph::createNode(adapter, nullptr, { input, &window, &factory });
    std::unique_ptr<QSGNode> root(first.node);
    QCOMPARE(first.result, RenderAdapter::CommitResult::Committed);
    QVERIFY(root);

    input.mipmap = true;
    RenderAdapterSceneGraph::Output replaced = RenderAdapterSceneGraph::createNode(
        adapter, root.release(), { input, &window, &factory });
    root.reset(replaced.node);

    QCOMPARE(replaced.result, RenderAdapter::CommitResult::Committed);
    QCOMPARE(observation->requests, 2);
    QCOMPARE(observation->created, 2);
    QCOMPARE(observation->destroyed, 1);
    root.reset();
    QCOMPARE(observation->destroyed, 2);
}

void ImageViewportRenderSceneGraphTest::windowChangeReplacesPayloadTexture()
{
    QImage image(8, 4, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::red);
    const RenderAdapter::Input input
        = renderAdapterInputForPayload(renderAdapterPayload(std::move(image)));
    QQuickWindow firstWindow;
    QQuickWindow secondWindow;
    ObservingSceneGraphFactory factory;
    const std::shared_ptr<TextureLifetimeObservation> observation = factory.observation();

    RenderAdapter adapter;
    RenderAdapterSceneGraph::Output first
        = RenderAdapterSceneGraph::createNode(adapter, nullptr, { input, &firstWindow, &factory });
    std::unique_ptr<QSGNode> root(first.node);
    QCOMPARE(first.result, RenderAdapter::CommitResult::Committed);
    QVERIFY(root);

    RenderAdapterSceneGraph::Output replaced = RenderAdapterSceneGraph::createNode(
        adapter, root.release(), { input, &secondWindow, &factory });
    root.reset(replaced.node);

    QCOMPARE(replaced.result, RenderAdapter::CommitResult::Committed);
    QCOMPARE(observation->requests, 2);
    QCOMPARE(observation->created, 2);
    QCOMPARE(observation->destroyed, 1);
    root.reset();
    QCOMPARE(observation->destroyed, 2);
}

void ImageViewportRenderSceneGraphTest::sceneGraphInvalidationRecreatesPayloadTexture()
{
    QImage image(8, 4, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::red);
    const RenderAdapter::Input input
        = renderAdapterInputForPayload(renderAdapterPayload(std::move(image)));
    QQuickWindow window;
    ObservingSceneGraphFactory factory;
    const std::shared_ptr<TextureLifetimeObservation> observation = factory.observation();

    RenderAdapter adapter;
    RenderAdapterSceneGraph::Output first
        = RenderAdapterSceneGraph::createNode(adapter, nullptr, { input, &window, &factory });
    std::unique_ptr<QSGNode> root(first.node);
    QCOMPARE(first.result, RenderAdapter::CommitResult::Committed);
    QVERIFY(root);
    root.reset();
    QCOMPARE(observation->destroyed, 1);

    RenderAdapterSceneGraph::Output rebuilt
        = RenderAdapterSceneGraph::createNode(adapter, nullptr, { input, &window, &factory });
    root.reset(rebuilt.node);
    QCOMPARE(rebuilt.result, RenderAdapter::CommitResult::Committed);
    QCOMPARE(observation->requests, 2);
    QCOMPARE(observation->created, 2);
    QCOMPARE(observation->destroyed, 1);
    root.reset();
    QCOMPARE(observation->destroyed, 2);
}

void ImageViewportRenderSceneGraphTest::replacementFailurePreservesOldPayloadResourceAtomically()
{
    QImage primaryImage(8, 4, QImage::Format_ARGB32_Premultiplied);
    primaryImage.fill(Qt::red);
    RenderAdapter::Input input
        = renderAdapterInputForPayload(renderAdapterPayload(std::move(primaryImage)));
    input.itemSize = QSizeF(20.0, 10.0);
    input.requiredRoleSet = ImageViewportRoleSet(true, true);
    QImage secondaryImage(8, 4, QImage::Format_ARGB32_Premultiplied);
    secondaryImage.fill(Qt::green);
    ImageViewportInternal::PreparedPayload secondaryPayload
        = renderAdapterPayload(std::move(secondaryImage));
    secondaryPayload.payloadId = 2;
    input.imageLayers.append({ ImageViewportPageRole::Secondary, std::move(secondaryPayload),
        QRectF(10.0, 0.0, 10.0, 10.0), QRectF(0.0, 0.0, 2.0, 2.0) });
    QQuickWindow window;
    ObservingSceneGraphFactory factory;
    const std::shared_ptr<TextureLifetimeObservation> observation = factory.observation();

    RenderAdapter adapter;
    RenderAdapterSceneGraph::Output first
        = RenderAdapterSceneGraph::createNode(adapter, nullptr, { input, &window, &factory });
    std::unique_ptr<QSGNode> root(first.node);
    QCOMPARE(first.result, RenderAdapter::CommitResult::Committed);
    QVERIFY(root);
    QSGNode* const oldRoot = root.get();
    QSGImageNode* const oldPrimary = imageNodeInSubtree(root->firstChild());
    QVERIFY(oldPrimary);
    QSGImageNode* const oldSecondary = imageNodeInSubtree(root->firstChild()->nextSibling());
    QVERIFY(oldSecondary);
    const QRectF oldPrimaryRect = oldPrimary->rect();

    input.imageLayers.first().targetRect = QRectF(1.0, 1.0, 8.0, 8.0);
    ImageViewportInternal::PreparedPayload primaryReplacement
        = input.imageLayers.constFirst().preparedPayload;
    primaryReplacement.payloadId = 3;
    input.imageLayers.first().preparedPayload = std::move(primaryReplacement);
    ImageViewportInternal::PreparedPayload secondaryReplacement
        = input.imageLayers.constLast().preparedPayload;
    secondaryReplacement.payloadId = 4;
    input.imageLayers.last().preparedPayload = std::move(secondaryReplacement);
    factory.failTextureRequestAfter(1);
    RenderAdapterSceneGraph::Output failed = RenderAdapterSceneGraph::createNode(
        adapter, root.release(), { input, &window, &factory });
    root.reset(failed.node);

    QCOMPARE(failed.result, RenderAdapter::CommitResult::Failed);
    QCOMPARE(failed.failureCause, RenderFailureCause::TextureCreationFailure);
    QCOMPARE(root.get(), oldRoot);
    QCOMPARE(imageNodeInSubtree(root->firstChild()), oldPrimary);
    QCOMPARE(imageNodeInSubtree(root->firstChild()->nextSibling()), oldSecondary);
    QCOMPARE(oldPrimary->rect(), oldPrimaryRect);
    QCOMPARE(observation->requests, 4);
    QCOMPARE(observation->created, 3);
    QCOMPARE(observation->destroyed, 1);
    root.reset();
    QCOMPARE(observation->destroyed, 3);
}

void ImageViewportRenderSceneGraphTest::initialRenderFailureWithoutRetainedContentReturnsNullNode()
{
    ImageSequenceFactory factory;
    QImage image(4, 2, QImage::Format_ARGB32_Premultiplied);
    image.fill(QColor(255, 0, 0, 255));
    ImageFrame frame(image);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromFrame(&frame));
    QVERIFY(result->sequence());

    PaintProbeViewport item;
    item.setSize(QSizeF(40.0, 20.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    std::unique_ptr<QSGNode> root(item.takePaintNode());

    QVERIFY(root == nullptr);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "RenderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Empty"));
    QVERIFY(hasPendingRenderCommitForTest(item));
}

void ImageViewportRenderSceneGraphTest::retainedRenderFailureKeepsOldPaintNode()
{
    ImageSequenceFactory factory;
    QImage firstImage(4, 2, QImage::Format_ARGB32_Premultiplied);
    firstImage.fill(QColor(255, 0, 0, 255));
    QImage secondImage(4, 2, QImage::Format_ARGB32_Premultiplied);
    secondImage.fill(QColor(0, 255, 0, 255));
    ImageFrame firstFrame(firstImage);
    ImageFrame secondFrame(secondImage);
    TimedImageFrameList list;
    QVERIFY(list.appendFrame(&firstFrame, 100));
    QVERIFY(list.appendFrame(&secondFrame, 250));
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromTimedFrameList(&list));
    QVERIFY(result->sequence());

    QQuickWindow window;
    window.resize(40, 20);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(40.0, 20.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    std::unique_ptr<QSGNode> readyRoot(item.takePaintNode());
    QVERIFY(readyRoot);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryDisplayedFrame(item), 0);

    QCOMPARE(item.seek(ImageViewportPageRole::Primary, 1).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "UploadPending"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QVERIFY(hasPendingRenderCommitForTest(item));

    item.setParentItem(nullptr);
    QSGNode* oldNode = readyRoot.release();
    std::unique_ptr<QSGNode> retainedRoot(item.takePaintNode(oldNode));

    QCOMPARE(retainedRoot.get(), oldNode);
    QCOMPARE(retainedRoot->childCount(), 1);
    auto* imageNode = imageNodeInSubtree(retainedRoot->lastChild());
    QVERIFY(imageNode);
    QVERIFY(imageNode->texture());
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "RenderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QVERIFY(hasPendingRenderCommitForTest(item));
}

void ImageViewportRenderSceneGraphTest::renderPlanBuildsBackgroundPrimitivesWithoutSceneGraph()
{
    RenderAdapter::Input input;
    input.itemSize = QSizeF(18.0, 10.0);
    input.backgroundMode = ImageViewportBackgroundMode::Checkerboard;

    RenderAdapter adapter;
    const RenderAdapter::RenderPlan plan = adapter.createPlan(input);

    QCOMPARE(plan.result, RenderAdapter::CommitResult::Empty);
    QVERIFY(plan.backgroundLayer.has_value());
    QCOMPARE(plan.backgroundLayer->mode, ImageViewportBackgroundMode::Checkerboard);
    QCOMPARE(plan.backgroundLayer->bounds, QRectF(0.0, 0.0, 18.0, 10.0));
    QCOMPARE(plan.backgroundLayer->checkerboardLightColor, QColor(QStringLiteral("#ffffff")));
    QCOMPARE(plan.backgroundLayer->checkerboardDarkColor, QColor(QStringLiteral("#dcdcdc")));
    QCOMPARE(plan.backgroundLayer->checkerboardCellSize, 8.0);
    QVERIFY(plan.imageLayers.isEmpty());
}

void ImageViewportRenderSceneGraphTest::renderPlanRejectsNonFiniteGeometryBeforeMaterialization()
{
    QImage image(2, 2, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::red);
    RenderAdapter::Input input = renderAdapterInputForPayload(renderAdapterPayload(image));
    input.itemSize = QSizeF(std::numeric_limits<double>::infinity(), 10.0);
    input.backgroundMode = ImageViewportBackgroundMode::SolidColor;

    const RenderAdapter::RenderPlan plan = RenderAdapter().createPlan(input);

    QCOMPARE(plan.result, RenderAdapter::CommitResult::Failed);
    QVERIFY(!plan.backgroundLayer.has_value());
    QVERIFY(plan.failureCause != RenderFailureCause::None);
}

void ImageViewportRenderSceneGraphTest::renderPlanBuildsRoleLayerMappingWithoutSceneGraph()
{
    QImage secondaryImage(4, 4, QImage::Format_ARGB32_Premultiplied);
    secondaryImage.fill(QColor(0, 255, 0, 255));
    secondaryImage.setDevicePixelRatio(2.0);
    QImage primaryImage(2, 2, QImage::Format_ARGB32_Premultiplied);
    primaryImage.fill(QColor(255, 0, 0, 255));
    ImageViewportInternal::PreparedPayload secondaryPayload
        = renderAdapterPayload(std::move(secondaryImage));
    secondaryPayload.generation = 3;
    secondaryPayload.payloadId = 7;
    ImageViewportInternal::PreparedPayload primaryPayload
        = renderAdapterPayload(std::move(primaryImage));
    primaryPayload.generation = 3;
    primaryPayload.payloadId = 8;

    RenderAdapter::Input input;
    input.itemSize = QSizeF(30.0, 20.0);
    input.requiredRoleSet = ImageViewportRoleSet(true, true);
    input.imageLayers.append({ ImageViewportPageRole::Primary, primaryPayload,
        QRectF(0.0, 0.0, 10.0, 20.0), QRectF(0.0, 0.0, 2.0, 2.0), 0, false, true });
    input.imageLayers.append({ ImageViewportPageRole::Secondary, secondaryPayload,
        QRectF(10.0, 0.0, 10.0, 20.0), QRectF(0.5, 0.0, 1.5, 2.0), 90, true, false });

    RenderAdapter adapter;
    const RenderAdapter::RenderPlan plan = adapter.createPlan(input);

    QCOMPARE(plan.result, RenderAdapter::CommitResult::Committed);
    QCOMPARE(plan.imageLayers.size(), 2);
    QCOMPARE(plan.imageLayers.at(0).role, ImageViewportPageRole::Primary);
    QCOMPARE(plan.imageLayers.at(0).preparedPayload.payloadId, quint64(8));
    QCOMPARE(plan.imageLayers.at(1).role, ImageViewportPageRole::Secondary);
    QCOMPARE(plan.imageLayers.at(1).preparedPayload.payloadId, quint64(7));
    QCOMPARE(plan.imageLayers.at(1).unrotatedTargetRect, QRectF(5.0, 5.0, 20.0, 10.0));
    QCOMPARE(plan.imageLayers.at(1).physicalSourceRect, QRectF(1.0, 0.0, 3.0, 4.0));
    QCOMPARE(plan.imageLayers.at(1).rotationDegrees, 90);
    QCOMPARE(plan.imageLayers.at(1).mirrorTextureHorizontally, false);
    QCOMPARE(plan.imageLayers.at(1).mirrorTextureVertically, true);
    QCOMPARE(plan.rolePayloads.size(), 2);
    QCOMPARE(plan.rolePayloads.at(0).role, ImageViewportPageRole::Primary);
    QCOMPARE(plan.rolePayloads.at(0).preparedPayload.payloadId, quint64(8));
}

void ImageViewportRenderSceneGraphTest::renderPlanMapsCompleteLogicalFrameToExactRasterBounds()
{
    QImage image(7, 7, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::red);
    ImageViewportInternal::PreparedPayload payload = renderAdapterPayload(std::move(image));
    payload.sourceLogicalSize = QSizeF(25.0, 25.0);

    RenderAdapter::Input input = renderAdapterInputForPayload(payload);
    input.imageLayers.first().sourceRect = QRectF(0.0, 0.0, 25.0, 25.0);

    const RenderAdapter::RenderPlan plan = RenderAdapter().createPlan(input);

    QCOMPARE(plan.result, RenderAdapter::CommitResult::Committed);
    QCOMPARE(plan.imageLayers.constFirst().physicalSourceRect, QRectF(0.0, 0.0, 7.0, 7.0));
}

void ImageViewportRenderSceneGraphTest::renderPlanPreservesFractionalCropAtRasterBoundary()
{
    QImage image(7, 7, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::red);
    ImageViewportInternal::PreparedPayload payload = renderAdapterPayload(std::move(image));
    payload.sourceLogicalSize = QSizeF(25.0, 25.0);

    RenderAdapter::Input input = renderAdapterInputForPayload(payload);
    input.imageLayers.first().sourceRect = QRectF(QPointF(6.25, 3.125), QPointF(25.0, 25.0));

    const RenderAdapter::RenderPlan plan = RenderAdapter().createPlan(input);

    QCOMPARE(plan.result, RenderAdapter::CommitResult::Committed);
    QCOMPARE(plan.imageLayers.constFirst().physicalSourceRect, QRectF(1.75, 0.875, 5.25, 6.125));
}

void ImageViewportRenderSceneGraphTest::renderPlanCanonicalizesRepresentationalBoundaryDrift()
{
    QImage image(7, 7, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::red);
    ImageViewportInternal::PreparedPayload payload = renderAdapterPayload(std::move(image));
    payload.sourceLogicalSize = QSizeF(25.0, 25.0);

    const double belowZero = -std::numeric_limits<double>::epsilon();
    const double aboveExtent = std::nextafter(
        payload.sourceLogicalSize.width(), std::numeric_limits<double>::infinity());
    RenderAdapter::Input input = renderAdapterInputForPayload(payload);
    input.imageLayers.first().sourceRect
        = QRectF(QPointF(belowZero, belowZero), QPointF(aboveExtent, aboveExtent));

    const RenderAdapter::RenderPlan plan = RenderAdapter().createPlan(input);

    QCOMPARE(plan.result, RenderAdapter::CommitResult::Committed);
    QCOMPARE(plan.imageLayers.constFirst().physicalSourceRect, QRectF(0.0, 0.0, 7.0, 7.0));
}

void ImageViewportRenderSceneGraphTest::renderPlanRejectsMateriallyOutOfBoundsSourceGeometry()
{
    QImage image(7, 7, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::red);
    ImageViewportInternal::PreparedPayload payload = renderAdapterPayload(std::move(image));
    payload.sourceLogicalSize = QSizeF(25.0, 25.0);

    RenderAdapter::Input input = renderAdapterInputForPayload(payload);
    input.imageLayers.first().sourceRect = QRectF(-0.1, 0.0, 25.1, 25.0);

    const RenderAdapter::RenderPlan plan = RenderAdapter().createPlan(input);

    QCOMPARE(plan.result, RenderAdapter::CommitResult::Failed);
    QCOMPARE(plan.failureCause, RenderFailureCause::InvalidRenderGeometry);
}

void ImageViewportRenderSceneGraphTest::
    renderPlanDerivesPayloadMappingInsteadOfUsingImageDevicePixelRatio()
{
    QImage image(8, 4, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::red);
    image.setDevicePixelRatio(3.0);
    ImageViewportInternal::PreparedPayload payload = renderAdapterPayload(std::move(image));
    payload.payloadId = 3;
    payload.sourceLogicalSize = QSizeF(16.0, 8.0);

    RenderAdapter::Input input;
    input.itemSize = QSizeF(100.0, 100.0);
    input.requiredRoleSet = ImageViewportRoleSet(true, false);
    input.imageLayers.append({ ImageViewportPageRole::Primary, payload,
        QRectF(0.0, 0.0, 100.0, 100.0), QRectF(4.0, 2.0, 8.0, 4.0) });

    const RenderAdapter::RenderPlan plan = RenderAdapter().createPlan(input);

    QCOMPARE(plan.result, RenderAdapter::CommitResult::Committed);
    QCOMPARE(plan.imageLayers.size(), 1);
    QCOMPARE(plan.imageLayers.constFirst().physicalSourceRect, QRectF(2.0, 1.0, 4.0, 2.0));
}

void ImageViewportRenderSceneGraphTest::renderPlanReportsPreMaterializationFailureIntent()
{
    RenderAdapter adapter;

    RenderAdapter::Input invalidPayload;
    invalidPayload.itemSize = QSizeF(10.0, 10.0);
    invalidPayload.requiredRoleSet = ImageViewportRoleSet(true, true);
    invalidPayload.imageLayers.append({ ImageViewportPageRole::Secondary, renderAdapterPayload({}),
        QRectF(0.0, 0.0, 10.0, 10.0), QRectF(0.0, 0.0, 2.0, 2.0) });
    const RenderAdapter::RenderPlan invalidPayloadPlan = adapter.createPlan(invalidPayload);
    QCOMPARE(invalidPayloadPlan.result, RenderAdapter::CommitResult::Failed);
    QCOMPARE(invalidPayloadPlan.failureCause, RenderFailureCause::InvalidRolePayload);
    QCOMPARE(invalidPayloadPlan.failedRole, ImageViewportPageRole::Secondary);
}

void ImageViewportRenderSceneGraphTest::coverImageTextureNodeUsesVisibleSourceRect()
{
    ImageSequenceFactory factory;
    QImage image(16, 8, QImage::Format_ARGB32_Premultiplied);
    image.fill(QColor(255, 0, 0, 255));
    ImageFrame frame(image);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromFrame(&frame));
    QVERIFY(result->sequence());

    QQuickWindow window;
    window.resize(100, 100);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(100.0, 100.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    QCOMPARE(setFitModeCommand(item, ImageViewportFitMode::FitHeight),
        ImageViewportCommandOutcome::Accepted);

    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(root);

    auto* imageNode = imageNodeInSubtree(root->lastChild());
    QVERIFY(imageNode);
    QVERIFY(imageNode->texture());
    QCOMPARE(imageNode->rect(), QRectF(0.0, 0.0, 100.0, 100.0));
    QCOMPARE(imageNode->sourceRect(), visibleImageRect(item));
}

void ImageViewportRenderSceneGraphTest::providerStillFrameCreatesTexturePaintNode()
{
    ImageSequenceFactory factory;
    const auto sessionCount = std::make_shared<int>(0);
    const auto metadataRequestCount = std::make_shared<int>(0);
    const auto frameRequestCount = std::make_shared<int>(0);
    const auto lastRequestedFrame = std::make_shared<int>(-1);
    const auto closeCount = std::make_shared<int>(0);
    auto sessionFactory = std::make_shared<CountingProviderSessionFactory>(
        sessionCount, metadataRequestCount, frameRequestCount, lastRequestedFrame, closeCount);
    CountingProviderAdapter adapter(sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    QQuickWindow window;
    window.resize(40, 20);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(40.0, 20.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});

    QVERIFY(sessionFactory->lastSession());
    emitProviderMetadataReady(sessionFactory->lastSession(),
        sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::still(QSizeF(4.0, 2.0)));
    drainQueuedProviderResults();

    QImage image(4, 2, QImage::Format_ARGB32_Premultiplied);
    image.fill(QColor(255, 0, 0, 255));
    ImageFrame frame(image);
    emitProviderFrameReady(
        sessionFactory->lastSession(), sessionFactory->lastSession()->lastFrameToken(), &frame);
    drainQueuedProviderResults();

    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(root);

    auto* imageNode = imageNodeInSubtree(root->lastChild());
    QVERIFY(imageNode);
    QVERIFY(imageNode->texture());
    QCOMPARE(imageNode->rect(), contentRect(item));
}

void ImageViewportRenderSceneGraphTest::
    providerStillFrameWaitingForGeometryCreatesTexturePaintNode()
{
    ImageSequenceFactory factory;
    const auto sessionCount = std::make_shared<int>(0);
    const auto metadataRequestCount = std::make_shared<int>(0);
    const auto frameRequestCount = std::make_shared<int>(0);
    const auto lastRequestedFrame = std::make_shared<int>(-1);
    const auto closeCount = std::make_shared<int>(0);
    auto sessionFactory = std::make_shared<CountingProviderSessionFactory>(
        sessionCount, metadataRequestCount, frameRequestCount, lastRequestedFrame, closeCount);
    CountingProviderAdapter adapter(sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    QQuickWindow window;
    window.resize(40, 20);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(0.0, 20.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(sessionFactory->lastSession());
    emitProviderMetadataReady(sessionFactory->lastSession(),
        sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::still(QSizeF(4.0, 2.0)));
    drainQueuedProviderResults();

    QImage image(4, 2, QImage::Format_ARGB32_Premultiplied);
    image.fill(QColor(255, 0, 0, 255));
    ImageFrame frame(image);
    emitProviderFrameReady(
        sessionFactory->lastSession(), sessionFactory->lastSession()->lastFrameToken(), &frame);
    drainQueuedProviderResults();

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "RenderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Empty"));

    std::unique_ptr<QSGNode> zeroSizeRoot(item.takePaintNode());
    QVERIFY(zeroSizeRoot == nullptr);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "RenderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Empty"));
    QCOMPARE(primaryDisplayedFrame(item), -1);
    QCOMPARE(displayedImageSize(item), QSizeF(0.0, 0.0));

    item.setSize(QSizeF(40.0, 20.0));

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "RenderWaiting"));
    std::unique_ptr<QSGNode> root(item.takePaintNode());
    QVERIFY(root);

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));

    auto* imageNode = imageNodeInSubtree(root->lastChild());
    QVERIFY(imageNode);
    QVERIFY(imageNode->texture());
    QCOMPARE(imageNode->rect(), contentRect(item));
}

void ImageViewportRenderSceneGraphTest::providerRetainedFrameWaitingForGeometryIgnoresEmptyPaint()
{
    ImageSequenceFactory factory;
    const auto sessionCount = std::make_shared<int>(0);
    const auto metadataRequestCount = std::make_shared<int>(0);
    const auto frameRequestCount = std::make_shared<int>(0);
    const auto lastRequestedFrame = std::make_shared<int>(-1);
    const auto closeCount = std::make_shared<int>(0);
    auto sessionFactory = std::make_shared<CountingProviderSessionFactory>(
        sessionCount, metadataRequestCount, frameRequestCount, lastRequestedFrame, closeCount);
    CountingProviderAdapter adapter(sessionFactory);
    std::unique_ptr<ImageSequenceFactoryResult> result(factory.fromProvider(&adapter));
    QVERIFY(result->sequence());

    QQuickWindow window;
    window.resize(40, 20);
    PaintProbeViewport item;
    item.setParentItem(window.contentItem());
    item.setSize(QSizeF(40.0, 20.0));
    item.setPresentationTarget(
        ImageViewportPresentationTarget(result->sequence()), PresentationTargetTransitionPolicy {});
    const QMetaObject* metaObject = item.metaObject();

    QVERIFY(sessionFactory->lastSession());
    emitProviderMetadataReady(sessionFactory->lastSession(),
        sessionFactory->lastSession()->lastMetadataToken(),
        ImageSequenceProviderMetadata::timedFrameList(QSizeF(4.0, 2.0), { 100, 250 }));
    drainQueuedProviderResults();

    QImage firstImage(4, 2, QImage::Format_ARGB32_Premultiplied);
    firstImage.fill(QColor(255, 0, 0, 255));
    ImageFrame firstFrame(firstImage);
    emitTimedProviderFrameReady(sessionFactory->lastSession(), &firstFrame, 0, 0);

    QVERIFY(commitPaintNode(item));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryDisplayedFrame(item), 0);

    item.setSize(QSizeF(0.0, 20.0));
    QCOMPARE(item.seek(ImageViewportPageRole::Primary, 1).outcome(),
        ImageViewportCommandOutcome::Accepted);
    QCOMPARE(*lastRequestedFrame, 1);

    QImage secondImage(4, 2, QImage::Format_ARGB32_Premultiplied);
    secondImage.fill(QColor(0, 255, 0, 255));
    ImageFrame secondFrame(secondImage);
    emitTimedProviderFrameReady(sessionFactory->lastSession(), &secondFrame, 1, 100);

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "RenderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QVERIFY(hasPendingRenderCommitForTest(item));
    const quint64 pendingPayloadId = pendingRenderPayloadIdForTest(item);

    std::unique_ptr<QSGNode> zeroSizeRoot(item.takePaintNode());
    QVERIFY(zeroSizeRoot == nullptr);
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "RenderWaiting"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Retained"));
    QCOMPARE(primaryRequestedFrame(item), 1);
    QCOMPARE(primaryDisplayedFrame(item), 0);
    QVERIFY(hasPendingRenderCommitForTest(item));
    QCOMPARE(pendingRenderPayloadIdForTest(item), pendingPayloadId);

    item.setSize(QSizeF(40.0, 20.0));
    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Loading"));
    QCOMPARE(requestReasonValue(item), enumValue(metaObject, "RequestReason", "RenderWaiting"));
    QVERIFY(commitPaintNode(item));

    QCOMPARE(requestStatusValue(item), enumValue(metaObject, "RequestStatus", "Ready"));
    QCOMPARE(displayStatusValue(item), enumValue(metaObject, "DisplayStatus", "Ready"));
    QCOMPARE(primaryDisplayedFrame(item), 1);
    QCOMPARE(pendingRenderPayloadIdForTest(item), 0U);
}

QTEST_MAIN(ImageViewportRenderSceneGraphTest)

#include "tst_imageviewport_render_scenegraph.moc"
