#include "opforge/v4a/proof.hpp"

#include <cstdlib>
#include <iostream>

namespace {

namespace algebra = opforge::v4a::algebra;
namespace proof = opforge::v4a::proof;

using algebra::Term;
using algebra::TermPtr;
using algebra::Type;

void require(bool condition, const char* message) {
  if (!condition) {
    std::cerr << "FAIL: " << message << "\n";
    std::exit(1);
  }
}

void test_equality_rewrites_through_adjoint_and_inverse() {
  const auto h = Type::space("H-congruence");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-congruence", op);
  const auto b = Term::symbol("B-congruence", op);
  proof::ProofContext context;
  context.add_equality({a, b, "operator-equality"});

  const auto target = proof::Equality{
      Term::adjoint(Term::inverse(a)), Term::adjoint(Term::inverse(b)), "target"};
  const auto result = proof::prove(target, context);
  require(result.proved(), "nested adjoint/inverse congruence was not proved");
  require(result.reason.find("term congruence") != std::string::npos,
          "generic term congruence rule was not used");
  require(proof::replay(result.certificate, context),
          "nested adjoint/inverse congruence replay failed");
}

void test_equality_rewrites_inside_commutator_and_composition() {
  const auto h = Type::space("H-congruence-composition");
  const auto op = Type::operator_type(h, h, "Q");
  const auto a = Term::symbol("A-congruence-composition", op);
  const auto b = Term::symbol("B-congruence-composition", op);
  const auto c = Term::symbol("C-congruence-composition", op);
  proof::ProofContext context;
  context.add_equality({a, b, "operator-equality"});

  const auto left = Term::commutator(Term::inverse(a), c);
  const auto right = Term::commutator(Term::inverse(b), c);
  const auto result = proof::prove({left, right, "target"}, context);
  require(result.proved(), "congruence inside commutator was not proved");
  require(proof::replay(result.certificate, context),
          "commutator congruence replay failed");
}

}  // namespace

int main() {
  test_equality_rewrites_through_adjoint_and_inverse();
  test_equality_rewrites_inside_commutator_and_composition();
  std::cout << "congruence tests passed\n";
}
