#include "problem_generator.hpp"

#include <algorithm>
#include <sstream>
#include <utility>

namespace opforge::evaluation::v38d {

namespace {

using namespace opforge;
using namespace opforge::research::v3;

constexpr const char* kSeed = "opforge-v3.8d-fresh-positive-closure-seed-20260823";

semantic::ExpressionPtr ref(const std::string& id) {
  return semantic::Expression::operator_reference(id);
}

semantic::ExpressionPtr chain(const std::string& outer, semantic::ExpressionPtr inner) {
  return semantic::Expression::composition(ref(outer), std::move(inner));
}

semantic::Judgment judgment(const semantic::Context& context,
                            const semantic::ValidityRegime& regime,
                            semantic::JudgmentKind kind,
                            const std::string& relation,
                            std::vector<semantic::ExpressionPtr> operands,
                            semantic::EpistemicStatus status =
                                semantic::EpistemicStatus::StructuralDerivation) {
  semantic::Judgment value;
  value.kind = kind;
  value.context_id = context.id;
  value.regime = regime;
  value.relation_name = relation;
  value.operands = std::move(operands);
  value.status = status;
  value.refresh_id();
  return value;
}

void space(semantic::Theory& theory, const std::string& id) {
  semantic::SpaceDeclaration value;
  value.name = id;
  value.dimension = 2;
  value.regularity = "C1";
  value.refresh_id();
  theory.add_space(std::move(value));
}

void operation(semantic::Theory& theory, const std::string& id,
               const std::string& domain, const std::string& codomain,
               std::size_t ordinal) {
  semantic::OperatorDeclaration value;
  value.id = id;
  value.name = "fresh_d8d_display_" + std::to_string(ordinal) + "_" + id;
  value.domain = semantic::TypeRef::named(domain);
  value.codomain = semantic::TypeRef::named(codomain);
  value.provenance = "v3.8d-fresh-scientific-input";
  theory.add_operator(std::move(value));
}

const std::vector<std::string>& families() {
  static const std::vector<std::string> values = {
      "DIRECT_POSITIVE_CLOSURE", "MULTI_STEP_POSITIVE_COMPOSITION",
      "AUXILIARY_LEMMA_DISCOVERY", "LEMMA_REUSE", "SHARED_LEMMA_MULTI_CONSUMER",
      "MULTIPLE_STRATEGY_BACKTRACKING", "VERIFICATION_FEEDBACK_REPAIR",
      "REVERIFICATION_AFTER_REPAIR", "EXACT_COUNTEREXAMPLE", "MISSING_PREMISE_OPEN",
      "UNSUPPORTED_LANGUAGE", "DISTRACTOR_RELEVANCE_SCOPE"};
  return values;
}

ExecutionMode mode(std::size_t family) {
  static const std::vector<ExecutionMode> values = {
      ExecutionMode::Direct, ExecutionMode::MultiStep, ExecutionMode::Auxiliary,
      ExecutionMode::Reuse, ExecutionMode::Shared, ExecutionMode::Backtracking,
      ExecutionMode::Repair, ExecutionMode::Reverification, ExecutionMode::Exact,
      ExecutionMode::Missing, ExecutionMode::Unsupported, ExecutionMode::Distractor};
  return values.at(family);
}

std::string expected(const ExecutionMode selected, std::size_t slot) {
  if (selected == ExecutionMode::Direct || selected == ExecutionMode::MultiStep ||
      selected == ExecutionMode::Auxiliary || selected == ExecutionMode::Reuse ||
      selected == ExecutionMode::Shared || selected == ExecutionMode::Backtracking ||
      selected == ExecutionMode::Repair || selected == ExecutionMode::Reverification)
    return "TARGET_PROVED";
  if (selected == ExecutionMode::Exact) return "TARGET_FALSIFIED";
  if (selected == ExecutionMode::Unsupported) return "UNSUPPORTED_LANGUAGE";
  if (selected == ExecutionMode::Distractor && slot < 3) return "TARGET_PROVED";
  return "OPEN_UNRESOLVED";
}

std::string escape(const std::string& value) {
  std::ostringstream out;
  for (const char c : value) {
    if (c == '\\') out << "\\\\";
    else if (c == '"') out << "\\\"";
    else if (c == '\n') out << "\\n";
    else if (c == '\r') out << "\\r";
    else out << c;
  }
  return out.str();
}

opforge::evaluation::closure::ScenarioPreflightRecord witness(const CaseDescriptor& descriptor) {
  opforge::evaluation::closure::ScenarioPreflightRecord result;
  result.scenario_id = descriptor.case_id;
  result.expects_target_proof = descriptor.expected_class == "TARGET_PROVED";
  result.generated_lemma_id = descriptor.family == "AUXILIARY_LEMMA_DISCOVERY" ||
                                      descriptor.family == "LEMMA_REUSE" ||
                                      descriptor.family == "SHARED_LEMMA_MULTI_CONSUMER"
                                  ? "d8d-hidden-lemma-" + std::to_string(descriptor.ordinal)
                                  : "";
  result.consumer_goal_id = "d8d-consumer-" + std::to_string(descriptor.ordinal);
  if (descriptor.family == "SHARED_LEMMA_MULTI_CONSUMER") {
    result.shared_consumer_goal_ids = {"d8d-consumer-a-" + std::to_string(descriptor.ordinal),
                                       "d8d-consumer-b-" + std::to_string(descriptor.ordinal)};
  }
  result.expects_repair = descriptor.mode == ExecutionMode::Repair ||
                          descriptor.mode == ExecutionMode::Reverification;
  result.repair_eventually_discharges = result.expects_repair;
  result.target_supplied_as_trusted_fact = false;
  result.required_language_supported = descriptor.mode != ExecutionMode::Unsupported;
  result.premises_present_or_discoverable = descriptor.mode != ExecutionMode::Missing;
  result.derivation_chain_expressible = descriptor.mode != ExecutionMode::Unsupported;
  result.verifier_capability_available = descriptor.mode != ExecutionMode::Unsupported;
  result.requires_evaluator_feedback = false;
  return result;
}

}  // namespace

const char* mode_name(ExecutionMode value) {
  switch (value) {
    case ExecutionMode::Direct: return "DIRECT_POSITIVE_CLOSURE";
    case ExecutionMode::MultiStep: return "MULTI_STEP_POSITIVE_COMPOSITION";
    case ExecutionMode::Auxiliary: return "AUXILIARY_LEMMA_DISCOVERY";
    case ExecutionMode::Reuse: return "LEMMA_REUSE";
    case ExecutionMode::Shared: return "SHARED_LEMMA_MULTI_CONSUMER";
    case ExecutionMode::Backtracking: return "MULTIPLE_STRATEGY_BACKTRACKING";
    case ExecutionMode::Repair: return "VERIFICATION_FEEDBACK_REPAIR";
    case ExecutionMode::Reverification: return "REVERIFICATION_AFTER_REPAIR";
    case ExecutionMode::Exact: return "EXACT_COUNTEREXAMPLE";
    case ExecutionMode::Missing: return "MISSING_PREMISE_OPEN";
    case ExecutionMode::Unsupported: return "UNSUPPORTED_LANGUAGE";
    case ExecutionMode::Distractor: return "DISTRACTOR_RELEVANCE_SCOPE";
  }
  return "UNKNOWN";
}

std::vector<CaseDescriptor> descriptors() {
  std::vector<CaseDescriptor> result;
  result.reserve(72);
  for (std::size_t family = 0; family < families().size(); ++family) {
    for (std::size_t slot = 0; slot < 6; ++slot) {
      const auto ordinal = family * 6 + slot;
      CaseDescriptor descriptor;
      descriptor.case_id = "d8d-case-" + std::to_string(family + 1) + "-" + std::to_string(slot + 1);
      descriptor.family = families().at(family);
      descriptor.expected_class = expected(mode(family), slot);
      descriptor.ordinal = ordinal;
      descriptor.ablation_subset = slot == 0;
      descriptor.mode = mode(family);
      descriptor.preflight = witness(descriptor);
      result.push_back(std::move(descriptor));
    }
  }
  return result;
}

research::v3::ResearchProblem build_problem(const CaseDescriptor& descriptor) {
  ResearchProblem problem;
  const auto ordinal = descriptor.ordinal + 1;
  const auto stem = "d8d_instance_" + std::to_string(ordinal);
  const auto p = stem + "_seed";
  const auto q = stem + "_bridge";
  const auto r = stem + "_finish";
  const auto h = stem + "_aux";
  const auto relation = descriptor.mode == ExecutionMode::Unsupported
                            ? "d8d_opaque_untyped_relation"
                            : "defined";
  problem.metadata.problem_id = "d8d-problem-" + std::to_string(ordinal);
  problem.metadata.provenance = "v3.8d-fresh-frozen-solver-input";
  problem.metadata.theory_version = "v3.8d-theory-v1";
  problem.theory.version = problem.metadata.theory_version;
  problem.theory.provenance = "v3.8d-fresh-structural-theory";
  for (const auto& suffix : {"a", "b", "c", "d"}) space(problem.theory, stem + "_space_" + suffix);
  operation(problem.theory, p, stem + "_space_a", stem + "_space_b", ordinal);
  operation(problem.theory, q, stem + "_space_b", stem + "_space_c", ordinal);
  operation(problem.theory, r, stem + "_space_c", stem + "_space_d", ordinal);
  operation(problem.theory, h, stem + "_space_a", stem + "_space_a", ordinal);
  if (descriptor.mode == ExecutionMode::Distractor) {
    for (std::size_t index = 0; index < 7; ++index)
      operation(problem.theory, stem + "_irrelevant_" + std::to_string(index),
                stem + "_space_a", stem + "_space_a", ordinal);
  }
  problem.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Structure, semantic::ConstraintRelation::Has,
       stem + "_declared_structure", "fresh"});
  problem.context.assumptions.push_back(
      {stem + "_visible_assumption", "visible-input-structure", std::nullopt, "",
       semantic::MigrationClass::FullyStructured});
  problem.context.active_regime.refresh_id();
  problem.context.refresh_id();
  const auto defined = [&](const std::string& id) {
    return judgment(problem.context, problem.context.active_regime,
                    semantic::JudgmentKind::Definedness, "defined", {ref(id)});
  };
  if (descriptor.mode != ExecutionMode::Missing && descriptor.mode != ExecutionMode::Unsupported) {
    problem.theory.add_fact(defined(h));
    if (descriptor.mode != ExecutionMode::Direct && descriptor.mode != ExecutionMode::Distractor &&
        descriptor.mode != ExecutionMode::Reuse && descriptor.mode != ExecutionMode::Shared &&
        descriptor.mode != ExecutionMode::Exact)
      problem.theory.add_fact(defined(p));
    if (descriptor.mode != ExecutionMode::Reuse && descriptor.mode != ExecutionMode::Shared &&
        descriptor.mode != ExecutionMode::Exact)
      problem.theory.add_fact(defined(q));
  }
  if (descriptor.mode == ExecutionMode::MultiStep || descriptor.mode == ExecutionMode::Auxiliary ||
      descriptor.mode == ExecutionMode::Shared || descriptor.mode == ExecutionMode::Backtracking ||
      descriptor.mode == ExecutionMode::Repair || descriptor.mode == ExecutionMode::Reverification ||
      (descriptor.mode == ExecutionMode::Distractor && descriptor.expected_class == "TARGET_PROVED")) {
    problem.theory.add_fact(defined(r));
    problem.theory.add_fact(judgment(problem.context, problem.context.active_regime,
                                     semantic::JudgmentKind::Implication, "composable",
                                     {ref(p), ref(q)}));
    problem.theory.add_fact(judgment(problem.context, problem.context.active_regime,
                                     semantic::JudgmentKind::Implication, "composable",
                                     {ref(q), ref(r)}));
  }
  problem.theory.refresh_id();

  semantic::Judgment target;
  if (descriptor.mode == ExecutionMode::Direct || descriptor.mode == ExecutionMode::Distractor)
    target = judgment(problem.context, problem.context.active_regime,
                      semantic::JudgmentKind::Definedness, relation, {ref(p)});
  else if (descriptor.mode == ExecutionMode::MultiStep || descriptor.mode == ExecutionMode::Auxiliary ||
           descriptor.mode == ExecutionMode::Repair || descriptor.mode == ExecutionMode::Reverification)
    target = judgment(problem.context, problem.context.active_regime,
                      semantic::JudgmentKind::Definedness, relation,
                      {chain(r, chain(q, ref(p)))});
  else if (descriptor.mode == ExecutionMode::Reuse || descriptor.mode == ExecutionMode::Shared)
    target = judgment(problem.context, problem.context.active_regime,
                      semantic::JudgmentKind::Definedness, relation, {ref(q)});
  else if (descriptor.mode == ExecutionMode::Backtracking)
    target = judgment(problem.context, problem.context.active_regime,
                      semantic::JudgmentKind::Definedness, relation, {chain(q, ref(p))});
  else if (descriptor.mode == ExecutionMode::Exact)
    target = judgment(problem.context, problem.context.active_regime,
                      semantic::JudgmentKind::Equality, "equals",
                      {semantic::Expression::literal("17", semantic::TypeRef::named("Scalar")),
                       semantic::Expression::literal("23", semantic::TypeRef::named("Scalar"))});
  else if (descriptor.mode == ExecutionMode::Missing)
    target = judgment(problem.context, problem.context.active_regime,
                      semantic::JudgmentKind::Definedness, relation,
                      {semantic::Expression::operator_reference(stem + "_not_declared")});
  else
    target = judgment(problem.context, problem.context.active_regime,
                      semantic::JudgmentKind::Analogy, relation, {ref(p), ref(q)});

  problem.question.kind = descriptor.mode == ExecutionMode::Exact
                              ? ResearchQuestionKind::Obstruction
                              : ResearchQuestionKind::TargetJudgment;
  problem.question.target_judgment = target;
  problem.question.subject = "fresh d8d structural closure research problem";
  problem.question.relation = relation;
  problem.scope.theory_slices = {stem + "_slice_a", stem + "_slice_b"};
  problem.scope.allowed_constructor_families = {"v3.8d-bounded-closure",
                                                "v3.8d-fresh-structural-step"};
  problem.scope.bounds = {"d8d-depth=8", "d8d-frontier=24", "d8d-verification-rounds=3"};
  problem.scope.resources.max_transitions = 128;
  problem.scope.resources.max_generated_states = 256;
  problem.scope.resources.max_active_goals = 32;
  problem.scope.resources.max_proof_obligations = 64;
  problem.scope.resources.max_verification_requests = 32;
  problem.scope.resources.max_strategy_attempts = 32;
  problem.scope.resources.max_structural_budget = 160;
  problem.scope.resources.max_verification_budget = 32;
  problem.scope.resources.max_runtime_ms = 2000;
  problem.policy.selection_policy = "v3.8d-frozen-generic-closure-policy";
  problem.policy.allow_numeric_guidance = false;
  problem.policy.allow_runtime_llm = false;
  problem.policy.allow_automatic_trust_promotion = false;
  problem.policy.allow_unrestricted_linear_combinations = false;
  problem.policy.enable_evidence_preserving_closure = true;
  if (descriptor.mode != ExecutionMode::Unsupported)
    problem.relation_contracts.push_back(RelationContract::alias(
        "d8d_defined_alias", "defined", "v3.8d-explicit-relation-contract"));
  problem.refresh_id();
  return problem;
}

HiddenReference build_hidden_reference(const CaseDescriptor& descriptor,
                                       const research::v3::ResearchProblem& problem) {
  HiddenReference result;
  result.required_premises = {problem.theory.id, problem.context.active_regime.id};
  result.auxiliary_lemma_id = descriptor.preflight.generated_lemma_id;
  result.consumer_goal_ids = descriptor.preflight.shared_consumer_goal_ids;
  if (result.consumer_goal_ids.empty()) result.consumer_goal_ids = {descriptor.preflight.consumer_goal_id};
  result.constructor_sequence = {"fresh-structural-derivation", "typed-proof-obligation",
                                 "layer19-replay"};
  result.verification_capability = descriptor.mode == ExecutionMode::Exact
                                      ? "CounterexampleSearch"
                                      : descriptor.mode == ExecutionMode::Unsupported
                                          ? "unsupported"
                                          : "ExactStructuralCheck";
  result.final_evidence_type = descriptor.mode == ExecutionMode::Exact
                                   ? "replay-valid-exact-counterexample"
                                   : descriptor.expected_class == "TARGET_PROVED"
                                       ? "replay-valid-positive-certificate"
                                       : "open-or-unsupported";
  result.possible_repair_discharge = descriptor.preflight.repair_eventually_discharges;
  return result;
}

std::vector<GeneratedCase> generated_cases() {
  std::vector<GeneratedCase> result;
  for (const auto& descriptor : descriptors()) {
    auto problem = build_problem(descriptor);
    result.push_back({descriptor, problem, build_hidden_reference(descriptor, problem)});
  }
  return result;
}

std::string manifest_json() {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-fresh-positive-closure-manifest-v1\",\n"
      << "  \"generation_seed\": \"" << kSeed << "\",\n"
      << "  \"case_count\": 72,\n  \"family_count\": 12,\n"
      << "  \"hidden_reference_routes_excluded\": true,\n  \"cases\": [\n";
  const auto cases = generated_cases();
  for (std::size_t index = 0; index < cases.size(); ++index) {
    const auto& item = cases[index];
    out << "    {\"case_id\":\"" << item.descriptor.case_id
        << "\",\"family\":\"" << item.descriptor.family
        << "\",\"expected_evaluation_class\":\"" << item.descriptor.expected_class
        << "\",\"ordinal\":" << item.descriptor.ordinal
        << ",\"ablation_subset\":" << (item.descriptor.ablation_subset ? "true" : "false")
        << ",\"problem_id\":\"" << item.problem.metadata.problem_id
        << "\",\"problem_digest\":\"" << item.problem.stable_id
        << "\",\"target_digest\":\"" << item.problem.question.target_judgment->id
        << "\",\"preflight_witness\":\""
        << semantic::deterministic_id("v3.8d-preflight-witness", item.descriptor.case_id +
                                      item.descriptor.expected_class)
        << "\"}" << (index + 1 == cases.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
  return out.str();
}

std::string manifest_digest() {
  return semantic::deterministic_id("v3.8d-fresh-positive-closure-manifest", manifest_json());
}

bool preflight_validate(std::string* reason) {
  const auto cases = generated_cases();
  if (cases.size() != 72) {
    if (reason) *reason = "expected exactly 72 cases";
    return false;
  }
  std::vector<opforge::evaluation::closure::ScenarioPreflightRecord> records;
  std::vector<std::string> ids, problems, targets;
  for (const auto& item : cases) {
    if (!item.problem.valid()) {
      if (reason) *reason = "invalid problem " + item.descriptor.case_id;
      return false;
    }
    if (item.descriptor.case_id.find("v38") != std::string::npos ||
        item.problem.metadata.problem_id.find("attempt") != std::string::npos ||
        item.problem.metadata.problem_id.find("v3.8c") != std::string::npos) {
      if (reason) *reason = "fresh namespace overlap in " + item.descriptor.case_id;
      return false;
    }
    if (item.descriptor.mode == ExecutionMode::Unsupported) {
      if (resolve_relation(item.problem, item.problem.question.relation).usable()) {
        if (reason) *reason = "unsupported relation unexpectedly resolved";
        return false;
      }
    } else {
      std::string contract_reason;
      if (!relation_contracts_valid(item.problem, &contract_reason)) {
        if (reason) *reason = "relation contract invalid: " + contract_reason;
        return false;
      }
    }
    if (item.problem.knowledge.trusted_facts.size() != 0 ||
        item.problem.knowledge.derived_trusted_facts.size() != 0) {
      if (reason) *reason = "solver input contains pretrusted facts";
      return false;
    }
    if (item.descriptor.expected_class == "TARGET_PROVED" &&
        std::any_of(item.problem.theory.facts.begin(), item.problem.theory.facts.end(),
                    [&](const auto& fact) {
                      return item.problem.question.target_judgment &&
                             fact.canonical() == item.problem.question.target_judgment->canonical();
                    })) {
      if (reason) *reason = "target-as-fact shortcut in " + item.descriptor.case_id;
      return false;
    }
    records.push_back(item.descriptor.preflight);
    ids.push_back(item.descriptor.case_id);
    problems.push_back(item.problem.stable_id);
    targets.push_back(item.problem.question.target_judgment->id);
  }
  const auto closure = opforge::evaluation::closure::validate_closure_manifest(records);
  if (!closure.valid) {
    if (reason) *reason = closure.errors.front();
    return false;
  }
  const auto unique = [](std::vector<std::string> values) {
    std::sort(values.begin(), values.end());
    return std::adjacent_find(values.begin(), values.end()) == values.end();
  };
  if (!unique(ids) || !unique(problems) || !unique(targets)) {
    if (reason) *reason = "fresh IDs/digests are not unique";
    return false;
  }
  return true;
}

}  // namespace opforge::evaluation::v38d
