// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_IMAGELOADFAILURE_H
#define KIRIVIEW_IMAGELOADFAILURE_H

#include "archive/mediaentrysourceerror.h"
#include "decoding/decodedimagefailure.h"
#include "system/kiooperationfailure.h"

#include <QString>
#include <QUrl>
#include <QtGlobal>
#include <optional>

namespace kiriview {
enum class ImageLoadFailureKind {
    DataLoad,
    Decode,
    OpenedCollectionLoad,
    EmptyOpenedCollection,
    Presentation,
};

enum class ImageLoadFailureSeverity {
    Error,
};

struct ImageLoadFailure
{
    QUrl sourceUrl;
    quint64 sessionId = 0;
    ImageLoadFailureKind kind = ImageLoadFailureKind::DataLoad;
    DecodedImageFailureRoute decodeRoute = DecodedImageFailureRoute::Unknown;
    DecodedImageFailureOperation decodeOperation = DecodedImageFailureOperation::Unknown;
    QString userMessage;
    QString diagnosticDetail;
    ImageLoadFailureSeverity severity = ImageLoadFailureSeverity::Error;
    bool retryable = false;
    std::optional<MediaEntrySourceError> mediaEntrySourceError = std::nullopt;
    DecodedImageFailureCause decodeCause = DecodedImageFailureCause::Unknown;
    std::optional<KioOperationFailure> kioOperationFailure = std::nullopt;
};
}

#endif
