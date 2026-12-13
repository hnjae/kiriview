// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_IMAGECONTAINEROPENPLAN_H
#define KIRIVIEW_IMAGECONTAINEROPENPLAN_H

#include "imagedocumentpagecandidatelistsource.h"
#include "imagedocumentpagenavigationtypes.h"

#include <QUrl>
#include <optional>
#include <vector>

namespace kiriview {
enum class ImageContainerOpenError {
    Generic,
    EmptyContainer,
    InvalidComicBookArchive,
};

struct ImageContainerOpenPlan
{
    std::optional<ImageDocumentPageCandidateListSource> source = std::nullopt;
    OpenedCollectionScopeLocation openedCollectionScope;
    ImageContainerOpenError error = ImageContainerOpenError::Generic;

    [[nodiscard]] bool shouldLoadCandidates() const;
};

struct ImageContainerOpenResult
{
    std::optional<ImageDocumentPageTarget> target = std::nullopt;
    ImageContainerOpenError error = ImageContainerOpenError::Generic;

    [[nodiscard]] bool openedImage() const;
};

ImageContainerOpenPlan imageContainerOpenPlanForCandidate(
    const ContainerNavigationCandidate& container, const ResolvedNavigationSource& source);
ImageContainerOpenResult imageContainerOpenResultForCandidates(
    const std::vector<ImageDocumentPageCandidate>& candidates);
}

#endif
