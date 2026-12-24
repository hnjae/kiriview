// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

import QtQuick
import org.kde.kirigami as Kirigami

// ToolBarLayout gives space to earlier actions first, so its order of position cannot differ from
// its order of importance. These display hints leave it only presentations that fit.
QtObject {
    id: root

    required property real availableWidth
    required property real spacing
    required property real overflowButtonWidth
    required property var collectionActions
    required property var fitAction
    required property var zoomAction
    required property var menuActions

    readonly property int full: Kirigami.DisplayHint.KeepVisible
    readonly property int icon: Kirigami.DisplayHint.KeepVisible | Kirigami.DisplayHint.IconOnly
    readonly property int overflow: Kirigami.DisplayHint.AlwaysHide

    // The first presentation that fits applies.
    readonly property var presentations: [
        {
            collection: full,
            fit: full,
            zoom: full,
            menu: full
        },
        {
            collection: icon,
            fit: full,
            zoom: full,
            menu: full
        },
        {
            collection: overflow,
            fit: full,
            zoom: full,
            menu: full
        },
        {
            collection: overflow,
            fit: full,
            zoom: full,
            menu: overflow
        },
        {
            collection: overflow,
            fit: overflow,
            zoom: full,
            menu: overflow
        },
        {
            collection: overflow,
            fit: full,
            zoom: icon,
            menu: full
        },
        {
            collection: overflow,
            fit: full,
            zoom: icon,
            menu: overflow
        },
        {
            collection: overflow,
            fit: overflow,
            zoom: icon,
            menu: overflow
        }
    ]
    // ToolBarLayout delays the creation of hidden actions, so nothing is hidden before the first layout.
    readonly property var hints: availableWidth <= 0 ? presentations[0] : presentations.find(presentation => requiredWidth(presentation) <= availableWidth) ?? presentations[presentations.length - 1]

    function requiredWidth(presentation) {
        const placements = collectionActions.map(action => [action, presentation.collection]).concat([[fitAction, presentation.fit], [zoomAction, presentation.zoom]], menuActions.map(action => [action, presentation.menu]));
        const widths = placements.filter(([, hint]) => hint !== overflow).map(([action, hint]) => hint === icon ? action.iconWidth : action.fullWidth);
        if (widths.length < placements.length) {
            widths.push(overflowButtonWidth);
        }
        return widths.reduce((total, width) => total + width, spacing * (widths.length - 1));
    }
}
