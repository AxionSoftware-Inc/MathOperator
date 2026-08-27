#pragma once

#include "opforge/v4a/proof.hpp"
#include "opforge/v4a/scheduler.hpp"

#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace opforge::v4a::research {

enum class StrategyKind {
  ForwardProof,
  BackwardProof,
  BidirectionalProof,
  ExactFiniteModel,
  ExactInfiniteModel
};

struct StrategyContract {
  StrategyKind kind{StrategyKind::ForwardProof};
  std::string id;
  bool emits_proof{false};
  bool emits_counterexample{false};
  bool exact_evidence_only{true};
  bool requires_model_budget{false};

  bool valid() const;
  std::string canonical() const;
};

StrategyContract strategy_contract(StrategyKind kind);

struct SearchBudget {
  std::size_t max_steps{1};
  std::size_t max_models{0};
  std::size_t max_frontier_nodes{1};
  std::size_t max_lemmas{0};

  bool valid() const;
  std::string canonical() const;
};

struct SearchUsage {
  std::size_t steps{0};
  std::size_t models{0};
  std::size_t frontier_nodes{0};
  std::size_t lemmas{0};

  bool within(const SearchBudget& budget) const;
  std::string canonical() const;
};

// A bounded research state is a contract for a future search executor. It
// describes the obligation and its evidence boundary, but performs no search
// by itself.
struct BoundedSearchState {
  proof::Equality target;
  proof::ProofContext context;
  std::string regime_id;
  std::string evidence_state_digest;
  StrategyContract strategy;
  SearchBudget budget;
  SearchUsage usage;

  bool valid(std::string* reason = nullptr) const;
  std::string canonical() const;
  scheduler::WorkIdentity work_identity() const;
};

enum class FrontierDirection { Forward, Backward };

struct FrontierNode {
  algebra::TermPtr term;
  FrontierDirection direction{FrontierDirection::Forward};
  std::size_t depth{0};
  std::string parent_term_digest;
  std::string via_label;

  bool valid() const;
  std::string canonical() const;
};

struct FrontierMeeting {
  std::string term_digest;
  FrontierNode forward;
  FrontierNode backward;

  bool valid() const;
  std::string canonical() const;
};

enum class BidirectionalStatus {
  Found,
  Exhausted,
  BudgetEnded,
  Unknown,
  Invalid,
  Unresolved = Unknown
};

struct BidirectionalSearchResult {
  BidirectionalStatus status{BidirectionalStatus::Unknown};
  std::optional<proof::ProofCertificate> certificate;
  std::optional<FrontierMeeting> meeting;
  SearchBudget budget;
  SearchUsage usage;
  std::string reason;

  bool found() const { return status == BidirectionalStatus::Found && certificate.has_value(); }
  bool exhausted() const { return status == BidirectionalStatus::Exhausted; }
  bool budget_ended() const { return status == BidirectionalStatus::BudgetEnded; }
  bool unknown() const { return status == BidirectionalStatus::Unknown; }
  bool accounting_valid() const {
    if (status == BidirectionalStatus::Invalid || !budget.valid() || !usage.within(budget))
      return false;
    if (status == BidirectionalStatus::Found) return certificate.has_value();
    return !certificate.has_value();
  }
  std::size_t remaining_steps() const {
    return usage.steps >= budget.max_steps ? 0 : budget.max_steps - usage.steps;
  }
  std::size_t remaining_frontier_nodes() const {
    return usage.frontier_nodes >= budget.max_frontier_nodes
               ? 0
               : budget.max_frontier_nodes - usage.frontier_nodes;
  }
};

// Execute the bounded bidirectional proof strategy over typed equality facts.
// A frontier meeting is not itself a proof: the ordinary proof kernel must
// produce a replayable certificate before the result can be Found.
BidirectionalSearchResult bidirectional_prove(const BoundedSearchState& state);

enum class LemmaStatus { Synthesized, Reused, Unresolved, Invalid };

struct LemmaNode {
  std::string id;
  proof::Equality conclusion;
  proof::ProofCertificate certificate;
  std::string source_context_digest;
  std::string regime_id;
  std::string theory_id;
  std::vector<std::string> dependency_ids;

  bool valid() const;
  std::string canonical() const;
};

struct LemmaSynthesisResult {
  LemmaStatus status{LemmaStatus::Unresolved};
  std::string lemma_id;
  std::optional<LemmaNode> node;
  std::string reason;

  bool accepted() const {
    return status == LemmaStatus::Synthesized || status == LemmaStatus::Reused;
  }
};

class DerivationDag {
 public:
  LemmaSynthesisResult synthesize(
      const proof::Equality& target, const proof::ProofContext& base_context,
      std::vector<std::string> dependency_ids = {},
      const normalization::NormalizationTheory& theory =
          normalization::NormalizationTheory::operator_algebra());

  proof::ProofResult prove_for(
      const proof::Equality& target, const proof::ProofContext& base_context,
      const std::vector<std::string>& dependency_ids = {},
      const normalization::NormalizationTheory& theory =
          normalization::NormalizationTheory::operator_algebra()) const;

  bool replay(const proof::ProofContext& base_context,
              const normalization::NormalizationTheory& theory =
                  normalization::NormalizationTheory::operator_algebra(),
              std::string* reason = nullptr) const;

  std::optional<LemmaNode> find(const std::string& lemma_id) const;
  std::size_t size() const { return nodes_.size(); }

 private:
  std::map<std::string, LemmaNode> nodes_;
};

struct EvidenceDependency {
  std::string id;
  std::string evidence_digest;

  bool valid() const;
  std::string canonical() const;
};

struct DependencyAwareCacheKey {
  scheduler::WorkIdentity work;
  std::vector<EvidenceDependency> dependencies;

  bool valid() const;
  std::string canonical() const;
};

DependencyAwareCacheKey dependency_cache_key(
    const BoundedSearchState& state, std::vector<EvidenceDependency> dependencies = {});

enum class CacheAdmission { Execute, Suppressed, Rejected };

struct CacheDecision {
  CacheAdmission admission{CacheAdmission::Rejected};
  std::string key;
  std::string reason;

  bool execute() const { return admission == CacheAdmission::Execute; }
};

class DependencyAwareResearchCache {
 public:
  CacheDecision admit(const DependencyAwareCacheKey& key) const;
  void record_unresolved(const DependencyAwareCacheKey& key);
  void record_accepted(const DependencyAwareCacheKey& key);
  std::size_t invalidate_dependency(const std::string& dependency_id,
                                    const std::string& new_evidence_digest);
  std::size_t entry_count() const { return entries_.size(); }

 private:
  enum class EntryStatus { Unresolved, Accepted };
  struct Entry {
    DependencyAwareCacheKey key;
    EntryStatus status{EntryStatus::Unresolved};
  };

  std::map<std::string, Entry> entries_;
};

enum class ResearchAdmission { Execute, Coalesced, Suppressed, Rejected };

struct ResearchScheduleDecision {
  ResearchAdmission admission{ResearchAdmission::Rejected};
  DependencyAwareCacheKey key;
  std::string reason;

  bool execute() const { return admission == ResearchAdmission::Execute; }
};

class ResearchSchedulerCoordinator {
 public:
  ResearchScheduleDecision admit(
      const BoundedSearchState& state, std::vector<EvidenceDependency> dependencies = {});
  bool complete_unresolved(const DependencyAwareCacheKey& key);
  bool complete_accepted(const DependencyAwareCacheKey& key);
  std::size_t invalidate_dependency(const std::string& dependency_id,
                                    const std::string& new_evidence_digest);
  std::size_t in_flight_count() const { return in_flight_.size(); }
  std::size_t cached_count() const { return cache_.entry_count(); }

 private:
  scheduler::EvidenceSensitiveScheduler scheduler_;
  DependencyAwareResearchCache cache_;
  std::map<std::string, DependencyAwareCacheKey> known_keys_;
  std::set<std::string> in_flight_;
};

const char* to_string(StrategyKind kind);
const char* to_string(FrontierDirection direction);
const char* to_string(BidirectionalStatus status);
const char* to_string(LemmaStatus status);
const char* to_string(CacheAdmission admission);
const char* to_string(ResearchAdmission admission);

}  // namespace opforge::v4a::research
