// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "imageviewportsequenceprovider.h"

#include <QList>
#include <QPointer>
#include <QThread>
#include <algorithm>
#include <memory>
#include <optional>
#include <ranges>
#include <utility>

namespace {
bool containsToken(const QVector<ImageSequenceProviderRequestToken>& tokens,
    ImageSequenceProviderRequestToken token)
{
    return std::ranges::contains(tokens, token);
}

bool constructionMetadataMatches(
    const ImageSequenceProviderMetadata& expected, const ImageSequenceProviderMetadata& candidate)
{
    if (!expected.isSpecified() || !candidate.isSpecified()) {
        return true;
    }
    if (expected.isStill() != candidate.isStill()
        || expected.isTimedFrameList() != candidate.isTimedFrameList()
        || expected.sourceLogicalSize() != candidate.sourceLogicalSize()
        || expected.frameCount() != candidate.frameCount()
        || expected.frameDurations() != candidate.frameDurations()
        || expected.timedPlaybackSupport() != candidate.timedPlaybackSupport()
        || expected.frameSeekSupport() != candidate.frameSeekSupport()
        || expected.positionSeekSupport() != candidate.positionSeekSupport()
        || expected.autoplay() != candidate.autoplay()
        || expected.hasAuthoredAnimationFacts() != candidate.hasAuthoredAnimationFacts()) {
        return false;
    }
    if (!expected.hasAuthoredAnimationFacts()) {
        return true;
    }
    const ImageSequenceAuthoredAnimationFacts expectedFacts = expected.authoredAnimationFacts();
    const ImageSequenceAuthoredAnimationFacts candidateFacts = candidate.authoredAnimationFacts();
    return expectedFacts.autoplay() == candidateFacts.autoplay()
        && expectedFacts.loopMode() == candidateFacts.loopMode()
        && expectedFacts.loopCount() == candidateFacts.loopCount();
}

void submitProviderEvent(
    ImageSequenceProviderSession& session, const ImageSequenceProviderEvent& event)
{
    (void)session.submitEvent(event);
}

void submitProviderFrameEvent(ImageSequenceProviderSession& session,
    ImageSequenceProviderRequestToken token,
    std::unique_ptr<ImageSequenceProviderFrameHandle> frameHandle,
    ImageSequenceProviderFrameEnvelope envelope, bool provisional)
{
    const ImageSequenceProviderEvent event = provisional
        ? ImageSequenceProviderEvent::provisionalFrameReady(token, frameHandle.get(), envelope)
        : ImageSequenceProviderEvent::frameReady(token, frameHandle.get(), envelope);
    if (session.submitEvent(event) == ImageSequenceProviderEventSubmissionOutcome::Accepted) {
        [[maybe_unused]] auto* const transferredHandle = frameHandle.release();
    }
}

void submitProviderFailureEvent(ImageSequenceProviderSession& session,
    ImageSequenceProviderRequestToken token, ImageSequenceProviderFailure failure)
{
    std::unique_ptr<ImageSequenceProviderFailureHandle> failureHandle(
        failure.applicationFailureHandle());
    const ImageSequenceProviderEvent event
        = ImageSequenceProviderEvent::failed(token, std::move(failure));
    if (session.submitEvent(event) == ImageSequenceProviderEventSubmissionOutcome::Accepted) {
        [[maybe_unused]] auto* const transferredHandle = failureHandle.release();
    }
}

class ImageViewportProviderSession final : public ImageSequenceProviderSession
{
public:
    ImageViewportProviderSession(std::shared_ptr<kiriview::ImageViewportProviderResource> resource,
        std::shared_ptr<bool> deliveredTransparentPixels)
        : m_resource(std::move(resource))
        , m_deliveredTransparentPixels(std::move(deliveredTransparentPixels))
    {
    }

    ~ImageViewportProviderSession() override { close(); }
    Q_DISABLE_COPY_MOVE(ImageViewportProviderSession)

    void request(const ImageSequenceProviderRequest& request) override
    {
        if (m_closed || !request.isValid()) {
            return;
        }
        switch (request.kind()) {
        case ImageSequenceProviderRequestKind::Metadata:
            requestMetadata(request);
            return;
        case ImageSequenceProviderRequestKind::Frame:
        case ImageSequenceProviderRequestKind::Position:
        case ImageSequenceProviderRequestKind::Playback:
            requestFrame(request);
            return;
        case ImageSequenceProviderRequestKind::Cancel:
            cancel(request.tokens());
            return;
        case ImageSequenceProviderRequestKind::Close:
            close();
            return;
        }
    }

private:
    struct ActiveFrameWork
    {
        kiriview::ImageViewportProviderWorkIdentity identity;
        bool provisionalEmitted = false;
        bool provisionalPending = false;
    };

    [[nodiscard]] kiriview::ImageViewportProviderWorkIdentity identity(
        const ImageSequenceProviderRequest& request) const
    {
        return {
            m_resource->sourceGeneration(),
            request.role(),
            request.token(),
            request.demand().demandRevision(),
            m_resource->locationIdentity(),
        };
    }

    void requestMetadata(const ImageSequenceProviderRequest& request)
    {
        kiriview::ImageViewportProviderWorkIdentity work {
            m_resource->sourceGeneration(),
            request.role(),
            request.token(),
            {},
            m_resource->locationIdentity(),
        };
        m_metadataWork = work;
        const QPointer<ImageViewportProviderSession> guard(this);
        m_resource->requestMetadata(work,
            [guard](const kiriview::ImageViewportProviderWorkIdentity& completed,
                kiriview::ImageViewportProviderMetadataResult result) {
                if (guard) {
                    guard->completeMetadata(completed, std::move(result));
                }
            });
    }

    void requestFrame(const ImageSequenceProviderRequest& request)
    {
        const kiriview::ImageViewportProviderWorkIdentity work = identity(request);
        m_frameWork = ActiveFrameWork {
            work,
            false,
            false,
        };
        const int resolvedFrame = request.kind() == ImageSequenceProviderRequestKind::Frame
            ? request.frame()
            : request.resolvedFrame();
        const kiriview::ImageViewportProviderFrameRequest providerRequest {
            resolvedFrame,
            request.demand(),
        };
        const QPointer<ImageViewportProviderSession> guard(this);
        m_resource->requestFrame(work, providerRequest,
            [guard](const kiriview::ImageViewportProviderWorkIdentity& completed,
                kiriview::ImageViewportProviderPreparedFrame result) {
                if (guard) {
                    guard->completeFrame(completed, std::move(result));
                }
            });
    }

    void completeMetadata(const kiriview::ImageViewportProviderWorkIdentity& identity,
        kiriview::ImageViewportProviderMetadataResult result)
    {
        if (m_closed || !m_metadataWork.has_value() || identity != *m_metadataWork) {
            return;
        }
        m_metadataWork.reset();
        if (result.metadata.has_value() && result.metadata->isValid()) {
            submitProviderEvent(*this,
                ImageSequenceProviderEvent::metadataReady(
                    identity.requestToken, std::move(*result.metadata)));
            return;
        }
        const ImageSequenceProviderFailureCause cause
            = result.failureCause == ImageSequenceProviderFailureCause::Unavailable
            ? ImageSequenceProviderFailureCause::ProviderInternal
            : result.failureCause;
        submitProviderFailureEvent(
            *this, identity.requestToken, m_resource->failure(cause, std::move(result.failure)));
    }

    void completeFrame(const kiriview::ImageViewportProviderWorkIdentity& identity,
        kiriview::ImageViewportProviderPreparedFrame result)
    {
        if (m_closed || !m_frameWork.has_value() || identity != m_frameWork->identity) {
            return;
        }
        if (result.isUnsupported()) {
            m_frameWork.reset();
            submitProviderEvent(*this,
                ImageSequenceProviderEvent::unsupported(
                    identity.requestToken, *result.unsupportedCause));
            return;
        }
        if (result.isProvisional()) {
            if (m_frameWork->provisionalEmitted || m_frameWork->provisionalPending
                || !result.isReady()) {
                return;
            }
            m_frameWork->provisionalPending = true;
            requestFrameHandle(identity, std::move(result));
            return;
        }

        if (!result.isReady()) {
            m_frameWork.reset();
            const ImageSequenceProviderFailureCause cause
                = result.failureCause == ImageSequenceProviderFailureCause::Unavailable
                ? ImageSequenceProviderFailureCause::ProviderInternal
                : result.failureCause;
            submitProviderFailureEvent(*this, identity.requestToken,
                m_resource->failure(cause, std::move(result.failure)));
            return;
        }

        requestFrameHandle(identity, std::move(result));
    }

    void requestFrameHandle(const kiriview::ImageViewportProviderWorkIdentity& identity,
        kiriview::ImageViewportProviderPreparedFrame result)
    {
        const QPointer<ImageViewportProviderSession> guard(this);
        const kiriview::ImageViewportProviderPreparedFrame handleRequest = result;
        m_resource->requestFrameHandle(this, identity, handleRequest,
            [guard, result = std::move(result)](
                const kiriview::ImageViewportProviderWorkIdentity& completed,
                std::unique_ptr<ImageSequenceProviderFrameHandle> handle) mutable {
                if (guard) {
                    guard->completeFrameHandle(completed, result, std::move(handle));
                }
            });
    }

    void reportDeliveredTransparency()
    {
        if (m_resource->deliveredTransparentPixels()) {
            *m_deliveredTransparentPixels = true;
        }
    }

    void completeFrameHandle(const kiriview::ImageViewportProviderWorkIdentity& identity,
        const kiriview::ImageViewportProviderPreparedFrame& result,
        std::unique_ptr<ImageSequenceProviderFrameHandle> handle)
    {
        if (m_closed || !m_frameWork.has_value() || identity != m_frameWork->identity) {
            return;
        }
        if (result.isProvisional()) {
            m_frameWork->provisionalPending = false;
            if (!handle || m_frameWork->provisionalEmitted) {
                return;
            }
            m_frameWork->provisionalEmitted = true;
            reportDeliveredTransparency();
            submitProviderFrameEvent(
                *this, identity.requestToken, std::move(handle), result.envelope, true);
            return;
        }

        if (!handle) {
            m_frameWork.reset();
            submitProviderFailureEvent(*this, identity.requestToken,
                m_resource->failure(
                    ImageSequenceProviderFailureCause::ResourceExhausted, std::nullopt));
            return;
        }
        if (result.authoritativeStillDisplayImage.has_value()
            && !m_resource->acceptAuthoritativeStillDisplayImage(identity, result)) {
            m_frameWork.reset();
            submitProviderFailureEvent(*this, identity.requestToken,
                m_resource->failure(
                    ImageSequenceProviderFailureCause::ProviderInternal, std::nullopt));
            return;
        }
        m_frameWork.reset();
        reportDeliveredTransparency();
        submitProviderFrameEvent(
            *this, identity.requestToken, std::move(handle), result.envelope, false);
    }

    void cancel(const QVector<ImageSequenceProviderRequestToken>& tokens)
    {
        m_resource->cancel(tokens);
        if (m_metadataWork.has_value() && containsToken(tokens, m_metadataWork->requestToken)) {
            const ImageSequenceProviderRequestToken token = m_metadataWork->requestToken;
            m_metadataWork.reset();
            submitProviderEvent(*this, ImageSequenceProviderEvent::cancelled(token));
        }
        if (m_frameWork.has_value() && containsToken(tokens, m_frameWork->identity.requestToken)) {
            const ImageSequenceProviderRequestToken token = m_frameWork->identity.requestToken;
            m_frameWork.reset();
            submitProviderEvent(*this, ImageSequenceProviderEvent::cancelled(token));
        }
    }

    void close()
    {
        if (m_closed) {
            return;
        }
        m_closed = true;
        m_metadataWork.reset();
        m_frameWork.reset();
        m_resource->close();
    }

    std::shared_ptr<kiriview::ImageViewportProviderResource> m_resource;
    std::shared_ptr<bool> m_deliveredTransparentPixels;
    std::optional<kiriview::ImageViewportProviderWorkIdentity> m_metadataWork = std::nullopt;
    std::optional<ActiveFrameWork> m_frameWork = std::nullopt;
    bool m_closed = false;
};
}

namespace kiriview {
class ImageViewportSequenceProviderPrivate final : public QObject
{
public:
    ImageViewportSequenceProviderPrivate(
        std::shared_ptr<ImageViewportProviderResource> initialResource,
        ImageViewportProviderResourceFactory resourceFactory)
        : m_constructionMetadata(initialResource == nullptr
                  ? ImageSequenceProviderMetadata {}
                  : initialResource->constructionMetadata())
        , m_sourceGeneration(initialResource == nullptr ? 0 : initialResource->sourceGeneration())
        , m_locationIdentity(
              initialResource == nullptr ? QString {} : initialResource->locationIdentity())
        , m_projectionResource(initialResource)
        , m_initialResource(std::move(initialResource))
        , m_resourceFactory(std::move(resourceFactory))
    {
    }

    ~ImageViewportSequenceProviderPrivate() override
    {
        if (m_initialResource != nullptr) {
            m_initialResource->close();
        }
    }
    Q_DISABLE_COPY_MOVE(ImageViewportSequenceProviderPrivate)

    [[nodiscard]] ImageSequenceProviderMetadata constructionMetadata() const
    {
        return m_constructionMetadata;
    }

    ImageSequenceProviderSessionFactoryResult createSession()
    {
        const std::optional<ImageSequenceProviderSessionFactoryResult> result
            = invokeOnAffinity<ImageSequenceProviderSessionFactoryResult>(
                [this]() { return createSessionOnAffinity(); });
        return result.value_or(ImageSequenceProviderSessionFactoryResult::failed(
            ImageSequenceProviderFailure(ImageSequenceProviderFailureCause::ProviderInternal)));
    }

    [[nodiscard]] std::optional<StaticDisplayImagePayload> currentStillDisplayImage(
        ImageViewportDemandRevisionToken demandRevision)
    {
        const auto result
            = invokeOnAffinity<std::optional<StaticDisplayImagePayload>>([this, demandRevision]() {
                  const std::shared_ptr<ImageViewportProviderResource> resource
                      = m_projectionResource.lock();
                  return resource == nullptr ? std::optional<StaticDisplayImagePayload> {}
                                             : resource->currentStillDisplayImage(demandRevision);
              });
        return result.value_or(std::optional<StaticDisplayImagePayload> {});
    }

    bool acceptDisplayedStillDisplayImage(
        ImageViewportPageRole role, ImageViewportDemandRevisionToken demandRevision)
    {
        const std::optional<bool> result = invokeOnAffinity<bool>([this, role, demandRevision]() {
            const std::shared_ptr<ImageViewportProviderResource> resource
                = m_projectionResource.lock();
            return resource != nullptr
                && resource->acceptDisplayedStillDisplayImage(role, demandRevision);
        });
        return result.value_or(false);
    }

    [[nodiscard]] std::optional<ImageLoadFailure> resolveFailure(
        ImageSequenceProviderFailureReference reference)
    {
        const auto result = invokeOnAffinity<std::optional<ImageLoadFailure>>([this, reference]() {
            // A failure reference is issued by the registry of the resource that
            // raised it, so every registry the adapter ever handed out is a
            // valid lookup target; references are globally unique.
            for (const IssuedResource& issued : std::as_const(m_issuedResources)) {
                if (issued.failureRegistry == nullptr) {
                    continue;
                }
                const std::optional<ImageLoadFailure> failure
                    = issued.failureRegistry->resolve(reference);
                if (failure.has_value()) {
                    return failure;
                }
            }
            return std::optional<ImageLoadFailure> {};
        });
        return result.value_or(std::optional<ImageLoadFailure> {});
    }

    [[nodiscard]] bool deliveredTransparentPixels()
    {
        return invokeOnAffinity<bool>([this]() {
            return *m_deliveredTransparentPixels;
        }).value_or(false);
    }

private:
    struct IssuedResource
    {
        std::weak_ptr<ImageViewportProviderResource> resource;
        std::weak_ptr<ImageViewportProviderSource> source;
        std::shared_ptr<ImageViewportFailureRegistry> failureRegistry;
    };

    template <typename Result, typename Function>
    [[nodiscard]] std::optional<Result> invokeOnAffinity(Function&& function)
    {
        if (QThread::currentThread() == thread()) {
            return std::invoke(std::forward<Function>(function));
        }
        std::optional<Result> result = std::nullopt;
        const bool invoked = QMetaObject::invokeMethod(
            this,
            [&result, function = std::forward<Function>(function)]() mutable {
                result = std::invoke(std::move(function));
            },
            Qt::BlockingQueuedConnection);
        return invoked ? std::move(result) : std::nullopt;
    }

    ImageSequenceProviderSessionFactoryResult createSessionOnAffinity()
    {
        pruneResources();
        std::shared_ptr<ImageViewportProviderResource> resource
            = std::exchange(m_initialResource, {});
        if (resource == nullptr && m_resourceFactory) {
            resource = m_resourceFactory();
        }
        if (resource == nullptr) {
            return ImageSequenceProviderSessionFactoryResult::failed(
                ImageSequenceProviderFailure(ImageSequenceProviderFailureCause::ProviderInternal));
        }

        const std::shared_ptr<ImageViewportProviderSource> source
            = resource->providerSource().lock();
        const bool aliasesLiveMutableState = std::ranges::any_of(
            m_issuedResources, [&resource, &source](const auto& issued) {
                const std::shared_ptr<ImageViewportProviderResource> live = issued.resource.lock();
                return live == resource || (source != nullptr && issued.source.lock() == source);
            });
        if (source == nullptr || aliasesLiveMutableState
            || resource->sourceGeneration() != m_sourceGeneration
            || resource->locationIdentity() != m_locationIdentity
            || !constructionMetadataMatches(
                m_constructionMetadata, resource->constructionMetadata())) {
            return ImageSequenceProviderSessionFactoryResult::failed(
                ImageSequenceProviderFailure(ImageSequenceProviderFailureCause::ProviderInternal));
        }

        m_issuedResources.push_back({ resource, source, resource->failureRegistry() });
        return ImageSequenceProviderSessionFactoryResult::created(
            new ImageViewportProviderSession(std::move(resource), m_deliveredTransparentPixels));
    }

    void pruneResources()
    {
        for (qsizetype index = m_issuedResources.size() - 1; index >= 0; --index) {
            const IssuedResource& issued = m_issuedResources.at(index);
            if (issued.resource.expired() && issued.source.expired()) {
                m_issuedResources.removeAt(index);
            }
        }
    }

    ImageSequenceProviderMetadata m_constructionMetadata;
    quint64 m_sourceGeneration = 0;
    QString m_locationIdentity;
    std::weak_ptr<ImageViewportProviderResource> m_projectionResource;
    std::shared_ptr<ImageViewportProviderResource> m_initialResource;
    ImageViewportProviderResourceFactory m_resourceFactory;
    QList<IssuedResource> m_issuedResources;
    std::shared_ptr<bool> m_deliveredTransparentPixels = std::make_shared<bool>(false);
};

namespace {
    std::shared_ptr<ImageViewportSequenceProviderPrivate> makeProviderPrivate(
        std::shared_ptr<ImageViewportProviderResource> initialResource,
        ImageViewportProviderResourceFactory resourceFactory)
    {
        return std::shared_ptr<ImageViewportSequenceProviderPrivate>(
            new ImageViewportSequenceProviderPrivate(
                std::move(initialResource), std::move(resourceFactory)),
            [](ImageViewportSequenceProviderPrivate* providerPrivate) {
                if (providerPrivate->thread() == QThread::currentThread()) {
                    delete providerPrivate;
                    return;
                }
                providerPrivate->deleteLater();
            });
    }
}

ImageViewportSequenceProvider::ImageViewportSequenceProvider(
    std::shared_ptr<ImageViewportProviderResource> initialResource,
    ImageViewportProviderResourceFactory resourceFactory, QObject* parent)
    : ImageSequenceProviderAdapter(parent)
    , m_private(makeProviderPrivate(std::move(initialResource), std::move(resourceFactory)))
{
}

ImageSequenceProviderDescriptor ImageViewportSequenceProvider::descriptor() const
{
    if (m_private == nullptr) {
        return {};
    }
    const std::shared_ptr<ImageViewportSequenceProviderPrivate> providerPrivate = m_private;
    return ImageSequenceProviderDescriptor(providerPrivate->constructionMetadata(),
        ImageSequenceProviderThreadingContract::AffinityBound,
        [providerPrivate]() { return providerPrivate->createSession(); });
}

std::optional<StaticDisplayImagePayload> ImageViewportSequenceProvider::currentStillDisplayImage(
    ImageViewportDemandRevisionToken demandRevision) const
{
    return m_private == nullptr ? std::nullopt
                                : m_private->currentStillDisplayImage(demandRevision);
}

bool ImageViewportSequenceProvider::acceptDisplayedStillDisplayImage(
    ImageViewportPageRole role, ImageViewportDemandRevisionToken demandRevision)
{
    return m_private != nullptr
        && m_private->acceptDisplayedStillDisplayImage(role, demandRevision);
}

std::optional<ImageLoadFailure> ImageViewportSequenceProvider::resolveFailure(
    ImageSequenceProviderFailureReference reference) const
{
    return m_private == nullptr ? std::nullopt : m_private->resolveFailure(reference);
}

bool ImageViewportSequenceProvider::deliveredTransparentPixels() const
{
    return m_private != nullptr && m_private->deliveredTransparentPixels();
}
}
