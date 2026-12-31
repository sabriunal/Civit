// SPDX-FileCopyrightText: 2026 Sabri Ünal
// SPDX-License-Identifier: GPL-2.0-or-later

// The themes and their color schemes. Only for Civit itself; see themes.h.
#pragma once

#include <QString>
#include <QVariantMap>

#include <vector>

namespace civit {

/// A theme of KSyntaxHighlighting and the colors for an interface that fits it
struct Theme {
    QString id;
    QString name; // as KSyntaxHighlighting calls it
    QString background;
    QString text;
    QString accent;
    QString negative;
    QString neutral;
    QString positive;
};
const std::vector<Theme> &allThemes();
/// Null for those of Breeze, which are not in allThemes()
const Theme *findTheme(const QString &id);
bool isDark(const Theme &theme);

/// The file of the color scheme, which is written if it is not that of Breeze; empty if
/// there is none
QString schemePath(const QString &id);

/// The colors to draw a small picture of the theme with
QVariantMap preview(const QString &id);

} // namespace civit
