#include "opforge/v4a/research.hpp"

#include <algorithm>
#include <deque>
#include <map>
#include <optional>
#include <utility>
#include <vector>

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
    case StrategyKind::BidirectionalProof:
      return id == "proof-bidirectional-v1" && emits_proof && !emits_counterexample &&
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
    case StrategyKind::BidirectionalProof:
      return {kind, "proof-bidirectional-v1", true, false, true, false};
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
  if (context.regime_id != regime_id) {
    if (reason) *reason = "bounded search regime does not match its proof context";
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
    case StrategyKind::BidirectionalProof: return "bidirectional-proof";
    case StrategyKind::ExactFiniteModel: return "exact-finite-model";
    case StrategyKind::ExactInfiniteModel: return "exact-infinite-model";
  }
  return "unknown";
}

namespace {

using algebra::TermPtr;

struct FrontierEdge {
  TermPtr neighbor;
  std::string label;
};

using FrontierMap = std::map<std::string, FrontierNode>;

bool typed_equality(const proof::Equality& equality) {
  if (!equality.left || !equality.right) return false;
  const auto left = algebra::infer_type(equality.left);
  const auto right = algebra::infer_type(equality.right);
  return left.status == algebra::TypeStatus::Valid &&
         right.status == algebra::TypeStatus::Valid && left.type == right.type;
}

std::map<std::string, std::vector<FrontierEdge>> equality_adjacency(
    const proof::ProofContext& context) {
  std::map<std::string, std::vector<FrontierEdge>> adjacency;
  for (const auto& fact : context.facts) {
    if (fact.kind != proof::FactKind::Equality || !typed_equality(fact.equality)) continue;
    const auto left = fact.equality.left;
    const auto right = fact.equality.right;
    const auto label = fact.equality.label.empty() ? fact.label : fact.equality.label;
    adjacency[left->canonical()].push_back({right, label});
    adjacency[right->canonical()].push_back({left, label});
  }
  for (auto& [digest, edges] : adjacency) {
    std::sort(edges.begin(), edges.end(), [](const FrontierEdge& left,
                                             const FrontierEdge& right) {
      if (left.neighbor->canonical() != right.neighbor->canonical())
        return left.neighbor->canonical() < right.neighbor->canonical();
      return left.label < right.label;
    });
  }
  return adjacency;
}

std::optional<FrontierMeeting> meeting_for(const FrontierMap& forward,
                                           const FrontierMap& backward,
                                           const std::string& digest) {
  const auto forward_it = forward.find(digest);
  const auto backward_it = backward.find(digest);
  if (forward_it == forward.end() || backward_it == backward.end()) return std::nullopt;
  return FrontierMeeting{digest, forward_it->second, backward_it->second};
}

}  // namespace

bool FrontierNode::valid() const {
  if (!term) return false;
  const auto inferred = algebra::infer_type(term);
  return inferred.status == algebra::TypeStatus::Valid;
}

std::string FrontierNode::canonical() const {
  return "frontier(direction=" + std::string(to_string(direction)) + ";term=" +
         (term ? term->canonical() : "<null>") + ";depth=" + std::to_string(depth) +
         ";parent=" + parent_term_digest + ";via=" + via_label + ")";
}

bool FrontierMeeting::valid() const {
  return !term_digest.empty() && forward.valid() && backward.valid() &&
         forward.direction == FrontierDirection::Forward &&
         backward.direction == FrontierDirection::Backward &&
         forward.term->canonical() == term_digest && backward.term->canonical() == term_digest;
}

std::string FrontierMeeting::canonical() const {
  return "meeting(term=" + term_digest + ";forward=" + forward.canonical() +
         ";backward=" + backward.canonical() + ")";
}

BidirectionalSearchResult bidirectional_prove(const BoundedSearchState& state) {
  BidirectionalSearchResult result;
  result.usage = state.usage;
  std::string invalid_reason;
  if (!state.valid(&invalid_reason)) {
    result.status = BidirectionalStatus::Invalid;
    result.reason = invalid_reason;
    return result;
  }
  if (state.strategy.kind != StrategyKind::BidirectionalProof) {
    result.status = BidirectionalStatus::Invalid;
    result.reason = "bidirectional executor requires the bidirectional proof strategy";
    return result;
  }

  const auto left_digest = state.target.left->canonical();
  const auto right_digest = state.target.right->canonical();
  FrontierMap forward;
  FrontierMap backward;
  std::deque<std::string> forward_queue;
  std::deque<std::string> backward_queue;
  forward.emplace(left_digest,
                  FrontierNode{state.target.left, FrontierDirection::Forward, 0, {}, {}});
  backward.emplace(right_digest,
                   FrontierNode{state.target.right, FrontierDirection::Backward, 0, {}, {}});
  forward_queue.push_back(left_digest);
  backward_queue.push_back(right_digest);

  if (left_digest == right_digest) {
    const auto meeting = meeting_for(forward, backward, left_digest);
    if (meeting) result.meeting = meeting;
  }

  if (result.meeting) {
    const auto proof_result = proof::prove(state.target, state.context);
    if (proof_result.proved() && proof::replay(proof_result.certificate, state.context)) {
      result.status = BidirectionalStatus::Found;
      result.certificate = proof_result.certificate;
      result.reason = "typed root frontier meeting replayed by proof kernel";
      return result;
    }
    result.status = BidirectionalStatus::Unresolved;
    result.reason = "frontier meeting did not yield a replayable proof certificate";
    return result;
  }

  const auto adjacency = equality_adjacency(state.context);
  if (state.budget.max_frontier_nodes - result.usage.frontier_nodes < 2) {
    result.status = BidirectionalStatus::BudgetEnded;
    result.reason = "frontier-node budget ended before both roots could be admitted";
    return result;
  }
  result.usage.frontier_nodes += 2;

  bool expand_forward = true;
  while (!forward_queue.empty() || !backward_queue.empty()) {
    if (result.usage.steps >= state.budget.max_steps) {
      result.status = BidirectionalStatus::BudgetEnded;
      result.reason = "step budget ended before a typed frontier meeting";
      return result;
    }

    const bool use_forward = (expand_forward && !forward_queue.empty()) || backward_queue.empty();
    auto& queue = use_forward ? forward_queue : backward_queue;
    auto& own = use_forward ? forward : backward;
    const auto& other = use_forward ? backward : forward;
    const auto direction = use_forward ? FrontierDirection::Forward : FrontierDirection::Backward;
    const auto current_digest = queue.front();
    queue.pop_front();
    const auto current = own.find(current_digest);
    if (current == own.end()) continue;
    ++result.usage.steps;

    const auto neighbors = adjacency.find(current_digest);
    if (neighbors != adjacency.end()) {
      for (const auto& edge : neighbors->second) {
        const auto neighbor_digest = edge.neighbor->canonical();
        FrontierNode candidate{edge.neighbor, direction, current->second.depth + 1,
                               current_digest, edge.label};
        const auto other_it = other.find(neighbor_digest);
        if (other_it != other.end()) {
          if (use_forward) {
            result.meeting = FrontierMeeting{neighbor_digest, candidate, other_it->second};
          } else {
            result.meeting = FrontierMeeting{neighbor_digest, other_it->second, candidate};
          }
          break;
        }
        if (own.find(neighbor_digest) != own.end()) continue;
        if (result.usage.frontier_nodes >= state.budget.max_frontier_nodes) {
          result.status = BidirectionalStatus::BudgetEnded;
          result.reason = "frontier-node budget ended during typed expansion";
          return result;
        }
        own.emplace(neighbor_digest, candidate);
        queue.push_back(neighbor_digest);
        ++result.usage.frontier_nodes;
      }
    }

    if (result.meeting) {
      if (!result.meeting->valid()) {
        result.status = BidirectionalStatus::Invalid;
        result.reason = "typed frontier produced an invalid meeting record";
        return result;
      }
      const auto proof_result = proof::prove(state.target, state.context);
      if (proof_result.proved() && proof::replay(proof_result.certificate, state.context)) {
        result.status = BidirectionalStatus::Found;
        result.certificate = proof_result.certificate;
        result.reason = "typed forward/backward frontier meeting replayed by proof kernel";
      } else {
        result.status = BidirectionalStatus::Unresolved;
        result.reason = "typed frontier met, but proof kernel did not replay a certificate";
      }
      return result;
    }
    expand_forward = !expand_forward;
  }

  result.status = BidirectionalStatus::Unresolved;
  result.reason = "typed frontier search exhausted without a meeting";
  return result;
}

const char* to_string(FrontierDirection direction) {
  switch (direction) {
    case FrontierDirection::Forward: return "forward";
    case FrontierDirection::Backward: return "backward";
  }
  return "unknown";
}

const char* to_string(BidirectionalStatus status) {
  switch (status) {
    case BidirectionalStatus::Found: return "found";
    case BidirectionalStatus::BudgetEnded: return "budget-ended";
    case BidirectionalStatus::Unresolved: return "unresolved";
    case BidirectionalStatus::Invalid: return "invalid";
  }
  return "unknown";
}

}  // namespace opforge::v4a::research
