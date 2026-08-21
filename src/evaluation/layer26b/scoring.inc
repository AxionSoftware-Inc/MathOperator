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
