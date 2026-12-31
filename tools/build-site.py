#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Sabri Ünal
# SPDX-License-Identifier: GPL-2.0-or-later
"""Builds the web page from site/ into _site/, with the themes of src/schemes.cpp in it.

Usage: tools/build-site.py [FOLDER]

It needs nothing but Python. .github/workflows/pages.yml runs it and publishes the page.
"""

import html
import json
import re
import shutil
import sys
from pathlib import Path

TOP = Path(__file__).resolve().parent.parent
FIELDS = ("id", "name", "background", "text", "accent", "negative", "neutral", "positive")
# The colors of the view and the window in the color schemes of KDE, which are not in schemes.cpp
BREEZE = [
    ("dark", "Breeze Dark", "#141618", "#fcfcfc", "#3daee9", "#da4453", "#f67400", "#27ae60"),
    ("light", "Breeze Light", "#ffffff", "#232629", "#3daee9", "#da4453", "#f67400", "#27ae60"),
]
BREEZE_WINDOWS = {"dark": "#202326", "light": "#eff0f1"}


def rgb(color):
    return [int(color[i:i + 2], 16) for i in (1, 3, 5)]


def mix(a, b, amount):
    return "#" + "".join(f"{round(x + (y - x) * amount):02x}" for x, y in zip(rgb(a), rgb(b)))


def luminance(color):
    parts = [c / 255 for c in rgb(color)]
    parts = [c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in parts]
    return 0.2126 * parts[0] + 0.7152 * parts[1] + 0.0722 * parts[2]


def contrast(a, b):
    light, dark = sorted((luminance(a), luminance(b)), reverse=True)
    return (light + 0.05) / (dark + 0.05)


def is_dark(theme):
    color = rgb(theme["background"])
    return (max(color) + min(color)) / 2 < 128


def legible(color, backgrounds, dark):
    """The color, as much lighter or darker as small text needs"""
    for step in range(21):
        result = mix(color, "#ffffff" if dark else "#000000", step / 20)
        if all(contrast(result, background) >= 4.5 for background in backgrounds):
            return result
    return result


def variables(theme):
    """The colors of the page; those of the window are made as schemes.cpp makes them"""
    background, text, accent = theme["background"], theme["text"], theme["accent"]
    dark = is_dark(theme)
    window = BREEZE_WINDOWS.get(theme["id"]) or (
        mix(background, "#000000", 0.15) if dark and background != "#000000" else mix(background, text, 0.06))
    both = [background, window]
    band = mix(window, accent, 0.22)
    on_accent = max("#ffffff", "#000000", key=lambda color: contrast(color, accent))
    return {
        "band": band,
        "band-ink": legible(text, [band], dark),
        "brand": accent,
        "on-brand": on_accent,
        "view": background,
        "window": window,
        "line": mix(window, text, 0.18),
        "text": legible(text, both, dark),
        "muted": legible(mix(text, background, 0.25), both, dark),
        "accent": accent,
        "on-accent": on_accent,
        "link": legible(accent, both, dark),
        "red": legible(theme["negative"], both, dark),
        "orange": legible(theme["neutral"], both, dark),
        "green": legible(theme["positive"], both, dark),
    }


def read_themes():
    source = (TOP / "src/schemes.cpp").read_text(encoding="utf-8")
    source = source.partition("all{\n")[2].partition("};")[0]
    themes = [re.findall(r'u"([^"]*)"_s', line) for line in re.findall(r'^ {8}\{(u".*)\},$', source, re.M)]
    if not themes or any(len(theme) != len(FIELDS) for theme in themes):
        sys.exit("build-site.py: allThemes() of src/schemes.cpp does not look as expected")
    return [dict(zip(FIELDS, theme)) for theme in [*BREEZE, *themes]]


def card(theme):
    colors = {"b": theme["background"], "w": variables(theme)["window"], "t": theme["text"], "a": theme["accent"],
              "r": theme["negative"], "o": theme["neutral"], "g": theme["positive"]}
    style = ";".join(f"--{key}:{value}" for key, value in colors.items())
    name = theme["name"][0].upper() + theme["name"][1:]
    return (f'<button type="button" class="card" data-theme="{theme["id"]}" aria-pressed="false">'
            f'<span class="picture" style="{style}"><i></i><b></b></span>{html.escape(name)}</button>')


def main():
    target = Path(sys.argv[1]) if len(sys.argv) > 1 else TOP / "_site"
    themes = read_themes()
    colors = {theme["id"]: variables(theme) | {"dark": is_dark(theme)} for theme in themes}

    def css(name):
        # Those of the band are in the page, as long as no theme is chosen.
        return " ".join(f"--{key}: {value};" for key, value in colors[name].items() if key != "dark" and not re.search("band|brand", key))

    values = {
        "VERSION": re.search(r"^  version: '(.*)',$", (TOP / "meson.build").read_text(), re.M).group(1),
        "COUNT": str(len(themes) - len(BREEZE)),
        "LIGHT": css("light"),
        "DARK": css("dark"),
        "THEMES": json.dumps(colors, separators=(",", ":")),
        "DARK_CARDS": "\n".join(card(theme) for theme in themes if is_dark(theme)),
        "LIGHT_CARDS": "\n".join(card(theme) for theme in themes if not is_dark(theme)),
    }
    page = re.sub(r"@([A-Z_]+)@", lambda match: values[match.group(1)], (TOP / "site/index.html.in").read_text(encoding="utf-8"))
    target.mkdir(parents=True, exist_ok=True)
    (target / "index.html").write_text(page, encoding="utf-8")
    shutil.copy(TOP / "site/icon.svg", target)
    print(f"{target / 'index.html'}: {len(themes)} themes, {len(page.encode()) // 1024} KiB")


if __name__ == "__main__":
    main()
