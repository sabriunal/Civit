// SPDX-FileCopyrightText: 2026 Sabri Ünal
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard

// A card for a page of settings, with one of the groups of themes to choose from.
FormCard.FormCard {
    id: grid

    /// The object of the class Themes
    required property QtObject themes
    /// One of `themes.groups`
    required property var group

    GridLayout {
        Layout.fillWidth: true
        Layout.margins: Kirigami.Units.largeSpacing
        columns: Math.max(1, Math.floor(width / (Kirigami.Units.gridUnit * 8)))
        columnSpacing: Kirigami.Units.largeSpacing
        rowSpacing: Kirigami.Units.largeSpacing
        uniformCellWidths: true

        Repeater {
            model: grid.group.themes

            ThemeCard {
                required property var modelData

                objectName: "theme-" + modelData.value
                Layout.fillWidth: true
                theme: modelData
                checked: grid.themes.current === modelData.value
                onClicked: grid.themes.current = modelData.value
            }
        }
    }
}
