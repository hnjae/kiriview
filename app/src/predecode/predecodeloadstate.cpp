// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "predecodeloadstate.h"

#include "diagnostics/diagnosticlogprojection.h"
#include "predecodelogging.h"

#include <QDebug>
#include <utility>

namespace kiriview {
PredecodeLoadState::PredecodeLoadState(qsizetype cacheByteBudget)
    : m_cache(cacheByteBudget)
{
}

void PredecodeLoadState::cacheDisplayedImages(const std::vector<DisplayedPredecodeImage>& images)
{
    qCDebug(kiriviewPredecodeLog) << "cache displayed images"
                                  << "count" << images.size();
    m_cache.setDisplayedImages(images);
    for (const DisplayedPredecodeImage& image : images) {
        if (!image.isCacheable()) {
            qCDebug(kiriviewPredecodeLog)
                << "displayed image cache skipped"
                << "reason"
                << "not-cacheable"
                << "url" << diagnosticSourceReference(image.location.imageUrl());
            continue;
        }

        m_cache.cacheDisplayedImage(true, image.location, *image.displayImage,
            image.embeddedMetadata, image.retainsDisplayOutputAdmission);
    }
}

void PredecodeLoadState::clearWindow() { m_cache.setWindowLocations({}); }

void PredecodeLoadState::retireBackgroundLoad(const DisplayedImageLocation& location)
{
    m_cache.retireQueuedLoads(location);
    if (m_activeWindow.has_value()) {
        m_activeWindow->foregroundOwnedLocation = location;
    }
}

void PredecodeLoadState::reclaimDisplayOutputAliases() { m_cache.reclaimDisplayOutputAliases(); }

void PredecodeLoadState::startWindow(
    const PredecodeLoadWindow& window, const PredecodeActiveLoads& activeLoads)
{
    qCDebug(kiriviewPredecodeLog) << "predecode load window"
                                  << "generation" << window.generation << "foregroundUrl"
                                  << diagnosticSourceReference(
                                         window.foregroundOwnedLocation.imageUrl())
                                  << "locations" << window.locations.size() << "displayedImages"
                                  << window.displayedImages.size() << "parallelLimit"
                                  << window.parallelLimit;
    cancelBackgroundWork();
    const PredecodeWorkScope workScope = window.workScope.isValid()
        ? window.workScope
        : PredecodeWorkScope::scheduleFallback(window.generation);
    m_activeWindow = ActiveWindow {
        window.foregroundOwnedLocation,
        window.firstDisplayContext,
        workScope,
        window.generation,
        window.parallelLimit,
    };
    m_cache.setWindowLocations(window.locations);
    cacheDisplayedImages(window.displayedImages);
    m_cache.enqueueMissingWindowLoads(window.foregroundOwnedLocation, activeLoads, workScope);
}

void PredecodeLoadState::reconcileWindow(const PredecodeActiveLoads& activeLoads)
{
    if (!m_activeWindow.has_value()) {
        return;
    }

    m_cache.enqueueMissingWindowLoads(
        m_activeWindow->foregroundOwnedLocation, activeLoads, m_activeWindow->workScope);
}

bool PredecodeLoadState::canStartMoreLoads(const PredecodeActiveLoads& activeLoads) const
{
    return m_activeWindow.has_value() && m_activeWindow->parallelLimit > 0
        && activeLoads.size() < m_activeWindow->parallelLimit;
}

std::optional<PredecodeLoadStart> PredecodeLoadState::takeNextLoad(
    const PredecodeActiveLoads& activeLoads)
{
    if (!canStartMoreLoads(activeLoads)) {
        return std::nullopt;
    }

    const std::optional<PredecodeRequest> request = m_cache.takeNextRequest(activeLoads);
    if (!request.has_value()) {
        qCDebug(kiriviewPredecodeLog) << "predecode next load unavailable"
                                      << "activeLoads" << activeLoads.size();
        return std::nullopt;
    }

    qCDebug(kiriviewPredecodeLog) << "predecode next load selected"
                                  << "generation" << m_activeWindow->generation << "url"
                                  << diagnosticSourceReference(request->location.imageUrl())
                                  << "activeLoads" << activeLoads.size();
    std::optional<StaticDisplayImagePayload> authoritativeSeed = std::nullopt;
    if (std::optional<PredecodedImage> candidate = m_cache.findCandidate(request->location)) {
        authoritativeSeed = std::move(candidate->displayImage);
    }
    return PredecodeLoadStart {
        ImageDecodeRequest::fromLocation(
            m_activeWindow->generation, request->location, m_activeWindow->firstDisplayContext)
            .withSourceRevision(request->sourceRevision),
        request->workKey(),
        std::move(authoritativeSeed),
    };
}

void PredecodeLoadState::completeWork(const PredecodeWorkKey& workKey)
{
    m_cache.completeWork(workKey);
}

void PredecodeLoadState::cacheDecodedImage(
    const ImageDecodeRequest& request, StaticDisplayImagePayload displayImage)
{
    cacheDecodedImage(request, std::move(displayImage), {});
}

void PredecodeLoadState::cacheDecodedImage(const ImageDecodeRequest& request,
    StaticDisplayImagePayload displayImage, EmbeddedMetadata metadata)
{
    qCDebug(kiriviewPredecodeLog) << "cache decoded predecode image"
                                  << "generation" << request.id() << "url"
                                  << diagnosticSourceReference(request.imageUrl());
    m_cache.cacheImage(request.location(), std::move(displayImage), std::move(metadata));
}

void PredecodeLoadState::cancelBackgroundWork()
{
    qCDebug(kiriviewPredecodeLog) << "predecode load state cancel background";
    m_cache.clearQueuedLoads();
    m_activeWindow.reset();
}

void PredecodeLoadState::clear()
{
    cancelBackgroundWork();
    m_cache.clear();
}

std::optional<PredecodedImage> PredecodeLoadState::findPredecodedImage(
    const DisplayedImageLocation& location) const
{
    return m_cache.findCandidate(location);
}
}
