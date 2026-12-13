// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_MEDIAPREDECODECOORDINATOR_H
#define KIRIVIEW_MEDIAPREDECODECOORDINATOR_H

#include "mediapredecodedependencies.h"
#include "predecodedimage.h"
#include "predecodeloadcontroller.h"
#include "predecodescheduleruntime.h"
#include "session/directmedianavigationcandidatesnapshot.h"

#include <QObject>
#include <QUrl>
#include <QtGlobal>
#include <memory>
#include <optional>
#include <vector>

namespace kiriview {
class MediaPredecodeCoordinator final : public QObject
{
    Q_OBJECT
public:
    struct Context
    {
        QUrl currentUrl;
        std::optional<DirectMediaScope> activeScope = std::nullopt;
        DirectMediaNavigationCandidateSnapshot candidateSnapshot;
        std::vector<DisplayedPredecodeImage> displayedImages;
        ImageFirstDisplayDecodeContext firstDisplayContext;
        bool immediate = false;
    };

    explicit MediaPredecodeCoordinator(MediaPredecodeDependencies dependencies);

    void schedule(Context context);
    void cacheDisplayedImages(const std::vector<DisplayedPredecodeImage>& images);
    void setPowerSaverEnabled(bool enabled);
    bool powerSaverEnabled() const;
    void cancel();
    void clear();
    void reclaimDisplayOutputAliases();
    std::optional<PredecodedImage> findPredecodedImage(
        const DisplayedImageLocation& location) const;

private:
    void startPredecodeWindow(const PredecodePendingSchedule& schedule);
    PredecodePolicyInput policyInput() const;

    PredecodeLoadController m_loadController;
    PredecodeScheduleRuntime m_scheduleRuntime;
};
}

#endif
