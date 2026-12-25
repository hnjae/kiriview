// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.hnjae.kiriview
import org.kde.ki18n
import org.kde.kirigami as Kirigami
import "LiteralText.mjs" as LiteralText

Controls.Pane {
    id: root

    required property KiriDocumentSession documentSession
    required property bool loadingFeedbackVisible
    readonly property var mediaInformation: documentSession.mediaInformation
    readonly property bool showsLoadingItem: loadingFeedbackVisible && mediaInformation.loadingTitle.length > 0
    readonly property bool showsItemDetails: mediaInformation.available && !showsLoadingItem
    readonly property bool showsItem: showsItemDetails || showsLoadingItem
    readonly property string fixedWidthFontFamily: Kirigami.Theme.fixedWidthFont.family

    signal closeRequested

    implicitWidth: Kirigami.Units.gridUnit * 18
    leftPadding: Kirigami.Units.largeSpacing
    rightPadding: Kirigami.Units.largeSpacing
    topPadding: Kirigami.Units.largeSpacing
    bottomPadding: Kirigami.Units.largeSpacing

    component ElidedLabel: Controls.Label {
        id: elidedLabel

        color: Kirigami.Theme.textColor
        elide: Text.ElideRight
        maximumLineCount: 1
        textFormat: Text.PlainText

        Controls.ToolTip.text: LiteralText.literalText(text)
        Controls.ToolTip.visible: truncated && elidedLabelHoverHandler.hovered

        HoverHandler {
            id: elidedLabelHoverHandler
        }
    }

    component MetadataSection: ColumnLayout {
        id: sectionRoot

        required property var rowModel
        required property string title
        property bool collapsible: false
        property bool initiallyExpanded: true
        property bool expanded: initiallyExpanded
        property bool sectionVisible: true

        visible: sectionVisible
        spacing: Kirigami.Units.smallSpacing

        RowLayout {
            Layout.fillWidth: true

            ElidedLabel {
                Layout.fillWidth: true
                font.bold: true
                text: sectionRoot.title
            }

            Controls.ToolButton {
                objectName: "infoPanelSectionToggleButton"

                Accessible.name: text
                display: Controls.AbstractButton.IconOnly
                icon.name: sectionRoot.expanded ? "go-up-symbolic" : "go-down-symbolic"
                text: sectionRoot.expanded ? KI18n.i18nc("@action:button %1 is the title of a section", "Hide %1", sectionRoot.title) : KI18n.i18nc("@action:button %1 is the title of a section", "Show %1", sectionRoot.title)
                visible: sectionRoot.collapsible

                Controls.ToolTip.text: text
                Controls.ToolTip.visible: hovered && !Kirigami.Settings.hasTransientTouchInput

                onClicked: sectionRoot.expanded = !sectionRoot.expanded
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            color: Kirigami.Theme.disabledTextColor
            opacity: 0.25
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing
            visible: sectionRoot.expanded

            Repeater {
                model: sectionRoot.rowModel

                delegate: RowLayout {
                    id: rowDelegate

                    required property string label
                    required property string value

                    Layout.fillWidth: true
                    spacing: Kirigami.Units.smallSpacing

                    ElidedLabel {
                        Layout.fillWidth: true
                        Layout.minimumWidth: Kirigami.Units.gridUnit * 5
                        Layout.preferredWidth: Kirigami.Units.gridUnit * 7
                        text: rowDelegate.label
                    }

                    ElidedLabel {
                        objectName: "infoPanelMetadataValue"

                        Layout.fillWidth: true
                        elide: Text.ElideMiddle
                        font.family: root.fixedWidthFontFamily
                        horizontalAlignment: Text.AlignRight
                        text: rowDelegate.value
                    }
                }
            }
        }
    }

    background: Rectangle {
        color: Kirigami.Theme.backgroundColor
    }

    contentItem: FocusRevealingScrollView {
        id: infoPanelScrollView

        objectName: "infoPanelScrollView"

        clip: true
        contentWidth: availableWidth

        ColumnLayout {
            id: contentLayout

            spacing: Kirigami.Units.largeSpacing
            width: infoPanelScrollView.availableWidth

            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing

                Kirigami.Icon {
                    Layout.preferredHeight: Kirigami.Units.iconSizes.smallMedium
                    Layout.preferredWidth: Kirigami.Units.iconSizes.smallMedium
                    source: "documentinfo-symbolic"
                }

                ElidedLabel {
                    objectName: "infoPanelHeaderTitle"

                    Layout.fillWidth: true
                    font.bold: true
                    text: KI18n.i18nc("@title:window", "Information")
                }

                Controls.ToolButton {
                    objectName: "infoPanelCloseButton"

                    Accessible.name: KI18n.i18nc("@action:button", "Close Information Panel")
                    display: Controls.AbstractButton.IconOnly
                    icon.name: "window-close-symbolic"

                    Controls.ToolTip.text: Accessible.name
                    Controls.ToolTip.visible: hovered && !Kirigami.Settings.hasTransientTouchInput

                    onClicked: root.closeRequested()
                }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing
                visible: root.showsItem

                ElidedLabel {
                    objectName: "infoPanelTitle"

                    Layout.fillWidth: true
                    font.bold: true
                    font.family: root.fixedWidthFontFamily
                    text: root.showsLoadingItem ? root.mediaInformation.loadingTitle : root.mediaInformation.title
                }

                ElidedLabel {
                    objectName: "infoPanelSummary"

                    Layout.fillWidth: true
                    font.family: root.fixedWidthFontFamily
                    text: root.showsLoadingItem ? KI18n.i18nc("@info:status", "Loading…") : root.mediaInformation.summary
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing
                visible: root.showsItem

                Controls.ToolButton {
                    objectName: "infoPanelCopyPathButton"

                    Accessible.name: KI18n.i18nc("@action:button", "Copy File Path")
                    display: Controls.AbstractButton.IconOnly
                    enabled: root.showsItemDetails && root.mediaInformation.canCopyFilePath
                    icon.name: "edit-copy-symbolic"

                    Controls.ToolTip.text: Accessible.name
                    Controls.ToolTip.visible: hovered && !Kirigami.Settings.hasTransientTouchInput

                    onClicked: root.mediaInformation.copyFilePath()
                }

                Controls.ToolButton {
                    objectName: "infoPanelOpenFolderButton"

                    Accessible.name: KI18n.i18nc("@action:button", "Open Containing Folder")
                    display: Controls.AbstractButton.IconOnly
                    enabled: root.showsItemDetails && root.mediaInformation.canOpenContainingFolder
                    icon.name: "document-open-folder-symbolic"

                    Controls.ToolTip.text: Accessible.name
                    Controls.ToolTip.visible: hovered && !Kirigami.Settings.hasTransientTouchInput

                    onClicked: root.mediaInformation.openContainingFolder()
                }

                Item {
                    Layout.fillWidth: true
                }
            }

            ElidedLabel {
                Layout.fillWidth: true
                text: root.mediaInformation.summary
                visible: !root.showsItem
            }

            MetadataSection {
                Layout.fillWidth: true
                rowModel: root.mediaInformation.generalRows
                sectionVisible: root.showsItemDetails
                title: KI18n.i18nc("@title:group", "General")
            }

            MetadataSection {
                Layout.fillWidth: true
                rowModel: root.mediaInformation.mediaRows
                sectionVisible: root.showsItemDetails
                title: root.mediaInformation.mediaSectionTitle
            }

            MetadataSection {
                Layout.fillWidth: true
                rowModel: root.mediaInformation.cameraRows
                sectionVisible: root.showsItemDetails && root.mediaInformation.hasCameraSection
                title: KI18n.i18nc("@title:group", "Camera")
            }

            MetadataSection {
                Layout.fillWidth: true
                collapsible: true
                initiallyExpanded: false
                rowModel: root.mediaInformation.advancedRows
                sectionVisible: root.showsItemDetails && root.mediaInformation.hasAdvancedSection
                title: KI18n.i18nc("@title:group", "Advanced Metadata")
            }

            Item {
                Layout.fillHeight: true
                Layout.fillWidth: true
            }
        }
    }
}
