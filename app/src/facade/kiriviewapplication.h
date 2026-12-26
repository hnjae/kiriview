// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_KIRIVIEWAPPLICATION_H
#define KIRIVIEW_KIRIVIEWAPPLICATION_H

#include "application/applicationtypes.h"
#include "application/navigationboundarycorrelation.h"

#include <AbstractKirigamiApplication>
#include <QAbstractListModel>
#include <QAction>
#include <QKeySequence>
#include <QList>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>
#include <memory>

namespace kiriview::ApplicationActions {
class ApplicationActionSourceAttachment;
class KiriViewApplicationActionHost;
class KiriViewApplicationCommandPortSource;
class ApplicationActionRuntime;
class ApplicationShortcutRuntime;
}

class KiriDocumentSession;
class KiriWindowShell;

class KiriViewApplication : public AbstractKirigamiApplication
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(MenuPresentation menuPresentation READ menuPresentation WRITE setMenuPresentation
            NOTIFY menuPresentationChanged)
    Q_PROPERTY(int shortcutRevision READ shortcutRevision NOTIFY shortcutRevisionChanged)
    Q_PROPERTY(int actionStateRevision READ actionStateRevision NOTIFY actionStateRevisionChanged)
    Q_PROPERTY(QAbstractListModel* shortcutHelpModel READ shortcutHelpModel CONSTANT)
    Q_PROPERTY(
        QAbstractListModel* shortcutConfigurationModel READ shortcutConfigurationModel CONSTANT)

public:
    enum MenuPresentation : int {
        HamburgerMenu = 0,
        MenuBar = 1,
    };
    Q_ENUM(MenuPresentation)

    enum ImageToolbarPresentationPhase : int {
        ImageToolbarPresentationUnavailable = 0,
        ImageToolbarPresentationCurrent,
        ImageToolbarPresentationRetainedPrevious,
    };
    Q_ENUM(ImageToolbarPresentationPhase)

    enum ActionId : int {
        FileOpenAction = 0,
        FileOpenWithAction,
        FileMoveToTrashAction,
        FileDeleteAction,
        GoPreviousArchiveAction,
        GoNextArchiveAction,
        GoPreviousImageAction,
        GoNextImageAction,
        GoToPageAction,
        GoFirstImageAction,
        GoLastImageAction,
        ViewZoomAction,
        ViewZoomInAction,
        ViewZoomOutAction,
        ViewZoom50PercentAction,
        ViewZoom100PercentAction,
        ViewZoom200PercentAction,
        ViewFitAction,
        ViewFitHeightAction,
        ViewFitWidthAction,
        ViewRotateClockwiseAction,
        ViewRotateCounterclockwiseAction,
        ViewFlipHorizontallyAction,
        ViewFlipVerticallyAction,
        ViewToggleTwoPageModeAction,
        ViewToggleRightToLeftReadingAction,
        ViewToggleSolidBackgroundAction,
        ViewToggleInfoPanelAction,
        ViewToggleThumbnailPanelAction,
        ViewGoToContentStartAction,
        ViewGoToContentEndAction,
        ViewScanForwardAction,
        ViewScanBackwardAction,
        ViewToggleVideoPlaybackAction,
        WindowFullscreenAction,
        HelpShortcutsAction,
        OptionsConfigureKeybindingAction,
        OptionsShowMenubarAction,
        OpenApplicationMenuAction,
        FileQuitAction,
        ActionCount,
    };
    Q_ENUM(ActionId)

    enum ShortcutScope : int {
        ProgramWideShortcutScope = 0,
        ViewerLocalShortcutScope,
    };
    Q_ENUM(ShortcutScope)

    enum NavigationPresentationSlot : int {
        LeadingImageActionSlot = 0,
        TrailingImageActionSlot,
        LeadingImageMenuActionSlot,
        TrailingImageMenuActionSlot,
        FirstImageMenuActionSlot,
        LastImageMenuActionSlot,
        LeadingArchiveMenuActionSlot,
        TrailingArchiveMenuActionSlot,
        NavigationPresentationSlotCount,
    };
    Q_ENUM(NavigationPresentationSlot)

    explicit KiriViewApplication(QObject* parent = nullptr);
    ~KiriViewApplication() override;
    Q_DISABLE_COPY_MOVE(KiriViewApplication)

    [[nodiscard]] MenuPresentation menuPresentation() const;
    void setMenuPresentation(MenuPresentation presentation);
    [[nodiscard]] int shortcutRevision() const;
    [[nodiscard]] int actionStateRevision() const;
    [[nodiscard]] QAbstractListModel* shortcutHelpModel() const;
    [[nodiscard]] QAbstractListModel* shortcutConfigurationModel() const;

    static kiriview::ApplicationActions::MenuPresentation domainMenuPresentation(
        KiriViewApplication::MenuPresentation presentation);
    static KiriViewApplication::MenuPresentation facadeMenuPresentation(
        kiriview::ApplicationActions::MenuPresentation presentation);
    static kiriview::ApplicationActions::ActionId domainActionId(
        KiriViewApplication::ActionId actionId);
    static KiriViewApplication::ActionId facadeActionId(
        kiriview::ApplicationActions::ActionId actionId);

    Q_INVOKABLE QAction* actionForId(KiriViewApplication::ActionId actionId);
    Q_INVOKABLE [[nodiscard]] QList<QKeySequence> programWideShortcutsForId(
        KiriViewApplication::ActionId actionId) const;
    Q_INVOKABLE [[nodiscard]] QList<QKeySequence> viewerLocalShortcutsForId(
        KiriViewApplication::ActionId actionId) const;
    Q_INVOKABLE bool setProgramWideShortcutsForId(
        KiriViewApplication::ActionId actionId, const QList<QKeySequence>& shortcuts);
    Q_INVOKABLE bool setViewerLocalShortcutsForId(
        KiriViewApplication::ActionId actionId, const QList<QKeySequence>& shortcuts);
    Q_INVOKABLE bool setShortcutTextsForId(KiriViewApplication::ActionId actionId,
        KiriViewApplication::ShortcutScope scope, const QStringList& portableTexts);
    Q_INVOKABLE [[nodiscard]] QStringList shortcutConflictTexts(
        KiriViewApplication::ActionId actionId, KiriViewApplication::ShortcutScope scope,
        const QStringList& portableTexts) const;
    Q_INVOKABLE [[nodiscard]] QStringList shortcutErrorTexts(
        KiriViewApplication::ShortcutScope scope, const QStringList& portableTexts) const;
    Q_INVOKABLE [[nodiscard]] QStringList defaultShortcutTexts(
        KiriViewApplication::ActionId actionId, KiriViewApplication::ShortcutScope scope) const;
    Q_INVOKABLE [[nodiscard]] QString recordedShortcutText(int key, int modifiers) const;
    Q_INVOKABLE [[nodiscard]] QString menuShortcutTextForId(
        KiriViewApplication::ActionId actionId) const;
    Q_INVOKABLE [[nodiscard]] bool actionPlacementEnabled(
        KiriViewApplication::ActionId actionId) const;
    Q_INVOKABLE [[nodiscard]] QString actionMenuTextForId(
        KiriViewApplication::ActionId actionId) const;
    Q_INVOKABLE [[nodiscard]] QString actionToolbarTextForId(
        KiriViewApplication::ActionId actionId) const;
    Q_INVOKABLE [[nodiscard]] QString actionToolbarTooltipTextForId(
        KiriViewApplication::ActionId actionId) const;
    Q_INVOKABLE [[nodiscard]] KiriViewApplication::ImageToolbarPresentationPhase
    imageToolbarPresentationPhase() const;
    Q_INVOKABLE [[nodiscard]] bool imageToolbarCollectionControlsVisible() const;
    Q_INVOKABLE [[nodiscard]] bool imageToolbarActionAppearanceEnabled(
        KiriViewApplication::ActionId actionId) const;
    Q_INVOKABLE [[nodiscard]] bool imageToolbarActionAppearanceChecked(
        KiriViewApplication::ActionId actionId) const;
    Q_INVOKABLE [[nodiscard]] bool imageToolbarActionInteractionEnabled(
        KiriViewApplication::ActionId actionId) const;
    Q_INVOKABLE [[nodiscard]] KiriViewApplication::ActionId
    imageToolbarPresentedFitActionId() const;
    Q_INVOKABLE [[nodiscard]] bool imageToolbarZoomAppearanceEnabled() const;
    Q_INVOKABLE [[nodiscard]] bool imageToolbarZoomInteractionEnabled() const;
    Q_INVOKABLE [[nodiscard]] bool imageToolbarZoomPercentAvailable() const;
    Q_INVOKABLE [[nodiscard]] bool imageToolbarZoomPercentKnown() const;
    Q_INVOKABLE [[nodiscard]] bool imageToolbarZoomPercentEditable() const;
    Q_INVOKABLE [[nodiscard]] qreal imageToolbarZoomPercent() const;
    Q_INVOKABLE [[nodiscard]] int imageToolbarZoomMinimumManualPercent() const;
    Q_INVOKABLE [[nodiscard]] int imageToolbarZoomMaximumManualPercent() const;
    Q_INVOKABLE [[nodiscard]] KiriViewApplication::ActionId navigationPresentationActionId(
        KiriViewApplication::NavigationPresentationSlot slot) const;
    Q_INVOKABLE [[nodiscard]] KiriViewApplication::ActionId navigationPresentationIconActionId(
        KiriViewApplication::NavigationPresentationSlot slot) const;
    Q_INVOKABLE [[nodiscard]] QVariantList navigationApplicationMenuActionIds() const;
    void setDocumentSession(QObject* session);
    void setWindowShell(QObject* shell);
    Q_INVOKABLE void updateActionUiGateSnapshot(const QVariantMap& gates);
    void setShortcutHost(QObject* host);

Q_SIGNALS:
    void menuPresentationChanged();
    void shortcutRevisionChanged();
    void actionStateRevisionChanged();
    void openDialogRequested();
    void openApplicationMenuRequested();
    void shortcutHelpRequested();
    void shortcutConfigurationRequested();
    void cancelToolbarTextInputEditingRequested();
    void focusPageNumberInputRequested();
    void focusZoomInputRequested();
    void closeInfoPanelRequested();
    void toggleInfoPanelRequested();
    void toggleThumbnailPanelRequested();
    void imageBoundaryReached(const QString& message,
        kiriview::NavigationBoundaryCorrelation correlation, KiriDocumentSession* originSession);
    void unsupportedVideoActionTriggered(KiriViewApplication::ActionId actionId);
    void unsupportedImageActionTriggered(KiriViewApplication::ActionId actionId);

protected:
    void setupActions() override;

private:
    friend class kiriview::ApplicationActions::KiriViewApplicationActionHost;
    friend class kiriview::ApplicationActions::KiriViewApplicationCommandPortSource;

    KirigamiActionCollection* applicationMainActionCollection();
    QAction* inheritedApplicationAction(const QString& actionName);
    void readApplicationActionSettings();

    std::unique_ptr<kiriview::ApplicationActions::KiriViewApplicationActionHost> m_actionHost;
    std::unique_ptr<kiriview::ApplicationActions::KiriViewApplicationCommandPortSource>
        m_commandPortSource;
    std::unique_ptr<kiriview::ApplicationActions::ApplicationActionRuntime> m_actionRuntime;
    std::unique_ptr<kiriview::ApplicationActions::ApplicationActionSourceAttachment>
        m_actionSourceAttachment;
    QPointer<KiriDocumentSession> m_documentSession;
    QPointer<KiriWindowShell> m_windowShell;
};

#endif
