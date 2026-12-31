# Civit

Color themes for applications made with Qt 6 and Kirigami: Breeze, light and dark, and 28 themes
known from editors, such as Dracula, Nord, Catppuccin and Solarized. They color the whole window.
Civit (Turkish: Çivit, the blue of indigo) is used by [Civi](https://github.com/sabriunal/Civi),
[Caki](https://github.com/sabriunal/Caki) and [Sancar](https://github.com/sabriunal/Sancar).

It is a static library that is built with the application, as a subproject of Meson. It has

- `civit::Themes`, the theme that was chosen and those there are,
- `ThemeAction`, round buttons for system, light and dark at the top of a menu,
- `ThemeGrid`, a card for the settings with a picture of each theme, and
- its own translations, whatever the application uses for its own.

## Using it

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

The Flatpak of the application needs `separate-locales: false` if its language can be chosen. The
manifest builds the sources in the submodule and needs no module for Civit. Workflows on GitHub need
`submodules: true` for `actions/checkout`.

## Working on it

Qt 6.10, KConfig and KColorScheme are needed to build it; Kirigami, Kirigami Addons and
qqc2-desktop-style, with the color schemes of Breeze, to run it. The SDK of KDE has all of them:

```sh
flatpak run --devel --filesystem="$PWD" --command=bash org.kde.Sdk//6.12
meson setup _build
meson test -C _build
```

- A theme is one line in `allThemes()` of `src/schemes.cpp`, with the name that KSyntaxHighlighting
  gives it, so that code can have the same colors. The ids are in the settings of users: never change one.
- `Themes` writes a color scheme of KDE into the cache of the application, made from that of Breeze.
- The keys of the settings are those that Civi and Caki have used from the start.
- After a change of the strings, run `meson compile -C _build civit-pot civit-update-po` and translate them.
- To take a change over, commit it here, then in the application:
  `git -C subprojects/civit pull && git add subprojects/civit`. Push Civit before the application.
- The [web page](https://sabriunal.github.io/Civit/) is `site/index.html.in`, in English and in Turkish side
  by side. `tools/build-site.py` puts the themes of `src/schemes.cpp` and the version into it and writes it to
  `_site/`; `.github/workflows/pages.yml` publishes it after a push to `master`.
- What the applications notice goes into `CHANGELOG.md`, under `## Unreleased`.
- A release has its version in `meson.build` and its date in `CHANGELOG.md`, and a signed tag that is the
  version alone: `git tag -s 0.1.0 -m "Civit 0.1.0"`.

## License

GPL-2.0-or-later
