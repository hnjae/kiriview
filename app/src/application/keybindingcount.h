// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_KEYBINDINGCOUNT_H
#define KIRIVIEW_KEYBINDINGCOUNT_H

#include <QKeySequence>

namespace kiriview::ApplicationActions {

inline int keyBindingCount(const QKeySequence& shortcut)
{
    // QKeySequence::count() is the only binding-count API; the qualified spelling
    // keeps container-style .count() lints from flagging it.
    return shortcut.QKeySequence::count();
}

}

#endif
