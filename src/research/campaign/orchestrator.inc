CampaignReport ResearchOrchestrator::run(const atlas::Atlas& atlas, CampaignMode mode,
                                         const CampaignBudget& budget, ResearchMemory memory,
                                         CampaignState state, const std::string& checkpoint) const {
  CampaignConfig config;
  config.mode = mode;
  config.budget = budget;
  config.campaign_id = state.id.empty() ? "C-001" : state.id;
  config.atlas_snapshot = state.atlas_snapshot.empty() ? "unspecified" : state.atlas_snapshot;
  return run(atlas, config, std::move(memory), std::move(state), checkpoint);
}

CampaignReport ResearchOrchestrator::run(const atlas::Atlas& atlas, const CampaignConfig& config,
                                         ResearchMemory memory, CampaignState state,
                                         const std::string& checkpoint) const {
  CampaignReport report;
  report.memory = std::move(memory);
  report.atlas_snapshot = config.atlas_snapshot;
  report.target = config.target;
  report.ai_enabled = config.ai_enabled;
  report.atlas_frozen = config.freeze_atlas;
  report.state = std::move(state);
  if (report.state.id.empty()) report.state.id = config.campaign_id;
  report.state.mode = config.mode;
  report.state.atlas_snapshot = config.atlas_snapshot;
  report.state.search_contract_initialized = true;
  report.state.numerical_verification_enabled = config.enable_numerical_verification;
  report.state.numeric_diagnostics_enabled = config.run_numeric_diagnostics;
  report.state.max_candidate_leads = config.max_candidate_leads;
  report.state.pattern_budget = config.pattern_budget;
  report.epistemic_status = "structural_exploration_only";
  if (config.mode == CampaignMode::DeepOpenDiscovery) {
    DeepDiscoveryConfig deep_config;
    deep_config.max_cycles = std::max(1, config.budget.max_cycles);
    deep_config.max_actions_per_campaign = std::max(20, config.budget.max_actions / 4);
    deep_config.max_experiments_per_campaign = std::max(20, config.budget.max_experiments / 4);
    deep_config.max_runtime_ms = config.budget.max_runtime_ms;
    report.deep_discovery = DeepDiscoveryEngine{}.run(atlas, deep_config);
    report.state.cycle = 0;
    for (const auto& campaign : report.deep_discovery.campaigns) {
      report.state.cycle = std::max(report.state.cycle, campaign.cycles);
      report.state.actions_executed += campaign.actions_executed;
      for (const auto& action : campaign.actions) report.actions.push_back({action, action, "deep lead escalation", ActionType::DeepenCandidate, 1.0, 0.5, 0.5, {}});
    }
    report.state.stopped = true;
    report.epistemic_status = report.deep_discovery.external_check_candidates > 0 ? "deep_research_external_check_candidate" : "deep_research_no_external_candidate";
    report.unresolved.push_back(report.deep_discovery.scientific_answer);
    return report;
  }
  if (config.mode == CampaignMode::AxiomaticOpenDiscovery) {
    axiomatic::AxiomaticCampaignConfig axiomatic_config;
    axiomatic_config.max_cycles = std::max(1, config.budget.max_cycles);
    axiomatic_config.max_actions_per_campaign = std::max(20, config.budget.max_actions / 4);
    axiomatic_config.max_runtime_ms = config.budget.max_runtime_ms;
    report.axiomatic_discovery = axiomatic::AxiomaticEngine{}.run(atlas, axiomatic_config);
    report.state.cycle = 0;
    for (const auto& campaign : report.axiomatic_discovery.campaigns) {
      report.state.cycle = std::max(report.state.cycle, campaign.cycles);
      report.state.actions_executed += campaign.actions;
      for (const auto& action : campaign.action_log) report.actions.push_back({action, action, "axiomatic structural reasoning", ActionType::TestGeneralizedIdentity, 1.0, 0.5, 0.5, {}});
    }
    report.state.stopped = true;
    report.epistemic_status = "axiomatic_predictive_benchmark_complete";
    report.unresolved.push_back(report.axiomatic_discovery.scientific_answer);
    return report;
  }
  if (config.mode == CampaignMode::UnknownStructureDiscovery) {
    axiomatic::UnknownCampaignConfig unknown_config;
    unknown_config.max_cycles = std::max(1, config.budget.max_cycles);
    unknown_config.max_actions_per_campaign = std::max(20, config.budget.max_actions / 4);
    unknown_config.max_runtime_ms = config.budget.max_runtime_ms;
    report.unknown_discovery = axiomatic::UnknownStructureEngine{}.run(atlas, unknown_config);
    report.state.cycle = 0;
    for (const auto& campaign : report.unknown_discovery.campaigns) {
      report.state.cycle = std::max(report.state.cycle, campaign.cycles);
      report.state.actions_executed += campaign.actions;
      for (const auto& action : campaign.action_log) report.actions.push_back({action, action, "unknown-structure induction", ActionType::TestGeneralizedIdentity, 1.0, 0.5, 0.5, {}});
    }
    report.state.stopped = true;
    report.epistemic_status = report.unknown_discovery.external_check_candidates > 0 ? "unknown_external_check_candidate" : "unknown_no_external_candidate";
    report.unresolved.push_back(report.unknown_discovery.scientific_answer);
    return report;
  }
  report.residual_benchmark = benchmarks::ResidualDrivenBenchmark{}.run(atlas);
  report.successful_repairs = report.residual_benchmark.repaired ? 1 : 0;
  report.schema_benchmark = benchmarks::SchemaCompressionBenchmark{}.run(atlas);
  const auto initial_patterns = patterns::PatternAnalyzer{}.analyze(atlas, config.pattern_budget);
  const auto initial_meta = patterns::MetaPatternAnalyzer{}.analyze(atlas, initial_patterns);
  report.meta_patterns = initial_meta.meta_patterns;
  report.predicted_roles = initial_meta.predictions;
  report.schema_discovery = synthesis::SchemaInducer{}.induce(atlas, initial_patterns, initial_meta);
  report.structure_analysis = StructureAnalyzer{}.analyze(
      atlas, report.schema_discovery, report.residual_objects, report.residual_cluster_details);
  report.scientific.baseline = ScientificValidator{}.freeze_baseline(
      atlas, synthesis::KnownConstructionRegistry::from_atlas(atlas), initial_meta, report.schema_discovery);

  const auto start = std::chrono::steady_clock::now();
  int experiment_counter = 0;
  while (report.state.cycle < config.budget.max_cycles && !report.state.stopped &&
         report.state.actions_executed < config.budget.max_actions) {
    const auto patterns = patterns::PatternAnalyzer{}.analyze(atlas, config.pattern_budget);
    const auto meta_report = patterns::MetaPatternAnalyzer{}.analyze(atlas, patterns);
    report.meta_patterns = meta_report.meta_patterns;
    report.predicted_roles = meta_report.predictions;
    report.schema_discovery = synthesis::SchemaInducer{}.induce(atlas, patterns, meta_report);
    report.structure_analysis = StructureAnalyzer{}.analyze(
        atlas, report.schema_discovery, report.residual_objects, report.residual_cluster_details);
    if (report.scientific.baseline.digest.empty()) {
      report.scientific.baseline = ScientificValidator{}.freeze_baseline(
          atlas, synthesis::KnownConstructionRegistry::from_atlas(atlas), meta_report, report.schema_discovery);
    }
    for (const auto& pattern : patterns.patterns) {
      report.memory.remember(report.memory.discovered_patterns, pattern.id);
      if (pattern.type == patterns::PatternType::SharedStructure) {
        append_unique(report.cross_domain_patterns, pattern.id);
      }
      if (pattern.type == patterns::PatternType::MissingLinkCandidate) {
        append_unique(report.structural_gaps, pattern.id);
        report.memory.remember(report.memory.gaps, pattern.id);
      }
      if (pattern.type == patterns::PatternType::DifferentialComplexCandidate ||
          pattern.type == patterns::PatternType::OperatorFamily ||
          pattern.type == patterns::PatternType::SharedStructure) {
        report.memory.remember(report.memory.abstractions, pattern.id);
      }
    }

    auto add_action = [&](ActionType type, const std::string& target, const std::string& evidence,
                          double expected, double cost) {
      if (report.state.actions_executed >= config.budget.max_actions) return;
      ResearchAction action{"A-" + std::to_string(report.state.actions_executed), target, evidence,
                            type, expected, cost, expected - cost, {}};
      report.actions.push_back(action);
      report.memory.remember(report.memory.decisions, action.id + ":" + to_string(type) + ":" + target);
      ++report.state.actions_executed;
    };

    add_action(ActionType::InspectPattern, "all-visible-patterns", "typed pattern report", 1.0, 0.1);
    if (!report.cross_domain_patterns.empty())
      add_action(ActionType::GeneralizePattern, report.cross_domain_patterns.back(), "shared structure", 0.9, 0.2);
    if (!report.structural_gaps.empty())
      add_action(ActionType::InspectGap, report.structural_gaps.back(), "terminal structural gap", 0.8, 0.2);
    if (!meta_report.meta_patterns.empty())
      add_action(ActionType::InspectMetaPattern, meta_report.meta_patterns.front().id, "pattern-of-patterns", 1.1, 0.25);
    if (!meta_report.predictions.empty())
      add_action(ActionType::PredictMissingRole, meta_report.predictions.front().id, "meta-pattern justified role", 1.0, 0.35);
    if (!report.schema_discovery.schemas.empty())
      add_action(ActionType::InduceSchema, report.schema_discovery.schemas.front().id, "common construction schema", 1.3, 0.45);
    if (!report.schema_discovery.schemas.empty())
      add_action(ActionType::TestSchema, report.schema_discovery.schemas.front().id, "schema realization check", 1.05, 0.55);
    if (!report.schema_discovery.completions.empty())
      add_action(ActionType::CompleteSchema, report.schema_discovery.completions.front().id, "schema role completion", 1.2, 0.45);
    if (!report.structure_analysis.closures.empty())
      add_action(ActionType::SearchClosure, report.structure_analysis.closures.front().id, "family closure analysis", 1.15, 0.5);
    if (!report.structure_analysis.invariants.empty())
      add_action(ActionType::HypothesizeInvariant, report.structure_analysis.invariants.front().id, "metadata-backed invariant", 1.0, 0.35);
    if (!report.structure_analysis.commutators.empty())
      add_action(ActionType::TestCommutator, report.structure_analysis.commutators.front().id, "typed AB-BA probe", 1.1, 0.5);

    const auto generated = synthesis::CandidateSynthesizer{}.synthesize(atlas, patterns);
    auto bounded_generated = bounded_candidate_frontier(generated, config.max_candidate_leads,
                                                        report.pruned_candidates);
    if (generated.accepted.size() > bounded_generated.accepted.size()) {
      report.memory.remember(report.memory.decisions,
                             "candidate lead budget retained a deterministic stratified structural frontier; search is truncated, not complete");
    }
    for (auto candidate : bounded_generated.accepted) {
      candidate.category = category_for(candidate);
      const auto semantic = synthesis::compare_semantics(candidate.expression, atlas);
      if (semantic.equivalent) {
        ++report.known_equivalent;
        if (semantic.matched_id.rfind("construction.", 0) == 0 ||
            semantic.matched_id.rfind("identity.", 0) == 0) {
          ++report.known_constructions;
        }
      }
      const auto false_interest = false_interest_reason(atlas, candidate);
      if (!false_interest.empty()) {
        candidate.rejection_reason = false_interest;
        report.memory.remember(report.memory.rejected_candidates, candidate.id);
        const auto record = candidate.id + ":" + false_interest;
        append_unique(report.false_interest_cases, record);
        report.memory.remember(report.memory.false_interest_cases, record);
        merge_candidate(report.candidates.rejected, std::move(candidate));
        continue;
      }
      report.memory.remember(report.memory.generated_candidates, candidate.id);
      merge_candidate(report.candidates.accepted, std::move(candidate));
    }
    for (auto candidate : bounded_generated.rejected) {
      candidate.category = category_for(candidate);
      report.memory.remember(report.memory.rejected_candidates, candidate.id);
      const auto false_interest = candidate.id + ":" + candidate.rejection_reason;
      append_unique(report.false_interest_cases, false_interest);
      report.memory.remember(report.memory.false_interest_cases, false_interest);
      merge_candidate(report.candidates.rejected, std::move(candidate));
    }
    add_action(ActionType::SynthesizeCandidate, "target-free-typed-grammar", "visible structural patterns", 0.7, 0.4);

    auto candidates = report.candidates.accepted;
    const auto numerically_applicable = [](const synthesis::OperatorCandidate& candidate) {
      const auto& domain = candidate.signature.domain.id;
      return (candidate.signature.input_kind == atlas::ObjectKind::Scalar ||
              candidate.signature.input_kind == atlas::ObjectKind::Vector) &&
             (domain.rfind("scalar.", 0) == 0 || domain.rfind("vector.", 0) == 0 ||
              domain.rfind("grid.", 0) == 0);
    };
    std::sort(candidates.begin(), candidates.end(), [](const auto& left, const auto& right) {
      if (left.score.total() != right.score.total()) return left.score.total() > right.score.total();
      return left.id < right.id;
    });
    std::stable_sort(candidates.begin(), candidates.end(), [&](const auto& left, const auto& right) {
      return numerically_applicable(left) > numerically_applicable(right);
    });
    const auto top_count = std::min<size_t>(10, candidates.size());
    if (config.enable_numerical_verification) for (size_t index = 0; index < top_count; ++index) {
      auto& candidate = candidates[index];
      if (already_evaluated(report, candidate.id)) continue;
      if (report.state.actions_executed >= config.budget.max_actions) break;
      if (!synthesis::ready_for_numerical_verification(candidate)) {
        report.memory.remember(report.memory.unresolved_questions,
                               candidate.id + ": numeric verification blocked until completion and symbolic/formal proof evidence exist");
        continue;
      }
      add_action(ActionType::EvaluateCandidate, candidate.id, "top structural score", candidate.score.total(), 1.0);
      auto evaluation = CandidateEvaluationEngine{}.evaluate(atlas, candidate, {}, nullptr,
                                                              {std::max(1, config.budget.max_experiments - experiment_counter),
                                                               64, 64, 8, config.budget.max_runtime_ms});
      add_numeric_stress(atlas, candidate, evaluation, experiment_counter, config.budget.max_experiments);
      const auto oracle_results = CounterexampleOracleEngine{}.run_all_strong(
          candidate, atlas, {std::max(1, config.budget.max_experiments - experiment_counter), 64, 64, 8,
                             config.budget.max_runtime_ms});
      for (const auto& oracle : oracle_results) {
        if (!oracle.residual_object.id.empty()) report.residual_objects.push_back(oracle.residual_object);
        if (oracle.status == OracleStatus::CounterexampleFound) {
          ++report.counterexamples_found;
        }
        if (oracle.status == OracleStatus::CounterexampleFound ||
            oracle.status == OracleStatus::AssumptionViolation) {
          report.failure_patterns.push_back(oracle.failure);
        }
      }
      report.memory.remember(report.memory.reports, candidate.id + ":" + evaluation.epistemic_status);
      report.evaluations.push_back(evaluation);
      if (!evaluation.counterexamples.empty()) report.counterexamples_found += static_cast<int>(evaluation.counterexamples.size());
      const bool has_numeric_experiment = std::any_of(evaluation.experiments.begin(), evaluation.experiments.end(),
                                                      [](const auto& experiment) { return experiment.type == ExperimentType::Numerical; });
      const bool has_numeric_support = std::any_of(evaluation.experiments.begin(), evaluation.experiments.end(),
                                                   [](const auto& experiment) { return experiment.type == ExperimentType::Numerical && experiment.status == ExperimentStatus::Pass; });
      if (has_numeric_experiment && !has_numeric_support) {
        const auto record = candidate.id + ":unsupported abstraction or numerical backend";
        append_unique(report.false_interest_cases, record);
        report.memory.remember(report.memory.false_interest_cases, record);
      }
      if (evaluation.state != CandidateState::CounterexampleRejected && evaluation.state != CandidateState::Unknown &&
          (!has_numeric_experiment || has_numeric_support)) {
        report.surviving_candidates.push_back(candidate);
        report.memory.remember(report.memory.successful_constructions, candidate.id);
      }
      CandidateDossier dossier;
      dossier.candidate = candidate;
      dossier.evaluation = evaluation;
      dossier.oracle_results = oracle_results;
      dossier.category = candidate.category;
      dossier.expected_value = candidate.interestingness.reasons.empty()
                                  ? "typed composition is supported by a visible structural pattern"
                                  : join(candidate.interestingness.reasons);
      dossier.weakness = evaluation.experiments.empty() ? "no evidence" : "formal proof, baseline comparison, and domain-specific property oracle are absent";
      dossier.next_test = "add an explicit mathematical property and run counterexample search; compare with a known baseline where applicable";
      const bool has_assumption_failure = std::any_of(oracle_results.begin(), oracle_results.end(),
                                                      [](const auto& oracle) { return oracle.status == OracleStatus::AssumptionViolation; });
      const bool has_counterexample = std::any_of(oracle_results.begin(), oracle_results.end(),
                                                  [](const auto& oracle) { return oracle.status == OracleStatus::CounterexampleFound; });
      const bool goal_directed = candidate.construction_rule.find("typed_composition") == std::string::npos &&
                                 candidate.construction_rule.find("compose roles") == std::string::npos;
      if (goal_directed && !candidate.equivalence.equivalent && candidate.interestingness.total() >= 4.0 &&
          !has_assumption_failure && !has_counterexample &&
          evaluation.state != CandidateState::Unknown) {
        candidate.semantic_category = "serious candidate";
        report.serious_candidates.push_back(candidate);
      } else if (has_assumption_failure) {
        candidate.semantic_category = "assumption-dependent novelty";
      }
      report.lead_audits.push_back(candidate.id + " | surviving=" +
                                   (evaluation.state == CandidateState::Unknown ? "no" : "yes") +
                                   " | oracle_assumption_uncertainty=" + (has_assumption_failure ? "yes" : "no") +
                                   " | residuals=" + std::to_string(oracle_results.size()) +
                                   " | meta_pattern_link=" +
                                   (candidate.lineage.source_patterns.empty() ? "none" : candidate.lineage.source_patterns.front()));
      dossier.candidate.semantic_category = candidate.semantic_category;
      auto dossier_quality = [](const CandidateDossier& value) {
        const auto numerical_passes = static_cast<int>(std::count_if(
            value.evaluation.experiments.begin(), value.evaluation.experiments.end(),
            [](const auto& experiment) { return experiment.type == ExperimentType::Numerical && experiment.status == ExperimentStatus::Pass; }));
        return value.candidate.score.total() + numerical_passes * 2.0 -
               (value.evaluation.state == CandidateState::Unknown ? 2.0 : 0.0);
      };
      if (report.top_candidate_dossiers.size() < 5) {
        report.top_candidate_dossiers.push_back(std::move(dossier));
      } else {
        const auto weakest = std::min_element(report.top_candidate_dossiers.begin(), report.top_candidate_dossiers.end(),
                                              [&](const auto& left, const auto& right) { return dossier_quality(left) < dossier_quality(right); });
        if (dossier_quality(dossier) > dossier_quality(*weakest)) *weakest = std::move(dossier);
      }
    }
    if (!config.enable_numerical_verification && !generated.accepted.empty()) {
      report.memory.remember(report.memory.unresolved_questions,
                             "numeric verification intentionally disabled during structural search");
    }

    report.residual_cluster_details = ResidualAnalyzer{}.cluster(report.residual_objects);
    report.residual_clusters = static_cast<int>(report.residual_cluster_details.size());
    report.structure_analysis = StructureAnalyzer{}.analyze(
        atlas, report.schema_discovery, report.residual_objects, report.residual_cluster_details);
    if (!report.residual_cluster_details.empty()) {
      add_action(ActionType::AnalyzeResidual, report.residual_cluster_details.front().id,
                 "canonical residual classification", 1.1, 0.4);
      if (!report.structure_analysis.validity_regions.empty())
        add_action(ActionType::MapValidityRegion, report.structure_analysis.validity_regions.front().id,
                   "failure boundary map", 1.15, 0.45);
      const auto goals = synthesis::GoalDirectedSynthesizer{}.derive_goals(
          atlas, meta_report, report.residual_cluster_details);
      if (!goals.empty()) {
        add_action(ActionType::SynthesizeCorrection, goals.front().id,
                   "residual-driven typed correction", 1.2, 0.6);
        const auto correction_candidates = synthesis::GoalDirectedSynthesizer{}.synthesize(atlas, goals, 32);
        for (const auto& correction_candidate : correction_candidates) {
          const auto duplicate = std::any_of(
              report.correction_candidates.begin(), report.correction_candidates.end(),
              [&](const auto& existing) {
                return existing.candidate.canonical_form == correction_candidate.candidate.canonical_form;
              });
          if (!duplicate) {
            report.correction_candidates.push_back(correction_candidate);
            ++report.correction_attempts;
          }
        }
        if (!correction_candidates.empty()) {
          add_action(ActionType::TestGeneralizedIdentity, correction_candidates.front().candidate.id,
                     "correction retest", 1.0, 0.8);
          add_action(ActionType::GeneralizeViaCorrection, correction_candidates.front().candidate.id,
                     "compare restricted and generalized regimes", 1.25, 0.9);
        }
      }
    }

    ++report.state.cycle;
    if (!checkpoint.empty()) save_checkpoint(checkpoint, report.state, report.memory);
    if (std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count() >
        config.budget.max_runtime_ms) {
      report.state.stopped = true;
      report.memory.remember(report.memory.unresolved_questions, "campaign runtime budget exhausted");
    }
    if (bounded_generated.accepted.empty()) break;
  }

  report.state.stopped = true;
  report.numerical_experiments = experiment_counter;
  // A proof-stage request does not authorize global numerical probing. The
  // geometry suite runs only for explicit backend diagnostics or after at
  // least one candidate has passed the completion/proof gate.
  if (config.run_numeric_diagnostics || report.numerical_experiments > 0) {
    report.geometry_benchmark = benchmarks::GeometryBenchmarkSuite{}.run(atlas, 17);
    report.geometry_diagnostics_ran = true;
  } else {
    report.memory.remember(report.memory.unresolved_questions,
                           "numeric diagnostics intentionally skipped in structural search");
  }
  if (report.actions.size() + 4 <= static_cast<size_t>(config.budget.max_actions)) {
    report.actions.push_back({"geometry-ontology", "geometry-catalog", "typed regime compatibility", ActionType::InspectGeometry, 1.3, 0.4, 3.25, {}});
    report.actions.push_back({"boundary-stress", "boundary-regimes", "local-vs-global behavior", ActionType::TestBoundary, 1.25, 0.5, 2.5, {"geometry-ontology"}});
    report.actions.push_back({"regularity-stress", "regularity-hierarchy", "unsupported regularity detection", ActionType::TestRegularity, 1.2, 0.45, 2.67, {"geometry-ontology"}});
    report.actions.push_back({"decisive-counterexample", "targeted-regimes", "residual plus adversarial field family", ActionType::SearchDecisiveCounterexample, 1.35, 0.75, 1.8, {"boundary-stress", "regularity-stress"}});
    report.state.actions_executed = static_cast<int>(report.actions.size());
  }
  std::set<std::string> residual_clusters;
  for (const auto& failure : report.failure_patterns) {
    if (!failure.residual.cluster_key.empty()) residual_clusters.insert(failure.residual.cluster_key);
  }
  report.residual_clusters = static_cast<int>(residual_clusters.size());
  std::vector<std::string> action_types;
  for (const auto& action : report.actions) action_types.push_back(to_string(action.type));
  report.scientific = ScientificValidator{}.run(
      atlas, report.scientific.baseline, report.schema_discovery, report.structure_analysis,
      report.residual_objects, report.residual_cluster_details, action_types,
      report.numerical_experiments > 0);
  if (!report.evaluations.empty()) {
    report.memory.remember(report.memory.unresolved_questions,
                           "formal proof and domain-specific property oracles remain unresolved");
  }
  if (report.counterexamples_found == 0 && !report.evaluations.empty()) {
    report.memory.remember(report.memory.unresolved_questions,
                           "no executable counterexample property was supplied in target-free mode");
  }
  if (report.evaluations.size() > 0 && report.memory.benchmark_history.empty()) {
    report.memory.remember(report.memory.unresolved_questions,
                           "baseline comparison was unavailable for the generated compositions");
  }
  report.unresolved = report.memory.unresolved_questions;
  report.memory.remember(report.memory.reports, report.state.id + ":completed:" + report.atlas_snapshot);
  return report;
}
