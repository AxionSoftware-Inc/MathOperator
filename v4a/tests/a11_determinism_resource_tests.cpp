#include "opforge/v4a/model.hpp"
#include "opforge/v4a/research.hpp"

#include <cstdlib>
#include <iostream>
#include <string>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::proof;
using namespace opforge::v4a::model;
using namespace opforge::v4a::research;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A11.7 test failure: " << message << "\n";
  std::abort();
}

BoundedSearchState proof_state(const Equality& target, const ProofContext& context,
                               SearchBudget budget) {
  BoundedSearchState state;
  state.target = target;
  state.context = context;
  state.regime_id = context.regime_id;
  state.evidence_state_digest = "evidence-A11.7-v0";
  state.strategy = strategy_contract(StrategyKind::BidirectionalProof);
  state.budget = budget;
  return state;
}

std::string proof_fingerprint(const BidirectionalSearchResult& result) {
  std::string fingerprint = std::string(to_string(result.status)) + ";" +
                            result.budget.canonical() + ";" + result.usage.canonical() +
                            ";reason=" + result.reason;
  fingerprint += ";meeting=" +
                 (result.meeting ? result.meeting->canonical() : "none");
  if (!result.certificate) return fingerprint + ";certificate=none";

  const auto& certificate = *result.certificate;
  fingerprint += ";certificate-target=" + certificate.target.canonical() +
                  ";context=" + certificate.context_id + ";regime=" +
                  certificate.regime_id + ";theory=" + certificate.theory_id +
                  ";steps=" + std::to_string(certificate.steps.size());
  for (const auto& step : certificate.steps) {
    fingerprint += ";step=" + step.rule + ":" + step.conclusion.canonical() + ":";
    for (const auto& premise : step.premise_labels)
      fingerprint += std::to_string(premise.size()) + ":" + premise + ",";
  }
  return fingerprint;
}

std::string model_fingerprint(const ModelSearchResult& result) {
  std::string fingerprint = std::string(to_string(result.status)) + ";" +
                            to_string(result.coverage) + ";models=" +
                            std::to_string(result.models_checked) + ";reason=" + result.reason;
  return fingerprint + ";certificate=" +
         (result.certificate ? result.certificate->canonical() : "none");
}

void test_proof_budget_is_hard_and_repeatable() {
  const auto h = Type::space("H-A11.7-proof-budget");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A11.7-proof-budget", op);
  const auto b = Term::symbol("B-A11.7-proof-budget", op);
  const auto c = Term::symbol("C-A11.7-proof-budget", op);
  ProofContext context;
  context.regime_id = "regime-A11.7-proof-budget";
  context.add_equality({a, b, "A-to-B"});
  context.add_equality({b, c, "B-to-C"});

  const auto state = proof_state({a, c, "budgeted"}, context, {1, 0, 8, 0});
  const auto first = bidirectional_prove(state);
  const auto second = bidirectional_prove(state);
  require(first.status == BidirectionalStatus::BudgetEnded && !first.found(),
          "bounded proof search crossed its hard step boundary");
  require(first.accounting_valid() && first.usage.steps <= first.budget.max_steps &&
              first.usage.frontier_nodes <= first.budget.max_frontier_nodes,
          "bounded proof search violated resource accounting");
  require(proof_fingerprint(first) == proof_fingerprint(second),
          "repeated bounded proof searches produced different canonical outcomes");
}

ModelSearchRequest finite_witness_request() {
  const auto h = Type::space("H-A11.7-model-witness");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A11.7-model-witness", op);
  const auto b = Term::symbol("B-A11.7-model-witness", op);
  const auto zero = Term::zero(op);
  ModelSearchRequest request;
  request.target = {Term::compose(b, a), zero, "target"};
  request.premises = {{Term::compose(a, b), zero, "premise"}};
  request.dimensions = {{"H-A11.7-model-witness", 2}};
  request.max_models = 10000;
  return request;
}

void test_exact_model_search_is_repeatable_and_bounded() {
  const auto request = finite_witness_request();
  const auto first = find_counterexample(request);
  const auto second = find_counterexample(request);
  require(first.found() && second.found(),
          "exact model search did not find the reusable finite witness");
  require(first.models_checked <= request.max_models &&
              second.models_checked <= request.max_models,
          "exact model search exceeded its declared model bound");
  require(first.certificate && second.certificate && replay(*first.certificate) &&
              replay(*second.certificate),
          "exact model search emitted a certificate that did not replay");
  require(model_fingerprint(first) == model_fingerprint(second),
          "repeated exact model searches produced different canonical outcomes");
}

ModelSearchRequest universally_equal_request() {
  const auto h = Type::space("H-A11.7-model-bound");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A11.7-model-bound", op);
  ModelSearchRequest request;
  request.target = {Term::add(a, a), Term::scale(Term::scalar("2", "Q"), a),
                    "universal-equality"};
  request.dimensions = {{"H-A11.7-model-bound", 2}};
  request.max_models = 1;
  return request;
}

void test_model_bound_is_hard_and_repeatable() {
  const auto request = universally_equal_request();
  const auto first = find_counterexample(request);
  const auto second = find_counterexample(request);
  require(first.status == SearchStatus::NotFound &&
              first.coverage == SearchCoverage::BoundLimited && !first.certificate,
          "bounded model search did not fail closed at its declared limit");
  require(first.models_checked == request.max_models &&
              second.models_checked == request.max_models,
          "bounded model search did not consume exactly its declared limit");
  require(model_fingerprint(first) == model_fingerprint(second),
          "repeated bounded model searches produced different canonical outcomes");
}

}  // namespace

int main() {
  test_proof_budget_is_hard_and_repeatable();
  test_exact_model_search_is_repeatable_and_bounded();
  test_model_bound_is_hard_and_repeatable();
}
