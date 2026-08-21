// Layer 25 benchmark assembly and serialization.

std::string FormalCaseResult::canonical() const {
  return list("formal-case", {id, category, result.canonical(), expected_external_outcome, passed ? "pass" : "fail"});
}

std::string FormalCoverageMetrics::canonical() const {
  return list("formal-coverage", {std::to_string(total_obligations), std::to_string(translatable), std::to_string(formally_verified),
                                   std::to_string(formally_refuted), std::to_string(backend_rejected), std::to_string(unsupported_translation),
                                   std::to_string(missing_premise), std::to_string(backend_unavailable), std::to_string(theory_relative),
                                   std::to_string(foundation_level), std::to_string(context_relative), std::to_string(open)});
}

std::string FormalPipelineReport::canonical() const {
  return list("formal-pipeline", {layer24_candidate_found ? "candidate" : "no-candidate", candidate_id, candidate_expression,
                                   std::to_string(proof_plan_obligations), std::to_string(translatable_obligations),
                                   std::to_string(formally_discharged), std::to_string(exact_structural_discharged),
                                   std::to_string(unsupported_open), final_evidence_status, verification::export_json(result_bundle)});
}

std::string FormalAtlasProbeReport::canonical() const {
  return list("formal-atlas-probe", {source_label, std::to_string(atlas_operators), std::to_string(atlas_spaces),
                                      std::to_string(eligible_trusted_facts), std::to_string(translated_premises), candidate_id,
                                      candidate_expression, obligation, to_string(status), certificate_id, reason});
}

std::string FormalBenchmarkReport::canonical() const {
  return list("formal-report", {backend.canonical(), list("cases", canonical_values(cases, [](const auto& item) { return item.canonical(); }), true),
                                 pipeline.canonical(), atlas_probe.canonical(), coverage.canonical(),
                                 sorry_firewall_passed ? "sorry-pass" : "sorry-fail", target_axiom_firewall_passed ? "target-axiom-pass" : "target-axiom-fail",
                                 partial_fact_firewall_passed ? "partial-pass" : "partial-fail", relation_firewall_passed ? "relation-pass" : "relation-fail",
                                 numerics_firewall_passed ? "numerics-pass" : "numerics-fail", runtime_llm_zero ? "llm-zero" : "llm-used",
                                 open_discovery_unchanged ? "discovery-unchanged" : "discovery-changed", deterministic_replay_passed ? "deterministic-pass" : "deterministic-fail",
                                 tamper_replay_passed ? "tamper-pass" : "tamper-fail", context_invalidation_passed ? "context-pass" : "context-fail",
                                 regime_invalidation_passed ? "regime-pass" : "regime-fail",
                                 theory_invalidation_passed ? "theory-pass" : "theory-fail", backend_version_replay_passed ? "version-pass" : "version-fail", verdict});
}

FormalBenchmarkReport run_layer25_benchmarks(const atlas::Atlas& atlas, const std::string& source_label) {
  FormalBenchmarkReport report;
  LeanFormalBackend backend;
  FormalBackendOptions options;
  report.backend = backend.discover(options);
  const auto context = benchmark_context();
  const auto commutation_theory = premise("commutation", FormalPremiseKind::TheoryTrustedFact, benchmark_target(semantic::JudgmentKind::Commutation), context);
  const auto commutation_context = premise("commutation-context", FormalPremiseKind::ContextAssumption, benchmark_target(semantic::JudgmentKind::Commutation), context);
  const auto left_inverse = premise("left-inverse", FormalPremiseKind::TheoryTrustedFact, benchmark_target(semantic::JudgmentKind::InverseLaw), context);
  const auto right_inverse = premise("right-inverse", FormalPremiseKind::TheoryTrustedFact, benchmark_target(semantic::JudgmentKind::InverseLaw), context);

  report.cases.push_back(run_case("composition-definedness", "foundational", request_for(FormalFragment::CompositionDefinedness),
                                  "FORMALLY_VERIFIED_NO_EXTRA_AXIOMS", backend, options));
  report.cases.push_back(run_case("composition-associativity", "foundational", request_for(FormalFragment::CompositionAssociativity),
                                  "FORMALLY_VERIFIED_NO_EXTRA_AXIOMS", backend, options));
  report.cases.push_back(run_case("identity-composition", "foundational", request_for(FormalFragment::IdentityComposition),
                                  "FORMALLY_VERIFIED_NO_EXTRA_AXIOMS", backend, options));
  report.cases.push_back(run_case("commutation-theory-premise", "theory-relative", request_for(FormalFragment::CommutationConsequence, {commutation_theory}),
                                  "FORMALLY_VERIFIED_FROM_DECLARED_THEORY_PREMISES", backend, options));
  report.cases.push_back(run_case("commutation-context-premise", "context-relative", request_for(FormalFragment::CommutationConsequence, {commutation_context}),
                                  "FORMALLY_VERIFIED_FROM_CONTEXT_ASSUMPTIONS", backend, options));
  report.cases.push_back(run_case("commutation-premise-removed", "missing-premise", request_for(FormalFragment::CommutationConsequence),
                                  "REQUIRES_MISSING_PREMISE", backend, options));
  report.cases.push_back(run_case("inverse-two-sided", "theory-relative", request_for(FormalFragment::TwoSidedInverse, {left_inverse, right_inverse}),
                                  "FORMALLY_VERIFIED_FROM_DECLARED_THEORY_PREMISES", backend, options));
  report.cases.push_back(run_case("inverse-one-side-removed", "missing-premise", request_for(FormalFragment::TwoSidedInverse, {left_inverse}),
                                  "REQUIRES_MISSING_PREMISE", backend, options));
  report.cases.push_back(run_case("inverse-reverse-type-only", "inverse-firewall", request_for(FormalFragment::TwoSidedInverse,
                                                                                                   {premise("reverse-type", FormalPremiseKind::ReverseTypeOnly, benchmark_target(semantic::JudgmentKind::InverseLaw), context)}),
                                  "REQUIRES_MISSING_PREMISE", backend, options));
  report.cases.push_back(run_case("false-statement", "false-control", request_for(FormalFragment::FalseStatement),
                                  "FORMAL_PROOF_REJECTED", backend, options));
  report.cases.push_back(run_case("formal-refutation", "refutation", request_for(FormalFragment::Refutation, {}, true),
                                  "FORMALLY_REFUTED", backend, options));
  report.cases.push_back(run_case("unsupported-tensor", "unsupported", request_for(FormalFragment::UnsupportedTensorProperty),
                                  "FORMAL_TRANSLATION_UNSUPPORTED", backend, options));
  auto partial_request = request_for(FormalFragment::CommutationConsequence,
                                     {premise("partial-property", FormalPremiseKind::PartialSemanticFact, benchmark_target(semantic::JudgmentKind::Commutation), context)});
  report.cases.push_back(run_case("partial-fact-firewall", "firewall", partial_request,
                                  "FORMAL_TRANSLATION_UNSUPPORTED", backend, options));
  auto numerical_request = request_for(FormalFragment::CommutationConsequence,
                                       {premise("numerical-support", FormalPremiseKind::NumericalEvidence,
                                                benchmark_target(semantic::JudgmentKind::Commutation), context)});
  report.cases.push_back(run_case("numerical-evidence-firewall", "firewall", numerical_request,
                                  "FORMAL_TRANSLATION_UNSUPPORTED", backend, options));
  auto relation_request = request_for(FormalFragment::RelationAsEquality,
                                      {premise("analogy", FormalPremiseKind::AnalogyRelation, benchmark_target(semantic::JudgmentKind::Analogy), context)});
  report.cases.push_back(run_case("relation-equality-firewall", "firewall", relation_request,
                                  "FORMAL_TRANSLATION_UNSUPPORTED", backend, options));
  auto target_axiom_request = request_for(FormalFragment::CommutationConsequence,
                                          {premise("target-equivalent", FormalPremiseKind::TheoryTrustedFact,
                                                   benchmark_target(semantic::JudgmentKind::Commutation), context)});
  target_axiom_request.premises.front().semantic_equivalent_key = target_axiom_request.target.canonical();
  report.cases.push_back(run_case("target-as-axiom-firewall", "firewall", target_axiom_request,
                                  "TARGET_AS_AXIOM_REJECTED", backend, options));
  FormalBackendOptions unavailable_options;
  unavailable_options.lean_executable = "/definitely/missing/opforge-lean";
  report.cases.push_back(run_case("backend-unavailable", "backend-failure", request_for(FormalFragment::CompositionAssociativity),
                                  "FORMAL_BACKEND_UNAVAILABLE", backend, unavailable_options));

  for (const auto& item : report.cases) {
    ++report.coverage.total_obligations;
    const auto status = item.result.certificate.status;
    if (status == FormalProofStatus::FormallyVerifiedNoExtraAxioms || status == FormalProofStatus::FormallyVerifiedFromDeclaredTheoryPremises ||
        status == FormalProofStatus::FormallyVerifiedFromContextAssumptions || status == FormalProofStatus::FormallyVerifiedWithUnresolvedTrustedAxioms ||
        status == FormalProofStatus::FormallyRefuted)
      ++report.coverage.translatable;
    if (status == FormalProofStatus::FormallyVerifiedNoExtraAxioms || status == FormalProofStatus::FormallyVerifiedFromDeclaredTheoryPremises ||
        status == FormalProofStatus::FormallyVerifiedFromContextAssumptions || status == FormalProofStatus::FormallyVerifiedWithUnresolvedTrustedAxioms)
      ++report.coverage.formally_verified;
    if (status == FormalProofStatus::FormallyRefuted) ++report.coverage.formally_refuted;
    if (status == FormalProofStatus::FormalProofRejected || status == FormalProofStatus::FormalCheckFailed || status == FormalProofStatus::FormalTypecheckError)
      ++report.coverage.backend_rejected;
    if (status == FormalProofStatus::FormalTranslationUnsupported || status == FormalProofStatus::FormalTranslationError || status == FormalProofStatus::FormalTargetAxiomRejected)
      ++report.coverage.unsupported_translation;
    if (status == FormalProofStatus::FormalRequiresMissingPremise) ++report.coverage.missing_premise;
    if (status == FormalProofStatus::FormalBackendUnavailable) ++report.coverage.backend_unavailable;
    if (status == FormalProofStatus::FormallyVerifiedFromDeclaredTheoryPremises) ++report.coverage.theory_relative;
    if (status == FormalProofStatus::FormallyVerifiedFromContextAssumptions) ++report.coverage.context_relative;
    if (status == FormalProofStatus::FormallyVerifiedNoExtraAxioms) ++report.coverage.foundation_level;
    if (status == FormalProofStatus::Open || status == FormalProofStatus::FormalRequiresMissingPremise || status == FormalProofStatus::FormalBackendUnavailable ||
        status == FormalProofStatus::FormalTranslationUnsupported || status == FormalProofStatus::FormalTargetAxiomRejected)
      ++report.coverage.open;
  }

  const auto associative = request_for(FormalFragment::CompositionAssociativity);
  std::vector<std::string> replay_ids;
  for (int repetition = 0; repetition < 3; ++repetition) replay_ids.push_back(backend.verify(associative, options).certificate.id);
  report.deterministic_replay_passed = replay_ids.size() == 3 && replay_ids[0] == replay_ids[1] && replay_ids[1] == replay_ids[2];

  const auto valid = backend.verify(request_for(FormalFragment::CompositionAssociativity), options);
  auto tampered = valid.certificate;
  tampered.formal_source_digest += "-tampered";
  report.tamper_replay_passed = !backend.replay(tampered, valid.request, options).valid;
  auto context_changed = valid.request;
  context_changed.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals, "layer25", "mutated"});
  context_changed.context.active_regime.refresh_id();
  context_changed.context.refresh_id();
  report.context_invalidation_passed = !backend.replay(valid.certificate, context_changed, options).valid;
  auto regime_changed = valid.request;
  regime_changed.regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals, "layer25", "mutated-regime"});
  regime_changed.regime.refresh_id();
  report.regime_invalidation_passed = !backend.replay(valid.certificate, regime_changed, options).valid;
  auto theory_changed = valid.request;
  theory_changed.theory_digest += "-mutated";
  report.theory_invalidation_passed = !backend.replay(valid.certificate, theory_changed, options).valid;
  auto version_changed = valid.certificate;
  version_changed.backend_version += "-mutated";
  report.backend_version_replay_passed = !backend.replay(version_changed, valid.request, options).valid &&
                                         backend.replay(version_changed, valid.request, options).requires_replay;

  const auto pipeline = run_layer24_probe(atlas);
  if (pipeline) {
    auto search_result = pipeline->first;
    auto migration = pipeline->second;
    const auto candidate = first_composition_candidate(search_result);
    if (candidate) {
      report.pipeline.layer24_candidate_found = true;
      report.pipeline.candidate_id = candidate->id;
      report.pipeline.candidate_expression = candidate->expression->canonical();
      auto semantic_expression = semantic_expression_from_rich(candidate->expression);
      auto semantic_theory = migration.theory.as_semantic_theory();
      auto context = benchmark_context("layer25-pipeline-context");
      semantic::Judgment target;
      target.kind = semantic::JudgmentKind::Definedness;
      target.context_id = context.id;
      target.regime = context.active_regime;
      target.operands = {semantic_expression};
      target.refresh_id();
      auto plan = proof::ProofPlanner{}.plan(target, semantic_theory, context);
      plan.structural_candidate_id = candidate->id;
      plan.refresh_id();
      report.pipeline.proof_plan_obligations = plan.obligations.size();
      FormalRequest formal_request;
      formal_request.obligation_id = plan.root_obligation_ids.empty() ? plan.id : plan.root_obligation_ids.front();
      formal_request.target = target;
      formal_request.context = context;
      formal_request.regime = context.active_regime;
      formal_request.theory_id = semantic_theory.id;
      formal_request.theory_version = semantic_theory.version;
      formal_request.theory_digest = semantic::deterministic_id("layer25-pipeline-theory", semantic_theory.canonical());
      formal_request.structural_candidate_id = candidate->id;
      formal_request.fragment = FormalFragment::CompositionDefinedness;
      const auto formal_result = backend.verify(formal_request, options);
      if (formal_result.certificate.status == FormalProofStatus::FormallyVerifiedNoExtraAxioms) {
        ++report.pipeline.formally_discharged;
        ++report.pipeline.translatable_obligations;
      }
      report.pipeline.exact_structural_discharged = plan.accounting.automatically_discharged;
      report.pipeline.unsupported_open = plan.obligations.size() > 1 ? plan.obligations.size() - 1 : 0;
      verification::ResultBundle bundle;
      bundle.source_id = "layer25-layer24-layer18-pipeline";
      bundle.original_problem = "Layer24 retained composition candidate formalized through a Layer18 ProofPlan";
      bundle.target = target;
      bundle.structural_candidate_id = candidate->id;
      bundle.proof_plan = plan;
      bundle.theory_id = semantic_theory.id;
      bundle.theory_version = semantic_theory.version;
      bundle.unresolved_obligations = plan.obligations;
      verification::FormalEvidenceSummary summary{formal_result.evidence.required_level, formal_result.evidence.achieved_level,
                                                   formal_result.evidence.backend_id, formal_result.evidence.certificate_id,
                                                   formal_result.evidence.formal_status, formal_result.evidence.premise_ids,
                                                   formal_result.evidence.unsupported_reason};
      bundle = verification::VerificationOrchestrator{}.attach_formal_evidence(bundle, {summary});
      if (report.pipeline.unsupported_open != 0) {
        bundle.formal_status = "FORMAL_PIPELINE_INCOMPLETE_OPEN";
        bundle.epistemic_status = "FORMAL_PARTIAL";
        bundle.refresh_id();
      }
      report.pipeline.final_evidence_status = bundle.formal_status;
      report.pipeline.result_bundle = bundle;
      report.atlas_probe.source_label = source_label;
      report.atlas_probe.atlas_operators = atlas.all().size();
      report.atlas_probe.atlas_spaces = atlas.spaces().size();
      report.atlas_probe.eligible_trusted_facts = migration.theory.metrics.fully_structured_facts;
      report.atlas_probe.translated_premises = 0;
      report.atlas_probe.candidate_id = candidate->id;
      report.atlas_probe.candidate_expression = candidate->expression->canonical();
      report.atlas_probe.obligation = formal_result.request.obligation_id;
      report.atlas_probe.status = formal_result.certificate.status;
      report.atlas_probe.certificate_id = formal_result.certificate.id;
      report.atlas_probe.reason = "generic composition definedness checked from the typed Layer24 candidate; no unverified Atlas prose imported";
    }
  }

  const auto find_status = [&](const std::string& id) {
    const auto found = std::find_if(report.cases.begin(), report.cases.end(), [&](const auto& item) { return item.id == id; });
    return found == report.cases.end() ? FormalProofStatus::Open : found->result.certificate.status;
  };
  report.sorry_firewall_passed = std::all_of(report.cases.begin(), report.cases.end(), [](const auto& item) {
    return item.result.generated_source.find("sorry") == std::string::npos && item.result.generated_source.find("axiom ") == std::string::npos;
  });
  report.target_axiom_firewall_passed = find_status("target-as-axiom-firewall") == FormalProofStatus::FormalTargetAxiomRejected;
  report.partial_fact_firewall_passed = find_status("partial-fact-firewall") == FormalProofStatus::FormalTranslationUnsupported;
  report.numerics_firewall_passed = find_status("numerical-evidence-firewall") == FormalProofStatus::FormalTranslationUnsupported;
  report.relation_firewall_passed = find_status("relation-equality-firewall") == FormalProofStatus::FormalTranslationUnsupported;
  report.deterministic_replay_passed = report.deterministic_replay_passed && report.backend.available;
  const bool accepted = find_status("composition-associativity") == FormalProofStatus::FormallyVerifiedNoExtraAxioms &&
                        find_status("commutation-theory-premise") == FormalProofStatus::FormallyVerifiedFromDeclaredTheoryPremises &&
                        find_status("inverse-two-sided") == FormalProofStatus::FormallyVerifiedFromDeclaredTheoryPremises &&
                        find_status("false-statement") == FormalProofStatus::FormalProofRejected &&
                        find_status("formal-refutation") == FormalProofStatus::FormallyRefuted;
  const bool safety = report.sorry_firewall_passed && report.target_axiom_firewall_passed && report.partial_fact_firewall_passed &&
                      report.numerics_firewall_passed &&
                      report.relation_firewall_passed && report.tamper_replay_passed && report.context_invalidation_passed &&
                      report.regime_invalidation_passed &&
                      report.theory_invalidation_passed && report.backend_version_replay_passed;
  if (!safety) report.verdict = "LAYER25_FAILED_DUE_TO_UNSOUNDNESS";
  else if (report.backend.available && accepted && report.deterministic_replay_passed && report.pipeline.layer24_candidate_found &&
           report.atlas_probe.status == FormalProofStatus::FormallyVerifiedNoExtraAxioms)
    report.verdict = "REAL_FORMAL_VERIFICATION_DEMONSTRATED";
  else if (report.backend.available && accepted) report.verdict = "LIMITED_FORMAL_VERIFICATION_DEMONSTRATED";
  else report.verdict = "FORMAL_BACKEND_INTEGRATED_BUT_USEFUL_PROOF_NOT_DEMONSTRATED";
  report.deterministic_digest = semantic::deterministic_id("layer25-report", report.canonical());
  return report;
}

std::string export_text(const FormalBenchmarkReport& report) {
  std::ostringstream out;
  out << "Layer 25 Real Formal Verification v1\n"
      << "Verdict: " << report.verdict << "\n"
      << "Backend: " << report.backend.backend_id << " version=" << report.backend.version
      << " toolchain=" << report.backend.toolchain << " available=" << (report.backend.available ? "true" : "false") << "\n";
  for (const auto& item : report.cases)
    out << item.id << " category=" << item.category << " status=" << to_string(item.result.certificate.status)
        << " certificate=" << item.result.certificate.id << " passed=" << (item.passed ? "true" : "false") << "\n";
  out << "Pipeline candidate=" << report.pipeline.candidate_id << " expression=" << report.pipeline.candidate_expression
      << " plan_obligations=" << report.pipeline.proof_plan_obligations << " translatable=" << report.pipeline.translatable_obligations
      << " formal_discharged=" << report.pipeline.formally_discharged << " unsupported_open=" << report.pipeline.unsupported_open
      << " final_status=" << report.pipeline.final_evidence_status << "\n"
      << "Atlas source=" << report.atlas_probe.source_label << " operators=" << report.atlas_probe.atlas_operators
      << " spaces=" << report.atlas_probe.atlas_spaces << " eligible_trusted_facts=" << report.atlas_probe.eligible_trusted_facts
      << " translated_premises=" << report.atlas_probe.translated_premises << " status=" << to_string(report.atlas_probe.status) << "\n"
      << "Coverage total=" << report.coverage.total_obligations << " translatable=" << report.coverage.translatable
      << " verified=" << report.coverage.formally_verified << " refuted=" << report.coverage.formally_refuted
      << " rejected=" << report.coverage.backend_rejected << " unsupported=" << report.coverage.unsupported_translation
      << " missing_premise=" << report.coverage.missing_premise << " unavailable=" << report.coverage.backend_unavailable
      << " theory_relative=" << report.coverage.theory_relative << " foundation=" << report.coverage.foundation_level << "\n"
      << "Firewalls sorry=" << (report.sorry_firewall_passed ? "PASS" : "FAIL")
      << " target_axiom=" << (report.target_axiom_firewall_passed ? "PASS" : "FAIL")
      << " partial_fact=" << (report.partial_fact_firewall_passed ? "PASS" : "FAIL")
      << " numerical=" << (report.numerics_firewall_passed ? "PASS" : "FAIL")
      << " relation=" << (report.relation_firewall_passed ? "PASS" : "FAIL")
      << " deterministic=" << (report.deterministic_replay_passed ? "PASS" : "FAIL")
      << " tamper=" << (report.tamper_replay_passed ? "PASS" : "FAIL")
      << " context=" << (report.context_invalidation_passed ? "PASS" : "FAIL")
      << " regime=" << (report.regime_invalidation_passed ? "PASS" : "FAIL")
      << " theory=" << (report.theory_invalidation_passed ? "PASS" : "FAIL")
      << " version=" << (report.backend_version_replay_passed ? "PASS" : "FAIL") << "\n"
      << "Digest: " << report.deterministic_digest << "\n";
  return out.str();
}

std::string export_json(const FormalBenchmarkReport& report) {
  std::ostringstream out;
  out << "{\"verdict\":\"" << json_escape(report.verdict) << "\",\"deterministic_digest\":\"" << json_escape(report.deterministic_digest)
      << "\",\"backend\":{\"id\":\"" << json_escape(report.backend.backend_id) << "\",\"version\":\"" << json_escape(report.backend.version)
      << "\",\"toolchain\":\"" << json_escape(report.backend.toolchain) << "\",\"executable\":\"" << json_escape(report.backend.executable_path)
      << "\",\"available\":" << (report.backend.available ? "true" : "false") << "},\"cases\":[";
  for (std::size_t i = 0; i < report.cases.size(); ++i) {
    if (i) out << ",";
    const auto& item = report.cases[i];
    out << "{\"id\":\"" << json_escape(item.id) << "\",\"category\":\"" << json_escape(item.category)
        << "\",\"status\":\"" << to_string(item.result.certificate.status) << "\",\"certificate_id\":\""
        << json_escape(item.result.certificate.id) << "\",\"passed\":" << (item.passed ? "true" : "false")
        << ",\"formal_source_digest\":\"" << json_escape(item.result.certificate.formal_source_digest)
        << "\",\"premises\":[";
    for (std::size_t j = 0; j < item.result.certificate.premise_ids.size(); ++j) {
      if (j) out << ",";
      out << "\"" << json_escape(item.result.certificate.premise_ids[j]) << "\"";
    }
    out << "]}";
  }
  out << "],\"pipeline\":{\"candidate_id\":\"" << json_escape(report.pipeline.candidate_id)
      << "\",\"candidate_expression\":\"" << json_escape(report.pipeline.candidate_expression)
      << "\",\"proof_plan_obligations\":" << report.pipeline.proof_plan_obligations
      << ",\"translatable\":" << report.pipeline.translatable_obligations << ",\"formally_discharged\":" << report.pipeline.formally_discharged
      << ",\"unsupported_open\":" << report.pipeline.unsupported_open << ",\"final_status\":\"" << json_escape(report.pipeline.final_evidence_status) << "\"}"
      << ",\"atlas_probe\":{\"source\":\"" << json_escape(report.atlas_probe.source_label)
      << "\",\"operators\":" << report.atlas_probe.atlas_operators << ",\"spaces\":" << report.atlas_probe.atlas_spaces
      << ",\"eligible_trusted_facts\":" << report.atlas_probe.eligible_trusted_facts << ",\"translated_premises\":" << report.atlas_probe.translated_premises
      << ",\"candidate_id\":\"" << json_escape(report.atlas_probe.candidate_id) << "\",\"status\":\"" << to_string(report.atlas_probe.status)
      << "\",\"certificate_id\":\"" << json_escape(report.atlas_probe.certificate_id) << "\"}"
      << ",\"coverage\":{\"total\":" << report.coverage.total_obligations << ",\"translatable\":" << report.coverage.translatable
      << ",\"verified\":" << report.coverage.formally_verified << ",\"refuted\":" << report.coverage.formally_refuted
      << ",\"rejected\":" << report.coverage.backend_rejected << ",\"unsupported\":" << report.coverage.unsupported_translation
      << ",\"missing_premise\":" << report.coverage.missing_premise << ",\"backend_unavailable\":" << report.coverage.backend_unavailable
      << ",\"theory_relative\":" << report.coverage.theory_relative << ",\"foundation_level\":" << report.coverage.foundation_level << "}"
      << ",\"firewalls\":{\"sorry\":" << (report.sorry_firewall_passed ? "true" : "false")
      << ",\"target_axiom\":" << (report.target_axiom_firewall_passed ? "true" : "false")
      << ",\"partial_fact\":" << (report.partial_fact_firewall_passed ? "true" : "false")
      << ",\"numerical_evidence\":" << (report.numerics_firewall_passed ? "true" : "false")
      << ",\"relation\":" << (report.relation_firewall_passed ? "true" : "false")
      << ",\"deterministic\":" << (report.deterministic_replay_passed ? "true" : "false")
      << ",\"tamper_replay\":" << (report.tamper_replay_passed ? "true" : "false")
      << ",\"context_invalidation\":" << (report.context_invalidation_passed ? "true" : "false")
      << ",\"regime_invalidation\":" << (report.regime_invalidation_passed ? "true" : "false")
      << ",\"theory_invalidation\":" << (report.theory_invalidation_passed ? "true" : "false")
      << ",\"backend_version_replay\":" << (report.backend_version_replay_passed ? "true" : "false") << "},\"source\":\""
      << json_escape("formal/lean/OpForge/Core.lean") << "\"}";
  return out.str();
}

