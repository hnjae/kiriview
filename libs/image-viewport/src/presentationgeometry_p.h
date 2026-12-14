/*
 * SPDX-FileCopyrightText: 2026 KIM Hyunjae
 * SPDX-License-Identifier: AGPL-3.0-or-later
 */

#pragma once

#include "coordinateresult_p.h"
#include <ImageViewport/imageviewporttypes.h>

#include <QtCore/QPointF>
#include <QtCore/QRectF>
#include <QtCore/QSizeF>

#include <cmath>

class PresentationGeometry
{
public:
    struct State
    {
        bool hasReadyDisplay = false;
        QRectF itemBounds;
        QSizeF primaryImageSize;
        QSizeF secondaryImageSize;
        double pageGap = 0.0;
        ImageViewportSpreadDirection spreadDirection = ImageViewportSpreadDirection::LeftToRight;
        ImageViewportFitMode fitMode = ImageViewportFitMode::Contain;
        int rotationDegrees = 0;
        bool mirrorHorizontally = false;
        bool mirrorVertically = false;
        double effectiveManualZoom = 1.0;
        double devicePixelRatio = 1.0;
        QPointF contentPosition;
    };

    static QSizeF spreadSize(const State& state);
    static bool isPresentable(const State& state);
    static QRectF primaryPageRect(const State& state);
    static QRectF secondaryPageRect(const State& state);
    static QRectF contentRect(const State& state);
    static QSizeF contentSize(const State& state);
    static QPointF contentPosition(const State& state);
    static QPointF contentPositionForAnchoredSpreadPoint(
        const State& state, QPointF spreadPoint, QPointF itemPoint);
    static QPointF maximumContentPosition(const State& state);
    static bool horizontalPannable(const State& state);
    static bool verticalPannable(const State& state);
    static QRectF visibleImageRect(const State& state);
    static QRectF visibleSpreadRect(const State& state);
    static QRectF visiblePageRect(const State& state, ImageViewportPageRole role);
    static QRectF pageItemRect(const State& state, ImageViewportPageRole role);
    static CoordinateResult itemToSpread(const State& state, double x, double y);
    static CoordinateResult itemToSpreadPlane(const State& state, double x, double y);
    static CoordinateResult spreadToItem(const State& state, double x, double y);
    static CoordinateResult itemToPage(
        const State& state, ImageViewportPageRole role, double x, double y);
    static CoordinateResult pageToItem(
        const State& state, ImageViewportPageRole role, double x, double y);
    static CoordinateResult spreadToPage(
        const State& state, ImageViewportPageRole role, double x, double y);
    static CoordinateResult pageToSpread(
        const State& state, ImageViewportPageRole role, double x, double y);
    static bool containsItemPoint(const State& state, double x, double y);
    static bool containsSpreadPoint(const State& state, double x, double y);
    static bool containsPagePoint(
        const State& state, ImageViewportPageRole role, double x, double y);
    static bool containsVisibleSpreadPoint(const State& state, double x, double y);
    static CoordinateResult invalidCoordinateResult();
};

inline int normalizedRotation(int degrees)
{
    int normalized = degrees % 360;
    if (normalized < 0) {
        normalized += 360;
    }
    return normalized;
}

inline bool isPositiveSize(QSizeF size)
{
    return std::isfinite(size.width()) && std::isfinite(size.height()) && size.width() > 0.0
        && size.height() > 0.0;
}

inline bool isFiniteRect(const QRectF& rect)
{
    return std::isfinite(rect.x()) && std::isfinite(rect.y()) && std::isfinite(rect.width())
        && std::isfinite(rect.height()) && std::isfinite(rect.right())
        && std::isfinite(rect.bottom());
}
