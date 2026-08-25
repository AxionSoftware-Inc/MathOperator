#pragma once

#include "release_evaluator.hpp"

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

FutureAttemptReport run_future_attempt_template(
    const std::vector<FutureAttemptCase>& frozen_cases);

}  // namespace opforge::evaluation::v38d_release
