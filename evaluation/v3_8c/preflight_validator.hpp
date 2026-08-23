#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace opforge::evaluation::closure {

// Evaluation-side manifest contract only.  It validates that a future
// scenario declares a meaningful executable route; it never runs the solver,
// reads a hidden answer, or supplies a target to production code.
struct ScenarioPreflightRecord {
  std::string scenario_id;
  bool expects_target_proof{false};
  std::string generated_lemma_id;
  std::string consumer_goal_id;
  std::vector<std::string> shared_consumer_goal_ids;
  bool expects_repair{false};
  bool repair_eventually_discharges{false};
  // Required only for an expected TARGET_PROVED case.  These are declarative
  // witness facts for the evaluator-side contract, never solver inputs.
  bool target_supplied_as_trusted_fact{false};
  bool required_language_supported{false};
  bool premises_present_or_discoverable{false};
  bool derivation_chain_expressible{false};
  bool verifier_capability_available{false};
  bool requires_evaluator_feedback{false};
};

struct PreflightResult {
  bool valid{true};
  std::vector<std::string> errors;
};

PreflightResult validate_closure_manifest(const std::vector<ScenarioPreflightRecord>& records);

}  // namespace opforge::evaluation::closure
