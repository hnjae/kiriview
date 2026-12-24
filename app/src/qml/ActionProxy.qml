// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

import QtQuick
import org.kde.kirigami as Kirigami

Kirigami.Action {
    id: root

    required property var sourceAction
    property string menuIconName: ""
    property string menuShortcutText: ""
    property bool placementVisible: true
    property string textOverride: ""
    property var tooltipOverride

    fromQAction: sourceAction
    shortcut: ""
    text: textOverride.length > 0 ? textOverride : sourceAction?.text ?? ""
    tooltip: tooltipOverride ?? text
    visible: sourceAction && placementVisible

    alternateShortcut.enabled: false
}
