// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.hnjae.kiriview
import org.kde.ki18n
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard

FormCard.FormCardDialog {
    id: root

    required property KiriViewApplication application
    property int editingActionId: KiriViewApplication.ActionCount
    property int editingActivationScope: KiriViewApplication.ProgramWideShortcutScope
    property string editingActionText: ""
    property string editingScopeText: ""
    property string editorErrorText: ""
    property string editorConflictText: ""
    property bool recordingShortcut: false
    readonly property string editingDefaultText: root.application.defaultShortcutTexts(root.editingActionId, root.editingActivationScope).join("\n")
    readonly property real dialogMargin: Kirigami.Units.gridUnit
    readonly property real maximumDialogWidth: Kirigami.Units.gridUnit * 38
    readonly property real maximumDialogHeight: Kirigami.Units.gridUnit * 34
    readonly property real minimumDialogWidth: Kirigami.Units.gridUnit * 18
    readonly property real availableDialogWidth: parent ? Math.max(minimumDialogWidth, parent.width - dialogMargin * 2) : maximumDialogWidth
    readonly property real availableDialogHeight: parent ? Math.max(Kirigami.Units.gridUnit * 14, parent.height - dialogMargin * 2) : maximumDialogHeight
    readonly property real cappedDialogHeight: Math.min(availableDialogHeight, maximumDialogHeight)
    readonly property real formMaximumWidth: Kirigami.Units.gridUnit * 36
    readonly property real headerHeightBudget: header ? header.implicitHeight : 0
    readonly property real footerHeightBudget: footer ? footer.implicitHeight : 0
    readonly property real listViewportHeight: Math.max(Kirigami.Units.gridUnit * 10, cappedDialogHeight - headerHeightBudget - footerHeightBudget)

    function editShortcutSlot(actionId, activationScope, actionText, scopeText, portableShortcutTexts) {
        root.editingActionId = actionId;
        root.editingActivationScope = activationScope;
        root.editingActionText = actionText;
        root.editingScopeText = scopeText;
        shortcutTextArea.text = portableShortcutTexts.join("\n");
        root.clearEditorMessage();
        shortcutEditorDialog.open();
    }

    function clearEditorMessage() {
        root.editorErrorText = "";
        root.editorConflictText = "";
    }

    function enteredShortcutTexts() {
        return shortcutTextArea.text.split(/\r?\n/).filter(text => text.trim().length > 0);
    }

    function showEntryErrors(shortcutTexts) {
        root.editorErrorText = root.application.shortcutErrorTexts(root.editingActivationScope, shortcutTexts).join("\n");
        return root.editorErrorText.length > 0;
    }

    function recordShortcut(event) {
        const unmodified = event.modifiers === Qt.NoModifier;
        if ((unmodified && event.key === Qt.Key_Tab) || (event.key === Qt.Key_Backtab && event.modifiers === Qt.ShiftModifier)) {
            event.accepted = false;
            return;
        }

        event.accepted = true;
        if (unmodified && event.key === Qt.Key_Escape) {
            root.recordingShortcut = false;
            return;
        }

        const recordedText = event.isAutoRepeat ? "" : root.application.recordedShortcutText(event.key, event.modifiers);
        if (recordedText.length === 0) {
            return;
        }

        root.recordingShortcut = false;
        const shortcutTexts = root.enteredShortcutTexts();
        if (!shortcutTexts.some(text => text.trim() === recordedText)) {
            shortcutTexts.push(recordedText);
            shortcutTextArea.text = shortcutTexts.join("\n");
        }
        root.showEntryErrors(shortcutTexts);
    }

    function applyEditedShortcuts() {
        const shortcutTexts = root.enteredShortcutTexts();
        if (root.showEntryErrors(shortcutTexts)) {
            root.editorConflictText = "";
            return;
        }

        if (root.editorConflictText.length === 0) {
            const conflictTexts = root.application.shortcutConflictTexts(root.editingActionId, root.editingActivationScope, shortcutTexts);
            if (conflictTexts.length > 0) {
                root.editorConflictText = conflictTexts.concat(KI18n.i18nc("@info", "If more than one of these actions is available, the shortcut runs only one of them.")).join("\n");
                return;
            }
        }

        if (root.application.setShortcutTextsForId(root.editingActionId, root.editingActivationScope, shortcutTexts)) {
            shortcutEditorDialog.close();
        } else {
            root.editorErrorText = KI18n.i18nc("@info", "One or more shortcuts are invalid for this scope.");
        }
    }

    closePolicy: Controls.Popup.CloseOnEscape | Controls.Popup.CloseOnReleaseOutside
    focus: true
    height: Math.min(implicitHeight, cappedDialogHeight)
    parent: Controls.Overlay.overlay
    standardButtons: Controls.Dialog.Close
    title: KI18n.i18nc("@title:window", "Configure Keyboard Shortcuts")
    width: Math.min(maximumDialogWidth, availableDialogWidth)

    header: RowLayout {
        spacing: Kirigami.Units.smallSpacing

        Kirigami.Heading {
            Layout.fillWidth: true
            bottomPadding: 0
            elide: Text.ElideRight
            leftPadding: Kirigami.Units.largeSpacing + Kirigami.Units.smallSpacing
            rightPadding: Kirigami.Units.smallSpacing
            text: root.title
            topPadding: Kirigami.Units.largeSpacing + Kirigami.Units.smallSpacing
        }

        Controls.ToolButton {
            Layout.alignment: Qt.AlignRight | Qt.AlignTop
            Layout.rightMargin: Kirigami.Units.smallSpacing
            Layout.topMargin: Kirigami.Units.smallSpacing
            Accessible.name: text
            display: Controls.AbstractButton.IconOnly
            icon.name: "dialog-close-symbolic"
            text: KI18n.i18nc("@action:button", "Close")

            Controls.ToolTip.text: text
            Controls.ToolTip.visible: hovered && !Kirigami.Settings.hasTransientTouchInput

            onClicked: root.close()
        }
    }

    FocusRevealingScrollView {
        id: scrollView

        objectName: "shortcutConfigurationScrollView"

        Layout.fillHeight: true
        Layout.fillWidth: true
        Layout.maximumHeight: Layout.preferredHeight
        Layout.preferredHeight: Math.min(shortcutList.implicitHeight, root.listViewportHeight)
        Controls.ScrollBar.horizontal.policy: Controls.ScrollBar.AlwaysOff
        clip: true
        contentHeight: shortcutList.implicitHeight
        contentWidth: availableWidth

        ColumnLayout {
            id: shortcutList

            objectName: "shortcutConfigurationList"

            spacing: 0
            width: scrollView.availableWidth

            Repeater {
                model: root.application.shortcutConfigurationModel

                delegate: ColumnLayout {
                    id: shortcutRow

                    required property int actionId
                    required property string actionText
                    required property int activationScope
                    required property bool categoryFirst
                    required property bool categoryLast
                    required property string categoryText
                    required property var portableShortcutTexts
                    required property string scopeText
                    required property string shortcutText

                    Layout.fillWidth: true
                    spacing: 0

                    FormCard.FormHeader {
                        Layout.fillWidth: true
                        maximumWidth: root.formMaximumWidth
                        title: shortcutRow.categoryText
                        visible: shortcutRow.categoryFirst
                    }

                    Controls.ItemDelegate {
                        objectName: "shortcutConfigurationRow"

                        Layout.fillWidth: true
                        Accessible.name: shortcutRow.shortcutText.length > 0 ? KI18n.i18nc("@info:accessible", "%1, %2 shortcut %3", shortcutRow.actionText, shortcutRow.scopeText, shortcutRow.shortcutText) : KI18n.i18nc("@info:accessible", "%1, %2", shortcutRow.actionText, shortcutRow.scopeText)

                        contentItem: RowLayout {
                            spacing: Kirigami.Units.largeSpacing

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: Kirigami.Units.smallSpacing

                                Controls.Label {
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                    text: shortcutRow.actionText
                                }

                                Controls.Label {
                                    Layout.fillWidth: true
                                    color: Kirigami.Theme.textColor
                                    elide: Text.ElideRight
                                    font: Kirigami.Theme.smallFont
                                    text: shortcutRow.scopeText
                                }
                            }

                            Controls.Label {
                                Layout.maximumWidth: Kirigami.Units.gridUnit * 12
                                elide: Text.ElideRight
                                font.family: Kirigami.Theme.fixedWidthFont.family
                                text: shortcutRow.shortcutText
                            }

                            Controls.ToolButton {
                                objectName: "shortcutConfigurationEditButton"

                                Accessible.name: KI18n.i18nc("@info:accessible", "%1, %2", text, KI18n.i18nc("@info:accessible", "%1, %2", shortcutRow.actionText, shortcutRow.scopeText))
                                display: Controls.AbstractButton.IconOnly
                                icon.name: "configure"
                                text: KI18n.i18nc("@action:button", "Edit Shortcut")

                                Controls.ToolTip.text: text
                                Controls.ToolTip.visible: hovered && !Kirigami.Settings.hasTransientTouchInput

                                onClicked: root.editShortcutSlot(shortcutRow.actionId, shortcutRow.activationScope, shortcutRow.actionText, shortcutRow.scopeText, shortcutRow.portableShortcutTexts)
                            }
                        }

                        onClicked: root.editShortcutSlot(shortcutRow.actionId, shortcutRow.activationScope, shortcutRow.actionText, shortcutRow.scopeText, shortcutRow.portableShortcutTexts)
                    }

                    FormCard.FormDelegateSeparator {
                        Layout.fillWidth: true
                        visible: !shortcutRow.categoryLast
                    }
                }
            }
        }
    }

    Controls.Dialog {
        id: shortcutEditorDialog

        objectName: "shortcutSlotEditorDialog"

        anchors.centerIn: parent
        closePolicy: Controls.Popup.CloseOnEscape
        focus: true
        modal: true
        parent: Controls.Overlay.overlay
        title: root.editingActionText
        width: Math.min(Kirigami.Units.gridUnit * 26, root.availableDialogWidth)

        onOpened: recordButton.forceActiveFocus(Qt.TabFocusReason)

        contentItem: ColumnLayout {
            Controls.Label {
                Layout.fillWidth: true
                text: root.editingScopeText
            }

            Controls.Label {
                Layout.fillWidth: true
                text: root.editingActivationScope === KiriViewApplication.ViewerLocalShortcutScope ? KI18n.i18nc("@info", "Record up to four shortcuts, or type one per line, such as Ctrl+O. Leave the field empty to unassign this slot.") : KI18n.i18nc("@info", "Record shortcuts, or type one per line, such as Ctrl+O. Leave the field empty to unassign this slot.")
                wrapMode: Text.Wrap
            }

            Controls.ScrollView {
                Layout.fillWidth: true
                Layout.preferredHeight: Kirigami.Units.gridUnit * 8

                Controls.TextArea {
                    id: shortcutTextArea

                    objectName: "shortcutConfigurationTextArea"

                    Accessible.name: root.editingActionText
                    Accessible.description: root.editingScopeText
                    font.family: Kirigami.Theme.fixedWidthFont.family
                    placeholderText: KI18n.i18nc("@info:placeholder", "Ctrl+O")
                    wrapMode: TextEdit.NoWrap

                    // A text area takes Tab as text by default, which would trap keyboard focus.
                    KeyNavigation.priority: KeyNavigation.BeforeItem
                    KeyNavigation.tab: recordButton

                    onTextChanged: root.clearEditorMessage()
                }
            }

            RowLayout {
                spacing: Kirigami.Units.smallSpacing

                Controls.Button {
                    id: recordButton

                    objectName: "shortcutConfigurationRecordButton"

                    down: pressed || root.recordingShortcut
                    icon.name: "media-record-symbolic"
                    text: root.recordingShortcut ? KI18n.i18nc("@action:button", "Press a Shortcut…") : KI18n.i18nc("@action:button", "Record Shortcut")

                    Keys.enabled: root.recordingShortcut
                    Keys.onPressed: event => root.recordShortcut(event)
                    // Without this, the dialog's Escape handling and other shortcuts take the key first.
                    Keys.onShortcutOverride: event => event.accepted = true

                    onActiveFocusChanged: {
                        if (!activeFocus) {
                            root.recordingShortcut = false;
                        }
                    }
                    onClicked: {
                        forceActiveFocus(Qt.TabFocusReason);
                        root.recordingShortcut = !root.recordingShortcut;
                    }
                }

                Controls.Button {
                    objectName: "shortcutConfigurationDefaultButton"

                    enabled: shortcutTextArea.text !== root.editingDefaultText
                    icon.name: "edit-reset-symbolic"
                    text: KI18n.i18nc("@action:button", "Restore Default")

                    onClicked: shortcutTextArea.text = root.editingDefaultText
                }
            }

            Controls.Label {
                objectName: "shortcutConfigurationMessage"

                Layout.fillWidth: true
                color: root.editorErrorText.length > 0 ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.textColor
                text: root.editorErrorText || root.editorConflictText
                textFormat: Text.PlainText
                visible: text.length > 0
                wrapMode: Text.Wrap
            }
        }

        footer: Controls.DialogButtonBox {
            Controls.Button {
                objectName: "shortcutConfigurationApplyButton"

                text: root.editorConflictText.length > 0 ? KI18n.i18nc("@action:button", "Apply Anyway") : KI18n.i18nc("@action:button", "Apply")

                // AcceptRole closes the dialog even when the shortcuts are not saved.
                Controls.DialogButtonBox.buttonRole: Controls.DialogButtonBox.ApplyRole
            }

            standardButtons: Controls.DialogButtonBox.Cancel

            onApplied: root.applyEditedShortcuts()
            onRejected: shortcutEditorDialog.close()
        }
    }
}
