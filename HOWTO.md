# How to

What there is to know to use Civit in an application, and to work on Civit itself.

## Use it in an application

Add it as a submodule, whose commit is the version that the application uses:

```sh
git submodule add https://github.com/sabriunal/Civit.git subprojects/civit
```

`meson.build`, before the first target that uses it:

```meson
civit_dep = subproject('civit').get_variable('civit_dep')
```

C++, in the object that QML knows as `backend`, with a `QSettings`:

```cpp
#include <civit/themes.h>

Q_PROPERTY(civit::Themes *colorThemes READ colorThemes CONSTANT)

m_themes.load(m_settings);
connect(&m_themes, &civit::Themes::changed, this, [this] { m_themes.save(m_settings); });
```

Settings of another kind keep `choice()` and give it back with `setChoice()`; `setChoice({})` is the
default. The object has to be made after the `QApplication`, and lives as long as the engine.

QML:

```qml
import io.github.sabriunal.civit

// The first of the actions in a menu
ThemeAction { themes: backend.colorThemes }

// In a ColumnLayout of the settings
Repeater {
    model: backend.colorThemes.groups // the dark ones and the light ones, each with a title
    ThemeGrid {
        required property var modelData
        themes: backend.colorThemes
        group: modelData
    }
}
```

### Flatpak and GitHub

The Flatpak of the application needs `separate-locales: false` if its language can be chosen. The
manifest builds the sources in the submodule and needs no module for Civit. Workflows on GitHub need
`submodules: true` for `actions/checkout`.

## Take a new version into an application

```sh
git -C subprojects/civit pull
git add subprojects/civit
```

Push Civit before the application, or GitHub does not find the commit.

## Build and test Civit

Qt 6.10, KConfig and KColorScheme are needed to build it; Kirigami, Kirigami Addons and
qqc2-desktop-style, with the color schemes of Breeze, to run it. The SDK of KDE has all of them:

```sh
flatpak run --devel --filesystem="$PWD" --command=bash org.kde.Sdk//6.12
meson setup _build
meson test -C _build
```

## Add or change a theme

- A theme is one line in `allThemes()` of `src/schemes.cpp`, with the name that KSyntaxHighlighting
  gives it, so that code can have the same colors. The ids are in the settings of users: never change one.
  The web page takes the themes from there, too.
- `Themes` writes a color scheme of KDE into the cache of the application, made from that of Breeze.
- The keys of the settings are those that Civi and Caki have used from the start.

## Change the translations

After a change of the strings, run `meson compile -C _build civit-pot civit-update-po` and translate them in `po/`.

## Change the web page or the screenshots

The [web page](https://sabriunal.github.io/Civit/) is `site/index.html.in`, in English and in Turkish side
by side. `tools/build-site.py` puts the themes of `src/schemes.cpp` and the version into it and writes it to
`_site/`; `.github/workflows/pages.yml` publishes it after a push to `master`.

The pictures of the README are the settings of Civi, whose `tools/screenshots.sh BUILD FOLDER cards` takes them.

## Make a release

1. What the applications notice goes into `CHANGELOG.md`, under `## Unreleased`, with the change itself.
2. Set the version in `meson.build`, and write it with its date into `CHANGELOG.md`.
3. Sign a tag that is the version alone: `git tag -s 0.1.0 -m "Civit 0.1.0"`.
