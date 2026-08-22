// Layer 25 formal request, certificate, and result canonicalization.

const char* to_string(FormalProofStatus value) {
  switch (value) {
    case FormalProofStatus::FormallyVerifiedNoExtraAxioms: return "FORMALLY_VERIFIED_NO_EXTRA_AXIOMS";
    case FormalProofStatus::FormallyVerifiedFromDeclaredTheoryPremises: return "FORMALLY_VERIFIED_FROM_DECLARED_THEORY_PREMISES";
    case FormalProofStatus::FormallyVerifiedFromContextAssumptions: return "FORMALLY_VERIFIED_FROM_CONTEXT_ASSUMPTIONS";
    case FormalProofStatus::FormallyVerifiedWithUnresolvedTrustedAxioms: return "FORMALLY_VERIFIED_WITH_UNRESOLVED_TRUSTED_AXIOMS";
    case FormalProofStatus::FormallyRefuted: return "FORMALLY_REFUTED";
    case FormalProofStatus::FormalTranslationUnsupported: return "FORMAL_TRANSLATION_UNSUPPORTED";
    case FormalProofStatus::FormalBackendUnavailable: return "FORMAL_BACKEND_UNAVAILABLE";
    case FormalProofStatus::FormalCheckFailed: return "FORMAL_CHECK_FAILED";
    case FormalProofStatus::FormalCounterexampleNotEstablished: return "FORMAL_COUNTEREXAMPLE_NOT_ESTABLISHED";
    case FormalProofStatus::FormalCheckTimeout: return "FORMAL_CHECK_TIMEOUT";
    case FormalProofStatus::FormalCheckResourceFailure: return "FORMAL_CHECK_RESOURCE_FAILURE";
    case FormalProofStatus::FormalTranslationError: return "FORMAL_TRANSLATION_ERROR";
    case FormalProofStatus::FormalTypecheckError: return "FORMAL_TYPECHECK_ERROR";
    case FormalProofStatus::FormalProofRejected: return "FORMAL_PROOF_REJECTED";
    case FormalProofStatus::FormalRequiresMissingPremise: return "REQUIRES_MISSING_PREMISE";
    case FormalProofStatus::FormalTargetAxiomRejected: return "TARGET_AS_AXIOM_REJECTED";
    case FormalProofStatus::Open: return "OPEN";
  }
  return "OPEN";
}

const char* to_string(FormalFragment value) {
  switch (value) {
    case FormalFragment::CompositionDefinedness: return "COMPOSITION_DEFINEDNESS";
    case FormalFragment::CompositionAssociativity: return "COMPOSITION_ASSOCIATIVITY";
    case FormalFragment::IdentityComposition: return "IDENTITY_COMPOSITION";
    case FormalFragment::CommutationConsequence: return "COMMUTATION_CONSEQUENCE";
    case FormalFragment::TwoSidedInverse: return "TWO_SIDED_INVERSE";
    case FormalFragment::FalseStatement: return "FALSE_STATEMENT";
    case FormalFragment::Refutation: return "REFUTATION";
    case FormalFragment::UnsupportedTensorProperty: return "UNSUPPORTED_TENSOR_PROPERTY";
    case FormalFragment::RelationAsEquality: return "RELATION_AS_EQUALITY";
  }
  return "UNKNOWN_FRAGMENT";
}

const char* to_string(FormalPremiseKind value) {
  switch (value) {
    case FormalPremiseKind::Foundational: return "FOUNDATIONAL";
    case FormalPremiseKind::TheoryTrustedFact: return "THEORY_TRUSTED_FACT";
    case FormalPremiseKind::ContextAssumption: return "CONTEXT_ASSUMPTION";
    case FormalPremiseKind::FormallyVerifiedLemma: return "FORMALLY_VERIFIED_LEMMA";
    case FormalPremiseKind::PartialSemanticFact: return "PARTIAL_SEMANTIC_FACT";
    case FormalPremiseKind::NumericalEvidence: return "NUMERICAL_EVIDENCE";
    case FormalPremiseKind::AnalogyRelation: return "ANALOGY_RELATION";
    case FormalPremiseKind::ApproximationRelation: return "APPROXIMATION_RELATION";
    case FormalPremiseKind::CorrespondenceRelation: return "CORRESPONDENCE_RELATION";
    case FormalPremiseKind::ReverseTypeOnly: return "REVERSE_TYPE_ONLY";
  }
  return "UNKNOWN_PREMISE";
}

std::string FormalBackendOptions::canonical() const {
  return list("formal-backend-options", {lean_executable, formal_project_root, std::to_string(max_allocations), std::to_string(timeout_ms)});
}

std::string FormalBackendDescriptor::canonical() const {
  return list("formal-backend", {backend_id, version, toolchain, executable_path, executable_digest,
                                  list("capabilities", capabilities, true), available ? "available" : "unavailable", availability_reason});
}

std::string FormalPremise::canonical() const {
  return list("formal-premise", {id, to_string(kind), semantic_equivalent_key, originating_fact_id, theory_digest, evidence_level,
                                  context_digest, regime_digest, provenance});
}

std::string FormalRequest::canonical() const {
  return list("formal-request", {obligation_id, target.canonical(), context.canonical(), regime.canonical(), theory_id, theory_version,
                                  theory_digest, structural_candidate_id, required_evidence, to_string(fragment),
                                  list("premises", canonical_values(premises, [](const auto& item) { return item.canonical(); }), true),
                                  list("rules", trusted_rule_ids, true), request_refutation ? "refutation" : "proof"});
}

void FormalCertificate::refresh_id() { id = semantic::deterministic_id("formal-certificate", canonical()); }

std::string FormalCertificate::canonical() const {
  return list("formal-certificate", {backend_id, backend_version, backend_toolchain, executable_path, executable_digest,
                                     source_theory_digest, context_digest, regime_digest, target_digest, obligation_id, theorem_name,
                                     formal_source_digest, source_generated_file_digest, list("premises", premise_ids, true),
                                     list("rules", trusted_rule_ids, true), list("closure", dependency_closure, true),
                                     list("axioms", axiom_audit, true), backend_command_identity, backend_exit_classification,
                                     checker_stdout_digest, checker_stderr_digest, semantic_input_digest, to_string(status), replay_status, provenance, unsupported_reason});
}

std::string FormalEvidenceSummary::canonical() const {
  return list("formal-evidence", {required_level, achieved_level, backend_id, certificate_id, formal_status,
                                   list("premises", premise_ids, true), unsupported_reason});
}

std::string FormalVerificationResult::canonical() const {
  return list("formal-result", {request.canonical(), backend.canonical(), certificate.canonical(), evidence.canonical(),
                                 semantic::deterministic_id("formal-stdout", checker_stdout), semantic::deterministic_id("formal-stderr", checker_stderr),
                                 std::to_string(exit_code)});
}

std::string LeanSourceCheckResult::canonical() const {
  return list("lean-source-check", {backend.canonical(), launched ? "launched" : "not-launched", std::to_string(exit_code),
                                    source_digest, generated_file_digest, backend_exit_classification,
                                    semantic::deterministic_id("lean-source-stdout", checker_stdout),
                                    semantic::deterministic_id("lean-source-stderr", checker_stderr),
                                    list("axioms", axiom_audit, true)});
}
