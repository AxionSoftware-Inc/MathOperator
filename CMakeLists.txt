cmake_minimum_required(VERSION 3.20)
project(opforge VERSION 0.1.0 LANGUAGES CXX)
set(OPFORGE_V3_8R_RELATION_CONTRACT_SOURCE src/research/v3/relation_contract.cpp)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
option(OPFORGE_BUILD_TESTS "Build tests" ON)
set(OPFORGE_LEAN_EXECUTABLE "" CACHE FILEPATH "Lean 4 executable used by Layer 25 formal verification")

# V3.8D release provenance is bound to the exact committed source path sets
# selected at configure time.  Tree/path fingerprints deliberately avoid a
# whole-repository identity, because fixtures and reports can change without
# changing production or evaluator semantics.
find_package(Git REQUIRED)
function(opforge_v38d_git output)
  execute_process(
    COMMAND "${GIT_EXECUTABLE}" -C "${CMAKE_SOURCE_DIR}" ${ARGN}
    RESULT_VARIABLE result
    OUTPUT_VARIABLE value
    ERROR_VARIABLE error
    OUTPUT_STRIP_TRAILING_WHITESPACE)
  if(NOT result EQUAL 0)
    message(FATAL_ERROR "Cannot establish V3.8D provenance identity: ${error}")
  endif()
  set(${output} "${value}" PARENT_SCOPE)
endfunction()
function(opforge_v38d_path_fingerprint output)
  execute_process(
    COMMAND "${GIT_EXECUTABLE}" -C "${CMAKE_SOURCE_DIR}" ls-tree -r --full-tree
            "${OPFORGE_V38D_FROZEN_SOURCE_COMMIT}" -- ${ARGN}
    RESULT_VARIABLE result
    OUTPUT_VARIABLE listing
    ERROR_VARIABLE error)
  if(NOT result EQUAL 0 OR listing STREQUAL "")
    message(FATAL_ERROR "Cannot fingerprint V3.8D provenance paths: ${error}")
  endif()
  string(SHA256 fingerprint "${listing}")
  set(${output} "${fingerprint}" PARENT_SCOPE)
endfunction()
opforge_v38d_git(OPFORGE_V38D_FROZEN_SOURCE_COMMIT rev-parse HEAD)
opforge_v38d_git(OPFORGE_V38D_FROZEN_SOURCE_TREE rev-parse HEAD^{tree})
opforge_v38d_path_fingerprint(OPFORGE_V38D_PRODUCTION_PATHS_SHA256 src include)
opforge_v38d_path_fingerprint(OPFORGE_V38D_EVALUATOR_PATHS_SHA256
                              CMakeLists.txt
                              evaluation/v3_8d_provenance_identity
                              evaluation/v3_8d_attempt14
                              evaluation/v3_8d_release_evaluation
                              evaluation/v3_8d_typed_evidence_projection
                              evaluation/v3_8d_evaluator_hardening)
execute_process(
  COMMAND "${GIT_EXECUTABLE}" -C "${CMAKE_SOURCE_DIR}" show
          "${OPFORGE_V38D_FROZEN_SOURCE_COMMIT}:evaluation/v3_8d_attempt14_final_fresh_manifest.json"
  RESULT_VARIABLE OPFORGE_V38D_FIXTURE_RESULT
  OUTPUT_VARIABLE OPFORGE_V38D_FIXTURE_CONTENT
  ERROR_VARIABLE OPFORGE_V38D_FIXTURE_ERROR)
if(NOT OPFORGE_V38D_FIXTURE_RESULT EQUAL 0 OR OPFORGE_V38D_FIXTURE_CONTENT STREQUAL "")
  message(FATAL_ERROR "Cannot fingerprint V3.8D frozen fixture: ${OPFORGE_V38D_FIXTURE_ERROR}")
endif()
string(SHA256 OPFORGE_V38D_FIXTURE_SOURCE_SHA256 "${OPFORGE_V38D_FIXTURE_CONTENT}")
set(OPFORGE_V38D_PROVENANCE_DEFINITIONS
    OPFORGE_V38D_FROZEN_SOURCE_COMMIT="${OPFORGE_V38D_FROZEN_SOURCE_COMMIT}"
    OPFORGE_V38D_FROZEN_SOURCE_TREE="${OPFORGE_V38D_FROZEN_SOURCE_TREE}"
    OPFORGE_V38D_PRODUCTION_PATHS_SHA256="${OPFORGE_V38D_PRODUCTION_PATHS_SHA256}"
    OPFORGE_V38D_EVALUATOR_PATHS_SHA256="${OPFORGE_V38D_EVALUATOR_PATHS_SHA256}"
    OPFORGE_V38D_FIXTURE_SOURCE_SHA256="${OPFORGE_V38D_FIXTURE_SOURCE_SHA256}")
function(opforge_bind_v38d_provenance target)
  target_compile_definitions(${target} PRIVATE ${OPFORGE_V38D_PROVENANCE_DEFINITIONS})
endfunction()
add_library(opforge_core src/atlas/atlas.cpp src/atlas/validation.cpp src/atlas/loader.cpp src/atlas/geometry.cpp src/discovery/composition.cpp src/atlas/seed.cpp src/patterns/analyzer.cpp src/patterns/meta.cpp src/synthesis/candidate.cpp src/synthesis/registry.cpp src/synthesis/goal.cpp src/synthesis/schema.cpp src/research/evaluation.cpp src/research/residual.cpp src/research/oracles.cpp src/research/structure_analysis.cpp src/research/scientific.cpp src/research/deep.cpp src/research/campaign.cpp src/research/v3/model.cpp src/research/v3/state.cpp src/research/v3/lemma.cpp src/research/v3/lifecycle_models.cpp src/research/v3/validation.cpp src/research/v3/result.cpp src/research/v3/lifecycle.cpp src/research/v3/serialization.cpp src/research/v3/generation_models.cpp src/research/v3/generation_relevance.cpp src/research/v3/generator.cpp src/research/v3/strategy_models.cpp src/research/v3/strategy_planner.cpp src/research/v3/strategy_selector.cpp src/research/v3/strategy_executor.cpp src/research/v3/research_control_models.cpp src/research/v3/research_frontier.cpp src/research/v3/research_controller.cpp src/research/v3/verification_repair_controller.cpp src/research/v3/research_control_codec.cpp src/research/v3/agenda.cpp src/research/v3/scheduler.cpp src/research/v3/scheduling_episode.cpp src/research/v3/scheduling_codec.cpp src/research/v3/verification_feedback.cpp src/research/v3/proof_repair.cpp src/research/v3/verification_repair_episode.cpp src/research/v3/verification_repair_codec.cpp src/axiomatic/engine.cpp src/axiomatic/unknown.cpp src/semantic/core.cpp src/semantic/closure.cpp src/semantic/layer23.cpp src/semantic/layer23/semantic_index.cpp src/semantic/rich_to_reasoning.cpp src/search/quotient.cpp src/search/layer24.cpp src/search/layer24_report.cpp src/reasoning/bidirectional.cpp src/proof/planning.cpp src/verification/layer19.cpp src/formal/layer25.cpp src/utility/layer20.cpp src/generation/layer21.cpp src/constraints/layer22.cpp src/evaluation/layer26.cpp src/evaluation/layer26b.cpp src/analogy/engine.cpp src/numerics/executor.cpp src/numerics/adversarial.cpp src/numerics/truth.cpp src/numerics/curved.cpp src/benchmarks/rediscovery.cpp src/benchmarks/residual.cpp src/benchmarks/schema.cpp src/benchmarks/geometry.cpp src/v3_9/algebra.cpp src/v3_9/normalization.cpp src/v3_9/proof.cpp src/v3_9/model.cpp src/v3_9/verification.cpp src/v3_9/scheduler.cpp)
target_sources(opforge_core PRIVATE ${OPFORGE_V3_8R_RELATION_CONTRACT_SOURCE})
target_sources(opforge_core PRIVATE src/research/v3/verification_dispatch.cpp)
target_sources(opforge_core PRIVATE src/research/v3/verification_repair_handoff.cpp)
target_sources(opforge_core PRIVATE
  src/research/v3/goal_dependency.cpp
  src/research/v3/dependency_closure.cpp
  src/research/v3/goal_bootstrap.cpp
  src/research/v3/autonomous_research.cpp)
if(OPFORGE_LEAN_EXECUTABLE)
  target_compile_definitions(opforge_core PUBLIC OPFORGE_LEAN_EXECUTABLE_DEFAULT="${OPFORGE_LEAN_EXECUTABLE}")
endif()
target_include_directories(opforge_core PUBLIC include)
target_compile_options(opforge_core PRIVATE -Wall -Wextra -Wpedantic)
# The quotient path is intentionally exercised at million-scale in the
# deterministic stress benchmark; keep its streaming hot path optimized even
# when the repository's default build type is unoptimized.
set_source_files_properties(src/search/quotient.cpp PROPERTIES COMPILE_OPTIONS "-O2")
add_executable(opforge_demo src/main.cpp)
target_link_libraries(opforge_demo PRIVATE opforge_core)
add_executable(opforge src/cli/main.cpp)
target_link_libraries(opforge PRIVATE opforge_core)
if(OPFORGE_BUILD_TESTS)
  enable_testing()
  add_executable(opforge_v3_9_operator_algebra_tests tests/v3_9_operator_algebra_tests.cpp)
  target_link_libraries(opforge_v3_9_operator_algebra_tests PRIVATE opforge_core)
  add_test(NAME opforge_v3_9_operator_algebra_tests COMMAND opforge_v3_9_operator_algebra_tests)
  add_executable(opforge_v3_9_normalization_tests tests/v3_9_normalization_tests.cpp)
  target_link_libraries(opforge_v3_9_normalization_tests PRIVATE opforge_core)
  add_test(NAME opforge_v3_9_normalization_tests COMMAND opforge_v3_9_normalization_tests)
  add_executable(opforge_v3_9_proof_tests tests/v3_9_proof_tests.cpp)
  target_link_libraries(opforge_v3_9_proof_tests PRIVATE opforge_core)
  add_test(NAME opforge_v3_9_proof_tests COMMAND opforge_v3_9_proof_tests)
  add_executable(opforge_v3_9_model_tests tests/v3_9_model_tests.cpp)
  target_link_libraries(opforge_v3_9_model_tests PRIVATE opforge_core)
  add_test(NAME opforge_v3_9_model_tests COMMAND opforge_v3_9_model_tests)
  add_executable(opforge_v3_9_verification_tests tests/v3_9_verification_tests.cpp)
  target_link_libraries(opforge_v3_9_verification_tests PRIVATE opforge_core)
  add_test(NAME opforge_v3_9_verification_tests COMMAND opforge_v3_9_verification_tests)
  add_executable(opforge_v3_9_scheduler_tests tests/v3_9_scheduler_tests.cpp)
  target_link_libraries(opforge_v3_9_scheduler_tests PRIVATE opforge_core)
  add_test(NAME opforge_v3_9_scheduler_tests COMMAND opforge_v3_9_scheduler_tests)
  add_executable(opforge_v3_9_x01_x12_evaluator
                 external/opforge_v3_9_hardening/x01_x12_evaluator.cpp)
  target_link_libraries(opforge_v3_9_x01_x12_evaluator PRIVATE opforge_core)
  target_compile_definitions(opforge_v3_9_x01_x12_evaluator PRIVATE
                             OPFORGE_V3_9_EXTERNAL_ROOT="${CMAKE_SOURCE_DIR}/external/opforge_v3_9_hardening")
  add_test(NAME opforge_v3_9_x01_x12_evaluator COMMAND opforge_v3_9_x01_x12_evaluator)
  add_executable(opforge_v3_9_hard_batch_evaluator
                 external/opforge_v3_9_hardening/hard_batch_evaluator.cpp)
  target_link_libraries(opforge_v3_9_hard_batch_evaluator PRIVATE opforge_core)
  target_compile_definitions(opforge_v3_9_hard_batch_evaluator PRIVATE
                             OPFORGE_V3_9_EXTERNAL_ROOT="${CMAKE_SOURCE_DIR}/external/opforge_v3_9_hardening")
  add_test(NAME opforge_v3_9_hard_batch_evaluator COMMAND opforge_v3_9_hard_batch_evaluator)
  add_executable(opforge_tests tests/atlas_tests.cpp)
  target_link_libraries(opforge_tests PRIVATE opforge_core)
  add_test(NAME opforge_tests COMMAND opforge_tests)
  add_executable(opforge_semantic_tests tests/semantic_core_tests.cpp)
  target_link_libraries(opforge_semantic_tests PRIVATE opforge_core)
  add_test(NAME opforge_semantic_tests COMMAND opforge_semantic_tests)
  add_executable(opforge_quotient_tests tests/quotient_search_tests.cpp)
  target_link_libraries(opforge_quotient_tests PRIVATE opforge_core)
  add_test(NAME opforge_quotient_tests COMMAND opforge_quotient_tests)
  add_executable(opforge_bidirectional_tests tests/bidirectional_reasoning_tests.cpp)
  target_link_libraries(opforge_bidirectional_tests PRIVATE opforge_core)
  add_test(NAME opforge_bidirectional_tests COMMAND opforge_bidirectional_tests)
  add_executable(opforge_proof_planning_tests tests/proof_planning_tests.cpp)
  target_link_libraries(opforge_proof_planning_tests PRIVATE opforge_core)
  add_test(NAME opforge_proof_planning_tests COMMAND opforge_proof_planning_tests)
  add_executable(opforge_verification_tests tests/verification_tests.cpp)
  target_link_libraries(opforge_verification_tests PRIVATE opforge_core)
  add_executable(opforge_utility_tests tests/utility_tests.cpp)
  target_link_libraries(opforge_utility_tests PRIVATE opforge_core)
  add_executable(opforge_generation_tests tests/generation_tests.cpp)
  target_link_libraries(opforge_generation_tests PRIVATE opforge_core)
  add_executable(opforge_constraint_guided_tests tests/constraint_guided_tests.cpp)
  target_link_libraries(opforge_constraint_guided_tests PRIVATE opforge_core)
  add_executable(opforge_rich_semantics_tests tests/rich_semantics_tests.cpp)
  target_link_libraries(opforge_rich_semantics_tests PRIVATE opforge_core)
  add_executable(opforge_search_scalability_tests tests/search_scalability_tests.cpp)
  target_link_libraries(opforge_search_scalability_tests PRIVATE opforge_core)
  add_executable(opforge_formal_verification_tests tests/formal_verification_tests.cpp)
  target_link_libraries(opforge_formal_verification_tests PRIVATE opforge_core)
  add_executable(opforge_grand_evaluation_tests tests/grand_evaluation_tests.cpp)
  target_link_libraries(opforge_grand_evaluation_tests PRIVATE opforge_core)
  add_executable(opforge_independent_blind_evaluation_tests tests/independent_blind_evaluation_tests.cpp)
  target_link_libraries(opforge_independent_blind_evaluation_tests PRIVATE opforge_core)
  add_executable(opforge_rich_to_reasoning_adapter_tests tests/rich_to_reasoning_adapter_tests.cpp)
  target_link_libraries(opforge_rich_to_reasoning_adapter_tests PRIVATE opforge_core)
  add_executable(opforge_v3_architecture_tests tests/v3_architecture_tests.cpp)
  target_link_libraries(opforge_v3_architecture_tests PRIVATE opforge_core)
  add_executable(opforge_v3_1_research_lifecycle_tests tests/v3_1_research_lifecycle_tests.cpp)
  target_link_libraries(opforge_v3_1_research_lifecycle_tests PRIVATE opforge_core)
  add_executable(opforge_v3_2_conjecture_generation_tests tests/v3_2_conjecture_generation_tests.cpp)
  target_link_libraries(opforge_v3_2_conjecture_generation_tests PRIVATE opforge_core)
  add_executable(opforge_v3_3_strategy_selection_tests tests/v3_3_strategy_selection_tests.cpp)
  target_link_libraries(opforge_v3_3_strategy_selection_tests PRIVATE opforge_core)
  add_executable(opforge_v3_4_research_backtracking_tests tests/v3_4_research_backtracking_tests.cpp)
  target_link_libraries(opforge_v3_4_research_backtracking_tests PRIVATE opforge_core)
  add_executable(opforge_v3_5_multi_stage_lemma_reuse_tests tests/v3_5_multi_stage_lemma_reuse_tests.cpp)
  target_link_libraries(opforge_v3_5_multi_stage_lemma_reuse_tests PRIVATE opforge_core)
  add_executable(opforge_v3_6_research_scheduling_tests tests/v3_6_research_scheduling_tests.cpp)
  target_link_libraries(opforge_v3_6_research_scheduling_tests PRIVATE opforge_core)
  add_executable(opforge_v3_7_verification_feedback_proof_repair_tests tests/v3_7_verification_feedback_proof_repair_tests.cpp)
  target_link_libraries(opforge_v3_7_verification_feedback_proof_repair_tests PRIVATE opforge_core)
  add_executable(opforge_v3_8r_integration_remediation_tests tests/v3_8r_integration_remediation_tests.cpp)
  target_link_libraries(opforge_v3_8r_integration_remediation_tests PRIVATE opforge_core)
  add_executable(opforge_v3_8c_positive_closure_pipeline_tests
                 tests/v3_8c_positive_closure_pipeline_tests.cpp
                 evaluation/v3_8c/preflight_validator.cpp)
  target_include_directories(opforge_v3_8c_positive_closure_pipeline_tests PRIVATE evaluation/v3_8c)
  target_link_libraries(opforge_v3_8c_positive_closure_pipeline_tests PRIVATE opforge_core)
  add_executable(opforge_v3_8c_r_autonomous_verification_repair_handoff_tests
                 tests/v3_8c_r_autonomous_verification_repair_handoff_tests.cpp)
  target_link_libraries(opforge_v3_8c_r_autonomous_verification_repair_handoff_tests PRIVATE opforge_core)
  add_executable(opforge_v3_8c_s_autonomous_research_bootstrap_tests
                 tests/v3_8c_s_autonomous_research_bootstrap_tests.cpp)
  target_link_libraries(opforge_v3_8c_s_autonomous_research_bootstrap_tests PRIVATE opforge_core)
  add_executable(opforge_v3_8e_shared_consumer_root_closure_tests
                 tests/v3_8e_shared_consumer_root_closure_tests.cpp)
  target_link_libraries(opforge_v3_8e_shared_consumer_root_closure_tests PRIVATE opforge_core)
  add_executable(opforge_v3_8d_verified_reuse_production_tests
                 tests/v3_8d_verified_reuse_production_tests.cpp)
  target_link_libraries(opforge_v3_8d_verified_reuse_production_tests PRIVATE opforge_core)
  add_executable(opforge_v3_8b_harness
                 evaluation/v3_8b/main.cpp
                 evaluation/v3_8b/evaluator.cpp
                 evaluation/v3_8b/problem_generator.cpp)
  target_link_libraries(opforge_v3_8b_harness PRIVATE opforge_core)
  add_executable(opforge_v3_8b_harness_smoke
                 tests/v3_8b_harness_smoke_tests.cpp
                 evaluation/v3_8b/problem_generator.cpp)
  target_include_directories(opforge_v3_8b_harness_smoke PRIVATE evaluation/v3_8b)
  target_link_libraries(opforge_v3_8b_harness_smoke PRIVATE opforge_core)
  add_executable(opforge_v3_8b_attempt2_harness
                 evaluation/v3_8b_attempt2/main.cpp
                 evaluation/v3_8b_attempt2/evaluator.cpp
                 evaluation/v3_8b_attempt2/problem_generator.cpp)
  target_include_directories(opforge_v3_8b_attempt2_harness PRIVATE evaluation/v3_8b_attempt2)
  target_link_libraries(opforge_v3_8b_attempt2_harness PRIVATE opforge_core)
  add_executable(opforge_v3_8b_attempt2_harness_smoke
                 tests/v3_8b_attempt2_harness_smoke_tests.cpp
                 evaluation/v3_8b_attempt2/evaluator.cpp
                 evaluation/v3_8b_attempt2/problem_generator.cpp)
  target_include_directories(opforge_v3_8b_attempt2_harness_smoke PRIVATE evaluation/v3_8b_attempt2)
  target_link_libraries(opforge_v3_8b_attempt2_harness_smoke PRIVATE opforge_core)
  add_executable(opforge_v3_8d_harness
                 evaluation/v3_8d/main.cpp
                 evaluation/v3_8d/evaluator.cpp
                 evaluation/v3_8d/problem_generator.cpp
                 evaluation/v3_8c/preflight_validator.cpp)
  target_include_directories(opforge_v3_8d_harness PRIVATE evaluation/v3_8d evaluation/v3_8c)
  target_link_libraries(opforge_v3_8d_harness PRIVATE opforge_core)
  add_executable(opforge_v3_8d_harness_smoke
                 evaluation/v3_8d/main.cpp
                 evaluation/v3_8d/evaluator.cpp
                 evaluation/v3_8d/problem_generator.cpp
                 evaluation/v3_8c/preflight_validator.cpp)
  target_include_directories(opforge_v3_8d_harness_smoke PRIVATE evaluation/v3_8d evaluation/v3_8c)
  target_link_libraries(opforge_v3_8d_harness_smoke PRIVATE opforge_core)
  add_executable(opforge_v3_8d_attempt4_harness
                 evaluation/v3_8d_attempt4/main.cpp
                 evaluation/v3_8d_attempt4/attempt4.cpp)
  target_include_directories(opforge_v3_8d_attempt4_harness PRIVATE evaluation/v3_8d_attempt4)
  target_link_libraries(opforge_v3_8d_attempt4_harness PRIVATE opforge_core)
  add_executable(opforge_v3_8d_attempt5_harness
                 evaluation/v3_8d_attempt5/main.cpp
                 evaluation/v3_8d_attempt5/attempt5.cpp)
  target_include_directories(opforge_v3_8d_attempt5_harness PRIVATE evaluation/v3_8d_attempt5)
  target_link_libraries(opforge_v3_8d_attempt5_harness PRIVATE opforge_core)
  add_executable(opforge_v3_8d_attempt6_harness
                 evaluation/v3_8d_attempt6/main.cpp
                 evaluation/v3_8d_attempt6/attempt6.cpp
                 evaluation/v3_8d_attempt5/attempt5.cpp)
  target_include_directories(opforge_v3_8d_attempt6_harness PRIVATE evaluation/v3_8d_attempt6 evaluation/v3_8d_attempt5)
  target_link_libraries(opforge_v3_8d_attempt6_harness PRIVATE opforge_core)
  add_executable(opforge_v3_8d_attempt7_harness
                 evaluation/v3_8d_attempt7/main.cpp
                 evaluation/v3_8d_attempt7/attempt7.cpp
                 evaluation/v3_8d_attempt6/attempt6.cpp
                 evaluation/v3_8d_attempt5/attempt5.cpp)
  target_include_directories(opforge_v3_8d_attempt7_harness PRIVATE evaluation/v3_8d_attempt7 evaluation/v3_8d_attempt6 evaluation/v3_8d_attempt5)
  target_link_libraries(opforge_v3_8d_attempt7_harness PRIVATE opforge_core)
  add_executable(opforge_v3_8d_attempt8_harness
                 evaluation/v3_8d_attempt8/main.cpp
                 evaluation/v3_8d_attempt8/attempt8.cpp
                 evaluation/v3_8d_attempt5/attempt5.cpp)
  target_include_directories(opforge_v3_8d_attempt8_harness PRIVATE evaluation/v3_8d_attempt8 evaluation/v3_8d_attempt5)
  target_link_libraries(opforge_v3_8d_attempt8_harness PRIVATE opforge_core)
  add_executable(opforge_v3_8d_attempt9_harness
                 evaluation/v3_8d_attempt9/main.cpp
                 evaluation/v3_8d_attempt9/attempt9.cpp
                 evaluation/v3_8d_attempt5/attempt5.cpp)
  target_include_directories(opforge_v3_8d_attempt9_harness PRIVATE evaluation/v3_8d_attempt9 evaluation/v3_8d_attempt8 evaluation/v3_8d_attempt5)
  target_link_libraries(opforge_v3_8d_attempt9_harness PRIVATE opforge_core)
  add_executable(opforge_v3_8d_evaluator_hardening
                 evaluation/v3_8d_evaluator_hardening/main.cpp
                 evaluation/v3_8d_evaluator_hardening/hardening.cpp
                 evaluation/v3_8d_evaluator_hardening/tests.cpp)
  target_include_directories(opforge_v3_8d_evaluator_hardening PRIVATE evaluation/v3_8d_evaluator_hardening)
  target_link_libraries(opforge_v3_8d_evaluator_hardening PRIVATE opforge_core)
  add_executable(opforge_v3_8d_attempt10_harness
                 evaluation/v3_8d_attempt10/main.cpp
                 evaluation/v3_8d_attempt10/attempt10.cpp
                 evaluation/v3_8d_attempt9/attempt9.cpp
                 evaluation/v3_8d_attempt5/attempt5.cpp
                 evaluation/v3_8d_evaluator_hardening/hardening.cpp
                 evaluation/v3_8d_evaluator_hardening/tests.cpp)
  target_include_directories(opforge_v3_8d_attempt10_harness PRIVATE
                             evaluation/v3_8d_attempt10
                             evaluation/v3_8d_attempt9
                             evaluation/v3_8d_attempt8
                             evaluation/v3_8d_attempt5
                             evaluation/v3_8d_evaluator_hardening)
  target_link_libraries(opforge_v3_8d_attempt10_harness PRIVATE opforge_core)
  add_executable(opforge_v3_8d_scientific_runner_integration
                 evaluation/v3_8d_runner_integration/main.cpp
                 evaluation/v3_8d_runner_integration/runner_integration.cpp
                 evaluation/v3_8d_evaluator_hardening/hardening.cpp)
  target_include_directories(opforge_v3_8d_scientific_runner_integration PRIVATE
                             evaluation/v3_8d_runner_integration
                             evaluation/v3_8d_evaluator_hardening)
  target_link_libraries(opforge_v3_8d_scientific_runner_integration PRIVATE opforge_core)
  add_executable(opforge_v3_8d_scientific_runner_integration_tests
                 tests/v3_8d_scientific_runner_integration_tests.cpp
                 evaluation/v3_8d_runner_integration/runner_integration.cpp
                 evaluation/v3_8d_evaluator_hardening/hardening.cpp)
  target_include_directories(opforge_v3_8d_scientific_runner_integration_tests PRIVATE
                             evaluation/v3_8d_runner_integration
                             evaluation/v3_8d_evaluator_hardening)
  target_link_libraries(opforge_v3_8d_scientific_runner_integration_tests PRIVATE opforge_core)
  add_executable(opforge_v3_8d_attempt11_harness
                 evaluation/v3_8d_attempt11/main.cpp
                 evaluation/v3_8d_attempt11/attempt11.cpp
                 evaluation/v3_8d_runner_integration/runner_integration.cpp
                 evaluation/v3_8d_evaluator_hardening/hardening.cpp
                 evaluation/v3_8d_evaluator_hardening/tests.cpp)
  target_include_directories(opforge_v3_8d_attempt11_harness PRIVATE
                             evaluation/v3_8d_attempt11
                             evaluation/v3_8d_runner_integration
                             evaluation/v3_8d_evaluator_hardening)
  target_link_libraries(opforge_v3_8d_attempt11_harness PRIVATE opforge_core)
  add_executable(opforge_v3_8d_attempt12_harness
                 evaluation/v3_8d_attempt12/main.cpp
                 evaluation/v3_8d_attempt12/attempt12.cpp
                 evaluation/v3_8d_runner_integration/runner_integration.cpp
                 evaluation/v3_8d_evaluator_hardening/hardening.cpp
                 evaluation/v3_8d_evaluator_hardening/tests.cpp)
  target_include_directories(opforge_v3_8d_attempt12_harness PRIVATE
                             evaluation/v3_8d_attempt12
                             evaluation/v3_8d_runner_integration
                             evaluation/v3_8d_evaluator_hardening)
  target_link_libraries(opforge_v3_8d_attempt12_harness PRIVATE opforge_core)
  add_executable(opforge_v3_8d_typed_evidence_projection
                 evaluation/v3_8d_typed_evidence_projection/main.cpp
                 evaluation/v3_8d_typed_evidence_projection/evidence_projection.cpp
                 evaluation/v3_8d_provenance_identity/provenance_identity.cpp
                 evaluation/v3_8d_evaluator_hardening/hardening.cpp)
  target_include_directories(opforge_v3_8d_typed_evidence_projection PRIVATE
                             evaluation/v3_8d_typed_evidence_projection
                             evaluation/v3_8d_evaluator_hardening)
  target_link_libraries(opforge_v3_8d_typed_evidence_projection PRIVATE opforge_core)
  opforge_bind_v38d_provenance(opforge_v3_8d_typed_evidence_projection)
  add_executable(opforge_v3_8d_release_path_singularity_tests
                 tests/v3_8d_release_path_singularity_tests.cpp
                 evaluation/v3_8d_release_evaluation/release_evaluator.cpp
                 evaluation/v3_8d_release_evaluation/future_attempt_template.cpp
                 evaluation/v3_8d_typed_evidence_projection/evidence_projection.cpp
                 evaluation/v3_8d_provenance_identity/provenance_identity.cpp
                 evaluation/v3_8d_evaluator_hardening/hardening.cpp)
  target_include_directories(opforge_v3_8d_release_path_singularity_tests PRIVATE
                             evaluation/v3_8d_release_evaluation
                             evaluation/v3_8d_typed_evidence_projection
                             evaluation/v3_8d_evaluator_hardening)
  target_link_libraries(opforge_v3_8d_release_path_singularity_tests PRIVATE opforge_core)
  opforge_bind_v38d_provenance(opforge_v3_8d_release_path_singularity_tests)
  add_executable(opforge_v3_8d_release_attempt_source_guard
                 tests/v3_8d_release_attempt_source_guard_tests.cpp)
  target_compile_definitions(opforge_v3_8d_release_attempt_source_guard PRIVATE
                             OPFORGE_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
  add_executable(opforge_v3_8d_forensic_remediation_tests
                 tests/v3_8d_forensic_remediation_tests.cpp
                 evaluation/v3_8d_forensic_remediation/remediation_fixtures.cpp
                 evaluation/v3_8d_release_evaluation/release_evaluator.cpp
                 evaluation/v3_8d_release_evaluation/future_attempt_template.cpp
                 evaluation/v3_8d_typed_evidence_projection/evidence_projection.cpp
                 evaluation/v3_8d_provenance_identity/provenance_identity.cpp
                 evaluation/v3_8d_evaluator_hardening/hardening.cpp)
  target_include_directories(opforge_v3_8d_forensic_remediation_tests PRIVATE
                             evaluation/v3_8d_forensic_remediation
                             evaluation/v3_8d_release_evaluation
                             evaluation/v3_8d_typed_evidence_projection
                             evaluation/v3_8d_evaluator_hardening)
  target_link_libraries(opforge_v3_8d_forensic_remediation_tests PRIVATE opforge_core)
  opforge_bind_v38d_provenance(opforge_v3_8d_forensic_remediation_tests)
  add_executable(opforge_v3_8d_attempt13_harness
                 evaluation/v3_8d_attempt13/main.cpp
                 evaluation/v3_8d_attempt13/attempt13.cpp
                 evaluation/v3_8d_release_evaluation/release_evaluator.cpp
                 evaluation/v3_8d_release_evaluation/future_attempt_template.cpp
                 evaluation/v3_8d_typed_evidence_projection/evidence_projection.cpp
                 evaluation/v3_8d_provenance_identity/provenance_identity.cpp
                 evaluation/v3_8d_evaluator_hardening/hardening.cpp)
  target_include_directories(opforge_v3_8d_attempt13_harness PRIVATE
                             evaluation/v3_8d_attempt13
                             evaluation/v3_8d_release_evaluation
                             evaluation/v3_8d_typed_evidence_projection
                             evaluation/v3_8d_evaluator_hardening)
  target_link_libraries(opforge_v3_8d_attempt13_harness PRIVATE opforge_core)
  opforge_bind_v38d_provenance(opforge_v3_8d_attempt13_harness)
  add_executable(opforge_v3_8d_attempt14_harness
                 evaluation/v3_8d_attempt14/main.cpp
                 evaluation/v3_8d_attempt14/attempt14.cpp
                 evaluation/v3_8d_release_evaluation/release_evaluator.cpp
                 evaluation/v3_8d_release_evaluation/future_attempt_template.cpp
                 evaluation/v3_8d_typed_evidence_projection/evidence_projection.cpp
                 evaluation/v3_8d_provenance_identity/provenance_identity.cpp
                 evaluation/v3_8d_evaluator_hardening/hardening.cpp)
  target_include_directories(opforge_v3_8d_attempt14_harness PRIVATE
                             evaluation/v3_8d_attempt14
                             evaluation/v3_8d_release_evaluation
                             evaluation/v3_8d_typed_evidence_projection
                             evaluation/v3_8d_evaluator_hardening)
  target_link_libraries(opforge_v3_8d_attempt14_harness PRIVATE opforge_core)
  opforge_bind_v38d_provenance(opforge_v3_8d_attempt14_harness)
  add_test(NAME opforge_verification_tests COMMAND opforge_verification_tests)
  add_test(NAME opforge_utility_tests COMMAND opforge_utility_tests)
  add_test(NAME opforge_generation_tests COMMAND opforge_generation_tests)
  add_test(NAME opforge_constraint_guided_tests COMMAND opforge_constraint_guided_tests)
  add_test(NAME opforge_rich_semantics_tests COMMAND opforge_rich_semantics_tests)
  add_test(NAME opforge_search_scalability_tests COMMAND opforge_search_scalability_tests)
  add_test(NAME opforge_formal_verification_tests COMMAND opforge_formal_verification_tests)
  add_test(NAME opforge_grand_evaluation_tests COMMAND opforge_grand_evaluation_tests)
  # The historical Layer26b runner remains buildable for an explicit regression
  # invocation, but is not part of the default RC CTest set: the final blind
  # benchmark is intentionally outside this production freeze gate.
  add_test(NAME opforge_rich_to_reasoning_adapter_tests COMMAND opforge_rich_to_reasoning_adapter_tests)
  add_test(NAME opforge_v3_architecture_tests COMMAND opforge_v3_architecture_tests)
  add_test(NAME opforge_v3_1_research_lifecycle_tests COMMAND opforge_v3_1_research_lifecycle_tests)
  add_test(NAME opforge_v3_2_conjecture_generation_tests COMMAND opforge_v3_2_conjecture_generation_tests)
  add_test(NAME opforge_v3_3_strategy_selection_tests COMMAND opforge_v3_3_strategy_selection_tests)
  add_test(NAME opforge_v3_4_research_backtracking_tests COMMAND opforge_v3_4_research_backtracking_tests)
  add_test(NAME opforge_v3_5_multi_stage_lemma_reuse_tests COMMAND opforge_v3_5_multi_stage_lemma_reuse_tests)
  add_test(NAME opforge_v3_6_research_scheduling_tests COMMAND opforge_v3_6_research_scheduling_tests)
  add_test(NAME opforge_v3_7_verification_feedback_proof_repair_tests COMMAND opforge_v3_7_verification_feedback_proof_repair_tests)
  add_test(NAME opforge_v3_8r_integration_remediation_tests COMMAND opforge_v3_8r_integration_remediation_tests)
  add_test(NAME opforge_v3_8c_positive_closure_pipeline_tests COMMAND opforge_v3_8c_positive_closure_pipeline_tests)
  add_test(NAME opforge_v3_8c_r_autonomous_verification_repair_handoff_tests
           COMMAND opforge_v3_8c_r_autonomous_verification_repair_handoff_tests)
  add_test(NAME opforge_v3_8c_s_autonomous_research_bootstrap_tests
           COMMAND opforge_v3_8c_s_autonomous_research_bootstrap_tests)
  add_test(NAME opforge_v3_8e_shared_consumer_root_closure_tests
           COMMAND opforge_v3_8e_shared_consumer_root_closure_tests)
  add_test(NAME opforge_v3_8d_verified_reuse_production
           COMMAND opforge_v3_8d_verified_reuse_production_tests)
  add_test(NAME opforge_v3_8b_harness_smoke COMMAND opforge_v3_8b_harness_smoke)
  add_test(NAME opforge_v3_8b_attempt2_harness_smoke COMMAND opforge_v3_8b_attempt2_harness_smoke)
  add_test(NAME opforge_v3_8d_harness_smoke COMMAND opforge_v3_8d_harness_smoke --smoke run)
  add_test(NAME opforge_v3_8d_attempt8_harness_smoke COMMAND opforge_v3_8d_attempt8_harness --preflight)
  add_test(NAME opforge_v3_8d_attempt9_harness_smoke COMMAND opforge_v3_8d_attempt9_harness --preflight)
  add_test(NAME opforge_v3_8d_evaluator_hardening COMMAND opforge_v3_8d_evaluator_hardening)
  add_test(NAME opforge_v3_8d_scientific_runner_integration
           COMMAND opforge_v3_8d_scientific_runner_integration --self-test)
  add_test(NAME opforge_v3_8d_attempt11_preflight
           COMMAND opforge_v3_8d_attempt11_harness --preflight)
  add_test(NAME opforge_v3_8d_attempt12_preflight
           COMMAND opforge_v3_8d_attempt12_harness --preflight)
  add_test(NAME opforge_v3_8d_typed_evidence_projection
           COMMAND opforge_v3_8d_typed_evidence_projection)
  add_test(NAME opforge_v3_8d_release_path_singularity
           COMMAND opforge_v3_8d_release_path_singularity_tests)
  add_test(NAME opforge_v3_8d_release_attempt_source_guard
           COMMAND opforge_v3_8d_release_attempt_source_guard)
  add_test(NAME opforge_v3_8d_forensic_remediation
           COMMAND opforge_v3_8d_forensic_remediation_tests)
  # Attempt #14 is a frozen historical evaluation, not a production test. It
  # remains buildable and can be invoked explicitly, but must never be run by
  # the default CTest gate after its historical verdict.
  option(OPFORGE_ENABLE_HISTORICAL_ATTEMPT14_CTEST
         "Register frozen Attempt #14 historical controls with CTest" OFF)
  if(OPFORGE_ENABLE_HISTORICAL_ATTEMPT14_CTEST)
    add_test(NAME opforge_v3_8d_attempt14_preflight
             COMMAND opforge_v3_8d_attempt14_harness --preflight)
    add_test(NAME opforge_v3_8d_attempt14_self_test
             COMMAND opforge_v3_8d_attempt14_harness --self-test)
  endif()
  add_test(NAME opforge_v3_8d_attempt14_validator_regression
           COMMAND opforge_v3_8d_attempt14_harness --validator-self-test)
  set_tests_properties(opforge_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_semantic_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_quotient_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_bidirectional_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_proof_planning_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_verification_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_utility_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_generation_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_constraint_guided_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_rich_semantics_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_search_scalability_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_formal_verification_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_grand_evaluation_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_rich_to_reasoning_adapter_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_architecture_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_1_research_lifecycle_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_2_conjecture_generation_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_3_strategy_selection_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_4_research_backtracking_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_5_multi_stage_lemma_reuse_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_6_research_scheduling_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_7_verification_feedback_proof_repair_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8r_integration_remediation_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8c_positive_closure_pipeline_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8c_r_autonomous_verification_repair_handoff_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8c_s_autonomous_research_bootstrap_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8e_shared_consumer_root_closure_tests PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8b_harness_smoke PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8b_attempt2_harness_smoke PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8d_harness_smoke PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8d_attempt8_harness_smoke PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8d_attempt9_harness_smoke PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8d_scientific_runner_integration
                       PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8d_attempt11_preflight
                       PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8d_attempt12_preflight
                       PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8d_typed_evidence_projection
                       PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8d_release_path_singularity
                       PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8d_release_attempt_source_guard
                       PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  set_tests_properties(opforge_v3_8d_attempt14_validator_regression
                       PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  if(OPFORGE_ENABLE_HISTORICAL_ATTEMPT14_CTEST)
    set_tests_properties(opforge_v3_8d_attempt14_preflight
                         PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
    set_tests_properties(opforge_v3_8d_attempt14_self_test
                         PROPERTIES WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
  endif()
endif()
