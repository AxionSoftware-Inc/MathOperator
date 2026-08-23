#include "preflight_validator.hpp"

#include <algorithm>

namespace opforge::evaluation::closure {

PreflightResult validate_closure_manifest(const std::vector<ScenarioPreflightRecord>& records) {
  PreflightResult result;
  for (const auto& record : records) {
    if (record.scenario_id.empty()) result.errors.push_back("scenario identity is required");
    if (record.expects_target_proof) {
      if (record.scenario_id.empty()) result.errors.push_back("target-proof scenario has no declared identity");
      if (record.target_supplied_as_trusted_fact) result.errors.push_back("target-proof witness supplies the target as a trusted fact");
      if (!record.required_language_supported) result.errors.push_back("target-proof witness has no supported relation language");
      if (!record.premises_present_or_discoverable) result.errors.push_back("target-proof witness has no present/discoverable premises");
      if (!record.derivation_chain_expressible) result.errors.push_back("target-proof witness has no expressible derivation chain");
      if (!record.verifier_capability_available) result.errors.push_back("target-proof witness has no available verifier capability");
      if (record.requires_evaluator_feedback) result.errors.push_back("target-proof witness requires evaluator-only feedback");
    }
    if (!record.generated_lemma_id.empty() && !record.consumer_goal_id.empty() &&
        record.generated_lemma_id == record.consumer_goal_id)
      result.errors.push_back("lemma reuse must reference a distinct consumer goal");
    if (!record.shared_consumer_goal_ids.empty()) {
      auto consumers = record.shared_consumer_goal_ids;
      std::sort(consumers.begin(), consumers.end());
      consumers.erase(std::unique(consumers.begin(), consumers.end()), consumers.end());
      if (consumers.size() < 2) result.errors.push_back("shared lemma requires at least two distinct consumers");
    }
    if (record.expects_repair && !record.repair_eventually_discharges)
      result.errors.push_back("repair scenario must declare eventual discharge");
  }
  result.valid = result.errors.empty();
  return result;
}

}  // namespace opforge::evaluation::closure
