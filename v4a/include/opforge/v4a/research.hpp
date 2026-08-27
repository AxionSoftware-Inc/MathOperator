#pragma once

#include "opforge/v4a/proof.hpp"
#include "opforge/v4a/scheduler.hpp"

#include <cstddef>
#include <string>

namespace opforge::v4a::research {

enum class StrategyKind {
  ForwardProof,
  BackwardProof,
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

const char* to_string(StrategyKind kind);

}  // namespace opforge::v4a::research
