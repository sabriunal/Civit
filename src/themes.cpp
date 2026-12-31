// SPDX-FileCopyrightText: 2026 Sabri Ünal
// SPDX-License-Identifier: GPL-2.0-or-later

#include "civit/themes.h"

#include "schemes.h"

#include <KColorScheme>
#include <KSharedConfig>

#include <QApplication>
#include <QPalette>
#include <QSettings>
#include <QStyleHints>

#include <libintl.h>

using namespace Qt::StringLiterals;

namespace {

constexpr const char *Domain = "civit";

// The strings are in a catalog of our own, whatever the application uses for its own.
QString _(const char *text)
{
    return QString::fromUtf8(dgettext(Domain, text));
}

bool isKdeDesktop()
{
    return qEnvironmentVariable("XDG_CURRENT_DESKTOP").contains("KDE"_L1, Qt::CaseInsensitive);
}

} // namespace

// The linker leaves out what registers the resources of a static library, so this does it. The
// macro only works outside of a namespace.
static void initResources()
{
    Q_INIT_RESOURCE(civit);
}

namespace civit {

Themes::Themes(SystemColors systemColors, QObject *parent)
    : QObject(parent)
    , m_systemColors(systemColors)
{
    initResources();
    bindtextdomain(Domain, CIVIT_LOCALEDIR);
    bind_textdomain_codeset(Domain, "UTF-8");
    if (m_systemColors == SystemColors::Breeze) {
        connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, [this] {
            if (current() == "system"_L1) {
                apply();
            }
        });
        apply();
    }
}

bool Themes::isAvailable()
{
    return !schemePath(u"light"_s).isEmpty() && !schemePath(u"dark"_s).isEmpty();
}

bool Themes::exists(const QString &id)
{
    return id == "light"_L1 || id == "dark"_L1 || findTheme(id);
}

bool Themes::isDark(const QString &id)
{
    const Theme *theme = findTheme(id);
    return theme ? civit::isDark(*theme) : id == "dark"_L1;
}

QString Themes::name(const QString &id)
{
    const Theme *theme = findTheme(id);
    return theme ? theme->name : id == "dark"_L1 ? u"Breeze Dark"_s : id == "light"_L1 ? u"Breeze Light"_s : QString();
}

QStringList Themes::ids()
{
    QStringList ids{u"dark"_s, u"light"_s};
    for (const Theme &theme : allThemes()) {
        ids.append(theme.id);
    }
    return ids;
}

void Themes::setCurrent(const QString &id)
{
    Choice choice = m_choice;
    choice.current = id;
    setChoice(choice);
}

QString Themes::mode() const
{
    return current() == "system"_L1 ? current() : isDark(current()) ? u"dark"_s : u"light"_s;
}

void Themes::setMode(const QString &mode)
{
    setCurrent(mode == "light"_L1 ? m_choice.light : mode == "dark"_L1 ? m_choice.dark : u"system"_s);
}

QString Themes::syntaxTheme() const
{
    return findTheme(current()) ? name(current()) : QString();
}

QVariantList Themes::modes() const
{
    const auto mode = [](const QString &value, const QString &text) {
        return QVariantMap{{u"value"_s, value}, {u"text"_s, text}};
    };
    return {
        mode(u"system"_s, _("Follow System")),
        mode(u"light"_s, _("Light")),
        mode(u"dark"_s, _("Dark")),
    };
}

QVariantMap Themes::modePreviews() const
{
    // The colors of the desktop are not known here.
    return {
        {u"system"_s, QVariantList{preview(u"light"_s), preview(u"dark"_s)}},
        {u"light"_s, QVariantList{preview(m_choice.light)}},
        {u"dark"_s, QVariantList{preview(m_choice.dark)}},
    };
}

QVariantList Themes::groups() const
{
    if (!isAvailable()) {
        return {};
    }
    const auto choice = [](const QString &id) {
        const QString text = name(id);
        return QVariantMap{{u"value"_s, id}, {u"text"_s, text.first(1).toUpper() + text.sliced(1)}, {u"preview"_s, preview(id)}};
    };
    const auto group = [](const QString &title, const QVariantList &themes) {
        return QVariantMap{{u"title"_s, title}, {u"themes"_s, themes}};
    };
    QVariantList dark;
    QVariantList light;
    for (const QString &id : ids()) {
        (isDark(id) ? dark : light).append(choice(id));
    }
    return {group(_("Dark Themes"), dark), group(_("Light Themes"), light)};
}

void Themes::setChoice(const Choice &wanted)
{
    const auto isOfKind = [](const QString &id, bool dark) {
        return exists(id) && isDark(id) == dark;
    };
    Choice choice;
    if (isOfKind(wanted.light, false)) {
        choice.light = wanted.light;
    }
    if (isOfKind(wanted.dark, true)) {
        choice.dark = wanted.dark;
    }
    if (exists(wanted.current)) {
        choice.current = wanted.current;
        (isDark(wanted.current) ? choice.dark : choice.light) = wanted.current;
    }
    if (choice == m_choice) {
        return;
    }
    const bool hasOtherColors = choice.current != m_choice.current;
    m_choice = choice;
    if (hasOtherColors) {
        apply();
    }
    Q_EMIT changed();
}

void Themes::load(const QSettings &settings)
{
    const Choice first;
    setChoice({
        settings.value("theme"_L1, first.current).toString(),
        settings.value("lightTheme"_L1, first.light).toString(),
        settings.value("darkTheme"_L1, first.dark).toString(),
    });
}

void Themes::save(QSettings &settings) const
{
    settings.setValue("theme"_L1, m_choice.current);
    settings.setValue("lightTheme"_L1, m_choice.light);
    settings.setValue("darkTheme"_L1, m_choice.dark);
}

QStringList Themes::settingsKeys()
{
    return {u"theme"_s, u"lightTheme"_s, u"darkTheme"_s};
}

// Does what KColorSchemeManager does, which only takes installed schemes. The
// property tells KDE Frameworks, and with it Kirigami, which colors to use.
void Themes::apply()
{
    QString id = current();
    if (id == "system"_L1 && m_systemColors == SystemColors::Breeze && !isKdeDesktop()) {
        id = QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark ? u"dark"_s : u"light"_s;
    }
    const QString path = schemePath(id);
    qApp->setProperty("KDE_COLOR_SCHEME_PATH", path.isEmpty() ? QVariant() : path);
    qApp->setPalette(path.isEmpty() ? QPalette() : KColorScheme::createApplicationPalette(KSharedConfig::openConfig(path, KConfig::SimpleConfig)));
}

} // namespace civit
