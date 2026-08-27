#include "opforge/v4a/research.hpp"

#include <utility>

namespace opforge::v4a::research {
namespace {

bool valid_target(const proof::Equality& target) {
  if (!target.left || !target.right) return false;
  const auto left = algebra::infer_type(target.left);
  const auto right = algebra::infer_type(target.right);
  return left.status == algebra::TypeStatus::Valid &&
         right.status == algebra::TypeStatus::Valid && left.type == right.type;
}

}  // namespace

bool StrategyContract::valid() const {
  if (!exact_evidence_only) return false;
  switch (kind) {
    case StrategyKind::ForwardProof:
      return id == "proof-forward-v1" && emits_proof && !emits_counterexample &&
             !requires_model_budget;
    case StrategyKind::BackwardProof:
      return id == "proof-backward-v1" && emits_proof && !emits_counterexample &&
             !requires_model_budget;
    case StrategyKind::ExactFiniteModel:
      return id == "model-finite-exact-v1" && !emits_proof && emits_counterexample &&
             requires_model_budget;
    case StrategyKind::ExactInfiniteModel:
      return id == "model-infinite-exact-v1" && !emits_proof && emits_counterexample &&
             !requires_model_budget;
  }
  return false;
}

std::string StrategyContract::canonical() const {
  return "strategy(kind=" + std::string(to_string(kind)) + ";id=" + id +
         ";proof=" + (emits_proof ? "true" : "false") + ";counterexample=" +
         (emits_counterexample ? "true" : "false") + ";exact=" +
         (exact_evidence_only ? "true" : "false") + ";model-budget=" +
         (requires_model_budget ? "true" : "false") + ")";
}

StrategyContract strategy_contract(StrategyKind kind) {
  switch (kind) {
    case StrategyKind::ForwardProof:
      return {kind, "proof-forward-v1", true, false, true, false};
    case StrategyKind::BackwardProof:
      return {kind, "proof-backward-v1", true, false, true, false};
    case StrategyKind::ExactFiniteModel:
      return {kind, "model-finite-exact-v1", false, true, true, true};
    case StrategyKind::ExactInfiniteModel:
      return {kind, "model-infinite-exact-v1", false, true, true, false};
  }
  return {};
}

bool SearchBudget::valid() const {
  return max_steps > 0 && max_frontier_nodes > 0;
}

std::string SearchBudget::canonical() const {
  return "budget(steps=" + std::to_string(max_steps) + ";models=" +
         std::to_string(max_models) + ";frontier=" +
         std::to_string(max_frontier_nodes) + ";lemmas=" +
         std::to_string(max_lemmas) + ")";
}

bool SearchUsage::within(const SearchBudget& budget) const {
  return steps <= budget.max_steps && models <= budget.max_models &&
         frontier_nodes <= budget.max_frontier_nodes && lemmas <= budget.max_lemmas;
}

std::string SearchUsage::canonical() const {
  return "usage(steps=" + std::to_string(steps) + ";models=" +
         std::to_string(models) + ";frontier=" +
         std::to_string(frontier_nodes) + ";lemmas=" +
         std::to_string(lemmas) + ")";
}

bool BoundedSearchState::valid(std::string* reason) const {
  if (!valid_target(target)) {
    if (reason) *reason = "bounded search target is null, ill-typed, or type-inconsistent";
    return false;
  }
  if (regime_id.empty()) {
    if (reason) *reason = "bounded search regime is empty";
    return false;
  }
  if (evidence_state_digest.empty()) {
    if (reason) *reason = "bounded search evidence-state digest is empty";
    return false;
  }
  if (!strategy.valid()) {
    if (reason) *reason = "bounded search strategy contract is invalid";
    return false;
  }
  if (!budget.valid()) {
    if (reason) *reason = "bounded search budget is invalid";
    return false;
  }
  if (strategy.requires_model_budget && budget.max_models == 0) {
    if (reason) *reason = "model strategy requires a positive model budget";
    return false;
  }
  if (!usage.within(budget)) {
    if (reason) *reason = "bounded search usage exceeds its declared budget";
    return false;
  }
  if (reason) reason->clear();
  return true;
}

std::string BoundedSearchState::canonical() const {
  return "research-state(target=" + target.canonical() + ",context=" +
         context.canonical() + ",regime=" + regime_id + ",evidence=" +
         evidence_state_digest + "," + strategy.canonical() + "," +
         budget.canonical() + "," + usage.canonical() + ")";
}

scheduler::WorkIdentity BoundedSearchState::work_identity() const {
  return {target.canonical(), context.canonical(), regime_id,
          strategy.canonical(), evidence_state_digest};
}

const char* to_string(StrategyKind kind) {
  switch (kind) {
    case StrategyKind::ForwardProof: return "forward-proof";
    case StrategyKind::BackwardProof: return "backward-proof";
    case StrategyKind::ExactFiniteModel: return "exact-finite-model";
    case StrategyKind::ExactInfiniteModel: return "exact-infinite-model";
  }
  return "unknown";
}

}  // namespace opforge::v4a::research
