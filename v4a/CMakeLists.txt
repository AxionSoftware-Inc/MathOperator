cmake_minimum_required(VERSION 3.20)
project(opforge_v4a LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(OPFORGE_V4A_BUILD_TESTS "Build V4-A tests" ON)

add_library(opforge_v4a_algebra src/algebra.cpp src/normalization.cpp src/property.cpp src/property_rules.cpp src/proof.cpp src/model.cpp src/verification.cpp src/scheduler.cpp)
target_include_directories(opforge_v4a_algebra PUBLIC include)
target_compile_options(opforge_v4a_algebra PRIVATE -Wall -Wextra -Wpedantic)

if(OPFORGE_V4A_BUILD_TESTS)
  enable_testing()
  add_executable(opforge_v4a_algebra_tests tests/algebra_tests.cpp)
  target_link_libraries(opforge_v4a_algebra_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_algebra_tests COMMAND opforge_v4a_algebra_tests)

  add_executable(opforge_v4a_normalization_tests tests/normalization_tests.cpp)
  target_link_libraries(opforge_v4a_normalization_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_normalization_tests COMMAND opforge_v4a_normalization_tests)

  add_executable(opforge_v4a_proof_tests tests/proof_tests.cpp)
  target_link_libraries(opforge_v4a_proof_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_proof_tests COMMAND opforge_v4a_proof_tests)

  add_executable(opforge_v4a_a7_substitution_tests tests/a7_substitution_tests.cpp)
  target_link_libraries(opforge_v4a_a7_substitution_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_a7_substitution_tests COMMAND opforge_v4a_a7_substitution_tests)

  add_executable(opforge_v4a_a7_similarity_tests tests/a7_similarity_tests.cpp)
  target_link_libraries(opforge_v4a_a7_similarity_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_a7_similarity_tests COMMAND opforge_v4a_a7_similarity_tests)

  add_executable(opforge_v4a_a7_commutation_tests tests/a7_commutation_tests.cpp)
  target_link_libraries(opforge_v4a_a7_commutation_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_a7_commutation_tests COMMAND opforge_v4a_a7_commutation_tests)

  add_executable(opforge_v4a_a7_nilpotence_tests tests/a7_nilpotence_tests.cpp)
  target_link_libraries(opforge_v4a_a7_nilpotence_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_a7_nilpotence_tests COMMAND opforge_v4a_a7_nilpotence_tests)

  add_executable(opforge_v4a_a7_side_condition_tests tests/a7_side_condition_tests.cpp)
  target_link_libraries(opforge_v4a_a7_side_condition_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_a7_side_condition_tests COMMAND opforge_v4a_a7_side_condition_tests)

  add_executable(opforge_v4a_a7_negative_controls_tests tests/a7_negative_controls_tests.cpp)
  target_link_libraries(opforge_v4a_a7_negative_controls_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_a7_negative_controls_tests COMMAND opforge_v4a_a7_negative_controls_tests)

  add_executable(opforge_v4a_a8_property_schema_tests tests/a8_property_schema_tests.cpp)
  target_link_libraries(opforge_v4a_a8_property_schema_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_a8_property_schema_tests COMMAND opforge_v4a_a8_property_schema_tests)

  add_executable(opforge_v4a_a8_semantic_property_tests tests/a8_semantic_property_tests.cpp)
  target_link_libraries(opforge_v4a_a8_semantic_property_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_a8_semantic_property_tests COMMAND opforge_v4a_a8_semantic_property_tests)

  add_executable(opforge_v4a_a8_bijection_property_tests tests/a8_bijection_property_tests.cpp)
  target_link_libraries(opforge_v4a_a8_bijection_property_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_a8_bijection_property_tests COMMAND opforge_v4a_a8_bijection_property_tests)

  add_executable(opforge_v4a_a8_regime_boundedness_tests tests/a8_regime_boundedness_tests.cpp)
  target_link_libraries(opforge_v4a_a8_regime_boundedness_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_a8_regime_boundedness_tests COMMAND opforge_v4a_a8_regime_boundedness_tests)

  add_executable(opforge_v4a_model_tests tests/model_tests.cpp)
  target_link_libraries(opforge_v4a_model_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_model_tests COMMAND opforge_v4a_model_tests)

  add_executable(opforge_v4a_verification_tests tests/verification_tests.cpp)
  target_link_libraries(opforge_v4a_verification_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_verification_tests COMMAND opforge_v4a_verification_tests)

  add_executable(opforge_v4a_scheduler_tests tests/scheduler_tests.cpp)
  target_link_libraries(opforge_v4a_scheduler_tests PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_scheduler_tests COMMAND opforge_v4a_scheduler_tests)

  add_executable(opforge_v4a_external_type_only ../external/opforge_v4a/type_only_pass.cpp)
  target_link_libraries(opforge_v4a_external_type_only PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_external_type_only COMMAND opforge_v4a_external_type_only)

  add_executable(opforge_v4a_external_full_suite ../external/opforge_v4a/full_suite_pass.cpp)
  target_link_libraries(opforge_v4a_external_full_suite PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_external_full_suite COMMAND opforge_v4a_external_full_suite)

  add_executable(opforge_v4a_external_batch2 ../external/opforge_v4a/batch2_pass.cpp)
  target_link_libraries(opforge_v4a_external_batch2 PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_external_batch2 COMMAND opforge_v4a_external_batch2)

  add_executable(opforge_v4a_external_batch3_remediation ../external/opforge_v4a/batch3_pass.cpp)
  target_link_libraries(opforge_v4a_external_batch3_remediation PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_external_batch3_remediation COMMAND opforge_v4a_external_batch3_remediation)

  add_executable(opforge_v4a_external_batch4_hard ../external/opforge_v4a/batch4_hard_pass.cpp)
  target_link_libraries(opforge_v4a_external_batch4_hard PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_external_batch4_hard COMMAND opforge_v4a_external_batch4_hard)

  add_executable(opforge_v4a_external_a7_fresh ../external/opforge_v4a/a7_fresh_batch_pass.cpp)
  target_link_libraries(opforge_v4a_external_a7_fresh PRIVATE opforge_v4a_algebra)
  add_test(NAME opforge_v4a_external_a7_fresh COMMAND opforge_v4a_external_a7_fresh)
endif()
