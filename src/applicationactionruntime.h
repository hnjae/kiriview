// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_APPLICATIONACTIONRUNTIME_H
#define KIRIVIEW_APPLICATIONACTIONRUNTIME_H

#include "applicationactionregistry.h"
#include "kiriviewapplication.h"

#include <KStandardActions>
#include <QAbstractListModel>
#include <QAction>
#include <QKeySequence>
#include <QList>
#include <QString>
#include <memory>

namespace KiriView::ApplicationActions {
struct ActionDefinition;
class ApplicationShortcutRuntime;

class ApplicationActionRuntime final
{
public:
    explicit ApplicationActionRuntime(KiriViewApplication &application);
    ~ApplicationActionRuntime();

    KiriViewApplication::MenuPresentation menuPresentation() const;
    void setMenuPresentation(KiriViewApplication::MenuPresentation presentation);
    int shortcutRevision() const;
    QAbstractListModel *shortcutHelpModel() const;

    QAction *action(const QString &actionName);
    QAction *actionForId(KiriViewApplication::ActionId actionId);
    QString actionName(KiriViewApplication::ActionId actionId) const;
    QList<QKeySequence> shortcuts(const QString &actionName) const;
    QList<QKeySequence> shortcutsForId(KiriViewApplication::ActionId actionId) const;
    QList<QKeySequence> shortcutsWithCommandModifier(const QString &actionName) const;
    QList<QKeySequence> shortcutsWithCommandModifierForId(
        KiriViewApplication::ActionId actionId) const;
    QList<QKeySequence> shortcutsWithoutCommandModifier(const QString &actionName) const;
    QList<QKeySequence> shortcutsWithoutCommandModifierForId(
        KiriViewApplication::ActionId actionId) const;
    QList<QKeySequence> shortcutAliases(const QString &actionName) const;
    QList<QKeySequence> shortcutAliasesForId(KiriViewApplication::ActionId actionId) const;
    QString shortcutText(const QString &actionName) const;
    QString shortcutTextForId(KiriViewApplication::ActionId actionId) const;
    QKeySequence menuShortcut(const QString &actionName) const;
    QKeySequence menuShortcutForId(KiriViewApplication::ActionId actionId) const;
    QString menuShortcutText(const QString &actionName) const;
    QString menuShortcutTextForId(KiriViewApplication::ActionId actionId) const;

    void setupActions();

private:
    QAction *addRegisteredAction(const QString &name, const QString &text, const QString &iconName,
        const QList<QKeySequence> &defaultShortcuts = {});
    QAction *addStandardAction(KStandardActions::StandardAction actionType, const QString &name,
        const QString &text, const QList<QKeySequence> &defaultShortcuts);
    QAction *finishRegisteredAction(QAction *registeredAction, const QString &text,
        const QList<QKeySequence> &defaultShortcuts);
    void handleActionChanged(QAction *changedAction);
    void updateShowMenuBarAction();

    KiriViewApplication &m_application;
    ApplicationActionRegistry m_actionRegistry;
    QAction *m_showMenuBarAction = nullptr;
    std::unique_ptr<ApplicationShortcutRuntime> m_shortcutRuntime;
};
}

#endif
