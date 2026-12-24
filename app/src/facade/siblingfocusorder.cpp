// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "siblingfocusorder.h"

void SiblingFocusOrder::arrange(const QList<QQuickItem*>& siblings) const
{
    for (qsizetype index = 1; index < siblings.size(); ++index) {
        siblings.at(index)->stackAfter(siblings.at(index - 1));
    }
}
