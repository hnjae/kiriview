// SPDX-FileCopyrightText: 2026 KIM Hyunjae
// SPDX-License-Identifier: AGPL-3.0-or-later

import QtQuick.Controls as Controls
import QtQml.Models
import org.hnjae.kiriview

Controls.Menu {
    id: root

    property var actions: []

    popupType: Controls.Popup.Window

    MenuAccessKeyRouter {
        enabled: root.visible || root.opened
        menu: root
    }

    Instantiator {
        model: root.actions

        delegate: DelegateChooser {
            role: "separator"

            DelegateChoice {
                roleValue: true

                Controls.MenuSeparator {}
            }

            DelegateChoice {
                roleValue: false

                DelegateChooser {
                    role: "submenu"

                    DelegateChoice {
                        roleValue: true

                        ActionSubmenu {
                            required property var modelData

                            submenuAction: modelData
                        }
                    }

                    DelegateChoice {
                        MenuActionItem {
                            required property var modelData

                            action: modelData
                            icon.name: modelData.menuIconName || modelData.icon.name
                        }
                    }
                }
            }
        }

        onObjectAdded: (index, object) => {
            if (object instanceof Controls.Menu) {
                root.insertMenu(index, object);
            } else {
                root.insertItem(index, object);
            }
        }
        onObjectRemoved: (index, object) => {
            if (object instanceof Controls.Menu) {
                root.removeMenu(object);
            } else {
                root.removeItem(object);
            }
        }
    }
}
