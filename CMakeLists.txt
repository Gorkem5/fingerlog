cmake_minimum_required(VERSION 3.16)
project(fingerlog LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_library(fingerlog_core
  src/csv.cpp
  src/align.cpp
  src/stats.cpp
  src/report.cpp
  src/trend.cpp
  src/suggest.cpp
  src/export.cpp
  src/session.cpp
)
target_compile_options(fingerlog_core PRIVATE -Wall -Wextra)

add_executable(fingerlog src/main.cpp)
target_link_libraries(fingerlog PRIVATE fingerlog_core)
target_compile_options(fingerlog PRIVATE -Wall -Wextra)

enable_testing()
add_executable(test_csv tests/test_csv.cpp)
target_link_libraries(test_csv PRIVATE fingerlog_core)
add_test(NAME csv COMMAND test_csv)

add_executable(test_align tests/test_align.cpp)
target_link_libraries(test_align PRIVATE fingerlog_core)
add_test(NAME align COMMAND test_align)

add_executable(test_stats tests/test_stats.cpp)
target_link_libraries(test_stats PRIVATE fingerlog_core)
add_test(NAME stats COMMAND test_stats)

add_executable(test_trend tests/test_trend.cpp)
target_link_libraries(test_trend PRIVATE fingerlog_core)
add_test(NAME trend COMMAND test_trend)

add_executable(test_suggest tests/test_suggest.cpp)
target_link_libraries(test_suggest PRIVATE fingerlog_core)
add_test(NAME suggest COMMAND test_suggest)

add_executable(test_export tests/test_export.cpp)
target_link_libraries(test_export PRIVATE fingerlog_core)
add_test(NAME export COMMAND test_export)

# run the real binary on the sample log
add_test(NAME smoke_check
  COMMAND fingerlog check ${CMAKE_SOURCE_DIR}/data/sample_sessions.csv)
set_tests_properties(smoke_check PROPERTIES PASS_REGULAR_EXPRESSION "570 items ok, 0 rejected")
add_test(NAME smoke_explain
  COMMAND fingerlog explain ${CMAKE_SOURCE_DIR}/data/sample_sessions.csv)
add_test(NAME smoke_report
  COMMAND fingerlog report ${CMAKE_SOURCE_DIR}/data/sample_sessions.csv --learner mira)
set_tests_properties(smoke_report PROPERTIES PASS_REGULAR_EXPRESSION "letter  tries")
add_test(NAME smoke_weekly
  COMMAND fingerlog weekly ${CMAKE_SOURCE_DIR}/data/sample_sessions.csv --learner tomas)
set_tests_properties(smoke_weekly PROPERTIES PASS_REGULAR_EXPRESSION "2026-09-21")
add_test(NAME smoke_suggest
  COMMAND fingerlog suggest ${CMAKE_SOURCE_DIR}/data/sample_sessions.csv
          ${CMAKE_SOURCE_DIR}/data/words.txt --learner mira --top 8)
set_tests_properties(smoke_suggest PROPERTIES PASS_REGULAR_EXPRESSION "weak:")
add_test(NAME smoke_json
  COMMAND fingerlog report ${CMAKE_SOURCE_DIR}/data/sample_sessions.csv --learner tomas --format json)
set_tests_properties(smoke_json PROPERTIES PASS_REGULAR_EXPRESSION "\"letters\": \\[")
add_test(NAME smoke_csv
  COMMAND fingerlog weekly ${CMAKE_SOURCE_DIR}/data/sample_sessions.csv --format csv)
set_tests_properties(smoke_csv PROPERTIES PASS_REGULAR_EXPRESSION "group,items,letter_accuracy")
add_test(NAME smoke_speed
  COMMAND fingerlog speed ${CMAKE_SOURCE_DIR}/data/sample_sessions.csv)
add_test(NAME smoke_confusions
  COMMAND fingerlog confusions ${CMAKE_SOURCE_DIR}/data/sample_sessions.csv --top 5)

add_test(NAME cli_top
  COMMAND ${CMAKE_COMMAND}
          -DAPP=$<TARGET_FILE:fingerlog>
          -DLOG=${CMAKE_SOURCE_DIR}/data/sample_sessions.csv
          -DWORDS=${CMAKE_SOURCE_DIR}/data/words.txt
          -P ${CMAKE_SOURCE_DIR}/tests/test_top.cmake)
