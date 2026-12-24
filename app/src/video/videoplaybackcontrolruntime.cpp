// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "video/videoplaybackcontrolruntime.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
QString formattedTimestamp(qint64 milliseconds)
{
    if (milliseconds < 0) {
        return QStringLiteral("--:--");
    }

    const qint64 totalSeconds = milliseconds / 1000;
    const qint64 hours = totalSeconds / 3600;
    const qint64 minutes = (totalSeconds % 3600) / 60;
    const qint64 seconds = totalSeconds % 60;
    if (hours > 0) {
        return QStringLiteral("%1:%2:%3")
            .arg(hours)
            .arg(minutes, 2, 10, QLatin1Char('0'))
            .arg(seconds, 2, 10, QLatin1Char('0'));
    }
    return QStringLiteral("%1:%2").arg(minutes).arg(seconds, 2, 10, QLatin1Char('0'));
}

bool sameProjection(const kiriview::VideoPlaybackControlProjection& left,
    const kiriview::VideoPlaybackControlProjection& right)
{
    return left.sourceRevision == right.sourceRevision && left.ready == right.ready
        && left.presentationMode == right.presentationMode
        && left.reserveSpace == right.reserveSpace && left.shown == right.shown
        && left.autoHideEligible == right.autoHideEligible && left.playing == right.playing
        && left.muted == right.muted && left.timelineKind == right.timelineKind
        && left.timelineInteractive == right.timelineInteractive
        && left.sliderValueMsec == right.sliderValueMsec
        && left.sliderMaximumMsec == right.sliderMaximumMsec
        && left.currentTimeText == right.currentTimeText && left.durationText == right.durationText
        && left.scrubbing == right.scrubbing;
}
}

namespace kiriview {
VideoPlaybackControlRuntime::VideoPlaybackControlRuntime(QObject* owner,
    TimerScheduler timerScheduler, VideoPlaybackControlProjectionCallback projectionCallback)
    : m_owner(owner)
    , m_timerScheduler(timerSchedulerWithDefaults(std::move(timerScheduler)))
    , m_projectionCallback(std::move(projectionCallback))
{
}

const VideoPlaybackControlProjection& VideoPlaybackControlRuntime::projection() const
{
    return m_projection;
}

const VideoPlaybackControlMediaSnapshot& VideoPlaybackControlRuntime::mediaSnapshot() const
{
    return m_media;
}

void VideoPlaybackControlRuntime::replaceSource(quint64 sourceRevision)
{
    stopAutoHideTimer();
    m_seekGate.invalidate();
    const bool muted = m_media.muted;
    m_sourceRevision = sourceRevision;
    m_media = {};
    m_media.muted = muted;
    m_interactionActive = false;
    m_explicitlyRevealed = true;
    m_scrubbing = false;
    m_scrubPositionMsec = 0;
    reevaluatePresentationMode();
    publishProjection();
}

void VideoPlaybackControlRuntime::acceptEnvironment(VideoPlaybackControlEnvironment environment)
{
    const std::weak_ptr<void> lifetime = m_callbackLifetime;
    const int previousDelay = m_environment.autoHideDelayMsec;
    m_environment = environment;
    m_environmentKnown = true;
    if (!m_scrubbing && reevaluatePresentationMode()) {
        m_explicitlyRevealed = true;
    }
    if (previousDelay != m_environment.autoHideDelayMsec) {
        stopAutoHideTimer();
        m_autoHideTimer.reset();
        m_timerInterval = {};
    }
    publishProjection();
    if (lifetime.expired()) {
        return;
    }
    synchronizeAutoHideTimer();
}

void VideoPlaybackControlRuntime::acceptMediaSnapshot(VideoPlaybackControlMediaSnapshot snapshot)
{
    const std::weak_ptr<void> lifetime = m_callbackLifetime;
    const bool seekGateWasOpen = timelineKind() == VideoPlaybackTimelineKind::Seekable;
    snapshot.durationMsec = std::max<qint64>(0, snapshot.durationMsec);
    snapshot.positionMsec = std::max<qint64>(0, snapshot.positionMsec);
    if (snapshot.durationMsec > 0) {
        snapshot.positionMsec = (std::min)(snapshot.positionMsec, snapshot.durationMsec);
    }

    const bool readinessChanged = m_media.ready != snapshot.ready;
    const bool playingChanged = m_media.playing != snapshot.playing;
    const bool wasScrubbing = m_scrubbing;
    m_media = snapshot;
    if (!m_media.ready || timelineKind() != VideoPlaybackTimelineKind::Seekable) {
        if (seekGateWasOpen) {
            m_seekGate.invalidate();
        }
        m_scrubbing = false;
    }
    if (wasScrubbing && !m_scrubbing && reevaluatePresentationMode()) {
        m_explicitlyRevealed = true;
    }
    if (readinessChanged || playingChanged) {
        m_explicitlyRevealed = true;
    }
    publishProjection();
    if (lifetime.expired()) {
        return;
    }
    // Position updates arrive more often than the auto-hide delay, so they must not restart it.
    if (readinessChanged || playingChanged || wasScrubbing != m_scrubbing) {
        synchronizeAutoHideTimer();
    }
}

void VideoPlaybackControlRuntime::setInteractionActive(bool active)
{
    if (m_interactionActive == active) {
        return;
    }
    const std::weak_ptr<void> lifetime = m_callbackLifetime;
    m_interactionActive = active;
    if (active) {
        m_explicitlyRevealed = true;
    }
    publishProjection();
    if (lifetime.expired()) {
        return;
    }
    synchronizeAutoHideTimer();
}

void VideoPlaybackControlRuntime::reveal()
{
    if (!m_media.ready) {
        return;
    }
    const std::weak_ptr<void> lifetime = m_callbackLifetime;
    m_explicitlyRevealed = true;
    publishProjection();
    if (lifetime.expired()) {
        return;
    }
    synchronizeAutoHideTimer();
}

void VideoPlaybackControlRuntime::beginScrub()
{
    if (timelineKind() != VideoPlaybackTimelineKind::Seekable) {
        return;
    }
    const std::weak_ptr<void> lifetime = m_callbackLifetime;
    m_scrubbing = true;
    m_scrubPositionMsec = normalizedPosition(m_media.positionMsec);
    m_explicitlyRevealed = true;
    publishProjection();
    if (lifetime.expired()) {
        return;
    }
    synchronizeAutoHideTimer();
}

void VideoPlaybackControlRuntime::updateScrub(qint64 positionMsec)
{
    if (!m_scrubbing) {
        return;
    }
    m_scrubPositionMsec = normalizedPosition(positionMsec);
    publishProjection();
}

std::optional<VideoPlaybackSeekIntent> VideoPlaybackControlRuntime::commitScrub()
{
    if (!m_scrubbing || timelineKind() != VideoPlaybackTimelineKind::Seekable) {
        cancelScrub();
        return std::nullopt;
    }
    const std::weak_ptr<void> lifetime = m_callbackLifetime;
    const qint64 positionMsec = normalizedPosition(m_scrubPositionMsec);
    const VideoPlaybackSeekIntent intent {
        *seekScope(),
        positionMsec,
    };
    m_media.positionMsec = positionMsec;
    m_scrubbing = false;
    if (reevaluatePresentationMode()) {
        m_explicitlyRevealed = true;
    }
    publishProjection();
    if (lifetime.expired() || !acceptsSeekIntent(intent)) {
        return std::nullopt;
    }
    synchronizeAutoHideTimer();
    if (lifetime.expired() || !acceptsSeekIntent(intent)) {
        return std::nullopt;
    }
    return intent;
}

void VideoPlaybackControlRuntime::cancelScrub()
{
    if (!m_scrubbing) {
        return;
    }
    const std::weak_ptr<void> lifetime = m_callbackLifetime;
    m_scrubbing = false;
    if (reevaluatePresentationMode()) {
        m_explicitlyRevealed = true;
    }
    publishProjection();
    if (lifetime.expired()) {
        return;
    }
    synchronizeAutoHideTimer();
}

std::optional<VideoPlaybackSeekIntent> VideoPlaybackControlRuntime::requestSeek(qint64 positionMsec)
{
    if (timelineKind() != VideoPlaybackTimelineKind::Seekable) {
        return std::nullopt;
    }
    const std::weak_ptr<void> lifetime = m_callbackLifetime;
    const qint64 acceptedPosition = normalizedPosition(positionMsec);
    const VideoPlaybackSeekIntent intent {
        *seekScope(),
        acceptedPosition,
    };
    m_media.positionMsec = acceptedPosition;
    m_explicitlyRevealed = true;
    publishProjection();
    if (lifetime.expired() || !acceptsSeekIntent(intent)) {
        return std::nullopt;
    }
    synchronizeAutoHideTimer();
    if (lifetime.expired() || !acceptsSeekIntent(intent)) {
        return std::nullopt;
    }
    return intent;
}

std::optional<VideoPlaybackSeekScope> VideoPlaybackControlRuntime::seekScope() const
{
    if (timelineKind() != VideoPlaybackTimelineKind::Seekable) {
        return std::nullopt;
    }
    return VideoPlaybackSeekScope {
        m_sourceRevision,
        m_seekGate.current(),
    };
}

bool VideoPlaybackControlRuntime::acceptsSeekScope(const VideoPlaybackSeekScope& scope) const
{
    return scope.sourceRevision == m_sourceRevision && m_seekGate.accepts(scope.gateRevision)
        && timelineKind() == VideoPlaybackTimelineKind::Seekable;
}

bool VideoPlaybackControlRuntime::acceptsSeekIntent(const VideoPlaybackSeekIntent& intent) const
{
    return acceptsSeekScope(intent.scope);
}

VideoPlaybackControlProjection VideoPlaybackControlRuntime::projectedState() const
{
    VideoPlaybackControlProjection projection;
    projection.sourceRevision = m_sourceRevision;
    projection.ready = m_media.ready;
    projection.presentationMode = presentationMode();
    projection.reserveSpace = projection.ready
        && projection.presentationMode == VideoPlaybackControlPresentationMode::Fixed;
    projection.autoHideEligible = projection.ready && m_media.playing
        && projection.presentationMode == VideoPlaybackControlPresentationMode::Floating;
    projection.shown = projection.ready
        && (projection.presentationMode == VideoPlaybackControlPresentationMode::Fixed
            || !m_media.playing || m_interactionActive || m_scrubbing || m_explicitlyRevealed);
    projection.playing = m_media.playing;
    projection.muted = m_media.muted;
    projection.timelineKind = timelineKind();
    projection.timelineInteractive = projection.timelineKind == VideoPlaybackTimelineKind::Seekable;
    projection.sliderMaximumMsec
        = projection.timelineInteractive ? m_media.durationMsec : qint64(1);
    projection.sliderValueMsec = projection.timelineInteractive
        ? normalizedPosition(m_scrubbing ? m_scrubPositionMsec : m_media.positionMsec)
        : qint64(0);
    projection.currentTimeText = formattedTimestamp(
        normalizedPosition(m_scrubbing ? m_scrubPositionMsec : m_media.positionMsec));
    projection.durationText = m_media.durationMsec > 0 ? formattedTimestamp(m_media.durationMsec)
                                                       : QStringLiteral("--:--");
    projection.scrubbing = m_scrubbing;
    return projection;
}

VideoPlaybackControlPresentationMode VideoPlaybackControlRuntime::presentationMode() const
{
    return m_presentationMode;
}

bool VideoPlaybackControlRuntime::presentationEnvironmentValid() const
{
    if (!m_environmentKnown || !std::isfinite(m_environment.viewportWidth)
        || !std::isfinite(m_environment.viewportHeight) || !std::isfinite(m_environment.gridUnit)
        || !std::isfinite(m_environment.floatingNaturalWidth)
        || !std::isfinite(m_environment.floatingSideMargin)) {
        return false;
    }
    const qreal requiredExtent
        = m_environment.floatingNaturalWidth + m_environment.floatingSideMargin * 2.0;
    const qreal floatingEntryExtent = requiredExtent + m_environment.gridUnit;
    return m_environment.viewportWidth > 0.0 && m_environment.viewportHeight > 0.0
        && m_environment.gridUnit > 0.0 && m_environment.floatingNaturalWidth > 0.0
        && m_environment.floatingSideMargin >= 0.0 && std::isfinite(requiredExtent)
        && std::isfinite(floatingEntryExtent) && m_environment.autoHideDelayMsec > 0;
}

bool VideoPlaybackControlRuntime::reevaluatePresentationMode()
{
    const VideoPlaybackControlPresentationMode previousMode = m_presentationMode;
    const bool forcedFixed = !presentationEnvironmentValid() || m_environment.mobile
        || m_environment.transientTouchInput || m_environment.longAnimationDurationMsec <= 0;
    if (forcedFixed) {
        m_presentationMode = VideoPlaybackControlPresentationMode::Fixed;
        return previousMode != m_presentationMode;
    }

    const qreal requiredExtent
        = m_environment.floatingNaturalWidth + m_environment.floatingSideMargin * 2.0;
    if (m_presentationMode == VideoPlaybackControlPresentationMode::Floating) {
        const bool remainFloating = m_environment.viewportWidth >= m_environment.gridUnit * 32.0
            && m_environment.viewportHeight >= m_environment.gridUnit * 16.0
            && m_environment.viewportWidth >= requiredExtent;
        if (!remainFloating) {
            m_presentationMode = VideoPlaybackControlPresentationMode::Fixed;
        }
        return previousMode != m_presentationMode;
    }

    const bool enterFloating = m_environment.viewportWidth >= m_environment.gridUnit * 33.0
        && m_environment.viewportHeight >= m_environment.gridUnit * 17.0
        && m_environment.viewportWidth >= requiredExtent + m_environment.gridUnit;
    if (enterFloating) {
        m_presentationMode = VideoPlaybackControlPresentationMode::Floating;
    }
    return previousMode != m_presentationMode;
}

VideoPlaybackTimelineKind VideoPlaybackControlRuntime::timelineKind() const
{
    if (!m_media.ready || m_media.durationMsec <= 0) {
        return VideoPlaybackTimelineKind::Unavailable;
    }
    return m_media.seekable ? VideoPlaybackTimelineKind::Seekable
                            : VideoPlaybackTimelineKind::NonSeekable;
}

qint64 VideoPlaybackControlRuntime::normalizedPosition(qint64 positionMsec) const
{
    const qint64 nonNegativePosition = std::max<qint64>(0, positionMsec);
    return m_media.durationMsec > 0 ? (std::min)(nonNegativePosition, m_media.durationMsec)
                                    : nonNegativePosition;
}

void VideoPlaybackControlRuntime::publishProjection()
{
    VideoPlaybackControlProjection projection = projectedState();
    if (sameProjection(m_projection, projection)) {
        return;
    }
    projection.revision = m_nextProjectionRevision++;
    m_projection = std::move(projection);
    const VideoPlaybackControlProjectionCallback callback = m_projectionCallback;
    const VideoPlaybackControlProjection publishedProjection = m_projection;
    if (callback) {
        callback(publishedProjection);
    }
}

void VideoPlaybackControlRuntime::synchronizeAutoHideTimer()
{
    if (!m_projection.autoHideEligible || m_interactionActive || m_scrubbing
        || !m_explicitlyRevealed) {
        stopAutoHideTimer();
        return;
    }
    ensureAutoHideTimer();
    if (m_autoHideTimer != nullptr) {
        m_autoHideTimer->start(TimerDuration(m_environment.autoHideDelayMsec));
    }
}

void VideoPlaybackControlRuntime::stopAutoHideTimer()
{
    if (m_autoHideTimer != nullptr) {
        m_autoHideTimer->stop();
    }
}

void VideoPlaybackControlRuntime::ensureAutoHideTimer()
{
    if (m_autoHideTimer != nullptr
        && m_timerInterval == TimerDuration(m_environment.autoHideDelayMsec)) {
        return;
    }
    stopAutoHideTimer();
    m_timerInterval = TimerDuration(m_environment.autoHideDelayMsec);
    const std::weak_ptr<void> lifetime = m_callbackLifetime;
    std::unique_ptr<RuntimeTimerHandle> timer
        = m_timerScheduler.singleShotTimer(m_owner, m_timerInterval, [this, lifetime]() {
              if (!lifetime.expired()) {
                  handleAutoHideTimer();
              }
          });
    if (lifetime.expired()) {
        return;
    }
    m_autoHideTimer = std::move(timer);
}

void VideoPlaybackControlRuntime::handleAutoHideTimer()
{
    if (!m_projection.autoHideEligible || m_interactionActive || m_scrubbing) {
        return;
    }
    m_explicitlyRevealed = false;
    publishProjection();
}
}
