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

add_test(
  NAME opforge_v4a_v3_9_reference_integrity
  COMMAND "${CMAKE_COMMAND}" -E env sh
          "${CMAKE_CURRENT_SOURCE_DIR}/run_reference_integrity.sh"
          --repository "${V4A_REPOSITORY_ROOT}"
          --reference "${V4A_FROZEN_REFERENCE}"
          --commit "${V4A_FROZEN_COMMIT}"
          --original-reference "math-core-v3.9.0"
          --original-commit "c6da3b83ebea12903e7fd52b1bde4e3568242abd"
          --common-ancestor "c6da3b83ebea12903e7fd52b1bde4e3568242abd"
          --output "${CMAKE_CURRENT_BINARY_DIR}/reference_integrity.tsv")
set_tests_properties(opforge_v4a_v3_9_reference_integrity
                     PROPERTIES WORKING_DIRECTORY "${V4A_REPOSITORY_ROOT}")

set(V4A_X_SUITE_EXECUTABLE
    "${V4A_REPOSITORY_ROOT}/build-v4a-a10/opforge_v4a_external_full_suite"
    CACHE FILEPATH "Built V4-A X01-X12 external runner")
set(V4A_HARD_SUITE_EXECUTABLE
    "${V4A_REPOSITORY_ROOT}/build-v4a-a10/opforge_v4a_external_batch4_hard"
    CACHE FILEPATH "Built V4-A hard-batch external runner")

add_test(
  NAME opforge_v4a_v3_9_outcome_parity
  COMMAND "${CMAKE_COMMAND}" -E env sh
          "${CMAKE_CURRENT_SOURCE_DIR}/compare_outcomes.sh"
          --repository "${V4A_REPOSITORY_ROOT}"
          --reference "${V4A_FROZEN_REFERENCE}"
          --commit "${V4A_FROZEN_COMMIT}"
          --v4-x "${V4A_X_SUITE_EXECUTABLE}"
          --v4-hard "${V4A_HARD_SUITE_EXECUTABLE}"
          --output "${CMAKE_CURRENT_BINARY_DIR}/v3_9_v4_parity.tsv")
set_tests_properties(opforge_v4a_v3_9_outcome_parity
                     PROPERTIES WORKING_DIRECTORY "${V4A_REPOSITORY_ROOT}")

add_test(
  NAME opforge_v4a_preserved_external_rerun
  COMMAND "${CMAKE_COMMAND}" -E env sh
          "${CMAKE_CURRENT_SOURCE_DIR}/run_preserved_v4a.sh"
          --repository "${V4A_REPOSITORY_ROOT}"
          --build "${V4A_REPOSITORY_ROOT}/build-v4a-a10"
          --output "${CMAKE_CURRENT_BINARY_DIR}/preserved_external_rerun.tsv")
set_tests_properties(opforge_v4a_preserved_external_rerun
                     PROPERTIES WORKING_DIRECTORY "${V4A_REPOSITORY_ROOT}")

set(V4A_POST_FREEZE_SUITE_EXECUTABLE
    "${V4A_REPOSITORY_ROOT}/build-v4a-a10/opforge_v4a_external_batch6_post_freeze"
    CACHE FILEPATH "Built V4-A post-freeze unseen batch runner")

add_test(
  NAME opforge_v4a_post_freeze_unseen_batch
  COMMAND "${CMAKE_COMMAND}" -E env sh
          "${CMAKE_CURRENT_SOURCE_DIR}/run_post_freeze_batch.sh"
          --runner "${V4A_POST_FREEZE_SUITE_EXECUTABLE}"
          --input "${V4A_REPOSITORY_ROOT}/external/opforge_v4a/batch6_post_freeze_inputs.md"
          --digest "${V4A_REPOSITORY_ROOT}/external/opforge_v4a/batch6_post_freeze_inputs.sha256"
          --expected "${V4A_REPOSITORY_ROOT}/external/opforge_v4a/batch6_post_freeze_expected.tsv"
          --output "${CMAKE_CURRENT_BINARY_DIR}/post_freeze_batch.tsv")
set_tests_properties(opforge_v4a_post_freeze_unseen_batch
                     PROPERTIES WORKING_DIRECTORY "${V4A_REPOSITORY_ROOT}")

set(V4A_ALGEBRA_LIBRARY
    "${V4A_REPOSITORY_ROOT}/build-v4a-a10/libopforge_v4a_algebra.a"
    CACHE FILEPATH "Built V4-A production library for isolation scan")

add_test(
  NAME opforge_v4a_leakage_isolation_scan
  COMMAND "${CMAKE_COMMAND}" -E env sh
          "${CMAKE_CURRENT_SOURCE_DIR}/run_leakage_isolation_scan.sh"
          --repository "${V4A_REPOSITORY_ROOT}"
          --library "${V4A_ALGEBRA_LIBRARY}"
          --output "${CMAKE_CURRENT_BINARY_DIR}/leakage_isolation.tsv")
set_tests_properties(opforge_v4a_leakage_isolation_scan
                     PROPERTIES WORKING_DIRECTORY "${V4A_REPOSITORY_ROOT}")

set(V4A_DETERMINISM_RUNNER
    "${V4A_REPOSITORY_ROOT}/build-v4a-a10/opforge_v4a_external_batch6_post_freeze"
    CACHE FILEPATH "Built V4-A runner for deterministic output gate")

add_test(
  NAME opforge_v4a_deterministic_resource_gate
  COMMAND "${CMAKE_COMMAND}" -E env sh
          "${CMAKE_CURRENT_SOURCE_DIR}/run_deterministic_resource_gate.sh"
          --runner "${V4A_DETERMINISM_RUNNER}"
          --output "${CMAKE_CURRENT_BINARY_DIR}/determinism_resource_gate.tsv")
set_tests_properties(opforge_v4a_deterministic_resource_gate
                     PROPERTIES WORKING_DIRECTORY "${V4A_REPOSITORY_ROOT}")

add_test(
  NAME opforge_v4a_fresh_blind_generalization_gate
  COMMAND "${CMAKE_COMMAND}" -E env sh
          "${CMAKE_CURRENT_SOURCE_DIR}/run_fresh_blind_generalization_gate.sh"
          --repository "${V4A_REPOSITORY_ROOT}"
          --build "${V4A_REPOSITORY_ROOT}/build-v4a-a10"
          --output "${CMAKE_CURRENT_BINARY_DIR}/fresh_blind_generalization.tsv")
set_tests_properties(opforge_v4a_fresh_blind_generalization_gate
                     PROPERTIES WORKING_DIRECTORY "${V4A_REPOSITORY_ROOT}")

add_test(
  NAME opforge_v4a_hardening_batch_gate
  COMMAND "${CMAKE_COMMAND}" -E env sh
          "${CMAKE_CURRENT_SOURCE_DIR}/run_hardening_v4a_gate.sh"
          --repository "${V4A_REPOSITORY_ROOT}"
          --build "${V4A_REPOSITORY_ROOT}/build-v4a-hardening"
          --runner "${V4A_REPOSITORY_ROOT}/build-v4a-hardening/opforge_v4a_external_hardening_v4a"
          --input "${V4A_REPOSITORY_ROOT}/external/opforge_v4a/hardening_v4a_inputs.md"
          --digest "${V4A_REPOSITORY_ROOT}/external/opforge_v4a/hardening_v4a_inputs.sha256"
          --expected "${V4A_REPOSITORY_ROOT}/external/opforge_v4a/hardening_v4a_expected.tsv"
          --output "${CMAKE_CURRENT_BINARY_DIR}/hardening_v4a.tsv")
set_tests_properties(opforge_v4a_hardening_batch_gate
                     PROPERTIES WORKING_DIRECTORY "${V4A_REPOSITORY_ROOT}")
