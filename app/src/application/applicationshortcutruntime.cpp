// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "applicationshortcutruntime.h"

#include "imageactionavailabilitypolicy.h"
#include "keybindingcount.h"
#include "shortcuthelpmodel.h"

#include <KConfigGroup>
#include <KLocalizedString>
#include <KSharedConfig>
#include <KirigamiActionCollection>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QQuickItem>
#include <QQuickWindow>
#include <algorithm>
#include <optional>
#include <utility>

namespace {
using ActionId = kiriview::ApplicationActions::ActionId;
using kiriview::ApplicationActions::keyBindingCount;
constexpr const char* viewerLocalShortcutsGroup = "ViewerLocalShortcuts";

kiriview::ApplicationActions::ShortcutHelpCategory shortcutHelpCategory(ActionId actionId)
{
    const kiriview::ApplicationActions::ActionDefinition* definition
        = kiriview::ApplicationActions::definitionForId(actionId);
    if (definition != nullptr) {
        return definition->shortcutHelpCategory;
    }

    return kiriview::ApplicationActions::ShortcutHelpCategory::Help;
}

int shortcutHelpCategoryOrderForAction(ActionId actionId)
{
    return kiriview::ApplicationActions::shortcutHelpCategoryOrder(shortcutHelpCategory(actionId));
}

std::optional<std::size_t> actionIndex(ActionId actionId)
{
    const int index = static_cast<int>(actionId);
    if (index < 0 || !std::cmp_less(index, kiriview::ApplicationActions::actionDefinitionCount)) {
        return std::nullopt;
    }

    return static_cast<std::size_t>(index);
}

QStringList portableShortcutTexts(const QList<QKeySequence>& shortcuts)
{
    QStringList texts;
    texts.reserve(shortcuts.size());
    for (const QKeySequence& shortcut : shortcuts) {
        if (!shortcut.isEmpty()) {
            texts.push_back(shortcut.toString(QKeySequence::PortableText));
        }
    }

    return texts;
}

std::optional<QList<QKeySequence>> validatedShortcutsFromPortableTexts(const QStringList& texts)
{
    QList<QKeySequence> shortcuts;
    shortcuts.reserve(texts.size());
    for (const QString& text : texts) {
        const QString trimmedText = text.trimmed();
        if (trimmedText.isEmpty()) {
            continue;
        }
        const QKeySequence shortcut
            = QKeySequence::fromString(trimmedText, QKeySequence::PortableText);
        if (shortcut.isEmpty() || shortcut.toString(QKeySequence::PortableText).isEmpty()) {
            return std::nullopt;
        }
        for (int index = 0; index < keyBindingCount(shortcut); ++index) {
            if (shortcut[static_cast<uint>(index)].key() == Qt::Key_unknown) {
                return std::nullopt;
            }
        }
        if (!shortcuts.contains(shortcut)) {
            shortcuts.push_back(shortcut);
        }
    }

    return shortcuts;
}

std::optional<QList<QKeySequence>> admittedShortcutsFromTexts(
    kiriview::ApplicationActions::ApplicationShortcutActivationScope scope,
    const QStringList& portableTexts)
{
    using Scope = kiriview::ApplicationActions::ApplicationShortcutActivationScope;
    switch (scope) {
    case Scope::ProgramWide: {
        const std::optional<QList<QKeySequence>> shortcuts
            = validatedShortcutsFromPortableTexts(portableTexts);
        return shortcuts.has_value()
                && kiriview::ApplicationActions::sanitizeProgramWideShortcuts(*shortcuts)
                    == *shortcuts
            ? shortcuts
            : std::nullopt;
    }
    case Scope::ViewerLocal:
        return kiriview::ApplicationActions::admitViewerLocalShortcutTexts(portableTexts);
    }

    return std::nullopt;
}

QWindow* shortcutWindow(QObject* host)
{
    auto* window = qobject_cast<QWindow*>(host);
    if (window != nullptr) {
        return window;
    }

    auto* quickItem = qobject_cast<QQuickItem*>(host);
    if (quickItem != nullptr) {
        return quickItem->window();
    }

    return nullptr;
}

class ShortcutEventFilter final : public QObject
{
public:
    using Handler = std::function<bool(const QKeySequence&)>;

    ShortcutEventFilter(Handler handler, Handler overridesOtherShortcuts)
        : m_handler(std::move(handler))
        , m_overridesOtherShortcuts(std::move(overridesOtherShortcuts))
    {
    }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        Q_UNUSED(watched)

        if (event->type() != QEvent::KeyPress && event->type() != QEvent::ShortcutOverride) {
            return false;
        }

        auto* keyEvent = static_cast<QKeyEvent*>(event);
        if (keyEvent->key() == Qt::Key_unknown) {
            return false;
        }

        const Handler& handler
            = event->type() == QEvent::KeyPress ? m_handler : m_overridesOtherShortcuts;
        if (handler(QKeySequence(keyEvent->keyCombination()))) {
            keyEvent->accept();
            return true;
        }
        return false;
    }

private:
    Handler m_handler;
    Handler m_overridesOtherShortcuts;
};
}

namespace kiriview::ApplicationActions {
ApplicationShortcutRuntime::ApplicationShortcutRuntime(ApplicationActionHost& host,
    const ApplicationActionRegistry& actionRegistry, ChangeCallback changeCallback,
    TriggerCallbacks triggerCallbacks)
    : m_host(host)
    , m_actionRegistry(actionRegistry)
    , m_changeCallback(std::move(changeCallback))
    , m_triggerCallbacks(std::move(triggerCallbacks))
{
}

ApplicationShortcutRuntime::~ApplicationShortcutRuntime() { clearShortcutRouter(); }

void ApplicationShortcutRuntime::setup()
{
    loadViewerLocalShortcuts();
    sanitizeProgramWideActionShortcuts();
    m_shortcutHelpModel
        = std::make_unique<ShortcutHelpModel>([this]() { return shortcutHelpRows(); });
}

void ApplicationShortcutRuntime::handleActionChanged(QAction* changedAction)
{
    if (m_sanitizingShortcuts) {
        return;
    }

    if (changedAction != nullptr) {
        sanitizeProgramWideActionShortcuts(changedAction);
    }

    notifyShortcutRowsChanged();
}

void ApplicationShortcutRuntime::setActionStateInput(const ApplicationActionStateInput& input)
{
    m_actionStateInput = input;
    updateShortcutEnabledStates();
}

void ApplicationShortcutRuntime::setShortcutHost(QObject* host)
{
    if (m_shortcutHost == host) {
        return;
    }

    clearShortcutRouter();
    m_shortcutHost = host;
    m_shortcutWindow = shortcutWindow(host);
    rebuildShortcutRouter();
}

int ApplicationShortcutRuntime::shortcutRevision() const { return m_shortcutRevision; }

QAbstractListModel* ApplicationShortcutRuntime::shortcutHelpModel() const
{
    return m_shortcutHelpModel.get();
}

QAbstractListModel* ApplicationShortcutRuntime::shortcutConfigurationModel() const
{
    return m_shortcutHelpModel.get();
}

void ApplicationShortcutRuntime::loadViewerLocalShortcuts()
{
    KConfigGroup group(KSharedConfig::openConfig(), viewerLocalShortcutsGroup);
    bool persistenceChanged = false;
    for (const ActionDefinition& definition : definitions()) {
        const std::optional<std::size_t> index = actionIndex(definition.actionId);
        if (!index.has_value()) {
            continue;
        }

        const QString actionKey = QString::fromLatin1(definition.name);
        if (!group.hasKey(actionKey)) {
            m_viewerLocalShortcuts[*index]
                = defaultShortcuts(definition.defaultViewerLocalShortcuts);
            continue;
        }

        const QStringList storedTexts = group.readEntry(actionKey, QStringList());
        const std::optional<QList<QKeySequence>> admitted
            = admitViewerLocalShortcutTexts(storedTexts);
        m_viewerLocalShortcuts[*index] = admitted.value_or(QList<QKeySequence> {});
        const QStringList canonicalTexts = portableShortcutTexts(m_viewerLocalShortcuts[*index]);
        if (!admitted.has_value() || canonicalTexts != storedTexts) {
            group.writeEntry(actionKey, canonicalTexts);
            persistenceChanged = true;
        }
    }
    if (persistenceChanged) {
        group.sync();
    }
}

void ApplicationShortcutRuntime::persistViewerLocalShortcuts(ActionId actionId) const
{
    const ActionDefinition* definition = definitionForId(actionId);
    const std::optional<std::size_t> index = actionIndex(actionId);
    if (definition == nullptr || !index.has_value()) {
        return;
    }

    KConfigGroup group(KSharedConfig::openConfig(), viewerLocalShortcutsGroup);
    group.writeEntry(QString::fromLatin1(definition->name),
        portableShortcutTexts(m_viewerLocalShortcuts[*index]));
    group.sync();
}

void ApplicationShortcutRuntime::notifyShortcutRowsChanged()
{
    if (m_shortcutHelpModel != nullptr) {
        m_shortcutHelpModel->handleRowsChanged();
    }
    ++m_shortcutRevision;
    rebuildShortcutRouter();
    if (m_changeCallback) {
        m_changeCallback();
    }
}

void ApplicationShortcutRuntime::sanitizeProgramWideActionShortcuts()
{
    const QList<QAction*> actions = m_host.mainActionCollection()->actions();
    for (QAction* action : actions) {
        sanitizeProgramWideActionShortcuts(action);
    }
}

void ApplicationShortcutRuntime::sanitizeProgramWideActionShortcuts(QAction* action)
{
    if (action == nullptr) {
        return;
    }

    const QList<QKeySequence> shortcuts = action->shortcuts();
    const QList<QKeySequence> sanitizedShortcuts = sanitizeProgramWideShortcuts(shortcuts);
    if (sanitizedShortcuts == shortcuts) {
        return;
    }

    m_sanitizingShortcuts = true;
    action->setShortcuts(sanitizedShortcuts);
    m_host.mainActionCollection()->writeSettings(nullptr, false, action);
    m_sanitizingShortcuts = false;
}

QList<QKeySequence> ApplicationShortcutRuntime::programWideShortcutsForId(ActionId actionId) const
{
    QAction* action = m_actionRegistry.actionForId(actionId);
    return action == nullptr ? QList<QKeySequence>() : action->shortcuts();
}

QList<QKeySequence> ApplicationShortcutRuntime::viewerLocalShortcutsForId(ActionId actionId) const
{
    const std::optional<std::size_t> index = actionIndex(actionId);
    return index.has_value() ? m_viewerLocalShortcuts[*index] : QList<QKeySequence>();
}

bool ApplicationShortcutRuntime::setProgramWideShortcutsForId(
    ActionId actionId, const QList<QKeySequence>& shortcuts)
{
    if (!hasDeclaredShortcutSlot(actionId, ApplicationShortcutActivationScope::ProgramWide)) {
        return false;
    }

    QAction* action = m_actionRegistry.actionForId(actionId);
    if (action == nullptr || !KirigamiActionCollection::isShortcutsConfigurable(action)
        || sanitizeProgramWideShortcuts(shortcuts) != shortcuts) {
        return false;
    }

    action->setShortcuts(shortcuts);
    m_host.mainActionCollection()->writeSettings(nullptr, false, action);
    return true;
}

bool ApplicationShortcutRuntime::setViewerLocalShortcutsForId(
    ActionId actionId, const QList<QKeySequence>& shortcuts)
{
    const std::optional<std::size_t> index = actionIndex(actionId);
    QAction* action = m_actionRegistry.actionForId(actionId);
    if (!index.has_value()
        || !hasDeclaredShortcutSlot(actionId, ApplicationShortcutActivationScope::ViewerLocal)
        || action == nullptr || !KirigamiActionCollection::isShortcutsConfigurable(action)) {
        return false;
    }

    const std::optional<QList<QKeySequence>> admitted = admitViewerLocalShortcuts(shortcuts);
    if (!admitted.has_value()) {
        return false;
    }

    m_viewerLocalShortcuts[*index] = *admitted;
    persistViewerLocalShortcuts(actionId);
    notifyShortcutRowsChanged();
    return true;
}

bool ApplicationShortcutRuntime::setShortcutTextsForId(
    ActionId actionId, ApplicationShortcutActivationScope scope, const QStringList& portableTexts)
{
    const std::optional<QList<QKeySequence>> shortcuts
        = admittedShortcutsFromTexts(scope, portableTexts);
    if (!shortcuts.has_value()) {
        return false;
    }

    switch (scope) {
    case ApplicationShortcutActivationScope::ProgramWide:
        return setProgramWideShortcutsForId(actionId, *shortcuts);
    case ApplicationShortcutActivationScope::ViewerLocal:
        return setViewerLocalShortcutsForId(actionId, *shortcuts);
    }

    return false;
}

QString ApplicationShortcutRuntime::menuShortcutTextForId(ActionId actionId) const
{
    return menuShortcut(programWideShortcutsForId(actionId)).toString(QKeySequence::NativeText);
}

void ApplicationShortcutRuntime::clearShortcutRouter()
{
    if (m_shortcutEventFilter != nullptr) {
        if (QCoreApplication::instance() != nullptr) {
            QCoreApplication::instance()->removeEventFilter(m_shortcutEventFilter.get());
        }
        if (m_shortcutHost != nullptr) {
            m_shortcutHost->removeEventFilter(m_shortcutEventFilter.get());
        }
        if (m_shortcutWindow != nullptr && m_shortcutWindow != m_shortcutHost) {
            m_shortcutWindow->removeEventFilter(m_shortcutEventFilter.get());
        }
    }
    m_shortcutEventFilter.reset();
    m_shortcuts.clear();
}

void ApplicationShortcutRuntime::rebuildShortcutRouter()
{
    m_shortcuts.clear();
    if (m_shortcutHost == nullptr) {
        return;
    }

    if (m_shortcutEventFilter == nullptr) {
        m_shortcutEventFilter = std::make_unique<ShortcutEventFilter>(
            [this](const QKeySequence& shortcut) { return handleShortcutEvent(shortcut); },
            // Kirigami's PageRow binds Alt+Left and Alt+Right to its page history.
            [this](const QKeySequence& shortcut) {
                return fixedShortcutOutcome(shortcut).kind == FixedShortcutDispatchKind::VideoSeek;
            });
        if (QCoreApplication::instance() != nullptr) {
            QCoreApplication::instance()->installEventFilter(m_shortcutEventFilter.get());
        }
        m_shortcutHost->installEventFilter(m_shortcutEventFilter.get());
        if (m_shortcutWindow != nullptr && m_shortcutWindow != m_shortcutHost) {
            m_shortcutWindow->installEventFilter(m_shortcutEventFilter.get());
        }
    }

    for (const ApplicationShortcutRoute& route : shortcutRoutes()) {
        for (ActionId actionId : route.actionIds) {
            const QList<QKeySequence> shortcuts
                = route.activationScope == ApplicationShortcutActivationScope::ProgramWide
                ? programWideShortcutsForId(actionId)
                : viewerLocalShortcutsForId(actionId);
            addShortcutBinding(actionId, shortcuts, route.activationScope, route.shortcutScope);
        }
    }

    addShortcutBinding(ActionId::OpenApplicationMenuAction,
        programWideShortcutsForId(ActionId::OpenApplicationMenuAction),
        ApplicationShortcutActivationScope::ProgramWide);
    addShortcutBinding(ActionId::OptionsShowMenubarAction,
        programWideShortcutsForId(ActionId::OptionsShowMenubarAction),
        ApplicationShortcutActivationScope::ProgramWide);
    updateShortcutEnabledStates();
}

void ApplicationShortcutRuntime::addShortcutBinding(ActionId actionId,
    const QList<QKeySequence>& shortcuts, ApplicationShortcutActivationScope activationScope,
    std::optional<ImageShortcutScope> shortcutScope)
{
    if (shortcuts.isEmpty() || m_shortcutHost == nullptr) {
        return;
    }

    m_shortcuts.push_back(
        ShortcutBinding { actionId, activationScope, shortcutScope, shortcuts, false });
}

bool ApplicationShortcutRuntime::handleShortcutEvent(const QKeySequence& shortcut)
{
    if (shortcut.isEmpty()) {
        return false;
    }

    const bool focusApplicable
        = m_shortcutWindow == nullptr || QGuiApplication::focusWindow() == m_shortcutWindow;

    if (!focusApplicable) {
        return false;
    }

    if (handleFixedShortcutEvent(shortcut)) {
        return true;
    }

    GenericShortcutDispatchInput input;
    input.focusApplicable = focusApplicable;
    input.actionState = m_actionStateInput;
    input.bindings.reserve(static_cast<qsizetype>(m_shortcuts.size()));
    for (const ShortcutBinding& binding : m_shortcuts) {
        input.bindings.push_back(GenericShortcutBinding {
            binding.actionId,
            binding.shortcutScope,
            binding.shortcuts,
            actionEnabledForShortcut(binding.actionId),
            binding.activationScope,
        });
    }

    const GenericShortcutDispatchOutcome outcome = genericShortcutDispatchOutcome(input, shortcut);
    switch (outcome.kind) {
    case GenericShortcutDispatchKind::UnsupportedVideoAction:
        if (m_triggerCallbacks.unsupportedVideoActionTriggered) {
            m_triggerCallbacks.unsupportedVideoActionTriggered(outcome.actionId);
        }
        return true;
    case GenericShortcutDispatchKind::UnsupportedImageAction:
        if (m_triggerCallbacks.unsupportedImageActionTriggered) {
            m_triggerCallbacks.unsupportedImageActionTriggered(outcome.actionId);
        }
        return true;
    case GenericShortcutDispatchKind::TriggerAction:
        if (QAction* action = m_actionRegistry.actionForId(outcome.actionId);
            action != nullptr && action->isEnabled()) {
            action->trigger();
        }
        return true;
    case GenericShortcutDispatchKind::None:
        return false;
    }

    return false;
}

FixedShortcutDispatchOutcome ApplicationShortcutRuntime::fixedShortcutOutcome(
    const QKeySequence& shortcut) const
{
    const FixedShortcutDispatchInput input {
        m_shortcutWindow == nullptr || QGuiApplication::focusWindow() == m_shortcutWindow,
        m_actionStateInput.videoMode,
        m_actionStateInput.helpActionsEnabled,
        m_actionStateInput.textInputFocused,
        m_actionStateInput.thumbnailFocused,
        m_actionStateInput.infoPanelVisible,
        m_actionStateInput.fullscreen,
        m_actionStateInput.viewerShortcutsEnabled,
        m_actionStateInput.readyViewerShortcutsEnabled,
        m_actionStateInput.videoFileDeletionInProgress,
        m_actionStateInput.activeNavigationActionsAvailable,
        m_actionStateInput.twoPageViewerShortcutsEnabled,
        m_actionStateInput.pannableViewerShortcutsEnabled,
    };

    return fixedShortcutDispatchOutcome(input, shortcut);
}

bool ApplicationShortcutRuntime::handleFixedShortcutEvent(const QKeySequence& shortcut)
{
    const FixedShortcutDispatchOutcome outcome = fixedShortcutOutcome(shortcut);
    switch (outcome.kind) {
    case FixedShortcutDispatchKind::VideoSeek:
        return m_triggerCallbacks.videoSeekShortcutTriggered
            && m_triggerCallbacks.videoSeekShortcutTriggered(outcome.videoSeekDeltaMilliseconds);
    case FixedShortcutDispatchKind::HorizontalArrow:
        return m_triggerCallbacks.horizontalArrowShortcutTriggered
            && m_triggerCallbacks.horizontalArrowShortcutTriggered(outcome.previousOrUp);
    case FixedShortcutDispatchKind::SinglePageArrow:
        return m_triggerCallbacks.singlePageArrowShortcutTriggered
            && m_triggerCallbacks.singlePageArrowShortcutTriggered(outcome.previousOrUp);
    case FixedShortcutDispatchKind::VerticalPan:
        return m_triggerCallbacks.verticalPanShortcutTriggered
            && m_triggerCallbacks.verticalPanShortcutTriggered(outcome.previousOrUp);
    case FixedShortcutDispatchKind::CancelToolbarTextInput:
    case FixedShortcutDispatchKind::CloseInfoPanel:
    case FixedShortcutDispatchKind::ExitFullscreen:
        return m_triggerCallbacks.escapeShortcutTriggered
            && m_triggerCallbacks.escapeShortcutTriggered(outcome.kind);
    case FixedShortcutDispatchKind::None:
        return false;
    }

    return false;
}

bool ApplicationShortcutRuntime::actionEnabledForShortcut(ActionId actionId) const
{
    const QAction* action = m_actionRegistry.actionForId(actionId);
    return action != nullptr && action->isEnabled();
}

void ApplicationShortcutRuntime::updateShortcutEnabledStates()
{
    for (ShortcutBinding& binding : m_shortcuts) {
        binding.enabled = genericShortcutBindingEnabled(m_actionStateInput,
            GenericShortcutBinding {
                binding.actionId,
                binding.shortcutScope,
                binding.shortcuts,
                actionEnabledForShortcut(binding.actionId),
                binding.activationScope,
            });
    }
}

QString ApplicationShortcutRuntime::actionDisplayText(
    const RegisteredApplicationAction& registeredAction)
{
    const QString text
        = registeredAction.action == nullptr ? QString() : registeredAction.action->text();
    QString displayText;
    displayText.reserve(text.size());
    for (qsizetype index = 0; index < text.size(); ++index) {
        if (text.at(index) != QLatin1Char('&')) {
            displayText.append(text.at(index));
            continue;
        }

        if (index + 1 < text.size() && text.at(index + 1) == QLatin1Char('&')) {
            displayText.append(QLatin1Char('&'));
            ++index;
        }
    }

    if (displayText.isEmpty()) {
        if (const ActionDefinition* definition = definitionForId(registeredAction.actionId)) {
            return localizedString(definition->text);
        }
    }
    return displayText;
}

QString shortcutScopeText(ApplicationShortcutActivationScope scope)
{
    switch (scope) {
    case ApplicationShortcutActivationScope::ProgramWide:
        return i18nc("@info:shortcut scope", "Program-wide");
    case ApplicationShortcutActivationScope::ViewerLocal:
        return i18nc("@info:shortcut scope", "Viewer-local");
    }

    return {};
}

QStringList shortcutKeyDisplayTextsForList(const QList<QKeySequence>& shortcuts)
{
    QStringList texts;
    texts.reserve(shortcuts.size());
    for (const QKeySequence& shortcut : shortcuts) {
        if (!shortcut.isEmpty()) {
            texts.push_back(shortcut.toString(QKeySequence::NativeText));
        }
    }

    return texts;
}

QStringList ApplicationShortcutRuntime::shortcutConflictTexts(ActionId actionId,
    ApplicationShortcutActivationScope scope, const QStringList& portableTexts) const
{
    const QList<QKeySequence> shortcuts
        = admittedShortcutsFromTexts(scope, portableTexts).value_or(QList<QKeySequence> {});
    const QList<RegisteredApplicationAction> registeredActions
        = m_actionRegistry.registeredActions();

    QStringList texts;
    for (const QKeySequence& shortcut : shortcuts) {
        for (const RegisteredApplicationAction& registeredAction : registeredActions) {
            if (registeredAction.actionId == actionId) {
                continue;
            }
            const auto appendConflict = [&](ApplicationShortcutActivationScope otherScope,
                                            const QList<QKeySequence>& otherShortcuts) {
                if (otherShortcuts.contains(shortcut)) {
                    texts.push_back(i18nc("@info %1 is a shortcut, %2 an action, %3 its scope",
                        "%1 is already assigned to %2 (%3).",
                        shortcut.toString(QKeySequence::NativeText),
                        actionDisplayText(registeredAction), shortcutScopeText(otherScope)));
                }
            };
            appendConflict(ApplicationShortcutActivationScope::ProgramWide,
                programWideShortcutsForId(registeredAction.actionId));
            appendConflict(ApplicationShortcutActivationScope::ViewerLocal,
                viewerLocalShortcutsForId(registeredAction.actionId));
        }
    }

    return texts;
}

QStringList ApplicationShortcutRuntime::shortcutErrorTexts(
    ApplicationShortcutActivationScope scope, const QStringList& portableTexts)
{
    if (admittedShortcutsFromTexts(scope, portableTexts).has_value()) {
        return {};
    }

    QStringList errors;
    for (const QString& portableText : portableTexts) {
        if (admittedShortcutsFromTexts(scope, { portableText }).has_value()) {
            continue;
        }
        const QString text = portableText.trimmed();
        const QString error = validatedShortcutsFromPortableTexts({ portableText }).has_value()
            ? i18nc("@info %1 is a key", "%1 needs a modifier key, such as Ctrl, in this scope.",
                  text)
            : i18nc("@info %1 is text that the user entered", "%1 is not a valid shortcut.", text);
        if (!errors.contains(error)) {
            errors.push_back(error);
        }
    }
    if (errors.isEmpty()) {
        errors.push_back(i18ncp("@info", "This scope accepts only %1 shortcut.",
            "This scope accepts at most %1 shortcuts.", maximumViewerLocalShortcutCount));
    }

    return errors;
}

QStringList ApplicationShortcutRuntime::defaultShortcutTexts(
    ActionId actionId, ApplicationShortcutActivationScope scope) const
{
    switch (scope) {
    case ApplicationShortcutActivationScope::ProgramWide: {
        QAction* action = m_actionRegistry.actionForId(actionId);
        return action == nullptr ? QStringList()
                                 : portableShortcutTexts(sanitizeProgramWideShortcuts(
                                       KirigamiActionCollection::defaultShortcuts(action)));
    }
    case ApplicationShortcutActivationScope::ViewerLocal: {
        const ActionDefinition* definition = definitionForId(actionId);
        return definition == nullptr
            ? QStringList()
            : portableShortcutTexts(defaultShortcuts(definition->defaultViewerLocalShortcuts));
    }
    }

    return {};
}

QList<ShortcutHelpRow> ApplicationShortcutRuntime::shortcutHelpRows() const
{
    QList<ShortcutHelpRow> rows;
    rows.reserve(static_cast<qsizetype>(definitions().size()) * 2);

    const QList<RegisteredApplicationAction> registeredActions
        = m_actionRegistry.registeredActions();
    for (const RegisteredApplicationAction& registeredAction : registeredActions) {
        if (!KirigamiActionCollection::isShortcutsConfigurable(registeredAction.action)) {
            continue;
        }

        const ShortcutHelpCategory category = shortcutHelpCategory(registeredAction.actionId);
        const QString actionText = actionDisplayText(registeredAction);
        const auto appendRow
            = [&](ApplicationShortcutActivationScope scope, const QList<QKeySequence>& shortcuts) {
                  if (!hasDeclaredShortcutSlot(registeredAction.actionId, scope)) {
                      return;
                  }
                  const QStringList keyTexts = shortcutKeyDisplayTextsForList(shortcuts);
                  rows.push_back(ShortcutHelpRow {
                      static_cast<int>(registeredAction.actionId),
                      registeredAction.actionName,
                      actionText,
                      keyTexts.isEmpty() ? i18nc("@info:keyboard shortcut", "Unassigned")
                                         : keyTexts.join(QStringLiteral(" / ")),
                      shortcutHelpCategoryKey(category),
                      shortcutHelpCategoryText(category),
                      shortcutScopeText(scope),
                      keyTexts,
                      false,
                      false,
                      static_cast<int>(scope),
                      portableShortcutTexts(shortcuts),
                  });
              };

        appendRow(ApplicationShortcutActivationScope::ProgramWide,
            registeredAction.action == nullptr ? QList<QKeySequence>()
                                               : registeredAction.action->shortcuts());
        appendRow(ApplicationShortcutActivationScope::ViewerLocal,
            viewerLocalShortcutsForId(registeredAction.actionId));
    }

    std::ranges::stable_sort(rows, [](const ShortcutHelpRow& left, const ShortcutHelpRow& right) {
        const int leftOrder
            = shortcutHelpCategoryOrderForAction(static_cast<ActionId>(left.actionId));
        const int rightOrder
            = shortcutHelpCategoryOrderForAction(static_cast<ActionId>(right.actionId));
        if (leftOrder != rightOrder) {
            return leftOrder < rightOrder;
        }
        if (left.actionId != right.actionId) {
            return left.actionId < right.actionId;
        }
        return left.activationScope < right.activationScope;
    });

    for (qsizetype index = 0; index < rows.size(); ++index) {
        rows[index].categoryFirst
            = index == 0 || rows.at(index - 1).categoryKey != rows.at(index).categoryKey;
        rows[index].categoryLast = index == rows.size() - 1
            || rows.at(index + 1).categoryKey != rows.at(index).categoryKey;
    }

    return rows;
}
}
