// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "timingintervals_p.h"

TimingIntervals TimingIntervals::fromFrameDurations(const QVector<int>& frameDurations)
{
    TimingIntervals intervals;
    if (frameDurations.isEmpty()) {
        return intervals;
    }

    intervals.m_frameDurations = frameDurations;
    QVector<int> frameStarts;
    frameStarts.reserve(frameDurations.size());
    int position = 0;
    for (int duration : frameDurations) {
        if (duration <= 0) {
            intervals = {};
            return intervals;
        }
        frameStarts.append(position);
        position += duration;
    }
    intervals.m_frameStarts = frameStarts;
    intervals.m_totalDuration = position;
    return intervals;
}

bool TimingIntervals::isValid() const { return m_totalDuration > 0; }
