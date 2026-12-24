// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtMultimedia
import org.hnjae.kiriview
import org.kde.ki18n
import org.kde.kirigami as Kirigami

MediaViewportDelegate {
    id: root

    readonly property var videoDocument: root.documentSession.videoDocument
    readonly property var playbackControls: root.videoDocument.playbackControls
    readonly property bool videoReady: root.documentSession.activeVideoReady
    readonly property bool controlsReserveSpace: root.playbackControls.reserveSpace
    readonly property bool controlsEffectivelyShown: floatingControls.visible && floatingControls.opacity > 0
    readonly property real controlGridUnit: Kirigami.Units.gridUnit
    readonly property real controlFloatingNaturalWidth: floatingControls.floatingNaturalWidth
    readonly property real controlFloatingSideMargin: floatingControls.floatingSideMargin
    readonly property bool controlMobile: Kirigami.Settings.isMobile
    readonly property bool controlTransientTouchInput: Kirigami.Settings.hasTransientTouchInput
    readonly property int controlLongAnimationDuration: Kirigami.Units.longDuration
    readonly property int controlAutoHideDelay: Kirigami.Units.humanMoment

    // Independent of auto-hide, so content placed above the controls stays still.
    bottomControlsHeight: floatingControls.visible ? height - floatingControls.y : 0

    // As a Tab stop, a focus scope passes the focus to its last focused child, which skips controls.
    activeFocusOnTab: false

    function requestViewportFocus() {
        videoSurface.forceActiveFocus();
    }

    function reportPlaybackControlEnvironment() {
        root.playbackControls.reportEnvironment(root.width, root.height, root.controlGridUnit, root.controlFloatingNaturalWidth, root.controlFloatingSideMargin, root.controlMobile, root.controlTransientTouchInput, root.controlLongAnimationDuration, root.controlAutoHideDelay);
    }

    function schedulePlaybackControlEnvironmentReport() {
        Qt.callLater(root.reportPlaybackControlEnvironment);
    }

    function shouldAttachVideoOutput() {
        return root.presentationActive && root.visible && root.videoDocument !== null;
    }

    function updateVideoOutputAttachment() {
        const attach = shouldAttachVideoOutput();
        root.documentSession.reportVideoOutputSurfaceClaim(root.documentSession.nextVideoOutputSurfaceClaimToken(), root.documentSession.publicProjectionRevision, root, attach ? videoOutput : null, attach, videoOutput.contentRect, videoOutput.sourceRect);
    }

    function reportVideoOutputGeometry() {
        root.updateVideoOutputAttachment();
    }

    onPresentationActiveChanged: updateVideoOutputAttachment()
    onVideoDocumentChanged: updateVideoOutputAttachment()
    onVisibleChanged: updateVideoOutputAttachment()
    onWidthChanged: schedulePlaybackControlEnvironmentReport()
    onHeightChanged: schedulePlaybackControlEnvironmentReport()
    onControlGridUnitChanged: schedulePlaybackControlEnvironmentReport()
    onControlFloatingNaturalWidthChanged: schedulePlaybackControlEnvironmentReport()
    onControlFloatingSideMarginChanged: schedulePlaybackControlEnvironmentReport()
    onControlMobileChanged: schedulePlaybackControlEnvironmentReport()
    onControlTransientTouchInputChanged: schedulePlaybackControlEnvironmentReport()
    onControlLongAnimationDurationChanged: schedulePlaybackControlEnvironmentReport()
    onControlAutoHideDelayChanged: schedulePlaybackControlEnvironmentReport()

    Connections {
        target: root.documentSession

        function onPublicProjectionRevisionChanged() {
            root.updateVideoOutputAttachment();
        }
    }

    Component.onCompleted: {
        updateVideoOutputAttachment();
        reportVideoOutputGeometry();
        schedulePlaybackControlEnvironmentReport();
    }
    Component.onDestruction: {
        root.documentSession.reportVideoOutputSurfaceClaim(root.documentSession.nextVideoOutputSurfaceClaimToken(), root.documentSession.publicProjectionRevision, root, null, false, Qt.rect(0, 0, 0, 0), Qt.rect(0, 0, 0, 0));
    }

    Rectangle {
        id: videoSurface

        objectName: "videoSurface"

        Accessible.name: root.documentSession.windowTitleSubject
        Accessible.role: Accessible.Graphic
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: root.controlsReserveSpace ? floatingControls.top : parent.bottom
        activeFocusOnTab: true
        color: "black"
        focus: true

        // The disabled hidden controls are not Tab stops, so they must be back before Tab moves on.
        Keys.onTabPressed: event => {
            root.playbackControls.reveal();
            event.accepted = false;
        }

        VideoOutput {
            id: videoOutput

            anchors.fill: parent
            endOfStreamPolicy: VideoOutput.KeepLastFrame
            fillMode: VideoOutput.PreserveAspectFit
            visible: root.videoReady && root.videoDocument.hasVideo

            onContentRectChanged: root.reportVideoOutputGeometry()
            onSourceRectChanged: root.reportVideoOutputGeometry()
        }
    }

    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.NoButton
        hoverEnabled: true
        z: 1

        onPositionChanged: root.playbackControls.reveal()
    }

    TapHandler {
        acceptedButtons: Qt.LeftButton

        onTapped: {
            root.playbackControls.reveal();
            root.requestViewportFocus();
            root.viewerClicked();
        }
    }

    Kirigami.LoadingPlaceholder {
        anchors.centerIn: parent
        visible: root.videoDocument.status === KiriVideoDocument.Loading
        width: Math.min(parent.width - Kirigami.Units.largeSpacing * 2, Kirigami.Units.gridUnit * 18)
    }

    Kirigami.PlaceholderMessage {
        anchors.centerIn: parent
        icon.name: "video-x-generic-symbolic"
        text: KI18n.i18nc("@info:placeholder", "No video selected")
        visible: root.videoDocument.status === KiriVideoDocument.Null
        width: Math.min(parent.width - Kirigami.Units.largeSpacing * 2, Kirigami.Units.gridUnit * 18)
    }

    Kirigami.PlaceholderMessage {
        anchors.centerIn: parent
        icon.name: "video-x-generic-symbolic"
        text: KI18n.i18nc("@info:placeholder", "No video track")
        visible: root.videoReady && !root.videoDocument.hasVideo
        width: Math.min(parent.width - Kirigami.Units.largeSpacing * 2, Kirigami.Units.gridUnit * 18)
    }

    OpenPlaceholder {
        explanation: root.videoDocument.errorString
        iconName: "dialog-error-symbolic"
        openAction: root.openAction
        text: KI18n.i18nc("@info:placeholder", "Unable to open video")
        visible: root.videoDocument.status === KiriVideoDocument.Error
        z: 2
    }

    VideoFloatingControls {
        id: floatingControls

        Kirigami.Theme.colorSet: Kirigami.Theme.Window
        Kirigami.Theme.inherit: false
        anchors.bottom: parent.bottom
        anchors.bottomMargin: root.playbackControls.fixedMode ? 0 : Kirigami.Units.largeSpacing
        anchors.horizontalCenter: parent.horizontalCenter
        playbackControls: root.playbackControls
        visible: root.playbackControls.ready
        z: 10

        onEnabledChanged: {
            if (!enabled && root.activeFocus) {
                root.requestViewportFocus();
            }
        }
    }

    Kirigami.InlineMessage {
        Kirigami.Theme.colorSet: Kirigami.Theme.Window
        Kirigami.Theme.inherit: false
        anchors.bottom: root.controlsEffectivelyShown ? floatingControls.top : parent.bottom
        anchors.bottomMargin: Kirigami.Units.largeSpacing
        anchors.left: parent.left
        anchors.leftMargin: Kirigami.Units.largeSpacing
        anchors.right: parent.right
        anchors.rightMargin: Kirigami.Units.largeSpacing
        text: root.videoDocument.errorString
        type: Kirigami.MessageType.Error
        visible: root.videoReady && root.videoDocument.errorString.length > 0
    }
}
