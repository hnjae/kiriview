// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_IMAGEDOCUMENTRUNTIMEDEPENDENCIES_H
#define KIRIVIEW_IMAGEDOCUMENTRUNTIMEDEPENDENCIES_H

#include "archive/mediaentrysourcebackend.h"
#include "async/directorylistingjob.h"
#include "async/timerscheduler.h"
#include "cache/imagecachepolicy.h"
#include "decoding/imagedecodedependencies.h"
#include "location/imageurl.h"
#include "navigation/imagedocumentpagecandidateprovider.h"
#include "predecode/predecodedimage.h"
#include "predecode/predecoderuntimefacts.h"
#include "system/filedeletion.h"
#include "system/powersaverprovider.h"

#include <QUrl>
#include <QtGlobal>
#include <functional>
#include <memory>
#include <optional>

class QObject;

namespace kiriview {
class MediaEntrySourceStore;

using ExternalPredecodedImageFinder
    = std::function<std::optional<PredecodedImage>(const DisplayedImageLocation&)>;
using ExternalPredecodeDisplayOutputReclaimer = std::function<void()>;

struct ImageDocumentRuntimeDependencyOverrides
{
    ImageDocumentPageCandidateProvider candidateProvider;
    ImageDecodeDependencies imageDecode;
    FileDeletionProvider fileDeletionProvider;
    DirectoryItemListProvider directoryItemListProvider;
    MediaEntrySourceFactory mediaEntrySourceFactory;
    PowerSaverProvider powerSaver;
    TimerScheduler predecodeTimerScheduler;
    PredecodeThreadCountProvider predecodeThreadCountProvider;
    ExternalPredecodedImageFinder externalPredecodedImageFinder;
    ExternalPredecodeDisplayOutputReclaimer externalPredecodeDisplayOutputReclaimer;
    ImageCacheBudgetRequest cacheBudgetRequest;
    std::optional<SystemMemorySnapshot> systemMemorySnapshot = std::nullopt;
    bool ordinaryDirectMediaPredecodeEnabled = true;
    std::optional<NavigationSourceResolver> navigationSourceResolver = std::nullopt;
};

struct ImageDocumentRuntimeDependencies // NOLINT(cppcoreguidelines-special-member-functions) --
                                        // Aggregate dependency bundle with unique ownership.
{
    ImageDocumentPageCandidateProvider candidateProvider;
    ImageDecodeDependencies imageDecode;
    FileDeletionProvider fileDeletionProvider;
    PowerSaverProvider powerSaver;
    TimerScheduler predecodeTimerScheduler;
    PredecodeThreadCountProvider predecodeThreadCountProvider;
    ImageCacheBudgets cacheBudgets;
    std::unique_ptr<MediaEntrySourceStore> mediaEntrySourceStore;
    ExternalPredecodedImageFinder externalPredecodedImageFinder;
    ExternalPredecodeDisplayOutputReclaimer externalPredecodeDisplayOutputReclaimer;
    bool ordinaryDirectMediaPredecodeEnabled = true;

    ~ImageDocumentRuntimeDependencies();
};

ImageDocumentRuntimeDependencies resolveImageDocumentRuntimeDependencies(
    ImageDocumentRuntimeDependencyOverrides overrides);
ImageCacheBudgetRequest imageDocumentCacheBudgetRequestWithDefaults(
    ImageCacheBudgetRequest request);
ImageCacheBudgets resolveImageDocumentCacheBudgets(ImageCacheBudgetRequest request);
ImageCacheBudgets resolveImageDocumentCacheBudgets(
    ImageCacheBudgetRequest request, SystemMemorySnapshot systemMemory);
}

#endif
