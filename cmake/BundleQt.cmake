# The deb and the rpm bring the build's Qt along (#1034), so they install
# whatever Qt the distribution has, as the AppImage, the Windows installer and
# the macOS app do. Before, they declared the distribution's Qt with the build's
# version as the minimum (#226), which Ubuntu 24.04 (Qt 6.4) never met and
# Fedora 44 stopped meeting with Qt 6.12.
#
# The layout below CMAKE_INSTALL_PREFIX (/usr in the packages):
#
#   lib/logsquirl/logsquirl, logsquirl_grep, logsquirl_crashpad_handler
#   lib/logsquirl/qt.conf        Qt's plugins are in qtplugins/
#   lib/logsquirl/lib/           the Qt libraries and the ICU they were built with
#   lib/logsquirl/qtplugins/     Qt's plugins; LogSquirl's own plugins/ stays apart
#   bin/logsquirl, bin/logsquirl_grep   symlinks into lib/logsquirl
#
# The executables find the libraries through their RUNPATH $ORIGIN/lib, and
# the application its platform plugin through qt.conf beside its real path,
# which Qt reads from /proc/self/exe. No qt.conf goes into /usr/bin, where every
# Qt application of the system would read it.

include_guard(GLOBAL)

function(logsquirl_bundle_qt app)
  set(_appdir "${LOGSQUIRL_INSTALL_APPDIR}")
  set(_executables ${app} ${ARGN})

  set_target_properties(${_executables} PROPERTIES INSTALL_RPATH "$ORIGIN/lib")

  set(_additional "")
  foreach(_exe IN LISTS ARGN)
    string(APPEND _additional " \"${_appdir}/$<TARGET_FILE_NAME:${_exe}>\"")
  endforeach()

  # The deployment looks for the executables' libraries through their RUNPATH
  # $ORIGIN/lib alone, which holds no Qt yet: it found only what the plugins
  # need, and no Qt Widgets. So the Qt libraries they link to go there first,
  # and the deployment adds what those need, ICU among it, and the plugins.
  set(_qt_libraries "")
  foreach(_module IN ITEMS Core Gui Widgets Network Xml Concurrent DBus)
    if(TARGET Qt6::${_module})
      string(APPEND _qt_libraries " \"$<TARGET_FILE_DIR:Qt6::${_module}>/libQt6${_module}.so.6\"")
    endif()
  endforeach()
  install(
    CODE "
file(INSTALL${_qt_libraries}
  DESTINATION \"\${CMAKE_INSTALL_PREFIX}/${_appdir}/lib\"
  FOLLOW_SYMLINK_CHAIN
)
"
  )

  qt_generate_deploy_script(
    TARGET ${app}
    OUTPUT_SCRIPT _deploy_script
    CONTENT
      "
# GENERATE_QT_CONF writes qt.conf into QT_DEPLOY_BIN_DIR, not into BIN_DIR.
set(QT_DEPLOY_BIN_DIR \"${_appdir}\")
qt_deploy_runtime_dependencies(
  EXECUTABLE \"${_appdir}/$<TARGET_FILE_NAME:${app}>\"
  ADDITIONAL_EXECUTABLES${_additional}
  BIN_DIR \"${_appdir}\"
  LIB_DIR \"${_appdir}/lib\"
  PLUGINS_DIR \"${_appdir}/qtplugins\"
  INCLUDE_PLUGINS qxcb
  EXCLUDE_PLUGIN_TYPES egldeviceintegrations generic wayland-decoration-client wayland-graphics-integration-client wayland-shell-integration
  EXCLUDE_PLUGINS qvnc qoffscreen qminimal qminimalegl qlinuxfb qeglfs qvkkhrdisplay qgtk3
  GENERATE_QT_CONF
  NO_TRANSLATIONS
  NO_COMPILER_RUNTIME
  VERBOSE
)
"
  )
  install(SCRIPT "${_deploy_script}")

  # Of the platform plugins only xcb (and wayland, should the Qt have it) is
  # kept: LogSquirl needs no other, and the VNC one had an authentication
  # bypass (CVE-2026-79680, #514). The input device plugins and the EGL device
  # integrations serve only the platforms removed, and the GTK platform theme
  # would make the packages depend on GTK. The Wayland helper plugins serve
  # only a Wayland platform plugin the deployment does not bring; on a Wayland
  # desktop LogSquirl runs through XWayland.
  # The deploy script's CONTENT is evaluated once more on its way into the
  # script, so the pruning is a step of its own.
  install(
    CODE "
set(_root \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${_appdir}\")
set(_plugins \"\${_root}/qtplugins\")
file(GLOB _platforms \"\${_plugins}/platforms/*\")
foreach(_plugin IN LISTS _platforms)
  get_filename_component(_name \"\${_plugin}\" NAME)
  if(NOT _name STREQUAL \"libqxcb.so\" AND NOT _name MATCHES \"^libqwayland\")
    file(REMOVE \"\${_plugin}\")
  endif()
endforeach()
file(REMOVE_RECURSE \"\${_plugins}/generic\" \"\${_plugins}/egldeviceintegrations\")
if(NOT EXISTS \"\${_plugins}/platforms/libqwayland.so\")
  file(GLOB _wayland_helpers \"\${_plugins}/wayland-*\")
  file(REMOVE_RECURSE \${_wayland_helpers})
endif()
file(REMOVE \"\${_plugins}/platformthemes/libqgtk3.so\")
if(NOT EXISTS \"\${_plugins}/platforms/libqxcb.so\" OR NOT EXISTS \"\${_root}/qt.conf\")
  file(GLOB_RECURSE _deployed RELATIVE \"\${_root}\" \"\${_root}/*\")
  string(REPLACE \";\" \"\\n  \" _deployed \"\${_deployed}\")
  message(STATUS \"What the Qt deployment left in \${_root}:\\n  \${_deployed}\")
endif()
if(NOT EXISTS \"\${_plugins}/platforms/libqxcb.so\")
  message(FATAL_ERROR \"The Qt deployment brought no xcb platform plugin to \${_plugins}/platforms (#1034)\")
endif()
if(NOT EXISTS \"\${_root}/lib/libQt6Widgets.so.6\")
  message(FATAL_ERROR \"The Qt deployment brought no libQt6Widgets.so.6 to \${_root}/lib (#1034)\")
endif()
if(NOT EXISTS \"\${_root}/qt.conf\")
  message(FATAL_ERROR \"The Qt deployment wrote no qt.conf to \${_root} (#1034)\")
endif()
if(EXISTS \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}/qt.conf\")
  message(FATAL_ERROR \"The Qt deployment wrote a qt.conf into ${CMAKE_INSTALL_BINDIR}, which every Qt application there would read (#1034)\")
endif()
"
  )

  # The commands on the PATH are symlinks to the executables.
  file(RELATIVE_PATH _target "/${CMAKE_INSTALL_BINDIR}" "/${_appdir}")
  foreach(_exe IN LISTS _executables)
    install(
      CODE "
set(_bindir \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}\")
file(MAKE_DIRECTORY \"\${_bindir}\")
file(CREATE_LINK \"${_target}/$<TARGET_FILE_NAME:${_exe}>\" \"\${_bindir}/$<TARGET_FILE_NAME:${_exe}>\" SYMBOLIC)
"
    )
  endforeach()
endfunction()
