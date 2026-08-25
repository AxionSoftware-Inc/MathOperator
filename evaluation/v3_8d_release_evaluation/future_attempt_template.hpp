#pragma once

#include "release_evaluator.hpp"

#include <string>
#include <vector>

namespace opforge::evaluation::v38d_release {

// This is the prospective Attempt #13-facing API.  It deliberately accepts
// only frozen problem/policy/contract/provenance inputs and delegates all
// scientific evidence handling to evaluate_release_case().
struct FutureAttemptCase {
  opforge::research::v3::ResearchProblem problem;
  opforge::research::v3::AutonomousResearchPolicy policy;
  evidence::FamilyEvaluationContract contract;
  EvaluationProvenance provenance;
};

struct FutureAttemptReport {
  std::vector<ReleaseCaseEvaluation> cases;
  ReleaseAggregate aggregate;
};

struct FutureAttemptPreflightResult {
  bool valid{true};
  std::vector<std::string> errors;
};

// Fixture-only validation. It checks that every positive family has an
// admissible route in the declared problem/policy/scope before execution;
// it never inspects or supplies a production answer.
FutureAttemptPreflightResult preflight_future_attempt(
    const std::vector<FutureAttemptCase>& cases);

FutureAttemptReport run_future_attempt_template(
    const std::vector<FutureAttemptCase>& frozen_cases);

}  // namespace opforge::evaluation::v38d_release
