// SPDX-FileCopyrightText: 2026 Sabri Ünal
// SPDX-License-Identifier: GPL-2.0-or-later

#include "civit/themes.h"

#include <QApplication>
#include <QPalette>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSettings>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <cmath>
#include <memory>

using namespace Qt::StringLiterals;
using civit::Themes;

namespace {

QColor base()
{
    return qApp->palette().color(QPalette::Base);
}

QQuickItem *findItem(QQuickItem *item, const QString &name)
{
    if (item->objectName() == name) {
        return item;
    }
    for (QQuickItem *child : item->childItems()) {
        if (QQuickItem *found = findItem(child, name)) {
            return found;
        }
    }
    return nullptr;
}

} // namespace

class ThemesTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(Themes::isAvailable());
    }

    void cleanup()
    {
        // The colors are those of the application, not of one object.
        qApp->setProperty("KDE_COLOR_SCHEME_PATH", QVariant());
        qApp->setPalette(QPalette());
    }

    void everyThemeHasColors()
    {
        Themes themes;
        QCOMPARE(Themes::ids().size(), 30);
        for (const QString &id : Themes::ids()) {
            themes.setCurrent(id);
            QCOMPARE(themes.current(), id);
            QCOMPARE(base().lightness() < 128, Themes::isDark(id));
            QCOMPARE(themes.mode(), Themes::isDark(id) ? u"dark"_s : u"light"_s);
            QVERIFY(QFile::exists(qApp->property("KDE_COLOR_SCHEME_PATH").toString()));
        }
        themes.setCurrent(u"dracula"_s);
        QCOMPARE(base(), QColor(u"#282a36"_s));
        QCOMPARE(themes.syntaxTheme(), u"Dracula"_s);
        themes.setCurrent(u"system"_s);
        QVERIFY(!qApp->property("KDE_COLOR_SCHEME_PATH").isValid());
        QCOMPARE(themes.syntaxTheme(), QString());
    }

    void themesAreReadable()
    {
        const auto luminance = [](const QColor &color) {
            const auto part = [](double c) {
                return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
            };
            return 0.2126 * part(color.redF()) + 0.7152 * part(color.greenF()) + 0.0722 * part(color.blueF());
        };
        const auto contrast = [&](const QColor &a, const QColor &b) {
            const auto [low, high] = std::minmax({luminance(a), luminance(b)});
            return (high + 0.05) / (low + 0.05);
        };
        const std::pair<QPalette::ColorRole, QPalette::ColorRole> roles[] = {
            {QPalette::WindowText, QPalette::Window},
            {QPalette::Text, QPalette::Base},
            {QPalette::ButtonText, QPalette::Button},
            {QPalette::HighlightedText, QPalette::Highlight},
            {QPalette::ToolTipText, QPalette::ToolTipBase},
        };
        Themes themes;
        for (const QString &id : Themes::ids().sliced(2)) { // The colors of Breeze are not ours.
            themes.setCurrent(id);
            const QPalette palette = QApplication::palette();
            for (const auto &[text, background] : roles) {
                QVERIFY2(contrast(palette.color(text), palette.color(background)) >= 3, qPrintable(id));
            }
        }
    }

    void groupsHaveAllThemes()
    {
        const Themes themes;
        const QVariantList groups = themes.groups();
        QCOMPARE(groups.size(), 2);
        QStringList ids;
        for (int i = 0; i < 2; ++i) {
            for (const QVariant &theme : groups[i].toMap()[u"themes"_s].toList()) {
                const QString id = theme.toMap()[u"value"_s].toString();
                QCOMPARE(Themes::isDark(id), i == 0);
                QVERIFY(theme.toMap()[u"preview"_s].toMap()[u"background"_s].value<QColor>().isValid());
                ids.append(id);
            }
        }
        QStringList all = Themes::ids();
        all.sort();
        ids.sort();
        QCOMPARE(ids, all);
        QCOMPARE(groups[0].toMap()[u"themes"_s].toList().first().toMap()[u"text"_s].toString(), u"Breeze Dark"_s);
        QCOMPARE(Themes::name(u"gruvbox-dark"_s), u"gruvbox Dark"_s);
    }

    void modesBringBackTheLastOnes()
    {
        Themes themes;
        QSignalSpy changes(&themes, &Themes::changed);
        themes.setMode(u"dark"_s);
        QCOMPARE(themes.current(), u"dark"_s);
        themes.setCurrent(u"nord"_s);
        themes.setCurrent(u"gruvbox-light"_s);
        themes.setMode(u"system"_s);
        QCOMPARE(themes.current(), u"system"_s);
        themes.setMode(u"dark"_s);
        QCOMPARE(themes.current(), u"nord"_s);
        themes.setMode(u"light"_s);
        QCOMPARE(themes.current(), u"gruvbox-light"_s);
        QCOMPARE(changes.size(), 6);
        themes.setMode(u"light"_s);
        QCOMPARE(changes.size(), 6);
        themes.setChoice({});
        QCOMPARE(themes.current(), u"system"_s);
        themes.setMode(u"dark"_s);
        QCOMPARE(themes.current(), u"dark"_s);
    }

    void wrongChoices()
    {
        Themes themes;
        themes.setCurrent(u"no-such-theme"_s);
        QCOMPARE(themes.current(), u"system"_s);
        themes.setChoice({u"system"_s, u"dracula"_s, u"no-such-theme"_s});
        QVERIFY(themes.choice() == Themes::Choice());
        // From a version that did not keep the last ones
        themes.setChoice({u"dracula"_s, {}, {}});
        QCOMPARE(themes.choice().dark, u"dracula"_s);
    }

    void settings()
    {
        const QTemporaryDir folder;
        QSettings settings(folder.filePath(u"test.conf"_s), QSettings::IniFormat);
        Themes first;
        first.load(settings);
        QVERIFY(first.choice() == Themes::Choice());
        first.setCurrent(u"nord"_s);
        first.setCurrent(u"ayu-light"_s);
        first.save(settings);
        QStringList keys = Themes::settingsKeys();
        keys.sort();
        QCOMPARE(settings.allKeys(), keys);
        Themes second;
        second.load(settings);
        QVERIFY(second.choice() == first.choice());
    }

    void breezeOutsideOfKde()
    {
        qputenv("XDG_CURRENT_DESKTOP", "GNOME");
        {
            Themes themes(Themes::SystemColors::Breeze);
            QVERIFY(qApp->property("KDE_COLOR_SCHEME_PATH").toString().endsWith("BreezeLight.colors"_L1));
            QCOMPARE(themes.current(), u"system"_s);
            themes.setCurrent(u"dracula"_s);
            themes.setCurrent(u"system"_s);
            QVERIFY(qApp->property("KDE_COLOR_SCHEME_PATH").toString().endsWith("BreezeLight.colors"_L1));
        }
        qputenv("XDG_CURRENT_DESKTOP", "KDE");
        qApp->setProperty("KDE_COLOR_SCHEME_PATH", QVariant());
        const Themes themes(Themes::SystemColors::Breeze);
        QVERIFY(!qApp->property("KDE_COLOR_SCHEME_PATH").isValid());
    }

    void qml()
    {
        Themes themes;
        QQmlEngine engine;
        engine.rootContext()->setContextProperty(u"colorThemes"_s, &themes);
        QQmlComponent component(&engine);
        component.setData(R"(
            import QtQuick
            import io.github.sabriunal.civit

            Window {
                id: window
                width: 700
                height: 700

                property ThemeAction action: ThemeAction { themes: colorThemes }

                Column {
                    anchors.fill: parent
                    Loader { sourceComponent: window.action.displayComponent }
                    Repeater {
                        model: colorThemes.groups
                        ThemeGrid {
                            required property var modelData
                            width: 700
                            themes: colorThemes
                            group: modelData
                        }
                    }
                }
            })",
                          QUrl(u"qrc:/test.qml"_s));
        const std::unique_ptr<QObject> root(component.create());
        QVERIFY2(root, qPrintable(component.errorString()));
        auto *window = qobject_cast<QQuickWindow *>(root.get());
        window->show();
        QVERIFY(QTest::qWaitForWindowExposed(window));

        QQuickItem *card = findItem(window->contentItem(), u"theme-dracula"_s);
        QQuickItem *dark = findItem(window->contentItem(), u"quick-dark"_s);
        QQuickItem *light = findItem(window->contentItem(), u"quick-light"_s);
        QVERIFY(card && dark && light && findItem(window->contentItem(), u"theme-light"_s));
        QTRY_VERIFY(card->width() > 0 && card->height() > 0);
        QMetaObject::invokeMethod(card, "click");
        QCOMPARE(themes.current(), u"dracula"_s);
        QVERIFY(card->property("checked").toBool() && dark->property("checked").toBool());
        QMetaObject::invokeMethod(light, "click");
        QCOMPARE(themes.current(), u"light"_s);
        QVERIFY(!card->property("checked").toBool());
        QMetaObject::invokeMethod(dark, "click");
        QCOMPARE(themes.current(), u"dracula"_s);
    }
};

QTEST_MAIN(ThemesTest)
#include "themestest.moc"
