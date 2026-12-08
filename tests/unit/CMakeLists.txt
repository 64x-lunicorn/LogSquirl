# Add test cpp file
add_executable(logsquirl_tests
    abstractlogview_test.cpp
    allocator_test.cpp
    applicationplugins_test.cpp
    arrivalsduringstart_test.cpp
    ansicolorsequences_test.cpp
    backgroundrun_test.cpp
    chartextraction_test.cpp
    valuecount_test.cpp
    chartpanel_test.cpp
    chartplot_test.cpp
    chartwidget_test.cpp
    chartseries_test.cpp
    charttemplategenerator_test.cpp
    chartvalueproposal_test.cpp
    chipmunkimporter_test.cpp
    commandoutputdialog_test.cpp
    commandsource_test.cpp
    compressedlinestorage_test.cpp
    configuration_test.cpp
    crashreports_test.cpp
    csv_test.cpp
    csvexport_test.cpp
    csvexportdialog_test.cpp
    datalocation_test.cpp
    decorationsetup_test.cpp
    digestcoverage_test.cpp
    displayedlines_test.cpp
    encodingdecision_test.cpp
    encodingdetector_test.cpp
    fileassociations_test.cpp
    fileassociationchoice_test.cpp
    fieldterm_test.cpp
    macfileassociations_test.cpp
    windowsfileassociations_test.cpp
    fileholder_test.cpp
    fontutils_test.cpp
    fronttabactions_test.cpp
    spacing_test.cpp
    groupexchange_test.cpp
    hsregularexpression_test.cpp
    teamfolder_test.cpp
    teamfolderdialogs_test.cpp
    hyperscanruntime_test.cpp
    indexcache_test.cpp
    headerandtaildigests_test.cpp
    highlighterpresets_test.cpp
    indexedhash_test.cpp
    indexjobrule_test.cpp
    instancehandover_test.cpp
    jwtdecoder_test.cpp
    linedecorator_test.cpp
    logger_test.cpp
    linemapping_test.cpp
    linessaver_test.cpp
    linepositionarray_test.cpp
    linetypes_test.cpp
    formatrecognition_test.cpp
    jsonlogformat_test.cpp
    logfmtlogformat_test.cpp
    logfieldextractor_test.cpp
    logformatcatalog_test.cpp
    logformatparser_test.cpp
    logformattablemodel_test.cpp
    logtablehighlightdelegate_test.cpp
    logtableview_test.cpp
    logtableview_columnlayout_test.cpp
    logtableview_sort_test.cpp
    logtableview_matchesonly_test.cpp
    logformatfieldreader_test.cpp
    logviewinteractions_test.cpp
    logviewpainting_test.cpp
    logviewvaluenames_test.cpp
    showncolumns_test.cpp
    shown_widget_test.cpp
    valuenamescollection_test.cpp
    menu_test.cpp
    mergecontroller_test.cpp
    openfilehelper_test.cpp
    optionsdialog_test.cpp
    firststartfileassociationsdialog_test.cpp
    lostfileassociationshint_test.cpp
    overviewwidget_test.cpp
    patternmatcher_test.cpp
    plugindialog_test.cpp
    pluginhost_test.cpp
    pluginhost_contentclaim_test.cpp
    pluginregexlab_test.cpp
    pluginloader_test.cpp
    pluginmetadata_test.cpp
    pluginrepository_test.cpp
    pluginsdkexample_test.cpp
    pluginuiadapter_test.cpp
    sharedpluginuiport_test.cpp
    stdinpump_test.cpp
    quickfind_test.cpp
    quickfindmux_test.cpp
    loglinetext_test.cpp
    quickfindwidget_test.cpp
    regularexpression_test.cpp
    regularexpressionpattern_test.cpp
    regexlab_test.cpp
    rowmapping_test.cpp
    highlighter_colorline_test.cpp
    runnable_lambda_test.cpp
    searchdata_test.cpp
    searchfailure_test.cpp
    searchsession_test.cpp
    searchshutdown_test.cpp
    scratchpad_test.cpp
    settingspolicies_test.cpp
    singleinstance_test.cpp
    sparselineread_test.cpp
    tabbarstyle_test.cpp
    textencoding_test.cpp
    tableviewselection_test.cpp
    tablesortkeys_test.cpp
    theme_test.cpp
    keptsearches_test.cpp
    latestresultrunner_test.cpp
    timelookup_test.cpp
    timenavigation_test.cpp
    timestampreader_test.cpp
    viewportlayout_test.cpp
    viewset_test.cpp
    viewstatecodec_test.cpp
    wrappedstring_test.cpp
    wordrule_test.cpp
    tests_main.cpp
)

# logsquirl_ui passes every library the test cases use on PUBLIC: the
# highlighting, plugin and Log Format libraries directly, the utils library
# through the log data one, the logging library through the utils one and the
# settings library through the update check. Naming them here as well put four
# of the archives on the link line twice, and Apple's linker warns about a
# duplicate library since Xcode 15 (#450).
# kdsingleapp arrives through no library: the single-instance test drives
# the guard itself (#827).
target_link_libraries(logsquirl_tests logsquirl_ui kdsingleapp Catch2::Catch2 Qt6::Test test_utils)
set_target_properties(logsquirl_tests PROPERTIES AUTOMOC ON)

# The Options Dialog test needs the dialog's generated form header, and the
# dialog lists its languages from the application's resources (#108).
target_include_directories(logsquirl_tests PRIVATE
    "$<TARGET_PROPERTY:logsquirl_ui,BINARY_DIR>/logsquirl_ui_autogen/include")
# The Kept Searches test holds an index run back by the Index's lock, which
# the Log Data's private headers declare (#751).
target_include_directories(logsquirl_tests PRIVATE "${CMAKE_SOURCE_DIR}/src/logdata/src")
qt_add_resources(logsquirl_tests "optionsdialog_languages"
    PREFIX "/"
    BASE "${CMAKE_SOURCE_DIR}/src/app"
    FILES "${CMAKE_SOURCE_DIR}/src/app/i18n/Languages.xml")

# The painting test reads its font and golden images from the source tree,
# and rewrites the golden images there when asked to (#135).
target_compile_definitions(logsquirl_tests PRIVATE
    LOGSQUIRL_PAINTING_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/painting"
    LOGSQUIRL_CONFIGURATION_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data/configuration")

# The Plugin UI Port test loads a real plugin library that hands its host
# callback table back to the test (#175).
add_library(logsquirl_ui_port_probe MODULE plugins/uiportprobe.cpp)
# Its source is the project's own, so it is compiled with the project's
# warnings and options like every other target of it (#451).
target_link_libraries(logsquirl_ui_port_probe PRIVATE project_options project_warnings)
target_include_directories(logsquirl_ui_port_probe PRIVATE "${CMAKE_SOURCE_DIR}/src/plugins/include")
set_target_properties(logsquirl_ui_port_probe PROPERTIES CXX_VISIBILITY_PRESET hidden)
add_dependencies(logsquirl_tests logsquirl_ui_port_probe)
target_compile_definitions(logsquirl_tests PRIVATE
    LOGSQUIRL_UI_PORT_PROBE_PATH="$<TARGET_FILE:logsquirl_ui_port_probe>")

# The same probe built against the plugin header as LogSquirl 26.10 published
# it, before the API grew: such a plugin loads and runs unchanged (#662).
add_library(logsquirl_ui_port_probe_api1 MODULE plugins/uiportprobe.cpp)
target_link_libraries(logsquirl_ui_port_probe_api1 PRIVATE project_options project_warnings)
target_include_directories(logsquirl_ui_port_probe_api1
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/plugins/api1")
set_target_properties(logsquirl_ui_port_probe_api1 PROPERTIES CXX_VISIBILITY_PRESET hidden)
add_dependencies(logsquirl_tests logsquirl_ui_port_probe_api1)
target_compile_definitions(logsquirl_tests PRIVATE
    LOGSQUIRL_UI_PORT_PROBE_API1_PATH="$<TARGET_FILE:logsquirl_ui_port_probe_api1>")

# The same probe built against the plugin header as LogSquirl 26.12.0
# published it, with the functions 26.11 and 26.12 added: such a plugin loads,
# runs and finds those functions unchanged (#863).
add_library(logsquirl_ui_port_probe_api2612 MODULE plugins/uiportprobe.cpp)
target_link_libraries(logsquirl_ui_port_probe_api2612 PRIVATE project_options project_warnings)
target_include_directories(logsquirl_ui_port_probe_api2612
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/plugins/api2612")
set_target_properties(logsquirl_ui_port_probe_api2612 PROPERTIES CXX_VISIBILITY_PRESET hidden)
add_dependencies(logsquirl_tests logsquirl_ui_port_probe_api2612)
target_compile_definitions(logsquirl_tests PRIVATE
    LOGSQUIRL_UI_PORT_PROBE_API2612_PATH="$<TARGET_FILE:logsquirl_ui_port_probe_api2612>")

# A plugin that opens the Regex Lab and hears what the user applied (#662).
add_library(logsquirl_regex_lab_plugin MODULE plugins/regexlabplugin.cpp)
target_link_libraries(logsquirl_regex_lab_plugin PRIVATE project_options project_warnings)
target_include_directories(logsquirl_regex_lab_plugin PRIVATE "${CMAKE_SOURCE_DIR}/src/plugins/include")
set_target_properties(logsquirl_regex_lab_plugin PROPERTIES CXX_VISIBILITY_PRESET hidden)
add_dependencies(logsquirl_tests logsquirl_regex_lab_plugin)
target_compile_definitions(logsquirl_tests PRIVATE
    LOGSQUIRL_REGEX_LAB_PLUGIN_PATH="$<TARGET_FILE:logsquirl_regex_lab_plugin>")

# The Plugin Loader test loads one library per way a plugin can fail to load,
# and one that loads (#444). They are built from one source, each with one
# definition that breaks one thing.
foreach(variant IN ITEMS
    NO_GET_INFO NO_INIT INIT_EX_ONLY NO_SHUTDOWN NULL_INFO BAD_API_VERSION INIT_FAILS
    CONVERTER)
  string(TOLOWER "${variant}" variant_lower)
  set(fixture_target "logsquirl_loader_fixture_${variant_lower}")
  add_library(${fixture_target} MODULE plugins/loaderfixture.cpp)
  target_link_libraries(${fixture_target} PRIVATE project_options project_warnings)
  target_include_directories(${fixture_target} PRIVATE "${CMAKE_SOURCE_DIR}/src/plugins/include")
  target_compile_definitions(${fixture_target} PRIVATE LOADER_FIXTURE_${variant}=1)
  set_target_properties(${fixture_target} PROPERTIES CXX_VISIBILITY_PRESET hidden)
  add_dependencies(logsquirl_tests ${fixture_target})
  target_compile_definitions(logsquirl_tests PRIVATE
      LOGSQUIRL_LOADER_FIXTURE_${variant}_PATH="$<TARGET_FILE:${fixture_target}>")
endforeach()
# A CONVERTER fixture that is otherwise complete also stands for a good plugin.

# A converter plugin whose Conversion the tests hold, watch, cancel and unload
# meanwhile (#795): once with convert_ex, as a plugin of kind "ui" that
# converts all the same, and once with the plain convert only. The UI tests
# load the same two libraries.
foreach(probe_target IN ITEMS logsquirl_convert_probe logsquirl_convert_probe_plain)
  add_library(${probe_target} MODULE plugins/convertprobe.cpp)
  target_link_libraries(${probe_target} PRIVATE project_options project_warnings)
  target_include_directories(${probe_target} PRIVATE "${CMAKE_SOURCE_DIR}/src/plugins/include")
  set_target_properties(${probe_target} PROPERTIES CXX_VISIBILITY_PRESET hidden)
  add_dependencies(logsquirl_tests ${probe_target})
endforeach()
target_compile_definitions(logsquirl_convert_probe_plain PRIVATE CONVERT_PROBE_PLAIN=1)
target_compile_definitions(logsquirl_tests PRIVATE
    LOGSQUIRL_CONVERT_PROBE_PATH="$<TARGET_FILE:logsquirl_convert_probe>"
    LOGSQUIRL_CONVERT_PROBE_PLAIN_PATH="$<TARGET_FILE:logsquirl_convert_probe_plain>")

# The convert probe built against the plugin header as LogSquirl 26.12.0
# published it, before a converter claimed a file by its content: it converts
# by its extension as before, and no content check asks it (#861).
add_library(logsquirl_convert_probe_api2612 MODULE plugins/convertprobe.cpp)
target_link_libraries(logsquirl_convert_probe_api2612 PRIVATE project_options project_warnings)
target_include_directories(logsquirl_convert_probe_api2612
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/plugins/api2612")
set_target_properties(logsquirl_convert_probe_api2612 PROPERTIES CXX_VISIBILITY_PRESET hidden)
add_dependencies(logsquirl_tests logsquirl_convert_probe_api2612)
target_compile_definitions(logsquirl_tests PRIVATE
    LOGSQUIRL_CONVERT_PROBE_API2612_PATH="$<TARGET_FILE:logsquirl_convert_probe_api2612>")

# Two converter plugins that claim a file by its content, whose check the
# tests hold, watch and unload meanwhile (#861): probe B's id comes after
# probe A's, and the two list some extensions alike. The UI tests load the
# same two libraries.
foreach(probe_target IN ITEMS logsquirl_claim_probe_a logsquirl_claim_probe_b)
  add_library(${probe_target} MODULE plugins/claimprobe.cpp)
  target_link_libraries(${probe_target} PRIVATE project_options project_warnings)
  target_include_directories(${probe_target} PRIVATE "${CMAKE_SOURCE_DIR}/src/plugins/include")
  set_target_properties(${probe_target} PROPERTIES CXX_VISIBILITY_PRESET hidden)
  add_dependencies(logsquirl_tests ${probe_target})
endforeach()
target_compile_definitions(logsquirl_claim_probe_b PRIVATE CLAIM_PROBE_B=1)
target_compile_definitions(logsquirl_tests PRIVATE
    LOGSQUIRL_CLAIM_PROBE_A_PATH="$<TARGET_FILE:logsquirl_claim_probe_a>"
    LOGSQUIRL_CLAIM_PROBE_B_PATH="$<TARGET_FILE:logsquirl_claim_probe_b>")

# A data source plugin whose thread pushes lines until its shutdown returns:
# the tests unload it, stop its stream and let the host go while its lines
# arrive (#821).
add_library(logsquirl_stream_probe MODULE plugins/streamprobe.cpp)
target_link_libraries(logsquirl_stream_probe PRIVATE project_options project_warnings)
target_include_directories(logsquirl_stream_probe PRIVATE "${CMAKE_SOURCE_DIR}/src/plugins/include")
set_target_properties(logsquirl_stream_probe PROPERTIES CXX_VISIBILITY_PRESET hidden)
add_dependencies(logsquirl_tests logsquirl_stream_probe)
target_compile_definitions(logsquirl_tests PRIVATE
    LOGSQUIRL_STREAM_PROBE_PATH="$<TARGET_FILE:logsquirl_stream_probe>")

# The same probe built against the plugin header as LogSquirl 26.12.0
# published it, before a data source heard when its stream starts and stops:
# it starts and stops as before (#855).
add_library(logsquirl_stream_probe_api2612 MODULE plugins/streamprobe.cpp)
target_link_libraries(logsquirl_stream_probe_api2612 PRIVATE project_options project_warnings)
target_include_directories(logsquirl_stream_probe_api2612
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/plugins/api2612")
set_target_properties(logsquirl_stream_probe_api2612 PROPERTIES CXX_VISIBILITY_PRESET hidden)
add_dependencies(logsquirl_tests logsquirl_stream_probe_api2612)
target_compile_definitions(logsquirl_tests PRIVATE
    LOGSQUIRL_STREAM_PROBE_API2612_PATH="$<TARGET_FILE:logsquirl_stream_probe_api2612>")

# A data source plugin that exports logsquirl_datasource_start and
# logsquirl_datasource_stop and writes down when the host calls them (#855).
add_library(logsquirl_lifecycle_probe MODULE plugins/lifecycleprobe.cpp)
target_link_libraries(logsquirl_lifecycle_probe PRIVATE project_options project_warnings)
target_include_directories(logsquirl_lifecycle_probe PRIVATE "${CMAKE_SOURCE_DIR}/src/plugins/include")
set_target_properties(logsquirl_lifecycle_probe PROPERTIES CXX_VISIBILITY_PRESET hidden)
add_dependencies(logsquirl_tests logsquirl_lifecycle_probe)
target_compile_definitions(logsquirl_tests PRIVATE
    LOGSQUIRL_LIFECYCLE_PROBE_PATH="$<TARGET_FILE:logsquirl_lifecycle_probe>")

# On Windows a plugin finds the libraries it ships next to it. The fixture
# imports a library that is built into a directory of its own, so neither the
# test's directory nor PATH has it; the test copies both into a plugin
# directory.
if(WIN32)
  add_library(logsquirl_loader_fixture_dependency SHARED plugins/loaderfixturedependency.cpp)
  target_link_libraries(logsquirl_loader_fixture_dependency PRIVATE project_options project_warnings)
  set_target_properties(logsquirl_loader_fixture_dependency PROPERTIES
      RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/loader-fixture-dependency")

  add_library(logsquirl_loader_fixture_needs_dependency MODULE plugins/loaderfixture.cpp)
  target_link_libraries(logsquirl_loader_fixture_needs_dependency
      PRIVATE project_options project_warnings logsquirl_loader_fixture_dependency)
  target_include_directories(logsquirl_loader_fixture_needs_dependency
      PRIVATE "${CMAKE_SOURCE_DIR}/src/plugins/include")
  target_compile_definitions(logsquirl_loader_fixture_needs_dependency
      PRIVATE LOADER_FIXTURE_NEEDS_DEPENDENCY=1)

  add_dependencies(logsquirl_tests logsquirl_loader_fixture_needs_dependency)
  target_compile_definitions(logsquirl_tests PRIVATE
      LOGSQUIRL_LOADER_FIXTURE_NEEDS_DEPENDENCY_PATH="$<TARGET_FILE:logsquirl_loader_fixture_needs_dependency>"
      LOGSQUIRL_LOADER_FIXTURE_DEPENDENCY_PATH="$<TARGET_FILE:logsquirl_loader_fixture_dependency>")
endif()

# The example plugin of the plugin developer guide is built with the guide's
# own CMakeLists.txt against the current header, and the Plugin Host test loads
# it with the guide's own plugin.json (#598). Like every other target of the
# project it builds with the project's warnings and options (#451).
set(LOGSQUIRL_SDK_DIR "${CMAKE_SOURCE_DIR}/src/plugins/include")
add_subdirectory("${CMAKE_SOURCE_DIR}/docs/plugin-sdk/my_plugin"
                 "${CMAKE_CURRENT_BINARY_DIR}/plugin-sdk-example")
target_link_libraries(my_plugin PRIVATE project_options project_warnings)
add_dependencies(logsquirl_tests my_plugin)
target_compile_definitions(logsquirl_tests PRIVATE
    LOGSQUIRL_SDK_EXAMPLE_DIR="${CMAKE_SOURCE_DIR}/docs/plugin-sdk/my_plugin"
    LOGSQUIRL_SDK_EXAMPLE_PATH="$<TARGET_FILE:my_plugin>")

# Each test case is its own ctest test (#217). Its timeout is the one the whole
# executable had: the slowest case, the 10,000 Visual Lines scenario, takes a
# third of the suite in a Debug build and is slower under the sanitizers.
logsquirl_add_catch_tests(logsquirl_tests
    EXTRA_ARGS -platform offscreen
    TIMEOUT 120)

# A scrolled text view moves what it painted in device pixels, so the painting
# after a scroll is also compared with a full repaint at a device pixel ratio
# of 2 (#296).
# It runs through the same runner as the discovered cases, beside a settings
# file of its own and with TSan's reports sorted the same way (#482).
add_test(NAME logsquirl_tests_scrollrepaint_device_pixel_ratio_2
    COMMAND ${CMAKE_COMMAND} "-DTEST_BINARY=$<TARGET_FILE:logsquirl_tests>"
            -P "${CMAKE_SOURCE_DIR}/cmake/CatchTestDiscoveryRunTest.cmake"
            -- "[scrollrepaint]" -platform offscreen
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
set_tests_properties(logsquirl_tests_scrollrepaint_device_pixel_ratio_2 PROPERTIES
    ENVIRONMENT "QT_SCALE_FACTOR=2;LOGSQUIRL_EXPECT_DEVICE_PIXEL_RATIO=2"
    TIMEOUT 120)

# The Windows release chooses its Hyperscan DLL at run time (#281). The default
# run uses AVX2 where the runner has it; this one disables AVX2 and runs the
# Searches and regex tests again on the SSE4.2 build.
if(TARGET logsquirl_hyperscan_avx2)
  add_test(NAME logsquirl_tests_hyperscan_without_avx2
      COMMAND logsquirl_tests "[hyperscanruntime],[regex],[searchsession]" -platform offscreen
      WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
  set_tests_properties(logsquirl_tests_hyperscan_without_avx2 PROPERTIES
      ENVIRONMENT "LOGSQUIRL_HYPERSCAN_DISABLE_AVX2=1;LOGSQUIRL_EXPECT_HYPERSCAN_RUNTIME=sse4.2"
      TIMEOUT 300)
endif()

# The compression library is tested on its own, without the UI library or
# Qt Widgets (#169).
add_executable(logsquirl_compression_tests
    compression_tests_main.cpp
    archiveextraction_test.cpp
    decompressionbudget_test.cpp
    lz4device_test.cpp
    zstddevice_test.cpp
)

target_link_libraries(logsquirl_compression_tests logsquirl_compression Catch2::Catch2)

logsquirl_add_catch_tests(logsquirl_compression_tests TIMEOUT 60)

# The Plugin Catalog is tested on its own: it reads plugin manifests without
# loading a plugin library, the plugin host, or a Qt GUI (#178).
add_executable(logsquirl_plugin_catalog_tests
    plugin_catalog_tests_main.cpp
    plugincatalog_test.cpp
)

target_link_libraries(logsquirl_plugin_catalog_tests logsquirl_plugin_catalog Catch2::Catch2)

logsquirl_add_catch_tests(logsquirl_plugin_catalog_tests TIMEOUT 60)

# The update check decides its offer from the feed alone, without a network
# or a GUI (#306), and when it is due without a settings store (#389). How
# LogSquirl was installed is decided from a fake file system below a temporary
# directory, never from the machine running the test (#382).
add_executable(logsquirl_versioncheck_tests
    versioncheck_tests_main.cpp
    installoptout_test.cpp
    installsource_test.cpp
    releasepages_test.cpp
    updateoffer_test.cpp
    updateschedule_test.cpp
    versionchecker_test.cpp
)

target_link_libraries(logsquirl_versioncheck_tests logsquirl_versioncheck Catch2::Catch2)

logsquirl_add_catch_tests(logsquirl_versioncheck_tests TIMEOUT 60)

# The user guide is checked against the application: every key its Keyboard
# commands section names is a default key (#599). It needs the shortcut
# defaults only, from the settings library, and a QGuiApplication for the
# platform's standard keys.
add_executable(logsquirl_documentation_tests
    documentation_tests_main.cpp
    documentationkeys_test.cpp
)

target_link_libraries(logsquirl_documentation_tests logsquirl_settings Catch2::Catch2)
target_compile_definitions(logsquirl_documentation_tests PRIVATE
    LOGSQUIRL_DOCUMENTATION_FILE="${CMAKE_SOURCE_DIR}/DOCUMENTATION.md")

logsquirl_add_catch_tests(logsquirl_documentation_tests
    EXTRA_ARGS -platform offscreen
    TIMEOUT 60)

# The benchmark mode's report, clock and scenario registry are tested on their
# own, without the UI library or Qt Widgets (#666).
add_executable(logsquirl_benchmark_tests
    benchmark_tests_main.cpp
    appendlatency_test.cpp
    benchmarkreport_test.cpp
    benchmarkscenario_test.cpp
    frametimes_test.cpp
    inputlatency_test.cpp
    processwork_test.cpp
)

target_link_libraries(logsquirl_benchmark_tests logsquirl_benchmark Catch2::Catch2)

logsquirl_add_catch_tests(logsquirl_benchmark_tests TIMEOUT 60)
