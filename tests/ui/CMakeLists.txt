set(UI_TEST_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/qtests_main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/keyboard_modifiers_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/filewatcher_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/logview_font_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/filteredviewscrolling_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/filteredviewquickfind_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/filteredviewsave_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/filteredviewcsvexport_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/filteredviewselection_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/marknavigation_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/jumptolinenumber_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/overview_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/crawlerwidget_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/searchlinewidget_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/crawlerwidget_formatrecognition_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/policy_change_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/session_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/logfileprovenance_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/sessionfile_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/archivemember_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/archivecontroller_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tabbedcrawlerwidget_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mergedialog_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/recentandfavoritescontroller_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/settings_during_run_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/default_encoding_check_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/command_palette_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/filterspanel_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/soloselection_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/sidebartab_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/valuenames_ui_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/namevalue_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/theme_switch_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/applicationplugins_window_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/pluginlogformats_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugingroups_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/highlightersdialog_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/highlightthis_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/addpredefinedfilter_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/addfilterhighlight_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/window_collections_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/chartthisvalue_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/grouplist_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/groupchooser_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/addtogroupdialogs_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dialog_queued_work_test.cpp

    ${CMAKE_CURRENT_SOURCE_DIR}/theme_screenshots_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/sidebar_layout_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/sidebar_dock_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/overviewwidget_theme_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/viewportmargins_theme_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/radiobutton_slider_theme_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/checkbox_theme_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/shortcuts_table_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/theme_chrome_colors_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/theme_color_labels_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/theme_geometry_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/button_kinds_theme_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/dialog_button_rules_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/text_roles_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/groupdialogcolumns_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/group_dialog_enter_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/welcomedashboard_layout_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/starrequest_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/modal_paths_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mainwindow_tabs_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mainwindow_load_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/menubar_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mainwindow_actions_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/regexlab_window_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/predefinedfiltersetedit_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/regexlab_editors_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/regexlab_searchline_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/fieldterm_searchline_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin_loglines_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin_encoding_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin_logfile_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin_logfields_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin_menu_actions_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin_context_menu_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin_marks_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plugin_conversion_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tableview_follow_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tableview_line_status_theme_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/plaintext_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/menuentryname_test.cpp
)

if(NOT APPLE)
    LIST(APPEND UI_TEST_SOURCES  ${CMAKE_CURRENT_SOURCE_DIR}/mainwindow_test.cpp)
endif()

# theme_switch_test checks the icons a Theme switch loads.
list(APPEND UI_TEST_SOURCES
    ${CMAKE_SOURCE_DIR}/src/app/logsquirl.qrc
    ${CMAKE_SOURCE_DIR}/Resources/themes.qrc)

add_executable(logsquirl_itests ${UI_TEST_SOURCES} ${BACKWARD_ENABLE})

# The TBB library and logsquirl_utils arrive through logsquirl_ui; naming
# them here as well put both archives on the link line twice (#450). The
# engine's tests that pin TBB's concurrency have a binary of their own
# (tests/logdata, #554).
target_link_libraries(logsquirl_itests logsquirl_ui logsquirl_filewatch Catch2::Catch2 Qt6::Test test_utils)
set_target_properties(logsquirl_itests PROPERTIES AUTOMOC ON AUTORCC ON)
# theme_switch_test opens dialogs whose headers include uic-generated headers.
target_include_directories(logsquirl_itests PRIVATE
    $<TARGET_PROPERTY:logsquirl_ui,BINARY_DIR>/logsquirl_ui_autogen/include)

# The plugins load once per application, after the first window shows (#303):
# a slow converter plugin built for the test shows that a Log File opened
# before it loaded still goes through it.
add_library(logsquirl_test_slow_converter MODULE plugins/slowconverter.cpp)
# Its source is the project's own, so it is compiled with the project's
# warnings and options like every other target of it (#451). The warnings
# carry the /wd4996 that lets the plugin read its delay with std::getenv: it
# links no Qt, so qEnvironmentVariable is not open to it.
target_link_libraries(logsquirl_test_slow_converter PRIVATE project_options project_warnings)
target_include_directories(logsquirl_test_slow_converter PRIVATE "${CMAKE_SOURCE_DIR}/src/plugins/include")
set_target_properties(logsquirl_test_slow_converter PROPERTIES CXX_VISIBILITY_PRESET hidden)
add_dependencies(logsquirl_itests logsquirl_test_slow_converter)
target_compile_definitions(logsquirl_itests PRIVATE
    LOGSQUIRL_TEST_SLOW_CONVERTER_PATH="$<TARGET_FILE:logsquirl_test_slow_converter>")

# A plugin that goes to a Log Line and reads the selected Log Lines of the tab
# in front (#663).
add_library(logsquirl_test_log_lines_plugin MODULE plugins/loglinesplugin.cpp)
target_link_libraries(logsquirl_test_log_lines_plugin PRIVATE project_options project_warnings)
target_include_directories(logsquirl_test_log_lines_plugin PRIVATE "${CMAKE_SOURCE_DIR}/src/plugins/include")
set_target_properties(logsquirl_test_log_lines_plugin PROPERTIES CXX_VISIBILITY_PRESET hidden)
add_dependencies(logsquirl_itests logsquirl_test_log_lines_plugin)
target_compile_definitions(logsquirl_itests PRIVATE
    LOGSQUIRL_TEST_LOG_LINES_PLUGIN_PATH="$<TARGET_FILE:logsquirl_test_log_lines_plugin>")

# A plugin that reads the Encoding of a Log File and hears of its changes
# (#803).
add_library(logsquirl_test_encoding_plugin MODULE plugins/encodingplugin.cpp)
target_link_libraries(logsquirl_test_encoding_plugin PRIVATE project_options project_warnings)
target_include_directories(logsquirl_test_encoding_plugin PRIVATE "${CMAKE_SOURCE_DIR}/src/plugins/include")
set_target_properties(logsquirl_test_encoding_plugin PROPERTIES CXX_VISIBILITY_PRESET hidden)
add_dependencies(logsquirl_itests logsquirl_test_encoding_plugin)
target_compile_definitions(logsquirl_itests PRIVATE
    LOGSQUIRL_TEST_ENCODING_PLUGIN_PATH="$<TARGET_FILE:logsquirl_test_encoding_plugin>")

# A plugin that registers menu items with an id and removes them again (#857).
add_library(logsquirl_test_menu_actions_plugin MODULE plugins/menuactionsplugin.cpp)
target_link_libraries(logsquirl_test_menu_actions_plugin PRIVATE project_options project_warnings)
target_include_directories(logsquirl_test_menu_actions_plugin PRIVATE "${CMAKE_SOURCE_DIR}/src/plugins/include")
set_target_properties(logsquirl_test_menu_actions_plugin PROPERTIES CXX_VISIBILITY_PRESET hidden)
add_dependencies(logsquirl_itests logsquirl_test_menu_actions_plugin)
target_compile_definitions(logsquirl_itests PRIVATE
    LOGSQUIRL_TEST_MENU_ACTIONS_PLUGIN_PATH="$<TARGET_FILE:logsquirl_test_menu_actions_plugin>")

# A plugin that adds items to the context menu of the Log Lines (#859).
add_library(logsquirl_test_context_menu_plugin MODULE plugins/contextmenuplugin.cpp)
target_link_libraries(logsquirl_test_context_menu_plugin PRIVATE project_options project_warnings)
target_include_directories(logsquirl_test_context_menu_plugin PRIVATE "${CMAKE_SOURCE_DIR}/src/plugins/include")
set_target_properties(logsquirl_test_context_menu_plugin PROPERTIES CXX_VISIBILITY_PRESET hidden)
add_dependencies(logsquirl_itests logsquirl_test_context_menu_plugin)
target_compile_definitions(logsquirl_itests PRIVATE
    LOGSQUIRL_TEST_CONTEXT_MENU_PLUGIN_PATH="$<TARGET_FILE:logsquirl_test_context_menu_plugin>")

# A plugin that reads the Log Lines of an open Log File by path, on any
# thread, and hears when they change (#858), and reads their fields (#867).
add_library(logsquirl_test_log_file_plugin MODULE plugins/logfileplugin.cpp)
target_link_libraries(logsquirl_test_log_file_plugin PRIVATE project_options project_warnings)
target_include_directories(logsquirl_test_log_file_plugin PRIVATE "${CMAKE_SOURCE_DIR}/src/plugins/include")
set_target_properties(logsquirl_test_log_file_plugin PROPERTIES CXX_VISIBILITY_PRESET hidden)
add_dependencies(logsquirl_itests logsquirl_test_log_file_plugin)
target_compile_definitions(logsquirl_itests PRIVATE
    LOGSQUIRL_TEST_LOG_FILE_PLUGIN_PATH="$<TARGET_FILE:logsquirl_test_log_file_plugin>")

# A plugin that sets, removes and reads the Marks of an open Log File (#866).
add_library(logsquirl_test_marks_plugin MODULE plugins/marksplugin.cpp)
target_link_libraries(logsquirl_test_marks_plugin PRIVATE project_options project_warnings)
target_include_directories(logsquirl_test_marks_plugin PRIVATE "${CMAKE_SOURCE_DIR}/src/plugins/include")
set_target_properties(logsquirl_test_marks_plugin PROPERTIES CXX_VISIBILITY_PRESET hidden)
add_dependencies(logsquirl_itests logsquirl_test_marks_plugin)
target_compile_definitions(logsquirl_itests PRIVATE
    LOGSQUIRL_TEST_MARKS_PLUGIN_PATH="$<TARGET_FILE:logsquirl_test_marks_plugin>")

# The converter plugins of the unit tests, whose Conversion a test holds and
# cancels: one with convert_ex, of kind "ui", and one with the plain convert
# only (#795).
add_dependencies(logsquirl_itests logsquirl_convert_probe logsquirl_convert_probe_plain)
target_compile_definitions(logsquirl_itests PRIVATE
    LOGSQUIRL_CONVERT_PROBE_PATH="$<TARGET_FILE:logsquirl_convert_probe>"
    LOGSQUIRL_CONVERT_PROBE_PLAIN_PATH="$<TARGET_FILE:logsquirl_convert_probe_plain>")

# The converter plugins of the unit tests that claim a file by its content
# (#861).
add_dependencies(logsquirl_itests logsquirl_claim_probe_a logsquirl_claim_probe_b)
target_compile_definitions(logsquirl_itests PRIVATE
    LOGSQUIRL_CLAIM_PROBE_A_PATH="$<TARGET_FILE:logsquirl_claim_probe_a>"
    LOGSQUIRL_CLAIM_PROBE_B_PATH="$<TARGET_FILE:logsquirl_claim_probe_b>")

# The data source plugin of the unit tests that writes down when its stream
# starts and stops, and ends its own stream when the test asks: started from
# the Sources menu again once it did (#871).
add_dependencies(logsquirl_itests logsquirl_lifecycle_probe)
target_compile_definitions(logsquirl_itests PRIVATE
    LOGSQUIRL_LIFECYCLE_PROBE_PATH="$<TARGET_FILE:logsquirl_lifecycle_probe>")

# theme_screenshots_test copies the demo log from test_data/ (#253).
target_compile_definitions(logsquirl_itests PRIVATE LOGSQUIRL_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

add_backward(logsquirl_itests)

# Each test case is its own ctest test; the timeout stops a hanging case (e.g.
# on an unexpected modal dialog) and names it (#217).
logsquirl_add_catch_tests(logsquirl_itests
    EXTRA_ARGS -platform offscreen
    TIMEOUT 120)