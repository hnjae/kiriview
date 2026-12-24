// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

import QtQuick
import org.hnjae.kiriview
import org.kde.ki18n
import org.kde.kirigami as Kirigami

Item {
    id: root

    required property KiriImageDocument imageDocument
    required property bool imageReady
    required property var openAction
    required property bool unsupportedOpenedCollectionVideo

    readonly property bool imageLoading: imageDocument.status === KiriImageDocument.Loading
    readonly property bool loadingFeedbackVisible: imageLoading && loadingFeedbackArmed
    readonly property string presentationLifecycleToken: imageDocument.presentationLifecycleToken
    property bool loadingFeedbackArmed: false
    property string scheduledPresentationLifecycleToken: ""

    // Kirigami message types show text that looks like HTML as rich text and have no plain-text option.
    function literalMessageText(text) {
        return text.includes("<") ? "<span>" + text.replace(/&/g, "&amp;").replace(/</g, "&lt;") + "</span>" : text;
    }

    function cancelLoadingFeedback() {
        loadingFeedbackTimer.stop();
        loadingFeedbackArmed = false;
        scheduledPresentationLifecycleToken = "";
    }

    function scheduleLoadingFeedback() {
        if (!imageLoading) {
            cancelLoadingFeedback();
            return;
        }
        if (loadingFeedbackVisible) {
            return;
        }
        loadingFeedbackArmed = false;
        scheduledPresentationLifecycleToken = presentationLifecycleToken;
        loadingFeedbackTimer.restart();
    }

    onImageLoadingChanged: {
        if (imageLoading) {
            scheduleLoadingFeedback();
        } else {
            cancelLoadingFeedback();
        }
    }
    onPresentationLifecycleTokenChanged: {
        if (imageLoading && !loadingFeedbackVisible) {
            scheduleLoadingFeedback();
        }
    }
    Component.onCompleted: {
        if (imageLoading) {
            scheduleLoadingFeedback();
        }
    }

    Timer {
        id: loadingFeedbackTimer

        interval: 150
        onTriggered: {
            if (root.imageLoading && root.scheduledPresentationLifecycleToken === root.presentationLifecycleToken) {
                root.loadingFeedbackArmed = true;
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Kirigami.Theme.backgroundColor
        visible: root.loadingFeedbackVisible

        Kirigami.LoadingPlaceholder {
            anchors.centerIn: parent
            width: Math.min(parent.width - Kirigami.Units.largeSpacing * 2, Kirigami.Units.gridUnit * 18)
        }
    }

    Kirigami.InlineMessage {
        Kirigami.Theme.colorSet: Kirigami.Theme.Window
        Kirigami.Theme.inherit: false
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.margins: Kirigami.Units.largeSpacing
        anchors.right: parent.right
        text: root.literalMessageText(root.imageDocument.errorString)
        type: Kirigami.MessageType.Error
        visible: root.imageReady && !root.imageDocument.loading && root.imageDocument.errorString.length > 0
    }

    Kirigami.PlaceholderMessage {
        anchors.centerIn: parent
        icon.name: "video-x-generic-symbolic"
        text: KI18n.i18nc("@info:placeholder", "KiriView can’t play this video from the selected collection.")
        visible: root.unsupportedOpenedCollectionVideo
        width: Math.min(parent.width - Kirigami.Units.largeSpacing * 2, Kirigami.Units.gridUnit * 24)
    }

    OpenPlaceholder {
        explanation: KI18n.i18nc("@info:usagetip", "Open an image, video, or comic book, or drag one here.")
        iconName: "image-x-generic-symbolic"
        openAction: root.openAction
        text: KI18n.i18nc("@info:placeholder", "No file selected")
        visible: root.imageDocument.status === KiriImageDocument.Null && !root.unsupportedOpenedCollectionVideo
    }

    OpenPlaceholder {
        explanation: root.literalMessageText(root.imageDocument.errorString)
        iconName: "dialog-error-symbolic"
        openAction: root.openAction
        text: KI18n.i18nc("@info:placeholder", "Unable to open image")
        visible: root.imageDocument.status === KiriImageDocument.Error && !root.unsupportedOpenedCollectionVideo
    }
}
