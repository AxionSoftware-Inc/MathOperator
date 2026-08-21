using semantic::Constraint;
using semantic::Context;
using semantic::EpistemicStatus;
using semantic::Expression;
using semantic::ExpressionPtr;
using semantic::Judgment;
using semantic::JudgmentKind;
using semantic::ProofObligation;
using semantic::ProofObligationStatus;
using semantic::SemanticId;
using semantic::Theory;
using semantic::TypeCheckStatus;

std::string token(const std::string& value) {
  return std::to_string(value.size()) + ":" + value;
}

std::string list(const std::string& tag, std::vector<std::string> values, bool sort_values = false) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << "[";
  for (const auto& value : values) out << token(value);
  out << "]";
  return out.str();
}

template <typename T, typename F>
std::vector<std::string> canonical_values(const std::vector<T>& values, F function, bool sort_values = true) {
  std::vector<std::string> result;
  result.reserve(values.size());
  for (const auto& value : values) result.push_back(function(value));
  if (sort_values) std::sort(result.begin(), result.end());
  return result;
}

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const char character : value) {
    switch (character) {
      case '"': out << "\\\""; break;
      case '\\': out << "\\\\"; break;
      case '\n': out << "\\n"; break;
      case '\r': out << "\\r"; break;
      case '\t': out << "\\t"; break;
      default: out << character; break;
    }
  }
  return out.str();
}

bool evidence_satisfies(proof::EvidenceLevel required, proof::EvidenceLevel available) {
  switch (required) {
    case proof::EvidenceLevel::Structural:
      return available == proof::EvidenceLevel::Structural || available == proof::EvidenceLevel::TrustedFact ||
             available == proof::EvidenceLevel::Symbolic || available == proof::EvidenceLevel::Formal;
    case proof::EvidenceLevel::TrustedFact:
      return available == proof::EvidenceLevel::TrustedFact || available == proof::EvidenceLevel::Symbolic ||
             available == proof::EvidenceLevel::Formal;
    case proof::EvidenceLevel::Symbolic:
      return available == proof::EvidenceLevel::Symbolic || available == proof::EvidenceLevel::Formal;
    case proof::EvidenceLevel::Formal: return available == proof::EvidenceLevel::Formal;
    case proof::EvidenceLevel::NumericalSupportOnly:
      return available == proof::EvidenceLevel::NumericalSupportOnly;
  }
  return false;
}

int evidence_rank(proof::EvidenceLevel level) {
  switch (level) {
    case proof::EvidenceLevel::Structural: return 1;
    case proof::EvidenceLevel::TrustedFact: return 2;
    case proof::EvidenceLevel::Symbolic: return 3;
    case proof::EvidenceLevel::Formal: return 4;
    case proof::EvidenceLevel::NumericalSupportOnly: return 0;
  }
  return 0;
}

bool terminal_status(ProofObligationStatus status) {
  return status == ProofObligationStatus::DischargedTrustedFact ||
         status == ProofObligationStatus::DischargedStructuralDerivation ||
         status == ProofObligationStatus::DischargedSymbolicCertificate ||
         status == ProofObligationStatus::DischargedFormalCertificate;
}

proof::EvidenceLevel evidence_for_status(ProofObligationStatus status) {
  switch (status) {
    case ProofObligationStatus::DischargedTrustedFact: return proof::EvidenceLevel::TrustedFact;
    case ProofObligationStatus::DischargedStructuralDerivation: return proof::EvidenceLevel::Structural;
    case ProofObligationStatus::DischargedSymbolicCertificate: return proof::EvidenceLevel::Symbolic;
    case ProofObligationStatus::DischargedFormalCertificate: return proof::EvidenceLevel::Formal;
    case ProofObligationStatus::NumericallySupported: return proof::EvidenceLevel::NumericalSupportOnly;
    default: return proof::EvidenceLevel::Structural;
  }
}

ProofObligationStatus status_for_level(proof::EvidenceLevel level) {
  switch (level) {
    case proof::EvidenceLevel::Structural: return ProofObligationStatus::DischargedStructuralDerivation;
    case proof::EvidenceLevel::TrustedFact: return ProofObligationStatus::DischargedTrustedFact;
    case proof::EvidenceLevel::Symbolic: return ProofObligationStatus::DischargedSymbolicCertificate;
    case proof::EvidenceLevel::Formal: return ProofObligationStatus::DischargedFormalCertificate;
    case proof::EvidenceLevel::NumericalSupportOnly: return ProofObligationStatus::NumericallySupported;
  }
  return ProofObligationStatus::Unresolved;
}

bool is_exact_capability(VerificationCapability capability) {
  return capability == VerificationCapability::ExactStructuralCheck ||
         capability == VerificationCapability::ExactSymbolicCheck ||
         capability == VerificationCapability::ConstraintCheck ||
         capability == VerificationCapability::CounterexampleSearch;
}

proof::EvidenceLevel evidence_for_capability(VerificationCapability capability) {
  if (capability == VerificationCapability::ExactSymbolicCheck)
    return proof::EvidenceLevel::Symbolic;
  if (capability == VerificationCapability::NumericalSpecialCaseCheck ||
      capability == VerificationCapability::NumericalStressTest)
    return proof::EvidenceLevel::NumericalSupportOnly;
  return proof::EvidenceLevel::Structural;
}

bool has_exact_structure(const ExpressionPtr& expression) {
  if (!expression) return false;
  for (const auto& child : expression->children)
    if (!has_exact_structure(child)) return false;
  return true;
}

std::optional<std::pair<long long, long long>> exact_rational(const std::string& text) {
  const auto slash = text.find('/');
  try {
    if (slash == std::string::npos) return std::make_pair(std::stoll(text), 1LL);
    const auto numerator = std::stoll(text.substr(0, slash));
    const auto denominator = std::stoll(text.substr(slash + 1));
    if (denominator == 0) return std::nullopt;
    const auto divisor = std::gcd(numerator < 0 ? -numerator : numerator,
                                  denominator < 0 ? -denominator : denominator);
    const auto sign = denominator < 0 ? -1LL : 1LL;
    return std::make_pair(sign * numerator / (divisor == 0 ? 1 : divisor),
                          sign * denominator / (divisor == 0 ? 1 : divisor));
  } catch (...) {
    return std::nullopt;
  }
}

bool exact_literal_equal(const ExpressionPtr& left, const ExpressionPtr& right, bool* comparable) {
  *comparable = false;
  if (!left || !right || left->kind != semantic::ExpressionKind::Literal ||
      right->kind != semantic::ExpressionKind::Literal)
    return false;
  if (left->declared_type != right->declared_type) return false;
  const auto left_value = exact_rational(left->literal_value);
  const auto right_value = exact_rational(right->literal_value);
  if (!left_value || !right_value) return false;
  *comparable = true;
  return left_value == right_value;
}

struct RewriteTemplate {
  SemanticId id;
  ExpressionPtr lhs;
  ExpressionPtr rhs;
  semantic::RewriteDirection direction{semantic::RewriteDirection::None};
  Context context;
  semantic::ValidityRegime regime;
};

struct RewriteCandidate {
  ExpressionPtr expression;
  ExactReplayStep step;
};

std::vector<RewriteTemplate> trusted_rewrites(const Theory& theory, const VerificationRequest& request) {
  std::vector<RewriteTemplate> result;
  const auto append = [&](const SemanticId& id, const Judgment& judgment, semantic::RewriteDirection direction) {
    if (judgment.kind != JudgmentKind::Equality || judgment.operands.size() != 2 || !has_exact_structure(judgment.operands[0]) ||
        !has_exact_structure(judgment.operands[1]))
      return;
    if (semantic::rewrite_safety(judgment, theory, request.context).safety != semantic::RewriteSafety::Allowed) return;
    result.push_back({id, judgment.operands[0], judgment.operands[1], direction, request.context, judgment.regime});
  };
  for (const auto& rule : theory.rewrite_rules)
    append(rule.id, rule.judgment,
           rule.direction == semantic::RewriteDirection::None ? rule.judgment.rewrite_direction : rule.direction);
  for (const auto& fact : theory.facts) {
    if (fact.status == EpistemicStatus::Falsified) continue;
    append(fact.id, fact, fact.rewrite_direction);
  }
  std::sort(result.begin(), result.end(), [](const auto& left, const auto& right) {
    return std::tuple{left.id, left.lhs->canonical(), left.rhs->canonical()} <
           std::tuple{right.id, right.lhs->canonical(), right.rhs->canonical()};
  });
  return result;
}

std::vector<RewriteCandidate> rewrite_once(const ExpressionPtr& expression, const Theory& theory,
                                           const VerificationRequest& request) {
  std::vector<RewriteCandidate> result;
  const auto templates = trusted_rewrites(theory, request);
  const auto add_root = [&](const ExpressionPtr& source, const RewriteTemplate& rule, bool reverse) {
    const auto& pattern = reverse ? rule.rhs : rule.lhs;
    const auto& replacement = reverse ? rule.lhs : rule.rhs;
    const auto match = reasoning::match_expression(pattern, rule.context, source, theory, request.context);
    if (match.status != reasoning::MatchStatus::Match) return;
    const auto next = reasoning::instantiate_expression(replacement, match.substitution);
    if (!next || next->canonical() == source->canonical()) return;
    ExactReplayStep step;
    step.source_expression = expression->canonical();
    step.rule_id = rule.id;
    step.substitution = match.substitution.canonical();
    step.context_id = request.context.id;
    step.regime_id = request.regime.id;
    step.resulting_expression = next->canonical();
    result.push_back({next, std::move(step)});
  };
  for (const auto& rule : templates) {
    const auto direction = rule.direction == semantic::RewriteDirection::None ? semantic::RewriteDirection::Forward : rule.direction;
    if (direction == semantic::RewriteDirection::Forward || direction == semantic::RewriteDirection::Both)
      add_root(expression, rule, false);
    if (direction == semantic::RewriteDirection::Reverse || direction == semantic::RewriteDirection::Both)
      add_root(expression, rule, true);
  }
  for (std::size_t index = 0; index < expression->children.size(); ++index) {
    const auto child_rewrites = rewrite_once(expression->children[index], theory, request);
    for (const auto& child : child_rewrites) {
      Expression copy = *expression;
      copy.children[index] = child.expression;
      copy.id = semantic::deterministic_id("expression", copy.canonical());
      auto step = child.step;
      step.source_expression = expression->canonical();
      step.resulting_expression = copy.canonical();
      result.push_back({std::make_shared<const Expression>(std::move(copy)), std::move(step)});
    }
  }
  std::sort(result.begin(), result.end(), [](const auto& left, const auto& right) {
    return std::tuple{left.expression->canonical(), left.step.rule_id, left.step.resulting_expression} <
           std::tuple{right.expression->canonical(), right.step.rule_id, right.step.resulting_expression};
  });
  result.erase(std::unique(result.begin(), result.end(), [](const auto& left, const auto& right) {
                 return left.expression->canonical() == right.expression->canonical() && left.step.rule_id == right.step.rule_id;
               }),
               result.end());
  return result;
}

VerificationCertificate base_certificate(const VerificationRequest& request, const Theory& theory) {
  VerificationCertificate certificate;
  certificate.obligation_id = request.obligation_id;
  certificate.backend_id = request.backend_id;
  certificate.verifier_version = "layer19-v1";
  certificate.capability = request.capability;
  certificate.theory_id = theory.id;
  certificate.theory_version = theory.version;
  certificate.context_digest = request.context.id;
  certificate.regime_digest = request.regime.id;
  certificate.deterministic_input_digest = semantic::deterministic_id("verification_input", request.canonical());
  certificate.trust_class = request.backend_id == "layer19.numeric.v1" ? VerifierTrustClass::Numerical
                                                                          : VerifierTrustClass::InternalExactReplay;
  certificate.evidence_level = evidence_for_capability(request.capability);
  return certificate;
}

void finish_certificate(VerificationCertificate& certificate) {
  certificate.refresh_id();
}

bool comparable_context(const VerificationRequest& request, VerificationCertificate& certificate) {
  const auto regime = request.context.active_regime.compare(request.regime);
  if (regime == semantic::RegimeCompatibility::Incompatible) {
    certificate.result = VerificationResultKind::Refuted;
    certificate.payload = "context and requested validity regime are incompatible";
    finish_certificate(certificate);
    return false;
  }
  if (regime == semantic::RegimeCompatibility::Unknown) {
    certificate.result = VerificationResultKind::Inconclusive;
    certificate.payload = "context and requested validity regime have unknown overlap";
    finish_certificate(certificate);
    return false;
  }
  const auto side = request.context.satisfies(request.target.side_conditions);
  if (side == semantic::RegimeCompatibility::Incompatible) {
    certificate.result = VerificationResultKind::Refuted;
    certificate.payload = "target side condition is incompatible with context";
    finish_certificate(certificate);
    return false;
  }
  if (side == semantic::RegimeCompatibility::Unknown) {
    certificate.result = VerificationResultKind::Inconclusive;
    certificate.payload = "target side condition is unknown in context";
    finish_certificate(certificate);
    return false;
  }
  return true;
}

VerificationCertificate verify_exact(const VerificationRequest& request, const Theory& theory, std::size_t max_steps) {
  auto certificate = base_certificate(request, theory);
  if (!comparable_context(request, certificate)) return certificate;
  const auto& target = request.target;
  if (target.kind == JudgmentKind::Definedness) {
    if (target.operands.size() != 1) {
      certificate.result = VerificationResultKind::InvalidRequest;
      certificate.payload = "definedness requires exactly one structured operand";
      finish_certificate(certificate);
      return certificate;
    }
    const auto type = semantic::type_check(target.operands.front(), theory, request.context);
    if (type.status == TypeCheckStatus::Valid) {
      certificate.result = VerificationResultKind::VerifiedAtDeclaredLevel;
      certificate.payload = "exact Layer-15 type/definedness check: " + type.type.canonical();
    } else if (type.status == TypeCheckStatus::Invalid) {
      certificate.result = VerificationResultKind::Refuted;
      certificate.payload = type.reason;
    } else {
      certificate.result = VerificationResultKind::Inconclusive;
      certificate.payload = type.reason;
    }
    certificate.replay_data = list("definedness-replay", {target.operands.front()->canonical(), request.context.canonical(),
                                                           request.regime.canonical(), theory.id});
    finish_certificate(certificate);
    return certificate;
  }
  if (target.relation_name == "validity_regime" && target.kind == JudgmentKind::GenericRelation) {
    const auto compatibility = request.context.active_regime.compare(request.regime);
    certificate.capability = VerificationCapability::ConstraintCheck;
    certificate.evidence_level = proof::EvidenceLevel::Structural;
    if (compatibility == semantic::RegimeCompatibility::Compatible || compatibility == semantic::RegimeCompatibility::Equal) {
      certificate.result = VerificationResultKind::VerifiedAtDeclaredLevel;
      certificate.payload = "exact regime compatibility check";
    } else if (compatibility == semantic::RegimeCompatibility::Incompatible) {
      certificate.result = VerificationResultKind::Refuted;
      certificate.payload = "exact regime incompatibility check";
    } else {
      certificate.result = VerificationResultKind::Inconclusive;
      certificate.payload = "regime compatibility is unknown";
    }
    finish_certificate(certificate);
    return certificate;
  }
  if (target.kind != JudgmentKind::Equality || target.operands.size() != 2) {
    certificate.result = VerificationResultKind::Unsupported;
    certificate.payload = "internal exact verifier supports only structured Definedness and Equality in this scope";
    finish_certificate(certificate);
    return certificate;
  }
  const auto left_type = semantic::type_check(target.operands[0], theory, request.context);
  const auto right_type = semantic::type_check(target.operands[1], theory, request.context);
  if (left_type.status == TypeCheckStatus::Unknown || right_type.status == TypeCheckStatus::Unknown) {
    certificate.result = VerificationResultKind::Inconclusive;
    certificate.payload = "equality operand type is unknown";
    finish_certificate(certificate);
    return certificate;
  }
  if (left_type.status == TypeCheckStatus::Invalid || right_type.status == TypeCheckStatus::Invalid ||
      left_type.type != right_type.type) {
    certificate.result = VerificationResultKind::Refuted;
    certificate.payload = "equality operands are ill-typed or have different types";
    certificate.counterexample_kind = CounterexampleKind::Exact;
    finish_certificate(certificate);
    return certificate;
  }
  bool comparable = false;
  if (exact_literal_equal(target.operands[0], target.operands[1], &comparable)) {
    certificate.result = VerificationResultKind::VerifiedAtDeclaredLevel;
    certificate.payload = "exact literal equality";
    certificate.replay_data = list("literal-replay", {target.operands[0]->canonical(), target.operands[1]->canonical()});
    finish_certificate(certificate);
    return certificate;
  }
  if (comparable) {
    certificate.result = VerificationResultKind::CounterexampleFound;
    certificate.counterexample_kind = CounterexampleKind::Exact;
    certificate.payload = "exact literal evaluation disagrees";
    certificate.counterexamples.push_back({{}, target.canonical(), request.context.id, request.regime.id,
                                           "literal values are exact and unequal"});
    certificate.replay_data = list("literal-counterexample", {target.canonical(), request.context.canonical()});
    finish_certificate(certificate);
    return certificate;
  }
  if (target.operands[0]->canonical() == target.operands[1]->canonical()) {
    certificate.result = VerificationResultKind::VerifiedAtDeclaredLevel;
    certificate.payload = "exact structured expression identity";
    certificate.replay_data = list("identity-replay", {target.operands[0]->canonical()});
    finish_certificate(certificate);
    return certificate;
  }
  struct State {
    ExpressionPtr expression;
    std::vector<ExactReplayStep> path;
  };
  std::queue<State> queue;
  std::set<std::string> visited;
  queue.push({target.operands[0], {}});
  visited.insert(target.operands[0]->canonical());
  while (!queue.empty()) {
    auto state = std::move(queue.front());
    queue.pop();
    if (state.expression->canonical() == target.operands[1]->canonical()) {
      certificate.result = VerificationResultKind::VerifiedAtDeclaredLevel;
      certificate.evidence_level = request.capability == VerificationCapability::ExactStructuralCheck
                                       ? proof::EvidenceLevel::Structural
                                       : proof::EvidenceLevel::Symbolic;
      certificate.payload = "deterministic exact rewrite replay";
      certificate.replay_steps = std::move(state.path);
      certificate.replay_data = list("rewrite-replay", {target.operands[0]->canonical(), target.operands[1]->canonical(),
                                                          std::to_string(certificate.replay_steps.size())});
      finish_certificate(certificate);
      return certificate;
    }
    if (state.path.size() >= max_steps) continue;
    for (const auto& candidate : rewrite_once(state.expression, theory, request)) {
      const auto key = candidate.expression->canonical();
      if (!visited.insert(key).second) continue;
      auto path = state.path;
      path.push_back(candidate.step);
      queue.push({candidate.expression, std::move(path)});
    }
  }
  certificate.result = VerificationResultKind::Inconclusive;
  certificate.payload = "no exact rewrite path found within the declared bounded replay scope";
  certificate.replay_data = list("rewrite-search", {target.operands[0]->canonical(), target.operands[1]->canonical(),
                                                      std::to_string(max_steps)});
  finish_certificate(certificate);
  return certificate;
}

VerificationCertificate verify_numeric(const VerificationRequest& request, const Theory& theory) {
  auto certificate = base_certificate(request, theory);
  certificate.trust_class = VerifierTrustClass::Numerical;
  certificate.evidence_level = proof::EvidenceLevel::NumericalSupportOnly;
  const auto& config = request.numerical;
  if (config.operator_id.empty() || config.max_resolution < 8 || config.precision_bits < 1) {
    certificate.result = VerificationResultKind::InvalidRequest;
    certificate.payload = "numerical configuration is incomplete or outside the bounded policy";
    finish_certificate(certificate);
    return certificate;
  }
  const auto reference = numerics::AnalyticReferenceSuite{}.make(
      config.operator_id, numerics::Grid{3, config.max_resolution, config.max_resolution, config.max_resolution,
                                         1.0 / static_cast<double>(config.max_resolution - 1)});
  const auto run = numerics::NumericalExecutor{}.apply(config.operator_id, reference.input,
                                                        numerics::BoundaryPolicy::OneSided, config.seed);
  if (!run.supported) {
    certificate.result = VerificationResultKind::Unsupported;
    certificate.payload = run.reason;
    finish_certificate(certificate);
    return certificate;
  }
  if (config.compare_to_zero) {
    auto zero = reference.expected;
    std::fill(zero.values.begin(), zero.values.end(), 0.0);
    const auto error = numerics::compare_norms(run.output, zero);
    certificate.payload = "numerical candidate counterexample max=" + std::to_string(error.max) +
                          " tolerance=" + std::to_string(config.tolerance);
    certificate.replay_data = list("numeric-counterexample", {config.canonical(), std::to_string(error.max),
                                                               std::to_string(error.relative)});
    if (std::isfinite(error.max) && error.max > config.tolerance) {
      certificate.result = VerificationResultKind::CounterexampleFound;
      certificate.counterexample_kind = CounterexampleKind::NumericalSuspicious;
      certificate.counterexamples.push_back({{}, "floating-point/discretized error exceeded tolerance", request.context.id,
                                             request.regime.id, certificate.replay_data});
    } else {
      certificate.result = VerificationResultKind::Inconclusive;
    }
    finish_certificate(certificate);
    return certificate;
  }
  const auto errors = numerics::compare_regions(run.output, reference.expected);
  certificate.payload = "numerical support relative_error=" + std::to_string(errors.global.relative) +
                        " max_error=" + std::to_string(errors.global.max);
  certificate.replay_data = list("numeric-support", {config.canonical(), std::to_string(errors.global.relative),
                                                       std::to_string(errors.global.max)});
  if (std::isfinite(errors.global.relative) && errors.global.relative <= config.tolerance) {
    certificate.result = VerificationResultKind::SupportedNotProven;
  } else if (std::isfinite(errors.global.relative)) {
    certificate.result = VerificationResultKind::Inconclusive;
  } else {
    certificate.result = VerificationResultKind::BackendFailure;
  }
  finish_certificate(certificate);
  return certificate;
}

ProofObligationStatus map_status(const VerificationCertificate& certificate, const ProofObligation& obligation) {
  if (certificate.result == VerificationResultKind::VerifiedAtDeclaredLevel &&
      evidence_satisfies(obligation.required_evidence == "FORMAL" ? proof::EvidenceLevel::Formal :
                             obligation.required_evidence == "SYMBOLIC" ? proof::EvidenceLevel::Symbolic :
                             obligation.required_evidence == "TRUSTED_FACT" ? proof::EvidenceLevel::TrustedFact :
                             obligation.required_evidence == "NUMERICAL_SUPPORT_ONLY" ? proof::EvidenceLevel::NumericalSupportOnly :
                                                                                         proof::EvidenceLevel::Structural,
                         certificate.evidence_level))
    return status_for_level(certificate.evidence_level);
  if (certificate.result == VerificationResultKind::SupportedNotProven)
    return ProofObligationStatus::NumericallySupported;
  if (certificate.result == VerificationResultKind::Refuted ||
      (certificate.result == VerificationResultKind::CounterexampleFound &&
       certificate.counterexample_kind == CounterexampleKind::Exact))
    return ProofObligationStatus::Falsified;
  if (certificate.result == VerificationResultKind::Inconclusive) return ProofObligationStatus::BlockedUnknown;
  if (certificate.result == VerificationResultKind::Unsupported) return ProofObligationStatus::Unsupported;
  return obligation.status;
}

void attach_certificate(proof::ProofPlan& plan, const VerificationCertificate& certificate) {
  proof::ProofCertificate envelope;
  envelope.id = certificate.id;
  envelope.obligation_id = certificate.obligation_id;
  envelope.backend = certificate.backend_id;
  envelope.evidence_level = certificate.evidence_level;
  envelope.deterministic_payload = certificate.canonical();
  envelope.status = certificate.result == VerificationResultKind::InvalidRequest ||
                            certificate.result == VerificationResultKind::BackendFailure
                        ? proof::CertificateStatus::Rejected
                        : proof::CertificateStatus::Accepted;
  envelope.provenance.entries.push_back({certificate.backend_id, "layer19-verifier", certificate.verifier_version,
                                         certificate.payload});
  envelope.refresh_id();
  if (std::none_of(plan.certificates.begin(), plan.certificates.end(),
                   [&](const auto& item) { return item.id == envelope.id; }))
    plan.certificates.push_back(std::move(envelope));
}

void set_obligation_status(proof::ProofPlan& plan, const VerificationOutcome& outcome) {
  auto found = std::find_if(plan.obligations.begin(), plan.obligations.end(),
                            [&](const auto& item) { return item.id == outcome.request.obligation_id; });
  if (found == plan.obligations.end()) return;
  const auto current = found->status;
  const auto proposed = outcome.mapped_status;
  if (current == ProofObligationStatus::Falsified || current == ProofObligationStatus::Contradicted ||
      (current == ProofObligationStatus::BlockedUnknown && proposed == ProofObligationStatus::Unresolved))
    return;
  if (proposed == ProofObligationStatus::Unresolved) return;
  if (proposed == ProofObligationStatus::NumericallySupported &&
      (terminal_status(current) || current == ProofObligationStatus::Falsified || current == ProofObligationStatus::Contradicted))
    return;
  if (terminal_status(current) && terminal_status(proposed) &&
      evidence_rank(evidence_for_status(proposed)) <= evidence_rank(evidence_for_status(current)))
    return;
  found->status = proposed;
  found->reason = outcome.mapping_reason;
  found->evidence.clear();
  semantic::Evidence evidence;
  evidence.type = to_string(outcome.certificate.result);
  evidence.checker = outcome.certificate.backend_id;
  evidence.version = outcome.certificate.verifier_version;
  evidence.result = outcome.certificate.id;
  evidence.refresh_id();
  found->evidence.push_back(evidence);
  for (auto& node : plan.nodes)
    if (node.kind == proof::ProofNodeKind::Obligation && node.obligation_id == found->id) node.status = found->status;
}

void recompute_plan(proof::ProofPlan& plan) {
  plan.accounting.unique_obligations = plan.obligations.size();
  plan.accounting.open = plan.accounting.unknown = plan.accounting.falsified = plan.accounting.contradicted = 0;
  plan.accounting.cyclic = plan.accounting.unsupported = plan.accounting.numerically_supported = 0;
  plan.accounting.automatically_discharged = 0;
  std::set<std::string> cycle_keys;
  for (const auto& cycle : plan.cycles) cycle_keys.insert(cycle.begin(), cycle.end());
  plan.unresolved_obligation_ids.clear();
  for (const auto& obligation : plan.obligations) {
    switch (obligation.status) {
      case ProofObligationStatus::DischargedTrustedFact:
      case ProofObligationStatus::DischargedStructuralDerivation:
      case ProofObligationStatus::DischargedSymbolicCertificate:
      case ProofObligationStatus::DischargedFormalCertificate:
        ++plan.accounting.automatically_discharged;
        break;
      case ProofObligationStatus::NumericallySupported: ++plan.accounting.numerically_supported; plan.unresolved_obligation_ids.push_back(obligation.id); break;
      case ProofObligationStatus::Unresolved: ++plan.accounting.open; plan.unresolved_obligation_ids.push_back(obligation.id); break;
      case ProofObligationStatus::BlockedUnknown:
        if (cycle_keys.count(obligation.target.canonical()) != 0) ++plan.accounting.cyclic;
        else ++plan.accounting.unknown;
        plan.unresolved_obligation_ids.push_back(obligation.id);
        break;
      case ProofObligationStatus::Falsified: ++plan.accounting.falsified; plan.unresolved_obligation_ids.push_back(obligation.id); break;
      case ProofObligationStatus::Contradicted: ++plan.accounting.contradicted; plan.unresolved_obligation_ids.push_back(obligation.id); break;
      case ProofObligationStatus::Unsupported: ++plan.accounting.unsupported; plan.unresolved_obligation_ids.push_back(obligation.id); break;
    }
  }
  plan.accounting.generated_obligations = plan.accounting.unique_obligations + plan.accounting.duplicate_obligations;
  if (!plan.cycles.empty()) {
    plan.status = proof::ProofPlanStatus::Cyclic;
    plan.status_reason = "one or more proof dependency cycles were retained as unresolved";
  } else if (plan.accounting.falsified != 0) {
    plan.status = proof::ProofPlanStatus::Falsified;
    plan.status_reason = "at least one proof obligation is explicitly falsified";
  } else if (plan.accounting.contradicted != 0) {
    plan.status = proof::ProofPlanStatus::Contradicted;
    plan.status_reason = "at least one proof obligation conflicts with the active context/regime";
  } else if (plan.accounting.unknown != 0) {
    plan.status = proof::ProofPlanStatus::BlockedUnknown;
    plan.status_reason = "at least one verification prerequisite is inconclusive";
  } else if (plan.accounting.unsupported != 0 || plan.accounting.open != 0 || plan.accounting.numerically_supported != 0) {
    plan.status = proof::ProofPlanStatus::IncompleteOpenObligations;
    plan.status_reason = "verification evidence does not discharge every required obligation";
  } else {
    plan.status = proof::ProofPlanStatus::CompleteAtRequiredLevel;
    plan.status_reason = "all obligations are discharged at the requested evidence level";
  }
  plan.refresh_id();
}

VerificationRequest request_for(const ProofObligation& obligation, const proof::ProofPlan& plan, const Theory& theory,
                                const Context& context, VerificationCapability capability) {
  VerificationRequest request;
  request.obligation_id = obligation.id;
  request.target = obligation.target;
  request.context = obligation.context.id.empty() ? context : obligation.context;
  request.regime = obligation.regime.id.empty() ? obligation.target.regime : obligation.regime;
  request.required_evidence = plan.required_evidence;
  request.theory_id = theory.id;
  request.theory_version = theory.version;
  request.capability = capability;
  request.backend_id = is_exact_capability(capability) ? "internal.exact.v1" : "layer19.numeric.v1";
  request.refresh_id();
  return request;
}


