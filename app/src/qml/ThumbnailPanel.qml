// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.hnjae.kiriview
import org.kde.kirigami as Kirigami

Controls.Pane {
    id: root

    required property KiriDocumentSession documentSession
    required property color viewerForegroundColor
    required property color viewerSurfaceColor
    readonly property bool thumbnailFocused: thumbnailStrip.activeFocus

    leftPadding: Kirigami.Units.smallSpacing
    rightPadding: Kirigami.Units.smallSpacing
    topPadding: Kirigami.Units.smallSpacing
    bottomPadding: Kirigami.Units.smallSpacing

    onVisibleChanged: {
        if (visible) {
            thumbnailStrip.containCurrentItem(true);
            thumbnailStrip.scheduleThumbnailDemandWindow();
        } else {
            thumbnailStrip.automaticScrollAnimationEnabled = false;
            thumbnailStrip.reportHiddenThumbnailDemandWindow();
        }
    }

    background: Rectangle {
        color: root.viewerSurfaceColor

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            color: root.viewerForegroundColor
            height: 1
            opacity: 0.18
        }
    }

    contentItem: ColumnLayout {
        spacing: Math.max(1, Math.round(Kirigami.Units.smallSpacing / 2))

        ListView {
            id: thumbnailStrip

            objectName: "thumbnailStrip"

            Accessible.role: Accessible.List
            Layout.fillHeight: true
            Layout.fillWidth: true
            boundsBehavior: Flickable.StopAtBounds
            clip: true
            // The document session owns the current item, so arrow keys must not change it here.
            keyNavigationEnabled: false
            currentIndex: root.documentSession.activeNavigationCurrentNumber - 1
            model: root.documentSession.activeNavigationThumbnailModel
            orientation: ListView.Horizontal
            spacing: Kirigami.Units.smallSpacing

            readonly property real delegateWidth: Kirigami.Units.gridUnit * 6
            readonly property real itemPitch: delegateWidth + spacing
            readonly property real preferredZoneInset: Math.min(itemPitch, Math.max(0, (width - delegateWidth) / 2), Math.max(0, width * 0.25))
            readonly property real preferredZoneStart: preferredZoneInset
            readonly property real preferredZoneEnd: Math.max(preferredZoneStart + Math.min(delegateWidth, width), width - preferredZoneInset)
            readonly property int rapidCurrentIndexIntervalMs: 180
            readonly property int userScrollSuppressionIntervalMs: 700
            property bool automaticScrollAnimationEnabled: false
            property bool automaticScrollAnimationRunning: false
            property bool demandWindowReportPending: false
            property double lastCurrentIndexChangeTimestamp: 0
            property int focusedIndex: -1
            property real preferredZoneSnapPosition: 0
            property double userScrollSuppressionUntilTimestamp: 0

            preferredHighlightBegin: preferredZoneSnapPosition
            preferredHighlightEnd: preferredZoneSnapPosition + delegateWidth

            function revealThumbnail(index) {
                automaticScrollAnimationEnabled = false;
                positionViewAtIndex(index, ListView.Contain);
                scheduleThumbnailDemandWindow();
            }

            function focusThumbnail(index) {
                if (index < 0 || index >= count) {
                    return;
                }

                revealThumbnail(index);
                itemAtIndex(index)?.forceActiveFocus(Qt.TabFocusReason);
            }

            function containCurrentItem(forceImmediate) {
                if (currentIndex < 0 || currentIndex >= count) {
                    automaticScrollAnimationEnabled = false;
                    return;
                }

                automaticScrollAnimationEnabled = shouldAnimateContainment(forceImmediate !== true);
                positionViewAtIndex(currentIndex, ListView.Contain);
            }

            function followCurrentItemInPreferredZone(forceImmediate) {
                if (currentIndex < 0 || currentIndex >= count) {
                    automaticScrollAnimationEnabled = false;
                    return;
                }

                if (userScrollSuppressionActive()) {
                    const containmentDelta = containmentDeltaForCurrentItem();
                    if (containmentDelta === 0) {
                        automaticScrollAnimationEnabled = false;
                        return;
                    }

                    automaticScrollAnimationEnabled = shouldAnimateReveal(containmentDelta, forceImmediate !== true);
                    positionViewAtIndex(currentIndex, ListView.Contain);
                    return;
                }

                const delta = preferredZoneDeltaForCurrentItem();
                if (delta === 0) {
                    automaticScrollAnimationEnabled = false;
                    return;
                }

                preferredZoneSnapPosition = preferredZoneSnapPositionForCurrentReveal(delta);

                automaticScrollAnimationEnabled = shouldAnimateReveal(delta, forceImmediate !== true);
                positionViewAtIndex(currentIndex, ListView.SnapPosition);
            }

            function preferredZoneSnapPositionForCurrentReveal(delta) {
                const trailingSnapPosition = Math.max(preferredZoneStart, preferredZoneEnd - delegateWidth);
                switch (root.documentSession.activeNavigationRevealDirection) {
                case KiriDocumentSession.Next:
                    return preferredZoneStart;
                case KiriDocumentSession.Previous:
                    return trailingSnapPosition;
                default:
                    return delta < 0 ? preferredZoneStart : trailingSnapPosition;
                }
            }

            function containCurrentItemForNavigationIntent(forceImmediate) {
                switch (root.documentSession.activeNavigationRevealIntent) {
                case KiriDocumentSession.AdjacentNavigation:
                    followCurrentItemInPreferredZone(forceImmediate);
                    return;
                case KiriDocumentSession.LargeJump:
                case KiriDocumentSession.LoadOrOpen:
                    containCurrentItem(forceImmediate);
                    return;
                default:
                    automaticScrollAnimationEnabled = false;
                    return;
                }
            }

            function containmentDeltaForCurrentItem() {
                if (width <= 0 || contentWidth <= 0 || delegateWidth <= 0) {
                    return 0;
                }

                const itemStart = currentIndex * itemPitch;
                const itemEnd = itemStart + delegateWidth;
                const viewportStart = contentX;
                const viewportEnd = viewportStart + width;
                let delta = 0;

                if (itemStart < viewportStart) {
                    delta = itemStart - viewportStart;
                } else if (itemEnd > viewportEnd) {
                    delta = itemEnd - viewportEnd;
                }

                if (delta === 0) {
                    return 0;
                }

                const maxViewportStart = Math.max(0, contentWidth - width);
                const targetViewportStart = Math.max(0, Math.min(maxViewportStart, viewportStart + delta));
                return targetViewportStart - viewportStart;
            }

            function preferredZoneDeltaForCurrentItem() {
                if (width <= 0 || contentWidth <= 0 || delegateWidth <= 0) {
                    return 0;
                }

                const itemStart = currentIndex * itemPitch;
                const itemEnd = itemStart + delegateWidth;
                const viewportStart = contentX;
                const itemStartInViewport = itemStart - viewportStart;
                const itemEndInViewport = itemEnd - viewportStart;
                let delta = 0;

                if (itemStartInViewport < preferredZoneStart) {
                    delta = itemStartInViewport - preferredZoneStart;
                } else if (itemEndInViewport > preferredZoneEnd) {
                    delta = itemEndInViewport - preferredZoneEnd;
                }

                if (delta === 0) {
                    return 0;
                }

                const maxViewportStart = Math.max(0, contentWidth - width);
                const targetViewportStart = Math.max(0, Math.min(maxViewportStart, viewportStart + delta));
                return targetViewportStart - viewportStart;
            }

            function currentIndexChangedRapidly() {
                const now = Date.now();
                const rapid = lastCurrentIndexChangeTimestamp > 0 && now - lastCurrentIndexChangeTimestamp < rapidCurrentIndexIntervalMs;
                lastCurrentIndexChangeTimestamp = now;
                return rapid;
            }

            function shouldAnimateContainment(allowAnimation) {
                return shouldAnimateReveal(containmentDeltaForCurrentItem(), allowAnimation);
            }

            function shouldAnimateReveal(delta, allowAnimation) {
                if (!allowAnimation || !root.visible || width <= 0 || automaticScrollAnimationRunning) {
                    return false;
                }

                if (delta === 0) {
                    return false;
                }

                const nearThreshold = Math.max(itemPitch, Math.min(width * 0.5, itemPitch * 3));
                return Math.abs(delta) <= nearThreshold;
            }

            function noteUserThumbnailScroll() {
                automaticScrollAnimationEnabled = false;
                userScrollSuppressionUntilTimestamp = Date.now() + userScrollSuppressionIntervalMs;
            }

            function userScrollSuppressionActive() {
                return Date.now() < userScrollSuppressionUntilTimestamp;
            }

            function thumbnailDelegates() {
                const delegates = [];
                for (let index = 0; index < contentItem.children.length; ++index) {
                    const child = contentItem.children[index];
                    if (child.objectName === "thumbnailStripItem") {
                        delegates.push(child);
                    }
                }
                return delegates;
            }

            function thumbnailDemandWindow() {
                if (count <= 0) {
                    return null;
                }
                const delegates = thumbnailDelegates();
                let navigationGeneration = 0;
                for (let index = 0; index < delegates.length; ++index) {
                    if (delegates[index].navigationGeneration > 0) {
                        navigationGeneration = delegates[index].navigationGeneration;
                        break;
                    }
                }
                if (navigationGeneration <= 0) {
                    return null;
                }

                const demands = [];
                for (let index = 0; index < delegates.length; ++index) {
                    const demand = delegates[index].thumbnailDemandFact();
                    if (demand === null) {
                        continue;
                    }
                    if (demand.navigationGeneration !== navigationGeneration) {
                        return null;
                    }
                    demands.push(demand);
                }
                return {
                    "demands": demands,
                    "navigationGeneration": navigationGeneration
                };
            }

            function reportHiddenThumbnailDemandWindow() {
                const demandWindow = thumbnailDemandWindow();
                if (demandWindow === null) {
                    return;
                }
                root.documentSession.replaceActiveNavigationThumbnailDemandSnapshot(demandWindow.navigationGeneration, []);
            }

            function reportThumbnailDemandWindow() {
                demandWindowReportPending = false;
                if (!root.visible) {
                    return;
                }

                const demandWindow = thumbnailDemandWindow();
                if (demandWindow === null) {
                    return;
                }
                root.documentSession.replaceActiveNavigationThumbnailDemandSnapshot(demandWindow.navigationGeneration, demandWindow.demands);
            }

            function scheduleThumbnailDemandWindow() {
                if (demandWindowReportPending) {
                    return;
                }

                demandWindowReportPending = true;
                Qt.callLater(reportThumbnailDemandWindow);
            }

            Keys.onLeftPressed: focusThumbnail(focusedIndex - 1)
            Keys.onRightPressed: focusThumbnail(focusedIndex + 1)

            onActiveFocusChanged: {
                if (!activeFocus) {
                    focusedIndex = -1;
                }
            }
            onCurrentItemChanged: {
                if (activeFocus) {
                    currentItem?.forceActiveFocus(Qt.TabFocusReason);
                }
            }
            onCountChanged: {
                containCurrentItem(true);
                scheduleThumbnailDemandWindow();
            }
            onCurrentIndexChanged: {
                containCurrentItemForNavigationIntent(currentIndexChangedRapidly());
                scheduleThumbnailDemandWindow();
            }
            onDraggingChanged: {
                if (dragging) {
                    noteUserThumbnailScroll();
                }
            }
            onMovementEnded: scheduleThumbnailDemandWindow()
            onWidthChanged: {
                containCurrentItem(true);
                scheduleThumbnailDemandWindow();
            }

            Behavior on contentX {
                enabled: thumbnailStrip.automaticScrollAnimationEnabled

                NumberAnimation {
                    duration: 140
                    easing.type: Easing.OutCubic

                    onRunningChanged: {
                        thumbnailStrip.automaticScrollAnimationRunning = running;
                        if (!running) {
                            thumbnailStrip.automaticScrollAnimationEnabled = false;
                        }
                    }
                }
            }

            Controls.ScrollBar.horizontal: Controls.ScrollBar {
                id: thumbnailScrollBar

                parent: horizontalScrollBarLane
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                height: implicitHeight

                active: hovered || pressed || thumbnailStrip.moving
                hoverEnabled: true
                policy: Controls.ScrollBar.AsNeeded
            }

            delegate: Controls.ItemDelegate {
                id: thumbnailDelegate

                required property int index
                required property bool current
                required property string iconName
                required property string label
                required property var navigationGeneration
                required property int number
                required property url thumbnailImageSource
                required property int thumbnailStatus
                required property url url

                objectName: "thumbnailStripItem"

                Accessible.name: label
                Accessible.role: Accessible.ListItem
                Accessible.selectable: true
                Accessible.selected: current
                Accessible.onPressAction: click()
                activeFocusOnTab: index === (thumbnailStrip.focusedIndex >= 0 ? thumbnailStrip.focusedIndex : thumbnailStrip.currentIndex)
                enabled: root.documentSession.activeNavigationEditable
                height: thumbnailStrip.height
                hoverEnabled: true
                leftPadding: Kirigami.Units.smallSpacing
                rightPadding: Kirigami.Units.smallSpacing
                topPadding: Kirigami.Units.smallSpacing
                // The extra space separates the name from the focus outline. The style would add it to the inset.
                bottomPadding: Kirigami.Units.smallSpacing + 2
                bottomInset: 0
                width: thumbnailStrip.delegateWidth

                Controls.ToolTip.text: label
                Controls.ToolTip.visible: hovered && label.length > 0 && !Kirigami.Settings.hasTransientTouchInput

                // qmllint disable missing-property
                readonly property real thumbnailDevicePixelRatio: Window.window && Window.window.effectiveDevicePixelRatio > 0 ? Window.window.effectiveDevicePixelRatio : 1.0
                // qmllint enable missing-property
                readonly property bool thumbnailImageReady: thumbnailStatus === KiriDocumentSession.ReadyThumbnailResult && thumbnailImageSource.toString().length > 0

                function previewBoxIntersectsViewport() {
                    if (thumbnailPreviewBox.width <= 0 || thumbnailPreviewBox.height <= 0 || thumbnailStrip.width <= 0 || thumbnailStrip.height <= 0) {
                        return false;
                    }

                    const previewPosition = thumbnailPreviewBox.mapToItem(thumbnailStrip.contentItem, 0, 0);
                    const previewLeft = previewPosition.x;
                    const previewRight = previewLeft + thumbnailPreviewBox.width;
                    const previewTop = previewPosition.y;
                    const previewBottom = previewTop + thumbnailPreviewBox.height;
                    const viewportLeft = thumbnailStrip.contentX;
                    const viewportRight = viewportLeft + thumbnailStrip.width;
                    const viewportTop = thumbnailStrip.contentY;
                    const viewportBottom = viewportTop + thumbnailStrip.height;
                    return previewRight > viewportLeft && previewLeft < viewportRight && previewBottom > viewportTop && previewTop < viewportBottom;
                }

                function thumbnailDemandFact() {
                    const physicalMaxEdge = Math.ceil(Math.max(thumbnailPreviewBox.width, thumbnailPreviewBox.height) * thumbnailDevicePixelRatio);
                    if (physicalMaxEdge <= 0) {
                        return null;
                    }

                    const priority = previewBoxIntersectsViewport() ? KiriDocumentSession.VisibleThumbnailDemand : KiriDocumentSession.NearbyThumbnailDemand;
                    return {
                        "navigationGeneration": navigationGeneration,
                        "number": number,
                        "physicalMaxEdge": physicalMaxEdge,
                        "priority": priority,
                        "url": url
                    };
                }

                Keys.onEnterPressed: click()
                Keys.onReturnPressed: click()

                Component.onCompleted: thumbnailStrip.scheduleThumbnailDemandWindow()
                onActiveFocusChanged: {
                    if (activeFocus) {
                        const focusEntersStrip = thumbnailStrip.focusedIndex < 0;
                        thumbnailStrip.focusedIndex = index;
                        if (focusEntersStrip) {
                            thumbnailStrip.revealThumbnail(index);
                        }
                    }
                }
                onNavigationGenerationChanged: thumbnailStrip.scheduleThumbnailDemandWindow()
                onThumbnailDevicePixelRatioChanged: thumbnailStrip.scheduleThumbnailDemandWindow()
                onXChanged: thumbnailStrip.scheduleThumbnailDemandWindow()

                background: Item {
                    Rectangle {
                        anchors.fill: parent
                        color: root.viewerForegroundColor
                        opacity: thumbnailDelegate.hovered ? 0.08 : 0
                        radius: 3
                    }

                    Rectangle {
                        anchors.fill: parent
                        border.color: thumbnailDelegate.current ? Kirigami.Theme.highlightColor : "transparent"
                        border.width: thumbnailDelegate.current ? 2 : 0
                        color: "transparent"
                        radius: 3
                    }

                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 2
                        border.color: root.viewerForegroundColor
                        border.width: 2
                        color: "transparent"
                        radius: 3
                        visible: thumbnailDelegate.activeFocus
                    }
                }

                contentItem: ColumnLayout {
                    spacing: Math.max(1, Math.round(Kirigami.Units.smallSpacing / 2))

                    Item {
                        id: thumbnailPreviewBox

                        objectName: "thumbnailPreviewBox"

                        Layout.fillHeight: true
                        Layout.fillWidth: true
                        Layout.minimumHeight: Kirigami.Units.iconSizes.large

                        onHeightChanged: thumbnailStrip.scheduleThumbnailDemandWindow()
                        onWidthChanged: thumbnailStrip.scheduleThumbnailDemandWindow()

                        Image {
                            anchors.fill: parent
                            asynchronous: true
                            fillMode: Image.PreserveAspectFit
                            mipmap: true
                            smooth: true
                            source: thumbnailDelegate.thumbnailImageSource
                            visible: thumbnailDelegate.thumbnailImageReady
                        }

                        Kirigami.Icon {
                            anchors.centerIn: parent
                            color: root.viewerForegroundColor
                            height: Math.min(parent.height, Kirigami.Units.iconSizes.large)
                            source: thumbnailDelegate.iconName
                            visible: !thumbnailDelegate.thumbnailImageReady
                            width: Math.min(parent.width, Kirigami.Units.iconSizes.large)
                        }
                    }

                    Controls.Label {
                        Layout.fillWidth: true
                        color: root.viewerForegroundColor
                        elide: Text.ElideRight
                        font: Kirigami.Theme.fixedWidthFont
                        horizontalAlignment: Text.AlignHCenter
                        maximumLineCount: 1
                        text: thumbnailDelegate.label
                        textFormat: Text.PlainText
                        wrapMode: Text.NoWrap
                    }
                }

                onClicked: root.documentSession.openActiveNavigationThumbnailAtNumber(number)

                Connections {
                    target: thumbnailStrip

                    function onContentXChanged() {
                        thumbnailStrip.scheduleThumbnailDemandWindow();
                    }

                    function onContentYChanged() {
                        thumbnailStrip.scheduleThumbnailDemandWindow();
                    }

                    function onHeightChanged() {
                        thumbnailStrip.scheduleThumbnailDemandWindow();
                    }

                    function onWidthChanged() {
                        thumbnailStrip.scheduleThumbnailDemandWindow();
                    }
                }
            }
        }

        Item {
            id: horizontalScrollBarLane

            readonly property real laneHeight: Math.max(thumbnailScrollBar.implicitHeight, Kirigami.Units.smallSpacing)

            Layout.fillWidth: true
            Layout.minimumHeight: laneHeight
            Layout.preferredHeight: laneHeight
        }
    }
}
