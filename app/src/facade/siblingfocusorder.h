// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

#ifndef KIRIVIEW_SIBLINGFOCUSORDER_H
#define KIRIVIEW_SIBLINGFOCUSORDER_H

#include <QList>
#include <QObject>
#include <QQuickItem>
#include <QtQml/qqmlregistration.h>

// Qt Quick moves Tab focus in sibling order, which QML cannot change after creation.
class SiblingFocusOrder : public QObject
{
    Q_OBJECT
    QML_ELEMENT

public:
    using QObject::QObject;

    // The items must share one parent. Overlapping items also paint in this order.
    Q_INVOKABLE void arrange(const QList<QQuickItem*>& siblings) const;
};

#endif
