#include "opforge/v4a/research.hpp"

#include <algorithm>
#include <deque>
#include <map>
#include <optional>
#include <set>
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
  scheduler::WorkIdentity identity;
  identity.target_digest = target.canonical();
  identity.context_digest = context.canonical();
  identity.regime_digest = regime_id;
  identity.strategy_id = strategy.canonical();
  identity.evidence_state_digest = evidence_state_digest;
  return identity;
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
constexpr const char* kProofTheoryId = "operator-algebra-v1";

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

bool valid_equality(const proof::Equality& equality) {
  if (!equality.left || !equality.right) return false;
  const auto left = algebra::infer_type(equality.left);
  const auto right = algebra::infer_type(equality.right);
  return left.status == algebra::TypeStatus::Valid &&
         right.status == algebra::TypeStatus::Valid && left.type == right.type;
}

std::vector<std::string> canonical_dependencies(std::vector<std::string> dependencies) {
  std::sort(dependencies.begin(), dependencies.end());
  dependencies.erase(std::unique(dependencies.begin(), dependencies.end()), dependencies.end());
  return dependencies;
}

std::string lemma_key(const proof::Equality& target, const proof::ProofContext& base_context,
                     const std::string& theory_id,
                     const std::vector<std::string>& dependencies) {
  std::string result = "lemma(target=" + target.canonical() + ";base=" +
                      base_context.canonical() + ";regime=" + base_context.regime_id +
                      ";theory=" + theory_id + ";deps=";
  for (const auto& dependency : dependencies)
    result += std::to_string(dependency.size()) + ":" + dependency + ";";
  return result + ")";
}

bool append_dependency(const std::map<std::string, LemmaNode>& nodes,
                       const std::string& id, const std::string& base_context_digest,
                       const std::string& regime_id,
                       const normalization::NormalizationTheory& theory,
                       proof::ProofContext& working, std::set<std::string>& active,
                       std::set<std::string>& done, std::string& reason) {
  if (done.find(id) != done.end()) return true;
  if (!active.insert(id).second) {
    reason = "derivation DAG contains a dependency cycle";
    return false;
  }
  const auto iterator = nodes.find(id);
  if (iterator == nodes.end()) {
    active.erase(id);
    reason = "derivation DAG dependency is missing";
    return false;
  }
  const auto& node = iterator->second;
  if (!node.valid()) {
    active.erase(id);
    reason = "derivation DAG contains an invalid lemma node";
    return false;
  }
  if (node.source_context_digest != base_context_digest || node.regime_id != regime_id) {
    active.erase(id);
    reason = "lemma dependency was created under a different context or regime";
    return false;
  }
  for (const auto& dependency : node.dependency_ids) {
    if (!append_dependency(nodes, dependency, base_context_digest, regime_id, theory,
                           working, active, done, reason)) {
      active.erase(id);
      return false;
    }
  }
  working.refresh_id();
  if (node.certificate.context_id != working.id ||
      node.certificate.regime_id != working.regime_id ||
      node.certificate.theory_id != kProofTheoryId ||
      node.certificate.target.canonical() != node.conclusion.canonical() ||
      !proof::replay(node.certificate, working, theory)) {
    active.erase(id);
    reason = "lemma certificate failed replay in its materialized dependency context";
    return false;
  }
  working.add_equality(node.conclusion);
  active.erase(id);
  done.insert(id);
  return true;
}

std::optional<proof::ProofContext> materialize_dependencies(
    const std::map<std::string, LemmaNode>& nodes, const proof::ProofContext& base_context,
    const std::vector<std::string>& dependencies,
    const normalization::NormalizationTheory& theory, std::string& reason) {
  proof::ProofContext working = base_context;
  working.refresh_id();
  std::set<std::string> active;
  std::set<std::string> done;
  const auto base_digest = base_context.canonical();
  for (const auto& dependency : dependencies) {
    if (!append_dependency(nodes, dependency, base_digest, base_context.regime_id, theory,
                           working, active, done, reason))
      return std::nullopt;
  }
  return working;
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
  result.budget = state.budget;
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
    result.status = BidirectionalStatus::Unknown;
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
        result.status = BidirectionalStatus::Unknown;
        result.reason = "typed frontier met, but proof kernel did not replay a certificate";
      }
      return result;
    }
    expand_forward = !expand_forward;
  }

  result.status = BidirectionalStatus::Exhausted;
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
    case BidirectionalStatus::Exhausted: return "exhausted";
    case BidirectionalStatus::BudgetEnded: return "budget-ended";
    case BidirectionalStatus::Unknown: return "unknown";
    case BidirectionalStatus::Invalid: return "invalid";
  }
  return "unknown";
}

bool LemmaNode::valid() const {
  if (id.empty() || !valid_equality(conclusion) || source_context_digest.empty() ||
      regime_id.empty() || theory_id != kProofTheoryId || certificate.context_id.empty() ||
      certificate.regime_id != regime_id || certificate.theory_id != theory_id ||
      certificate.target.canonical() != conclusion.canonical())
    return false;
  if (!std::is_sorted(dependency_ids.begin(), dependency_ids.end()) ||
      std::adjacent_find(dependency_ids.begin(), dependency_ids.end()) != dependency_ids.end())
    return false;
  return true;
}

std::string LemmaNode::canonical() const {
  std::string result = "lemma-node(id=" + id + ";conclusion=" + conclusion.canonical() +
                       ";source=" + source_context_digest + ";regime=" + regime_id +
                       ";theory=" + theory_id + ";deps=";
  for (const auto& dependency : dependency_ids)
    result += std::to_string(dependency.size()) + ":" + dependency + ";";
  result += ";certificate-context=" + certificate.context_id + ";steps=" +
            std::to_string(certificate.steps.size()) + ";step-data=";
  for (const auto& step : certificate.steps) {
    result += step.rule + "=" + step.conclusion.canonical() + "[";
    for (const auto& premise : step.premise_labels)
      result += std::to_string(premise.size()) + ":" + premise + ";";
    result += "];";
  }
  return result + ")";
}

LemmaSynthesisResult DerivationDag::synthesize(
    const proof::Equality& target, const proof::ProofContext& base_context,
    std::vector<std::string> dependency_ids,
    const normalization::NormalizationTheory& theory) {
  LemmaSynthesisResult result;
  dependency_ids = canonical_dependencies(std::move(dependency_ids));
  if (!valid_equality(target)) {
    result.status = LemmaStatus::Invalid;
    result.reason = "lemma target is null, ill-typed, or type-inconsistent";
    return result;
  }
  if (base_context.regime_id.empty()) {
    result.status = LemmaStatus::Invalid;
    result.reason = "lemma source context has an empty regime";
    return result;
  }

  std::string reason;
  const auto materialized = materialize_dependencies(nodes_, base_context, dependency_ids,
                                                      theory, reason);
  if (!materialized) {
    result.status = LemmaStatus::Invalid;
    result.reason = reason;
    return result;
  }
  const auto proof_result = proof::prove(target, *materialized, theory);
  if (!proof_result.proved()) {
    result.status = LemmaStatus::Unresolved;
    result.reason = proof_result.reason.empty() ? "proof kernel left lemma unresolved"
                                                 : proof_result.reason;
    return result;
  }
  if (!proof::replay(proof_result.certificate, *materialized, theory)) {
    result.status = LemmaStatus::Invalid;
    result.reason = "proof kernel produced a certificate that did not replay";
    return result;
  }

  LemmaNode node;
  node.conclusion = target;
  node.certificate = proof_result.certificate;
  node.source_context_digest = base_context.canonical();
  node.regime_id = base_context.regime_id;
  node.theory_id = kProofTheoryId;
  node.dependency_ids = dependency_ids;
  node.id = lemma_key(target, base_context, node.theory_id, dependency_ids);
  if (!node.valid()) {
    result.status = LemmaStatus::Invalid;
    result.reason = "synthesized lemma node failed structural validation";
    return result;
  }

  const auto existing = nodes_.find(node.id);
  if (existing != nodes_.end()) {
    if (!existing->second.valid() || existing->second.canonical() != node.canonical()) {
      result.status = LemmaStatus::Invalid;
      result.reason = "existing lemma ID maps to non-deterministic or invalid content";
      return result;
    }
    result.status = LemmaStatus::Reused;
    result.lemma_id = existing->first;
    result.node = existing->second;
    result.reason = "identical lemma was already synthesized in the derivation DAG";
    return result;
  }

  nodes_.emplace(node.id, node);
  result.status = LemmaStatus::Synthesized;
  result.lemma_id = node.id;
  result.node = node;
  result.reason = "lemma synthesized and inserted into the derivation DAG";
  return result;
}

proof::ProofResult DerivationDag::prove_for(
    const proof::Equality& target, const proof::ProofContext& base_context,
    const std::vector<std::string>& dependency_ids,
    const normalization::NormalizationTheory& theory) const {
  proof::ProofResult result;
  if (!valid_equality(target)) {
    result.status = proof::ProofStatus::Rejected;
    result.reason = "consumer target is null, ill-typed, or type-inconsistent";
    return result;
  }
  const auto dependencies = canonical_dependencies(dependency_ids);
  std::string reason;
  const auto materialized = materialize_dependencies(nodes_, base_context, dependencies,
                                                      theory, reason);
  if (!materialized) {
    result.status = proof::ProofStatus::Rejected;
    result.reason = reason;
    return result;
  }
  result = proof::prove(target, *materialized, theory);
  if (!result.proved()) return result;
  if (!proof::replay(result.certificate, *materialized, theory)) {
    result.status = proof::ProofStatus::Rejected;
    result.reason = "consumer proof certificate failed independent replay";
  }
  return result;
}

bool DerivationDag::replay(const proof::ProofContext& base_context,
                           const normalization::NormalizationTheory& theory,
                           std::string* reason) const {
  if (base_context.regime_id.empty()) {
    if (reason) *reason = "DAG replay context has an empty regime";
    return false;
  }
  const auto base_digest = base_context.canonical();
  for (const auto& [id, node] : nodes_) {
    proof::ProofContext working = base_context;
    std::set<std::string> active;
    std::set<std::string> done;
    std::string local_reason;
    if (!append_dependency(nodes_, id, base_digest, base_context.regime_id, theory, working,
                           active, done, local_reason)) {
      if (reason) *reason = local_reason;
      return false;
    }
  }
  if (reason) reason->clear();
  return true;
}

std::optional<LemmaNode> DerivationDag::find(const std::string& lemma_id) const {
  const auto iterator = nodes_.find(lemma_id);
  if (iterator == nodes_.end()) return std::nullopt;
  return iterator->second;
}

const char* to_string(LemmaStatus status) {
  switch (status) {
    case LemmaStatus::Synthesized: return "synthesized";
    case LemmaStatus::Reused: return "reused";
    case LemmaStatus::Unresolved: return "unresolved";
    case LemmaStatus::Invalid: return "invalid";
  }
  return "unknown";
}

namespace {

std::string canonical_dependency_digest(const std::vector<EvidenceDependency>& dependencies) {
  auto ordered = dependencies;
  std::sort(ordered.begin(), ordered.end(), [](const EvidenceDependency& left,
                                               const EvidenceDependency& right) {
    if (left.id != right.id) return left.id < right.id;
    return left.evidence_digest < right.evidence_digest;
  });
  std::string result = "deps(";
  for (const auto& dependency : ordered)
    result += std::to_string(dependency.canonical().size()) + ":" + dependency.canonical() + ";";
  return result + ")";
}

}  // namespace

bool EvidenceDependency::valid() const {
  return !id.empty() && !evidence_digest.empty();
}

std::string EvidenceDependency::canonical() const {
  return "dependency(id=" + id + ";evidence=" + evidence_digest + ")";
}

bool DependencyAwareCacheKey::valid() const {
  if (work.target_digest.empty() || work.context_digest.empty() || work.regime_digest.empty() ||
      work.strategy_id.empty() || work.evidence_state_digest.empty())
    return false;
  std::set<std::string> seen;
  for (const auto& dependency : dependencies) {
    if (!dependency.valid() || !seen.insert(dependency.id).second) return false;
  }
  if (work.dependency_digest != canonical_dependency_digest(dependencies)) return false;
  return true;
}

std::string DependencyAwareCacheKey::canonical() const {
  auto ordered = dependencies;
  std::sort(ordered.begin(), ordered.end(), [](const EvidenceDependency& left,
                                               const EvidenceDependency& right) {
    if (left.id != right.id) return left.id < right.id;
    return left.evidence_digest < right.evidence_digest;
  });
  std::string result = "dependency-cache-key(work=" + work.canonical() + ";deps=";
  for (const auto& dependency : ordered)
    result += std::to_string(dependency.canonical().size()) + ":" + dependency.canonical() + ";";
  return result + ")";
}

DependencyAwareCacheKey dependency_cache_key(
    const BoundedSearchState& state, std::vector<EvidenceDependency> dependencies) {
  if (!state.valid()) return {};
  std::sort(dependencies.begin(), dependencies.end(), [](const EvidenceDependency& left,
                                                          const EvidenceDependency& right) {
    if (left.id != right.id) return left.id < right.id;
    return left.evidence_digest < right.evidence_digest;
  });
  auto work = state.work_identity();
  work.dependency_digest = canonical_dependency_digest(dependencies);
  return {std::move(work), std::move(dependencies)};
}

CacheDecision DependencyAwareResearchCache::admit(const DependencyAwareCacheKey& key) const {
  CacheDecision decision;
  decision.key = key.canonical();
  if (!key.valid()) {
    decision.admission = CacheAdmission::Rejected;
    decision.reason = "dependency-aware cache key is invalid";
    return decision;
  }
  if (entries_.find(decision.key) != entries_.end()) {
    decision.admission = CacheAdmission::Suppressed;
    decision.reason = "identical dependency-aware research state is cached";
    return decision;
  }
  decision.admission = CacheAdmission::Execute;
  decision.reason = "dependency-aware research state is new or invalidated";
  return decision;
}

void DependencyAwareResearchCache::record_unresolved(const DependencyAwareCacheKey& key) {
  if (!key.valid()) return;
  const auto canonical = key.canonical();
  const auto iterator = entries_.find(canonical);
  if (iterator != entries_.end() && iterator->second.status == EntryStatus::Accepted) return;
  entries_[canonical] = {key, EntryStatus::Unresolved};
}

void DependencyAwareResearchCache::record_accepted(const DependencyAwareCacheKey& key) {
  if (!key.valid()) return;
  entries_[key.canonical()] = {key, EntryStatus::Accepted};
}

std::size_t DependencyAwareResearchCache::invalidate_dependency(
    const std::string& dependency_id, const std::string& new_evidence_digest) {
  if (dependency_id.empty() || new_evidence_digest.empty()) return 0;
  std::size_t invalidated = 0;
  for (auto iterator = entries_.begin(); iterator != entries_.end();) {
    bool affected = false;
    for (const auto& dependency : iterator->second.key.dependencies) {
      if (dependency.id == dependency_id && dependency.evidence_digest != new_evidence_digest) {
        affected = true;
        break;
      }
    }
    if (!affected) {
      ++iterator;
      continue;
    }
    iterator = entries_.erase(iterator);
    ++invalidated;
  }
  return invalidated;
}

const char* to_string(CacheAdmission admission) {
  switch (admission) {
    case CacheAdmission::Execute: return "execute";
    case CacheAdmission::Suppressed: return "suppressed";
    case CacheAdmission::Rejected: return "rejected";
  }
  return "unknown";
}

ResearchScheduleDecision ResearchSchedulerCoordinator::admit(
    const BoundedSearchState& state, std::vector<EvidenceDependency> dependencies) {
  ResearchScheduleDecision decision;
  decision.key = dependency_cache_key(state, std::move(dependencies));
  if (!decision.key.valid()) {
    decision.admission = ResearchAdmission::Rejected;
    decision.reason = "research scheduler rejected an invalid dependency-aware state";
    return decision;
  }

  const auto cache_decision = cache_.admit(decision.key);
  if (cache_decision.admission == CacheAdmission::Suppressed) {
    decision.admission = ResearchAdmission::Suppressed;
    decision.reason = "research cache already contains this dependency-aware state";
    return decision;
  }
  const auto scheduler_decision = scheduler_.admit(decision.key.work);
  if (!scheduler_decision.execute()) {
    decision.admission = ResearchAdmission::Suppressed;
    decision.reason = scheduler_decision.reason;
    return decision;
  }

  const auto key = decision.key.canonical();
  known_keys_[key] = decision.key;
  if (!in_flight_.insert(key).second) {
    decision.admission = ResearchAdmission::Coalesced;
    decision.reason = "identical research work is already in flight";
    return decision;
  }
  decision.admission = ResearchAdmission::Execute;
  decision.reason = "research work admitted as a new in-flight group";
  return decision;
}

bool ResearchSchedulerCoordinator::complete_unresolved(const DependencyAwareCacheKey& key) {
  if (!key.valid()) return false;
  const auto canonical = key.canonical();
  known_keys_[canonical] = key;
  in_flight_.erase(canonical);
  cache_.record_unresolved(key);
  scheduler_.record_unresolved(key.work);
  return true;
}

bool ResearchSchedulerCoordinator::complete_accepted(const DependencyAwareCacheKey& key) {
  if (!key.valid()) return false;
  const auto canonical = key.canonical();
  known_keys_[canonical] = key;
  in_flight_.erase(canonical);
  cache_.record_accepted(key);
  scheduler_.clear(key.work);
  return true;
}

std::size_t ResearchSchedulerCoordinator::invalidate_dependency(
    const std::string& dependency_id, const std::string& new_evidence_digest) {
  if (dependency_id.empty() || new_evidence_digest.empty()) return 0;
  for (const auto& [canonical, key] : known_keys_) {
    for (const auto& dependency : key.dependencies) {
      if (dependency.id == dependency_id && dependency.evidence_digest != new_evidence_digest) {
        scheduler_.clear(key.work);
        break;
      }
    }
  }
  return cache_.invalidate_dependency(dependency_id, new_evidence_digest);
}

const char* to_string(ResearchAdmission admission) {
  switch (admission) {
    case ResearchAdmission::Execute: return "execute";
    case ResearchAdmission::Coalesced: return "coalesced";
    case ResearchAdmission::Suppressed: return "suppressed";
    case ResearchAdmission::Rejected: return "rejected";
  }
  return "unknown";
}

}  // namespace opforge::v4a::research
