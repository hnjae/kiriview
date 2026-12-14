// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_TESTS_MEDIA_ENTRY_SOURCE_TEST_SUPPORT_H
#define KIRIVIEW_TESTS_MEDIA_ENTRY_SOURCE_TEST_SUPPORT_H

#include "archive/mediaentrysourcebackend.h"
#include "image_test_support.h"
#include "location/imagedocumentlocation.h"

#include <QBuffer>
#include <QByteArray>
#include <QString>
#include <QUrl>
#include <atomic>
#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>
#include <vector>

namespace kiriview::TestSupport {
struct InstrumentedMediaEntrySourceFixture
{
    std::vector<MediaEntrySourceEntry> entries;
    std::map<QString, QByteArray> dataByUrl;
};

struct InstrumentedMediaEntrySourceState
{
    std::atomic<int> openCount = 0;
    std::atomic<int> candidateLoadCount = 0;
    std::atomic<int> dataLoadCount = 0;
    std::atomic<int> playbackDeviceLoadCount = 0;
    std::atomic<int> sourceDestructionCount = 0;
    std::atomic<int> waitingCandidateLoadCount = 0;
    std::atomic<int> waitingDataLoadCount = 0;
    std::mutex mutex;
    std::mutex loadBlockMutex;
    std::condition_variable loadBlockChanged;
    std::map<QString, InstrumentedMediaEntrySourceFixture> fixturesByRootUrl;
    bool blockCandidateLoads = false;
    bool blockDataLoads = false;
    bool releaseLoads = false;
};

class InstrumentedMediaEntrySource final : public MediaEntrySource
{
public:
    InstrumentedMediaEntrySource(OpenedCollectionScopeLocation openedCollectionScope,
        std::shared_ptr<InstrumentedMediaEntrySourceState> state)
        : m_openedCollectionScope(std::move(openedCollectionScope))
        , m_state(std::move(state))
    {
    }

    ~InstrumentedMediaEntrySource() override { ++m_state->sourceDestructionCount; }

    MediaEntrySourceEntriesResult loadEntries() override
    {
        ++m_state->candidateLoadCount;
        waitIfBlocked(InstrumentedMediaEntrySourceLoadKind::Candidate);
        std::lock_guard<std::mutex> lock(m_state->mutex);
        return MediaEntrySourceEntries {
            fixture().entries,
        };
    }

    MediaEntrySourceImageDataResult loadImageData(
        const QUrl& imageUrl, ImageSourceDataLease lease = {}) override
    {
        ++m_state->dataLoadCount;
        waitIfBlocked(InstrumentedMediaEntrySourceLoadKind::Data);

        std::lock_guard<std::mutex> lock(m_state->mutex);
        const auto data = fixture().dataByUrl.find(keyForUrl(imageUrl));
        if (data == fixture().dataByUrl.cend()) {
            return std::unexpected(
                MediaEntrySourceError { MediaEntrySourceErrorCause::EntryNotFound,
                    MediaEntrySourceBackendKind::Unknown, MediaEntrySourceOperation::ReadImageData,
                    m_openedCollectionScope.fileUrl(), imageUrl.toString(),
                    QStringLiteral("missing fake media entry source image data") });
        }

        if (!lease.isManaged()) {
            lease = defaultImageSourceDataBudget()->startLease();
        }
        if (!lease.tryReserve(data->second.size())) {
            return std::unexpected(
                MediaEntrySourceError { MediaEntrySourceErrorCause::ResourceLimitExceeded,
                    MediaEntrySourceBackendKind::Unknown, MediaEntrySourceOperation::ReadImageData,
                    m_openedCollectionScope.fileUrl(), imageUrl.toString(),
                    imageSourceDataResourceLimitDiagnostic() });
        }
        return MediaEntrySourceImageData { data->second, std::move(lease) };
    }

    MediaEntrySourceVideoPlaybackDeviceResult loadVideoPlaybackDevice(const QUrl& videoUrl) override
    {
        ++m_state->playbackDeviceLoadCount;

        std::lock_guard<std::mutex> lock(m_state->mutex);
        const auto data = fixture().dataByUrl.find(keyForUrl(videoUrl));
        if (data == fixture().dataByUrl.cend()) {
            return std::unexpected(MediaEntrySourceError {
                MediaEntrySourceErrorCause::EntryNotFound, MediaEntrySourceBackendKind::Unknown,
                MediaEntrySourceOperation::OpenVideoPlaybackDevice,
                m_openedCollectionScope.fileUrl(), videoUrl.toString(),
                QStringLiteral("missing fake media entry source playback device data") });
        }

        auto device = std::make_unique<QBuffer>();
        device->setData(data->second);
        if (!device->open(QIODevice::ReadOnly)) {
            qFatal("cannot open fake video buffer");
        }
        return MediaEntrySourceVideoPlaybackDevice { {}, std::move(device) };
    }

private:
    enum class InstrumentedMediaEntrySourceLoadKind {
        Candidate,
        Data,
    };

    void waitIfBlocked(InstrumentedMediaEntrySourceLoadKind kind)
    {
        std::unique_lock<std::mutex> lock(m_state->loadBlockMutex);
        const bool blocked = kind == InstrumentedMediaEntrySourceLoadKind::Candidate
            ? m_state->blockCandidateLoads
            : m_state->blockDataLoads;
        if (!blocked || m_state->releaseLoads) {
            return;
        }

        std::atomic<int>& waitingCount = kind == InstrumentedMediaEntrySourceLoadKind::Candidate
            ? m_state->waitingCandidateLoadCount
            : m_state->waitingDataLoadCount;
        ++waitingCount;
        m_state->loadBlockChanged.notify_all();
        m_state->loadBlockChanged.wait(lock, [this]() { return m_state->releaseLoads; });
    }

    const InstrumentedMediaEntrySourceFixture& fixture() const
    {
        return m_state->fixturesByRootUrl.at(keyForUrl(m_openedCollectionScope.rootUrl()));
    }

    OpenedCollectionScopeLocation m_openedCollectionScope;
    std::shared_ptr<InstrumentedMediaEntrySourceState> m_state;
};

inline MediaEntrySourceFactory instrumentedMediaEntrySourceFactory(
    std::shared_ptr<InstrumentedMediaEntrySourceState> state)
{
    return [state = std::move(state)](const OpenedCollectionScopeLocation& openedCollectionScope,
               const MediaEntrySourceOpenContext&) -> MediaEntrySourceOpenResult {
        ++state->openCount;
        std::lock_guard<std::mutex> lock(state->mutex);
        if (!state->fixturesByRootUrl.count(keyForUrl(openedCollectionScope.rootUrl()))) {
            return std::unexpected(
                MediaEntrySourceError { MediaEntrySourceErrorCause::ProviderUnavailable,
                    MediaEntrySourceBackendKind::Unknown, MediaEntrySourceOperation::OpenCollection,
                    openedCollectionScope.fileUrl(), {},
                    QStringLiteral("missing fake media entry source fixture") });
        }

        return MediaEntrySourcePtr(
            std::make_shared<InstrumentedMediaEntrySource>(openedCollectionScope, state));
    };
}

inline void blockInstrumentedMediaEntrySourceCandidateLoads(
    const std::shared_ptr<InstrumentedMediaEntrySourceState>& state)
{
    std::lock_guard<std::mutex> lock(state->loadBlockMutex);
    state->blockCandidateLoads = true;
    state->releaseLoads = false;
}

inline void blockInstrumentedMediaEntrySourceDataLoads(
    const std::shared_ptr<InstrumentedMediaEntrySourceState>& state)
{
    std::lock_guard<std::mutex> lock(state->loadBlockMutex);
    state->blockDataLoads = true;
    state->releaseLoads = false;
}

inline void releaseInstrumentedMediaEntrySourceLoads(
    const std::shared_ptr<InstrumentedMediaEntrySourceState>& state)
{
    {
        std::lock_guard<std::mutex> lock(state->loadBlockMutex);
        state->releaseLoads = true;
    }
    state->loadBlockChanged.notify_all();
}

inline std::optional<OpenedCollectionScopeLocation> archiveCollectionForLocalArchiveUrl(
    const QUrl& archiveUrl)
{
    return openedCollectionScopeLocationForLocalArchiveSource(
        kiriview::resolvedNavigationSource(archiveUrl, {}));
}

inline void addInstrumentedMediaEntrySourceFixture(
    std::shared_ptr<InstrumentedMediaEntrySourceState> state,
    const OpenedCollectionScopeLocation& openedCollectionScope,
    std::vector<ImageDocumentPageCandidate> candidates)
{
    InstrumentedMediaEntrySourceFixture fixture;
    fixture.entries.reserve(candidates.size());
    for (const ImageDocumentPageCandidate& candidate : candidates) {
        fixture.entries.push_back(MediaEntrySourceEntry {
            candidate.url,
            candidate.name,
            candidate.kind == ImageDocumentPageKind::Video ? MediaEntrySourceEntryKind::Video
                                                           : MediaEntrySourceEntryKind::Image,
        });
        fixture.dataByUrl[keyForUrl(candidate.url)] = QByteArrayLiteral("image");
    }

    std::lock_guard<std::mutex> lock(state->mutex);
    state->fixturesByRootUrl[keyForUrl(openedCollectionScope.rootUrl())] = std::move(fixture);
}
}

#endif
