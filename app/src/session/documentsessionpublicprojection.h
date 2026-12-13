// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_DOCUMENTSESSIONPUBLICPROJECTION_H
#define KIRIVIEW_DOCUMENTSESSIONPUBLICPROJECTION_H

#include "metadata/embeddedmetadata.h"
#include "navigation/imagedocumentpagecandidatelistsource.h"
#include "predecode/predecodedimage.h"
#include "session/activenavigationprojection.h"
#include "session/documentsessiontypes.h"

#include <QSize>
#include <QString>
#include <QUrl>
#include <optional>

namespace kiriview {
struct DocumentSessionPublicProjectionInput
{
    DocumentSessionKind documentKind = DocumentSessionKind::Empty;
    bool directImageLoadMayUseImageDocumentSourceScope = false;
    bool imageSourceMayRepresentDocument = false;
    bool fileDeletionInProgress = false;
    DirectMediaActiveNavigationInput directMediaNavigation;
    ImageDocumentPageActiveNavigationSnapshot imageDocumentPageNavigation;
    QString imageWindowTitleFileName;
    QSize imageDirectMediaSize;
    QString videoWindowTitleFileName;
    QSize videoDirectMediaSize;
    bool imageReadyForDeletion = false;
    bool directImageReplacementPending = false;
    bool videoSourcePresent = false;
    bool videoError = false;
    bool displayedMediaOpenWithAvailable = false;
    bool openedCollectionVideoActive = false;
};

struct DocumentSessionPublicSessionLeafSnapshot
{
    QUrl sourceUrl;
    DocumentSessionKind documentKind = DocumentSessionKind::Empty;
    QString sessionErrorString;
    bool fileDeletionInProgress = false;
    bool directImageLoadMayUseImageDocumentSourceScope = false;
    DirectMediaActiveNavigationInput directMediaNavigation;
    ActiveNavigationRevealIntent activeNavigationRevealIntent = ActiveNavigationRevealIntent::None;
    ActiveNavigationRevealDirection activeNavigationRevealDirection
        = ActiveNavigationRevealDirection::None;
    bool openedCollectionVideoActive = false;
};

struct DocumentSessionPublicImageLeafSnapshot
{
    QUrl sourceUrl;
    ImageDocumentPageKind sourceKind = ImageDocumentPageKind::Image;
    bool sourceMayRepresentDocument = false;
    ImageDocumentPageActiveNavigationSnapshot pageNavigation;
    ImageDocumentPageNavigationSnapshot pageNavigationRows;
    ImageDocumentPageCandidateListSnapshot pageCandidateSnapshot;
    QUrl displayedUrl;
    OpenedCollectionScopeLocation displayedOpenedCollectionScope;
    QString windowTitleFileName;
    QSize directMediaSize;
    EmbeddedMetadata embeddedMetadata;
    bool loading = false;
    bool completeAuthoritativeDisplayAvailable = false;
    bool readyForDeletion = false;
    bool readyForInformation = false;
    bool error = false;
    bool fileDeletionInProgress = false;
    bool openedCollectionScopeActive = false;
    bool ordinaryDirectMediaScopeActive = false;
    bool unsupportedOpenedCollectionVideo = false;
    bool directImageReplacementPending = false;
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
    QString errorString;
    std::optional<DisplayedPredecodeImage> primaryDisplayedPredecodeImage = std::nullopt;
    ImageFirstDisplayDecodeContext firstDisplayDecodeContext;
};

struct DocumentSessionPublicVideoLeafSnapshot
{
    QUrl sourceUrl;
    QString windowTitleFileName;
    QSize directMediaSize;
    EmbeddedMetadata embeddedMetadata;
    bool ready = false;
    bool hasVideo = false;
    bool sourcePresent = false;
    bool error = false;
    bool videoSeekable = false;
    qint64 videoDuration = 0;
    bool zoomPercentKnown = false;
    int zoomPercent = 0;
    QString errorString;
};

struct DocumentSessionPublicOperationAvailabilitySnapshot
{
    bool displayedMediaOpenWithAvailable = false;
};

struct DocumentSessionPublicSnapshotInput
{
    quint64 inputRevision = 0;
    DocumentSessionPublicSessionLeafSnapshot session;
    DocumentSessionPublicImageLeafSnapshot image;
    DocumentSessionPublicVideoLeafSnapshot video;
    DocumentSessionPublicOperationAvailabilitySnapshot operations;
};

DocumentSessionPublicProjection projectDocumentSessionPublicState(
    const DocumentSessionPublicProjectionInput& input);

DocumentSessionPublicSnapshot projectDocumentSessionPublicSnapshot(
    const DocumentSessionPublicSnapshotInput& input, quint64 revision);
}

#endif
