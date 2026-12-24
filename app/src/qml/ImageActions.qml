// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

import QtQuick
import org.hnjae.kiriview
import org.kde.ki18n
import org.kde.kirigami as Kirigami

Item {
    id: root

    required property KiriViewApplication application
    required property KiriDocumentSession documentSession
    required property KiriImageDocument imageDocument
    property bool videoMode: false

    readonly property var openAction: openManagedAction.proxy
    readonly property var previousContainerAction: previousContainerManagedAction.proxy
    readonly property var nextContainerAction: nextContainerManagedAction.proxy
    readonly property var previousImageAction: previousImageManagedAction.proxy
    readonly property var nextImageAction: nextImageManagedAction.proxy
    readonly property var goToPageAction: goToPageManagedAction.proxy
    readonly property var firstImageAction: firstImageManagedAction.proxy
    readonly property var lastImageAction: lastImageManagedAction.proxy
    readonly property var zoomAction: zoomManagedAction.proxy
    readonly property var fitAction: fitManagedAction.proxy
    readonly property var fitHeightAction: fitHeightManagedAction.proxy
    readonly property var fitWidthAction: fitWidthManagedAction.proxy
    readonly property var twoPageModeAction: twoPageModeManagedAction.proxy
    readonly property var rightToLeftReadingAction: rightToLeftReadingManagedAction.proxy
    readonly property var infoPanelAction: infoPanelManagedAction.proxy
    readonly property var thumbnailPanelAction: thumbnailPanelManagedAction.proxy
    readonly property var zoomInAction: zoomInManagedAction.proxy
    readonly property var scanForwardAction: scanForwardManagedAction.proxy
    readonly property var scanBackwardAction: scanBackwardManagedAction.proxy
    readonly property var fullscreenAction: fullscreenManagedAction.proxy
    readonly property var showMenubarAction: showMenubarManagedAction.proxy
    readonly property var quitAction: quitManagedAction.proxy
    readonly property var openMenuAction: openManagedAction.menuProxy
    readonly property var openWithMenuAction: openWithManagedAction.menuProxy
    readonly property var moveToTrashMenuAction: moveToTrashManagedAction.menuProxy
    readonly property var deleteFileMenuAction: deleteFileManagedAction.menuProxy
    readonly property var previousContainerMenuAction: previousContainerManagedAction.menuProxy
    readonly property var nextContainerMenuAction: nextContainerManagedAction.menuProxy
    readonly property var previousImageMenuAction: previousImageManagedAction.menuProxy
    readonly property var nextImageMenuAction: nextImageManagedAction.menuProxy
    readonly property var goToPageMenuAction: goToPageManagedAction.menuProxy
    readonly property var firstImageMenuAction: firstImageManagedAction.menuProxy
    readonly property var lastImageMenuAction: lastImageManagedAction.menuProxy
    readonly property var zoomMenuAction: zoomManagedAction.menuProxy
    readonly property var fitMenuAction: fitManagedAction.menuProxy
    readonly property var fitHeightMenuAction: fitHeightManagedAction.menuProxy
    readonly property var fitWidthMenuAction: fitWidthManagedAction.menuProxy
    readonly property var zoom50PercentMenuAction: zoom50PercentManagedAction.menuProxy
    readonly property var zoom100PercentMenuAction: zoom100PercentManagedAction.menuProxy
    readonly property var zoom200PercentMenuAction: zoom200PercentManagedAction.menuProxy
    readonly property var rotateClockwiseMenuAction: rotateClockwiseManagedAction.menuProxy
    readonly property var rotateCounterclockwiseMenuAction: rotateCounterclockwiseManagedAction.menuProxy
    readonly property var flipHorizontallyMenuAction: flipHorizontallyManagedAction.menuProxy
    readonly property var flipVerticallyMenuAction: flipVerticallyManagedAction.menuProxy
    readonly property var twoPageModeMenuAction: twoPageModeManagedAction.menuProxy
    readonly property var rightToLeftReadingMenuAction: rightToLeftReadingManagedAction.menuProxy
    readonly property var infoPanelMenuAction: infoPanelManagedAction.menuProxy
    readonly property var thumbnailPanelMenuAction: thumbnailPanelManagedAction.menuProxy
    readonly property var zoomInMenuAction: zoomInManagedAction.menuProxy
    readonly property var zoomOutMenuAction: zoomOutManagedAction.menuProxy
    readonly property var fullscreenMenuAction: fullscreenManagedAction.menuProxy
    readonly property var shortcutHelpMenuAction: shortcutHelpManagedAction.menuProxy
    readonly property var configureShortcutsMenuAction: configureShortcutsManagedAction.menuProxy
    readonly property var showMenubarMenuAction: showMenubarManagedAction.menuProxy
    readonly property var quitMenuAction: quitManagedAction.menuProxy
    readonly property bool imageMode: root.documentSession.documentKind === KiriDocumentSession.Image
    readonly property bool collectionMode: root.documentSession.activeImageOpenedCollectionScopeActive
    readonly property bool mediaMode: root.imageMode || root.videoMode
    readonly property var applicationMenuNavigationActions: navigationPresentationOrder.applicationMenuNavigationActions
    readonly property var goSubmenuPageActions: root.imageMode || root.videoMode ? [navigationPresentationOrder.leadingImageMenuAction, navigationPresentationOrder.trailingImageMenuAction, goToPageManagedAction.menuProxy, firstImageManagedAction.menuProxy, lastImageManagedAction.menuProxy] : []
    readonly property var goSubmenuArchiveActions: root.imageMode || root.collectionMode ? root.applicationMenuNavigationActions : []
    readonly property var applicationMenuDocumentActions: {
        const actions = [];
        if (root.goSubmenuAction.actions.length > 0) {
            actions.push(root.goSubmenuAction);
        }
        if (root.imageMode) {
            actions.push(root.transformSubmenuAction);
        }
        if (root.imageMode || root.collectionMode) {
            actions.push(twoPageModeManagedAction.menuProxy, rightToLeftReadingManagedAction.menuProxy);
        }
        return actions.length > 0 ? [applicationMenuNavigationSeparator].concat(actions) : [];
    }
    readonly property var applicationMenuViewActions: (root.imageMode ? [zoomManagedAction.menuProxy] : []).concat([infoPanelManagedAction.menuProxy, thumbnailPanelManagedAction.menuProxy, fullscreenManagedAction.menuProxy])
    readonly property var applicationMenuActions: [openManagedAction.menuProxy, openWithManagedAction.menuProxy, applicationMenuFileSeparator, moveToTrashManagedAction.menuProxy, deleteFileManagedAction.menuProxy].concat(root.applicationMenuDocumentActions, [applicationMenuViewSeparator], root.applicationMenuViewActions, [applicationMenuSettingsSeparator, showMenubarManagedAction.menuProxy, configureShortcutsManagedAction.menuProxy, applicationMenuHelpSeparator, shortcutHelpManagedAction.menuProxy, applicationMenuQuitSeparator, quitManagedAction.menuProxy])
    readonly property var contextMenuActions: [openManagedAction.menuProxy, openWithManagedAction.menuProxy, contextMenuNavigationSeparator, navigationPresentationOrder.leadingImageMenuAction, navigationPresentationOrder.trailingImageMenuAction, firstImageManagedAction.menuProxy, lastImageManagedAction.menuProxy, contextMenuImageSeparator, zoomSubmenuAction, fitSubmenuAction, transformSubmenuAction, contextMenuViewSeparator, infoPanelManagedAction.menuProxy, thumbnailPanelManagedAction.menuProxy, fullscreenManagedAction.menuProxy]

    component SubmenuAction: Kirigami.Action {
        readonly property bool submenu: true
        property var actions: []

        displayHint: Kirigami.DisplayHint.AlwaysHide
    }

    readonly property SubmenuAction goSubmenuAction: SubmenuAction {
        actions: root.goSubmenuPageActions.concat(root.goSubmenuPageActions.length > 0 && root.goSubmenuArchiveActions.length > 0 ? [root.goSubmenuArchiveSeparator] : [], root.goSubmenuArchiveActions)
        text: KI18n.i18nc("@title:menu", "&Go")
    }

    readonly property SubmenuAction transformSubmenuAction: SubmenuAction {
        actions: [rotateClockwiseManagedAction.menuProxy, rotateCounterclockwiseManagedAction.menuProxy, flipHorizontallyManagedAction.menuProxy, flipVerticallyManagedAction.menuProxy]
        text: KI18n.i18nc("@title:menu", "Rotate &and Flip")
    }

    readonly property SubmenuAction zoomSubmenuAction: SubmenuAction {
        actions: [zoomInManagedAction.menuProxy, zoomOutManagedAction.menuProxy, zoom50PercentManagedAction.menuProxy, zoom100PercentManagedAction.menuProxy, zoom200PercentManagedAction.menuProxy]
        text: KI18n.i18nc("@title:menu", "&Zoom")
    }

    readonly property SubmenuAction fitSubmenuAction: SubmenuAction {
        actions: [fitManagedAction.menuProxy, fitHeightManagedAction.menuProxy, fitWidthManagedAction.menuProxy]
        text: KI18n.i18nc("@title:menu", "Fi&t")
    }

    NavigationPresentationOrder {
        id: navigationPresentationOrder

        actions: root
        projectionProvider: root.application
    }

    property Kirigami.Action applicationMenuFileSeparator: Kirigami.Action {
        displayHint: Kirigami.DisplayHint.AlwaysHide
        separator: true
    }

    property Kirigami.Action applicationMenuViewSeparator: Kirigami.Action {
        displayHint: Kirigami.DisplayHint.AlwaysHide
        separator: true
    }

    property Kirigami.Action applicationMenuNavigationSeparator: Kirigami.Action {
        displayHint: Kirigami.DisplayHint.AlwaysHide
        separator: true
    }

    property Kirigami.Action goSubmenuArchiveSeparator: Kirigami.Action {
        displayHint: Kirigami.DisplayHint.AlwaysHide
        separator: true
    }

    property Kirigami.Action applicationMenuSettingsSeparator: Kirigami.Action {
        displayHint: Kirigami.DisplayHint.AlwaysHide
        separator: true
    }

    property Kirigami.Action applicationMenuHelpSeparator: Kirigami.Action {
        displayHint: Kirigami.DisplayHint.AlwaysHide
        separator: true
    }

    property Kirigami.Action applicationMenuQuitSeparator: Kirigami.Action {
        displayHint: Kirigami.DisplayHint.AlwaysHide
        separator: true
    }

    property Kirigami.Action contextMenuNavigationSeparator: Kirigami.Action {
        displayHint: Kirigami.DisplayHint.AlwaysHide
        separator: true
    }

    property Kirigami.Action contextMenuImageSeparator: Kirigami.Action {
        displayHint: Kirigami.DisplayHint.AlwaysHide
        separator: true
    }

    property Kirigami.Action contextMenuViewSeparator: Kirigami.Action {
        displayHint: Kirigami.DisplayHint.AlwaysHide
        separator: true
    }

    ManagedAction {
        id: openManagedAction

        actionId: KiriViewApplication.FileOpenAction
        application: root.application
        displayHint: Kirigami.DisplayHint.AlwaysHide
    }

    ManagedAction {
        id: openWithManagedAction

        actionId: KiriViewApplication.FileOpenWithAction
        application: root.application
        displayHint: Kirigami.DisplayHint.AlwaysHide
    }

    ManagedAction {
        id: moveToTrashManagedAction

        actionId: KiriViewApplication.FileMoveToTrashAction
        application: root.application
        displayHint: Kirigami.DisplayHint.AlwaysHide
    }

    ManagedAction {
        id: deleteFileManagedAction

        actionId: KiriViewApplication.FileDeleteAction
        application: root.application
        displayHint: Kirigami.DisplayHint.AlwaysHide
    }

    ManagedAction {
        id: previousContainerManagedAction

        actionId: KiriViewApplication.GoPreviousArchiveAction
        application: root.application
        displayHint: Kirigami.DisplayHint.AlwaysHide
        menuIconName: navigationPresentationOrder.menuIconNameForId(actionId)
    }

    ManagedAction {
        id: nextContainerManagedAction

        actionId: KiriViewApplication.GoNextArchiveAction
        application: root.application
        displayHint: Kirigami.DisplayHint.AlwaysHide
        menuIconName: navigationPresentationOrder.menuIconNameForId(actionId)
    }

    ManagedAction {
        id: previousImageManagedAction

        actionId: KiriViewApplication.GoPreviousImageAction
        application: root.application
        menuIconName: navigationPresentationOrder.menuIconNameForId(actionId)
    }

    ManagedAction {
        id: nextImageManagedAction

        actionId: KiriViewApplication.GoNextImageAction
        application: root.application
        menuIconName: navigationPresentationOrder.menuIconNameForId(actionId)
    }

    ManagedAction {
        id: goToPageManagedAction

        actionId: KiriViewApplication.GoToPageAction
        application: root.application
    }

    ManagedAction {
        id: firstImageManagedAction

        actionId: KiriViewApplication.GoFirstImageAction
        application: root.application
        menuIconName: navigationPresentationOrder.menuIconNameForId(actionId)
    }

    ManagedAction {
        id: lastImageManagedAction

        actionId: KiriViewApplication.GoLastImageAction
        application: root.application
        menuIconName: navigationPresentationOrder.menuIconNameForId(actionId)
    }

    ManagedAction {
        id: zoomManagedAction

        actionId: KiriViewApplication.ViewZoomAction
        application: root.application
    }

    ManagedAction {
        id: fitManagedAction

        actionId: KiriViewApplication.ViewFitAction
        application: root.application
    }

    ManagedAction {
        id: fitHeightManagedAction

        actionId: KiriViewApplication.ViewFitHeightAction
        application: root.application
    }

    ManagedAction {
        id: fitWidthManagedAction

        actionId: KiriViewApplication.ViewFitWidthAction
        application: root.application
    }

    ManagedAction {
        id: zoom50PercentManagedAction

        actionId: KiriViewApplication.ViewZoom50PercentAction
        application: root.application
    }

    ManagedAction {
        id: zoom100PercentManagedAction

        actionId: KiriViewApplication.ViewZoom100PercentAction
        application: root.application
    }

    ManagedAction {
        id: zoom200PercentManagedAction

        actionId: KiriViewApplication.ViewZoom200PercentAction
        application: root.application
    }

    ManagedAction {
        id: rotateClockwiseManagedAction

        actionId: KiriViewApplication.ViewRotateClockwiseAction
        application: root.application
        displayHint: Kirigami.DisplayHint.AlwaysHide
    }

    ManagedAction {
        id: rotateCounterclockwiseManagedAction

        actionId: KiriViewApplication.ViewRotateCounterclockwiseAction
        application: root.application
        displayHint: Kirigami.DisplayHint.AlwaysHide
    }

    ManagedAction {
        id: flipHorizontallyManagedAction

        actionId: KiriViewApplication.ViewFlipHorizontallyAction
        application: root.application
        displayHint: Kirigami.DisplayHint.AlwaysHide
    }

    ManagedAction {
        id: flipVerticallyManagedAction

        actionId: KiriViewApplication.ViewFlipVerticallyAction
        application: root.application
        displayHint: Kirigami.DisplayHint.AlwaysHide
    }

    ManagedAction {
        id: twoPageModeManagedAction

        actionId: KiriViewApplication.ViewToggleTwoPageModeAction
        application: root.application
        displayHint: Kirigami.DisplayHint.KeepVisible
    }

    ManagedAction {
        id: rightToLeftReadingManagedAction

        actionId: KiriViewApplication.ViewToggleRightToLeftReadingAction
        application: root.application
        displayHint: Kirigami.DisplayHint.KeepVisible
    }

    ManagedAction {
        id: infoPanelManagedAction

        actionId: KiriViewApplication.ViewToggleInfoPanelAction
        application: root.application
    }

    ManagedAction {
        id: thumbnailPanelManagedAction

        actionId: KiriViewApplication.ViewToggleThumbnailPanelAction
        application: root.application
    }

    ManagedAction {
        id: zoomInManagedAction

        actionId: KiriViewApplication.ViewZoomInAction
        application: root.application
    }

    ManagedAction {
        id: zoomOutManagedAction

        actionId: KiriViewApplication.ViewZoomOutAction
        application: root.application
    }

    ManagedAction {
        id: scanForwardManagedAction

        actionId: KiriViewApplication.ViewScanForwardAction
        application: root.application
    }

    ManagedAction {
        id: scanBackwardManagedAction

        actionId: KiriViewApplication.ViewScanBackwardAction
        application: root.application
    }

    ManagedAction {
        id: videoPlaybackManagedAction

        actionId: KiriViewApplication.ViewToggleVideoPlaybackAction
        application: root.application
    }

    ManagedAction {
        id: fullscreenManagedAction

        actionId: KiriViewApplication.WindowFullscreenAction
        application: root.application
        displayHint: Kirigami.DisplayHint.AlwaysHide
    }

    ManagedAction {
        id: shortcutHelpManagedAction

        actionId: KiriViewApplication.HelpShortcutsAction
        application: root.application
        displayHint: Kirigami.DisplayHint.AlwaysHide
    }

    ManagedAction {
        id: configureShortcutsManagedAction

        actionId: KiriViewApplication.OptionsConfigureKeybindingAction
        application: root.application
        displayHint: Kirigami.DisplayHint.AlwaysHide
    }

    ManagedAction {
        id: showMenubarManagedAction

        actionId: KiriViewApplication.OptionsShowMenubarAction
        application: root.application
        displayHint: Kirigami.DisplayHint.AlwaysHide
    }

    ManagedAction {
        id: quitManagedAction

        actionId: KiriViewApplication.FileQuitAction
        application: root.application
        displayHint: Kirigami.DisplayHint.AlwaysHide
    }
}
