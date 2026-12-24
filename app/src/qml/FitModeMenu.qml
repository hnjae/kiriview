// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

import QtQuick
import QtQuick.Controls as Controls
import org.kde.ki18n

Controls.Menu {
    id: root

    required property var fitAction
    required property var fitHeightAction
    required property var fitWidthAction
    required property int fitMode
    required property int fitHeightMode
    required property int fitWidthMode
    required property int fitModeSelection
    required property bool interactionEnabled
    readonly property bool buttonVisible: parent?.visible ?? false

    signal fitModeTriggered(int zoomMode)

    function triggerFitMode(zoomMode) {
        root.fitModeTriggered(zoomMode);
        dismiss();
    }

    closePolicy: Controls.Popup.CloseOnEscape | Controls.Popup.CloseOnPressOutsideParent
    popupType: Controls.Popup.Item

    onButtonVisibleChanged: {
        if (!buttonVisible) {
            dismiss();
        }
    }
    onInteractionEnabledChanged: {
        if (!interactionEnabled) {
            dismiss();
        }
    }

    Controls.MenuItem {
        objectName: "fitToWindowMenuItem"

        autoExclusive: true
        checkable: true
        checked: root.fitModeSelection === root.fitMode
        enabled: root.fitAction?.enabled ?? false
        icon.name: root.fitAction?.icon.name ?? "zoom-fit-best-symbolic"
        text: KI18n.i18nc("@action:inmenu", "Fit to Window")

        onTriggered: root.triggerFitMode(root.fitMode)
    }

    Controls.MenuItem {
        objectName: "fitWidthMenuItem"

        autoExclusive: true
        checkable: true
        checked: root.fitModeSelection === root.fitWidthMode
        enabled: root.fitWidthAction?.enabled ?? false
        icon.name: "zoom-fit-width"
        text: KI18n.i18nc("@action:inmenu", "Fit Width")

        onTriggered: root.triggerFitMode(root.fitWidthMode)
    }

    Controls.MenuItem {
        objectName: "fitHeightMenuItem"

        autoExclusive: true
        checkable: true
        checked: root.fitModeSelection === root.fitHeightMode
        enabled: root.fitHeightAction?.enabled ?? false
        icon.name: "zoom-fit-height"
        text: KI18n.i18nc("@action:inmenu", "Fit Height")

        onTriggered: root.triggerFitMode(root.fitHeightMode)
    }
}
