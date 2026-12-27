add_library(
  logsquirl_logdata STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include/abstractlogdata.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/ansicolorsequences.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/backgroundrun.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/compressedlinestorage.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/displayedlines.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/encodingdetector.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/linepositionarray.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/loadingstatus.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/logdata.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/logdatametatypes.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/tbbworkersjoinedatexit.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/indexjob.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/indexjobrunner.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/logdataoperation.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/logdataworker.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/logfiltereddata.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/logfiltereddataworker.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/loglinereader.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/loglinetext.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/matchesdelta.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/searchblocksource.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/runid.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/searchresults.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/searchsession.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/searchsessionstate.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/seekablefile.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/sparselineread.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/linetypes.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/fileholder.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/filedigest.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/indexcache.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/headerandtaildigests.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/indexedhash.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/digestcoverage.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/encodingdecision.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/readablesize.h
  ${CMAKE_CURRENT_SOURCE_DIR}/src/abstractlogdata.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/ansicolorsequences.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/backgroundrun.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/compressedlinestorage.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/displayedlines.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/encodingdetector.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/logdata.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/logdatametatypes.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/logdataoperation.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/logdataworker.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/tbbworkersjoinedatexit.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/logfiltereddata.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/logfiltereddataworker.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/loglinereader.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/loglinetext.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/searchsession.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/seekablefile.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/sparselineread.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/fileholder.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/filedigest.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/indexcache.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/headerandtaildigests.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/indexedhash.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/digestcoverage.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/encodingdecision.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/indexingblocks.h
  ${CMAKE_CURRENT_SOURCE_DIR}/src/indexoperation.h
  ${CMAKE_CURRENT_SOURCE_DIR}/src/indexingblocks.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/readablesize.cpp
  src/filedigest.cpp
)

set_target_properties(logsquirl_logdata PROPERTIES AUTOMOC ON)

target_include_directories(logsquirl_logdata PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_definitions(logsquirl_logdata PUBLIC "-DQT_NO_KEYWORDS")

# Deliberately not logsquirl_settings: indexing, searching, the Index
# cache and file opening are all handed their Policies and read no setting
# themselves, so an ambient read from in here is a link error rather than
# something a reviewer has to catch (#94).
target_link_libraries(
  logsquirl_logdata
  PUBLIC project_options
         project_warnings
         logsquirl_policies
         logsquirl_utils
         logsquirl_textencoding
         logsquirl_regex
         logsquirl_filewatch_port
         Qt${QT_VERSION_MAJOR}::Core
         roaring
         roaring-headers-cpp
         roaring-headers
         type_safe
         logsquirl_uchardet_wrapper
         kdtoolbox
         robin_hood
         simdutf
         streamvbyte
         logsquirl_mimalloc_wrapper
)

# TBB runs the indexing and search graphs inside the .cpp files only; no
# public header includes it, so nothing that uses the log data library gets
# it from here (#168). tests/logdata_public_headers_no_tbb.cmake guards that.
target_link_libraries(logsquirl_logdata PRIVATE xxhash tbb)
