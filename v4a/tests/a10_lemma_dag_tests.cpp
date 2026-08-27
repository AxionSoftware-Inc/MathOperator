#include "opforge/v4a/research.hpp"

#include <cstdlib>
#include <iostream>

using namespace opforge::v4a::algebra;
using namespace opforge::v4a::proof;
using namespace opforge::v4a::research;

namespace {

void require(bool condition, const char* message) {
  if (condition) return;
  std::cerr << "A10.3 test failure: " << message << "\n";
  std::abort();
}

void test_shared_lemma_is_synthesized_once_and_reused() {
  const auto h = Type::space("H-A10.3-shared");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A10.3", op);
  const auto b = Term::symbol("B-A10.3", op);
  const auto c = Term::symbol("C-A10.3", op);
  const auto d = Term::symbol("D-A10.3", op);
  const auto e = Term::symbol("E-A10.3", op);
  ProofContext context;
  context.regime_id = "regime-A10.3";
  context.add_equality({a, b, "A-to-B"});
  context.add_equality({b, c, "B-to-C"});

  DerivationDag dag;
  const auto first = dag.synthesize({a, c, "shared-A-to-C"}, context);
  require(first.status == LemmaStatus::Synthesized && first.accepted(),
          "shared intermediate lemma was not synthesized");
  require(!first.lemma_id.empty() && first.node.has_value() && first.node->valid(),
          "synthesized lemma node is invalid");
  require(dag.size() == 1, "first lemma did not create exactly one DAG node");

  const auto repeated = dag.synthesize({a, c, "same-logical-lemma"}, context);
  require(repeated.status == LemmaStatus::Reused && repeated.lemma_id == first.lemma_id,
          "identical lemma was not reused");
  require(dag.size() == 1, "reusing a lemma created a duplicate node");
  require(dag.replay(context), "synthesized lemma failed DAG replay");

  const auto first_consumer = dag.prove_for(
      {Term::compose(a, d), Term::compose(c, d), "consumer-one"}, context,
      {first.lemma_id});
  const auto second_consumer = dag.prove_for(
      {Term::compose(a, e), Term::compose(c, e), "consumer-two"}, context,
      {first.lemma_id});
  require(first_consumer.proved() && second_consumer.proved(),
          "two consumers could not reuse the shared intermediate lemma");
  require(replay(first_consumer.certificate, context) == false,
          "consumer certificate was replayed against the wrong dependency context");
  require(dag.prove_for({a, c, "consumer-direct"}, context, {first.lemma_id}).proved(),
          "direct consumer could not replay shared lemma");
}

void test_dependency_chain_and_deterministic_order() {
  const auto h = Type::space("H-A10.3-chain");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A10.3-chain", op);
  const auto b = Term::symbol("B-A10.3-chain", op);
  const auto c = Term::symbol("C-A10.3-chain", op);
  ProofContext context;
  context.regime_id = "regime-A10.3";
  context.add_equality({a, b, "A-to-B"});
  context.add_equality({b, c, "B-to-C"});

  DerivationDag dag;
  const auto first = dag.synthesize({a, b, "first"}, context);
  require(first.accepted(), "first chain lemma was not accepted");
  const auto second = dag.synthesize({a, c, "second"}, context, {first.lemma_id});
  require(second.status == LemmaStatus::Synthesized && second.node.has_value(),
          "dependent chain lemma was not synthesized");
  require(second.node->dependency_ids.size() == 1 &&
              second.node->dependency_ids.front() == first.lemma_id,
          "dependent lemma lost its DAG edge");
  require(dag.replay(context), "dependent derivation DAG did not replay");

  const auto reversed = dag.synthesize({a, c, "second-reordered"}, context,
                                       {first.lemma_id, first.lemma_id});
  require(reversed.status == LemmaStatus::Reused && reversed.lemma_id == second.lemma_id,
          "duplicate dependency normalization changed the lemma identity");
}

void test_missing_context_and_missing_dependency_fail_closed() {
  const auto h = Type::space("H-A10.3-controls");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-A10.3-controls", op);
  const auto b = Term::symbol("B-A10.3-controls", op);
  const auto c = Term::symbol("C-A10.3-controls", op);
  ProofContext context;
  context.regime_id = "regime-A10.3";
  context.add_equality({a, b, "A-to-B"});

  DerivationDag dag;
  const auto unresolved = dag.synthesize({a, c, "missing-route"}, context);
  require(unresolved.status == LemmaStatus::Unresolved && dag.size() == 0,
          "unproved lemma was inserted into the DAG");

  const auto missing = dag.prove_for({a, b, "missing-dependency"}, context,
                                     {"not-in-the-dag"});
  require(missing.status == ProofStatus::Rejected,
          "missing DAG dependency was accepted by a consumer");

  auto changed_context = context;
  changed_context.add_equality({b, c, "new-evidence"});
  const auto changed = dag.prove_for({a, b, "changed-context"}, changed_context);
  require(changed.proved(), "ordinary proof with changed context unexpectedly failed");

  ProofContext mismatched = context;
  mismatched.regime_id = "different-regime-A10.3";
  mismatched.refresh_id();
  const auto invalid = dag.synthesize({a, b, "different-regime"}, mismatched);
  require(invalid.status == LemmaStatus::Synthesized,
          "independent lemma in a different regime was incorrectly rejected");
  require(!dag.replay(context), "DAG with mixed source regimes replayed against one context");
}

void test_invalid_lemma_target_is_rejected() {
  const auto h = Type::space("H-A10.3-invalid");
  const auto k = Type::space("K-A10.3-invalid");
  const auto h_op = Type::operator_type(h, h, "Q");
  const auto k_op = Type::operator_type(k, k, "Q");
  ProofContext context;
  context.regime_id = "regime-A10.3";
  DerivationDag dag;
  const auto invalid = dag.synthesize(
      {Term::symbol("A-A10.3-invalid", h_op), Term::symbol("B-A10.3-invalid", k_op),
       "ill-typed"}, context);
  require(invalid.status == LemmaStatus::Invalid && dag.size() == 0,
          "ill-typed lemma target was accepted");
}

}  // namespace

int main() {
  test_shared_lemma_is_synthesized_once_and_reused();
  test_dependency_chain_and_deterministic_order();
  test_missing_context_and_missing_dependency_fail_closed();
  test_invalid_lemma_target_is_rejected();
}
