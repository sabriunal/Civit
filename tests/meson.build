qt_test = dependency('qt6', modules: ['Test', 'Qml', 'Quick'])

test(
  'themes',
  executable(
    'themestest',
    'themestest.cpp',
    qt.compile_moc(sources: 'themestest.cpp', dependencies: qt_test, include_directories: public_headers),
    dependencies: [civit_dep, qt_test],
  ),
  env: {
    'LANGUAGE': 'en',
    'LSAN_OPTIONS': 'suppressions=' + meson.current_source_dir() / 'lsan.supp',
    'QT_QPA_PLATFORM': 'offscreen',
    'QT_QUICK_BACKEND': 'software',
    'QT_QUICK_CONTROLS_STYLE': 'org.kde.desktop',
  },
)

# The translations are whole, and have the strings of the sources.
test('translations', find_program('translations.sh'), args: meson.project_source_root())
