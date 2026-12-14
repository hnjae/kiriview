// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "application/menuaccesskeysessionstate.h"

#include <QObject>
#include <QTest>

class TestMenuAccessKeySessionState : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void beginSessionEventActivatesAccessKeyVisuals();
    void activeAltReleaseEventClearsAndConsumes();
    void inactiveAltReleaseEventOnlyClearsVisuals();
    void unavailableMenuEventClearsVisualsAndResetsSession();
    void clearSessionEventClearsVisualsWithoutConsuming();
    void clearSessionEventIsIdempotent();
    void clearSessionEventResetsPlainMnemonicSessionSnapshot();
    void altKeyRouteActivatesVisualsConsumesAndStartsSession();
    void altMnemonicRouteActivatesVisualsAndTriggersFromKeyPress();
    void shortcutOverrideClaimsAltMnemonicWithoutTriggering();
    void shortcutOverrideIgnoresPlainMnemonicsAndOtherKeys();
    void plainMnemonicRouteUsesCurrentSessionState();
};

namespace {
struct PlanExpectations
{
    bool consumeEvent = false;
    bool triggerMnemonic = false;
    bool accessKeySessionActive = false;
};

void comparePlan(const kiriview::MenuAccessKeySessionPlan& plan,
    kiriview::MenuAccessKeyVisualEffect visualEffect, PlanExpectations expectations)
{
    QVERIFY(plan.visualEffect == visualEffect);
    QCOMPARE(plan.consumeEvent, expectations.consumeEvent);
    QCOMPARE(plan.triggerMnemonic, expectations.triggerMnemonic);
    QCOMPARE(plan.accessKeySessionActive, expectations.accessKeySessionActive);
}
}

void TestMenuAccessKeySessionState::beginSessionEventActivatesAccessKeyVisuals()
{
    kiriview::MenuAccessKeySessionState state;

    comparePlan(state.handleSessionEvent(kiriview::MenuAccessKeySessionEvent::Begin),
        kiriview::MenuAccessKeyVisualEffect::Activate,
        { .consumeEvent = false, .triggerMnemonic = false, .accessKeySessionActive = true });
    QVERIFY(state.isActive());
}

void TestMenuAccessKeySessionState::activeAltReleaseEventClearsAndConsumes()
{
    kiriview::MenuAccessKeySessionState state;
    state.handleSessionEvent(kiriview::MenuAccessKeySessionEvent::Begin);

    comparePlan(state.handleSessionEvent(kiriview::MenuAccessKeySessionEvent::ReleaseAltKey),
        kiriview::MenuAccessKeyVisualEffect::Clear,
        { .consumeEvent = true, .triggerMnemonic = false, .accessKeySessionActive = false });
    QVERIFY(!state.isActive());
}

void TestMenuAccessKeySessionState::inactiveAltReleaseEventOnlyClearsVisuals()
{
    kiriview::MenuAccessKeySessionState state;

    comparePlan(state.handleSessionEvent(kiriview::MenuAccessKeySessionEvent::ReleaseAltKey),
        kiriview::MenuAccessKeyVisualEffect::Clear,
        { .consumeEvent = false, .triggerMnemonic = false, .accessKeySessionActive = false });
    QVERIFY(!state.isActive());
}

void TestMenuAccessKeySessionState::unavailableMenuEventClearsVisualsAndResetsSession()
{
    kiriview::MenuAccessKeySessionState state;
    state.handleSessionEvent(kiriview::MenuAccessKeySessionEvent::Begin);

    comparePlan(state.handleSessionEvent(kiriview::MenuAccessKeySessionEvent::MenuUnavailable),
        kiriview::MenuAccessKeyVisualEffect::Clear,
        { .consumeEvent = false, .triggerMnemonic = false, .accessKeySessionActive = false });
    QVERIFY(!state.isActive());
}

void TestMenuAccessKeySessionState::clearSessionEventClearsVisualsWithoutConsuming()
{
    kiriview::MenuAccessKeySessionState state;
    state.handleSessionEvent(kiriview::MenuAccessKeySessionEvent::Begin);

    comparePlan(state.handleSessionEvent(kiriview::MenuAccessKeySessionEvent::Clear),
        kiriview::MenuAccessKeyVisualEffect::Clear,
        { .consumeEvent = false, .triggerMnemonic = false, .accessKeySessionActive = false });
    QVERIFY(!state.isActive());
}

void TestMenuAccessKeySessionState::clearSessionEventIsIdempotent()
{
    kiriview::MenuAccessKeySessionState state;

    comparePlan(state.handleSessionEvent(kiriview::MenuAccessKeySessionEvent::Clear),
        kiriview::MenuAccessKeyVisualEffect::Clear,
        { .consumeEvent = false, .triggerMnemonic = false, .accessKeySessionActive = false });
    QVERIFY(!state.isActive());
}

void TestMenuAccessKeySessionState::clearSessionEventResetsPlainMnemonicSessionSnapshot()
{
    kiriview::MenuAccessKeySessionState state;
    state.handleSessionEvent(kiriview::MenuAccessKeySessionEvent::Begin);
    state.handleSessionEvent(kiriview::MenuAccessKeySessionEvent::Clear);

    comparePlan(state.routeOpenMenuKey(kiriview::MenuAccessKeyInputKind::Mnemonic,
                    kiriview::MenuAccessKeyRoutingPhase::KeyPress),
        kiriview::MenuAccessKeyVisualEffect::None,
        { .consumeEvent = false, .triggerMnemonic = true, .accessKeySessionActive = false });
}

void TestMenuAccessKeySessionState::altKeyRouteActivatesVisualsConsumesAndStartsSession()
{
    kiriview::MenuAccessKeySessionState state;

    comparePlan(state.routeOpenMenuKey(kiriview::MenuAccessKeyInputKind::AltKey,
                    kiriview::MenuAccessKeyRoutingPhase::KeyPress),
        kiriview::MenuAccessKeyVisualEffect::Activate,
        { .consumeEvent = true, .triggerMnemonic = false, .accessKeySessionActive = true });
    QVERIFY(state.isActive());
}

void TestMenuAccessKeySessionState::altMnemonicRouteActivatesVisualsAndTriggersFromKeyPress()
{
    kiriview::MenuAccessKeySessionState state;

    comparePlan(state.routeOpenMenuKey(kiriview::MenuAccessKeyInputKind::AltMnemonic,
                    kiriview::MenuAccessKeyRoutingPhase::KeyPress),
        kiriview::MenuAccessKeyVisualEffect::Activate,
        { .consumeEvent = false, .triggerMnemonic = true, .accessKeySessionActive = true });
    QVERIFY(state.isActive());
}

void TestMenuAccessKeySessionState::shortcutOverrideClaimsAltMnemonicWithoutTriggering()
{
    kiriview::MenuAccessKeySessionState state;

    comparePlan(state.routeOpenMenuKey(kiriview::MenuAccessKeyInputKind::AltMnemonic,
                    kiriview::MenuAccessKeyRoutingPhase::ShortcutOverride),
        kiriview::MenuAccessKeyVisualEffect::Activate,
        { .consumeEvent = true, .triggerMnemonic = false, .accessKeySessionActive = true });
    QVERIFY(state.isActive());
}

void TestMenuAccessKeySessionState::shortcutOverrideIgnoresPlainMnemonicsAndOtherKeys()
{
    kiriview::MenuAccessKeySessionState state;

    comparePlan(state.routeOpenMenuKey(kiriview::MenuAccessKeyInputKind::Mnemonic,
                    kiriview::MenuAccessKeyRoutingPhase::ShortcutOverride),
        kiriview::MenuAccessKeyVisualEffect::None,
        { .consumeEvent = false, .triggerMnemonic = false, .accessKeySessionActive = false });
    comparePlan(state.routeOpenMenuKey(kiriview::MenuAccessKeyInputKind::Other,
                    kiriview::MenuAccessKeyRoutingPhase::ShortcutOverride),
        kiriview::MenuAccessKeyVisualEffect::None,
        { .consumeEvent = false, .triggerMnemonic = false, .accessKeySessionActive = false });
    QVERIFY(!state.isActive());
}

void TestMenuAccessKeySessionState::plainMnemonicRouteUsesCurrentSessionState()
{
    kiriview::MenuAccessKeySessionState state;

    comparePlan(state.routeOpenMenuKey(kiriview::MenuAccessKeyInputKind::Mnemonic,
                    kiriview::MenuAccessKeyRoutingPhase::KeyPress),
        kiriview::MenuAccessKeyVisualEffect::None,
        { .consumeEvent = false, .triggerMnemonic = true, .accessKeySessionActive = false });

    state.handleSessionEvent(kiriview::MenuAccessKeySessionEvent::Begin);
    comparePlan(state.routeOpenMenuKey(kiriview::MenuAccessKeyInputKind::Mnemonic,
                    kiriview::MenuAccessKeyRoutingPhase::KeyPress),
        kiriview::MenuAccessKeyVisualEffect::None,
        { .consumeEvent = false, .triggerMnemonic = true, .accessKeySessionActive = true });
}

QTEST_GUILESS_MAIN(TestMenuAccessKeySessionState)

#include "tst_menuaccesskeysessionstate.moc"
