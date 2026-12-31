project(
  'civit',
  'cpp',
  version: '0.1.0',
  license: 'GPL-2.0-or-later',
  meson_version: '>= 1.1',
  default_options: ['cpp_std=c++17', 'warning_level=2', 'buildtype=debugoptimized'],
)

i18n = import('i18n')
qt = import('qt6')

qt_dep = dependency('qt6', version: '>= 6.10', modules: ['Core', 'Gui', 'Widgets'])
# KDE Frameworks only come with files for CMake.
kde = [
  dependency('KF6ColorScheme', method: 'cmake', modules: ['KF6::ColorScheme']),
  dependency('KF6Config', method: 'cmake', modules: ['KF6::ConfigCore']),
]

public_headers = include_directories('include')

civit = static_library(
  'civit',
  'src/schemes.cpp',
  'src/themes.cpp',
  qt.compile_moc(headers: 'include/civit/themes.h', dependencies: qt_dep),
  qt.compile_resources(name: 'civit', sources: 'src/civit.qrc'),
  cpp_args: [
    '-DCIVIT_LOCALEDIR="@0@"'.format(get_option('prefix') / get_option('localedir')),
    '-DQT_NO_KEYWORDS',
    '-DQT_NO_CAST_FROM_BYTEARRAY',
  ],
  include_directories: public_headers,
  dependencies: [qt_dep, kde],
  install: false,
)
civit_dep = declare_dependency(link_with: civit, include_directories: public_headers, dependencies: [qt_dep, kde])
meson.override_dependency('civit', civit_dep)

subdir('po')
# Those of an application are its own.
if not meson.is_subproject()
  subdir('tests')
endif
