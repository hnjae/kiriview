// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "facade/kiridocumentsession.h"
#include "facade/kiriimagedocument.h"
#include "facade/kiriimageviewportsurface.h"
#include "facade/kirimediainformation.h"
#include "facade/kirivideodocument.h"
#include "facade/kiriviewapplication.h"
#include "facade/menuaccesskeyrouter.h"
#include "facade/siblingfocusorder.h"
#include "localization/localization.h"

#include "qml_component_test_support.h"

#include <KLocalizedQmlContext>
#include <KZip>
#include <QBuffer>
#include <QCoreApplication>
#include <QDir>
#include <QImage>
#include <QObject>
#include <QPoint>
#include <QPointF>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <QVariant>
#include <QVariantMap>
#include <QtQml/qqml.h>
#include <memory>

class TestToolBarApplicationMenu : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init();
    void buttonClickTogglesMenu();
    void outsideClickClosesMenu();
    void openApplicationMenuOnlyOpens();
    void mnemonicRoutingStillTriggersMenuAction();
    void toolbarReadingControlsUseTextButtons();
    void toolbarReadingControlMnemonicsTriggerActions();
    void replacementFallbackRetainsNonInteractiveToolbarPresentation();
    void fitMenuButtonClickOnlyOpensMenu();
    void fitMenuButtonMenuSelectionUpdatesRuntimeSelection();
    void fitMenuButtonRejectedSelectionKeepsRuntimeSelection();
    void fitMenuButtonKeepsLastFitSelectionAfterManualZoom();
    void fitMenuButtonCollapsesLabelWhenConstrained();
    void responsiveDelegateTransitionReleasesZoomFocus();
    void constrainedToolbarZoomFocusSurfacesEditableInput();
    void openToolbarPopupCountsAsInteraction_data();
    void openToolbarPopupCountsAsInteraction();
    void unusableApplicationMenuButtonMappingLeavesDiagnosticWarning();
    void toolbarActionOrderKeepsReadingDirectionBesideSpread();
    void emptyToolbarHidesReadingControls();
    void directImageToolbarHidesReadingControls();
    void videoToolbarHidesReadingControlsAndDisablesImageControls();
    void playableOpenedCollectionVideoKeepsProjectedCollectionChecks();
    void playableVideoZoomUsesProjectedReadOnlyPresentation();
    void playableVideoUnknownZoomUsesProjectedReadOnlyPresentation();
    void unsupportedOpenedCollectionVideoUsesProjectedUnavailablePresentation();
    void comicArchiveToolbarShowsEnabledReadingControls();
    void generalArchiveToolbarShowsDisabledReadingControls();
    void directoryCollectionToolbarShowsDisabledReadingControls();
    void pageNavigationButtonsUseSemanticActionsForReadingDirection();
    void menubarGoMenuOrderFollowsReadingDirection();
    void menubarGoMenuIconsFollowReadingDirection();
    void imageMenubarPlacesZoomBeforeIncrementActions();
    void imageMenubarPlacesFlipActionsAfterRotation();
    void collectionVideoMenubarKeepsCollectionCommands();
    void imageActionsApplicationMenuArchiveOrderFollowsReadingDirection();
};

namespace {
struct ToolBarMenuFixture
{
    std::unique_ptr<QQuickView> view;
    std::unique_ptr<QTemporaryDir> temporaryDirectory;
    QObject* root = nullptr;
    QString errorString;

    bool isValid() const { return view != nullptr && root != nullptr; }
};

void addEnvironmentImportPaths(QQmlEngine& engine)
{
    const QString paths = qEnvironmentVariable("NIXPKGS_QML_SEARCH_PATHS");
    for (const QString& path : paths.split(QLatin1Char(':'), Qt::SkipEmptyParts)) {
        engine.addImportPath(path);
    }
}

void registerKiriViewQmlTypes()
{
    static bool registered = false;
    if (registered) {
        return;
    }

    kiriview::initializeLocalization();
    qmlRegisterType<KiriViewApplication>("org.hnjae.kiriview", 1, 0, "KiriViewApplication");
    qmlRegisterType<KiriDocumentSession>("org.hnjae.kiriview", 1, 0, "KiriDocumentSession");
    qmlRegisterType<KiriImageDocument>("org.hnjae.kiriview", 1, 0, "KiriImageDocument");
    qmlRegisterType<KiriImageViewportSurface>(
        "org.hnjae.kiriview", 1, 0, "KiriImageViewportSurface");
    qmlRegisterUncreatableType<KiriMediaInformation>("org.hnjae.kiriview", 1, 0,
        "KiriMediaInformation", "KiriMediaInformation is owned by KiriDocumentSession");
    qmlRegisterType<KiriVideoDocument>("org.hnjae.kiriview", 1, 0, "KiriVideoDocument");
    qmlRegisterType<MenuAccessKeyRouter>("org.hnjae.kiriview", 1, 0, "MenuAccessKeyRouter");
    qmlRegisterType<SiblingFocusOrder>("org.hnjae.kiriview", 1, 0, "SiblingFocusOrder");
    registered = true;
}

QString qmlSourceImport()
{
    const QString qmlPath = QDir(QStringLiteral(KIRIVIEW_TEST_SOURCE_DIR))
                                .absoluteFilePath(QStringLiteral("../../src/qml"));
    return QUrl::fromLocalFile(qmlPath).toString();
}

bool writeTestPng(const QString& path)
{
    QImage image(QSize(2, 2), QImage::Format_RGBA8888);
    image.fill(Qt::red);
    return image.save(path, "PNG");
}

std::unique_ptr<QTemporaryDir> createImageDirectory(QString* sourcePath, QString* errorString)
{
    auto directory = std::make_unique<QTemporaryDir>();
    if (!directory->isValid()) {
        *errorString = QStringLiteral("temporary image directory was not created");
        return nullptr;
    }

    for (int index = 1; index <= 3; ++index) {
        const QString path
            = directory->filePath(QStringLiteral("%1.png").arg(index, 2, 10, QLatin1Char('0')));
        if (!writeTestPng(path)) {
            *errorString = QStringLiteral("failed to write test image %1").arg(path);
            return nullptr;
        }
    }

    *sourcePath = directory->filePath(QStringLiteral("02.png"));
    return directory;
}

std::unique_ptr<QTemporaryDir> createDirectoryCollection(QString* sourcePath, QString* errorString)
{
    auto directory = std::make_unique<QTemporaryDir>();
    if (!directory->isValid()) {
        *errorString = QStringLiteral("temporary directory collection was not created");
        return nullptr;
    }

    for (int index = 1; index <= 3; ++index) {
        const QString path
            = directory->filePath(QStringLiteral("%1.png").arg(index, 2, 10, QLatin1Char('0')));
        if (!writeTestPng(path)) {
            *errorString = QStringLiteral("failed to write test image %1").arg(path);
            return nullptr;
        }
    }

    *sourcePath = directory->path();
    return directory;
}

std::unique_ptr<QTemporaryDir> createZipArchive(QString* sourcePath, QString* errorString)
{
    auto directory = std::make_unique<QTemporaryDir>();
    if (!directory->isValid()) {
        *errorString = QStringLiteral("temporary archive directory was not created");
        return nullptr;
    }

    QImage image(QSize(2, 2), QImage::Format_RGBA8888);
    image.fill(Qt::green);
    QByteArray imageData;
    QBuffer imageBuffer(&imageData);
    if (!imageBuffer.open(QIODevice::WriteOnly) || !image.save(&imageBuffer, "PNG")) {
        *errorString = QStringLiteral("failed to encode test archive image");
        return nullptr;
    }

    const QString archivePath = directory->filePath(QStringLiteral("book.zip"));
    KZip archive(archivePath);
    if (!archive.open(QIODevice::WriteOnly)) {
        *errorString = QStringLiteral("failed to open test archive for writing");
        return nullptr;
    }
    if (!archive.writeFile(QStringLiteral("01.png"), imageData)) {
        *errorString = QStringLiteral("failed to write test archive entry");
        return nullptr;
    }
    archive.close();

    *sourcePath = archivePath;
    return directory;
}

std::unique_ptr<QTemporaryDir> createComicBookArchive(QString* sourcePath, QString* errorString)
{
    auto directory = std::make_unique<QTemporaryDir>();
    if (!directory->isValid()) {
        *errorString = QStringLiteral("temporary archive directory was not created");
        return nullptr;
    }

    QImage image(QSize(2, 2), QImage::Format_RGBA8888);
    image.fill(Qt::blue);
    QByteArray imageData;
    QBuffer imageBuffer(&imageData);
    if (!imageBuffer.open(QIODevice::WriteOnly) || !image.save(&imageBuffer, "PNG")) {
        *errorString = QStringLiteral("failed to encode test archive image");
        return nullptr;
    }

    const QString archivePath = directory->filePath(QStringLiteral("book.cbz"));
    KZip archive(archivePath);
    if (!archive.open(QIODevice::WriteOnly)) {
        *errorString = QStringLiteral("failed to open test archive for writing");
        return nullptr;
    }
    if (!archive.writeFile(QStringLiteral("01.png"), imageData)) {
        *errorString = QStringLiteral("failed to write test archive entry");
        return nullptr;
    }
    archive.close();

    *sourcePath = archivePath;
    return directory;
}

QString fixtureQml(const QString& sourceUrl = QString(), bool navigationActionsEnabled = false,
    const QString& readingControlsVisibleExpression = QStringLiteral("true"),
    const QString& readingControlsEnabledExpression = QStringLiteral("true"))
{
    return QStringLiteral(R"(
import QtQuick
import QtQuick.Controls as Controls
import org.hnjae.kiriview
import "%1" as KiriViewQml
import org.kde.kirigami as Kirigami

Item {
    id: root

    width: 720
    height: 420

    property int openTriggerCount: 0
    property int previousTriggerCount: 0
    property int nextTriggerCount: 0
    property int rightToLeftTriggerCount: 0
    property int twoPageTriggerCount: 0
    property int fitTriggerCount: 0
    property int fitHeightTriggerCount: 0
    property int fitWidthTriggerCount: 0
    property int textInputFocusReturnCount: 0
    property bool navigationActionsEnabled: %3
    property alias rightToLeftPresentationActive: navigationPresentationProvider.rightToLeftReadingActive
    property bool imageControlsReady: true
    property bool imagePresentationRetained: false
    property bool loadingFeedbackVisible: false
    property bool retainedFitEnabled: false
    property int retainedFitActionId: KiriViewApplication.ViewFitAction
    property bool retainedRightToLeftChecked: false
    property bool retainedRightToLeftEnabled: false
    property bool retainedTwoPageChecked: false
    property bool retainedTwoPageEnabled: false
    property bool retainedZoomEditable: false
    property int retainedZoomMaximumManualPercent: 0
    property int retainedZoomMinimumManualPercent: 0
    property bool retainedZoomPercentAvailable: false
    property bool retainedZoomPercentKnown: false
    property real retainedZoomPercent: 0
    property bool playableVideoZoomKnown: true
    property bool unsupportedOpenedCollectionVideo: false
    property bool videoMode: false
    readonly property bool readingControlsVisible: %4

    function documentReady() {
        return sessionImageDocument.status === KiriImageDocument.Ready;
    }

    function imageZoomPercent() {
        return sessionImageDocument.zoomPercent;
    }

    function toolbarTextInputFocused() {
        return toolbar.textInputFocused();
    }

    function toolbarInteractionActive() {
        return toolbar.interactionActive;
    }

    function focusToolbarZoomInput() {
        return toolbar.focusZoomInput();
    }

    function applicationMenuButton() {
        return toolbar.applicationMenuButtonAnchor;
    }

    function applicationMenuButtonCenter() {
        const button = applicationMenuButton();
        if (!button || button.width <= 0 || button.height <= 0) {
            return Qt.point(-1, -1);
        }

        return button.mapToItem(root, button.width / 2, button.height / 2);
    }

    function applicationMenuOpen() {
        return toolbar.applicationMenuOpen();
    }

    function hasApplicationMenuButton() {
        return applicationMenuButton() !== null;
    }

    function openApplicationMenu() {
        return toolbar.openApplicationMenu();
    }

    function unusableThrowingApplicationMenuButton() {
        const button = throwingApplicationMenuButtonComponent.createObject(toolbar);
        const usable = toolbar.applicationMenuButtonUsable(button);
        button.destroy();
        return usable;
    }

    function outsideClickPoint() {
        return Qt.point(root.width / 2, root.height - 12);
    }

    function sanitizedText(text) {
        return String(text).replace(/&/g, "");
    }

    function toolbarControlTexts() {
        return toolbar.toolbarControls.map(action => sanitizedText(action.text));
    }

    function toolbarControlEnabledStates() {
        return toolbar.toolbarControls.map(action => action.presentationEnabled ?? action.enabled);
    }

    function toolbarControlInteractionEnabledStates() {
        return toolbar.toolbarControls.map(action => action.enabled);
    }

    function toolbarDisplayInteractionEnabledStates() {
        return [
            toolbarItemByObjectName("rightToLeftToolbarButton").interactionEnabled,
            toolbarItemByObjectName("twoPageToolbarButton").interactionEnabled,
            toolbarItemByObjectName("fitModeMenuButton").interactionEnabled,
            toolbarItemByObjectName("imageZoomControls").interactionEnabled
        ];
    }

    function sourceImageControlEnabledStates() {
        return [
            rightToLeftReadingKirigamiAction.enabled,
            twoPageModeKirigamiAction.enabled,
            fitKirigamiAction.enabled
        ];
    }

    function sourceReadingControlCheckedStates() {
        return [
            rightToLeftReadingKirigamiAction.checked,
            twoPageModeKirigamiAction.checked
        ];
    }

    function toolbarReadingControlCheckedStates() {
        return [
            toolbar.rightToLeftToolbarAction.presentationChecked,
            toolbar.twoPageToolbarAction.presentationChecked
        ];
    }

    function toolbarZoomPresentationState() {
        return {
            appearanceEnabled: toolbar.zoomLevelAction.presentationEnabled,
            interactionEnabled: toolbar.zoomLevelAction.enabled,
            available: toolbar.presentedZoomPercentAvailable,
            known: toolbar.presentedZoomPercentKnown,
            editable: toolbar.presentedZoomEditable,
            percent: toolbar.presentedZoomPercent
        };
    }

    function prepareCheckedImageControlPresentation() {
        rightToLeftReadingKirigamiAction.checked = true;
        twoPageModeKirigamiAction.checked = true;
    }

    function showPlayableOpenedCollectionVideo() {
        playableVideoZoomKnown = true;
        unsupportedOpenedCollectionVideo = false;
        prepareCheckedImageControlPresentation();
        videoMode = true;
    }

    function showPlayableOpenedCollectionVideoWithUnknownZoom() {
        showPlayableOpenedCollectionVideo();
        playableVideoZoomKnown = false;
    }

    function showUnsupportedOpenedCollectionVideo() {
        videoMode = false;
        imagePresentationRetained = false;
        prepareCheckedImageControlPresentation();
        unsupportedOpenedCollectionVideo = true;
        imageControlsReady = false;
    }

    function beginImageReplacementFallback() {
        retainedRightToLeftChecked = rightToLeftReadingKirigamiAction.checked;
        retainedRightToLeftEnabled = rightToLeftReadingKirigamiAction.enabled;
        retainedTwoPageChecked = twoPageModeKirigamiAction.checked;
        retainedTwoPageEnabled = twoPageModeKirigamiAction.enabled;
        retainedFitActionId = toolbar.fitModeActionId(sessionImageDocument.fitModeSelection);
        retainedFitEnabled = toolbar.fitModeAction(sessionImageDocument.fitModeSelection).enabled;
        retainedZoomEditable = toolbar.zoomEditable;
        retainedZoomMaximumManualPercent = toolbar.maximumManualZoomPercent;
        retainedZoomMinimumManualPercent = toolbar.minimumManualZoomPercent;
        retainedZoomPercentAvailable = toolbar.zoomPercentAvailable;
        retainedZoomPercentKnown = toolbar.zoomPercentKnown;
        retainedZoomPercent = toolbar.zoomPercent;
        imagePresentationRetained = true;
        imageControlsReady = false;
        rightToLeftReadingKirigamiAction.checked = false;
        twoPageModeKirigamiAction.checked = false;
    }

    function showImageReplacementLoadingFeedback() {
        loadingFeedbackVisible = true;
    }

    function finishImageReplacement() {
        sessionImageDocument.requestFitMode(KiriImageDocument.FitWidth);
        sessionImageDocument.requestManualZoomPercent(150);
        imageControlsReady = true;
        imagePresentationRetained = false;
        loadingFeedbackVisible = false;
    }

    function toolbarItemByObjectName(objectName) {
        function visit(item) {
            if (!item) {
                return null;
            }
            if (item.objectName === objectName) {
                return item;
            }
            const children = item.children ?? [];
            for (let index = 0; index < children.length; ++index) {
                const found = visit(children[index]);
                if (found !== null) {
                    return found;
                }
            }
            return null;
        }
        return visit(toolbar);
    }

    function toolbarButtonForAction(action) {
        let fallback = null;
        function visit(item) {
            if (!item) {
                return null;
            }
            const representsAction = ("action" in item && item.action === action)
                || ("representedAction" in item && item.representedAction === action);
            if (representsAction) {
                if (item.visible && item.width > 0 && item.height > 0) {
                    return item;
                }
                fallback = fallback ?? item;
            }
            const children = item.children ?? [];
            for (let index = 0; index < children.length; ++index) {
                const found = visit(children[index]);
                if (found !== null) {
                    return found;
                }
            }
            return null;
        }
        return visit(toolbar) ?? fallback;
    }

    function toolbarButtonStateForAction(action) {
        const button = toolbarButtonForAction(action);
        return {
            found: button !== null,
            iconName: button !== null ? ("icon" in button ? button.icon.name : (button.iconName ?? "")) : "",
            iconOnly: button !== null && button.display === Controls.AbstractButton.IconOnly,
            label: button !== null ? sanitizedText(button.text) : "",
            text: button !== null ? button.text : "",
            textBesideIcon: button !== null && button.display === Controls.AbstractButton.TextBesideIcon,
            tooltip: button !== null ? (button.tooltip ?? action.tooltip) : action.tooltip,
            visible: button !== null && button.visible && button.width > 0 && button.height > 0,
        };
    }

    function rightToLeftToolbarButtonState() {
        return toolbarButtonStateForAction(toolbar.rightToLeftToolbarAction);
    }

    function twoPageToolbarButtonState() {
        return toolbarButtonStateForAction(toolbar.twoPageToolbarAction);
    }

    function fitToolbarButtonState() {
        return toolbarButtonStateForAction(toolbar.fitMenuAction);
    }

    function fitModeSelection() {
        return sessionImageDocument.fitModeSelection;
    }

    function toolbarPresentedFitModeSelection() {
        return toolbar.presentedFitModeSelection;
    }

    function triggerToolbarFitWidth() {
        toolbar.triggerFitMode(KiriImageDocument.FitWidth);
    }

    function triggerToolbarZoomIncrease() {
        toolbarItemByObjectName("zoomSpinBox").increase();
    }

    function setImageFitWidth() {
        sessionImageDocument.requestFitMode(KiriImageDocument.FitWidth);
    }

    function setImageManualZoom() {
        sessionImageDocument.requestManualZoomPercent(125);
    }

    function setToolbarWidth(width) {
        root.width = width;
        toolbar.width = width;
    }

    function resetNavigationTriggerCounts() {
        previousTriggerCount = 0;
        nextTriggerCount = 0;
    }

    Component {
        id: throwingApplicationMenuButtonComponent

        QtObject {
            property bool visible: true
            property real width: 16
            property real height: 16

            function mapToItem() {
                throw new Error("synthetic application menu button mapping failure");
            }
        }
    }

    QtObject {
        id: navigationPresentationProvider

        property bool rightToLeftReadingActive: false
        property int actionStateRevision: (rightToLeftReadingActive ? 1 : 0) + (root.imageControlsReady ? 2 : 0) + (root.imagePresentationRetained ? 4 : 0) + (root.loadingFeedbackVisible ? 8 : 0) + (root.videoMode ? 16 : 0) + (root.unsupportedOpenedCollectionVideo ? 32 : 0) + (root.playableVideoZoomKnown ? 64 : 0)

        function actionForId(actionId) {
            switch (actionId) {
            case KiriViewApplication.ViewToggleRightToLeftReadingAction:
                return rightToLeftReadingKirigamiAction;
            case KiriViewApplication.ViewToggleTwoPageModeAction:
                return twoPageModeKirigamiAction;
            case KiriViewApplication.ViewFitHeightAction:
                return fitHeightKirigamiAction;
            case KiriViewApplication.ViewFitWidthAction:
                return fitWidthKirigamiAction;
            case KiriViewApplication.ViewFitAction:
                return fitKirigamiAction;
            default:
                return null;
            }
        }

        function imageToolbarPresentationPhase() {
            if (root.videoMode || root.unsupportedOpenedCollectionVideo) {
                return KiriViewApplication.ImageToolbarPresentationUnavailable;
            }
            if (root.imageControlsReady) {
                return KiriViewApplication.ImageToolbarPresentationCurrent;
            }
            return root.imagePresentationRetained ? KiriViewApplication.ImageToolbarPresentationRetainedPrevious : KiriViewApplication.ImageToolbarPresentationUnavailable;
        }

        function imageToolbarCollectionControlsVisible() {
            return root.readingControlsVisible;
        }

        function imageToolbarActionAppearanceEnabled(actionId) {
            if (root.imagePresentationRetained) {
                if (actionId === KiriViewApplication.ViewToggleRightToLeftReadingAction) {
                    return root.retainedRightToLeftEnabled;
                }
                if (actionId === KiriViewApplication.ViewToggleTwoPageModeAction) {
                    return root.retainedTwoPageEnabled;
                }
                return root.retainedFitEnabled;
            }
            return actionForId(actionId)?.enabled ?? false;
        }

        function imageToolbarActionAppearanceChecked(actionId) {
            if (root.imagePresentationRetained) {
                if (actionId === KiriViewApplication.ViewToggleRightToLeftReadingAction) {
                    return root.retainedRightToLeftChecked;
                }
                if (actionId === KiriViewApplication.ViewToggleTwoPageModeAction) {
                    return root.retainedTwoPageChecked;
                }
                return actionId === root.retainedFitActionId;
            }
            return actionForId(actionId)?.checked ?? false;
        }

        function imageToolbarActionInteractionEnabled(actionId) {
            if (root.imagePresentationRetained) {
                return false;
            }
            if ((root.videoMode || root.unsupportedOpenedCollectionVideo)
                    && actionId !== KiriViewApplication.ViewToggleRightToLeftReadingAction
                    && actionId !== KiriViewApplication.ViewToggleTwoPageModeAction) {
                return false;
            }
            return actionForId(actionId)?.enabled ?? false;
        }

        function imageToolbarPresentedFitActionId() {
            if (root.imagePresentationRetained) {
                return root.retainedFitActionId;
            }
            return toolbar.fitModeActionId(root.sessionImageDocument.fitModeSelection);
        }

        function imageToolbarZoomAppearanceEnabled() {
            if (root.videoMode) {
                return true;
            }
            if (root.unsupportedOpenedCollectionVideo) {
                return false;
            }
            return root.imagePresentationRetained ? root.retainedZoomEditable : toolbar.zoomEditable;
        }

        function imageToolbarZoomInteractionEnabled() {
            if (root.videoMode || root.unsupportedOpenedCollectionVideo) {
                return false;
            }
            return toolbar.zoomEditable;
        }

        function imageToolbarZoomPercentAvailable() {
            if (root.videoMode) {
                return true;
            }
            if (root.unsupportedOpenedCollectionVideo) {
                return false;
            }
            return root.imagePresentationRetained ? root.retainedZoomPercentAvailable : toolbar.zoomPercentAvailable;
        }

        function imageToolbarZoomPercentKnown() {
            if (root.videoMode) {
                return root.playableVideoZoomKnown;
            }
            if (root.unsupportedOpenedCollectionVideo) {
                return false;
            }
            return root.imagePresentationRetained ? root.retainedZoomPercentKnown : toolbar.zoomPercentKnown;
        }

        function imageToolbarZoomPercentEditable() {
            if (root.videoMode || root.unsupportedOpenedCollectionVideo) {
                return false;
            }
            return root.imagePresentationRetained ? root.retainedZoomEditable : toolbar.zoomEditable;
        }

        function imageToolbarZoomPercent() {
            if (root.videoMode) {
                return root.playableVideoZoomKnown ? 71 : 0;
            }
            if (root.unsupportedOpenedCollectionVideo) {
                return 0;
            }
            return root.imagePresentationRetained ? root.retainedZoomPercent : toolbar.zoomPercent;
        }

        function imageToolbarZoomMinimumManualPercent() {
            if (root.videoMode || root.unsupportedOpenedCollectionVideo) {
                return 0;
            }
            return root.imagePresentationRetained ? root.retainedZoomMinimumManualPercent : toolbar.minimumManualZoomPercent;
        }

        function imageToolbarZoomMaximumManualPercent() {
            if (root.videoMode || root.unsupportedOpenedCollectionVideo) {
                return 0;
            }
            return root.imagePresentationRetained ? root.retainedZoomMaximumManualPercent : toolbar.maximumManualZoomPercent;
        }

        function navigationPresentationActionId(slot) {
            switch (slot) {
            case KiriViewApplication.LeadingImageActionSlot:
            case KiriViewApplication.LeadingImageMenuActionSlot:
                return rightToLeftReadingActive ? KiriViewApplication.GoNextImageAction : KiriViewApplication.GoPreviousImageAction;
            case KiriViewApplication.TrailingImageActionSlot:
            case KiriViewApplication.TrailingImageMenuActionSlot:
                return rightToLeftReadingActive ? KiriViewApplication.GoPreviousImageAction : KiriViewApplication.GoNextImageAction;
            case KiriViewApplication.FirstImageMenuActionSlot:
                return KiriViewApplication.GoFirstImageAction;
            case KiriViewApplication.LastImageMenuActionSlot:
                return KiriViewApplication.GoLastImageAction;
            case KiriViewApplication.LeadingArchiveMenuActionSlot:
                return rightToLeftReadingActive ? KiriViewApplication.GoNextArchiveAction : KiriViewApplication.GoPreviousArchiveAction;
            case KiriViewApplication.TrailingArchiveMenuActionSlot:
                return rightToLeftReadingActive ? KiriViewApplication.GoPreviousArchiveAction : KiriViewApplication.GoNextArchiveAction;
            default:
                return KiriViewApplication.ActionCount;
            }
        }

        function navigationPresentationIconActionId(slot) {
            switch (slot) {
            case KiriViewApplication.LeadingImageActionSlot:
            case KiriViewApplication.LeadingImageMenuActionSlot:
                return KiriViewApplication.GoPreviousImageAction;
            case KiriViewApplication.TrailingImageActionSlot:
            case KiriViewApplication.TrailingImageMenuActionSlot:
                return KiriViewApplication.GoNextImageAction;
            case KiriViewApplication.LeadingArchiveMenuActionSlot:
                return KiriViewApplication.GoPreviousArchiveAction;
            case KiriViewApplication.TrailingArchiveMenuActionSlot:
                return KiriViewApplication.GoNextArchiveAction;
            case KiriViewApplication.FirstImageMenuActionSlot:
                return rightToLeftReadingActive ? KiriViewApplication.GoLastImageAction : KiriViewApplication.GoFirstImageAction;
            case KiriViewApplication.LastImageMenuActionSlot:
                return rightToLeftReadingActive ? KiriViewApplication.GoFirstImageAction : KiriViewApplication.GoLastImageAction;
            default:
                return KiriViewApplication.ActionCount;
            }
        }

        function navigationApplicationMenuActionIds() {
            return rightToLeftReadingActive
                ? [KiriViewApplication.GoNextArchiveAction, KiriViewApplication.GoPreviousArchiveAction]
                : [KiriViewApplication.GoPreviousArchiveAction, KiriViewApplication.GoNextArchiveAction];
        }
    }

    readonly property KiriImageDocument sessionImageDocument: documentSession.imageDocument

    KiriDocumentSession {
        id: documentSession
        sourceUrl: "%2"
    }

    KiriImageViewportSurface {
        anchors.fill: parent
        document: root.sessionImageDocument
    }

    Kirigami.Action {
        id: previousImageKirigamiAction

        enabled: root.navigationActionsEnabled
        icon.name: "go-previous-symbolic"
        text: "Previous Image"

        onTriggered: root.previousTriggerCount += 1
    }

    Kirigami.Action {
        id: nextImageKirigamiAction

        enabled: root.navigationActionsEnabled
        icon.name: "go-next-symbolic"
        text: "Next Image"

        onTriggered: root.nextTriggerCount += 1
    }

    Kirigami.Action {
        id: twoPageModeKirigamiAction

        checkable: true
        enabled: %5
        icon.name: "view-split-left-right-symbolic"
        text: "Two-Page &Spread"
        tooltip: "Two-Page Spread"

        onTriggered: root.twoPageTriggerCount += 1
    }

    Kirigami.Action {
        id: rightToLeftReadingKirigamiAction

        checkable: true
        enabled: %5
        icon.name: "format-text-direction-rtl-symbolic"
        text: "&Right-to-Left"
        tooltip: "Right-to-Left Reading"

        onTriggered: root.rightToLeftTriggerCount += 1
    }

    Kirigami.Action {
        id: fitKirigamiAction

        enabled: !root.videoMode && root.imageControlsReady
        icon.name: "zoom-fit-best-symbolic"
        text: "Fit"

        onTriggered: {
            root.fitTriggerCount += 1;
            root.sessionImageDocument.requestFitMode(KiriImageDocument.Fit);
        }
    }

    Kirigami.Action {
        id: fitHeightKirigamiAction

        enabled: !root.videoMode && root.imageControlsReady
        text: "Fit Height"

        onTriggered: {
            root.fitHeightTriggerCount += 1;
            root.sessionImageDocument.requestFitMode(KiriImageDocument.FitHeight);
        }
    }

    Kirigami.Action {
        id: fitWidthKirigamiAction

        enabled: !root.videoMode && root.imageControlsReady
        text: "Fit Width"

        onTriggered: {
            root.fitWidthTriggerCount += 1;
            root.sessionImageDocument.requestFitMode(KiriImageDocument.FitWidth);
        }
    }

    Kirigami.Action {
        id: openMenuAction

        text: "&Open"

        onTriggered: root.openTriggerCount += 1
    }

    Kirigami.Action {
        id: separatorAction

        separator: true
    }

    Kirigami.Action {
        id: quitMenuAction

        text: "&Quit"
    }

    QtObject {
        id: toolbarActions

        readonly property var previousImageAction: previousImageKirigamiAction
        readonly property var nextImageAction: nextImageKirigamiAction
        readonly property var rightToLeftReadingAction: rightToLeftReadingKirigamiAction
        readonly property var twoPageModeAction: twoPageModeKirigamiAction
        readonly property var fitAction: fitKirigamiAction
        readonly property var fitHeightAction: fitHeightKirigamiAction
        readonly property var fitWidthAction: fitWidthKirigamiAction
    }

    KiriViewQml.ImageToolBar {
        id: toolbar

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        actions: toolbarActions
        activeNavigationAvailable: root.sessionImageDocument.pageCount > 0
        activeNavigationCount: root.sessionImageDocument.pageCount
        activeNavigationCurrentNumber: root.sessionImageDocument.currentPageNumber
        activeNavigationEditable: root.sessionImageDocument.pageCount > 0
        activeNavigationKnown: root.sessionImageDocument.currentPageNumber > 0 && root.sessionImageDocument.pageCount > 0
        applicationMenuActions: [openMenuAction, separatorAction, quitMenuAction]
        collectionControlsVisible: root.readingControlsVisible
        compact: true
        imageDocument: root.sessionImageDocument
        imageReady: !root.videoMode && root.imageControlsReady && root.sessionImageDocument.status === KiriImageDocument.Ready
        maximumManualZoomPercent: root.sessionImageDocument.maximumManualZoomPercent
        minimumManualZoomPercent: root.sessionImageDocument.minimumManualZoomPercent
        loadingFeedbackVisible: root.loadingFeedbackVisible
        navigationPresentationProvider: navigationPresentationProvider
        showApplicationMenuActions: true
        zoomEditable: !root.videoMode && root.imageControlsReady && root.sessionImageDocument.zoomPercentKnown
        zoomPercent: root.videoMode ? 67 : (root.unsupportedOpenedCollectionVideo ? 99 : (root.sessionImageDocument.zoomPercentKnown ? root.sessionImageDocument.zoomPercent : 0))
        zoomPercentAvailable: root.videoMode || root.unsupportedOpenedCollectionVideo || (root.imageControlsReady && root.sessionImageDocument.zoomPercentKnown)
        zoomPercentKnown: (root.videoMode || root.unsupportedOpenedCollectionVideo) ? true : (root.imageControlsReady && root.sessionImageDocument.zoomPercentKnown)
        zoomStepFactor: root.sessionImageDocument.zoomStepFactor

        onTextInputFocusReturnRequested: root.textInputFocusReturnCount += 1
    }
}
)")
        .arg(qmlSourceImport(), sourceUrl,
            navigationActionsEnabled ? QStringLiteral("true") : QStringLiteral("false"),
            readingControlsVisibleExpression, readingControlsEnabledExpression);
}

QString openedCollectionScopeFixtureQml(
    const QString& sourceUrl = QString(), bool navigationActionsEnabled = false)
{
    return fixtureQml(sourceUrl, navigationActionsEnabled,
        QStringLiteral("root.sessionImageDocument.openedCollectionScopeActive"),
        QStringLiteral("root.sessionImageDocument.rightToLeftReadingAvailable"));
}

QString menuBarFixtureQml()
{
    return QStringLiteral(R"(
import QtQuick
import org.hnjae.kiriview
import "%1" as KiriViewQml
import org.kde.kirigami as Kirigami

Item {
    id: root

    width: 720
    height: 420

    property alias rightToLeftPresentationActive: navigationPresentationProvider.rightToLeftReadingActive
    property bool collectionMode: false
    property bool imageMode: true

    function sanitizedText(text) {
        return String(text).replace(/&/g, "");
    }

    function menuActionTexts(menu) {
        const texts = [];
        for (let index = 0; index < menu.count; ++index) {
            const item = menu.itemAt(index);
            const text = item && typeof item.text === "string" ? item.text : "";
            if (text.length > 0) {
                texts.push(sanitizedText(text));
            }
        }
        return texts;
    }

    function goMenuActionTexts() {
        return menuActionTexts(menuBar.menuAt(1));
    }

    function visibleMenuActionTexts(menu) {
        const texts = [];
        for (let index = 0; index < menu.count; ++index) {
            const item = menu.itemAt(index);
            const text = item && item.visible && typeof item.text === "string" ? item.text : "";
            if (text.length > 0) {
                texts.push(sanitizedText(text));
            }
        }
        return texts;
    }

    function visibleGoMenuActionTexts() {
        return visibleMenuActionTexts(menuBar.menuAt(1));
    }

    function visibleViewMenuActionTexts() {
        return visibleMenuActionTexts(menuBar.menuAt(2));
    }

    function openGoMenu() {
        menuBar.menuAt(1).open();
    }

    function openViewMenu() {
        menuBar.menuAt(2).open();
    }

    function menuActionIconNames(menu) {
        const iconNames = [];
        for (let index = 0; index < menu.count; ++index) {
            const item = menu.itemAt(index);
            const text = item && typeof item.text === "string" ? item.text : "";
            if (text.length > 0) {
                iconNames.push(item.icon.name);
            }
        }
        return iconNames;
    }

    function goMenuActionIconNames() {
        return menuActionIconNames(menuBar.menuAt(1));
    }

    readonly property KiriImageDocument sessionImageDocument: documentSession.imageDocument

    KiriDocumentSession {
        id: documentSession
    }

    Kirigami.Action { id: stubOpenMenuAction; text: "Open" }
    Kirigami.Action { id: stubOpenWithMenuAction; text: "Open With..." }
    Kirigami.Action { id: stubMoveToTrashMenuAction; text: "Move to Trash" }
    Kirigami.Action { id: stubDeleteFileMenuAction; text: "Delete Permanently" }
    Kirigami.Action { id: stubQuitMenuAction; text: "Quit" }
    Kirigami.Action { id: stubPreviousImageMenuAction; icon.name: "go-previous"; text: "Previous" }
    Kirigami.Action { id: stubNextImageMenuAction; icon.name: "go-next"; text: "Next" }
    Kirigami.Action { id: stubGoToPageMenuAction; text: "Go to Page..." }
    Kirigami.Action { id: stubFirstImageMenuAction; icon.name: "go-first-symbolic"; text: "First Image" }
    Kirigami.Action { id: stubLastImageMenuAction; icon.name: "go-last-symbolic"; text: "Last Image" }
    Kirigami.Action { id: stubPreviousContainerMenuAction; icon.name: "go-previous-use"; text: "Previous Archive" }
    Kirigami.Action { id: stubNextContainerMenuAction; icon.name: "go-next-use"; text: "Next Archive" }
    Kirigami.Action { id: stubZoomMenuAction; text: "Zoom..." }
    Kirigami.Action { id: stubZoomInMenuAction; text: "Zoom In" }
    Kirigami.Action { id: stubZoomOutMenuAction; text: "Zoom Out" }
    Kirigami.Action { id: stubFitMenuAction; text: "Fit to Window" }
    Kirigami.Action { id: stubFitHeightMenuAction; text: "Fit Height" }
    Kirigami.Action { id: stubFitWidthMenuAction; text: "Fit Width" }
    Kirigami.Action { id: stubZoom50PercentMenuAction; text: "Zoom to 50%" }
    Kirigami.Action { id: stubZoom100PercentMenuAction; text: "Zoom to 100%" }
    Kirigami.Action { id: stubZoom200PercentMenuAction; text: "Zoom to 200%" }
    Kirigami.Action { id: stubRotateClockwiseMenuAction; text: "Rotate Clockwise" }
    Kirigami.Action { id: stubRotateCounterclockwiseMenuAction; text: "Rotate Counterclockwise" }
    Kirigami.Action { id: stubFlipHorizontallyMenuAction; text: "Flip Horizontally" }
    Kirigami.Action { id: stubFlipVerticallyMenuAction; text: "Flip Vertically" }
    Kirigami.Action { id: stubTwoPageModeMenuAction; text: "Two-Page Spread" }
    Kirigami.Action { id: stubRightToLeftReadingMenuAction; text: "Right-to-Left Reading" }
    Kirigami.Action { id: stubSolidBackgroundMenuAction; text: "Solid Color Background" }
    Kirigami.Action { id: stubFullscreenMenuAction; text: "Fullscreen" }
    Kirigami.Action { id: stubShowMenubarMenuAction; text: "Show Menubar" }
    Kirigami.Action { id: stubConfigureShortcutsMenuAction; text: "Configure Shortcuts" }
    Kirigami.Action { id: stubShortcutHelpMenuAction; text: "Keyboard Shortcuts" }

    QtObject {
        id: menuActions

        readonly property var openMenuAction: stubOpenMenuAction
        readonly property var openWithMenuAction: stubOpenWithMenuAction
        readonly property var moveToTrashMenuAction: stubMoveToTrashMenuAction
        readonly property var deleteFileMenuAction: stubDeleteFileMenuAction
        readonly property var quitMenuAction: stubQuitMenuAction
        readonly property var previousImageMenuAction: stubPreviousImageMenuAction
        readonly property var nextImageMenuAction: stubNextImageMenuAction
        readonly property var goToPageMenuAction: stubGoToPageMenuAction
        readonly property var firstImageMenuAction: stubFirstImageMenuAction
        readonly property var lastImageMenuAction: stubLastImageMenuAction
        readonly property var previousContainerMenuAction: stubPreviousContainerMenuAction
        readonly property var nextContainerMenuAction: stubNextContainerMenuAction
        readonly property var zoomMenuAction: stubZoomMenuAction
        readonly property var zoomInMenuAction: stubZoomInMenuAction
        readonly property var zoomOutMenuAction: stubZoomOutMenuAction
        readonly property var fitMenuAction: stubFitMenuAction
        readonly property var fitHeightMenuAction: stubFitHeightMenuAction
        readonly property var fitWidthMenuAction: stubFitWidthMenuAction
        readonly property var zoom50PercentMenuAction: stubZoom50PercentMenuAction
        readonly property var zoom100PercentMenuAction: stubZoom100PercentMenuAction
        readonly property var zoom200PercentMenuAction: stubZoom200PercentMenuAction
        readonly property var rotateClockwiseMenuAction: stubRotateClockwiseMenuAction
        readonly property var rotateCounterclockwiseMenuAction: stubRotateCounterclockwiseMenuAction
        readonly property var flipHorizontallyMenuAction: stubFlipHorizontallyMenuAction
        readonly property var flipVerticallyMenuAction: stubFlipVerticallyMenuAction
        readonly property var twoPageModeMenuAction: stubTwoPageModeMenuAction
        readonly property var rightToLeftReadingMenuAction: stubRightToLeftReadingMenuAction
        readonly property var solidBackgroundMenuAction: stubSolidBackgroundMenuAction
        readonly property var fullscreenMenuAction: stubFullscreenMenuAction
        readonly property var showMenubarMenuAction: stubShowMenubarMenuAction
        readonly property var configureShortcutsMenuAction: stubConfigureShortcutsMenuAction
        readonly property var shortcutHelpMenuAction: stubShortcutHelpMenuAction
    }

    QtObject {
        id: navigationPresentationProvider

        property bool rightToLeftReadingActive: false
        property int actionStateRevision: rightToLeftReadingActive ? 1 : 0

        function navigationPresentationActionId(slot) {
            switch (slot) {
            case KiriViewApplication.LeadingImageActionSlot:
            case KiriViewApplication.LeadingImageMenuActionSlot:
                return rightToLeftReadingActive ? KiriViewApplication.GoNextImageAction : KiriViewApplication.GoPreviousImageAction;
            case KiriViewApplication.TrailingImageActionSlot:
            case KiriViewApplication.TrailingImageMenuActionSlot:
                return rightToLeftReadingActive ? KiriViewApplication.GoPreviousImageAction : KiriViewApplication.GoNextImageAction;
            case KiriViewApplication.FirstImageMenuActionSlot:
                return KiriViewApplication.GoFirstImageAction;
            case KiriViewApplication.LastImageMenuActionSlot:
                return KiriViewApplication.GoLastImageAction;
            case KiriViewApplication.LeadingArchiveMenuActionSlot:
                return rightToLeftReadingActive ? KiriViewApplication.GoNextArchiveAction : KiriViewApplication.GoPreviousArchiveAction;
            case KiriViewApplication.TrailingArchiveMenuActionSlot:
                return rightToLeftReadingActive ? KiriViewApplication.GoPreviousArchiveAction : KiriViewApplication.GoNextArchiveAction;
            default:
                return KiriViewApplication.ActionCount;
            }
        }

        function navigationPresentationIconActionId(slot) {
            switch (slot) {
            case KiriViewApplication.LeadingImageActionSlot:
            case KiriViewApplication.LeadingImageMenuActionSlot:
                return KiriViewApplication.GoPreviousImageAction;
            case KiriViewApplication.TrailingImageActionSlot:
            case KiriViewApplication.TrailingImageMenuActionSlot:
                return KiriViewApplication.GoNextImageAction;
            case KiriViewApplication.FirstImageMenuActionSlot:
                return rightToLeftReadingActive ? KiriViewApplication.GoLastImageAction : KiriViewApplication.GoFirstImageAction;
            case KiriViewApplication.LastImageMenuActionSlot:
                return rightToLeftReadingActive ? KiriViewApplication.GoFirstImageAction : KiriViewApplication.GoLastImageAction;
            case KiriViewApplication.LeadingArchiveMenuActionSlot:
                return KiriViewApplication.GoPreviousArchiveAction;
            case KiriViewApplication.TrailingArchiveMenuActionSlot:
                return KiriViewApplication.GoNextArchiveAction;
            default:
                return KiriViewApplication.ActionCount;
            }
        }

        function navigationApplicationMenuActionIds() {
            return rightToLeftReadingActive
                ? [KiriViewApplication.GoNextArchiveAction, KiriViewApplication.GoPreviousArchiveAction]
                : [KiriViewApplication.GoPreviousArchiveAction, KiriViewApplication.GoNextArchiveAction];
        }
    }

    KiriViewQml.ApplicationMenuBar {
        id: menuBar

        actions: menuActions
        collectionMode: root.collectionMode
        imageMode: root.imageMode
        mediaMode: root.imageMode || root.collectionMode
        navigationPresentationProvider: navigationPresentationProvider
    }
}
)")
        .arg(qmlSourceImport());
}

QString imageActionsFixtureQml(const QString& sourceUrl)
{
    return QStringLiteral(R"(
import QtQuick
import org.hnjae.kiriview
import "%1" as KiriViewQml

Item {
    id: root

    width: 720
    height: 420

    readonly property var sessionImageDocument: documentSession.imageDocument
    property bool rightToLeftReadingEnabled: sessionImageDocument.rightToLeftReadingEnabled

    onRightToLeftReadingEnabledChanged: {
        if (sessionImageDocument.rightToLeftReadingEnabled !== rightToLeftReadingEnabled) {
            sessionImageDocument.requestToggleRightToLeftReading();
        }
    }

    function commandTexts(actions) {
        const texts = [];
        for (const action of actions) {
            if (action.submenu) {
                texts.push(...commandTexts(action.actions));
            } else if (!action.separator) {
                texts.push(String(action.text).replace(/&/g, ""));
            }
        }
        return texts;
    }

    function applicationMenuActionTexts() {
        return commandTexts(imageActions.applicationMenuActions);
    }

    function contextMenuActionTexts() {
        return commandTexts(imageActions.contextMenuActions);
    }

    function documentReady() {
        return sessionImageDocument.status === KiriImageDocument.Ready;
    }

    function rightToLeftReadingActive() {
        return documentSession.activeImageRightToLeftReadingActive;
    }

    function rightToLeftReadingAvailable() {
        return sessionImageDocument.rightToLeftReadingAvailable;
    }

    function publishActionUiState() {
        application.updateActionUiGateSnapshot({
            helpDialogOpen: false,
            textInputFocused: false,
            infoPanelVisible: false,
            solidBackgroundEnabled: false,
            thumbnailPanelVisible: false,
            fullscreen: false,
            applicationMenuShortcutEnabled: true,
            showMenubarActionEnabled: true
        });
    }

    Component.onCompleted: {
        publishActionUiState();
    }

    KiriViewApplication {
        id: application
    }

    KiriDocumentSession {
        id: documentSession

        sourceUrl: "%2"
    }

    KiriImageViewportSurface {
        anchors.fill: parent
        document: root.sessionImageDocument
    }

    KiriViewQml.ImageActions {
        id: imageActions

        application: application
        documentSession: documentSession
        imageDocument: root.sessionImageDocument
    }
}
)")
        .arg(qmlSourceImport(), sourceUrl);
}

ToolBarMenuFixture createFixtureFromQml(const QString& qml, const QUrl& componentUrl)
{
    ToolBarMenuFixture fixture;
    registerKiriViewQmlTypes();
    fixture.view = std::make_unique<QQuickView>();
    fixture.view->resize(720, 420);
    fixture.view->setResizeMode(QQuickView::SizeRootObjectToView);
    addEnvironmentImportPaths(*fixture.view->engine());
    KLocalization::setupLocalizedContext(fixture.view->engine());

    QQmlComponent component(fixture.view->engine());
    component.setData(qml.toUtf8(), componentUrl);
    if (!waitForQmlComponentReady(component)) {
        fixture.errorString = QStringLiteral("QML component did not become ready");
        return fixture;
    }
    if (component.isError()) {
        fixture.errorString = component.errorString();
        return fixture;
    }

    QObject* root = component.create();
    if (root == nullptr) {
        fixture.errorString = component.errorString();
        return fixture;
    }

    fixture.view->setContent(componentUrl, &component, root);
    KiriViewApplication* const application
        = root->findChild<KiriViewApplication*>(QString(), Qt::FindChildrenRecursively);
    KiriDocumentSession* const documentSession
        = root->findChild<KiriDocumentSession*>(QString(), Qt::FindChildrenRecursively);
    if (application != nullptr && documentSession != nullptr) {
        application->setDocumentSession(documentSession);
    }
    fixture.view->show();
    if (!QTest::qWaitForWindowExposed(fixture.view.get())) {
        fixture.errorString = QStringLiteral("test window was not exposed");
        return fixture;
    }

    fixture.root = root;
    return fixture;
}

ToolBarMenuFixture createFixture(
    const QString& sourceUrl = QString(), bool navigationActionsEnabled = false)
{
    return createFixtureFromQml(fixtureQml(sourceUrl, navigationActionsEnabled),
        QUrl(QStringLiteral("memory:test_toolbarapplicationmenu.qml")));
}

ToolBarMenuFixture createOpenedCollectionScopeFixture(
    const QString& sourceUrl = QString(), bool navigationActionsEnabled = false)
{
    return createFixtureFromQml(
        openedCollectionScopeFixtureQml(sourceUrl, navigationActionsEnabled),
        QUrl(QStringLiteral("memory:test_toolbar_opened_collection_scope.qml")));
}

ToolBarMenuFixture createMenuBarFixture()
{
    return createFixtureFromQml(
        menuBarFixtureQml(), QUrl(QStringLiteral("memory:test_applicationmenubar.qml")));
}

ToolBarMenuFixture createImageActionsFixture(const QString& sourceUrl)
{
    return createFixtureFromQml(imageActionsFixtureQml(sourceUrl),
        QUrl(QStringLiteral("memory:test_imageactions_applicationmenu.qml")));
}

QVariant invokeVariant(QObject* root, const char* method, bool* invoked = nullptr)
{
    QVariant result;
    const bool ok = QMetaObject::invokeMethod(
        root, method, Qt::DirectConnection, Q_RETURN_ARG(QVariant, result));
    if (invoked != nullptr) {
        *invoked = ok;
    }
    return result;
}

QVariantMap invokeVariantMap(QObject* root, const char* method, bool* ok = nullptr)
{
    bool invoked = false;
    const QVariant result = invokeVariant(root, method, &invoked);
    const bool converted = result.canConvert<QVariantMap>();
    if (ok != nullptr) {
        *ok = invoked && converted;
    }
    return result.toMap();
}

bool invokeBool(QObject* root, const char* method, bool* invoked = nullptr)
{
    bool ok = false;
    const QVariant result = invokeVariant(root, method, &ok);
    if (invoked != nullptr) {
        *invoked = ok;
    }
    return ok && result.toBool();
}

bool applicationMenuOpen(QObject* root) { return invokeBool(root, "applicationMenuOpen"); }

int invokeInt(QObject* root, const char* method, bool* invoked = nullptr)
{
    bool ok = false;
    const QVariant result = invokeVariant(root, method, &ok);
    if (invoked != nullptr) {
        *invoked = ok;
    }
    return ok ? result.toInt() : 0;
}

void invokeVoid(QObject* root, const char* method)
{
    QVERIFY(QMetaObject::invokeMethod(root, method, Qt::DirectConnection));
}

QStringList invokeStringList(QObject* root, const char* method, bool* ok = nullptr)
{
    bool invoked = false;
    const QVariant result = invokeVariant(root, method, &invoked);
    QStringList strings;
    if (result.canConvert<QStringList>()) {
        strings = result.toStringList();
        if (ok != nullptr) {
            *ok = invoked;
        }
        return strings;
    }

    const QVariantList values = result.toList();
    for (const QVariant& value : values) {
        strings.append(value.toString());
    }
    if (ok != nullptr) {
        *ok = invoked;
    }
    return strings;
}

QPoint invokePoint(QObject* root, const char* method, bool* ok = nullptr)
{
    bool invoked = false;
    const QVariant result = invokeVariant(root, method, &invoked);
    const bool converted = result.canConvert<QPointF>();
    if (ok != nullptr) {
        *ok = invoked && converted;
    }
    if (!invoked || !converted) {
        return QPoint(-1, -1);
    }

    return result.toPointF().toPoint();
}

QQuickItem* findQuickItem(QObject* root, const QString& objectName)
{
    const QList<QQuickItem*> matches
        = root->findChildren<QQuickItem*>(objectName, Qt::FindChildrenRecursively);
    for (QQuickItem* item : matches) {
        if (item->isVisible() && item->width() > 0 && item->height() > 0) {
            return item;
        }
    }
    return matches.isEmpty() ? nullptr : matches.constFirst();
}

QQuickItem* findActiveQuickItem(QObject* root, const QString& objectName)
{
    const QList<QQuickItem*> matches
        = root->findChildren<QQuickItem*>(objectName, Qt::FindChildrenRecursively);
    for (QQuickItem* item : matches) {
        if (item->hasActiveFocus()) {
            return item;
        }
    }
    return nullptr;
}

QPoint quickItemCenter(QObject* root, QQuickItem* item)
{
    QQuickItem* rootItem = qobject_cast<QQuickItem*>(root);
    if (rootItem == nullptr || item == nullptr || item->width() <= 0 || item->height() <= 0) {
        return QPoint(-1, -1);
    }

    return item->mapToItem(rootItem, item->width() / 2, item->height() / 2).toPoint();
}

void clickAt(QQuickView* view, const QPoint& point)
{
    QVERIFY(point.x() >= 0);
    QVERIFY(point.y() >= 0);

    QTest::mouseClick(view, Qt::LeftButton, Qt::NoModifier, point);
    QCoreApplication::processEvents();
}

void clickItem(const ToolBarMenuFixture& fixture, QQuickItem* item)
{
    clickAt(fixture.view.get(), quickItemCenter(fixture.root, item));
}

void clickApplicationMenuButton(const ToolBarMenuFixture& fixture)
{
    bool ok = false;
    const QPoint point = invokePoint(fixture.root, "applicationMenuButtonCenter", &ok);
    QVERIFY(ok);
    clickAt(fixture.view.get(), point);
}

void clickOutsideMenuParent(const ToolBarMenuFixture& fixture)
{
    bool ok = false;
    const QPoint point = invokePoint(fixture.root, "outsideClickPoint", &ok);
    QVERIFY(ok);
    clickAt(fixture.view.get(), point);
}
}

void TestToolBarApplicationMenu::init()
{
    QTest::failOnWarning(QRegularExpression(
        QStringLiteral(".*Created graphical object was not placed in the graphics scene.*")));
}

void TestToolBarApplicationMenu::buttonClickTogglesMenu()
{
    ToolBarMenuFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_VERIFY(invokeBool(fixture.root, "hasApplicationMenuButton"));

    bool ok = false;
    const QPoint buttonPoint = invokePoint(fixture.root, "applicationMenuButtonCenter", &ok);
    QVERIFY(ok);

    clickAt(fixture.view.get(), buttonPoint);
    QTRY_VERIFY(applicationMenuOpen(fixture.root));

    clickAt(fixture.view.get(), buttonPoint);
    QTRY_VERIFY(!applicationMenuOpen(fixture.root));
    drainQmlPostedEvents();
    QVERIFY(!applicationMenuOpen(fixture.root));
}

void TestToolBarApplicationMenu::outsideClickClosesMenu()
{
    ToolBarMenuFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_VERIFY(invokeBool(fixture.root, "hasApplicationMenuButton"));

    clickApplicationMenuButton(fixture);
    QTRY_VERIFY(applicationMenuOpen(fixture.root));

    clickOutsideMenuParent(fixture);
    QTRY_VERIFY(!applicationMenuOpen(fixture.root));
}

void TestToolBarApplicationMenu::openApplicationMenuOnlyOpens()
{
    ToolBarMenuFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    bool invoked = false;
    QVERIFY(invokeBool(fixture.root, "openApplicationMenu", &invoked));
    QVERIFY(invoked);
    QTRY_VERIFY(applicationMenuOpen(fixture.root));

    QVERIFY(invokeBool(fixture.root, "openApplicationMenu", &invoked));
    QVERIFY(invoked);
    drainQmlPostedEvents();
    QVERIFY(applicationMenuOpen(fixture.root));
}

void TestToolBarApplicationMenu::mnemonicRoutingStillTriggersMenuAction()
{
    ToolBarMenuFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_VERIFY(invokeBool(fixture.root, "hasApplicationMenuButton"));

    clickApplicationMenuButton(fixture);
    QTRY_VERIFY(applicationMenuOpen(fixture.root));

    QTest::keyClick(fixture.view.get(), Qt::Key_O, Qt::AltModifier);
    QCoreApplication::processEvents();

    QTRY_COMPARE(fixture.root->property("openTriggerCount").toInt(), 1);
}

void TestToolBarApplicationMenu::toolbarReadingControlsUseTextButtons()
{
    ToolBarMenuFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    bool ok = false;
    const QVariantMap rightToLeftState
        = invokeVariantMap(fixture.root, "rightToLeftToolbarButtonState", &ok);
    QVERIFY(ok);
    QVERIFY(rightToLeftState.value(QStringLiteral("found")).toBool());
    QVERIFY(rightToLeftState.value(QStringLiteral("visible")).toBool());
    QVERIFY(rightToLeftState.value(QStringLiteral("textBesideIcon")).toBool());
    QCOMPARE(rightToLeftState.value(QStringLiteral("text")).toString(),
        QStringLiteral("&Right-to-Left"));
    QCOMPARE(rightToLeftState.value(QStringLiteral("label")).toString(),
        QStringLiteral("Right-to-Left"));
    QCOMPARE(rightToLeftState.value(QStringLiteral("tooltip")).toString(),
        QStringLiteral("Right-to-Left Reading"));

    const QVariantMap twoPageState
        = invokeVariantMap(fixture.root, "twoPageToolbarButtonState", &ok);
    QVERIFY(ok);
    QVERIFY(twoPageState.value(QStringLiteral("found")).toBool());
    QVERIFY(twoPageState.value(QStringLiteral("visible")).toBool());
    QVERIFY(twoPageState.value(QStringLiteral("textBesideIcon")).toBool());
    QCOMPARE(
        twoPageState.value(QStringLiteral("text")).toString(), QStringLiteral("Two-Page &Spread"));
    QCOMPARE(
        twoPageState.value(QStringLiteral("label")).toString(), QStringLiteral("Two-Page Spread"));
    QCOMPARE(twoPageState.value(QStringLiteral("tooltip")).toString(),
        QStringLiteral("Two-Page Spread"));

    const QVariantMap fitState = invokeVariantMap(fixture.root, "fitToolbarButtonState", &ok);
    QVERIFY(ok);
    QVERIFY(fitState.value(QStringLiteral("found")).toBool());
    QVERIFY(fitState.value(QStringLiteral("visible")).toBool());
    QVERIFY(!fitState.value(QStringLiteral("iconOnly")).toBool());
    QVERIFY(fitState.value(QStringLiteral("textBesideIcon")).toBool());
    QCOMPARE(fitState.value(QStringLiteral("label")).toString(), QStringLiteral("Fit to Window"));
    QCOMPARE(
        fitState.value(QStringLiteral("tooltip")).toString(), QStringLiteral("Choose fit mode"));
}

void TestToolBarApplicationMenu::toolbarReadingControlMnemonicsTriggerActions()
{
    ToolBarMenuFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    bool ok = false;
    QTRY_VERIFY(invokeVariantMap(fixture.root, "rightToLeftToolbarButtonState", &ok)
            .value(QStringLiteral("visible"))
            .toBool());
    QVERIFY(ok);
    QTRY_VERIFY(invokeVariantMap(fixture.root, "twoPageToolbarButtonState", &ok)
            .value(QStringLiteral("visible"))
            .toBool());
    QVERIFY(ok);

    QTest::keyClick(fixture.view.get(), Qt::Key_R, Qt::AltModifier);
    QCoreApplication::processEvents();
    QTRY_COMPARE(fixture.root->property("rightToLeftTriggerCount").toInt(), 1);
    QCOMPARE(fixture.root->property("twoPageTriggerCount").toInt(), 0);

    QTest::keyClick(fixture.view.get(), Qt::Key_S, Qt::AltModifier);
    QCoreApplication::processEvents();
    QTRY_COMPARE(fixture.root->property("twoPageTriggerCount").toInt(), 1);
    QCOMPARE(fixture.root->property("rightToLeftTriggerCount").toInt(), 1);
}

void TestToolBarApplicationMenu::replacementFallbackRetainsNonInteractiveToolbarPresentation()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createComicBookArchive(&sourcePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    ToolBarMenuFixture fixture
        = createOpenedCollectionScopeFixture(QUrl::fromLocalFile(sourcePath).toString());
    fixture.temporaryDirectory = std::move(archiveDirectory);
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_VERIFY(invokeBool(fixture.root, "documentReady"));

    QQuickItem* zoomSpinBox = findQuickItem(fixture.root, QStringLiteral("zoomSpinBox"));
    QQuickItem* zoomPresentationSurface
        = findQuickItem(fixture.root, QStringLiteral("zoomPresentationSurface"));
    QQuickItem* zoomTextInput = findQuickItem(fixture.root, QStringLiteral("zoomTextInput"));
    QQuickItem* fitButton = findQuickItem(fixture.root, QStringLiteral("fitModeMenuButton"));
    QQuickItem* rightToLeftButton
        = findQuickItem(fixture.root, QStringLiteral("rightToLeftToolbarButton"));
    QQuickItem* twoPageButton = findQuickItem(fixture.root, QStringLiteral("twoPageToolbarButton"));
    QVERIFY(zoomSpinBox != nullptr);
    QVERIFY(zoomPresentationSurface != nullptr);
    QVERIFY(zoomTextInput != nullptr);
    QVERIFY(fitButton != nullptr);
    QVERIFY(rightToLeftButton != nullptr);
    QVERIFY(twoPageButton != nullptr);
    QTRY_VERIFY(zoomSpinBox->isEnabled());
    QTRY_VERIFY(zoomTextInput->property("text").toString() != QStringLiteral("    -"));
    const QString readyZoomText = zoomTextInput->property("text").toString();

    const QVariantList enabledPresentation { QVariant(true), QVariant(true), QVariant(true),
        QVariant(true) };
    const QVariantList enabledInteraction { QVariant(true), QVariant(true), QVariant(true),
        QVariant(true) };
    const QVariantList disabledInteraction { QVariant(false), QVariant(false), QVariant(false),
        QVariant(false) };
    const QVariantList checkedReadingControls { true, true };
    const QVariantList uncheckedReadingControls { false, false };
    bool invoked = false;
    QTRY_COMPARE(invokeVariant(fixture.root, "toolbarControlEnabledStates", &invoked).toList(),
        enabledPresentation);
    QVERIFY(invoked);
    QTRY_COMPARE(
        invokeVariant(fixture.root, "toolbarControlInteractionEnabledStates", &invoked).toList(),
        enabledInteraction);
    QVERIFY(invoked);
    QTRY_COMPARE(
        invokeVariant(fixture.root, "toolbarDisplayInteractionEnabledStates", &invoked).toList(),
        enabledInteraction);
    QVERIFY(invoked);
    invokeVoid(fixture.root, "prepareCheckedImageControlPresentation");
    QCoreApplication::processEvents();
    QTRY_COMPARE(
        invokeVariant(fixture.root, "toolbarReadingControlCheckedStates", &invoked).toList(),
        checkedReadingControls);
    QVERIFY(invoked);

    invokeVoid(fixture.root, "beginImageReplacementFallback");
    const QVariantList replacementSourceAvailability { true, true, false };
    QTRY_COMPARE(invokeVariant(fixture.root, "sourceImageControlEnabledStates", &invoked).toList(),
        replacementSourceAvailability);
    QVERIFY(invoked);
    QTRY_COMPARE(invokeVariant(fixture.root, "toolbarControlEnabledStates", &invoked).toList(),
        enabledPresentation);
    QVERIFY(invoked);
    QTRY_COMPARE(
        invokeVariant(fixture.root, "toolbarControlInteractionEnabledStates", &invoked).toList(),
        disabledInteraction);
    QVERIFY(invoked);
    QTRY_COMPARE(
        invokeVariant(fixture.root, "toolbarDisplayInteractionEnabledStates", &invoked).toList(),
        disabledInteraction);
    QVERIFY(invoked);
    QTRY_VERIFY(rightToLeftButton->isEnabled());
    QTRY_VERIFY(twoPageButton->isEnabled());
    QTRY_VERIFY(fitButton->isEnabled());
    QTRY_VERIFY(zoomPresentationSurface->isEnabled());
    QTRY_COMPARE(
        invokeVariant(fixture.root, "sourceReadingControlCheckedStates", &invoked).toList(),
        uncheckedReadingControls);
    QVERIFY(invoked);
    QTRY_COMPARE(
        invokeVariant(fixture.root, "toolbarReadingControlCheckedStates", &invoked).toList(),
        checkedReadingControls);
    QVERIFY(invoked);
    QTRY_VERIFY(!zoomSpinBox->isEnabled());
    QTRY_COMPARE(zoomTextInput->property("text").toString(), readyZoomText);

    clickItem(fixture, rightToLeftButton);
    clickItem(fixture, twoPageButton);
    QTest::keyClick(fixture.view.get(), Qt::Key_R, Qt::AltModifier);
    QCoreApplication::processEvents();
    QCOMPARE(fixture.root->property("rightToLeftTriggerCount").toInt(), 0);
    QCOMPARE(fixture.root->property("twoPageTriggerCount").toInt(), 0);
    QTRY_COMPARE(
        invokeVariant(fixture.root, "toolbarReadingControlCheckedStates", &invoked).toList(),
        checkedReadingControls);
    QVERIFY(invoked);
    invokeVoid(fixture.root, "triggerToolbarFitWidth");
    QCOMPARE(fixture.root->property("fitWidthTriggerCount").toInt(), 0);
    clickItem(fixture, fitButton);
    QQuickItem* fitWidthMenuItem = findQuickItem(fixture.root, QStringLiteral("fitWidthMenuItem"));
    QVERIFY(fitWidthMenuItem != nullptr);
    QVERIFY(!fitWidthMenuItem->isVisible());
    const qreal retainedZoomPercent = invokeVariant(fixture.root, "imageZoomPercent").toReal();
    invokeVoid(fixture.root, "triggerToolbarZoomIncrease");
    QCOMPARE(invokeVariant(fixture.root, "imageZoomPercent").toReal(), retainedZoomPercent);
    QCOMPARE(zoomTextInput->property("text").toString(), readyZoomText);

    invokeVoid(fixture.root, "showImageReplacementLoadingFeedback");
    const QVariantList loadingPresentation { QVariant(false), QVariant(false), QVariant(false),
        QVariant(false) };
    QTRY_COMPARE(invokeVariant(fixture.root, "toolbarControlEnabledStates", &invoked).toList(),
        loadingPresentation);
    QVERIFY(invoked);
    QTRY_COMPARE(
        invokeVariant(fixture.root, "toolbarReadingControlCheckedStates", &invoked).toList(),
        checkedReadingControls);
    QVERIFY(invoked);
    QTRY_COMPARE(
        invokeVariant(fixture.root, "toolbarControlInteractionEnabledStates", &invoked).toList(),
        disabledInteraction);
    QVERIFY(invoked);
    QTRY_VERIFY(!rightToLeftButton->isEnabled());
    QTRY_VERIFY(!twoPageButton->isEnabled());
    QTRY_VERIFY(!fitButton->isEnabled());
    QTRY_VERIFY(!zoomPresentationSurface->isEnabled());
    QTRY_VERIFY(!zoomSpinBox->isEnabled());
    QTRY_COMPARE(zoomTextInput->property("text").toString(), readyZoomText);

    invokeVoid(fixture.root, "finishImageReplacement");
    QTRY_COMPARE(invokeVariant(fixture.root, "toolbarControlEnabledStates", &invoked).toList(),
        enabledPresentation);
    QVERIFY(invoked);
    QTRY_VERIFY(zoomSpinBox->isEnabled());
    QTRY_COMPARE(
        invokeVariant(fixture.root, "toolbarControlInteractionEnabledStates", &invoked).toList(),
        enabledInteraction);
    QVERIFY(invoked);
    QTRY_COMPARE(
        invokeVariant(fixture.root, "toolbarReadingControlCheckedStates", &invoked).toList(),
        uncheckedReadingControls);
    QVERIFY(invoked);
    QTRY_COMPARE(invokeInt(fixture.root, "toolbarPresentedFitModeSelection"),
        static_cast<int>(KiriImageDocument::ZoomMode::FitWidth));
    QTRY_VERIFY(zoomTextInput->property("text").toString() != readyZoomText);
    QTRY_VERIFY(zoomTextInput->property("text").toString().contains(QStringLiteral("150")));
}

void TestToolBarApplicationMenu::fitMenuButtonClickOnlyOpensMenu()
{
    ToolBarMenuFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    QQuickItem* fitButton = findQuickItem(fixture.root, QStringLiteral("fitModeMenuButton"));
    QVERIFY2(fitButton != nullptr, "fit menu button was not created");
    QTRY_VERIFY(fitButton->isEnabled());

    clickItem(fixture, fitButton);
    QCOMPARE(fixture.root->property("fitTriggerCount").toInt(), 0);
    QCOMPARE(fixture.root->property("fitWidthTriggerCount").toInt(), 0);
    QCOMPARE(fixture.root->property("fitHeightTriggerCount").toInt(), 0);

    QQuickItem* fitWidthMenuItem = findQuickItem(fixture.root, QStringLiteral("fitWidthMenuItem"));
    QVERIFY2(fitWidthMenuItem != nullptr, "fit width menu item was not created");
    QTRY_VERIFY(fitWidthMenuItem->isVisible());
}

void TestToolBarApplicationMenu::fitMenuButtonMenuSelectionUpdatesRuntimeSelection()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory = createImageDirectory(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));

    ToolBarMenuFixture fixture
        = createOpenedCollectionScopeFixture(QUrl::fromLocalFile(sourcePath).toString());
    fixture.temporaryDirectory = std::move(imageDirectory);
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_VERIFY(invokeBool(fixture.root, "documentReady"));

    QQuickItem* fitButton = findQuickItem(fixture.root, QStringLiteral("fitModeMenuButton"));
    QVERIFY2(fitButton != nullptr, "fit menu button was not created");
    QTRY_VERIFY(fitButton->isEnabled());

    clickItem(fixture, fitButton);
    QQuickItem* fitWidthMenuItem = findQuickItem(fixture.root, QStringLiteral("fitWidthMenuItem"));
    QVERIFY2(fitWidthMenuItem != nullptr, "fit width menu item was not created");
    QTRY_VERIFY(fitWidthMenuItem->isVisible());

    clickItem(fixture, fitWidthMenuItem);
    QTRY_COMPARE(fixture.root->property("fitWidthTriggerCount").toInt(), 1);
    QTRY_COMPARE(invokeInt(fixture.root, "fitModeSelection"),
        static_cast<int>(KiriImageDocument::ZoomMode::FitWidth));

    bool ok = false;
    const QVariantMap fitState = invokeVariantMap(fixture.root, "fitToolbarButtonState", &ok);
    QVERIFY(ok);
    QCOMPARE(fitState.value(QStringLiteral("label")).toString(), QStringLiteral("Fit Width"));
    QCOMPARE(
        fitState.value(QStringLiteral("iconName")).toString(), QStringLiteral("zoom-fit-width"));
}

void TestToolBarApplicationMenu::fitMenuButtonRejectedSelectionKeepsRuntimeSelection()
{
    ToolBarMenuFixture fixture = createOpenedCollectionScopeFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QVERIFY(fixture.root->setProperty("videoMode", true));
    QCoreApplication::processEvents();

    invokeVoid(fixture.root, "triggerToolbarFitWidth");

    QCOMPARE(fixture.root->property("fitWidthTriggerCount").toInt(), 0);
    QCOMPARE(invokeInt(fixture.root, "fitModeSelection"),
        static_cast<int>(KiriImageDocument::ZoomMode::Fit));
}

void TestToolBarApplicationMenu::fitMenuButtonKeepsLastFitSelectionAfterManualZoom()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory = createImageDirectory(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));

    ToolBarMenuFixture fixture
        = createOpenedCollectionScopeFixture(QUrl::fromLocalFile(sourcePath).toString());
    fixture.temporaryDirectory = std::move(imageDirectory);
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_VERIFY(invokeBool(fixture.root, "documentReady"));

    invokeVoid(fixture.root, "setImageFitWidth");
    QTRY_COMPARE(invokeInt(fixture.root, "fitModeSelection"),
        static_cast<int>(KiriImageDocument::ZoomMode::FitWidth));

    invokeVoid(fixture.root, "setImageManualZoom");
    QCoreApplication::processEvents();

    QCOMPARE(invokeInt(fixture.root, "fitModeSelection"),
        static_cast<int>(KiriImageDocument::ZoomMode::FitWidth));
    bool ok = false;
    const QVariantMap fitState = invokeVariantMap(fixture.root, "fitToolbarButtonState", &ok);
    QVERIFY(ok);
    QCOMPARE(fitState.value(QStringLiteral("label")).toString(), QStringLiteral("Fit Width"));
}

void TestToolBarApplicationMenu::fitMenuButtonCollapsesLabelWhenConstrained()
{
    ToolBarMenuFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    bool ok = false;
    QVariantMap fitState = invokeVariantMap(fixture.root, "fitToolbarButtonState", &ok);
    QVERIFY(ok);
    QVERIFY(fitState.value(QStringLiteral("textBesideIcon")).toBool());
    QCOMPARE(fitState.value(QStringLiteral("label")).toString(), QStringLiteral("Fit to Window"));

    fixture.view->resize(360, 420);
    QCoreApplication::processEvents();

    fitState = invokeVariantMap(fixture.root, "fitToolbarButtonState", &ok);
    QVERIFY(ok);
    QVERIFY(fitState.value(QStringLiteral("iconOnly")).toBool());
    QCOMPARE(fitState.value(QStringLiteral("label")).toString(), QStringLiteral("Fit to Window"));
}

void TestToolBarApplicationMenu::responsiveDelegateTransitionReleasesZoomFocus()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory = createImageDirectory(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));
    ToolBarMenuFixture fixture
        = createOpenedCollectionScopeFixture(QUrl::fromLocalFile(sourcePath).toString());
    fixture.temporaryDirectory = std::move(imageDirectory);
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_VERIFY(invokeBool(fixture.root, "documentReady"));

    QQuickItem* zoomTextInput = findQuickItem(fixture.root, QStringLiteral("zoomTextInput"));
    QVERIFY(zoomTextInput != nullptr);
    QTRY_VERIFY(zoomTextInput->isVisible());
    QTRY_VERIFY(zoomTextInput->isEnabled());
    zoomTextInput->forceActiveFocus(Qt::TabFocusReason);
    QTRY_VERIFY(zoomTextInput->hasActiveFocus());
    QTRY_VERIFY(invokeBool(fixture.root, "toolbarTextInputFocused"));
    const int focusReturnCount = fixture.root->property("textInputFocusReturnCount").toInt();

    fixture.view->resize(160, 420);

    QTRY_VERIFY(!zoomTextInput->isVisible());
    QTRY_VERIFY(!zoomTextInput->hasActiveFocus());
    QTRY_VERIFY(!invokeBool(fixture.root, "toolbarTextInputFocused"));
    QTRY_COMPARE(fixture.root->property("textInputFocusReturnCount").toInt(), focusReturnCount + 1);
}

void TestToolBarApplicationMenu::constrainedToolbarZoomFocusSurfacesEditableInput()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory = createImageDirectory(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));
    ToolBarMenuFixture fixture
        = createOpenedCollectionScopeFixture(QUrl::fromLocalFile(sourcePath).toString());
    fixture.temporaryDirectory = std::move(imageDirectory);
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_VERIFY(invokeBool(fixture.root, "documentReady"));

    QQuickItem* inlineZoomTextInput = findQuickItem(fixture.root, QStringLiteral("zoomTextInput"));
    QVERIFY(inlineZoomTextInput != nullptr);
    QTRY_VERIFY(inlineZoomTextInput->isVisible());

    fixture.view->resize(160, 420);
    QTRY_VERIFY(!inlineZoomTextInput->isVisible());
    QVERIFY(invokeBool(fixture.root, "focusToolbarZoomInput"));

    QQuickItem* focusedZoomTextInput = nullptr;
    QTRY_VERIFY(
        (focusedZoomTextInput = findActiveQuickItem(fixture.root, QStringLiteral("zoomTextInput")))
        != nullptr);
    QCOMPARE(focusedZoomTextInput->property("selectedText").toString(),
        focusedZoomTextInput->property("text").toString());
}

void TestToolBarApplicationMenu::openToolbarPopupCountsAsInteraction_data()
{
    QTest::addColumn<QString>("buttonName");
    QTest::addColumn<int>("viewWidth");

    QTest::newRow("zoom popup") << QStringLiteral("zoomToolbarIconButton") << 240;
    QTest::newRow("overflow menu") << QStringLiteral("toolbarOverflowButton") << 160;
}

void TestToolBarApplicationMenu::openToolbarPopupCountsAsInteraction()
{
    QFETCH(QString, buttonName);
    QFETCH(int, viewWidth);

    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory = createImageDirectory(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));
    ToolBarMenuFixture fixture
        = createOpenedCollectionScopeFixture(QUrl::fromLocalFile(sourcePath).toString());
    fixture.temporaryDirectory = std::move(imageDirectory);
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_VERIFY(invokeBool(fixture.root, "documentReady"));

    fixture.view->resize(viewWidth, 420);
    QQuickItem* popupButton = nullptr;
    QTRY_VERIFY((popupButton = findQuickItem(fixture.root, buttonName)) != nullptr
        && popupButton->isVisible());
    QVERIFY(!invokeBool(fixture.root, "toolbarInteractionActive"));

    clickItem(fixture, popupButton);
    QTRY_VERIFY(invokeBool(fixture.root, "toolbarInteractionActive"));

    clickAt(fixture.view.get(), QPoint(fixture.view->width() / 2, fixture.view->height() - 10));
    QTRY_VERIFY(!invokeBool(fixture.root, "toolbarInteractionActive"));
}

void TestToolBarApplicationMenu::unusableApplicationMenuButtonMappingLeavesDiagnosticWarning()
{
    ToolBarMenuFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    QTest::ignoreMessage(QtWarningMsg,
        QRegularExpression(
            QStringLiteral(".*KiriView ImageToolBar application menu button mapping failed.*")));
    QVERIFY(!invokeBool(fixture.root, "unusableThrowingApplicationMenuButton"));
}

void TestToolBarApplicationMenu::toolbarActionOrderKeepsReadingDirectionBesideSpread()
{
    ToolBarMenuFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    bool ok = false;
    const QStringList texts = invokeStringList(fixture.root, "toolbarControlTexts", &ok);
    QVERIFY(ok);
    QCOMPARE(texts,
        QStringList({ QStringLiteral("Right-to-Left"), QStringLiteral("Two-Page Spread"),
            QStringLiteral("Fit to Window"), QStringLiteral("Zoom") }));
}

void TestToolBarApplicationMenu::emptyToolbarHidesReadingControls()
{
    ToolBarMenuFixture fixture = createOpenedCollectionScopeFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    bool ok = false;
    const QStringList texts = invokeStringList(fixture.root, "toolbarControlTexts", &ok);
    QVERIFY(ok);
    QCOMPARE(texts, QStringList({ QStringLiteral("Fit to Window"), QStringLiteral("Zoom") }));
}

void TestToolBarApplicationMenu::directImageToolbarHidesReadingControls()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory = createImageDirectory(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));

    ToolBarMenuFixture fixture
        = createOpenedCollectionScopeFixture(QUrl::fromLocalFile(sourcePath).toString());
    fixture.temporaryDirectory = std::move(imageDirectory);
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_VERIFY(invokeBool(fixture.root, "documentReady"));

    bool ok = false;
    const QStringList texts = invokeStringList(fixture.root, "toolbarControlTexts", &ok);
    QVERIFY(ok);
    QCOMPARE(texts, QStringList({ QStringLiteral("Fit to Window"), QStringLiteral("Zoom") }));
}

void TestToolBarApplicationMenu::videoToolbarHidesReadingControlsAndDisablesImageControls()
{
    ToolBarMenuFixture fixture = createOpenedCollectionScopeFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QVERIFY(fixture.root->setProperty("videoMode", true));
    QCoreApplication::processEvents();

    bool ok = false;
    const QStringList texts = invokeStringList(fixture.root, "toolbarControlTexts", &ok);
    QVERIFY(ok);
    QCOMPARE(texts, QStringList({ QStringLiteral("Fit to Window"), QStringLiteral("Zoom") }));

    bool invoked = false;
    const QVariantList appearanceEnabledStates
        = invokeVariant(fixture.root, "toolbarControlEnabledStates", &invoked).toList();
    QVERIFY(invoked);
    QCOMPARE(appearanceEnabledStates, QVariantList({ false, true }));
    QCOMPARE(
        invokeVariant(fixture.root, "toolbarControlInteractionEnabledStates", &invoked).toList(),
        QVariantList({ false, false }));
    QVERIFY(invoked);
}

void TestToolBarApplicationMenu::playableOpenedCollectionVideoKeepsProjectedCollectionChecks()
{
    ToolBarMenuFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    invokeVoid(fixture.root, "showPlayableOpenedCollectionVideo");
    QCoreApplication::processEvents();

    bool invoked = false;
    QCOMPARE(invokeStringList(fixture.root, "toolbarControlTexts", &invoked),
        QStringList({ QStringLiteral("Right-to-Left"), QStringLiteral("Two-Page Spread"),
            QStringLiteral("Fit to Window"), QStringLiteral("Zoom") }));
    QVERIFY(invoked);
    QCOMPARE(invokeVariant(fixture.root, "sourceReadingControlCheckedStates", &invoked).toList(),
        QVariantList({ true, true }));
    QVERIFY(invoked);
    QCOMPARE(invokeVariant(fixture.root, "toolbarReadingControlCheckedStates", &invoked).toList(),
        QVariantList({ true, true }));
    QVERIFY(invoked);
    QCOMPARE(
        invokeVariant(fixture.root, "toolbarControlInteractionEnabledStates", &invoked).toList(),
        QVariantList({ QVariant(true), QVariant(true), QVariant(false), QVariant(false) }));
    QVERIFY(invoked);

    QQuickItem* rightToLeftButton
        = findQuickItem(fixture.root, QStringLiteral("rightToLeftToolbarButton"));
    QQuickItem* twoPageButton = findQuickItem(fixture.root, QStringLiteral("twoPageToolbarButton"));
    QVERIFY(rightToLeftButton != nullptr);
    QVERIFY(twoPageButton != nullptr);
    clickItem(fixture, rightToLeftButton);
    clickItem(fixture, twoPageButton);
    QCOMPARE(fixture.root->property("rightToLeftTriggerCount").toInt(), 1);
    QCOMPARE(fixture.root->property("twoPageTriggerCount").toInt(), 1);
}

void TestToolBarApplicationMenu::playableVideoZoomUsesProjectedReadOnlyPresentation()
{
    ToolBarMenuFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    invokeVoid(fixture.root, "showPlayableOpenedCollectionVideo");
    QCoreApplication::processEvents();

    const QVariantMap expectedZoomPresentation {
        { QStringLiteral("appearanceEnabled"), true },
        { QStringLiteral("interactionEnabled"), false },
        { QStringLiteral("available"), true },
        { QStringLiteral("known"), true },
        { QStringLiteral("editable"), false },
        { QStringLiteral("percent"), 71.0 },
    };
    bool invoked = false;
    QCOMPARE(invokeVariantMap(fixture.root, "toolbarZoomPresentationState", &invoked),
        expectedZoomPresentation);
    QVERIFY(invoked);

    QQuickItem* zoomPresentationSurface
        = findQuickItem(fixture.root, QStringLiteral("zoomPresentationSurface"));
    QQuickItem* zoomSpinBox = findQuickItem(fixture.root, QStringLiteral("zoomSpinBox"));
    QQuickItem* zoomTextInput = findQuickItem(fixture.root, QStringLiteral("zoomTextInput"));
    QVERIFY(zoomPresentationSurface != nullptr);
    QVERIFY(zoomSpinBox != nullptr);
    QVERIFY(zoomTextInput != nullptr);
    QVERIFY(zoomPresentationSurface->isEnabled());
    QVERIFY(!zoomSpinBox->isEnabled());
    QCOMPARE(zoomTextInput->property("text").toString().trimmed(), QStringLiteral("71"));
}

void TestToolBarApplicationMenu::playableVideoUnknownZoomUsesProjectedReadOnlyPresentation()
{
    ToolBarMenuFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    invokeVoid(fixture.root, "showPlayableOpenedCollectionVideoWithUnknownZoom");
    QCoreApplication::processEvents();

    const QVariantMap expectedZoomPresentation {
        { QStringLiteral("appearanceEnabled"), true },
        { QStringLiteral("interactionEnabled"), false },
        { QStringLiteral("available"), true },
        { QStringLiteral("known"), false },
        { QStringLiteral("editable"), false },
        { QStringLiteral("percent"), 0.0 },
    };
    bool invoked = false;
    QCOMPARE(invokeVariantMap(fixture.root, "toolbarZoomPresentationState", &invoked),
        expectedZoomPresentation);
    QVERIFY(invoked);

    QQuickItem* zoomPresentationSurface
        = findQuickItem(fixture.root, QStringLiteral("zoomPresentationSurface"));
    QQuickItem* zoomSpinBox = findQuickItem(fixture.root, QStringLiteral("zoomSpinBox"));
    QQuickItem* zoomTextInput = findQuickItem(fixture.root, QStringLiteral("zoomTextInput"));
    QVERIFY(zoomPresentationSurface != nullptr);
    QVERIFY(zoomSpinBox != nullptr);
    QVERIFY(zoomTextInput != nullptr);
    QVERIFY(zoomPresentationSurface->isEnabled());
    QVERIFY(!zoomSpinBox->isEnabled());
    QCOMPARE(zoomTextInput->property("text").toString().trimmed(), QStringLiteral("?"));
}

void TestToolBarApplicationMenu::
    unsupportedOpenedCollectionVideoUsesProjectedUnavailablePresentation()
{
    ToolBarMenuFixture fixture = createFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    invokeVoid(fixture.root, "showUnsupportedOpenedCollectionVideo");
    QCoreApplication::processEvents();

    bool invoked = false;
    QCOMPARE(invokeStringList(fixture.root, "toolbarControlTexts", &invoked),
        QStringList({ QStringLiteral("Right-to-Left"), QStringLiteral("Two-Page Spread"),
            QStringLiteral("Fit to Window"), QStringLiteral("Zoom") }));
    QVERIFY(invoked);
    QCOMPARE(invokeVariant(fixture.root, "toolbarReadingControlCheckedStates", &invoked).toList(),
        QVariantList({ true, true }));
    QVERIFY(invoked);
    QCOMPARE(invokeVariant(fixture.root, "toolbarControlEnabledStates", &invoked).toList(),
        QVariantList({ QVariant(true), QVariant(true), QVariant(false), QVariant(false) }));
    QVERIFY(invoked);
    QCOMPARE(
        invokeVariant(fixture.root, "toolbarControlInteractionEnabledStates", &invoked).toList(),
        QVariantList({ QVariant(true), QVariant(true), QVariant(false), QVariant(false) }));
    QVERIFY(invoked);

    const QVariantMap expectedZoomPresentation {
        { QStringLiteral("appearanceEnabled"), false },
        { QStringLiteral("interactionEnabled"), false },
        { QStringLiteral("available"), false },
        { QStringLiteral("known"), false },
        { QStringLiteral("editable"), false },
        { QStringLiteral("percent"), 0.0 },
    };
    QCOMPARE(invokeVariantMap(fixture.root, "toolbarZoomPresentationState", &invoked),
        expectedZoomPresentation);
    QVERIFY(invoked);

    QQuickItem* zoomPresentationSurface
        = findQuickItem(fixture.root, QStringLiteral("zoomPresentationSurface"));
    QQuickItem* zoomSpinBox = findQuickItem(fixture.root, QStringLiteral("zoomSpinBox"));
    QQuickItem* zoomTextInput = findQuickItem(fixture.root, QStringLiteral("zoomTextInput"));
    QVERIFY(zoomPresentationSurface != nullptr);
    QVERIFY(zoomSpinBox != nullptr);
    QVERIFY(zoomTextInput != nullptr);
    QVERIFY(!zoomPresentationSurface->isEnabled());
    QVERIFY(!zoomSpinBox->isEnabled());
    QCOMPARE(zoomTextInput->property("text").toString().trimmed(), QStringLiteral("-"));
}

void TestToolBarApplicationMenu::comicArchiveToolbarShowsEnabledReadingControls()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createComicBookArchive(&sourcePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    ToolBarMenuFixture fixture
        = createOpenedCollectionScopeFixture(QUrl::fromLocalFile(sourcePath).toString());
    fixture.temporaryDirectory = std::move(archiveDirectory);
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_VERIFY(invokeBool(fixture.root, "documentReady"));

    bool ok = false;
    const QStringList texts = invokeStringList(fixture.root, "toolbarControlTexts", &ok);
    QVERIFY(ok);
    QCOMPARE(texts,
        QStringList({ QStringLiteral("Right-to-Left"), QStringLiteral("Two-Page Spread"),
            QStringLiteral("Fit to Window"), QStringLiteral("Zoom") }));

    bool invoked = false;
    const QVariantList enabledStates
        = invokeVariant(fixture.root, "toolbarControlEnabledStates", &invoked).toList();
    QVERIFY(invoked);
    QCOMPARE(enabledStates.size(), 4);
    QVERIFY(enabledStates.at(0).toBool());
    QVERIFY(enabledStates.at(1).toBool());
}

void TestToolBarApplicationMenu::generalArchiveToolbarShowsDisabledReadingControls()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory = createZipArchive(&sourcePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    ToolBarMenuFixture fixture
        = createOpenedCollectionScopeFixture(QUrl::fromLocalFile(sourcePath).toString());
    fixture.temporaryDirectory = std::move(archiveDirectory);
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_VERIFY(invokeBool(fixture.root, "documentReady"));

    bool ok = false;
    const QStringList texts = invokeStringList(fixture.root, "toolbarControlTexts", &ok);
    QVERIFY(ok);
    QCOMPARE(texts,
        QStringList({ QStringLiteral("Right-to-Left"), QStringLiteral("Two-Page Spread"),
            QStringLiteral("Fit to Window"), QStringLiteral("Zoom") }));

    bool invoked = false;
    const QVariantList enabledStates
        = invokeVariant(fixture.root, "toolbarControlEnabledStates", &invoked).toList();
    QVERIFY(invoked);
    QCOMPARE(enabledStates.size(), 4);
    QVERIFY(!enabledStates.at(0).toBool());
    QVERIFY(!enabledStates.at(1).toBool());
}

void TestToolBarApplicationMenu::directoryCollectionToolbarShowsDisabledReadingControls()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory
        = createDirectoryCollection(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));

    ToolBarMenuFixture fixture
        = createOpenedCollectionScopeFixture(QUrl::fromLocalFile(sourcePath).toString());
    fixture.temporaryDirectory = std::move(imageDirectory);
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_VERIFY(invokeBool(fixture.root, "documentReady"));

    bool ok = false;
    const QStringList texts = invokeStringList(fixture.root, "toolbarControlTexts", &ok);
    QVERIFY(ok);
    QCOMPARE(texts,
        QStringList({ QStringLiteral("Right-to-Left"), QStringLiteral("Two-Page Spread"),
            QStringLiteral("Fit to Window"), QStringLiteral("Zoom") }));

    bool invoked = false;
    const QVariantList enabledStates
        = invokeVariant(fixture.root, "toolbarControlEnabledStates", &invoked).toList();
    QVERIFY(invoked);
    QCOMPARE(enabledStates.size(), 4);
    QVERIFY(!enabledStates.at(0).toBool());
    QVERIFY(!enabledStates.at(1).toBool());
}

void TestToolBarApplicationMenu::pageNavigationButtonsUseSemanticActionsForReadingDirection()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> imageDirectory
        = createDirectoryCollection(&sourcePath, &errorString);
    QVERIFY2(imageDirectory != nullptr, qPrintable(errorString));

    ToolBarMenuFixture fixture
        = createOpenedCollectionScopeFixture(QUrl::fromLocalFile(sourcePath).toString(), true);
    fixture.temporaryDirectory = std::move(imageDirectory);
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_VERIFY(invokeBool(fixture.root, "documentReady"));

    QQuickItem* leftButton
        = findQuickItem(fixture.root, QStringLiteral("leftPageNavigationButton"));
    QQuickItem* rightButton
        = findQuickItem(fixture.root, QStringLiteral("rightPageNavigationButton"));
    QVERIFY2(leftButton != nullptr, "left page navigation button was not created");
    QVERIFY2(rightButton != nullptr, "right page navigation button was not created");
    QTRY_VERIFY(leftButton->isEnabled());
    QTRY_VERIFY(rightButton->isEnabled());

    QCOMPARE(leftButton->property("text").toString(), QStringLiteral("Previous Image"));
    QCOMPARE(leftButton->property("toolTipText").toString(), QStringLiteral("Previous Image"));
    QCOMPARE(rightButton->property("text").toString(), QStringLiteral("Next Image"));
    QCOMPARE(rightButton->property("toolTipText").toString(), QStringLiteral("Next Image"));

    clickItem(fixture, leftButton);
    QCOMPARE(fixture.root->property("previousTriggerCount").toInt(), 1);
    QCOMPARE(fixture.root->property("nextTriggerCount").toInt(), 0);

    clickItem(fixture, rightButton);
    QCOMPARE(fixture.root->property("previousTriggerCount").toInt(), 1);
    QCOMPARE(fixture.root->property("nextTriggerCount").toInt(), 1);

    QVERIFY(QMetaObject::invokeMethod(
        fixture.root, "resetNavigationTriggerCounts", Qt::DirectConnection));
    fixture.root->setProperty("rightToLeftPresentationActive", true);
    QCoreApplication::processEvents();

    QTRY_COMPARE(leftButton->property("text").toString(), QStringLiteral("Next Image"));
    QCOMPARE(leftButton->property("toolTipText").toString(), QStringLiteral("Next Image"));
    QTRY_COMPARE(rightButton->property("text").toString(), QStringLiteral("Previous Image"));
    QCOMPARE(rightButton->property("toolTipText").toString(), QStringLiteral("Previous Image"));

    clickItem(fixture, leftButton);
    QCOMPARE(fixture.root->property("previousTriggerCount").toInt(), 0);
    QCOMPARE(fixture.root->property("nextTriggerCount").toInt(), 1);

    clickItem(fixture, rightButton);
    QCOMPARE(fixture.root->property("previousTriggerCount").toInt(), 1);
    QCOMPARE(fixture.root->property("nextTriggerCount").toInt(), 1);
}

void TestToolBarApplicationMenu::menubarGoMenuOrderFollowsReadingDirection()
{
    ToolBarMenuFixture fixture = createMenuBarFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    const QStringList leftToRightOrder({
        QStringLiteral("Previous"),
        QStringLiteral("Next"),
        QStringLiteral("Go to Page..."),
        QStringLiteral("First Image"),
        QStringLiteral("Last Image"),
        QStringLiteral("Previous Archive"),
        QStringLiteral("Next Archive"),
    });
    const QStringList rightToLeftOrder({
        QStringLiteral("Next"),
        QStringLiteral("Previous"),
        QStringLiteral("Go to Page..."),
        QStringLiteral("First Image"),
        QStringLiteral("Last Image"),
        QStringLiteral("Next Archive"),
        QStringLiteral("Previous Archive"),
    });

    bool ok = false;
    QCOMPARE(invokeStringList(fixture.root, "goMenuActionTexts", &ok), leftToRightOrder);
    QVERIFY(ok);

    fixture.root->setProperty("rightToLeftPresentationActive", true);
    QCoreApplication::processEvents();

    QTRY_COMPARE(invokeStringList(fixture.root, "goMenuActionTexts"), rightToLeftOrder);
}

void TestToolBarApplicationMenu::menubarGoMenuIconsFollowReadingDirection()
{
    ToolBarMenuFixture fixture = createMenuBarFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    const QStringList leftToRightIcons({
        QStringLiteral("go-previous"),
        QStringLiteral("go-next"),
        QString(),
        QStringLiteral("go-first-symbolic"),
        QStringLiteral("go-last-symbolic"),
        QStringLiteral("go-previous-use"),
        QStringLiteral("go-next-use"),
    });
    const QStringList rightToLeftIcons({
        QStringLiteral("go-previous"),
        QStringLiteral("go-next"),
        QString(),
        QStringLiteral("go-last-symbolic"),
        QStringLiteral("go-first-symbolic"),
        QStringLiteral("go-previous-use"),
        QStringLiteral("go-next-use"),
    });

    bool ok = false;
    QCOMPARE(invokeStringList(fixture.root, "goMenuActionIconNames", &ok), leftToRightIcons);
    QVERIFY(ok);

    fixture.root->setProperty("rightToLeftPresentationActive", true);
    QCoreApplication::processEvents();

    QTRY_COMPARE(invokeStringList(fixture.root, "goMenuActionIconNames"), rightToLeftIcons);
}

void TestToolBarApplicationMenu::imageMenubarPlacesFlipActionsAfterRotation()
{
    ToolBarMenuFixture fixture = createMenuBarFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    invokeVoid(fixture.root, "openViewMenu");
    QCoreApplication::processEvents();

    bool ok = false;
    const QStringList actions = invokeStringList(fixture.root, "visibleViewMenuActionTexts", &ok);
    QVERIFY(ok);
    const int clockwise = actions.indexOf(QStringLiteral("Rotate Clockwise"));
    const int counterclockwise = actions.indexOf(QStringLiteral("Rotate Counterclockwise"));
    const int horizontal = actions.indexOf(QStringLiteral("Flip Horizontally"));
    const int vertical = actions.indexOf(QStringLiteral("Flip Vertically"));
    QVERIFY(clockwise >= 0);
    QCOMPARE(counterclockwise, clockwise + 1);
    QCOMPARE(horizontal, counterclockwise + 1);
    QCOMPARE(vertical, horizontal + 1);
}

void TestToolBarApplicationMenu::imageMenubarPlacesZoomBeforeIncrementActions()
{
    ToolBarMenuFixture fixture = createMenuBarFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    invokeVoid(fixture.root, "openViewMenu");
    QCoreApplication::processEvents();

    bool ok = false;
    const QStringList actions = invokeStringList(fixture.root, "visibleViewMenuActionTexts", &ok);
    QVERIFY(ok);
    const int zoom = actions.indexOf(QStringLiteral("Zoom..."));
    const int zoomIn = actions.indexOf(QStringLiteral("Zoom In"));
    const int zoomOut = actions.indexOf(QStringLiteral("Zoom Out"));
    QVERIFY(zoom >= 0);
    QCOMPARE(zoomIn, zoom + 1);
    QCOMPARE(zoomOut, zoomIn + 1);
}

void TestToolBarApplicationMenu::collectionVideoMenubarKeepsCollectionCommands()
{
    ToolBarMenuFixture fixture = createMenuBarFixture();
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));

    QVERIFY(fixture.root->setProperty("imageMode", false));
    QVERIFY(fixture.root->setProperty("collectionMode", true));
    invokeVoid(fixture.root, "openGoMenu");
    QCoreApplication::processEvents();

    bool ok = false;
    QTRY_VERIFY(invokeStringList(fixture.root, "visibleGoMenuActionTexts", &ok)
            .contains(QStringLiteral("Previous Archive")));
    QVERIFY(ok);
    QTRY_VERIFY(invokeStringList(fixture.root, "visibleGoMenuActionTexts", &ok)
            .contains(QStringLiteral("Next Archive")));
    QVERIFY(ok);

    invokeVoid(fixture.root, "openViewMenu");
    QCoreApplication::processEvents();
    QTRY_VERIFY(invokeStringList(fixture.root, "visibleViewMenuActionTexts", &ok)
            .contains(QStringLiteral("Two-Page Spread")));
    QVERIFY(ok);
    QTRY_VERIFY(invokeStringList(fixture.root, "visibleViewMenuActionTexts", &ok)
            .contains(QStringLiteral("Right-to-Left Reading")));
    QVERIFY(ok);
    const QStringList viewActions
        = invokeStringList(fixture.root, "visibleViewMenuActionTexts", &ok);
    QVERIFY(ok);
    QVERIFY(!viewActions.contains(QStringLiteral("Zoom In")));
    QVERIFY(!viewActions.contains(QStringLiteral("Rotate Clockwise")));
    QVERIFY(!viewActions.contains(QStringLiteral("Flip Horizontally")));
    QVERIFY(!viewActions.contains(QStringLiteral("Flip Vertically")));
}

void TestToolBarApplicationMenu::imageActionsApplicationMenuArchiveOrderFollowsReadingDirection()
{
    QString sourcePath;
    QString errorString;
    std::unique_ptr<QTemporaryDir> archiveDirectory
        = createComicBookArchive(&sourcePath, &errorString);
    QVERIFY2(archiveDirectory != nullptr, qPrintable(errorString));

    ToolBarMenuFixture fixture
        = createImageActionsFixture(QUrl::fromLocalFile(sourcePath).toString());
    fixture.temporaryDirectory = std::move(archiveDirectory);
    QVERIFY2(fixture.isValid(), qPrintable(fixture.errorString));
    QTRY_VERIFY(invokeBool(fixture.root, "documentReady"));
    QTRY_VERIFY(invokeBool(fixture.root, "rightToLeftReadingAvailable"));

    QStringList texts = invokeStringList(fixture.root, "applicationMenuActionTexts");
    const int previousImage = texts.indexOf(QStringLiteral("Previous"));
    const int nextImage = texts.indexOf(QStringLiteral("Next"));
    const int goToPage = texts.indexOf(QStringLiteral("Go to Page..."));
    const int firstImage = texts.indexOf(QStringLiteral("First Image"));
    QVERIFY(previousImage >= 0);
    QCOMPARE(nextImage, previousImage + 1);
    QCOMPARE(goToPage, nextImage + 1);
    QCOMPARE(firstImage, goToPage + 1);
    const int clockwise = texts.indexOf(QStringLiteral("Rotate Clockwise"));
    const int counterclockwise = texts.indexOf(QStringLiteral("Rotate Counterclockwise"));
    const int horizontal = texts.indexOf(QStringLiteral("Flip Horizontally"));
    const int vertical = texts.indexOf(QStringLiteral("Flip Vertically"));
    const int zoom = texts.indexOf(QStringLiteral("Zoom..."));
    QVERIFY(clockwise >= 0);
    QCOMPARE(counterclockwise, clockwise + 1);
    QCOMPARE(horizontal, counterclockwise + 1);
    QCOMPARE(vertical, horizontal + 1);
    QVERIFY(zoom > vertical);

    const QStringList contextTexts = invokeStringList(fixture.root, "contextMenuActionTexts");
    QVERIFY(!contextTexts.contains(QStringLiteral("Zoom...")));
    const int contextClockwise = contextTexts.indexOf(QStringLiteral("Rotate Clockwise"));
    const int contextCounterclockwise
        = contextTexts.indexOf(QStringLiteral("Rotate Counterclockwise"));
    const int contextHorizontal = contextTexts.indexOf(QStringLiteral("Flip Horizontally"));
    const int contextVertical = contextTexts.indexOf(QStringLiteral("Flip Vertically"));
    QVERIFY(contextClockwise >= 0);
    QCOMPARE(contextCounterclockwise, contextClockwise + 1);
    QCOMPARE(contextHorizontal, contextCounterclockwise + 1);
    QCOMPARE(contextVertical, contextHorizontal + 1);

    const int previousArchiveIndex = texts.indexOf(QStringLiteral("Previous Archive"));
    const int nextArchiveIndex = texts.indexOf(QStringLiteral("Next Archive"));
    QVERIFY(previousArchiveIndex >= 0);
    QVERIFY(nextArchiveIndex >= 0);
    QVERIFY(previousArchiveIndex < nextArchiveIndex);

    fixture.root->setProperty("rightToLeftReadingEnabled", true);
    QCoreApplication::processEvents();
    QTRY_VERIFY(invokeBool(fixture.root, "rightToLeftReadingActive"));

    texts = invokeStringList(fixture.root, "applicationMenuActionTexts");
    const int rtlPreviousArchiveIndex = texts.indexOf(QStringLiteral("Previous Archive"));
    const int rtlNextArchiveIndex = texts.indexOf(QStringLiteral("Next Archive"));
    QVERIFY(rtlPreviousArchiveIndex >= 0);
    QVERIFY(rtlNextArchiveIndex >= 0);
    QVERIFY(rtlNextArchiveIndex < rtlPreviousArchiveIndex);
}

QTEST_MAIN(TestToolBarApplicationMenu)

#include "tst_toolbarapplicationmenu.moc"
