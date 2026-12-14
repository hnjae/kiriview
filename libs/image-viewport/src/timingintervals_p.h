/*
 * SPDX-FileCopyrightText: 2026 KIM Hyunjae
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#pragma once

#include <QtCore/QVector>

class TimingIntervals
{
public:
    static TimingIntervals fromFrameDurations(const QVector<int>& frameDurations);

    [[nodiscard]] bool isValid() const;
    [[nodiscard]] int frameCount() const { return isValid() ? m_frameDurations.size() : -1; }
    [[nodiscard]] int totalDuration() const { return m_totalDuration; }
    [[nodiscard]] int frameStartPosition(int frame) const
    {
        if (!isValid() || frame < 0 || frame >= m_frameStarts.size()) {
            return -1;
        }
        return m_frameStarts.at(frame);
    }
    [[nodiscard]] int frameDuration(int frame) const
    {
        if (!isValid() || frame < 0 || frame >= m_frameDurations.size()) {
            return -1;
        }
        return m_frameDurations.at(frame);
    }
    [[nodiscard]] int frameIndexForPosition(int position) const
    {
        if (!isValid() || position < 0 || position > m_totalDuration) {
            return -1;
        }
        if (position == m_totalDuration) {
            return m_frameDurations.size() - 1;
        }

        for (int index = 0; index < m_frameStarts.size(); ++index) {
            const int frameStart = m_frameStarts.at(index);
            const int frameEnd = frameStart + m_frameDurations.at(index);
            if (position >= frameStart && position < frameEnd) {
                return index;
            }
        }

        return -1;
    }

private:
    QVector<int> m_frameDurations;
    QVector<int> m_frameStarts;
    int m_totalDuration = -1;
};
