const char* to_string(VerificationCapability value) {
  switch (value) {
    case VerificationCapability::ExactStructuralCheck: return "EXACT_STRUCTURAL_CHECK";
    case VerificationCapability::ExactSymbolicCheck: return "EXACT_SYMBOLIC_CHECK";
    case VerificationCapability::ConstraintCheck: return "CONSTRAINT_CHECK";
    case VerificationCapability::CounterexampleSearch: return "COUNTEREXAMPLE_SEARCH";
    case VerificationCapability::NumericalSpecialCaseCheck: return "NUMERICAL_SPECIAL_CASE_CHECK";
    case VerificationCapability::NumericalStressTest: return "NUMERICAL_STRESS_TEST";
    case VerificationCapability::FormalProof: return "FORMAL_PROOF";
    case VerificationCapability::FormalRefutation: return "FORMAL_REFUTATION";
  }
  return "UNKNOWN_CAPABILITY";
}

const char* to_string(VerifierTrustClass value) {
  switch (value) {
    case VerifierTrustClass::InternalExactReplay: return "INTERNAL_EXACT_REPLAY";
    case VerifierTrustClass::ExternalFormal: return "EXTERNAL_FORMAL";
    case VerifierTrustClass::ExternalSymbolic: return "EXTERNAL_SYMBOLIC";
    case VerifierTrustClass::Numerical: return "NUMERICAL";
    case VerifierTrustClass::Heuristic: return "HEURISTIC";
  }
  return "UNKNOWN_TRUST_CLASS";
}

const char* to_string(VerificationResultKind value) {
  switch (value) {
    case VerificationResultKind::VerifiedAtDeclaredLevel: return "VERIFIED_AT_DECLARED_LEVEL";
    case VerificationResultKind::Refuted: return "REFUTED";
    case VerificationResultKind::CounterexampleFound: return "COUNTEREXAMPLE_FOUND";
    case VerificationResultKind::SupportedNotProven: return "SUPPORTED_NOT_PROVEN";
    case VerificationResultKind::Inconclusive: return "INCONCLUSIVE";
    case VerificationResultKind::Unsupported: return "UNSUPPORTED";
    case VerificationResultKind::InvalidRequest: return "INVALID_REQUEST";
    case VerificationResultKind::BackendFailure: return "BACKEND_FAILURE";
  }
  return "BACKEND_FAILURE";
}

const char* to_string(CounterexampleKind value) {
  switch (value) {
    case CounterexampleKind::None: return "NONE";
    case CounterexampleKind::Exact: return "EXACT";
    case CounterexampleKind::NumericalSuspicious: return "NUMERICAL_SUSPICIOUS";
  }
  return "NONE";
}

const char* to_string(CertificateValidity value) {
  switch (value) {
    case CertificateValidity::Unvalidated: return "UNVALIDATED";
    case CertificateValidity::Valid: return "VALID";
    case CertificateValidity::Invalidated: return "INVALIDATED";
  }
  return "UNVALIDATED";
}

const char* to_string(NoveltyStatus value) {
  switch (value) {
    case NoveltyStatus::NotChecked: return "NOT_CHECKED";
    case NoveltyStatus::KnownInAtlas: return "KNOWN_IN_ATLAS";
    case NoveltyStatus::DerivableFromAtlas: return "DERIVABLE_FROM_ATLAS";
    case NoveltyStatus::PossiblyNovel: return "POSSIBLY_NOVEL";
    case NoveltyStatus::ExternalCheckRequired: return "EXTERNAL_CHECK_REQUIRED";
    case NoveltyStatus::KnownExternally: return "KNOWN_EXTERNALLY";
  }
  return "NOT_CHECKED";
}

std::string VerifierDeclaration::canonical() const {
  return list("verifier", {backend_id, version, to_string(trust_class), list("capabilities", canonical_values(capabilities, [](auto value) { return std::string(to_string(value)); }), true), description});
}
bool VerifierDeclaration::supports(VerificationCapability capability) const {
  return std::find(capabilities.begin(), capabilities.end(), capability) != capabilities.end();
}

std::string NumericalVerificationConfig::canonical() const {
  return list("numeric_config", {operator_id, std::to_string(max_resolution), std::to_string(seed), std::to_string(tolerance),
                                  std::to_string(precision_bits), compare_to_zero ? "compare_to_zero" : "analytic_reference",
                                  sampling_domain, discretization, boundary_policy});
}

void VerificationRequest::refresh_id() { id = semantic::deterministic_id("verification_request", canonical()); }
std::string VerificationRequest::canonical() const {
  return list("verification_request", {obligation_id, target.canonical(), context.canonical(), regime.canonical(), substitutions.canonical(),
                                        proof::to_string(required_evidence), theory_id, theory_version, to_string(capability), backend_id,
                                        verifier_configuration, deterministic_configuration, numerical.canonical()});
}

std::string ExactReplayStep::canonical() const {
  return list("exact_step", {source_expression, rule_id, substitution, context_id, regime_id, resulting_expression});
}
std::string ExactCounterexample::canonical() const {
  std::vector<std::string> assignment_values;
  for (const auto& [key, value] : assignment) assignment_values.push_back(list("assignment", {key, value}));
  return list("exact_counterexample", {list("assignment", assignment_values, false), evaluated_claim, context_id, regime_id, replay});
}

void VerificationCertificate::refresh_id() { id = semantic::deterministic_id("verification_certificate", canonical()); }
std::string VerificationCertificate::canonical() const {
  return list("verification_certificate", {obligation_id, backend_id, verifier_version, to_string(capability), to_string(trust_class),
                                            theory_id, theory_version, context_digest, regime_digest, deterministic_input_digest,
                                            to_string(result), proof::to_string(evidence_level), to_string(counterexample_kind), payload,
                                            replay_data, creation_metadata,
                                            list("steps", canonical_values(replay_steps, [](const auto& item) { return item.canonical(); }), false),
                                            list("counterexamples", canonical_values(counterexamples, [](const auto& item) { return item.canonical(); }), false)});
}

std::string VerificationPolicy::canonical() const {
  return list("verification_policy", {run_exact ? "exact" : "no_exact", run_falsification_first ? "falsification_first" : "verification_first",
                                      run_numerical ? "numeric" : "no_numeric", std::to_string(max_exact_rewrite_steps),
                                      numerical_obligation_id, numerical.canonical()});
}

std::string VerificationOutcome::canonical() const {
  return list("verification_outcome", {request.canonical(), certificate.canonical(), semantic::to_string(mapped_status), mapping_reason});
}

std::string VerificationAccounting::canonical() const {
  return list("verification_accounting", {std::to_string(obligations_processed), std::to_string(verifier_calls), std::to_string(exact_checks),
                                           std::to_string(numerical_runs), std::to_string(certificates), std::to_string(replay_attempts),
                                           std::to_string(replay_failures), std::to_string(discharged_at_required_level), std::to_string(open),
                                           std::to_string(blocked_unknown), std::to_string(unsupported), std::to_string(refuted),
                                           std::to_string(contradicted), std::to_string(cyclic), std::to_string(numerically_supported)});
}
bool VerificationAccounting::consistent() const {
  return verifier_calls == exact_checks + numerical_runs && certificates <= verifier_calls;
}

std::string FormalEvidenceSummary::canonical() const {
  return list("formal_evidence_summary", {required_level, achieved_level, backend_id, certificate_id, formal_status,
                                           list("premises", premise_ids, true), unsupported_reason});
}

void ResultBundle::refresh_id() { id = semantic::deterministic_id("result_bundle", canonical()); }
std::string ResultBundle::canonical() const {
  return list("result_bundle", {source_id, original_problem, target.canonical(), structural_candidate_id, search_scope.canonical(),
                                 proof_plan.canonical(), list("certificates", canonical_values(certificates, [](const auto& item) { return item.canonical(); }), false),
                                 list("counterexamples", canonical_values(counterexamples, [](const auto& item) { return item.canonical(); }), false),
                                 list("numerical", canonical_values(numerical_evidence, [](const auto& item) { return item.canonical(); }), false),
                                 list("formal", canonical_values(formal_evidence, [](const auto& item) { return item.canonical(); }), false),
                                 list("unresolved", canonical_values(unresolved_obligations, [](const auto& item) { return item.canonical(); }), false),
                                 epistemic_status, formal_status, to_string(novelty), theory_id, theory_version, deterministic_metadata});
}

std::string VerificationReport::canonical() const {
  return list("verification_report", {plan.canonical(), list("outcomes", canonical_values(outcomes, [](const auto& item) { return item.canonical(); }), false),
                                       accounting.canonical()});
}

std::vector<VerifierDeclaration> VerificationOrchestrator::declarations() const {
  return {
      {"internal.exact.v1", "layer19-v1", VerifierTrustClass::InternalExactReplay,
       {VerificationCapability::ExactStructuralCheck, VerificationCapability::ExactSymbolicCheck,
        VerificationCapability::ConstraintCheck, VerificationCapability::CounterexampleSearch},
       "bounded exact type/definedness and trusted rewrite replay; not a universal CAS"},
      {"layer19.numeric.v1", "layer19-v1", VerifierTrustClass::Numerical,
       {VerificationCapability::NumericalSpecialCaseCheck, VerificationCapability::NumericalStressTest,
        VerificationCapability::CounterexampleSearch},
       "deterministic post-search numerical support and suspicious-counterexample candidate generation"}};
}

VerificationCertificate VerificationOrchestrator::verify(const VerificationRequest& request, const Theory& theory,
                                                         std::size_t max_steps) const {
  auto certificate = base_certificate(request, theory);
  if (request.theory_version.empty() || request.theory_version != theory.version ||
      (!request.theory_id.empty() && request.theory_id != theory.id)) {
    certificate.result = VerificationResultKind::InvalidRequest;
    certificate.payload = "request Theory identity/version does not match supplied Theory";
    finish_certificate(certificate);
    return certificate;
  }
  const auto declarations_value = declarations();
  const auto found = std::find_if(declarations_value.begin(), declarations_value.end(),
                                  [&](const auto& declaration) { return declaration.backend_id == request.backend_id; });
  if (found == declarations_value.end() || !found->supports(request.capability)) {
    certificate.result = VerificationResultKind::InvalidRequest;
    certificate.payload = "requested capability is not declared by the selected backend";
    finish_certificate(certificate);
    return certificate;
  }
  if (request.capability == VerificationCapability::FormalProof || request.capability == VerificationCapability::FormalRefutation) {
    certificate.result = VerificationResultKind::Unsupported;
    certificate.payload = "FORMAL VERIFICATION BACKEND: NOT YET IMPLEMENTED";
    finish_certificate(certificate);
    return certificate;
  }
  if (request.backend_id == "layer19.numeric.v1") return verify_numeric(request, theory);
  return verify_exact(request, theory, max_steps);
}

CertificateReplayResult VerificationOrchestrator::replay_certificate(const VerificationCertificate& certificate,
                                                                      const VerificationRequest& request,
                                                                      const Theory& theory) const {
  CertificateReplayResult result;
  if (certificate.theory_id != theory.id || certificate.theory_version != theory.version ||
      certificate.obligation_id != request.obligation_id) {
    result.reason = "certificate Theory or obligation identity changed";
    result.replayed = certificate;
    result.replayed.validity = CertificateValidity::Invalidated;
    result.replayed.invalid_reason = result.reason;
    result.replayed.refresh_id();
    return result;
  }
  result.replayed = verify(request, theory);
  result.valid = result.replayed.result == certificate.result && result.replayed.payload == certificate.payload &&
                 result.replayed.replay_data == certificate.replay_data &&
                 result.replayed.deterministic_input_digest == certificate.deterministic_input_digest;
  result.replayed.validity = result.valid ? CertificateValidity::Valid : CertificateValidity::Invalidated;
  if (!result.valid) {
    result.reason = "replayed certificate result or deterministic payload changed";
    result.replayed.invalid_reason = result.reason;
  } else {
    result.reason = "certificate replay matched Theory, context, regime, and deterministic payload";
  }
  result.replayed.refresh_id();
  return result;
}

VerificationReport VerificationOrchestrator::verify_plan(const proof::ProofPlan& input_plan, const Theory& theory,
                                                         const Context& context, VerificationPolicy policy) const {
  const auto started = std::chrono::steady_clock::now();
  VerificationReport report;
  report.plan = input_plan;
  std::vector<ProofObligation> obligations = input_plan.obligations;
  std::sort(obligations.begin(), obligations.end(), [](const auto& left, const auto& right) { return left.id < right.id; });
  for (const auto& obligation : obligations) {
    ++report.accounting.obligations_processed;
    VerificationCapability capability = VerificationCapability::ExactSymbolicCheck;
    if (obligation.target.kind == JudgmentKind::Definedness) capability = VerificationCapability::ExactStructuralCheck;
    else if (obligation.target.relation_name == "validity_regime") capability = VerificationCapability::ConstraintCheck;
    if (!policy.run_exact) continue;
    auto request = request_for(obligation, input_plan, theory, context, capability);
    request.required_evidence = input_plan.required_evidence;
    const auto certificate = verify(request, theory, policy.max_exact_rewrite_steps);
    VerificationOutcome outcome;
    outcome.request = request;
    outcome.certificate = certificate;
    outcome.mapped_status = map_status(certificate, obligation);
    outcome.mapping_reason = certificate.result == VerificationResultKind::VerifiedAtDeclaredLevel
                                ? "exact certificate is applied only if its declared evidence satisfies the obligation requirement"
                                : certificate.payload;
    report.outcomes.push_back(outcome);
    ++report.accounting.verifier_calls;
    if (is_exact_capability(capability)) ++report.accounting.exact_checks;
    if (certificate.result != VerificationResultKind::InvalidRequest && certificate.result != VerificationResultKind::BackendFailure)
      ++report.accounting.certificates;
    attach_certificate(report.plan, certificate);
    set_obligation_status(report.plan, report.outcomes.back());
  }
  if (policy.run_numerical) {
    SemanticId selected = policy.numerical_obligation_id;
    if (selected.empty() && !input_plan.root_obligation_ids.empty()) selected = input_plan.root_obligation_ids.front();
    const auto found = std::find_if(obligations.begin(), obligations.end(), [&](const auto& item) { return item.id == selected; });
    if (found != obligations.end()) {
      auto request = request_for(*found, input_plan, theory, context, VerificationCapability::NumericalStressTest);
      request.backend_id = "layer19.numeric.v1";
      request.numerical = policy.numerical;
      request.required_evidence = input_plan.required_evidence;
      request.refresh_id();
      const auto certificate = verify(request, theory, policy.max_exact_rewrite_steps);
      VerificationOutcome outcome;
      outcome.request = request;
      outcome.certificate = certificate;
      outcome.mapped_status = map_status(certificate, *found);
      outcome.mapping_reason = certificate.result == VerificationResultKind::SupportedNotProven
                                  ? "numerical evidence is retained as NUMERICALLY_SUPPORTED and cannot discharge symbolic/formal proof"
                                  : certificate.payload;
      report.outcomes.push_back(outcome);
      ++report.accounting.verifier_calls;
      ++report.accounting.numerical_runs;
      if (certificate.result != VerificationResultKind::InvalidRequest && certificate.result != VerificationResultKind::BackendFailure)
        ++report.accounting.certificates;
      attach_certificate(report.plan, certificate);
      set_obligation_status(report.plan, report.outcomes.back());
    }
  }
  recompute_plan(report.plan);
  report.accounting.discharged_at_required_level = report.plan.accounting.automatically_discharged;
  report.accounting.open = report.plan.accounting.open;
  report.accounting.blocked_unknown = report.plan.accounting.unknown;
  report.accounting.unsupported = report.plan.accounting.unsupported;
  report.accounting.refuted = report.plan.accounting.falsified;
  report.accounting.contradicted = report.plan.accounting.contradicted;
  report.accounting.cyclic = report.plan.accounting.cyclic;
  report.accounting.numerically_supported = report.plan.accounting.numerically_supported;
  report.accounting.runtime_ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
  report.deterministic_digest = semantic::deterministic_id("layer19_report_digest", report.canonical());
  return report;
}

ResultBundle VerificationOrchestrator::make_result_bundle(const VerificationReport& report, const Theory& theory,
                                                           std::string source_id, std::string original_problem) const {
  ResultBundle bundle;
  bundle.source_id = std::move(source_id);
  bundle.original_problem = std::move(original_problem);
  bundle.target = report.plan.target;
  bundle.structural_candidate_id = report.plan.structural_candidate_id;
  bundle.search_scope = report.plan.scope;
  bundle.proof_plan = report.plan;
  bundle.theory_id = theory.id;
  bundle.theory_version = theory.version;
  for (const auto& outcome : report.outcomes) {
    bundle.certificates.push_back(outcome.certificate);
    if (outcome.certificate.counterexample_kind == CounterexampleKind::Exact)
      bundle.counterexamples.insert(bundle.counterexamples.end(), outcome.certificate.counterexamples.begin(), outcome.certificate.counterexamples.end());
    if (outcome.certificate.evidence_level == proof::EvidenceLevel::NumericalSupportOnly)
      bundle.numerical_evidence.push_back(outcome.certificate);
  }
  bundle.unresolved_obligations = report.plan.obligations;
  bundle.unresolved_obligations.erase(std::remove_if(bundle.unresolved_obligations.begin(), bundle.unresolved_obligations.end(),
                                                     [](const auto& item) { return terminal_status(item.status); }),
                                      bundle.unresolved_obligations.end());
  if (report.plan.status == proof::ProofPlanStatus::Falsified) bundle.epistemic_status = "FALSIFIED";
  else if (report.plan.status == proof::ProofPlanStatus::CompleteAtRequiredLevel &&
           std::any_of(report.outcomes.begin(), report.outcomes.end(), [](const auto& item) {
             return item.certificate.evidence_level == proof::EvidenceLevel::Formal &&
                    item.certificate.result == VerificationResultKind::VerifiedAtDeclaredLevel;
           }))
    bundle.epistemic_status = "FORMALLY_VERIFIED";
  else if (std::any_of(report.outcomes.begin(), report.outcomes.end(), [](const auto& item) {
             return item.certificate.result == VerificationResultKind::SupportedNotProven;
           }))
    bundle.epistemic_status = "NUMERICALLY_SUPPORTED";
  else if (report.plan.status == proof::ProofPlanStatus::CompleteAtRequiredLevel &&
           std::any_of(report.outcomes.begin(), report.outcomes.end(), [](const auto& item) {
             return item.certificate.result == VerificationResultKind::VerifiedAtDeclaredLevel;
           }))
    bundle.epistemic_status = "EXACT_INTERNAL_VERIFICATION";
  else if (report.plan.status == proof::ProofPlanStatus::BlockedUnknown)
    bundle.epistemic_status = "INCONCLUSIVE";
  bundle.refresh_id();
  return bundle;
}

ResultBundle VerificationOrchestrator::attach_formal_evidence(const ResultBundle& input,
                                                               const std::vector<FormalEvidenceSummary>& evidence) const {
  auto bundle = input;
  bundle.formal_evidence.insert(bundle.formal_evidence.end(), evidence.begin(), evidence.end());
  if (bundle.formal_evidence.empty()) {
    bundle.formal_status = "NOT_REQUESTED";
  } else if (std::all_of(bundle.formal_evidence.begin(), bundle.formal_evidence.end(), [](const auto& item) {
               return item.formal_status == "FORMALLY_VERIFIED_NO_EXTRA_AXIOMS" ||
                      item.formal_status == "FORMALLY_VERIFIED_FROM_DECLARED_THEORY_PREMISES" ||
                      item.formal_status == "FORMALLY_VERIFIED_FROM_CONTEXT_ASSUMPTIONS" ||
                      item.formal_status == "FORMALLY_VERIFIED_WITH_UNRESOLVED_TRUSTED_AXIOMS";
             })) {
    bundle.formal_status = "FORMAL_OBLIGATIONS_DISCHARGED";
  } else {
    bundle.formal_status = "FORMAL_OBLIGATIONS_OPEN";
  }
  bundle.refresh_id();
  return bundle;
}

