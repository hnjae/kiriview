// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

import QtQuick
import org.kde.kirigami as Kirigami

Kirigami.PlaceholderMessage {
    id: root

    required property var openAction
    required property string iconName

    anchors.centerIn: parent
    helpfulAction: openAction
    // In a low viewport the icon would push the Open button out of view.
    icon.name: parent && parent.height >= Kirigami.Units.gridUnit * 14 ? iconName : ""
    width: Math.min((parent?.width ?? 0) - Kirigami.Units.largeSpacing * 2, Kirigami.Units.gridUnit * 24)
}
