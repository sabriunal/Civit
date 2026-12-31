// SPDX-FileCopyrightText: 2026 Sabri Ünal
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

class QSettings;

namespace civit {

/// The color theme of an application: which one was chosen, and those there are. It gives the
/// application its colors and is what the QML of Civit shows. "system" is no theme; it follows
/// the desktop. "light" and "dark" are those of Breeze.
class Themes : public QObject
{
    Q_OBJECT
    /// Whether the color schemes of Breeze are installed, which all themes need
    Q_PROPERTY(bool available READ isAvailable CONSTANT)
    /// The id of a theme, or "system"
    Q_PROPERTY(QString current READ current WRITE setCurrent NOTIFY changed)
    /// "system", "light" or "dark". The last two bring back the theme of this kind chosen last.
    Q_PROPERTY(QString mode READ mode WRITE setMode NOTIFY changed)
    /// The theme of KSyntaxHighlighting that fits; empty for Breeze, light or dark as the interface
    Q_PROPERTY(QString syntaxTheme READ syntaxTheme NOTIFY changed)
    /// Choices for `mode` with `value` and `text`
    Q_PROPERTY(QVariantList modes READ modes CONSTANT)
    /// What to draw for each mode: a list of two previews for "system", of one for the others
    Q_PROPERTY(QVariantMap modePreviews READ modePreviews NOTIFY changed)
    /// The dark themes and the light ones, each with `title` and `themes`, which have `value`,
    /// `text` and `preview`. Empty if Breeze is not installed.
    Q_PROPERTY(QVariantList groups READ groups CONSTANT)

public:
    /// What "system" means outside of the KDE desktop, which has a color scheme of its own
    enum class SystemColors {
        Default, ///< Whatever Qt makes of it
        Breeze, ///< Breeze, light or dark as the desktop wants it
    };

    /// All that has to be kept. The last ones chosen of each kind are what the modes bring back.
    struct Choice {
        QString current = QStringLiteral("system");
        QString light = QStringLiteral("light");
        QString dark = QStringLiteral("dark");

        bool operator==(const Choice &other) const { return current == other.current && light == other.light && dark == other.dark; }
        bool operator!=(const Choice &other) const { return !(*this == other); }
    };

    /// The QApplication has to be there already, in the language of the interface.
    explicit Themes(SystemColors systemColors = SystemColors::Default, QObject *parent = nullptr);

    static bool isAvailable();
    static bool exists(const QString &id);
    /// Whether the theme, which exists, has a dark background
    static bool isDark(const QString &id);
    /// As KSyntaxHighlighting calls it, also for those of Breeze
    static QString name(const QString &id);
    /// All themes, without "system"; those of Breeze are the first
    static QStringList ids();

    QString current() const { return m_choice.current; }
    void setCurrent(const QString &id);
    QString mode() const;
    void setMode(const QString &mode);
    QString syntaxTheme() const;
    QVariantList modes() const;
    QVariantMap modePreviews() const;
    QVariantList groups() const;

    const Choice &choice() const { return m_choice; }
    /// Themes that do not exist, or are of the other kind, are replaced by those of Breeze.
    void setChoice(const Choice &choice);

    /// The settings with the keys of settingsKeys()
    void load(const QSettings &settings);
    void save(QSettings &settings) const;
    static QStringList settingsKeys();

Q_SIGNALS:
    void changed();

private:
    void apply();

    SystemColors m_systemColors;
    Choice m_choice;
};

} // namespace civit
