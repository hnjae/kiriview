// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Templates as Templates

Controls.ScrollView {
    id: root

    readonly property Flickable flickable: contentItem as Flickable

    function scrollBy(distance: real) {
        const lastOffset = Math.max(0, root.flickable.contentHeight - root.flickable.height);
        root.flickable.contentY = Math.max(0, Math.min(lastOffset, root.flickable.contentY + distance));
    }

    function revealKeyboardFocus() {
        const focusedControl = root.Window.activeFocusItem as Templates.Control;
        // Scrolling on a pointer press would move the pressed control away from the pointer.
        if (!focusedControl || (focusedControl.focusReason !== Qt.TabFocusReason && focusedControl.focusReason !== Qt.BacktabFocusReason)) {
            return;
        }

        for (let item = focusedControl.parent; item; item = item.parent) {
            if (item === root.flickable.contentItem) {
                root.flickable.positionViewAtChild(focusedControl, Flickable.Contain);
                return;
            }
        }
    }

    Connections {
        function onActiveFocusItemChanged() {
            root.revealKeyboardFocus();
        }

        target: root.Window
    }
}
