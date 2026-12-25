// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_MEDIAINFORMATIONPROJECTION_H
#define KIRIVIEW_MEDIAINFORMATIONPROJECTION_H

#include "location/imagelocation.h"
#include "metadata/embeddedmetadata.h"

#include <QSize>
#include <QString>
#include <QUrl>
#include <QtGlobal>
#include <optional>
#include <vector>

namespace kiriview {
enum class DocumentSessionKind;

enum class MediaInformationKind {
    Empty,
    Image,
    Video,
};

enum class MediaInformationOpenContainingFolderKind {
    RevealTarget,
    OpenLocation,
};

struct MediaInformationOpenContainingFolderRequest
{
    MediaInformationOpenContainingFolderKind kind
        = MediaInformationOpenContainingFolderKind::RevealTarget;
    QUrl targetUrl;

    friend bool operator==(const MediaInformationOpenContainingFolderRequest& left,
        const MediaInformationOpenContainingFolderRequest& right)
    {
        return left.kind == right.kind && left.targetUrl == right.targetUrl;
    }
};

struct MediaInformationProjectionRow
{
    QString label;
    QString value;

    friend bool operator==(
        const MediaInformationProjectionRow& left, const MediaInformationProjectionRow& right)
    {
        return left.label == right.label && left.value == right.value;
    }
};

struct MediaInformationProjectionSnapshot
{
    quint64 revision = 0;
    quint64 inputRevision = 0;
    bool available = false;
    // The previous item's information, shown until its replacement is ready. It admits no command.
    bool retained = false;
    MediaInformationKind kind = MediaInformationKind::Empty;
    QUrl targetUrl;
    std::optional<MediaInformationOpenContainingFolderRequest> openContainingFolderRequest
        = std::nullopt;
    QString title;
    QString summary;
    QString mediaSectionTitle;
    // Empty unless the selected image is loading.
    QString loadingTitle;
    bool canCopyFilePath = false;
    bool canOpenContainingFolder = false;
    std::vector<MediaInformationProjectionRow> generalRows;
    std::vector<MediaInformationProjectionRow> mediaRows;
    std::vector<MediaInformationProjectionRow> cameraRows;
    std::vector<MediaInformationProjectionRow> advancedRows;
};

struct MediaInformationProjectionInput
{
    quint64 inputRevision = 0;
    DocumentSessionKind documentKind {};
    bool imageReady = false;
    bool imageLoading = false;
    QUrl imageSourceUrl;
    bool imageUnsupportedOpenedCollectionVideo = false;
    QUrl imageDisplayedUrl;
    OpenedCollectionScopeLocation imageDisplayedOpenedCollectionScope;
    QSize imageSize;
    EmbeddedMetadata imageEmbeddedMetadata;
    QUrl videoSourceUrl;
    OpenedCollectionScopeLocation videoOpenedCollectionScope;
    QSize videoSize;
    EmbeddedMetadata videoEmbeddedMetadata;
};

MediaInformationProjectionSnapshot projectMediaInformation(
    const MediaInformationProjectionInput& input, quint64 revision);
MediaInformationProjectionSnapshot retainedMediaInformation(
    MediaInformationProjectionSnapshot previous, const MediaInformationProjectionSnapshot& pending);
bool sameMediaInformationProjectionSnapshot(const MediaInformationProjectionSnapshot& left,
    const MediaInformationProjectionSnapshot& right);
QString mediaInformationDisplayPathForUrl(const QUrl& url);
}

#endif
