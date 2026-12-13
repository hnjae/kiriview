// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_DOCUMENTSESSIONDOCUMENTPORTS_H
#define KIRIVIEW_DOCUMENTSESSIONDOCUMENTPORTS_H

#include "archive/mediaentrysourcebackend.h"
#include "decoding/staticimage.h"
#include "location/imagelocation.h"
#include "metadata/embeddedmetadata.h"
#include "navigation/imagedocumentpagecandidatelistsource.h"
#include "navigation/imagedocumentpagenavigationtypes.h"
#include "predecode/predecodedimage.h"
#include "session/activenavigationprojection.h"
#include "session/documentsessiontypes.h"
#include "system/filedeletion.h"
#include "video/videoplaybacksource.h"

#include <QMetaObject>
#include <QRectF>
#include <QSize>
#include <QString>
#include <QUrl>
#include <QtGlobal>
#include <functional>
#include <optional>
#include <vector>

class QObject;

namespace kiriview {
using DocumentSessionSnapshotChangeHandler = std::function<void()>;
using DocumentSessionSnapshotConnector = std::function<std::vector<QMetaObject::Connection>(
    QObject*, DocumentSessionSnapshotChangeHandler)>;

struct DocumentSessionImageDocumentSnapshot
{
    QUrl sourceUrl;
    QString errorString;
    QString windowTitleFileName;
    QUrl displayedUrl;
    OpenedCollectionScopeLocation displayedOpenedCollectionScope;
    QSize primaryImageSize;
    bool loading = false;
    bool completeAuthoritativeDisplayAvailable = false;
    bool ready = false;
    bool error = false;
    bool unsupportedOpenedCollectionVideo = false;
    bool fileDeletionInProgress = false;
    bool openedCollectionScopeActive = false;
    bool ordinaryDirectMediaScopeActive = false;
    bool containerNavigationAvailable = false;
    bool twoPageModeEnabled = false;
    bool twoPageModeAvailable = false;
    bool rightToLeftReadingEnabled = false;
    bool rightToLeftReadingAvailable = false;
    bool fitModeSelected = false;
    bool fitHeightModeSelected = false;
    bool fitWidthModeSelected = false;
    ImageFitModeSelection fitModeSelection = ImageFitModeSelection::Fit;
    bool viewportPannable = false;
    bool zoomPercentKnown = false;
    qreal zoomPercent = 0.0;
    int minimumManualZoomPercent = 0;
    int maximumManualZoomPercent = 0;
    EmbeddedMetadata embeddedMetadata;
    ImageDocumentPageNavigationSnapshot pageNavigationSnapshot;
    ImageDocumentPageCandidateListSnapshot pageCandidateSnapshot;
    ImageDocumentPageActiveNavigationSnapshot activeNavigationSnapshot;
    std::optional<DisplayedPredecodeImage> primaryDisplayedPredecodeImage = std::nullopt;
    ImageFirstDisplayDecodeContext firstDisplayDecodeContext;
    ImageDocumentPageKind snapshotSourceKind = ImageDocumentPageKind::Image;
};

struct DocumentSessionImageDocumentSnapshotPort
{
    std::function<DocumentSessionImageDocumentSnapshot()> snapshot;
    DocumentSessionSnapshotConnector snapshotChanged;
};

struct DocumentSessionImageDocumentSourceCommandPort
{
    std::function<void()> clearSource;
    std::function<MediaEntrySourceVideoPlaybackDeviceResult(
        const OpenedCollectionScopeLocation&, const QUrl&)>
        loadOpenedCollectionVideoPlaybackDevice;
    std::function<void(const ResolvedNavigationSource&)> setSource;
};

struct DocumentSessionImageDocumentPageNavigationCommandPort
{
    std::function<void()> openPreviousPage;
    std::function<void()> openNextPage;
    std::function<void(int)> openImageAtPage;
};

struct DocumentSessionImageDocumentDeletionCommandPort
{
    std::function<void(FileDeletionMode)> deleteDisplayedFile;
};

struct DocumentSessionImageDocumentCommandPort
{
    DocumentSessionImageDocumentSourceCommandPort source;
    DocumentSessionImageDocumentPageNavigationCommandPort pageNavigation;
    DocumentSessionImageDocumentDeletionCommandPort deletion;
};

struct DocumentSessionVideoDocumentSnapshot
{
    QUrl sourceUrl;
    QString errorString;
    QString windowTitleFileName;
    QSize videoSize;
    bool ready = false;
    bool error = false;
    bool hasVideo = false;
    bool videoSeekable = false;
    qint64 videoDuration = 0;
    bool zoomPercentKnown = false;
    int zoomPercent = 0;
    EmbeddedMetadata embeddedMetadata;
};

struct DocumentSessionVideoDocumentSnapshotPort
{
    std::function<DocumentSessionVideoDocumentSnapshot()> snapshot;
    DocumentSessionSnapshotConnector snapshotChanged;
};

struct DocumentSessionActionStateSnapshotPort
{
    std::function<DocumentSessionActionStateSnapshot()> snapshot;
    DocumentSessionSnapshotConnector snapshotChanged;
};

struct DocumentSessionVideoDocumentSourceCommandPort
{
    std::function<void()> clearSource;
    std::function<void(const ResolvedNavigationSource&)> setSource;
    std::function<void(const QUrl&, VideoPlaybackSourceDevice)> setSourceDevice;
};

struct DocumentSessionVideoDocumentPlaybackCommandPort
{
    std::function<void()> stop;
};

struct DocumentSessionVideoDocumentOutputCommandPort
{
    std::function<QObject*()> videoOutput;
    std::function<void(QObject*, const QRectF&, const QRectF&)> setVideoOutputAttachment;
};

struct DocumentSessionVideoDocumentCommandPort
{
    DocumentSessionVideoDocumentSourceCommandPort source;
    DocumentSessionVideoDocumentPlaybackCommandPort playback;
    DocumentSessionVideoDocumentOutputCommandPort output;
};
}

#endif
