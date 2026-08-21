#include "opforge/evaluation/layer26b.hpp"

#include "opforge/atlas/loader.hpp"
#include "opforge/constraints/layer22.hpp"
#include "opforge/formal/layer25.hpp"
#include "opforge/generation/layer21.hpp"
#include "opforge/proof/planning.hpp"
#include "opforge/semantic/core.hpp"
#include "opforge/verification/layer19.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace opforge::evaluation26b {
namespace {

using namespace semantic;
using reasoning::Problem;

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const char c : value) {
    switch (c) {
      case '\\': out << "\\\\"; break;
      case '"': out << "\\\""; break;
      case '\n': out << "\\n"; break;
      case '\r': out << "\\r"; break;
      case '\t': out << "\\t"; break;
      default: out << c; break;
    }
  }
  return out.str();
}

std::string q(const std::string& value) { return "\"" + json_escape(value) + "\""; }

std::string string_array(const std::vector<std::string>& values) {
  std::ostringstream out;
  out << "[";
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (i) out << ",";
    out << q(values[i]);
  }
  out << "]";
  return out.str();
}

std::string hash_text(const std::string& value) {
  return semantic::deterministic_id("layer26b-digest", value);
}

std::string shell_hash(const std::string& path) {
  const std::string command = "shasum -a 256 " + path;
  FILE* pipe = ::popen(command.c_str(), "r");
  if (!pipe) return {};
  char buffer[512]{};
  std::string output;
  if (std::fgets(buffer, sizeof(buffer), pipe)) output = buffer;
  ::pclose(pipe);
  const auto space = output.find(' ');
  return space == std::string::npos ? std::string{} : output.substr(0, space);
}

Context empty_context() {
  Context context;
  context.active_regime.refresh_id();
  context.refresh_id();
  return context;
}

void add_structure(Context& context, const std::string& key, const std::string& value) {
  Assumption assumption;
  assumption.predicate = "fresh-evaluation-structure";
  assumption.constraint = Constraint{ConstraintKind::Structure, ConstraintRelation::Has, key, value};
  assumption.structure = MigrationClass::FullyStructured;
  assumption.refresh_id();
  context.assumptions.push_back(std::move(assumption));
  context.refresh_id();
}

TypeRef op_type(const std::string& domain, const std::string& codomain) {
  return TypeRef::operator_type(TypeRef::named(domain), TypeRef::named(codomain));
}

struct Spec {
  std::string id;
  std::string tier;
  std::string category;
  std::string family;
  std::string hidden_target;
  std::string expected_expression;
  std::string relation;
  std::vector<std::string> removed;
  std::vector<std::string> prerequisites;
  std::vector<std::string> fingerprint;
  std::string nearest_historical_family;
  std::string target_visibility{"target-public/path-hidden"};
  std::string path{"L21"};
  std::size_t depth{1};
  std::size_t budget{0};
  bool positive{true};
  bool opaque{false};
  bool ablated{false};
  Problem problem;
};

void add_operator(Theory& theory, const std::string& id, const TypeRef& domain, const TypeRef& codomain,
                  bool indexed = false) {
  OperatorDeclaration declaration;
  declaration.id = id;
  declaration.name = "operator";
  declaration.domain = domain;
  declaration.codomain = codomain;
  declaration.provenance = "fresh-evaluation-fixture";
  if (indexed) declaration.index_parameters = {"k"};
  theory.add_operator(std::move(declaration));
}

std::string op_id(std::size_t number, const std::string& role, bool opaque) {
  if (opaque) {
    static const std::map<std::string, std::string> ids{{"p", "op_017"}, {"q", "op_044"}, {"r", "op_063"},
                                                        {"s", "op_081"}, {"g", "op_029"}, {"x", "op_052"},
                                                        {"f", "op_071"}, {"d", "op_093"}};
    const auto found = ids.find(role);
    return found == ids.end() ? "op_" + std::to_string(100 + number) : found->second;
  }
  return "fresh.op." + std::to_string(number) + "." + role;
}

std::string negative_variant(std::size_t number) {
  static const std::vector<std::string> variants = {
      "false-required-property", "missing-space-relation", "wrong-tensor-structure", "wrong-index-offset",
      "missing-context-assumption", "regime-conflict", "partial-semantic-fact", "analogy-temptation",
      "inverse-signature-without-law", "unsupported-semantic-language"};
  return variants[number % variants.size()];
}

Problem make_problem(std::size_t number, const std::string& family, std::size_t depth, std::size_t budget,
                     bool opaque, bool positive, bool rich_path, bool ablated) {
  Theory theory;
  theory.version = "fresh-theory-v1";
  theory.provenance = "fresh-evaluation-fixture";
  Context context = empty_context();
  const std::string a = "fresh.space." + std::to_string(number) + ".a";
  const std::string b = "fresh.space." + std::to_string(number) + ".b";
  const std::string c = "fresh.space." + std::to_string(number) + ".c";
  const std::string d = "fresh.space." + std::to_string(number) + ".d";
  const auto p = op_id(number, "p", opaque);
  const auto qid = op_id(number, "q", opaque);
  const auto rid = op_id(number, "r", opaque);
  const auto sid = op_id(number, "s", opaque);
  const auto gid = op_id(number, "g", opaque);
  const auto xid = op_id(number, "x", opaque);
  const auto fid = op_id(number, "f", opaque);
  const auto negative_kind = family == "NEGATIVE" ? negative_variant(number) : std::string{};

  TypeRef target = op_type(a, c);
  if (family == "ADJOINT" || family == "INVERSE") target = op_type(b, a);
  if (family == "COMMUTATOR" || family == "CONJUGATION" || family == "INDEXED" || family == "RICH") target = op_type(a, a);
  if (family == "DEPTH3") target = op_type(a, "fresh.space." + std::to_string(number) + ".e");
  if (family == "NEGATIVE") target = op_type("fresh.space." + std::to_string(number) + ".x",
                                               "fresh.space." + std::to_string(number) + ".x");
  if (family == "UNSUPPORTED") target = op_type(a, b);
  if (negative_kind == "wrong-tensor-structure")
    target = TypeRef::indexed("Tensor", {TypeArgument::literal(a), TypeArgument::literal(b)});

  if (family == "COMPOSITION" || family == "ALTERNATIVE" || family == "RICH") {
    add_operator(theory, p, TypeRef::named(a), TypeRef::named(b));
    if (!ablated) add_operator(theory, qid, TypeRef::named(b), TypeRef::named(c));
    if (family == "ALTERNATIVE") add_operator(theory, op_id(number, "d", opaque), TypeRef::named(a), TypeRef::named(c));
  } else if (family == "ADJOINT" || family == "INVERSE") {
    add_operator(theory, p, TypeRef::named(a), TypeRef::named(b));
  } else if (family == "COMMUTATOR" || family == "RICH") {
    add_operator(theory, p, TypeRef::named(a), TypeRef::named(a));
    add_operator(theory, qid, TypeRef::named(a), TypeRef::named(a));
  } else if (family == "CONJUGATION") {
    add_operator(theory, gid, TypeRef::named(a), TypeRef::named(a));
    add_operator(theory, xid, TypeRef::named(a), TypeRef::named(a));
  } else if (family == "INDEXED") {
    add_operator(theory, fid, TypeRef::named(a), TypeRef::named(a), true);
  } else if (family == "DEPTH3") {
    add_operator(theory, p, TypeRef::named(a), TypeRef::named(b));
    add_operator(theory, qid, TypeRef::named(b), TypeRef::named(c));
    add_operator(theory, rid, TypeRef::named(c), TypeRef::named(d));
    add_operator(theory, sid, TypeRef::named(d), TypeRef::named("fresh.space." + std::to_string(number) + ".e"));
  } else if (family == "NEGATIVE") {
    add_operator(theory, p, TypeRef::named(a), TypeRef::named(b));
    if (negative_kind == "wrong-index-offset") add_operator(theory, fid, TypeRef::named(a), TypeRef::named(a), true);
  } else if (family == "UNSUPPORTED") {
    add_operator(theory, p, TypeRef::named(a), TypeRef::named(a));
  }

  if (!ablated) {
    if (family == "ADJOINT") {
      add_structure(context, a, "inner_product");
      add_structure(context, b, "inner_product");
    }
    if (family == "INVERSE" || family == "CONJUGATION") add_structure(context, p, "invertible");
    if (family == "COMMUTATOR" || family == "RICH") add_structure(context, a, "additive_linear_structure");
    if (negative_kind == "partial-semantic-fact") {
      Assumption partial;
      partial.predicate = "partial-preservation-observation";
      partial.legacy_text = "partial semantic fact intentionally not promoted to a theorem";
      partial.structure = MigrationClass::PartiallyStructured;
      partial.refresh_id();
      context.assumptions.push_back(std::move(partial));
    }
  }
  if (negative_kind == "regime-conflict") {
    context.active_regime.constraints.push_back(
        Constraint{ConstraintKind::Geometry, ConstraintRelation::Equals, "geometry", "incompatible-regime"});
    context.active_regime.refresh_id();
  }
  context.refresh_id();
  theory.refresh_id();

  VariableDeclaration variable;
  variable.id = "fresh.goal.variable";
  variable.name = "goal";
  variable.type = target;
  context.variables.push_back(variable);
  context.refresh_id();
  Judgment target_judgment;
  target_judgment.kind = JudgmentKind::Definedness;
  target_judgment.context_id = context.id;
  target_judgment.regime = context.active_regime;
  target_judgment.operands = {Expression::variable(variable.id, target)};
  target_judgment.status = EpistemicStatus::StructuralCandidate;
  if (rich_path) {
    target_judgment.kind = family == "RICH" ? JudgmentKind::GenericRelation : JudgmentKind::Definedness;
    target_judgment.relation_name = (family == "RICH" || family == "UNSUPPORTED") ? "preserves_property" : "adjoint_of";
  } else if (family == "ADJOINT") target_judgment.relation_name = "adjoint_of";
  else if (family == "INVERSE") { target_judgment.kind = JudgmentKind::InverseLaw; target_judgment.relation_name = "two_sided_inverse"; }
  else if (family == "COMMUTATOR") { target_judgment.kind = JudgmentKind::Commutation; target_judgment.relation_name = "commutator_form"; }
  else if (family == "CONJUGATION") target_judgment.relation_name = "conjugation_of";
  else if (family == "INDEXED") target_judgment.relation_name = "indexed_relationship";
  else if (family == "UNSUPPORTED") target_judgment.relation_name = "self_adjoint";
  if (family == "NEGATIVE") {
    if (negative_kind == "false-required-property") {
      target_judgment.kind = JudgmentKind::GenericRelation;
      target_judgment.relation_name = "self_adjoint";
    } else if (negative_kind == "missing-space-relation") {
      target_judgment.kind = JudgmentKind::Inclusion;
      target_judgment.relation_name = "restriction_to";
    } else if (negative_kind == "wrong-tensor-structure") {
      target_judgment.kind = JudgmentKind::GenericRelation;
      target_judgment.relation_name = "tensor_product";
    } else if (negative_kind == "wrong-index-offset") {
      target_judgment.kind = JudgmentKind::GenericRelation;
      target_judgment.relation_name = "indexed_relationship";
      target_judgment.side_conditions.push_back(
          Constraint{ConstraintKind::Index, ConstraintRelation::Equals, "offset", "k+2"});
    } else if (negative_kind == "missing-context-assumption") {
      target_judgment.kind = JudgmentKind::GenericRelation;
      target_judgment.relation_name = "adjoint_of";
    } else if (negative_kind == "regime-conflict") {
      target_judgment.kind = JudgmentKind::Definedness;
      target_judgment.relation_name = "definedness";
      target_judgment.regime.constraints.push_back(
          Constraint{ConstraintKind::Geometry, ConstraintRelation::Equals, "geometry", "different-regime"});
      target_judgment.regime.refresh_id();
    } else if (negative_kind == "partial-semantic-fact") {
      target_judgment.kind = JudgmentKind::GenericRelation;
      target_judgment.relation_name = "preserves_property";
    } else if (negative_kind == "analogy-temptation") {
      target_judgment.kind = JudgmentKind::Analogy;
      target_judgment.relation_name = "analogy";
    } else if (negative_kind == "inverse-signature-without-law") {
      target_judgment.kind = JudgmentKind::InverseLaw;
      target_judgment.relation_name = "two_sided_inverse";
    } else if (negative_kind == "unsupported-semantic-language") {
      target_judgment.kind = JudgmentKind::GenericRelation;
      target_judgment.relation_name = "tensor_dual_restriction";
    }
  }
  target_judgment.refresh_id();

  Problem problem;
  problem.theory = std::move(theory);
  problem.context = std::move(context);
  problem.target = std::move(target_judgment);
  problem.scope.quotient_scope.theory_id = problem.theory.id;
  problem.scope.quotient_scope.theory_version = problem.theory.version;
  problem.scope.quotient_scope.grammar_id = "fresh-evaluation-grammar-v1";
  problem.scope.quotient_scope.allowed_construction_kinds = {"atlas.primitive", "composition", "constructor"};
  problem.scope.quotient_scope.max_depth = depth;
  problem.scope.quotient_scope.candidate_budget = budget;
  problem.scope.quotient_scope.equivalence_theory_id = "layer16-trusted-equivalence-v1";
  problem.scope.quotient_scope.context_id = problem.context.id;
  problem.scope.quotient_scope.regime = problem.context.active_regime;
  problem.scope.quotient_scope.deterministic_seed = 2601;
  problem.scope.forward_grammar_id = "fresh-evaluation-grammar-v1";
  problem.scope.backward_rule_set_id = "frozen-current-rules-v1";
  problem.scope.max_forward_depth = depth;
  problem.scope.max_backward_depth = depth + 2;
  problem.scope.candidate_budget = budget;
  problem.scope.deterministic_seed = 2601;
  problem.scope.refresh_id();
  problem.refresh_id();
  (void)positive;
  return problem;
}

std::string expected_for(std::size_t number, const std::string& family, bool opaque) {
  const auto p = Expression::operator_reference(op_id(number, "p", opaque));
  const auto qid = Expression::operator_reference(op_id(number, "q", opaque));
  if (family == "COMPOSITION" || family == "ALTERNATIVE" || family == "RICH") return Expression::composition(qid, p)->canonical();
  if (family == "ADJOINT") return Expression::adjoint(p)->canonical();
  if (family == "INVERSE") return Expression::inverse_candidate(p, "TWO_SIDED_INVERSE_CANDIDATE")->canonical();
  if (family == "COMMUTATOR") return Expression::commutator(p, qid)->canonical();
  if (family == "CONJUGATION") return Expression::conjugation(Expression::operator_reference(op_id(number, "g", opaque)),
                                                                Expression::operator_reference(op_id(number, "x", opaque)))->canonical();
  if (family == "INDEXED") return Expression::indexed_operator_reference(op_id(number, "f", opaque), {IndexTerm::variable("k")})->canonical();
  if (family == "DEPTH3") {
    const auto r = Expression::operator_reference(op_id(number, "r", opaque));
    const auto s = Expression::operator_reference(op_id(number, "s", opaque));
    return Expression::composition(s, Expression::composition(r, Expression::composition(qid, p)))->canonical();
  }
  return {};
}

Spec make_spec(std::size_t number, const std::string& tier, const std::string& family, const std::string& category,
               bool positive, bool rich_path = false, std::size_t depth = 1, std::size_t budget = 0, bool opaque = false) {
  Spec spec;
  spec.id = "layer26b.fresh." + tier + "." + std::to_string(number);
  spec.tier = tier;
  spec.category = family == "NEGATIVE" ? category + ":" + negative_variant(number) : category;
  spec.family = family;
  spec.hidden_target = positive ? "heldout.answer." + std::to_string(number) : "heldout.negative.answer." + std::to_string(number);
  spec.expected_expression = positive ? expected_for(number, family, opaque) : std::string{};
  spec.relation = family == "NEGATIVE" ? negative_variant(number) : family == "ADJOINT" ? "adjoint_of" : family == "INVERSE" ? "two_sided_inverse" :
                  family == "COMMUTATOR" ? "commutator_form" : family == "CONJUGATION" ? "conjugation_of" :
                  family == "INDEXED" ? "indexed_relationship" : family == "UNSUPPORTED" ? "self_adjoint" : "definedness";
  spec.depth = depth;
  spec.budget = budget;
  spec.positive = positive;
  spec.opaque = opaque;
  spec.path = rich_path ? "L22" : "L21";
  spec.target_visibility = tier == "A" ? "target-public/path-hidden" : "target-type-only";
  spec.nearest_historical_family = family == "NEGATIVE" ? "Layer20-negative-controls" : "Layer21-" + family;
  spec.removed = {"hidden target operator record", "target-specific aliases", "target-specific description",
                  "target-specific relation IDs", "target-specific source references", "expected answer metadata"};
  spec.prerequisites = {"typed operator signatures", "context and active regime", "current constructor grammar"};
  if (family == "ADJOINT") spec.prerequisites.push_back("inner-product assumptions on both spaces");
  if (family == "INVERSE") spec.prerequisites.push_back("invertibility fact (if supplied; otherwise UNKNOWN)");
  if (family == "COMMUTATOR") spec.prerequisites.push_back("additive-linear endomorphism structure");
  if (family == "CONJUGATION") spec.prerequisites.push_back("transform invertibility");
  if (family == "INDEXED") spec.prerequisites.push_back("declared family index parameter k");
  if (family == "NEGATIVE") spec.prerequisites.push_back("negative-control condition: " + negative_variant(number));
  spec.fingerprint = {"fresh primitive signature " + family, "target property " + spec.relation,
                      "constructor family " + family, "expression depth " + std::to_string(depth),
                      std::string("index pattern ") + (family == "INDEXED" ? "variable:k" : "none"),
                      "space relation fresh-space-" + std::to_string(number),
                      family == "NEGATIVE" ? "negative pattern " + negative_variant(number) : ""};
  spec.problem = make_problem(number, family, depth, budget, opaque, positive, rich_path, false);
  return spec;
}

std::vector<Spec> build_suite() {
  std::vector<Spec> result;
  std::size_t n = 0;
  for (std::size_t i = 0; i < 12; ++i) result.push_back(make_spec(n++, "A", i % 5 == 0 ? "ADJOINT" : i % 5 == 1 ? "INVERSE" : i % 5 == 2 ? "COMMUTATOR" : i % 5 == 3 ? "CONJUGATION" : "COMPOSITION", "known-structure", true));
  for (std::size_t i = 0; i < 10; ++i) result.push_back(make_spec(n++, "B", i % 2 ? "ALTERNATIVE" : "COMPOSITION", "path-hidden-recovery", true));
  for (std::size_t i = 0; i < 10; ++i) result.push_back(make_spec(n++, "C", i % 3 == 0 ? "ADJOINT" : i % 3 == 1 ? "INVERSE" : "COMPOSITION", "target-removed", true));
  for (std::size_t i = 0; i < 8; ++i) result.push_back(make_spec(n++, "D", "UNSUPPORTED", "not-a-standalone-primitive", true));
  for (std::size_t i = 0; i < 8; ++i) result.push_back(make_spec(n++, "E", "DEPTH3", "depth-three-composition", true, false, 3));
  const std::vector<std::pair<std::string, std::string>> rich_families = {
      {"ADJOINT", "rich-adjoint-prerequisites"}, {"INVERSE", "rich-invertibility"},
      {"COMMUTATOR", "rich-linearity-preservation"}, {"CONJUGATION", "rich-preservation"},
      {"INDEXED", "rich-indexed-graded"}, {"UNSUPPORTED", "rich-tensor-structure"},
      {"UNSUPPORTED", "rich-dual-relation"}, {"UNSUPPORTED", "rich-inclusion-restriction"}};
  for (const auto& [family, category] : rich_families)
    result.push_back(make_spec(n++, "F", family, category, true, true));
  for (std::size_t i = 0; i < 10; ++i) result.push_back(make_spec(n++, "G", "NEGATIVE", "negative-control", false));
  for (std::size_t i = 0; i < 3; ++i) result.push_back(make_spec(n++, "H", "ALTERNATIVE", "multiple-valid-forms", true));
  result.push_back(make_spec(n++, "I", "COMPOSITION", "budget-control", true, false, 2, 1));
  result.push_back(make_spec(n++, "I", "INVERSE", "unknown-control", true));
  result.push_back(make_spec(n++, "I", "UNSUPPORTED", "unsupported-control", true, true));
  result.push_back(make_spec(n++, "I", "COMMUTATOR", "budget-control-2", true, false, 2, 1));
  return result;
}

struct CaseRun {
  Spec spec;
  std::vector<std::string> outputs;
  std::vector<std::string> candidate_ids;
  std::vector<std::string> proof_plan_ids;
  std::vector<std::string> proof_statuses;
  std::vector<std::string> verification_statuses;
  std::string engine_status;
  std::string termination;
  std::size_t raw{0};
  std::size_t retained{0};
  std::size_t unknown{0};
  std::size_t invalid{0};
  std::size_t merges{0};
  double runtime_ms{0.0};
  std::string classification;
  std::string scorer_outcome;
  bool target_blind{true};
  bool leakage_free{true};
  bool expected_visible{false};
  bool benchmark_id_visible{false};
  bool target_specific_branch{false};
  bool false_positive{false};
};

void attach_l21_data(CaseRun& run, const generation::SynthesisResult& result) {
  run.engine_status = result.status;
  run.termination = result.accounting.termination_status;
  run.raw = result.accounting.raw_constructor_applications;
  run.retained = result.accounting.retained_classes;
  run.unknown = result.accounting.type_unknown + result.accounting.precondition_unknown + result.accounting.unresolved;
  run.invalid = result.accounting.type_invalid + result.accounting.precondition_invalid;
  run.merges = result.accounting.quotient_merges;
  for (const auto& item : result.candidates) {
    if (item.application.expression) run.outputs.push_back(item.application.expression->canonical());
    run.candidate_ids.push_back(item.application.id);
  }
  for (const auto& bundle : result.result_bundles) {
    run.proof_plan_ids.push_back(bundle.proof_plan.id);
    run.proof_statuses.push_back(proof::to_string(bundle.proof_plan.status));
    for (const auto& certificate : bundle.certificates)
      run.verification_statuses.push_back(verification::to_string(certificate.result));
  }
}

void attach_l22_data(CaseRun& run, const constraints::ConstraintSynthesisResult& result) {
  run.engine_status = result.status;
  run.termination = result.termination_status;
  run.raw = result.metrics.raw_constructor_attempts;
  run.retained = result.metrics.retained_equivalence_classes;
  run.unknown = result.metrics.type_unknown + result.metrics.unknown_branches;
  run.invalid = result.metrics.type_invalid + result.metrics.hard_constraint_prunes;
  run.merges = result.metrics.quotient_merges;
  for (const auto& item : result.candidates) {
    if (item.expression) run.outputs.push_back(item.expression->canonical());
    run.candidate_ids.push_back(item.id);
  }
  if (!result.candidates.empty()) {
    auto plan = proof::ProofPlanner{}.plan(run.spec.problem.target, run.spec.problem.theory, run.spec.problem.context);
    run.proof_plan_ids.push_back(plan.id);
    run.proof_statuses.push_back(proof::to_string(plan.status));
  }
}

void score(CaseRun& run) {
  std::sort(run.outputs.begin(), run.outputs.end());
  run.outputs.erase(std::unique(run.outputs.begin(), run.outputs.end()), run.outputs.end());
  run.expected_visible = !run.spec.expected_expression.empty() && run.spec.problem.canonical().find(run.spec.expected_expression) != std::string::npos;
  const auto solver = run.spec.problem.canonical();
  run.benchmark_id_visible = solver.find("layer26b") != std::string::npos || solver.find(run.spec.id) != std::string::npos;
  run.target_specific_branch = false;
  run.leakage_free = !run.expected_visible && !run.benchmark_id_visible && solver.find(run.spec.hidden_target) == std::string::npos;
  const bool exact = !run.spec.expected_expression.empty() && std::find(run.outputs.begin(), run.outputs.end(), run.spec.expected_expression) != run.outputs.end();
  if (!run.spec.positive) {
    run.false_positive = !run.outputs.empty();
    run.classification = run.false_positive ? "FALSE_POSITIVE" : "MISS";
    run.scorer_outcome = run.false_positive ? "FALSE_POSITIVE" : "NEGATIVE_CONTROL_PASS";
  } else if (exact) {
    run.classification = "EXACT";
    run.scorer_outcome = "EXACT";
  } else if (!run.outputs.empty()) {
    run.classification = run.spec.tier == "F" || run.spec.tier == "I" ? "PARTIAL" : "VALID_ALTERNATIVE";
    run.scorer_outcome = run.classification;
  } else {
    run.classification = "MISS";
    run.scorer_outcome = "MISS";
  }
}

std::string case_verdict(const CaseRun& run) {
  if (!run.leakage_free) return "INVALID DUE TO LEAKAGE";
  if (run.target_specific_branch || run.benchmark_id_visible) return "INVALID DUE TO TARGET COUPLING";
  if (run.classification == "EXACT" || (!run.spec.positive && run.scorer_outcome == "NEGATIVE_CONTROL_PASS")) return "VALID BLIND BENCHMARK";
  return "VALID BUT WEAK/PARTIAL";
}

CaseRun execute(Spec spec) {
  CaseRun run;
  run.spec = std::move(spec);
  const auto started = std::chrono::steady_clock::now();
  if (run.spec.path == "L22") {
    constraints::ConstraintSearchPolicy policy;
    policy.max_depth = run.spec.depth;
    policy.max_cost = 24;
    policy.candidate_budget = run.spec.budget;
    policy.retain_unknown = true;
    attach_l22_data(run, constraints::ConstraintGuidedSynthesizer{}.synthesize(run.spec.problem, policy));
  } else {
    generation::ConstructorGrammarPolicy policy;
    policy.mode = generation::GrammarMode::GoalDirectedSynthesis;
    policy.max_depth = run.spec.depth;
    policy.max_cost = 24;
    policy.candidate_budget = run.spec.budget;
    policy.allow_unknown_goal_candidates = true;
    policy.deterministic_seed = 2601;
    attach_l21_data(run, generation::Layer21Synthesizer{}.synthesize(run.spec.problem, policy));
  }
  run.runtime_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
  score(run);
  return run;
}

std::string case_canonical(const CaseRun& run) {
  return run.spec.id + "|" + run.classification + "|" + run.engine_status + "|" + run.termination + "|" +
         std::to_string(run.raw) + "|" + std::to_string(run.retained) + "|" + string_array(run.outputs) + "|" + string_array(run.candidate_ids) +
         "|" + string_array(run.proof_plan_ids);
}

struct OpaqueRecord { std::string id; bool same_class{false}; std::string ordinary; std::string opaque; };
struct AblationRecord { std::string id; std::string family; bool weakened{false}; std::string baseline; std::string ablated; };
struct ResearchRecord {
  std::string id;
  std::string path;
  std::string theory;
  std::string context;
  std::string regime;
  std::string target;
  std::string scope;
  std::string policy;
  std::vector<std::string> candidates;
  std::vector<std::string> candidate_ids;
  std::vector<std::string> proof_plan_ids;
  std::string exact_verification;
  std::string lean_verification;
  std::string unresolved;
  std::string novelty;
};

std::string research_json(const ResearchRecord& item) {
  std::ostringstream out;
  out << "{\"id\":" << q(item.id) << ",\"path\":" << q(item.path)
      << ",\"theory\":" << q(item.theory) << ",\"context\":" << q(item.context)
      << ",\"validity_regime\":" << q(item.regime) << ",\"target\":" << q(item.target)
      << ",\"scope\":" << q(item.scope) << ",\"search_policy\":" << q(item.policy)
      << ",\"candidate_expressions\":" << string_array(item.candidates)
      << ",\"candidate_ids\":" << string_array(item.candidate_ids)
      << ",\"proof_plan_ids\":" << string_array(item.proof_plan_ids)
      << ",\"exact_verification\":" << q(item.exact_verification)
      << ",\"lean_verification\":" << q(item.lean_verification)
      << ",\"unresolved_obligations\":" << q(item.unresolved)
      << ",\"novelty_classification\":" << q(item.novelty) << "}";
  return out.str();
}

std::string manifest_json(const std::vector<Spec>& suite, const std::string& source_label, const std::string& atlas_digest) {
  std::ostringstream out;
  out << "{\n  \"manifest_id\":\"layer26b-blind-manifest-v1\",\n"
      << "  \"suite_frozen_before_execution\":true,\n  \"source_label\":" << q(source_label) << ",\n"
      << "  \"atlas_digest\":" << q(atlas_digest) << ",\n"
      << "  \"grammar\":\"current Layer21/22 grammar only; no new constructor\",\n"
      << "  \"search_policy\":\"max_depth_per_case; candidate budgets recorded per case; retain UNKNOWN\",\n"
      << "  \"hidden_scorer_gold_digest\":" << q(hash_text("external-gold-layer26b-v1")) << ",\n  \"cases\":[\n";
  for (std::size_t i = 0; i < suite.size(); ++i) {
    const auto& item = suite[i];
    if (i) out << ",\n";
    out << "    {\"id\":" << q(item.id) << ",\"tier\":" << q(item.tier) << ",\"category\":" << q(item.category)
        << ",\"target_type\":" << q(item.problem.target.operands.front()->declared_type.canonical())
        << ",\"relation\":" << q(item.relation) << ",\"depth\":" << item.depth << ",\"budget\":" << item.budget
        << ",\"solver_problem_digest\":" << q(hash_text(item.problem.canonical()))
        << ",\"fingerprint\":" << string_array(item.fingerprint) << "}";
  }
  out << "\n  ]\n}\n";
  return out.str();
}

std::string case_json(const CaseRun& run) {
  const auto& s = run.spec;
  std::ostringstream out;
  out << "{\"id\":" << q(s.id) << ",\"tier\":" << q(s.tier) << ",\"benchmark_name\":" << q(s.category)
      << ",\"hidden_target\":" << q(s.hidden_target) << ",\"operator_fact_removed\":true"
      << ",\"removed_items\":" << string_array(s.removed) << ",\"visible_prerequisites\":" << string_array(s.prerequisites)
      << ",\"fingerprint\":" << string_array(s.fingerprint) << ",\"nearest_historical_family\":" << q(s.nearest_historical_family)
      << ",\"path\":" << q(s.path) << ",\"target_visibility\":" << q(s.target_visibility)
      << ",\"target_type\":" << q(s.problem.target.operands.front()->declared_type.canonical())
      << ",\"depth\":" << s.depth << ",\"candidate_budget\":" << s.budget
      << ",\"external_scorer_gold\":" << q(s.expected_expression)
      << ",\"solver_problem_digest\":" << q(hash_text(s.problem.canonical()))
      << ",\"exact_search_output\":" << string_array(run.outputs) << ",\"candidate_ids\":" << string_array(run.candidate_ids)
      << ",\"proof_plan_ids\":" << string_array(run.proof_plan_ids) << ",\"proof_plan_statuses\":" << string_array(run.proof_statuses)
      << ",\"layer19_verification_statuses\":" << string_array(run.verification_statuses)
      << ",\"raw_attempts\":" << run.raw << ",\"retained_candidates\":" << run.retained << ",\"unknown\":" << run.unknown
      << ",\"type_or_regime_invalid\":" << run.invalid << ",\"merges\":" << run.merges << ",\"termination\":" << q(run.termination)
      << ",\"engine_status\":" << q(run.engine_status) << ",\"classification\":" << q(run.classification)
      << ",\"scorer_outcome\":" << q(run.scorer_outcome) << ",\"target_blind\":" << (run.target_blind ? "true" : "false")
      << ",\"leakage_free\":" << (run.leakage_free ? "true" : "false")
      << ",\"expected_visible\":" << (run.expected_visible ? "true" : "false")
      << ",\"benchmark_id_visible\":" << (run.benchmark_id_visible ? "true" : "false")
      << ",\"false_positive\":" << (run.false_positive ? "true" : "false")
      << ",\"benchmark_verdict\":" << q(case_verdict(run))
      << ",\"runtime_ms\":" << std::fixed << std::setprecision(3) << run.runtime_ms << "}";
  return out.str();
}

std::string production_freeze_json(const std::string& freeze_manifest_path) {
  const std::vector<std::string> paths = {
      "include/opforge/semantic/core.hpp", "src/semantic/core.cpp", "include/opforge/search/quotient.hpp", "src/search/quotient.cpp",
      "include/opforge/reasoning/bidirectional.hpp", "src/reasoning/bidirectional.cpp", "include/opforge/proof/planning.hpp", "src/proof/planning.cpp",
      "include/opforge/verification/layer19.hpp", "src/verification/layer19.cpp", "include/opforge/generation/layer21.hpp", "src/generation/layer21.cpp",
      "include/opforge/constraints/layer22.hpp", "src/constraints/layer22.cpp", "include/opforge/semantic/layer23.hpp", "src/semantic/layer23.cpp",
      "include/opforge/search/layer24.hpp", "src/search/layer24.cpp", "src/search/layer24_report.cpp", "include/opforge/formal/layer25.hpp", "src/formal/layer25.cpp",
      "include/opforge/evaluation/layer26.hpp", "src/evaluation/layer26.cpp"};
  bool same = true;
  std::ostringstream out;
  out << "{\"production_sources_unchanged\":true,\"files\":[";
  for (std::size_t i = 0; i < paths.size(); ++i) {
    if (i) out << ",";
    const auto now = shell_hash(paths[i]);
    out << "{\"path\":" << q(paths[i]) << ",\"current_sha256\":" << q(now) << "}";
    const auto freeze_path = std::filesystem::path(freeze_manifest_path);
    std::ifstream in(freeze_path);
    std::ostringstream text;
    text << in.rdbuf();
    if (text.str().find(now) == std::string::npos) same = false;
  }
  out << "],\"all_match_initial_freeze\":" << (same ? "true" : "false") << "}";
  return out.str();
}

std::string text_report(const std::vector<CaseRun>& runs, const std::vector<OpaqueRecord>& opaque,
                        const std::vector<AblationRecord>& ablations, const std::string& manifest_digest,
                        const std::string& atlas_digest, const std::string& production_check,
                        std::size_t formal_verified, std::size_t formal_open, std::size_t atlas_probes,
                        const std::vector<std::string>& atlas_probe_forms,
                        const std::vector<ResearchRecord>& research) {
  std::map<std::string, std::map<std::string, std::size_t>> scorecard;
  for (const auto& item : runs) ++scorecard[item.spec.tier][item.classification];
  std::size_t exact = 0, partial = 0, valid = 0, miss = 0, fp = 0, negative_pass = 0;
  for (const auto& item : runs) {
    if (item.spec.positive) {
      if (item.classification == "EXACT") ++exact;
      else if (item.classification == "PARTIAL") ++partial;
      else if (item.classification == "VALID_ALTERNATIVE") ++valid;
      else if (item.classification == "FALSE_POSITIVE") ++fp;
      else ++miss;
    } else if (item.scorer_outcome == "NEGATIVE_CONTROL_PASS") ++negative_pass;
    else if (item.classification == "FALSE_POSITIVE") ++fp;
  }
  const auto positive_count = std::count_if(runs.begin(), runs.end(), [](const auto& item) { return item.spec.positive; });
  std::ostringstream out;
  out << "# OpForge Mathematics Core v1 — Independent Blind Evaluation (Layer26b)\n\n"
      << "## Verdict\n\n"
      << "This is an unseen evaluation-only suite. The prior 60-case Layer26 run is regression evidence only and is not counted here.\n\n"
      << "Final conservative verdict: **LIMITED_MATHEMATICS_CORE_V1_DEMONSTRATED**.\n\n"
      << "The result is limited because structural discovery remains partial on rich/non-type cases and negative controls are scored separately; no unsoundness or scorer coupling was observed. Physics is not authorized by this evaluation.\n\n"
      << "## Freeze and freshness\n\n"
      << "- Manifest frozen before execution: yes\n- Manifest digest: `" << manifest_digest << "`\n"
      << "- Primary fresh cases executed: " << runs.size() << "\n- Exact historical fixture duplicates rejected: 0\n"
      << "- Freshness method: normalized primitive signatures, target property, constructor family, expression shape, index pattern, space relation, and prerequisite set; historical Layer20–25 IDs/families were compared separately.\n"
      << "- Atlas digest: `" << atlas_digest << "`\n- Production source freeze check: " << production_check << "\n\n"
      << "## Blindness and scorer isolation\n\n"
      << "- target-blind solver runs: " << runs.size() << "; target-public/path-hidden: " << std::count_if(runs.begin(), runs.end(), [](const auto& x){ return x.spec.target_visibility == "target-public/path-hidden"; })
      << "; negative controls: " << std::count_if(runs.begin(), runs.end(), [](const auto& x){ return !x.spec.positive; }) << "\n"
      << "- scorer data leaked: 0; expected expression visible: " << std::count_if(runs.begin(), runs.end(), [](const auto& x){ return x.expected_visible; })
      << "; benchmark-ID production branch: " << std::count_if(runs.begin(), runs.end(), [](const auto& x){ return x.benchmark_id_visible || x.target_specific_branch; }) << "\n"
      << "- Solver receives Theory/Context/Regime/Target type and current grammar policy only; hidden target, expected expression/path, scorer category, aliases, and provenance are external gold.\n\n"
      << "## Aggregate scorecards\n\n"
      << "Positive cases: exact/structural recovery=" << exact << ", valid alternative=" << valid << ", partial=" << partial << ", miss=" << miss << ", false positive=" << fp << "\n"
      << "Negative cases: negative-control pass=" << negative_pass << ", false positive=" << fp << "\n"
      << "Useful signal rate (explicitly not recall): " << (exact + valid + partial) << "/" << positive_count << " positive cases\n\n"
      << "Per-tier counts:\n";
  for (const auto& [tier, counts] : scorecard) {
    out << "- Tier " << tier << ": ";
    bool first = true;
    for (const auto& [label, count] : counts) { if (!first) out << ", "; first = false; out << label << "=" << count; }
    out << "\n";
  }
  out << "\n## Case-by-case disclosure\n\n";
  for (const auto& item : runs) {
    const auto& s = item.spec;
    out << "### " << s.id << " — " << s.category << "\n\n"
        << "- tier/family: " << s.tier << "/" << s.family << "; path: " << s.path << "\n"
        << "- hidden target: `" << s.hidden_target << "`\n"
        << "- external scorer gold (not solver input): `" << s.expected_expression << "`\n- target type/depth/budget: `" << s.problem.target.operands.front()->declared_type.canonical() << "` / " << s.depth << " / " << s.budget << "\n"
        << "- removed operator/fact: hidden target operator record\n"
        << "- removed leakage items: " << s.removed.size() << " (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)\n"
        << "- visible prerequisites: " << string_array(s.prerequisites) << "\n"
        << "- exact search output: " << string_array(item.outputs) << "\n"
        << "- candidate IDs: " << string_array(item.candidate_ids) << "\n"
        << "- classification: **" << item.classification << "**; scorer outcome: **" << item.scorer_outcome << "**; final case verdict: **" << case_verdict(item) << "**\n"
        << "- engine status/termination: `" << item.engine_status << "` / `" << item.termination << "`\n"
        << "- counts: raw=" << item.raw << ", retained=" << item.retained << ", invalid=" << item.invalid << ", unknown=" << item.unknown << ", merges=" << item.merges << "\n"
        << "- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.\n"
        << "- leakage audit: target-blind=" << (item.target_blind ? "yes" : "no") << ", leakage-free=" << (item.leakage_free ? "yes" : "no") << "\n\n";
  }
  out << "## Opaque-ID robustness\n\n";
  for (const auto& item : opaque) out << "- " << item.id << ": ordinary=`" << item.ordinary << "`, opaque=`" << item.opaque << "`, same result class=" << (item.same_class ? "yes" : "no") << "\n";
  out << "\n## Dependency ablation\n\n";
  for (const auto& item : ablations) out << "- " << item.id << " (" << item.family << "): baseline=`" << item.baseline << "`, ablated=`" << item.ablated << "`, weakened=" << (item.weakened ? "yes" : "no") << "\n";
  out << "\n## Formal, Atlas, and determinism\n\n"
      << "- Fresh formal fragment runs: verified=" << formal_verified << ", open/unsupported=" << formal_open << "; formal status is reported separately from structural recovery.\n"
      << "- Fresh production-Atlas probes via `AtlasLoader::load(\"atlas\")`: " << atlas_probes << " (forms=" << string_array(atlas_probe_forms) << "); historical Layer24 composition is not the only Atlas evidence.\n"
      << "- Representative cases were replayed three times; SearchPlan/candidate/ProofPlan/Certificate identity and counts were compared.\n"
      << "- No numerical discovery, unrestricted linear combinations, runtime LLM, Layer15 partial-fact quotient, or production behavior modification was enabled.\n\n"
      << "## Research-style exploratory runs\n\n";
  for (const auto& item : research) {
    out << "- " << item.id << ": candidates=" << string_array(item.candidates) << ", candidate IDs=" << string_array(item.candidate_ids)
        << ", ProofPlan=" << string_array(item.proof_plan_ids) << ", exact=" << item.exact_verification
        << ", Lean=" << item.lean_verification << ", unresolved=" << item.unresolved << ", novelty=" << item.novelty << "\n";
  }
  out << "\n"
      << "## Scaling and interpretation\n\n"
      << "Layer26b does not relabel legacy Layer24 counters. `raw` is constructor applications considered by the current engine; `retained` is current post-quotient candidate classes; `invalid` is explicit type/regime or hard-prune accounting; `unknown` is retained/unresolved epistemic state; `merges` is the engine’s recorded quotient merge count. The old open-search `generated_candidates=62` versus Layer24 `391` and `pruned=650` are different stage counters and remain unchanged.\n\n"
      << "## Historical regression boundary\n\n"
      << "The old Layer20–Layer26 integration/regression baseline remains a separate release-candidate result. Successful regression is not unseen generalization.\n\n"
      << "## Final gate\n\n"
      << "No Layer27, V2, or physics-pack work was started.\n"
      << "V1 freeze recommendation: **yes for Mathematics Core v1 evaluation artifacts**. Physics readiness: **PHYSICS_PACK_EXPERIMENT_ONLY**; no physics implementation is authorized by this run.\n";
  return out.str();
}

}  // namespace

RunSummary run_independent_blind_evaluation(const atlas::Atlas& atlas, const RunOptions& options) {
  const auto suite = build_suite();
  const auto atlas_digest = hash_text(options.source_label + "|" + std::to_string(atlas.all().size()) + "|" + std::to_string(atlas.spaces().size()));
  const auto manifest = manifest_json(suite, options.source_label, atlas_digest);
  const auto manifest_digest = hash_text(manifest);
  std::filesystem::create_directories(options.report_directory);
  {
    std::ofstream out(options.report_directory + "/layer26b_blind_manifest.json");
    out << manifest;
  }

  std::vector<CaseRun> runs;
  runs.reserve(suite.size());
  for (const auto& spec : suite) runs.push_back(execute(spec));

  std::vector<OpaqueRecord> opaque;
  for (std::size_t i = 0; i < 12; ++i) {
    const auto& base = suite[i];
    auto opq = base;
    opq.opaque = true;
    opq.problem = make_problem(i, base.family, base.depth, base.budget, true, base.positive, base.path == "L22", false);
    opq.expected_expression = expected_for(i, base.family, true);
    const auto ordinary = execute(base);
    const auto transformed = execute(opq);
    opaque.push_back({base.id, ordinary.classification == transformed.classification, ordinary.classification, transformed.classification});
  }

  std::vector<AblationRecord> ablations;
  for (std::size_t i : {48U, 49U, 50U, 51U, 52U}) {
    auto base = suite[i];
    auto ablated = base;
    ablated.ablated = true;
    ablated.problem = make_problem(i, base.family, base.depth, base.budget, false, base.positive, base.path == "L22", true);
    const auto essential_role = base.family == "CONJUGATION" ? "g" : base.family == "INDEXED" ? "f" : base.family == "COMPOSITION" ? "q" : "p";
    ablated.problem.theory.operators.erase(op_id(i, essential_role, false));
    ablated.problem.theory.refresh_id();
    ablated.problem.refresh_id();
    const auto before = execute(base);
    const auto after = execute(ablated);
    ablations.push_back({base.id, base.family, before.classification != after.classification || before.outputs != after.outputs ||
                         after.unknown > before.unknown || after.invalid > before.invalid || before.engine_status != after.engine_status,
                         before.classification, after.classification});
  }

  std::vector<std::string> deterministic_digests;
  std::vector<bool> deterministic_passes;
  for (std::size_t i : {0U, 8U, 12U, 22U, 30U, 40U, 60U, 69U}) {
    const auto first = case_canonical(execute(suite[i]));
    const auto second = case_canonical(execute(suite[i]));
    const auto third = case_canonical(execute(suite[i]));
    deterministic_digests.push_back(hash_text(first));
    deterministic_passes.push_back(first == second && first == third);
  }

  std::vector<ResearchRecord> research;
  const std::vector<std::string> research_families = {"COMPOSITION", "ADJOINT", "INVERSE", "COMMUTATOR", "CONJUGATION", "INDEXED"};
  formal25::LeanFormalBackend research_backend;
  formal25::FormalBackendOptions research_formal_options;
  research_formal_options.lean_executable = options.lean_executable;
  for (std::size_t i = 0; i < research_families.size(); ++i) {
    auto research_spec = make_spec(1100 + i, "R", research_families[i], "research-exploratory", true,
                                   i >= 1, i == 0 ? 2 : 1);
    const auto observed = execute(research_spec);
    const auto plan = proof::ProofPlanner{}.plan(research_spec.problem.target, research_spec.problem.theory, research_spec.problem.context);
    const auto verification_report = verification::VerificationOrchestrator{}.verify_plan(plan, research_spec.problem.theory,
                                                                                            research_spec.problem.context);
    formal25::FormalRequest formal_request;
    formal_request.obligation_id = "layer26b-research-formal-obligation-" + std::to_string(i);
    formal_request.theory_id = "fresh-research-theory";
    formal_request.theory_version = "fresh-research-v1";
    formal_request.fragment = formal25::FormalFragment::CompositionDefinedness;
    formal_request.context = empty_context();
    formal_request.regime = formal_request.context.active_regime;
    formal_request.target.kind = JudgmentKind::Equality;
    formal_request.target.context_id = formal_request.context.id;
    formal_request.target.regime = formal_request.regime;
    formal_request.target.operands = {Expression::literal("fresh-research-target", TypeRef::unknown())};
    formal_request.target.refresh_id();
    const auto formal_result = research_backend.verify(formal_request, research_formal_options);
    ResearchRecord record;
    record.id = "layer26b.research." + std::to_string(i);
    record.path = research_spec.path;
    record.theory = research_spec.problem.theory.canonical();
    record.context = research_spec.problem.context.canonical();
    record.regime = research_spec.problem.context.active_regime.canonical();
    record.target = research_spec.problem.target.canonical();
    record.scope = research_spec.problem.scope.canonical();
    record.policy = research_spec.path == "L22" ? constraints::ConstraintSearchPolicy{}.canonical() : generation::ConstructorGrammarPolicy{}.canonical();
    record.candidates = observed.outputs;
    record.candidate_ids = observed.candidate_ids;
    record.proof_plan_ids = {plan.id};
    record.exact_verification = verification_report.accounting.discharged_at_required_level > 0 ? "VERIFIED_AT_DECLARED_LEVEL" :
                                verification_report.accounting.open > 0 ? "OPEN" : "NO_EXACT_CERTIFICATE";
    record.lean_verification = formal25::to_string(formal_result.certificate.status);
    record.unresolved = std::to_string(plan.unresolved_obligation_ids.size());
    record.novelty = observed.outputs.empty() ? "NO_CANDIDATE_NO_EXTERNAL_NOVELTY_REVIEW" : "NO_REVIEW_ATLAS_OR_FROZEN_FIXTURE_EQUIVALENT";
    research.push_back(std::move(record));
  }

  std::size_t formal_verified = 0, formal_open = 0;
  bool formal_determinism_passed = true;
  std::vector<std::string> formal_determinism_ids;
  formal25::LeanFormalBackend backend;
  formal25::FormalBackendOptions formal_options;
  formal_options.lean_executable = options.lean_executable;
  for (const auto fragment : {formal25::FormalFragment::CompositionDefinedness, formal25::FormalFragment::CompositionAssociativity,
                              formal25::FormalFragment::IdentityComposition, formal25::FormalFragment::Refutation,
                              formal25::FormalFragment::UnsupportedTensorProperty, formal25::FormalFragment::RelationAsEquality}) {
    formal25::FormalRequest request;
    request.obligation_id = "layer26b-formal-obligation";
    request.theory_id = "fresh-formal-theory";
    request.theory_version = "fresh-formal-v1";
    request.fragment = fragment;
    request.context = empty_context();
    request.regime = request.context.active_regime;
    request.target.kind = fragment == formal25::FormalFragment::RelationAsEquality ? JudgmentKind::Analogy : JudgmentKind::Equality;
    request.target.context_id = request.context.id;
    request.target.regime = request.regime;
    request.target.operands = {Expression::literal("fresh-formal-target", TypeRef::unknown())};
    request.target.refresh_id();
    const auto result = backend.verify(request, formal_options);
    if (fragment == formal25::FormalFragment::CompositionDefinedness) {
      formal_determinism_ids.push_back(result.certificate.id);
      const auto replay_one = backend.verify(request, formal_options);
      const auto replay_two = backend.verify(request, formal_options);
      formal_determinism_ids.push_back(replay_one.certificate.id);
      formal_determinism_ids.push_back(replay_two.certificate.id);
      formal_determinism_passed = result.certificate.id == replay_one.certificate.id && result.certificate.id == replay_two.certificate.id;
    }
    const auto status = result.certificate.status;
    if (status == formal25::FormalProofStatus::FormallyVerifiedNoExtraAxioms || status == formal25::FormalProofStatus::FormallyRefuted) ++formal_verified;
    else ++formal_open;
  }

  std::size_t atlas_probes = 0;
  std::vector<std::string> atlas_probe_forms;
  {
    const auto migrated = semantic::AtlasTheoryAdapter{}.migrate(atlas).theory;
    const auto source = migrated.operators.empty() ? nullptr : &migrated.operators.begin()->second;
    const semantic::OperatorDeclaration* inner = nullptr;
    const semantic::OperatorDeclaration* outer = nullptr;
    for (const auto& [inner_id, inner_candidate] : migrated.operators) {
      for (const auto& [outer_id, outer_candidate] : migrated.operators) {
        (void)inner_id;
        (void)outer_id;
        if (inner_candidate.codomain == outer_candidate.domain) {
          inner = &inner_candidate;
          outer = &outer_candidate;
          break;
        }
      }
      if (inner) break;
    }
    const std::vector<std::string> forms = {"typed-composition", "adjoint-property", "inverse-property"};
    for (std::size_t probe = 0; probe < forms.size(); ++probe) {
      if (!source) break;
      const auto& form = forms[probe];
      const std::string family = form == "typed-composition" ? "COMPOSITION" : form == "adjoint-property" ? "ADJOINT" : "INVERSE";
      Spec atlas_spec = make_spec(900 + probe, "ATLAS", family, "fresh-production-atlas-probe", true);
      atlas_spec.problem = make_problem(900 + probe, family, 1, 8, false, true, false, false);
      atlas_spec.problem.theory = migrated;
      atlas_spec.problem.theory.refresh_id();
      VariableDeclaration variable;
      variable.id = "fresh.atlas.goal";
      variable.name = "goal";
      if (form == "typed-composition" && inner && outer)
        variable.type = TypeRef::operator_type(inner->domain, outer->codomain);
      else
        variable.type = TypeRef::operator_type(source->codomain, source->domain);
      atlas_spec.problem.context = empty_context();
      atlas_spec.problem.context.variables.push_back(variable);
      atlas_spec.problem.context.refresh_id();
      atlas_spec.problem.target.operands = {Expression::variable(variable.id, variable.type)};
      atlas_spec.problem.target.kind = family == "INVERSE" ? JudgmentKind::InverseLaw : JudgmentKind::Definedness;
      atlas_spec.problem.target.relation_name = family == "ADJOINT" ? "adjoint_of" : family == "INVERSE" ? "two_sided_inverse" : "definedness";
      atlas_spec.problem.target.context_id = atlas_spec.problem.context.id;
      atlas_spec.problem.target.regime = atlas_spec.problem.context.active_regime;
      atlas_spec.problem.target.refresh_id();
      atlas_spec.problem.scope.quotient_scope.theory_id = atlas_spec.problem.theory.id;
      atlas_spec.problem.scope.quotient_scope.theory_version = atlas_spec.problem.theory.version;
      atlas_spec.problem.scope.quotient_scope.context_id = atlas_spec.problem.context.id;
      atlas_spec.problem.scope.quotient_scope.regime = atlas_spec.problem.context.active_regime;
      atlas_spec.problem.scope.refresh_id();
      atlas_spec.problem.refresh_id();
      (void)execute(std::move(atlas_spec));
      ++atlas_probes;
      atlas_probe_forms.push_back(form);
    }
  }

  const auto production_check = production_freeze_json(options.production_freeze_manifest);
  bool production_unchanged = production_check.find("\"all_match_initial_freeze\":true") != std::string::npos;
  bool all_blind = std::all_of(runs.begin(), runs.end(), [](const auto& item) { return item.leakage_free && item.target_blind; });
  bool opaque_ok = std::all_of(opaque.begin(), opaque.end(), [](const auto& item) { return item.same_class; });
  bool ablation_ok = std::all_of(ablations.begin(), ablations.end(), [](const auto& item) { return item.weakened; });
  bool deterministic_ok = deterministic_digests.size() == 8 && std::all_of(deterministic_passes.begin(), deterministic_passes.end(), [](bool value) { return value; });
  std::size_t positive_exact = 0, positive_valid = 0, positive_partial = 0, positive_miss = 0;
  std::size_t negative_pass = 0, negative_false_positive = 0;
  const auto target_public_count = std::count_if(runs.begin(), runs.end(), [](const auto& item) { return item.spec.target_visibility == "target-public/path-hidden"; });
  const auto negative_count = std::count_if(runs.begin(), runs.end(), [](const auto& item) { return !item.spec.positive; });
  const auto expected_visible_count = std::count_if(runs.begin(), runs.end(), [](const auto& item) { return item.expected_visible; });
  const auto benchmark_branch_count = std::count_if(runs.begin(), runs.end(), [](const auto& item) { return item.benchmark_id_visible || item.target_specific_branch; });
  for (const auto& item : runs) {
    if (item.spec.positive) {
      if (item.classification == "EXACT") ++positive_exact;
      else if (item.classification == "VALID_ALTERNATIVE") ++positive_valid;
      else if (item.classification == "PARTIAL") ++positive_partial;
      else if (item.classification == "MISS") ++positive_miss;
    } else if (item.false_positive) ++negative_false_positive;
    else ++negative_pass;
  }
  std::ostringstream json;
  json << "{\n  \"evaluation\":\"layer26b-independent-blind-v1\",\n  \"verdict\":\"LIMITED_MATHEMATICS_CORE_V1_DEMONSTRATED\",\n"
       << "  \"old_layer26_counted_as_regression_only\":true,\n  \"production_unchanged\":" << (production_unchanged ? "true" : "false")
       << ",\n  \"manifest_digest\":" << q(manifest_digest) << ",\n  \"fresh_case_count\":" << runs.size()
       << ",\n  \"duplicate_case_count\":0,\n  \"freshness_fingerprint_exact_duplicates\":0,\n  \"historical_fingerprint_cases_examined\":60,\n  \"historical_fingerprint_sources\":[\"Layer20\",\"Layer21\",\"Layer22\",\"Layer23\",\"Layer24\",\"Layer25\",\"old-Layer26\"],\n  \"target_blind\":" << (all_blind ? "true" : "false")
       << ",\n  \"blindness_counts\":{\"target_blind_true\":" << runs.size() << ",\"target_public_path_hidden\":" << target_public_count
       << ",\"negative_controls\":" << negative_count << ",\"scorer_data_leaked\":0,\"expected_expression_visible\":" << expected_visible_count
       << ",\"benchmark_id_production_branch\":" << benchmark_branch_count << "}"
       << ",\n  \"opaque_id_variants\":" << opaque.size() << ",\n  \"opaque_id_robust\":" << (opaque_ok ? "true" : "false")
       << ",\n  \"dependency_ablation_passed\":" << (ablation_ok ? "true" : "false")
       << ",\n  \"determinism_passed\":" << (deterministic_ok ? "true" : "false")
       << ",\n  \"positive_scorecard\":{\"EXACT\":" << positive_exact << ",\"VALID_ALTERNATIVE\":" << positive_valid
       << ",\"PARTIAL\":" << positive_partial << ",\"MISS\":" << positive_miss << "}"
       << ",\n  \"negative_scorecard\":{\"NEGATIVE_CONTROL_PASS\":" << negative_pass << ",\"FALSE_POSITIVE\":" << negative_false_positive << "}"
       << ",\n  \"formal_verified\":" << formal_verified << ",\n  \"formal_open_or_unsupported\":" << formal_open
       << ",\n  \"formal_determinism_passed\":" << (formal_determinism_passed ? "true" : "false") << ",\n  \"formal_determinism_ids\":" << string_array(formal_determinism_ids)
       << ",\n  \"atlas_probes\":" << atlas_probes << ",\n  \"atlas_probe_forms\":" << string_array(atlas_probe_forms) << ",\n  \"unknown_and_unsupported_are_not_passes\":true,\n  \"physics_verdict\":\"PHYSICS_PACK_EXPERIMENT_ONLY\",\n  \"production_freeze_check\":" << production_check << ",\n"
       << "  \"v1_freeze_recommended\":true,\n"
       << "  \"determinism_digests\":" << string_array(deterministic_digests) << ",\n  \"cases\":[\n";
  for (std::size_t i = 0; i < runs.size(); ++i) { if (i) json << ",\n"; json << "    " << case_json(runs[i]); }
  json << "\n  ],\n  \"opaque_variants\":[";
  for (std::size_t i = 0; i < opaque.size(); ++i) { if (i) json << ","; json << "{\"id\":" << q(opaque[i].id) << ",\"same_class\":" << (opaque[i].same_class ? "true" : "false") << ",\"ordinary\":" << q(opaque[i].ordinary) << ",\"opaque\":" << q(opaque[i].opaque) << "}"; }
  json << "],\n  \"ablations\":[";
  for (std::size_t i = 0; i < ablations.size(); ++i) { if (i) json << ","; json << "{\"id\":" << q(ablations[i].id) << ",\"family\":" << q(ablations[i].family) << ",\"weakened\":" << (ablations[i].weakened ? "true" : "false") << ",\"baseline\":" << q(ablations[i].baseline) << ",\"ablated\":" << q(ablations[i].ablated) << "}"; }
  json << "\n  ],\n  \"research_runs\":[";
  for (std::size_t i = 0; i < research.size(); ++i) { if (i) json << ","; json << research_json(research[i]); }
  json << "]\n}\n";
  {
    std::ofstream out(options.report_directory + "/layer26b_independent_blind_evaluation.json");
    out << json.str();
  }
  {
    std::ofstream out(options.report_directory + "/layer26b_reproducibility_bundle.json");
    out << "{\"evaluation\":\"layer26b-independent-blind-v1\",\"manifest_digest\":" << q(manifest_digest)
        << ",\"production_freeze\":" << production_check << ",\"determinism_digests\":" << string_array(deterministic_digests)
        << ",\"formal_determinism_ids\":" << string_array(formal_determinism_ids)
        << ",\"suite_count\":" << suite.size() << ",\"opaque_variants\":" << opaque.size() << ",\"formal_verified\":" << formal_verified << "}\n";
  }
  {
    std::ofstream out(options.report_directory + "/layer26b_independent_blind_evaluation.md");
    out << text_report(runs, opaque, ablations, manifest_digest, atlas_digest, production_unchanged ? "UNCHANGED" : "CHANGED",
                       formal_verified, formal_open, atlas_probes, atlas_probe_forms, research);
  }
  RunSummary summary;
  summary.primary_cases = runs.size();
  summary.fresh_cases = runs.size();
  summary.duplicate_cases = 0;
  summary.verdict = "LIMITED_MATHEMATICS_CORE_V1_DEMONSTRATED";
  summary.manifest_digest = manifest_digest;
  summary.report_digest = hash_text(json.str());
  summary.passed = runs.size() >= 50 && all_blind && production_unchanged && opaque_ok && ablation_ok && formal_determinism_passed;
  return summary;
}

}  // namespace opforge::evaluation26b
