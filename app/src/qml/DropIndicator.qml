// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

import QtQuick
import org.kde.ki18n
import org.kde.kirigami as Kirigami

Rectangle {
    Kirigami.Theme.colorSet: Kirigami.Theme.View
    Kirigami.Theme.inherit: false

    color: Qt.alpha(Kirigami.Theme.backgroundColor, 0.95)

    border.color: Kirigami.Theme.highlightColor
    border.width: Kirigami.Units.smallSpacing

    Kirigami.PlaceholderMessage {
        anchors.centerIn: parent
        icon.name: "document-open-symbolic"
        text: KI18n.i18nc("@info:placeholder", "Drop to open")
        width: parent.width - Kirigami.Units.largeSpacing * 4
    }
}
