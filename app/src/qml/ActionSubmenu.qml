// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

import QtQuick.Controls as Controls
import QtQml.Models

Controls.Menu {
    id: root

    required property var submenuAction

    enabled: submenuAction.actions.some(action => !action.separator && action.enabled)
    popupType: Controls.Popup.Window
    title: submenuAction.text

    Instantiator {
        model: root.submenuAction.actions

        delegate: DelegateChooser {
            role: "separator"

            DelegateChoice {
                roleValue: true

                Controls.MenuSeparator {}
            }

            DelegateChoice {
                roleValue: false

                MenuActionItem {
                    required property var modelData

                    action: modelData
                    icon.name: modelData.menuIconName || modelData.icon.name
                }
            }
        }

        onObjectAdded: (index, object) => root.insertItem(index, object)
        onObjectRemoved: (index, object) => root.removeItem(object)
    }
}
