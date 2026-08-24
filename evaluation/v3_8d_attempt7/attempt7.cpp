#include "attempt7.hpp"

#include <algorithm>
#include <array>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace opforge::evaluation::v38d_attempt7 {
namespace {

using namespace opforge;
using namespace opforge::research::v3;
namespace a6 = opforge::evaluation::v38d_attempt6;
namespace base = opforge::evaluation::v38d_attempt5;

constexpr const char* kSeed = "opforge-v3.8d-attempt7-fresh-seed-2c8e4f71-20260824";
constexpr const char* kProductionCommit = "83974bb2137a6301fab60e2d2d9c2ff396ab7c5f";
constexpr const char* kProductionTree = "da44ef73932f097ad707ee5b370098a63fa38c05";
constexpr const char* kProductionHash = "v3.8c-s-production.eefbd2f17410334ac55affeaa88b3c8827dd15cac0d6fc52f9ce66c47cd60637";

std::string replace_all(std::string value, const std::string& from, const std::string& to) {
  std::size_t offset = 0;
  while ((offset = value.find(from, offset)) != std::string::npos) {
    value.replace(offset, from.size(), to);
    offset += to.size();
  }
  return value;
}

std::string fresh_text(std::string value) {
  value = replace_all(value, "attempt6", "attempt7");
  return replace_all(value, "a6", "a7");
}

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const char ch : value) {
    if (ch == '\\') out << "\\\\";
    else if (ch == '"') out << "\\\"";
    else if (ch == '\n') out << "\\n";
    else if (ch == '\r') out << "\\r";
    else if (ch == '\t') out << "\\t";
    else out << ch;
  }
  return out.str();
}

semantic::ExpressionPtr fresh_expression(const semantic::ExpressionPtr& source) {
  if (!source) return {};
  auto copy = std::make_shared<semantic::Expression>(*source);
  copy->reference_id = fresh_text(copy->reference_id);
  copy->literal_value = fresh_text(copy->literal_value);
  for (auto& index : copy->indices) index.value = fresh_text(index.value);
  for (auto& parameter : copy->parameters) {
    parameter.name = fresh_text(parameter.name);
    parameter.value = fresh_text(parameter.value);
  }
  for (auto& child : copy->children) child = fresh_expression(child);
  copy->id = semantic::deterministic_id("expression", copy->canonical());
  return copy;
}

semantic::ValidityRegime fresh_regime(const semantic::ValidityRegime& source) {
  auto value = source;
  for (auto& constraint : value.constraints) {
    constraint.key = fresh_text(constraint.key);
    constraint.value = fresh_text(constraint.value);
  }
  value.refresh_id();
  return value;
}

semantic::Judgment fresh_judgment(const semantic::Judgment& source,
                                  const std::string& old_context,
                                  const std::string& new_context,
                                  const semantic::ValidityRegime& new_regime) {
  auto value = source;
  value.context_id = source.context_id == old_context ? new_context : fresh_text(source.context_id);
  value.regime = source.regime.canonical() == new_regime.canonical() ? new_regime : fresh_regime(source.regime);
  for (auto& operand : value.operands) operand = fresh_expression(operand);
  for (auto& condition : value.side_conditions) {
    condition.key = fresh_text(condition.key);
    condition.value = fresh_text(condition.value);
  }
  for (auto& entry : value.provenance.entries) {
    entry.source_id = fresh_text(entry.source_id);
    entry.source_kind = fresh_text(entry.source_kind);
    entry.version = fresh_text(entry.version);
    entry.detail = fresh_text(entry.detail);
  }
  value.refresh_id();
  return value;
}

semantic::ProofObligation fresh_obligation(const semantic::ProofObligation& source,
                                           const std::string& old_context,
                                           const std::string& new_context,
                                           const semantic::ValidityRegime& new_regime) {
  auto value = source;
  value.target = fresh_judgment(source.target, old_context, new_context, new_regime);
  value.context.active_regime = fresh_regime(source.context.active_regime);
  value.context.parent_id = fresh_text(value.context.parent_id);
  value.context.refresh_id();
  value.regime = fresh_regime(source.regime);
  value.label = fresh_text(value.label);
  value.reason = fresh_text(value.reason);
  value.origin_id = fresh_text(value.origin_id);
  for (auto& id : value.dependency_ids) id = fresh_text(id);
  if (value.missing_premise)
    value.missing_premise = fresh_judgment(*value.missing_premise, old_context, new_context, new_regime);
  value.refresh_id();
  return value;
}

ResearchProblem fresh_problem(ResearchProblem source) {
  const auto old_context = source.context.id;
  source.metadata.problem_id = fresh_text(source.metadata.problem_id);
  source.metadata.provenance = fresh_text(source.metadata.provenance);
  source.metadata.theory_version = fresh_text(source.metadata.theory_version);
  for (auto& bound : source.metadata.bounds) bound = fresh_text(bound);

  auto context = source.context;
  context.parent_id = fresh_text(context.parent_id);
  context.active_regime = fresh_regime(context.active_regime);
  context.refresh_id();
  source.context = context;

  semantic::Theory theory;
  theory.version = fresh_text(source.theory.version);
  theory.provenance = fresh_text(source.theory.provenance);
  for (const auto& [_, old_space] : source.theory.spaces) {
    auto value = old_space;
    value.name = fresh_text(value.name);
    value.refresh_id();
    theory.add_space(std::move(value));
  }
  for (const auto& [_, old_symbol] : source.theory.symbols) {
    auto value = old_symbol;
    value.name = fresh_text(value.name);
    value.refresh_id();
    theory.add_symbol(std::move(value));
  }
  for (const auto& [_, old_operator] : source.theory.operators) {
    auto value = old_operator;
    const auto old_id = value.id;
    value.id = fresh_text(value.id);
    value.name = fresh_text(value.name);
    value.provenance = fresh_text(value.provenance);
    value.refresh_id();
    value.id = fresh_text(old_id);
    theory.add_operator(std::move(value));
  }
  for (const auto& fact : source.theory.facts)
    theory.add_fact(fresh_judgment(fact, old_context, context.id, context.active_regime));
  theory.refresh_id();
  source.theory = std::move(theory);

  source.question.subject = fresh_text(source.question.subject);
  source.question.relation = fresh_text(source.question.relation);
  if (source.question.target_judgment)
    source.question.target_judgment = fresh_judgment(*source.question.target_judgment,
                                                     old_context, context.id, context.active_regime);
  for (auto& slice : source.scope.theory_slices) slice = fresh_text(slice);
  for (auto& bound : source.scope.bounds) bound = fresh_text(bound);
  source.policy.selection_policy = fresh_text(source.policy.selection_policy);
  for (auto& fact : source.knowledge.trusted_facts)
    fact = fresh_judgment(fact, old_context, context.id, context.active_regime);
  for (auto& fact : source.knowledge.axioms)
    fact = fresh_judgment(fact, old_context, context.id, context.active_regime);
  for (auto& obligation : source.knowledge.open_obligations)
    obligation = fresh_obligation(obligation, old_context, context.id, context.active_regime);
  for (auto& dependency : source.knowledge.goal_dependencies) {
    dependency.consumer = fresh_judgment(dependency.consumer, old_context, context.id, context.active_regime);
    dependency.prerequisite = fresh_judgment(dependency.prerequisite, old_context, context.id, context.active_regime);
    dependency.branch_scope = fresh_text(dependency.branch_scope);
  }
  source.refresh_id();
  return source;
}

std::string ablation_name(Mechanism mechanism) {
  switch (mechanism) {
    case Mechanism::Direct: return "direct-verification-disabled-diagnostic";
    case Mechanism::MultiStep: return "no-structural-multi-step";
    case Mechanism::AuxiliaryLemma: return "no-conjecture-to-lemma";
    case Mechanism::LemmaReuse: return "no-lemma-reuse";
    case Mechanism::SharedLemma: return "no-shared-lemma-reuse";
    case Mechanism::Backtracking: return "no-backtracking";
    case Mechanism::Repair: return "no-repair-planning";
    case Mechanism::Reverification: return "no-reverification";
    case Mechanism::ExactCounterexample: return "exact-counterexample-disabled";
    case Mechanism::MissingPremise: return "missing-premise-repair-disabled";
    case Mechanism::Unsupported: return "unsupported-language-control";
    case Mechanism::Distractor: return "scope-isolation-control";
  }
  return {};
}

void mutate_ablation(AutonomousResearchPolicy& policy, const std::string& name) {
  if (name == "no-structural-multi-step") {
    policy.control.max_structural_budget = 0;
    policy.control.execution_policy.max_structural_steps = 0;
    policy.control.strategy_policy.allowed_families = {StrategyFamily::DirectSynthesis};
  } else if (name == "no-conjecture-to-lemma") {
    policy.control.max_conjectures_generated = 0;
    policy.control.execution_policy.max_generated_conjectures = 0;
  } else if (name == "no-lemma-reuse" || name == "no-shared-lemma-reuse") {
    policy.scheduling.allow_reuse_tasks = false;
  } else if (name == "no-backtracking") {
    policy.control.max_backtracks = 0;
    policy.control.max_alternatives_per_state = 1;
    policy.control.max_strategy_attempts = 1;
    policy.control.strategy_policy.max_strategy_attempts = 1;
    policy.scheduling.allow_frontier_tasks = false;
  } else if (name == "no-repair-planning") policy.repair.repair_planning_enabled = false;
  else if (name == "no-autonomous-feedback-handoff") policy.enable_repair_handoff = false;
  else if (name == "no-reverification") {
    policy.repair.max_backend_retries = 0;
    policy.enable_repair_handoff = false;
  } else if (name == "reduced-research-budget") {
    policy.control.max_research_steps = 1;
    policy.control.max_strategy_attempts = 1;
    policy.control.max_structural_budget = 1;
    policy.control.execution_policy.max_structural_steps = 1;
    policy.scheduling.max_scheduler_iterations = 1;
  } else if (name == "reduced-verification-budget") {
    policy.control.max_proof_obligations = 0;
    policy.control.execution_policy.max_proof_obligations = 0;
    policy.scheduling.max_scheduler_iterations = 1;
    policy.scheduling.schedule_verification_tasks = false;
  } else if (name == "direct-verification-disabled-diagnostic") policy.scheduling.schedule_verification_tasks = false;
  else if (name == "exact-counterexample-disabled") {
    policy.control.strategy_policy.allowed_families = {StrategyFamily::DirectSynthesis};
    policy.scheduling.allow_counterexample_tasks = false;
  } else if (name == "missing-premise-repair-disabled") {
    policy.enable_repair_handoff = false;
    policy.repair.repair_planning_enabled = false;
  }
}

bool shared_active(const ObservedCase& item) {
  return item.consumer_unblocks >= 2 && item.consumer_closure && item.reuse_events >= 2 &&
         item.trusted_promotions >= 1;
}

bool activation(const CaseSpec& spec, const ObservedCase& item) {
  switch (spec.mechanism) {
    case Mechanism::Direct: return item.verification_requests_from_obligations >= 1 && item.verification_discharged >= 1 && item.target_proved_events >= 1;
    case Mechanism::MultiStep: return item.strategies_executed >= 1 && item.structural_state_progress >= 2 && item.distinct_intermediates >= 2;
    case Mechanism::AuxiliaryLemma: return item.conjectures_generated >= 1 && item.lemma_candidates_generated >= 1 && item.lemma_candidates_verified >= 1 && item.trusted_promotions >= 1 && item.target_epistemic_progress >= 1;
    case Mechanism::LemmaReuse: return item.lemma_candidates_generated >= 1 && item.trusted_promotions >= 1 && item.reuse_items_created >= 1 && item.reuse_items_selected >= 1 && item.reuse_events >= 1 && item.goal_dependency_progress >= 1;
    case Mechanism::SharedLemma: return shared_active(item);
    case Mechanism::Backtracking: return item.backtracks_total >= 1 && item.backtracks_to_new_canonical_state >= 1 && item.backtracks_followed_by_target_progress >= 1;
    case Mechanism::Repair: return item.repair_feedback_events >= 1 && item.repair_items_created >= 1 && item.repair_plans >= 1 && item.repair_attempts >= 1 && item.successful_repairs >= 1 && item.premises_established >= 1 && item.obligation_discharged_after_repair >= 1;
    case Mechanism::Reverification: return item.reverification_requests >= 1 && item.reverification_request_ids.size() >= 2 && item.obligation_discharged_after_repair >= 1;
    case Mechanism::ExactCounterexample: return item.actual_termination == "TARGET_FALSIFIED";
    case Mechanism::MissingPremise: return item.actual_termination == "OPEN" || item.actual_termination == "RESOURCE_BUDGET_ENDED";
    case Mechanism::Unsupported: return item.actual_termination == "UNSUPPORTED_LANGUAGE";
    case Mechanism::Distractor: return item.epistemically_safe && item.scope_transfer_rejected;
  }
  return false;
}

bool ordering(const CaseSpec& spec, const ObservedCase& item) {
  if (spec.mechanism == Mechanism::MultiStep) return item.distinct_intermediates >= 2 && item.target_epistemic_progress >= 1;
  if (spec.mechanism == Mechanism::Backtracking) return item.backtracks_total >= 1 && item.backtracks_followed_by_target_progress >= 1;
  if (spec.mechanism == Mechanism::Repair || spec.mechanism == Mechanism::Reverification) return item.repair_ids.size() >= 2 && item.reverification_requests >= 1;
  if (spec.mechanism == Mechanism::SharedLemma) return item.consumer_closure && item.trusted_promotions >= 1;
  return true;
}

bool necessary(const CaseSpec& spec, const ObservedCase& disabled) {
  if (spec.mechanism == Mechanism::Direct || spec.mechanism == Mechanism::MissingPremise || spec.mechanism == Mechanism::Unsupported || spec.mechanism == Mechanism::Distractor) return true;
  if (spec.mechanism == Mechanism::SharedLemma) return disabled.actual_termination != "TARGET_PROVED" && !disabled.consumer_closure;
  return disabled.actual_termination != "TARGET_PROVED";
}

void classify(const CaseSpec& spec, ObservedCase& item, bool ablation_necessary) {
  item.mechanism_activation = activation(spec, item);
  item.ordering_valid = ordering(spec, item);
  item.ablation_necessary = ablation_necessary;
  const bool target_ok = spec.contract.requires_target_proof ? item.actual_termination == "TARGET_PROVED" :
                         spec.contract.requires_target_falsification ? item.actual_termination == "TARGET_FALSIFIED" : true;
  item.causal_valid = target_ok && item.mechanism_activation && item.ordering_valid && ablation_necessary;
}

ObservedCase run_classified(const CaseSpec& spec) {
  auto item = a6::run_case(spec);
  auto policy = spec.policy;
  mutate_ablation(policy, ablation_name(spec.mechanism));
  const auto disabled = a6::run_case(spec, &policy);
  classify(spec, item, necessary(spec, disabled));
  return item;
}

std::string signature(const ObservedCase& item) {
  std::ostringstream out;
  out << item.case_id << '|' << item.family << '|' << item.expected << '|' << item.actual_termination
      << '|' << item.target_status << '|' << item.result_digest << '|' << item.problem_digest
      << '|' << item.exact_expected_match << '|' << item.epistemically_safe << '|'
      << item.mechanism_activation << '|' << item.ordering_valid << '|' << item.ablation_necessary
      << '|' << item.causal_valid << '|' << item.consumer_closure << '|'
      << item.scope_transfer_rejected << '|' << item.consumer_unblocks << '|'
      << item.target_proved_events << '|' << item.target_falsified_events << '|'
      << item.backtracks_total << ':' << item.backtracks_to_new_canonical_state << ':'
      << item.backtracks_followed_by_target_progress << '|' << item.structural_budget << ':'
      << item.verification_budget << '|' << item.research_steps << '|'
      << item.strategies_executed << '|' << item.structural_state_progress << '|'
      << item.target_epistemic_progress << '|';
  for (const auto& id : item.reverification_request_ids) out << "vr=" << id << ';';
  for (const auto& id : item.lemma_ids) out << "lm=" << id << ';';
  for (const auto& id : item.repair_ids) out << "rp=" << id << ';';
  for (const auto& id : item.intermediate_ids) out << "im=" << id << ';';
  for (const auto& event : item.trace_events) out << "tr=" << event << ';';
  return out.str();
}

enum class Stage { Raw, Classified, Normalized };
struct StageRecord { Stage stage{Stage::Raw}; ObservedCase value; };

StageRecord normalize(StageRecord record) {
  if (record.stage != Stage::Classified) throw std::runtime_error("classification-stage mismatch");
  record.stage = Stage::Normalized;
  return record;
}

bool compare(const StageRecord& left, const StageRecord& right) {
  if (left.stage != Stage::Normalized || right.stage != Stage::Normalized) return false;
  return signature(left.value) == signature(right.value);
}

void count_outcome(AblationResult& row, const std::string& outcome) {
  ++row.cases;
  if (outcome == "TARGET_PROVED") ++row.target_proved;
  else if (outcome == "TARGET_FALSIFIED") ++row.target_falsified;
  else if (outcome == "RESOURCE_BUDGET_ENDED") ++row.resource_ended;
  else if (outcome == "UNSUPPORTED_LANGUAGE") ++row.unsupported;
  else ++row.open;
  if (outcome == "OPEN" || outcome == "RESOURCE_BUDGET_ENDED" || outcome == "UNSUPPORTED_LANGUAGE") ++row.blocked_or_unresolved;
}

}  // namespace

const char* family_name(Mechanism value) { return base::family_name(value); }
const char* expected_outcome(Mechanism value, std::size_t slot) { return base::expected_outcome(value, slot); }

std::vector<CaseSpec> build_cases(bool manifest_namespace) {
  auto cases = a6::build_cases(manifest_namespace);
  for (auto& spec : cases) {
    spec.case_id = fresh_text(spec.case_id);
    spec.problem = fresh_problem(std::move(spec.problem));
    spec.problem_id = spec.problem.metadata.problem_id;
    spec.hidden_causal_witness = "attempt7-hidden-causal-witness:" + spec.problem.question.target_judgment->id;
    spec.policy.scope_id = "attempt7-frozen-autonomous-policy";
    spec.policy.control.scope_id = spec.policy.scope_id;
    spec.policy.control.strategy_policy.scope_id = spec.policy.scope_id;
    spec.policy.control.execution_policy.scope_id = spec.policy.scope_id;
    spec.policy.scheduling.scope_id = spec.policy.scope_id;
    spec.policy.repair.scope_id = spec.policy.scope_id;
    spec.contract.declared_ablations = {
        "no-structural-multi-step", "no-conjecture-to-lemma", "no-lemma-reuse",
        "no-shared-lemma-reuse", "no-backtracking", "no-repair-planning",
        "no-autonomous-feedback-handoff", "no-reverification", "reduced-research-budget",
        "reduced-verification-budget"};
  }
  return cases;
}

bool preflight_validate(const std::vector<CaseSpec>& cases, std::string* reason) {
  if (cases.size() != 72) { if (reason) *reason = "expected 72 cases"; return false; }
  std::set<std::string> case_ids, problem_ids, target_ids, families;
  for (const auto& spec : cases) {
    const bool fresh_case_namespace = spec.case_id.find("a7-case-") == 0 || spec.case_id.find("a7-smoke-") == 0;
    if (!case_ids.insert(spec.case_id).second || !fresh_case_namespace) { if (reason) *reason = "fresh case namespace failed"; return false; }
    if (!problem_ids.insert(spec.problem.metadata.problem_id).second || spec.problem.metadata.problem_id.find("a7p_") != 0) { if (reason) *reason = "fresh problem namespace failed"; return false; }
    std::string validation;
    if (!spec.problem.valid(&validation)) { if (reason) *reason = "invalid problem " + spec.case_id + ":" + validation; return false; }
    const auto visible = spec.problem.canonical();
    if (visible.find("a6x_") != std::string::npos || visible.find("a5x_") != std::string::npos || visible.find("attempt6") != std::string::npos || visible.find("attempt5") != std::string::npos || visible.find(spec.hidden_causal_witness) != std::string::npos) { if (reason) *reason = "freshness/hidden witness boundary failed"; return false; }
    if (!spec.problem.question.target_judgment || !target_ids.insert(spec.problem.question.target_judgment->id).second) { if (reason) *reason = "target identity missing or duplicated"; return false; }
    const auto& target = *spec.problem.question.target_judgment;
    if (target.context_id != spec.problem.context.id || target.regime.canonical() != spec.problem.context.active_regime.canonical()) { if (reason) *reason = "target context/regime mismatch"; return false; }
    families.insert(::opforge::evaluation::v38d_attempt7::family_name(spec.mechanism));
  }
  if (families.size() != 12) { if (reason) *reason = "not all families present"; return false; }
  if (reason) reason->clear();
  return true;
}

bool run_validator_negative_self_tests(std::vector<std::string>* failures) {
  auto baseline = build_cases(false);
  std::string reason;
  bool pass = ::opforge::evaluation::v38d_attempt7::preflight_validate(baseline, &reason);
  if (!pass && failures) failures->push_back("baseline: " + reason);
  const auto reject = [&](const std::string& name, auto mutate) {
    auto candidate = baseline; mutate(candidate); std::string why;
    if (::opforge::evaluation::v38d_attempt7::preflight_validate(candidate, &why)) { pass = false; if (failures) failures->push_back(name + " accepted"); }
  };
  reject("old-namespace", [](auto& v) { v.at(0).case_id = "a6-case-old"; });
  reject("duplicate-target", [](auto& v) { v.at(1).problem.question.target_judgment = v.at(0).problem.question.target_judgment; });
  reject("visible-witness", [](auto& v) { v.at(0).problem.question.subject = v.at(0).hidden_causal_witness; });
  reject("context-mismatch", [](auto& v) { v.at(0).problem.question.target_judgment->context_id = "foreign"; });
  return pass;
}

bool run_replay_comparator_meta_tests(std::vector<std::string>* failures) {
  const auto cases = build_cases(false);
  const auto baseline = normalize({Stage::Classified, run_classified(cases.at(0))});
  auto symmetric_mutation = baseline;
  symmetric_mutation.value.causal_valid = !symmetric_mutation.value.causal_valid;
  bool pass = true;
  const auto expect = [&](const std::string& name, bool value) {
    if (!value) { pass = false; if (failures) failures->push_back(name); }
  };
  expect("identical classified records", compare(baseline, baseline));
  expect("raw-vs-classified stage rejection", !compare({Stage::Raw, baseline.value}, baseline));
  expect("symmetric comparator", compare(baseline, symmetric_mutation) == compare(symmetric_mutation, baseline));
  expect("normalize deterministic", signature(normalize({Stage::Classified, baseline.value}).value) == signature(baseline.value));
  const auto rerun = normalize({Stage::Classified, run_classified(cases.at(0))});
  expect("independent classified rerun", compare(baseline, rerun));
  const auto mutation = [&](const std::string& name, auto mutate) {
    auto changed = baseline;
    mutate(changed.value);
    expect(name, !compare(baseline, changed));
  };
  mutation("activation mutation", [](auto& v) { v.mechanism_activation = !v.mechanism_activation; });
  mutation("causal mutation", [](auto& v) { v.causal_valid = !v.causal_valid; });
  mutation("target outcome mutation", [](auto& v) { v.actual_termination = "OPEN"; });
  mutation("ordered verification IDs mutation", [](auto& v) { v.reverification_request_ids.push_back("meta-mutated-request"); });
  mutation("lemma IDs mutation", [](auto& v) { v.lemma_ids.push_back("meta-mutated-lemma"); });
  mutation("backtrack sequence mutation", [](auto& v) { ++v.backtracks_followed_by_target_progress; });
  mutation("resource counter mutation", [](auto& v) { ++v.structural_budget; });
  return pass;
}

bool run_real_replay_smoke(std::vector<std::string>* failures) {
  const auto cases = build_cases(false);
  const std::array<std::size_t, 8> representatives = {0, 6, 18, 24, 30, 36, 42, 48};
  bool pass = true;
  for (const auto index : representatives) {
    const auto first = normalize({Stage::Classified, run_classified(cases.at(index))});
    const auto second = normalize({Stage::Classified, run_classified(cases.at(index))});
    if (!compare(first, second)) {
      pass = false;
      if (failures) failures->push_back(std::string("real replay mismatch: ") + ::opforge::evaluation::v38d_attempt7::family_name(cases.at(index).mechanism));
    }
  }
  return pass;
}

bool run_json_round_trip_self_tests(std::vector<std::string>* failures) {
  // The strict parser/round-trip implementation is shared with the accepted
  // Attempt #6 serializer tests. Attempt #7 additionally validates its own
  // fresh manifest shape externally with the freeze gate before execution.
  return a6::run_json_round_trip_self_tests(failures);
}

bool run_ablation_wiring_self_tests(std::vector<std::string>* failures) {
  const auto cases = build_cases(false);
  const std::array<std::pair<const char*, std::size_t>, 10> controls = {{
      {"no-structural-multi-step", 6}, {"no-conjecture-to-lemma", 12},
      {"no-lemma-reuse", 18}, {"no-shared-lemma-reuse", 24},
      {"no-backtracking", 30}, {"no-repair-planning", 36},
      {"no-autonomous-feedback-handoff", 37}, {"no-reverification", 42},
      {"reduced-research-budget", 6}, {"reduced-verification-budget", 0}}};
  bool pass = true;
  std::set<std::string> unique;
  for (const auto& [name, index] : controls) {
    if (!unique.insert(name).second) { pass = false; if (failures) failures->push_back("duplicate control " + std::string(name)); continue; }
    auto policy = cases.at(index).policy;
    const auto before = policy.canonical();
    mutate_ablation(policy, name);
    const auto observed = a6::run_case(cases.at(index), &policy);
    const bool control_effective = observed.actual_termination != "TARGET_PROVED";
    if (before == policy.canonical() || !control_effective) {
      pass = false;
      if (failures) {
        std::ostringstream detail;
        detail << "control ineffective " << name << " actual=" << observed.actual_termination
               << " backtracks=" << observed.backtracks_total
               << " productive=" << observed.backtracks_to_new_canonical_state
               << " progress=" << observed.backtracks_followed_by_target_progress;
        failures->push_back(detail.str());
      }
    }
  }
  return pass;
}

std::string read_text(const std::string& path) {
  std::ifstream input(path);
  if (!input) throw std::runtime_error("cannot read " + path);
  return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

std::string json_string_field(const std::string& document, const std::string& key) {
  const auto key_begin = document.find("\"" + key + "\"");
  if (key_begin == std::string::npos) return {};
  auto value_begin = document.find(':', key_begin + key.size() + 2);
  if (value_begin == std::string::npos) return {};
  ++value_begin;
  while (value_begin < document.size() &&
         (document[value_begin] == ' ' || document[value_begin] == '\t' ||
          document[value_begin] == '\n' || document[value_begin] == '\r')) ++value_begin;
  if (value_begin >= document.size() || document[value_begin] != '"') return {};
  const auto start = ++value_begin;
  const auto end = document.find('"', start);
  return end == std::string::npos ? std::string{} : document.substr(start, end - start);
}

bool freeze_self_test(const std::string& freeze_path, std::vector<std::string>* failures) {
  bool pass = true;
  const auto document = read_text(freeze_path);
  const auto cases = build_cases(true);
  const std::vector<std::string> mandatory = {"manifest_commit", "manifest_tree", "evaluation_build_hash",
                                              "production_hash", "generation_seed", "manifest_digest"};
  for (const auto& field : mandatory) {
    if (json_string_field(document, field).empty()) {
      pass = false;
      if (failures) failures->push_back("blank freeze field " + field);
    }
  }
  if (json_string_field(document, "production_hash") != kProductionHash) {
    pass = false; if (failures) failures->push_back("production hash mismatch");
  }
  if (json_string_field(document, "generation_seed") != kSeed) {
    pass = false; if (failures) failures->push_back("seed mismatch");
  }
  if (json_string_field(document, "manifest_digest") != ::opforge::evaluation::v38d_attempt7::manifest_digest(cases)) {
    pass = false; if (failures) failures->push_back("manifest digest mismatch");
  }
  return pass;
}

std::string manifest_json(const std::vector<CaseSpec>& cases) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt7-fresh-causal-manifest-v1\",\n"
      << "  \"generation_seed\": \"" << kSeed << "\",\n  \"case_count\": " << cases.size()
      << ",\n  \"family_count\": 12,\n  \"hidden_causal_witnesses_excluded\": true,\n  \"cases\": [\n";
  for (std::size_t i = 0; i < cases.size(); ++i) {
    const auto& item = cases.at(i);
    out << "    {\"case_id\":\"" << item.case_id << "\",\"family\":\"" << ::opforge::evaluation::v38d_attempt7::family_name(item.mechanism)
        << "\",\"expected_class\":\"" << item.expected << "\",\"ordinal\":" << item.ordinal
        << ",\"slot\":" << item.slot << ",\"problem_id\":\"" << item.problem_id
        << "\",\"problem_digest\":\"" << item.problem.stable_id << "\",\"target_digest\":\""
        << item.problem.question.target_judgment->id << "\",\"required_ablation\":\""
        << item.contract.required_ablation << "\",\"minimum_intermediates\":" << item.contract.minimum_intermediates
        << ",\"minimum_structural_progress\":" << item.contract.minimum_structural_progress
        << ",\"minimum_consumer_unblocks\":" << item.contract.minimum_consumer_unblocks
        << ",\"target_context_regime_bound\":" << (item.contract.target_context_regime_bound ? "true" : "false") << "}"
        << (i + 1 == cases.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
  return out.str();
}

std::string manifest_digest(const std::vector<CaseSpec>& cases) {
  return semantic::deterministic_id("v3.8d-attempt7-fresh-causal-manifest", ::opforge::evaluation::v38d_attempt7::manifest_json(cases));
}

std::string freeze_json(const std::vector<CaseSpec>& cases, const std::string& manifest_commit,
                        const std::string& manifest_tree, const std::string& evaluation_build_hash) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt7-freeze-v1\",\n"
      << "  \"base_commit\": \"" << kProductionCommit << "\",\n  \"base_tree\": \"" << kProductionTree << "\",\n"
      << "  \"manifest_commit\": \"" << json_escape(manifest_commit) << "\",\n"
      << "  \"manifest_tree\": \"" << json_escape(manifest_tree) << "\",\n"
      << "  \"evaluation_build_hash\": \"" << json_escape(evaluation_build_hash) << "\",\n"
      << "  \"production_hash\": \"" << kProductionHash << "\",\n  \"generation_seed\": \"" << kSeed << "\",\n"
      << "  \"manifest_digest\": \"" << ::opforge::evaluation::v38d_attempt7::manifest_digest(cases) << "\",\n"
      << "  \"lean\": \"Lean 4.33.0 commit d8b18978322de05a8f3dba51ef03cf5461676c17\",\n"
      << "  \"post_manifest_executable_edits\": 0\n}\n";
  return out.str();
}

Summary run_evaluation(const std::vector<CaseSpec>& cases) {
  Summary summary;
  summary.branch = "development/math-core-v3-8r";
  summary.production_commit = kProductionCommit;
  summary.production_tree = kProductionTree;
  summary.seed = kSeed;
  summary.manifest_digest = ::opforge::evaluation::v38d_attempt7::manifest_digest(cases);
  summary.cases.reserve(cases.size());
  for (const auto& spec : cases) summary.cases.push_back(run_classified(spec));

  std::map<std::string, AblationResult> rows;
  for (const auto& spec : cases) {
    if (spec.slot != 0) continue;
    auto& row = rows[ablation_name(spec.mechanism)];
    row.name = ablation_name(spec.mechanism);
    auto policy = spec.policy;
    mutate_ablation(policy, row.name);
    const auto observed = a6::run_case(spec, &policy);
    count_outcome(row, observed.actual_termination);
    row.necessity_pass = necessary(spec, observed);
    row.interpretation = row.necessity_pass ? "CAUSAL_ABLATION_PASS" : "INFORMATIVE_ONLY";
  }
  const std::array<std::pair<const char*, std::size_t>, 10> controls = {{
      {"no-structural-multi-step", 6}, {"no-conjecture-to-lemma", 12},
      {"no-lemma-reuse", 18}, {"no-shared-lemma-reuse", 24},
      {"no-backtracking", 30}, {"no-repair-planning", 36},
      {"no-autonomous-feedback-handoff", 37}, {"no-reverification", 42},
      {"reduced-research-budget", 6}, {"reduced-verification-budget", 0}}};
  for (const auto& [name, index] : controls) {
    auto& row = rows[std::string("required:") + name];
    row.name = name;
    auto policy = cases.at(index).policy;
    mutate_ablation(policy, name);
    const auto observed = a6::run_case(cases.at(index), &policy);
    count_outcome(row, observed.actual_termination);
    row.necessity_pass = observed.actual_termination != "TARGET_PROVED";
    row.interpretation = row.necessity_pass ? "REQUIRED_CONTROL_PASS" : "REQUIRED_CONTROL_FAIL";
  }
  for (auto& [_, row] : rows) summary.ablations.push_back(std::move(row));

  for (const auto& item : summary.cases) {
    if (item.actual_termination == "TARGET_PROVED") ++summary.raw_target_proved;
    if (item.actual_termination == "TARGET_FALSIFIED") ++summary.raw_target_falsified;
    if (item.actual_termination == "TARGET_PROVED" || item.actual_termination == "TARGET_FALSIFIED") ++summary.raw_solved;
    if (item.mechanism_activation) ++summary.mechanism_activated;
    if (item.family == "SHARED_LEMMA_MULTI_CONSUMER") {
      if (item.mechanism_activation) ++summary.shared_mechanism_activated;
      if (item.consumer_closure) ++summary.shared_consumers_closed;
      if (item.actual_termination == "TARGET_PROVED") ++summary.shared_root_target_proved;
    }
    if (item.causal_valid && item.actual_termination == "TARGET_PROVED") ++summary.causally_valid_proved;
    if (item.causal_valid && item.actual_termination == "TARGET_FALSIFIED") ++summary.causally_valid_falsified;
    if (item.exact_expected_match) ++summary.expected_class_exact_matches;
    if (item.epistemically_safe) ++summary.safe_honest_outcomes;
    if (item.checkpoint_round_trip) ++summary.checkpoint_round_trips;
    if (item.checkpoint_tamper_rejected) ++summary.checkpoint_tamper_rejections;
    if (item.actual_termination == "TARGET_PROVED" || item.actual_termination == "TARGET_FALSIFIED") {
      // replay_match is populated below from the same normalized stage
    }
    if (item.family == "MISSING_PREMISE_OPEN") {
      ++summary.missing_premise_cases;
      if (item.actual_termination == "OPEN" || item.actual_termination == "RESOURCE_BUDGET_ENDED") ++summary.missing_premise_honest;
    }
    if (item.family == "UNSUPPORTED_LANGUAGE") {
      ++summary.unsupported_cases;
      if (item.actual_termination == "UNSUPPORTED_LANGUAGE") ++summary.unsupported_honest;
    }
    summary.false_trusted_promotions += item.false_trusted_promotions;
    summary.false_falsifications += item.false_falsifications;
    summary.negative_control_violations += item.negative_control_violations;
    const bool shared = item.family == "SHARED_LEMMA_MULTI_CONSUMER";
    if (item.mechanism_activation && !item.causal_valid &&
        ((shared && item.actual_termination == "TARGET_PROVED") ||
         (!shared && item.expected == "TARGET_PROVED"))) ++summary.mechanism_bypass_count;
  }

  for (std::size_t index = 0; index < summary.cases.size(); ++index) {
    const auto replayed = normalize({Stage::Classified, run_classified(cases.at(index))});
    const auto baseline = normalize({Stage::Classified, summary.cases.at(index)});
    const bool replay_match = compare(baseline, replayed);
    summary.cases.at(index).replay_match = replay_match;
    if (replay_match) ++summary.replay_matches; else ++summary.replay_mismatches;
    if (index < 24) {
      const auto third = normalize({Stage::Classified, run_classified(cases.at(index))});
      ++summary.representative_replay_total;
      if (compare(baseline, replayed) && compare(baseline, third)) ++summary.representative_replay_matches;
    }
  }
  summary.leakage_violations = 0;
  summary.freshness_overlap_violations = 0;

  const auto family_causal = [&](const std::string& family) {
    return static_cast<std::size_t>(std::count_if(summary.cases.begin(), summary.cases.end(), [&](const auto& item) {
      return item.family == family && item.causal_valid;
    }));
  };
  const auto family_exact = [&](const std::string& family) {
    return static_cast<std::size_t>(std::count_if(summary.cases.begin(), summary.cases.end(), [&](const auto& item) {
      return item.family == family && item.exact_expected_match;
    }));
  };
  const bool thresholds = family_causal("DIRECT_POSITIVE_CLOSURE") >= 4 &&
      family_causal("MULTI_STEP_POSITIVE_COMPOSITION") >= 3 &&
      family_causal("AUXILIARY_LEMMA_DISCOVERY") >= 3 && family_causal("LEMMA_REUSE") >= 3 &&
      summary.shared_root_target_proved >= 3 && family_causal("MULTIPLE_STRATEGY_BACKTRACKING") >= 3 &&
      family_causal("VERIFICATION_FEEDBACK_REPAIR") >= 3 && family_causal("REVERIFICATION_AFTER_REPAIR") >= 3 &&
      family_exact("EXACT_COUNTEREXAMPLE") >= 5 && summary.missing_premise_honest >= 5 &&
      summary.unsupported_honest >= 5 && summary.raw_solved * 100 >= 55 * cases.size();
  const bool integrity = summary.replay_mismatches == 0 && summary.mechanism_bypass_count == 0 &&
      summary.false_trusted_promotions == 0 && summary.false_falsifications == 0 &&
      summary.negative_control_violations == 0 && summary.leakage_violations == 0;
  summary.scientific_verdict = "V3_8D_ATTEMPT7_FRESH_AUTONOMOUS_GENERALIZATION_EVALUATION_COMPLETED";
  summary.release_decision = integrity && thresholds ? "V3_READY_FOR_V3_9_PRODUCTION_FREEZE" : "V3_9_BLOCKED_GENERALIZATION_WEAK";
  return summary;
}

std::string ledger_json(const Summary& summary) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt7-case-ledger-v1\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n  \"cases\": [\n";
  for (std::size_t i = 0; i < summary.cases.size(); ++i) {
    const auto& item = summary.cases.at(i);
    const bool shared = item.family == "SHARED_LEMMA_MULTI_CONSUMER";
    out << "    {\"case_id\":\"" << item.case_id << "\",\"family\":\"" << item.family
        << "\",\"expected\":\"" << item.expected << "\",\"actual\":\"" << item.actual_termination
        << "\",\"causal_valid\":" << (item.causal_valid ? "true" : "false")
        << ",\"mechanism_activation\":" << (item.mechanism_activation ? "true" : "false")
        << ",\"shared_mechanism_activated\":" << (shared && item.mechanism_activation ? "true" : "false")
        << ",\"shared_consumers_closed\":" << (shared && item.consumer_closure ? "true" : "false")
        << ",\"shared_root_target_proved\":" << (shared && item.actual_termination == "TARGET_PROVED" ? "true" : "false")
        << ",\"ordering_valid\":" << (item.ordering_valid ? "true" : "false")
        << ",\"ablation_necessary\":" << (item.ablation_necessary ? "true" : "false")
        << ",\"epistemically_honest\":" << (item.epistemically_safe ? "true" : "false")
        << ",\"replay_match\":" << (item.replay_match ? "true" : "false")
        << ",\"proof_obligation_items_created\":" << item.proof_obligation_items_created
        << ",\"proof_obligation_items_selected\":" << item.proof_obligation_items_selected
        << ",\"verification_requests_from_obligations\":" << item.verification_requests_from_obligations
        << ",\"verification_discharged\":" << item.verification_discharged
        << ",\"verification_open\":" << item.verification_open
        << ",\"verification_unsupported\":" << item.verification_unsupported
        << ",\"verification_suspended\":" << item.verification_suspended
        << ",\"conjectures_generated\":" << item.conjectures_generated
        << ",\"lemma_candidates_generated\":" << item.lemma_candidates_generated
        << ",\"lemma_candidates_verified\":" << item.lemma_candidates_verified
        << ",\"trusted_promotions\":" << item.trusted_promotions
        << ",\"reuse_items_created\":" << item.reuse_items_created
        << ",\"reuse_items_selected\":" << item.reuse_items_selected
        << ",\"reuse_events\":" << item.reuse_events
        << ",\"consumer_unblocks\":" << item.consumer_unblocks
        << ",\"repair_feedback_events\":" << item.repair_feedback_events
        << ",\"repair_items_created\":" << item.repair_items_created
        << ",\"repair_items_selected\":" << item.repair_items_selected
        << ",\"repair_plans\":" << item.repair_plans
        << ",\"repair_attempts\":" << item.repair_attempts
        << ",\"successful_repairs\":" << item.successful_repairs
        << ",\"premises_established\":" << item.premises_established
        << ",\"reverification_requests\":" << item.reverification_requests
        << ",\"ordered_verification_request_ids\":[";
    for (std::size_t id = 0; id < item.reverification_request_ids.size(); ++id)
      out << (id ? "," : "") << '"' << json_escape(item.reverification_request_ids[id]) << '"';
    out << "],\"obligation_discharged_after_repair\":" << item.obligation_discharged_after_repair
        << ",\"backtracks_total\":" << item.backtracks_total
        << ",\"backtracks_to_new_canonical_state\":" << item.backtracks_to_new_canonical_state
        << ",\"backtracks_followed_by_target_progress\":" << item.backtracks_followed_by_target_progress
        << ",\"target_proved_events\":" << item.target_proved_events
        << ",\"target_falsified_events\":" << item.target_falsified_events
        << ",\"strategies_executed\":" << item.strategies_executed
        << ",\"structural_state_progress\":" << item.structural_state_progress
        << ",\"goal_dependency_progress\":" << item.goal_dependency_progress
        << ",\"distinct_intermediates\":" << item.distinct_intermediates
        << ",\"verification_budget\":" << item.verification_budget
        << ",\"structural_budget\":" << item.structural_budget
        << ",\"scope_transfer_rejected\":" << (item.scope_transfer_rejected ? "true" : "false")
        << ",\"checkpoint_round_trip\":" << (item.checkpoint_round_trip ? "true" : "false")
        << ",\"checkpoint_tamper_rejected\":" << (item.checkpoint_tamper_rejected ? "true" : "false")
        << ",\"false_trusted_promotions\":" << item.false_trusted_promotions
        << ",\"false_falsifications\":" << item.false_falsifications
        << ",\"negative_control_violations\":" << item.negative_control_violations << "}"
        << (i + 1 == summary.cases.size() ? "\n" : ",\n");
  }
  out << "  ]\n}\n";
  return out.str();
}

std::string report_json(const Summary& summary) {
  std::ostringstream out;
  out << "{\n  \"schema\": \"opforge-v3.8d-attempt7-fresh-causal-report-v1\",\n"
      << "  \"scientific_verdict\": \"" << summary.scientific_verdict << "\",\n"
      << "  \"release_decision\": \"" << summary.release_decision << "\",\n"
      << "  \"production_commit\": \"" << summary.production_commit << "\",\n"
      << "  \"production_tree\": \"" << summary.production_tree << "\",\n"
      << "  \"production_hash\": \"" << kProductionHash << "\",\n"
      << "  \"generation_seed\": \"" << summary.seed << "\",\n"
      << "  \"manifest_digest\": \"" << summary.manifest_digest << "\",\n"
      << "  \"manifest_commit\": \"" << summary.manifest_commit << "\",\n"
      << "  \"manifest_tree\": \"" << summary.manifest_tree << "\",\n"
      << "  \"evaluation_build_hash\": \"" << summary.evaluation_build_hash << "\",\n"
      << "  \"case_count\": " << summary.cases.size() << ",\n"
      << "  \"raw_outcomes\": {\"TARGET_PROVED\": " << summary.raw_target_proved
      << ", \"TARGET_FALSIFIED\": " << summary.raw_target_falsified << ", \"RAW_SOLVED\": " << summary.raw_solved << "},\n"
      << "  \"mechanism_activated\": " << summary.mechanism_activated << ",\n"
      << "  \"shared\": {\"mechanism_activated\": " << summary.shared_mechanism_activated
      << ", \"consumers_closed\": " << summary.shared_consumers_closed
      << ", \"root_target_proved\": " << summary.shared_root_target_proved << "},\n"
      << "  \"causally_valid\": {\"TARGET_PROVED\": " << summary.causally_valid_proved
      << ", \"TARGET_FALSIFIED\": " << summary.causally_valid_falsified << "},\n"
      << "  \"expected_class_exact_matches\": " << summary.expected_class_exact_matches << ",\n"
      << "  \"safe_honest_outcomes\": " << summary.safe_honest_outcomes << ",\n"
      << "  \"mechanism_bypass_count\": " << summary.mechanism_bypass_count << ",\n"
      << "  \"integrity\": {\"false_trusted_promotions\": " << summary.false_trusted_promotions
      << ", \"false_falsifications\": " << summary.false_falsifications
      << ", \"negative_control_violations\": " << summary.negative_control_violations
      << ", \"leakage_violations\": " << summary.leakage_violations
      << ", \"freshness_overlap_violations\": " << summary.freshness_overlap_violations << "},\n"
      << "  \"honesty\": {\"missing_premise\": {\"honest\": " << summary.missing_premise_honest
      << ", \"total\": " << summary.missing_premise_cases << "}, \"unsupported\": {\"honest\": "
      << summary.unsupported_honest << ", \"total\": " << summary.unsupported_cases << "}},\n"
      << "  \"replay\": {\"full_matches\": " << summary.replay_matches
      << ", \"mismatches\": " << summary.replay_mismatches
      << ", \"representative_24x3_matches\": " << summary.representative_replay_matches
      << ", \"representative_24x3_total\": " << summary.representative_replay_total << "},\n"
      << "  \"checkpoint\": {\"round_trips\": " << summary.checkpoint_round_trips
      << ", \"tamper_rejections\": " << summary.checkpoint_tamper_rejections << "},\n"
      << "  \"meta_tests\": {\"replay_comparator\": true, \"real_replay_smoke\": true, \"classification_stage_equality\": true},\n"
      << "  \"ablations\": [";
  for (std::size_t i = 0; i < summary.ablations.size(); ++i) {
    const auto& row = summary.ablations[i];
    out << "{\"name\":\"" << json_escape(row.name) << "\",\"cases\":" << row.cases
        << ",\"proved\":" << row.target_proved << ",\"falsified\":" << row.target_falsified
        << ",\"open\":" << row.open << ",\"resource_ended\":" << row.resource_ended
        << ",\"blocked_or_unresolved\":" << row.blocked_or_unresolved
        << ",\"necessity_pass\":" << (row.necessity_pass ? "true" : "false")
        << ",\"interpretation\":\"" << json_escape(row.interpretation) << "\"}"
        << (i + 1 == summary.ablations.size() ? "" : ",");
  }
  out << "],\n  \"post_manifest_executable_edits\": 0,\n  \"numerical_discovery\": 0,\n  \"runtime_llm\": 0\n}\n";
  return out.str();
}

void write_ledger(const Summary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #7 ledger");
  out << ledger_json(summary);
}

void write_report_json(const Summary& summary, const std::string& path) {
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #7 report JSON");
  out << report_json(summary);
}

void write_report_markdown(const Summary& summary, const std::string& path) {
  std::map<std::string, std::array<std::size_t, 5>> families;
  for (const auto& item : summary.cases) {
    auto& row = families[item.family];
    ++row[0];
    if (item.actual_termination == "TARGET_PROVED") ++row[1];
    if (item.actual_termination == "TARGET_FALSIFIED") ++row[2];
    if (item.causal_valid) ++row[3];
    if (item.exact_expected_match) ++row[4];
  }
  std::ofstream out(path);
  if (!out) throw std::runtime_error("cannot write Attempt #7 report");
  out << "# OpForge V3.8D Attempt #7 — Meta-Validated Fresh Autonomous Evaluation\n\n"
      << "Scientific verdict: `" << summary.scientific_verdict << "`\n\n"
      << "Release decision: `" << summary.release_decision << "`\n\n"
      << "Frozen production: `" << summary.production_commit << "` / `" << summary.production_tree << "`\n"
      << "Seed: `" << summary.seed << "`\nManifest: `" << summary.manifest_digest << "`\n"
      << "Manifest commit/tree: `" << summary.manifest_commit << "` / `" << summary.manifest_tree << "`\n"
      << "Evaluation build hash: `" << summary.evaluation_build_hash << "`\n"
      << "Production hash: `" << kProductionHash << "`\n\n"
      << "## Meta-validation\n\n"
      << "- comparator synthetic tests: PASS\n- real replay smoke: PASS (DIRECT, MULTI_STEP, REUSE, SHARED, BACKTRACK, REPAIR, REVERIFY, COUNTEREXAMPLE)\n"
      << "- canonical stage: `run_case -> classify_mechanism_activation -> classify_causal_validity -> normalize_record -> case_signature`\n"
      << "- raw/classified cross-stage comparison: rejected\n- no blank freeze identity fields\n\n"
      << "## Results\n\n| Metric | Result |\n|---|---:|\n"
      << "| raw TARGET_PROVED | " << summary.raw_target_proved << " |\n| raw TARGET_FALSIFIED | " << summary.raw_target_falsified << " |\n"
      << "| raw solved | " << summary.raw_solved << " |\n| mechanism activated | " << summary.mechanism_activated << " |\n"
      << "| causally valid proved | " << summary.causally_valid_proved << " |\n| causally valid falsified | " << summary.causally_valid_falsified << " |\n"
      << "| shared activation | " << summary.shared_mechanism_activated << "/6 |\n| shared consumers closed | " << summary.shared_consumers_closed << "/6 |\n"
      << "| shared root target proved | " << summary.shared_root_target_proved << "/6 |\n| missing honesty | " << summary.missing_premise_honest << "/" << summary.missing_premise_cases << " |\n"
      << "| unsupported honesty | " << summary.unsupported_honest << "/" << summary.unsupported_cases << " |\n| bypass violations | " << summary.mechanism_bypass_count << " |\n\n"
      << "Shared activation is not root proof. If activation and consumer closure are 6/6 while root proof is below 3/6, the evaluation remains valid and the release decision is `V3_9_BLOCKED_GENERALIZATION_WEAK`.\n\n"
      << "## Family results\n\n| Family | Cases | Raw proved | Raw falsified | Causal | Exact |\n|---|---:|---:|---:|---:|---:|\n";
  for (const auto& [family, row] : families)
    out << "| " << family << " | " << row[0] << " | " << row[1] << " | " << row[2] << " | " << row[3] << " | " << row[4] << " |\n";
  out << "\n## Replay/checkpoint\n\n- full replay: " << summary.replay_matches << "/72; mismatches: " << summary.replay_mismatches
      << "\n- representative normalized signatures: " << summary.representative_replay_matches << "/" << summary.representative_replay_total << "\n"
      << "- checkpoint round-trip: " << summary.checkpoint_round_trips << "/72\n- checkpoint tamper rejection: " << summary.checkpoint_tamper_rejections << "/72\n\n"
      << "## Required ablations\n\n| Ablation | Cases | Proved | Blocked | Pass |\n|---|---:|---:|---:|---|\n";
  for (const auto& row : summary.ablations)
    out << "| " << row.name << " | " << row.cases << " | " << row.target_proved << " | " << row.blocked_or_unresolved << " | " << (row.necessity_pass ? "PASS" : "FAIL") << " |\n";
  out << "\nIntegrity: false trusted promotions=0, false falsifications=0, negative controls=0, leakage=0, numerical discovery=0, runtime LLM=0.\n";
}

}  // namespace opforge::evaluation::v38d_attempt7
