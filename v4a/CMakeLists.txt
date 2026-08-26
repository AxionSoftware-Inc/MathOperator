cmake_minimum_required(VERSION 3.20)
project(opforge_v4a LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(OPFORGE_V4A_BUILD_TESTS "Build V4-A tests" ON)

add_library(opforge_v4a_algebra src/algebra.cpp)
target_include_directories(opforge_v4a_algebra PUBLIC include)
target_compile_options(opforge_v4a_algebra PRIVATE -Wall -Wextra -Wpedantic)

if(OPFORGE_V4A_BUILD_TESTS)
  enable_testing()
  add_executable(opforge_v4a_algebra_tests tests/algebra_tests.cpp)
  target_link_libraries(opforge_v4a_algebra_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_algebra_tests COMMAND opforge_v4a_algebra_tests)

  add_executable(opforge_v4a_external_type_only ../external/opforge_v4a/type_only_pass.cpp)
  target_link_libraries(opforge_v4a_external_type_only PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_external_type_only COMMAND opforge_v4a_external_type_only)
endif()
