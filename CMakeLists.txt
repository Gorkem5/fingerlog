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
