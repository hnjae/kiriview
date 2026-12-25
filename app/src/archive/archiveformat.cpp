// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "archiveformat.h"

#include <QMimeDatabase>
#include <QMimeType>
#include <QStringView>
#include <algorithm>
#include <array>
#include <optional>

namespace {
using ArchiveMatchResolver = std::optional<kiriview::ArchiveOpenMatch> (*)(const QString&);

struct ArchiveFormat
{
    QStringView scheme;
    QStringView comicExtension;
    QStringView archiveExtension;
    std::array<QStringView, 3> archiveMimeTypes;
    kiriview::ArchiveStorageBackend backend;
    // KDE has a KIO worker for the scheme, so KIOFuse can expose the archive root.
    bool usesKioFuse;
};

const std::array<ArchiveFormat, 4>& archiveFormats()
{
    static const std::array formats {
        ArchiveFormat { u"zip", u"cbz", u"zip", { u"application/zip", u"", u"" },
            kiriview::ArchiveStorageBackend::Zip, true },
        ArchiveFormat { u"tar", u"cbt", u"tar", { u"application/x-tar", u"", u"" },
            kiriview::ArchiveStorageBackend::LibArchive, true },
        ArchiveFormat { u"sevenz", u"cb7", u"7z", { u"application/x-7z-compressed", u"", u"" },
            kiriview::ArchiveStorageBackend::LibArchive, true },
        ArchiveFormat { u"rar", u"cbr", u"rar",
            { u"application/vnd.rar", u"application/x-rar", u"application/x-rar-compressed" },
            kiriview::ArchiveStorageBackend::LibArchive, false },
    };
    return formats;
}

struct ComicArchiveMimeFormat
{
    QLatin1StringView scheme;
    QLatin1StringView mimeType;
};

const auto& comicArchiveMimeFormats()
{
    static const auto formats = std::to_array<ComicArchiveMimeFormat>({
#define KIRIVIEW_IMAGE_MIME_TYPE(mimeType)
#define KIRIVIEW_DIRECT_VIDEO_MIME_TYPE(mimeType)
#define KIRIVIEW_COMIC_ARCHIVE_MIME_TYPE(scheme, mimeType)                                         \
    ComicArchiveMimeFormat { QLatin1StringView(scheme), QLatin1StringView(mimeType) },
#include "format/supportedmediamimetypes.inc"
#undef KIRIVIEW_COMIC_ARCHIVE_MIME_TYPE
#undef KIRIVIEW_DIRECT_VIDEO_MIME_TYPE
#undef KIRIVIEW_IMAGE_MIME_TYPE
    });
    return formats;
}

std::optional<QString> fileNameExtension(QStringView name)
{
    const qsizetype dot = name.lastIndexOf(u'.');
    if (dot <= 0 || dot == name.size() - 1) {
        return std::nullopt;
    }
    return name.sliced(dot + 1).toString().toLower();
}

bool containsMimeType(const std::array<QStringView, 3>& values, QStringView value)
{
    return std::ranges::find(values, value) != values.end();
}

std::optional<kiriview::ArchiveOpenMatch> archiveMatchForUrl(const QUrl& url,
    QMimeDatabase::MatchMode mimeMatchMode, ArchiveMatchResolver matchForFileName,
    ArchiveMatchResolver matchForMimeTypeName)
{
    if (!url.isLocalFile()) {
        return std::nullopt;
    }

    std::optional<kiriview::ArchiveOpenMatch> extensionMatch = matchForFileName(url.fileName());
    if (extensionMatch.has_value()) {
        return extensionMatch;
    }

    const QMimeType mimeType = QMimeDatabase().mimeTypeForFile(url.toLocalFile(), mimeMatchMode);
    return matchForMimeTypeName(mimeType.name());
}

}

namespace kiriview {
ArchiveStorageBackend archiveStorageBackendForRootScheme(const QString& scheme)
{
    const auto found = std::ranges::find_if(archiveFormats(),
        [&scheme](const ArchiveFormat& format) { return format.scheme == scheme; });
    return found == archiveFormats().end() ? ArchiveStorageBackend::None : found->backend;
}

bool archiveRootSchemeUsesKioFuse(const QString& scheme)
{
    return std::ranges::any_of(archiveFormats(), [&scheme](const ArchiveFormat& format) {
        return format.usesKioFuse && format.scheme == scheme;
    });
}

QStringList supportedComicBookArchiveExtensions()
{
    QStringList extensions;
    extensions.reserve(static_cast<qsizetype>(archiveFormats().size()));
    for (const ArchiveFormat& format : archiveFormats()) {
        extensions.append(format.comicExtension.toString());
    }
    extensions.sort();
    extensions.removeDuplicates();
    return extensions;
}

QStringList supportedComicBookArchiveMimeTypes()
{
    QStringList mimeTypes;
    mimeTypes.reserve(static_cast<qsizetype>(comicArchiveMimeFormats().size()));
    for (const ComicArchiveMimeFormat& format : comicArchiveMimeFormats()) {
        mimeTypes.append(format.mimeType.toString());
    }
    mimeTypes.sort();
    mimeTypes.removeDuplicates();
    return mimeTypes;
}

bool isComicBookArchiveFileName(const QString& name)
{
    return comicBookArchiveMatchForFileName(name).has_value();
}

std::optional<ArchiveOpenMatch> comicBookArchiveMatchForFileName(const QString& fileName)
{
    const std::optional<QString> extension = fileNameExtension(fileName);
    if (!extension.has_value()) {
        return std::nullopt;
    }
    const auto found = std::ranges::find_if(archiveFormats(),
        [&extension](const ArchiveFormat& format) { return format.comicExtension == *extension; });
    return found == archiveFormats().end()
        ? std::nullopt
        : std::optional<ArchiveOpenMatch>(
              ArchiveOpenMatch { found->scheme.toString(), ArchiveOpenMatchKind::ComicBook });
}

std::optional<ArchiveOpenMatch> directArchiveOpenMatchForFileName(const QString& fileName)
{
    if (const std::optional<ArchiveOpenMatch> comic = comicBookArchiveMatchForFileName(fileName)) {
        return comic;
    }
    const std::optional<QString> extension = fileNameExtension(fileName);
    if (!extension.has_value()) {
        return std::nullopt;
    }
    const auto found
        = std::ranges::find_if(archiveFormats(), [&extension](const ArchiveFormat& format) {
              return format.archiveExtension == *extension;
          });
    return found == archiveFormats().end()
        ? std::nullopt
        : std::optional<ArchiveOpenMatch>(
              ArchiveOpenMatch { found->scheme.toString(), ArchiveOpenMatchKind::GeneralArchive });
}

std::optional<ArchiveOpenMatch> directArchiveOpenMatchForMimeTypeName(const QString& mimeTypeName)
{
    const auto comic = std::ranges::find_if(
        comicArchiveMimeFormats(), [&mimeTypeName](const ComicArchiveMimeFormat& format) {
            return format.mimeType == mimeTypeName;
        });
    if (comic != comicArchiveMimeFormats().end()) {
        return ArchiveOpenMatch { comic->scheme.toString(), ArchiveOpenMatchKind::ComicBook };
    }
    const auto archive
        = std::ranges::find_if(archiveFormats(), [&mimeTypeName](const ArchiveFormat& format) {
              return containsMimeType(format.archiveMimeTypes, mimeTypeName);
          });
    return archive == archiveFormats().end()
        ? std::nullopt
        : std::optional<ArchiveOpenMatch>(ArchiveOpenMatch {
              archive->scheme.toString(), ArchiveOpenMatchKind::GeneralArchive });
}

std::optional<ArchiveOpenMatch> directArchiveOpenMatchForUrl(const QUrl& url)
{
    return archiveMatchForUrl(url, QMimeDatabase::MatchDefault,
        kiriview::directArchiveOpenMatchForFileName,
        kiriview::directArchiveOpenMatchForMimeTypeName);
}

}
