Layer19BenchmarkReport run_layer19_benchmarks() {
  Layer19BenchmarkReport report;
  const auto orchestrator = VerificationOrchestrator{};
  const auto context = fixture_context();
  const auto [rewrite_theory, rewrite_target] = rewrite_fixture();
  auto rewrite_plan = single_obligation_plan(rewrite_target, rewrite_theory, context, proof::EvidenceLevel::Symbolic);
  report.outcomes.push_back(make_outcome("exact-trusted-rewrite", "exact_internal_rewrite", orchestrator.verify_plan(rewrite_plan, rewrite_theory, context)));

  auto typed_theory = fixture_theory();
  const auto typed_target = definedness(context, Expression::composition(Expression::operator_reference("op.divergence"),
                                                                           Expression::operator_reference("op.gradient")));
  auto typed_plan = single_obligation_plan(typed_target, typed_theory, context, proof::EvidenceLevel::Structural);
  report.outcomes.push_back(make_outcome("exact-typing-definedness", "exact_type_definedness", orchestrator.verify_plan(typed_plan, typed_theory, context)));

  const auto unknown_target = definedness(context, Expression::literal("unknown", semantic::TypeRef::unknown()));
  auto unknown_plan = single_obligation_plan(unknown_target, typed_theory, context, proof::EvidenceLevel::Structural);
  report.outcomes.push_back(make_outcome("unknown-definedness", "unknown_is_inconclusive", orchestrator.verify_plan(unknown_plan, typed_theory, context)));

  auto unsupported_target = equality(context, Expression::operator_reference("op.A"), Expression::operator_reference("op.B"));
  unsupported_target.kind = JudgmentKind::Approximation;
  unsupported_target.refresh_id();
  auto unsupported_plan = single_obligation_plan(unsupported_target, typed_theory, context, proof::EvidenceLevel::Symbolic);
  report.outcomes.push_back(make_outcome("unsupported-exact-claim", "unsupported_not_false", orchestrator.verify_plan(unsupported_plan, typed_theory, context)));

  auto numeric_target = equality(context, Expression::operator_reference("op.laplacian"), Expression::operator_reference("op.laplacian"));
  auto numeric_plan = single_obligation_plan(numeric_target, typed_theory, context, proof::EvidenceLevel::Formal);
  VerificationPolicy numeric_policy;
  numeric_policy.run_numerical = true;
  numeric_policy.numerical.operator_id = "op.laplacian";
  numeric_policy.numerical.max_resolution = 16;
  numeric_policy.numerical.tolerance = 0.2;
  numeric_policy.numerical.seed = 19;
  report.outcomes.push_back(make_outcome("numeric-support-formal-open", "numeric_support_not_formal", orchestrator.verify_plan(numeric_plan, typed_theory, context, numeric_policy)));

  auto exact_counterexample_target = equality(context, Expression::literal("1", semantic::TypeRef::named("Scalar")),
                                              Expression::literal("2", semantic::TypeRef::named("Scalar")));
  auto exact_counterexample_plan = single_obligation_plan(exact_counterexample_target, typed_theory, context, proof::EvidenceLevel::Structural);
  report.outcomes.push_back(make_outcome("exact-counterexample", "exact_refutation", orchestrator.verify_plan(exact_counterexample_plan, typed_theory, context)));

  auto suspicious_plan = single_obligation_plan(numeric_target, typed_theory, context, proof::EvidenceLevel::Formal);
  VerificationPolicy suspicious_policy;
  suspicious_policy.run_exact = false;
  suspicious_policy.run_numerical = true;
  suspicious_policy.numerical.operator_id = "op.laplacian";
  suspicious_policy.numerical.max_resolution = 16;
  suspicious_policy.numerical.tolerance = 1e-12;
  suspicious_policy.numerical.compare_to_zero = true;
  report.outcomes.push_back(make_outcome("numeric-suspicious-counterexample", "numeric_candidate_not_refutation", orchestrator.verify_plan(suspicious_plan, typed_theory, context, suspicious_policy)));

  const auto layer17 = reasoning::run_layer17_benchmarks();
  const auto composition_case = reasoning::layer17_positive_cases()[0];
  std::vector<proof::ProofRule> proof_rules;
  for (const auto& rule : composition_case.problem.rules)
    proof_rules.push_back(proof::proof_rule_from_goal_rule(rule, true, proof::ProofRuleKind::StructuralLineage));
  const auto layer18_plan = proof::ProofPlanner{}.plan(layer17.positive[0].result, 0, composition_case.problem.theory,
                                                       composition_case.problem.context, proof_rules);
  const auto real_report = orchestrator.verify_plan(layer18_plan, composition_case.problem.theory, composition_case.problem.context);
  report.real_pipeline = orchestrator.make_result_bundle(real_report, composition_case.problem.theory,
                                                         "layer17-to-layer19-composition", "Layer17 structural composition candidate");
  report.outcomes.push_back(make_outcome("real-layer17-layer18-layer19", "real_pipeline", real_report));

  auto discovery_candidate = reasoning::SolutionCandidate{};
  discovery_candidate.target = definedness(context, Expression::operator_reference("op.A"));
  discovery_candidate.context_id = context.id;
  discovery_candidate.regime = context.active_regime;
  discovery_candidate.scope = composition_case.problem.scope;
  discovery_candidate.status = EpistemicStatus::StructuralCandidate;
  discovery_candidate.complete = true;
  discovery_candidate.forward_lineage = {"fixture.open-discovery.forward"};
  discovery_candidate.refresh_id();
  const auto discovery_plan = proof::ProofPlanner{}.plan(discovery_candidate, typed_theory, context);
  const auto discovery_report = orchestrator.verify_plan(discovery_plan, typed_theory, context);
  report.discovery_fixture = orchestrator.make_result_bundle(discovery_report, typed_theory,
                                                             "controlled-open-discovery-fixture", "fixture only; not found by open discovery");
  report.outcomes.push_back(make_outcome("open-discovery-structural-fixture", "fixture_not_new_theorem", discovery_report));

  const auto before_goal = reasoning::export_json(reasoning::run_layer17_benchmarks());
  const auto before_quotient = search::run_finite_reference_benchmark().exhaustive.canonical();
  const auto before_open = open_discovery_snapshot();
  const auto firewall_request = request_for(report.real_pipeline.proof_plan.obligations.front(), report.real_pipeline.proof_plan,
                                            composition_case.problem.theory, composition_case.problem.context,
                                            VerificationCapability::NumericalStressTest);
  auto firewall_numeric_request = firewall_request;
  firewall_numeric_request.backend_id = "layer19.numeric.v1";
  firewall_numeric_request.numerical.operator_id = "op.laplacian";
  firewall_numeric_request.numerical.max_resolution = 8;
  firewall_numeric_request.numerical.tolerance = 0.2;
  firewall_numeric_request.refresh_id();
  (void)orchestrator.verify(firewall_numeric_request, composition_case.problem.theory);
  const auto after_goal = reasoning::export_json(reasoning::run_layer17_benchmarks());
  const auto after_quotient = search::run_finite_reference_benchmark().exhaustive.canonical();
  const auto after_open = open_discovery_snapshot();
  report.numerics_firewall_passed = before_goal == after_goal && before_quotient == after_quotient && before_open == after_open;
  report.discovery_numerical_experiments = 0;
  report.verification_numerical_experiments = 1;
  for (const auto& item : report.outcomes) report.verification_numerical_experiments += item.report.accounting.numerical_runs;

  std::vector<std::string> digests;
  for (const auto& item : report.outcomes) digests.push_back(item.report.canonical());
  digests.push_back(report.real_pipeline.canonical());
  digests.push_back(report.discovery_fixture.canonical());
  digests.push_back(report.numerics_firewall_passed ? "firewall-pass" : "firewall-fail");
  digests.push_back(std::to_string(report.discovery_numerical_experiments));
  digests.push_back(std::to_string(report.verification_numerical_experiments));
  report.deterministic_digest = semantic::deterministic_id("layer19_benchmark_digest", list("benchmarks", digests));
  return report;
}

std::string export_text(const VerificationCertificate& certificate) {
  std::ostringstream out;
  out << "Certificate ID: " << certificate.id << "\n"
      << "Obligation: " << certificate.obligation_id << "\n"
      << "Backend: " << certificate.backend_id << " version=" << certificate.verifier_version << "\n"
      << "Capability: " << to_string(certificate.capability) << " trust=" << to_string(certificate.trust_class) << "\n"
      << "Result: " << to_string(certificate.result) << " evidence=" << proof::to_string(certificate.evidence_level) << "\n"
      << "Counterexample: " << to_string(certificate.counterexample_kind) << " validity=" << to_string(certificate.validity) << "\n"
      << "Payload: " << certificate.payload << "\n"
      << "Replay steps: " << certificate.replay_steps.size() << "\n";
  return out.str();
}

std::string export_json(const VerificationCertificate& certificate) {
  std::ostringstream out;
  out << "{\"id\":\"" << json_escape(certificate.id) << "\",\"obligation_id\":\"" << json_escape(certificate.obligation_id)
      << "\",\"backend\":\"" << json_escape(certificate.backend_id) << "\",\"capability\":\"" << to_string(certificate.capability)
      << "\",\"trust_class\":\"" << to_string(certificate.trust_class) << "\",\"result\":\"" << to_string(certificate.result)
      << "\",\"evidence_level\":\"" << proof::to_string(certificate.evidence_level) << "\",\"counterexample\":\""
      << to_string(certificate.counterexample_kind) << "\",\"payload\":\"" << json_escape(certificate.payload)
      << "\",\"replay_data\":\"" << json_escape(certificate.replay_data) << "\"}";
  return out.str();
}

std::string export_text(const VerificationReport& report) {
  std::ostringstream out;
  out << "Plan status: " << proof::to_string(report.plan.status) << "\n"
      << "Plan reason: " << report.plan.status_reason << "\n"
      << "Verification accounting obligations/calls/exact/numeric/certificates: "
      << report.accounting.obligations_processed << "/" << report.accounting.verifier_calls << "/"
      << report.accounting.exact_checks << "/" << report.accounting.numerical_runs << "/" << report.accounting.certificates << "\n"
      << "Required-level/open/unknown/unsupported/refuted/contradicted/cyclic/numeric: "
      << report.accounting.discharged_at_required_level << "/" << report.accounting.open << "/"
      << report.accounting.blocked_unknown << "/" << report.accounting.unsupported << "/" << report.accounting.refuted << "/"
      << report.accounting.contradicted << "/" << report.accounting.cyclic << "/" << report.accounting.numerically_supported << "\n"
      << "Certificates: " << report.plan.certificates.size() << "\n";
  for (const auto& outcome : report.outcomes)
    out << "Outcome " << outcome.request.obligation_id << " " << to_string(outcome.certificate.result)
        << " mapped=" << semantic::to_string(outcome.mapped_status) << " reason=" << outcome.mapping_reason << "\n";
  return out.str();
}

std::string export_json(const VerificationReport& report) {
  std::ostringstream out;
  out << "{\"plan_id\":\"" << json_escape(report.plan.id) << "\",\"plan_status\":\"" << proof::to_string(report.plan.status)
      << "\",\"digest\":\"" << json_escape(report.deterministic_digest) << "\",\"obligations\":"
      << report.accounting.obligations_processed << ",\"calls\":" << report.accounting.verifier_calls
      << ",\"exact_checks\":" << report.accounting.exact_checks << ",\"numerical_runs\":" << report.accounting.numerical_runs
      << ",\"certificates\":" << report.accounting.certificates << ",\"open\":" << report.accounting.open
      << ",\"unknown\":" << report.accounting.blocked_unknown << ",\"unsupported\":" << report.accounting.unsupported
      << ",\"refuted\":" << report.accounting.refuted << ",\"numeric\":" << report.accounting.numerically_supported << "}";
  return out.str();
}

std::string export_text(const ResultBundle& bundle) {
  std::ostringstream out;
  out << "ResultBundle ID: " << bundle.id << "\n"
      << "Source: " << bundle.source_id << "\n"
      << "Epistemic status: " << bundle.epistemic_status << "\n"
      << "Novelty status: " << to_string(bundle.novelty) << "\n"
      << "Theory: " << bundle.theory_id << " version=" << bundle.theory_version << "\n"
      << "Proof plan: " << bundle.proof_plan.id << " status=" << proof::to_string(bundle.proof_plan.status) << "\n"
      << "Certificates: " << bundle.certificates.size() << " counterexamples=" << bundle.counterexamples.size()
      << " numerical_evidence=" << bundle.numerical_evidence.size() << " unresolved=" << bundle.unresolved_obligations.size() << "\n";
  return out.str();
}

std::string export_json(const ResultBundle& bundle) {
  std::ostringstream out;
  out << "{\"id\":\"" << json_escape(bundle.id) << "\",\"source\":\"" << json_escape(bundle.source_id)
      << "\",\"epistemic_status\":\"" << json_escape(bundle.epistemic_status) << "\",\"novelty\":\""
      << to_string(bundle.novelty) << "\",\"proof_plan_id\":\"" << json_escape(bundle.proof_plan.id)
      << "\",\"certificates\":" << bundle.certificates.size() << ",\"counterexamples\":" << bundle.counterexamples.size()
      << ",\"numerical_evidence\":" << bundle.numerical_evidence.size() << ",\"unresolved\":" << bundle.unresolved_obligations.size() << "}";
  return out.str();
}

std::string export_text(const Layer19BenchmarkReport& report) {
  std::ostringstream out;
  out << "Layer 19 verification benchmarks:\n";
  for (const auto& item : report.outcomes)
    out << item.id << " category=" << item.category << "\n" << export_text(item.report);
  out << "Real pipeline:\n" << export_text(report.real_pipeline)
      << "Discovery fixture:\n" << export_text(report.discovery_fixture)
      << "Formal backend: " << report.formal_backend_status << "\n"
      << "Discovery numerical experiments: " << report.discovery_numerical_experiments << "\n"
      << "Verification numerical experiments: " << report.verification_numerical_experiments << "\n"
      << "Numerics firewall: " << (report.numerics_firewall_passed ? "PASS" : "FAIL") << "\n"
      << "Deterministic digest: " << report.deterministic_digest << "\n";
  return out.str();
}

std::string export_json(const Layer19BenchmarkReport& report) {
  std::ostringstream out;
  out << "{\"formal_backend_status\":\"" << json_escape(report.formal_backend_status)
      << "\",\"numerics_firewall_passed\":" << (report.numerics_firewall_passed ? "true" : "false")
      << ",\"discovery_numerical_experiments\":" << report.discovery_numerical_experiments
      << ",\"verification_numerical_experiments\":" << report.verification_numerical_experiments
      << ",\"digest\":\"" << json_escape(report.deterministic_digest) << "\",\"cases\":[";
  for (std::size_t index = 0; index < report.outcomes.size(); ++index) {
    if (index != 0) out << ",";
    out << "{\"id\":\"" << json_escape(report.outcomes[index].id) << "\",\"category\":\""
        << json_escape(report.outcomes[index].category) << "\",\"report\":" << export_json(report.outcomes[index].report) << "}";
  }
  out << "],\"real_pipeline\":" << export_json(report.real_pipeline)
      << ",\"discovery_fixture\":" << export_json(report.discovery_fixture) << "}";
  return out.str();
}


