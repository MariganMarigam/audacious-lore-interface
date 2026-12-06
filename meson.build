project('audacious-lore-interface', 'cpp',
  version: '0.0.1',
  default_options: ['cpp_std=c++17', 'warning_level=2'])

add_project_arguments(
  '-DEXPORT=__attribute__((visibility("default")))',
  '-DHAVE_GETTEXT',
  language: 'cpp',
)

qt6 = dependency('Qt6Widgets')
audacious = dependency('audacious')
audqt = declare_dependency(link_args: ['-laudqt'])

shared_module('loreui',
  files(
    'src/loreui.cc',
    'src/main_window.cc',
    'src/player_bridge.cc',
    'src/playlist_model.cc',
    'src/watch_log.cc',
    'src/theme.cc',
    'src/station_widgets.cc',
  ),
  name_prefix: '',
  dependencies: [qt6, audacious, audqt],
  install: true,
  install_dir: get_option('libdir') / 'audacious' / 'General',
)
