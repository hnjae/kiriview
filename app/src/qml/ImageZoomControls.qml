// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.hnjae.kiriview
import org.kde.ki18n
import org.kde.kirigami as Kirigami

RowLayout {
    id: root

    objectName: "imageZoomControls"

    required property KiriImageDocument imageDocument
    required property bool imageReady
    required property int minimumManualZoomPercent
    required property int maximumManualZoomPercent
    required property real zoomStepFactor
    property bool compact: false
    property bool readOnlyDisplayMode: false
    property bool readOnlyPercentKnown: false
    property int readOnlyPercent: 0
    property bool presentationEnabled: zoomEditable
    property bool interactionEnabled: zoomEditable
    property bool presentationEditable: zoomEditable
    property bool zoomPercentAvailable: readOnlyDisplayMode || imageReady
    property bool zoomPercentKnown: readOnlyDisplayMode ? readOnlyPercentKnown : imageReady
    property real zoomPercent: readOnlyDisplayMode ? readOnlyPercent : imageDocument.zoomPercent
    property bool zoomEditable: !readOnlyDisplayMode && imageReady
    readonly property string accessibleName: KI18n.i18nc("@action", "Zoom")
    readonly property int controlSpacing: compact ? Math.max(1, Math.round(Kirigami.Units.smallSpacing / 2)) : Kirigami.Units.smallSpacing
    readonly property real toolbarWheelZoomStepScale: 0.5
    readonly property bool textInputActive: textInputFocused()

    signal editingCompleted(bool returnViewerFocus)

    function cancelEditing(returnViewerFocus) {
        if (textInputFocused()) {
            zoomSpinBox.cancelEditing(returnViewerFocus);
        }
    }

    function commitEditing(returnViewerFocus) {
        if (textInputFocused()) {
            zoomSpinBox.commitEditing(returnViewerFocus);
        }
    }

    function focusZoomInput() {
        if (!visible || !zoomSpinBox.semanticInputAvailable || !zoomTextInput.enabled) {
            return false;
        }

        zoomTextInput.forceActiveFocus(Qt.ShortcutFocusReason);
        if (!zoomTextInput.activeFocus) {
            return false;
        }

        zoomTextInput.selectAll();
        return true;
    }

    spacing: controlSpacing

    function textInputFocused() {
        return zoomSpinBox.activeFocus || zoomTextInput.activeFocus;
    }

    onInteractionEnabledChanged: {
        if (!interactionEnabled) {
            decreaseRepeatTimer.stop();
            increaseRepeatTimer.stop();
            cancelEditing(false);
        }
    }
    onVisibleChanged: {
        if (!visible) {
            decreaseRepeatTimer.stop();
            increaseRepeatTimer.stop();
            cancelEditing(true);
        }
    }

    function handleZoomWheel(wheel) {
        if (!interactionEnabled || !presentationEditable) {
            wheel.accepted = false;
            return;
        }

        const stepCount = wheelZoomPolicy.stepCount(wheel);
        if (stepCount === 0) {
            wheel.accepted = false;
            return;
        }

        root.imageDocument.requestZoomByStepAtCenter(stepCount);
        wheel.accepted = true;
    }

    ZoomWheelStepPolicy {
        id: wheelZoomPolicy

        stepScale: root.toolbarWheelZoomStepScale
    }

    Controls.Control {
        id: zoomPresentationSurface

        objectName: "zoomPresentationSurface"

        Kirigami.Theme.colorSet: Kirigami.Theme.View
        Kirigami.Theme.inherit: false

        Accessible.ignored: !root.readOnlyDisplayMode || !root.zoomPercentAvailable
        Accessible.description: zoomSpinBox.formattedDisplayText.trim() + " %"
        Accessible.name: root.accessibleName
        Accessible.role: Accessible.StaticText

        readonly property color frameColor: Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, root.Kirigami.Theme.textColor, Kirigami.Theme.frameContrast)
        // WCAG 2.2 success criterion 2.5.8 requires targets of at least 24 by 24 pixels.
        readonly property int stepperWidth: Math.max(24, Math.round(Kirigami.Units.gridUnit * 1.5))

        enabled: root.presentationEnabled
        implicitHeight: Math.max(Kirigami.Units.gridUnit * 2, zoomTextMetrics.height + root.controlSpacing * 2)
        implicitWidth: Kirigami.Units.gridUnit * 4 + stepperWidth * 2
        bottomPadding: 0
        leftPadding: root.controlSpacing
        rightPadding: 0
        topPadding: 0

        background: Rectangle {
            color: Kirigami.Theme.backgroundColor
            radius: Kirigami.Units.cornerRadius

            border.color: zoomSpinBox.activeFocus || zoomTextInput.activeFocus ? Kirigami.Theme.highlightColor : zoomPresentationSurface.frameColor
            border.width: 1
        }

        contentItem: Item {
            FocusScope {
                id: zoomSpinBox

                objectName: "zoomSpinBox"

                Accessible.ignored: true

                property bool completingEdit: false
                readonly property int zoomDisplayWidth: 5
                readonly property real zoomDisplayEpsilon: 0.001
                readonly property int zoomKiloThresholdPercent: 10000
                readonly property int zoomOverflowThresholdPercent: 1000000
                readonly property bool zoomValueAvailable: root.zoomPercentAvailable
                readonly property bool zoomValueKnown: root.zoomPercentKnown
                readonly property real rawZoomPercent: root.zoomPercent
                readonly property real numericZoomPercent: Number.isFinite(Number(rawZoomPercent)) ? Number(rawZoomPercent) : 0
                readonly property string formattedDisplayText: formattedZoomText(rawZoomPercent, zoomValueAvailable, zoomValueKnown)
                readonly property string editableDisplayText: plainZoomText(value)
                readonly property bool editable: root.presentationEditable
                readonly property int from: editable ? Math.min(root.minimumManualZoomPercent, Math.floor(numericZoomPercent)) : 0
                readonly property int stepSize: Math.max(1, Math.round(numericZoomPercent * (root.zoomStepFactor - 1)))
                readonly property int to: editable ? Math.max(root.maximumManualZoomPercent, Math.ceil(numericZoomPercent)) : Math.max(0, Math.round(numericZoomPercent))
                readonly property int value: zoomValueAvailable && zoomValueKnown ? Math.max(0, Math.round(numericZoomPercent)) : 0
                readonly property bool decreasePresentationAvailable: editable && value > from
                readonly property bool increasePresentationAvailable: editable && value < to
                readonly property bool semanticInputAvailable: root.presentationEnabled && root.interactionEnabled && root.presentationEditable

                anchors.fill: parent
                enabled: semanticInputAvailable
                z: 1

                function cancelEditing(returnViewerFocus) {
                    if (completingEdit) {
                        return;
                    }

                    completingEdit = true;
                    restoreZoomText();
                    clearEditingFocus();
                    completingEdit = false;
                    if (returnViewerFocus === true) {
                        root.editingCompleted(true);
                    }
                }

                function clearEditingFocus() {
                    zoomTextInput.focus = false;
                    zoomSpinBox.focus = false;
                }

                function commitEditing(returnViewerFocus) {
                    if (completingEdit) {
                        return;
                    }

                    completingEdit = true;
                    commitZoomText();
                    clearEditingFocus();
                    completingEdit = false;
                    if (returnViewerFocus === true) {
                        root.editingCompleted(true);
                    }
                }

                function commitZoomText() {
                    if (!semanticInputAvailable || !enabled) {
                        restoreZoomText();
                        return;
                    }

                    const zoomPercent = parsedZoomText();
                    if (zoomTextInput.edited && Number.isFinite(zoomPercent)) {
                        root.imageDocument.requestManualZoomPercent(Math.round(zoomPercent));
                    }
                    restoreZoomText();
                }

                function decrease() {
                    requestStep(-1);
                }

                function formattedZoomText(rawPercent, valueAvailable, valueKnown) {
                    if (!valueAvailable) {
                        return paddedZoomText("-");
                    }

                    const percent = Number(rawPercent);
                    if (!valueKnown || !Number.isFinite(percent)) {
                        return paddedZoomText("?");
                    }

                    if (percent < zoomKiloThresholdPercent) {
                        const roundedPercent = Math.min(zoomKiloThresholdPercent - 1, Math.max(0, Math.round(percent)));
                        return paddedZoomText(roundedPercent.toString());
                    }

                    if (percent >= zoomOverflowThresholdPercent) {
                        return paddedZoomText("999k+");
                    }

                    const nearestKilo = Math.round(percent / 1000);
                    const nearestKiloPercent = nearestKilo * 1000;
                    if (Math.abs(percent - nearestKiloPercent) < zoomDisplayEpsilon) {
                        if (nearestKilo >= 1000) {
                            return paddedZoomText("999k+");
                        }
                        return paddedZoomText(nearestKilo.toString() + "k");
                    }

                    const kilo = Math.min(999, Math.floor(percent / 1000));
                    return paddedZoomText(kilo.toString() + "k+");
                }

                function increase() {
                    requestStep(1);
                }

                function paddedZoomText(text) {
                    let paddedText = text.toString();
                    while (paddedText.length < zoomDisplayWidth) {
                        paddedText = " " + paddedText;
                    }
                    return paddedText;
                }

                function parsedZoomText() {
                    const withoutPercent = zoomText().replace("%", "").trim();
                    if (withoutPercent.length === 0) {
                        return NaN;
                    }

                    const parsedValue = Number.fromLocaleString(Qt.locale(), withoutPercent);
                    return Number.isFinite(parsedValue) ? parsedValue : NaN;
                }

                function plainZoomText(value) {
                    return Number(value).toString();
                }

                function requestStep(stepCount) {
                    if (!semanticInputAvailable || !enabled) {
                        return;
                    }
                    if ((stepCount > 0 && !increasePresentationAvailable) || (stepCount < 0 && !decreasePresentationAvailable)) {
                        return;
                    }
                    commitZoomText();
                    root.imageDocument.requestZoomByStepAtCenter(stepCount);
                }

                function restoreZoomText() {
                    zoomTextInput.edited = false;
                }

                function textFromValue(value, locale) {
                    return plainZoomText(value);
                }

                function valueFromText(text, locale) {
                    const withoutPercent = text.toString().replace("%", "").trim();
                    const parsedValue = Number.fromLocaleString(locale, withoutPercent);
                    return Number.isFinite(parsedValue) ? Math.round(parsedValue) : zoomSpinBox.value;
                }

                function zoomText() {
                    return zoomTextInput.text.toString();
                }

                WheelHandler {
                    acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                    acceptedModifiers: Qt.NoModifier
                    blocking: true
                    enabled: zoomSpinBox.semanticInputAvailable && !root.textInputActive
                    target: null

                    onWheel: wheel => {
                        root.handleZoomWheel(wheel);
                    }
                }
            }

            RowLayout {
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: stepperRow.left
                anchors.top: parent.top
                spacing: zoomSuffixGapMetrics.advanceWidth

                TextMetrics {
                    id: zoomSuffixGapMetrics

                    font: Kirigami.Theme.fixedWidthFont
                    text: " "
                }

                TextMetrics {
                    id: zoomTextMetrics

                    font: Kirigami.Theme.fixedWidthFont
                    text: "999k+"
                }

                TextInput {
                    id: zoomTextInput

                    objectName: "zoomTextInput"

                    property bool edited: false

                    // Qt reads the accessible value of a SpinBox role from properties with these names.
                    readonly property int maximumValue: zoomSpinBox.to
                    readonly property int minimumValue: zoomSpinBox.from
                    readonly property int stepSize: zoomSpinBox.stepSize
                    readonly property int value: zoomSpinBox.value

                    Accessible.editable: zoomSpinBox.editable
                    Accessible.focusable: zoomSpinBox.semanticInputAvailable
                    Accessible.focused: activeFocus
                    Accessible.ignored: !zoomSpinBox.semanticInputAvailable
                    Accessible.name: root.accessibleName
                    Accessible.readOnly: !zoomSpinBox.editable
                    Accessible.role: Accessible.SpinBox

                    Layout.fillHeight: true
                    Layout.fillWidth: true

                    activeFocusOnTab: zoomSpinBox.semanticInputAvailable
                    clip: true
                    color: Kirigami.Theme.textColor
                    enabled: zoomSpinBox.semanticInputAvailable
                    font: Kirigami.Theme.fixedWidthFont
                    horizontalAlignment: Text.AlignRight
                    inputMethodHints: Qt.ImhFormattedNumbersOnly
                    readOnly: !zoomSpinBox.semanticInputAvailable
                    selectByMouse: true
                    selectedTextColor: Kirigami.Theme.highlightedTextColor
                    selectionColor: Kirigami.Theme.highlightColor
                    verticalAlignment: Text.AlignVCenter

                    validator: IntValidator {
                        bottom: zoomSpinBox.from
                        top: zoomSpinBox.to
                    }

                    Accessible.onDecreaseAction: zoomSpinBox.decrease()
                    Accessible.onIncreaseAction: zoomSpinBox.increase()

                    Binding {
                        property: "text"
                        restoreMode: Binding.RestoreNone
                        target: zoomTextInput
                        value: root.interactionEnabled && zoomTextInput.activeFocus ? zoomSpinBox.editableDisplayText : zoomSpinBox.formattedDisplayText
                        when: !root.interactionEnabled || !zoomTextInput.edited
                    }

                    Keys.onDownPressed: event => {
                        zoomSpinBox.decrease();
                        event.accepted = true;
                    }
                    Keys.onUpPressed: event => {
                        zoomSpinBox.increase();
                        event.accepted = true;
                    }

                    onEditingFinished: zoomSpinBox.commitEditing(false)
                    // TextInput does not emit editingFinished when it loses focus with text that the validator rejects.
                    onActiveFocusChanged: {
                        if (!activeFocus) {
                            edited = false;
                        }
                    }
                    onTextChanged: edited = activeFocus && text !== zoomSpinBox.editableDisplayText
                }

                Text {
                    id: zoomPercentSuffixLabel

                    objectName: "zoomPercentSuffixLabel"

                    readonly property int trailingSpacing: Layout.rightMargin

                    Layout.alignment: Qt.AlignVCenter
                    Layout.rightMargin: root.controlSpacing

                    color: Kirigami.Theme.textColor
                    font: Kirigami.Theme.fixedWidthFont
                    text: "%"
                    verticalAlignment: Text.AlignVCenter
                }
            }

            Item {
                id: stepperRow

                anchors.bottom: parent.bottom
                anchors.right: parent.right
                anchors.top: parent.top
                width: zoomPresentationSurface.stepperWidth * 2

                Rectangle {
                    anchors.bottom: parent.bottom
                    anchors.left: parent.left
                    anchors.top: parent.top
                    color: zoomPresentationSurface.frameColor
                    width: 1
                }

                Item {
                    id: increaseStepSurface

                    anchors.bottom: parent.bottom
                    anchors.right: parent.right
                    anchors.top: parent.top
                    width: parent.width / 2

                    Rectangle {
                        anchors.fill: parent
                        color: increaseStepInput.pressed ? Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, Kirigami.Theme.highlightColor, 0.3) : (increaseStepInput.containsMouse ? Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, Kirigami.Theme.highlightColor, 0.18) : "transparent")
                    }

                    Kirigami.Icon {
                        anchors.centerIn: parent
                        color: Kirigami.Theme.textColor
                        enabled: zoomSpinBox.increasePresentationAvailable
                        height: Kirigami.Units.iconSizes.small
                        source: "zoom-in-symbolic"
                        width: height
                    }

                    MouseArea {
                        id: increaseStepInput

                        objectName: "zoomIncreaseStepper"

                        property bool repeated: false

                        anchors.fill: parent
                        acceptedButtons: Qt.LeftButton
                        enabled: zoomSpinBox.semanticInputAvailable && zoomSpinBox.increasePresentationAvailable
                        hoverEnabled: true

                        onCanceled: increaseRepeatTimer.stop()
                        onClicked: {
                            if (!repeated) {
                                zoomSpinBox.increase();
                            }
                        }
                        onPressAndHold: {
                            repeated = true;
                            zoomSpinBox.increase();
                            increaseRepeatTimer.start();
                        }
                        onPressed: {
                            repeated = false;
                            zoomSpinBox.forceActiveFocus();
                        }
                        onReleased: increaseRepeatTimer.stop()

                        Timer {
                            id: increaseRepeatTimer

                            interval: 100
                            repeat: true

                            onTriggered: zoomSpinBox.increase()
                        }
                    }
                }

                Rectangle {
                    anchors.bottom: parent.bottom
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.top: parent.top
                    color: zoomPresentationSurface.frameColor
                    width: 1
                }

                Item {
                    anchors.bottom: parent.bottom
                    anchors.left: parent.left
                    anchors.top: parent.top
                    width: parent.width / 2

                    Rectangle {
                        anchors.fill: parent
                        color: decreaseStepInput.pressed ? Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, Kirigami.Theme.highlightColor, 0.3) : (decreaseStepInput.containsMouse ? Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, Kirigami.Theme.highlightColor, 0.18) : "transparent")
                    }

                    Kirigami.Icon {
                        anchors.centerIn: parent
                        color: Kirigami.Theme.textColor
                        enabled: zoomSpinBox.decreasePresentationAvailable
                        height: Kirigami.Units.iconSizes.small
                        source: "zoom-out-symbolic"
                        width: height
                    }

                    MouseArea {
                        id: decreaseStepInput

                        objectName: "zoomDecreaseStepper"

                        property bool repeated: false

                        anchors.fill: parent
                        acceptedButtons: Qt.LeftButton
                        enabled: zoomSpinBox.semanticInputAvailable && zoomSpinBox.decreasePresentationAvailable
                        hoverEnabled: true

                        onCanceled: decreaseRepeatTimer.stop()
                        onClicked: {
                            if (!repeated) {
                                zoomSpinBox.decrease();
                            }
                        }
                        onPressAndHold: {
                            repeated = true;
                            zoomSpinBox.decrease();
                            decreaseRepeatTimer.start();
                        }
                        onPressed: {
                            repeated = false;
                            zoomSpinBox.forceActiveFocus();
                        }
                        onReleased: decreaseRepeatTimer.stop()

                        Timer {
                            id: decreaseRepeatTimer

                            interval: 100
                            repeat: true

                            onTriggered: zoomSpinBox.decrease()
                        }
                    }
                }
            }
        }
    }

    Shortcut {
        context: Qt.WindowShortcut
        enabled: root.visible && root.textInputActive
        sequence: "Return"

        onActivated: root.commitEditing(true)
    }

    Shortcut {
        context: Qt.WindowShortcut
        enabled: root.visible && root.textInputActive
        sequence: "Enter"

        onActivated: root.commitEditing(true)
    }
}
