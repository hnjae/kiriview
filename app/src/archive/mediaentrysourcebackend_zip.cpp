// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "mediaentrysourcebackend_p.h"

#include "bridge/rustqtconversion.h"
#include "decoding/imagesourcedata.h"
#include "kiriview/src/support/ziparchivereader.cxx.h"
#include "openedcollectionthumbnailpolicy.h"
#include "zipentryname.h"

#include <QFile>
#include <QHash>
#include <QIODevice>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace {
namespace Backend = kiriview::MediaEntrySourceBackendDetail;

constexpr auto backendKind = kiriview::MediaEntrySourceBackendKind::Zip;

struct ZipEntry
{
    std::size_t archiveIndex = 0;
    bool storedPlain = false;
    quint32 crc32 = 0;
    quint64 uncompressedByteCount = 0;
};

struct ZipEnumeration
{
    std::vector<kiriview::MediaEntrySourceEntry> entries;
    QHash<QString, ZipEntry> entryByName;
};

rust::Slice<std::uint8_t> writableRustBytes(char* data, qint64 byteCount)
{
    return rust::Slice<std::uint8_t>(
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast) -- CXX bridge byte view.
        reinterpret_cast<std::uint8_t*>(data), static_cast<std::size_t>(byteCount));
}

template <typename Result>
Result zipErrorResult(kiriview::MediaEntrySourceErrorCause cause,
    kiriview::MediaEntrySourceOperation operation,
    const kiriview::OpenedCollectionScopeLocation& openedCollectionScope,
    QString diagnosticDetail = {}, QString entryPath = {})
{
    return Backend::mediaEntrySourceErrorResult<Result>(
        Backend::mediaEntrySourceError(cause, backendKind, operation, openedCollectionScope,
            std::move(diagnosticDetail), std::move(entryPath)));
}

// Owns its file handle through the Rust reader, so it neither depends on the archive reader's
// lifetime nor shares a file position with image reads on another thread.
class ZipStoredEntryDevice final : public QIODevice
{
public:
    explicit ZipStoredEntryDevice(rust::Box<kiriview::RustZipStoredEntryReader> reader)
        : m_reader(std::move(reader))
    {
    }

    [[nodiscard]] bool isSequential() const override { return false; }

    [[nodiscard]] qint64 size() const override
    {
        return static_cast<qint64>((std::min)(kiriview::rustZipStoredEntryByteCount(*m_reader),
            static_cast<std::uint64_t>((std::numeric_limits<qint64>::max)())));
    }

    bool seek(qint64 position) override
    {
        if (position > size() || !QIODevice::seek(position)) {
            return false;
        }
        m_position = position;
        return true;
    }

protected:
    qint64 readData(char* data, qint64 maximumByteCount) override
    {
        if (maximumByteCount <= 0) {
            return 0;
        }
        const kiriview::RustZipReadResult result = kiriview::rustReadZipStoredEntryAt(*m_reader,
            static_cast<std::uint64_t>(m_position), writableRustBytes(data, maximumByteCount));
        if (!result.succeeded) {
            setErrorString(QStringLiteral("ZIP entry could not be read"));
            return -1;
        }
        const auto byteCount = static_cast<qint64>(result.byte_count);
        m_position += byteCount;
        return byteCount;
    }

    qint64 writeData(const char* data, qint64 maximumByteCount) override
    {
        Q_UNUSED(data)
        Q_UNUSED(maximumByteCount)
        return -1;
    }

private:
    rust::Box<kiriview::RustZipStoredEntryReader> m_reader;
    qint64 m_position = 0;
};

class ZipMediaEntrySource final : public Backend::MediaEntrySourceWithEntrySnapshot
{
public:
    ZipMediaEntrySource(kiriview::OpenedCollectionScopeLocation openedCollectionScope,
        rust::Box<kiriview::RustZipArchiveReader> reader, ZipEnumeration enumeration)
        : Backend::MediaEntrySourceWithEntrySnapshot(
              std::move(openedCollectionScope), backendKind, std::move(enumeration.entries))
        , m_reader(std::move(reader))
        , m_entryByName(std::move(enumeration.entryByName))
    {
    }

protected:
    kiriview::MediaEntrySourceImageDataResult loadAuthorizedImageData(
        const kiriview::MediaEntrySourceEntry& entry, kiriview::ImageSourceDataLease lease) override
    {
        using Result = kiriview::MediaEntrySourceImageDataResult;
        constexpr auto operation = kiriview::MediaEntrySourceOperation::ReadImageData;

        const auto found = m_entryByName.constFind(entry.name);
        if (found == m_entryByName.cend()) {
            return zipErrorResult<Result>(kiriview::MediaEntrySourceErrorCause::EntryNotFound,
                operation, openedCollectionScope(), {}, entry.name);
        }

        kiriview::ImageSourceData sourceData({}, std::move(lease));
        const bool representable = std::in_range<qsizetype>(found->uncompressedByteCount);
        if (!representable
            || !sourceData.tryReserveExpectedByteCount(
                static_cast<qint64>(found->uncompressedByteCount))) {
            return zipErrorResult<Result>(
                kiriview::MediaEntrySourceErrorCause::ResourceLimitExceeded, operation,
                openedCollectionScope(), kiriview::imageSourceDataResourceLimitDiagnostic(),
                entry.name);
        }

        QByteArray bytes(static_cast<qsizetype>(found->uncompressedByteCount), Qt::Uninitialized);
        const kiriview::RustZipOperationResult read = kiriview::rustReadZipEntry(
            *m_reader, found->archiveIndex, writableRustBytes(bytes.data(), bytes.size()));
        if (!read.succeeded) {
            return zipErrorResult<Result>(kiriview::MediaEntrySourceErrorCause::EntryReadFailed,
                operation, openedCollectionScope(), kiriview::Bridge::qtString(read.diagnostic),
                entry.name);
        }
        sourceData.data = std::move(bytes);
        return Backend::mediaEntrySourceImageDataResult(std::move(sourceData));
    }

    kiriview::MediaEntrySourceVideoPlaybackDeviceResult loadAuthorizedVideoPlaybackDevice(
        const kiriview::MediaEntrySourceEntry& entry) override
    {
        using Result = kiriview::MediaEntrySourceVideoPlaybackDeviceResult;
        constexpr auto operation = kiriview::MediaEntrySourceOperation::OpenVideoPlaybackDevice;

        const auto found = m_entryByName.constFind(entry.name);
        if (found == m_entryByName.cend()) {
            return zipErrorResult<Result>(kiriview::MediaEntrySourceErrorCause::EntryNotFound,
                operation, openedCollectionScope(), {}, entry.name);
        }
        if (!found->storedPlain) {
            return zipErrorResult<Result>(
                kiriview::MediaEntrySourceErrorCause::VideoPlaybackUnsupported, operation,
                openedCollectionScope(), {}, entry.name);
        }

        rust::Box<kiriview::RustZipStoredEntryReader> reader
            = kiriview::rustNewZipStoredEntryReader();
        const kiriview::RustZipOperationResult opened
            = kiriview::rustOpenZipStoredEntry(*m_reader, found->archiveIndex, *reader);
        if (!opened.succeeded) {
            return zipErrorResult<Result>(
                kiriview::MediaEntrySourceErrorCause::VideoPlaybackUnsupported, operation,
                openedCollectionScope(), kiriview::Bridge::qtString(opened.diagnostic), entry.name);
        }
        auto device = std::make_unique<ZipStoredEntryDevice>(std::move(reader));
        device->open(QIODevice::ReadOnly | QIODevice::Unbuffered);
        return Backend::mediaEntrySourceVideoPlaybackDeviceResult(std::move(device));
    }

    kiriview::MediaEntrySourceThumbnailMetadataResult loadAuthorizedThumbnailMetadata(
        const kiriview::MediaEntrySourceEntry& entry) override
    {
        using Result = kiriview::MediaEntrySourceThumbnailMetadataResult;
        constexpr auto operation = kiriview::MediaEntrySourceOperation::LoadThumbnailMetadata;

        const auto found = m_entryByName.constFind(entry.name);
        if (found == m_entryByName.cend()) {
            return zipErrorResult<Result>(kiriview::MediaEntrySourceErrorCause::EntryNotFound,
                operation, openedCollectionScope(), {}, entry.name);
        }
        if (!kiriview::openedCollectionEntryPathSupportsThumbnailContentIdentity(
                openedCollectionScope(), entry.name)
            || !std::in_range<qint64>(found->uncompressedByteCount)) {
            return zipErrorResult<Result>(
                kiriview::MediaEntrySourceErrorCause::ThumbnailMetadataUnsupported, operation,
                openedCollectionScope(), {}, entry.name);
        }
        return Backend::mediaEntrySourceThumbnailMetadataResult(
            kiriview::MediaEntrySourceThumbnailMetadata {
                kiriview::MediaEntryContentChecksum {
                    kiriview::MediaEntryContentChecksumAlgorithm::Crc32,
                    found->crc32,
                },
                static_cast<qint64>(found->uncompressedByteCount),
            });
    }

private:
    rust::Box<kiriview::RustZipArchiveReader> m_reader;
    QHash<QString, ZipEntry> m_entryByName;
};

std::expected<ZipEnumeration, kiriview::MediaEntrySourceError> enumerateZipEntries(
    const kiriview::RustZipArchiveReader& reader,
    const kiriview::OpenedCollectionScopeLocation& openedCollectionScope,
    const kiriview::MediaEntrySourceOpenContext& context)
{
    ZipEnumeration enumeration;
    Backend::MediaEntrySourceEnumerationBudget budget(context);
    kiriview::ZipEntryNameDecoder nameDecoder;
    const std::size_t entryCount = kiriview::rustZipEntryCount(reader);
    for (std::size_t index = 0; index < entryCount; ++index) {
        kiriview::RustZipEntry record;
        const kiriview::RustZipOperationResult read
            = kiriview::rustReadZipEntryRecord(reader, index, record);
        if (!read.succeeded) {
            return std::unexpected(Backend::mediaEntrySourceError(
                kiriview::MediaEntrySourceErrorCause::EntryListingFailed, backendKind,
                kiriview::MediaEntrySourceOperation::ListEntries, openedCollectionScope,
                kiriview::Bridge::qtString(read.diagnostic)));
        }

        const QByteArray name = kiriview::Bridge::qtByteArray(record.name);
        const QString entryPath
            = record.name_is_utf8 ? QString::fromUtf8(name) : nameDecoder.decode(name);
        if (const auto admitted
            = budget.admitEntry(entryPath.size(), Backend::collectionEntryNestingDepth(entryPath));
            !admitted) {
            return std::unexpected(Backend::mediaEntrySourceEnumerationError(
                admitted.error(), backendKind, openedCollectionScope));
        }
        if (record.is_directory) {
            continue;
        }

        std::optional<kiriview::MediaEntrySourceEntry> mediaEntry
            = Backend::openedCollectionMediaEntry(openedCollectionScope, entryPath);
        // Different stored names can decode to one path. The first entry keeps the path, so that
        // the listed entry and the loaded bytes stay the same entry.
        if (!mediaEntry.has_value() || enumeration.entryByName.contains(mediaEntry->name)) {
            continue;
        }
        enumeration.entryByName.insert(mediaEntry->name,
            ZipEntry {
                index, record.is_stored_plain, record.crc32, record.uncompressed_byte_count });
        enumeration.entries.push_back(std::move(*mediaEntry));
    }
    return enumeration;
}

kiriview::MediaEntrySourceOpenResult openZipMediaEntrySource(
    const kiriview::OpenedCollectionScopeLocation& openedCollectionScope,
    const kiriview::MediaEntrySourceOpenContext& context)
{
    using Result = kiriview::MediaEntrySourceOpenResult;

    if (context.stopToken.stop_requested()) {
        return Backend::mediaEntrySourceErrorResult<Result>(
            Backend::mediaEntrySourceEnumerationError(
                Backend::MediaEntrySourceEnumerationFailure::OperationCancelled, backendKind,
                openedCollectionScope));
    }

    rust::Box<kiriview::RustZipArchiveReader> reader = kiriview::rustNewZipArchiveReader();
    const QByteArray path = QFile::encodeName(openedCollectionScope.fileUrl().toLocalFile());
    const kiriview::RustZipOperationResult opened
        = kiriview::rustOpenZipArchive(*reader, kiriview::Bridge::rustBytes(path));
    if (!opened.succeeded) {
        return zipErrorResult<Result>(kiriview::MediaEntrySourceErrorCause::CollectionOpenFailed,
            kiriview::MediaEntrySourceOperation::OpenCollection, openedCollectionScope,
            kiriview::Bridge::qtString(opened.diagnostic));
    }

    auto enumeration = enumerateZipEntries(*reader, openedCollectionScope, context);
    if (!enumeration) {
        return Backend::mediaEntrySourceErrorResult<Result>(std::move(enumeration.error()));
    }
    return kiriview::MediaEntrySourcePtr(std::make_shared<ZipMediaEntrySource>(
        openedCollectionScope, std::move(reader), std::move(*enumeration)));
}

}

namespace kiriview::MediaEntrySourceBackendDetail {
const MediaEntrySourceBackendOperations* zipMediaEntrySourceBackendOperations()
{
    static const MediaEntrySourceBackendOperations operations {
        openZipMediaEntrySource,
    };
    return &operations;
}
}
