namespace {

std::optional<std::pair<std::size_t, Alias>> find_alias_class(const Construction& construction, const TypeRef& type,
                                                              const Theory& theory, const Context& context, SearchState& state) {
  const auto found = state.aliases.find(expression_canonical(construction.expression));
  if (found == state.aliases.end()) return std::nullopt;
  for (const auto& alias : found->second) {
    const auto target_type = semantic::type_check(alias.target, theory, context);
    if (target_type.status != TypeCheckStatus::Valid || target_type.type != type) continue;
    const auto target_key = canonical_structural_key(alias.target, context, state.scope.regime, target_type.type);
    const auto class_found = state.classes_by_key.find(target_key);
    if (class_found != state.classes_by_key.end()) return std::make_pair(class_found->second, alias);
  }
  return std::nullopt;
}

void add_to_class(SearchState& state, std::size_t class_index, const Construction& construction,
                  const EquivalenceCertificate& certificate) {
  auto& equivalence_class = state.result.classes[class_index];
  add_member(equivalence_class, construction, certificate, state.options.retain_member_records);
  if (state.options.retain_member_records && state.options.sample_limit > 0 &&
      equivalence_class.certificates.size() < state.options.sample_limit)
    equivalence_class.certificates.push_back(certificate);
  terminal(state, construction, certificate.reason, equivalence_class.id,
           equivalence_class.representative.id, certificate.detail);
}

void create_class(SearchState& state, const Construction& construction, TypeCheckStatus type_status, const TypeRef& type,
                  const std::string& structural_key) {
  if (state.scope.frontier_budget > 0 && state.result.classes.size() >= state.scope.frontier_budget) {
    terminal(state, construction, ReductionReason::FrontierBudget, {}, {}, "frontier budget prevented retention");
    return;
  }
  EquivalenceClass equivalence_class;
  equivalence_class.structural_key = structural_key;
  equivalence_class.id = semantic::deterministic_id("equivalence_class", state.scope.id + "|" + structural_key);
  equivalence_class.representative = construction;
  equivalence_class.type_status = type_status;
  equivalence_class.type = type;
  equivalence_class.member_digest = semantic::deterministic_id("member_digest", construction.id);
  const auto class_id = equivalence_class.id;
  const auto class_index = state.result.classes.size();
  state.result.classes.push_back(std::move(equivalence_class));
  state.classes_by_key.emplace(structural_key, class_index);
  EquivalenceCertificate certificate;
  certificate.reason = ReductionReason::RetainedRepresentative;
  certificate.source_construction_id = construction.id;
  certificate.context_id = state.scope.context_id;
  certificate.regime_id = state.scope.regime.id;
  certificate.detail = "first representative in the relative search scope";
  add_member(state.result.classes.back(), construction, certificate, state.options.retain_member_records);
  if (state.options.retain_member_records && state.options.sample_limit > 0)
    state.result.classes.back().certificates.push_back(certificate);
  terminal(state, construction,
           type_status == TypeCheckStatus::Unknown ? ReductionReason::Unknown : ReductionReason::RetainedRepresentative,
           class_id, construction.id,
           type_status == TypeCheckStatus::Unknown ? "type compatibility remains unknown" : certificate.detail);
  state.result.metrics.retained_classes = state.result.classes.size();
  state.result.metrics.peak_retained_frontier = std::max(state.result.metrics.peak_retained_frontier,
                                                         state.result.classes.size());
}

}  // namespace

QuotientSearchResult QuotientSearchEngine::run(const Theory& theory, const Context& context, const SearchScope& input_scope,
                                               ConstructionSource source, const std::vector<SymmetryRule>& symmetry_rules,
                                               QuotientSearchOptions options) const {
  SearchState state;
  state.scope = input_scope;
  if (state.scope.theory_id.empty()) state.scope.theory_id = theory.id;
  if (state.scope.theory_version.empty()) state.scope.theory_version = theory.version;
  if (state.scope.context_id.empty()) state.scope.context_id = context.id;
  if (state.scope.equivalence_theory_id.empty()) state.scope.equivalence_theory_id = "trusted-layer16-v1";
  if (state.scope.regime.id.empty()) state.scope.regime = context.active_regime;
  if (state.scope.id.empty()) state.scope.refresh_id();
  state.result.scope = state.scope;
  state.options = std::move(options);
  state.started = std::chrono::steady_clock::now();

  std::string invalid_reason;
  if (!state.scope.valid(&invalid_reason)) {
    state.result.termination = TerminationStatus::InvalidScope;
    state.result.termination_reason = invalid_reason;
    return std::move(state.result);
  }
  if (!source) {
    state.result.termination = TerminationStatus::Failed;
    state.result.termination_reason = "construction source is missing";
    return std::move(state.result);
  }
  if (state.scope.context_id != context.id) {
    state.result.termination = TerminationStatus::InvalidScope;
    state.result.termination_reason = "scope context does not match supplied context";
    return std::move(state.result);
  }
  build_alias_index(state, theory, context, symmetry_rules);

  bool stopped_by_resource = false;
  bool stopped_by_budget = false;
  for (;;) {
    if (state.scope.candidate_budget > 0 && state.result.metrics.raw_constructions >= state.scope.candidate_budget) {
      stopped_by_budget = true;
      break;
    }
    if (state.scope.resource_limit_ms > 0) {
      const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
          std::chrono::steady_clock::now() - state.started).count();
      if (elapsed >= static_cast<long long>(state.scope.resource_limit_ms)) {
        stopped_by_resource = true;
        break;
      }
    }
    const auto next = source();
    if (!next) break;
    const auto construction = *next;
    ++state.result.metrics.raw_constructions;

    if (state.scope.max_depth > 0 && construction.depth > state.scope.max_depth) {
      terminal(state, construction, ReductionReason::DepthLimit, {}, {}, "construction exceeds scope depth");
      continue;
    }
    if (!state.scope.allowed_construction_kinds.empty() &&
        std::find(state.scope.allowed_construction_kinds.begin(), state.scope.allowed_construction_kinds.end(),
                  construction.grammar_rule) == state.scope.allowed_construction_kinds.end()) {
      terminal(state, construction, ReductionReason::Unsupported, {}, {}, "construction kind is outside scope grammar");
      continue;
    }
    if (!construction.expression) {
      terminal(state, construction, ReductionReason::Degenerate, {}, {}, "null construction expression");
      continue;
    }
    const auto typed = semantic::type_check(construction.expression, theory, context);
    if (typed.status == TypeCheckStatus::Valid) ++state.result.metrics.type_valid;
    if (typed.status == TypeCheckStatus::Invalid) {
      ++state.result.metrics.type_invalid;
      terminal(state, construction, ReductionReason::TypeInvalid, {}, {}, typed.reason);
      continue;
    }
    if (typed.status == TypeCheckStatus::Unknown) ++state.result.metrics.type_unknown;

    const auto regime = context.satisfies(construction.side_conditions);
    if (regime == RegimeCompatibility::Compatible) ++state.result.metrics.regime_compatible;
    if (regime == RegimeCompatibility::Incompatible) {
      ++state.result.metrics.regime_incompatible;
      terminal(state, construction, ReductionReason::RegimeIncompatible, {}, {}, "construction side conditions are incompatible");
      continue;
    }
    if (regime == RegimeCompatibility::Unknown) ++state.result.metrics.regime_unknown;

    const auto type = typed.status == TypeCheckStatus::Valid ? typed.type : TypeRef::unknown();
    const auto structural_key = canonical_structural_key(construction.expression, context, state.scope.regime, type);
    const auto known = known_consequence(construction, theory, context);
    if (known) {
      terminal(state, construction, ReductionReason::KnownConsequence, {}, {}, "trusted proposition already exists in Theory");
      continue;
    }

    const auto existing = state.classes_by_key.find(structural_key);
    if (existing != state.classes_by_key.end()) {
      const auto& representative = state.result.classes[existing->second].representative;
      const auto reason = construction.id == representative.id ? ReductionReason::ExactDuplicate
                                                                : ReductionReason::CanonicalDuplicate;
      EquivalenceCertificate certificate;
      certificate.reason = reason;
      certificate.source_construction_id = construction.id;
      certificate.context_id = state.scope.context_id;
      certificate.regime_id = state.scope.regime.id;
      certificate.detail = reason == ReductionReason::ExactDuplicate
                               ? "same deterministic construction identity"
                               : "same deterministic typed structural key";
      add_to_class(state, existing->second, construction, certificate);
      continue;
    }

    if (typed.status == TypeCheckStatus::Valid && regime == RegimeCompatibility::Compatible) {
      const auto alias = find_alias_class(construction, type, theory, context, state);
      if (alias) {
        EquivalenceCertificate certificate;
        certificate.reason = alias->second.reason;
        certificate.rule_id = alias->second.rule_id;
        certificate.source_construction_id = construction.id;
        certificate.context_id = state.scope.context_id;
        certificate.regime_id = state.scope.regime.id;
        certificate.detail = alias->second.detail;
        add_to_class(state, alias->first, construction, certificate);
        continue;
      }
    }
    create_class(state, construction, typed.status, type, structural_key);
  }

  const auto elapsed = std::chrono::duration_cast<std::chrono::duration<double, std::milli>>(
      std::chrono::steady_clock::now() - state.started);
  state.result.metrics.runtime_ms = elapsed.count();
  if (stopped_by_resource) {
    state.result.termination = TerminationStatus::ResourceLimit;
    state.result.termination_reason = "resource/time bound stopped the stream";
  } else if (stopped_by_budget || state.result.ledger.count(ReductionReason::FrontierBudget) > 0) {
    state.result.termination = TerminationStatus::BudgetEnded;
    state.result.termination_reason = stopped_by_budget ? "candidate budget ended the stream" : "frontier budget removed new classes";
  } else if (state.result.ledger.count(ReductionReason::Unknown) > 0 ||
             state.result.ledger.count(ReductionReason::Unsupported) > 0) {
    state.result.termination = TerminationStatus::IncompleteUnknown;
    state.result.termination_reason = "unknown or unsupported constructions remain unresolved";
  } else {
    state.result.termination = TerminationStatus::ExhaustedRelativeSpace;
    state.result.termination_reason = "construction source exhausted under the recorded scope";
  }
  std::sort(state.result.classes.begin(), state.result.classes.end(), [](const auto& left, const auto& right) {
    return left.id < right.id;
  });
  return std::move(state.result);
}

QuotientSearchResult QuotientSearchEngine::run(const Theory& theory, const Context& context, const SearchScope& scope,
                                               const std::vector<Construction>& constructions,
                                               const std::vector<SymmetryRule>& symmetry_rules,
                                               QuotientSearchOptions options) const {
  std::size_t index = 0;
  ConstructionSource source = [&]() -> std::optional<Construction> {
    if (index >= constructions.size()) return std::nullopt;
    return constructions[index++];
  };
  return run(theory, context, scope, std::move(source), symmetry_rules, std::move(options));
}
