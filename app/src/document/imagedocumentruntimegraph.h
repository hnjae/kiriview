// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_IMAGEDOCUMENTRUNTIMEGRAPH_H
#define KIRIVIEW_IMAGEDOCUMENTRUNTIMEGRAPH_H

#include "archive/mediaentrysourcebackend.h"
#include "imagedocumentruntimedependencies.h"
#include "imagedocumentruntimeplan.h"
#include "imagedocumenttypes.h"
#include "imageloadtypes.h"
#include "location/imageurl.h"
#include "metadata/embeddedmetadata.h"
#include "predecode/predecodedimage.h"

#include <QSize>
#include <QString>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

class QObject;

namespace kiriview {
class MediaEntrySourceStore;
class DisplayImageStore;
class ImageDocumentDeletionController;
class ImageDocumentPredecodedImageLookup;
class ImageDocumentRuntimeWorkflow;
class ImageDocumentNavigationController;
class ImageDocumentPredecodeController;
class ImageDocumentState;
class ImageDocumentSourceLoadRequest;
class ImageDocumentPageNavigationService;
class ImageOpenController;
class ImageSpreadPresentationController;
class ImageViewportIntegrationRuntime;
struct ImageViewportProviderMetadataResult;
struct ImageViewportIntegrationTarget;
struct ImageViewportIntegrationProjection;

struct ImageDocumentRuntimeGraphCallbacks
{
    std::function<void(const std::vector<ImageDocumentChange>&)> notify;
    std::function<void(const ImageDocumentSourceLoadRequest&)> loadSource;
    std::function<ResolvedNavigationSource(const QUrl&)> resolveExternalSource;
    std::function<void(const QString&)> fileDeletionFailed;
    std::function<void(const QString&)> unsupportedOpenedCollectionVideoEntered;
    std::function<void(const QString&)> containerNavigationBoundaryReached;
};

class ImageDocumentRuntimeGraph final
{
public:
    ImageDocumentRuntimeGraph(QObject* documentObject, ImageDocumentState& state,
        ImageDocumentRuntimeDependencyOverrides dependencies,
        ImageDocumentRuntimeGraphCallbacks callbacks);
    ~ImageDocumentRuntimeGraph();
    Q_DISABLE_COPY_MOVE(ImageDocumentRuntimeGraph)

    [[nodiscard]] ImageDocumentDeletionController& deletionController() const;
    [[nodiscard]] ImageDocumentNavigationController& navigationController() const;
    [[nodiscard]] ImageSpreadPresentationController& spreadController() const;
    [[nodiscard]] ImageViewportIntegrationRuntime& viewportIntegration() const;
    [[nodiscard]] std::optional<DisplayedPredecodeImage> primaryDisplayedPredecodeImage() const;
    [[nodiscard]] ImageFirstDisplayDecodeContext firstDisplayDecodeContext() const;
    void requestNextViewportTargetAnchorAtEnd();
    [[nodiscard]] MediaEntrySourceVideoPlaybackDeviceResult loadOpenedCollectionVideoPlaybackDevice(
        const OpenedCollectionScopeLocation& openedCollectionScope, const QUrl& videoUrl) const;

    void dispatchPlan(const ImageDocumentRuntimePlan& plan);
    void dispatchSourceLoadPlan(const ImageDocumentRuntimePlan& plan);
    void dispatchTransaction(const ImageDocumentRuntimeTransaction& transaction);
    void shutdownRuntime();

private:
    struct PreparedViewportTargetState;
    struct PreparedViewportRole;
    struct PendingSpreadReplacement;

    struct PendingViewportImageLoad
    {
        ImageLoadSession session;
        std::function<EmbeddedMetadata()> metadata;
    };

    void composeSurfaceAndPresentation(ImageDocumentRuntimeDependencies& dependencies);
    void composeNavigationAndCandidatePorts(ImageDocumentRuntimeDependencies& dependencies);
    void composeWorkflowOwners(QObject* documentObject, ImageDocumentState& state,
        ImageDocumentRuntimeDependencies& dependencies,
        ExternalPredecodedImageFinder externalPredecodedImageFinder,
        ExternalPredecodeDisplayOutputReclaimer externalPredecodeDisplayOutputReclaimer);
    [[nodiscard]] OpenedCollectionScopeLocation pageNavigationOpenedCollectionScope() const;
    void composeWorkflowDispatch();
    bool startViewportImageTarget(const ImageLoadSession& session);
    bool resolveViewportImageTarget(
        const ImageLoadSession& session, std::optional<PredecodedImage> predecoded);
    void prepareSpreadReplacementSecondary(quint64 primarySessionId,
        const ImageLoadSession& session, std::optional<PredecodedImage> predecoded);
    void finishSpreadReplacementPrimaryMetadata(
        const std::shared_ptr<PendingSpreadReplacement>& replacement,
        ImageViewportProviderMetadataResult result);
    void finishSpreadReplacementSecondaryMetadata(
        const std::shared_ptr<PendingSpreadReplacement>& replacement,
        const ImageLoadSession& secondarySession, ImageViewportProviderMetadataResult result);
    [[nodiscard]] bool commitViewportPresentation(
        const ImageLoadSession& primarySession, QSize primaryImageSize);
    bool submitSpreadReplacementTarget(
        const std::shared_ptr<PendingSpreadReplacement>& replacement, bool includeSecondary);
    bool submitSpreadReplacementAdmissionTarget(
        const std::shared_ptr<PendingSpreadReplacement>& replacement);
    void failSpreadReplacement(const std::shared_ptr<PendingSpreadReplacement>& replacement,
        std::optional<ImageLoadFailure> failure, const QString& diagnosticDetail);
    void cancelPendingViewportImageLoad();
    void prepareViewportSecondaryImageTarget(
        const ImageLoadSession& session, std::optional<PredecodedImage> predecoded);
    void clearViewportSecondaryImageTarget();
    void clearViewportTarget();
    void handleViewportProjection(const ImageViewportIntegrationProjection& projection);

    ImageDocumentRuntimeGraphCallbacks m_callbacks;
    ImageDocumentState& m_state;
    std::shared_ptr<int> m_outputPressureReclaimerLifetime = std::make_shared<int>(0);
    std::unique_ptr<MediaEntrySourceStore> m_mediaEntrySourceStore;
    std::unique_ptr<ImageDocumentDeletionController> m_deletionController;
    std::shared_ptr<DisplayImageStore> m_viewportDisplayStore;
    std::unique_ptr<ImageViewportIntegrationRuntime> m_viewportIntegration;
    std::unique_ptr<ImageDocumentPageNavigationService> m_navigationService;
    std::unique_ptr<ImageDocumentPredecodeController> m_predecodeController;
    std::unique_ptr<ImageDocumentPredecodedImageLookup> m_predecodedImageLookup;
    std::unique_ptr<ImageSpreadPresentationController> m_spreadController;
    std::unique_ptr<ImageOpenController> m_openController;
    std::unique_ptr<ImageDocumentNavigationController> m_navigationController;
    std::unique_ptr<ImageDocumentRuntimeWorkflow> m_runtimeWorkflow;
    ImageDecodeDependencies m_imageDecodeDependencies;
    std::shared_ptr<PreparedViewportTargetState> m_preparedViewportTarget;
    std::shared_ptr<PendingSpreadReplacement> m_pendingSpreadReplacement;
    std::optional<PendingViewportImageLoad> m_pendingViewportImageLoad = std::nullopt;
    std::unique_ptr<ImageViewportIntegrationTarget> m_viewportTarget;
    std::optional<ImageLoadSession> m_viewportSecondaryLoadSession = std::nullopt;
    bool m_nextViewportTargetAnchorAtEnd = false;
    quint64 m_sourceLoadPlanRevision = 0;
};
}

#endif
