cmake_minimum_required(VERSION 3.20)
project(opforge_v4a_v3_9_compatibility NONE)

enable_testing()

get_filename_component(V4A_REPOSITORY_ROOT
                       "${CMAKE_CURRENT_LIST_DIR}/../.." ABSOLUTE)
set(V4A_FROZEN_REFERENCE "math-core-v3.9.0-hardened" CACHE STRING
    "Frozen V3.9 Git reference used by the compatibility harness")
set(V4A_FROZEN_COMMIT "4a737709000afa279ed582726ab928a19599c5df" CACHE STRING
    "Expected commit for the frozen V3.9 reference")

add_test(
  NAME opforge_v4a_v3_9_frozen_suite
  COMMAND "${CMAKE_COMMAND}" -E env sh
          "${CMAKE_CURRENT_SOURCE_DIR}/run_frozen_suite.sh"
          --repository "${V4A_REPOSITORY_ROOT}"
          --reference "${V4A_FROZEN_REFERENCE}"
          --commit "${V4A_FROZEN_COMMIT}"
          --output "${CMAKE_CURRENT_BINARY_DIR}/v3_9_results.tsv")
set_tests_properties(opforge_v4a_v3_9_frozen_suite
                     PROPERTIES WORKING_DIRECTORY "${V4A_REPOSITORY_ROOT}")
