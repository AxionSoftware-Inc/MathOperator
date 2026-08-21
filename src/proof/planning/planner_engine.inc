namespace {
class PlannerImpl {
public:
  PlannerImpl(ProofPlan& plan_value, const Theory& theory_value, const Context& context_value,
              const std::vector<ProofRule>& rules_value, const std::vector<ProofCertificate>& certificates_value,
              ProofPlanningOptions options_value)
      : plan_(plan_value), theory_(theory_value), context_(context_value), rules_(rules_value),
        certificates_(certificates_value), options_(options_value) {
    for (std::size_t index = 0; index < rules_.size(); ++index) {
      const auto& rule = rules_[index];
      if (!rule.id.empty()) rules_by_id_[rule.id] = index;
    }
  }

  void set_structural_candidate(const reasoning::SolutionCandidate* candidate) {
    candidate_ = candidate;
    if (!candidate) return;
    structural_targets_.insert(candidate->target.canonical());
  }

  void add_structural_snapshot(const reasoning::GoalSearchResult& search, const reasoning::SolutionCandidate& candidate) {
    for (const auto& state : search.forward_states) {
      if (std::find(candidate.forward_lineage.begin(), candidate.forward_lineage.end(), state.id) ==
          candidate.forward_lineage.end())
        continue;
      structural_targets_.insert(state.judgment.canonical());
      structural_targets_.insert(normalized(state.judgment, context_).canonical());
    }
    for (const auto& state : search.goal_states) {
      if (std::find(candidate.backward_lineage.begin(), candidate.backward_lineage.end(), state.id) ==
          candidate.backward_lineage.end())
        continue;
      structural_targets_.insert(state.target.canonical());
      structural_targets_.insert(normalized(state.target, state.context.id.empty() ? context_ : state.context).canonical());
      if (!state.rule_used.empty()) lineage_rule_ids_.insert(state.rule_used);
    }
    for (const auto& lineage_id : candidate.backward_lineage) {
      if (rules_by_id_.count(lineage_id) == 0 &&
          std::none_of(search.goal_states.begin(), search.goal_states.end(),
                       [&](const auto& state) { return state.id == lineage_id; })) {
        missing_lineage_rules_.insert(lineage_id);
      }
    }
  }

  SemanticId add_obligation(Judgment target, std::string label, std::string origin_id,
                            Provenance provenance) {
    target = normalized(std::move(target), context_);
    ++plan_.accounting.generated_obligations;
    const auto key = target.canonical();
    const auto found = obligation_by_key_.find(key);
    if (found != obligation_by_key_.end()) {
      ++plan_.accounting.duplicate_obligations;
      auto& obligation = plan_.obligations[found->second];
      if (!origin_id.empty() && obligation.origin_id.empty()) obligation.origin_id = std::move(origin_id);
      if (obligation.provenance.entries.empty()) obligation.provenance = std::move(provenance);
      if (obligation.required_evidence == "UNSPECIFIED") obligation.required_evidence = to_string(options_.required_evidence);
      return obligation.id;
    }
    if (options_.max_obligations != 0 && plan_.obligations.size() >= options_.max_obligations) {
      ProofObligation limited;
      limited.label = std::move(label);
      limited.target = std::move(target);
      limited.origin_id = std::move(origin_id);
      limited.provenance = std::move(provenance);
      limited.context = context_;
      limited.regime = limited.target.regime;
      limited.required_evidence = to_string(options_.required_evidence);
      limited.status = ProofObligationStatus::Unsupported;
      limited.reason = "proof-planning obligation budget ended before expansion";
      limited.refresh_id();
      plan_.obligations.push_back(limited);
      obligation_by_key_[key] = plan_.obligations.size() - 1;
      add_obligation_node(plan_.obligations.back());
      return plan_.obligations.back().id;
    }
    ProofObligation obligation;
    obligation.label = std::move(label);
    obligation.target = std::move(target);
    obligation.origin_id = std::move(origin_id);
    obligation.provenance = std::move(provenance);
    obligation.context = context_;
    obligation.regime = obligation.target.regime;
    obligation.required_evidence = to_string(options_.required_evidence);
    obligation.status = ProofObligationStatus::Unresolved;
    obligation.refresh_id();
    obligation_by_key_[key] = plan_.obligations.size();
    plan_.obligations.push_back(std::move(obligation));
    add_obligation_node(plan_.obligations.back());
    return plan_.obligations.back().id;
  }

  void add_root(const SemanticId& id) {
    if (std::find(plan_.root_obligation_ids.begin(), plan_.root_obligation_ids.end(), id) ==
        plan_.root_obligation_ids.end())
      plan_.root_obligation_ids.push_back(id);
  }

  void add_dependency(const SemanticId& parent_id, const SemanticId& child_id) {
    if (parent_id == child_id) return;
    auto* parent = obligation(parent_id);
    if (parent && std::find(parent->dependency_ids.begin(), parent->dependency_ids.end(), child_id) ==
                      parent->dependency_ids.end())
      parent->dependency_ids.push_back(child_id);
    add_edge(node_for_obligation(parent_id), node_for_obligation(child_id), ProofEdgeKind::DependsOn, {});
  }

  void expand(const SemanticId& id) {
    const auto* current = obligation(id);
    if (!current) return;
    // Adding a semantic prerequisite appends to plan_.obligations and may
    // reallocate its vector.  Keep the target by value while expanding so no
    // reference into that vector survives an append.
    const auto current_target = current->target;
    const auto key = current_target.canonical();
    const auto active = std::find(active_stack_.begin(), active_stack_.end(), key);
    if (active != active_stack_.end()) {
      std::vector<SemanticId> cycle;
      for (auto item = active; item != active_stack_.end(); ++item) cycle.push_back(*item);
      cycle.push_back(key);
      plan_.cycles.push_back(std::move(cycle));
      set_status(id, ProofObligationStatus::BlockedUnknown, "circular proof dependency detected",
                 provenance_one(id, "layer18-cycle", theory_.version, "cycle was retained and not discharged"));
      return;
    }
    if (expanded_.count(key) != 0) return;
    expanded_.insert(key);
    active_stack_.push_back(key);

    if (current_target.status == EpistemicStatus::Falsified) {
      set_status(id, ProofObligationStatus::Falsified, "target judgment is explicitly marked FALSIFIED",
                 provenance_one(current_target.id, "layer18-target", theory_.version, "falsified input"));
      active_stack_.pop_back();
      return;
    }

    generate_semantic_conditions(id, current_target);
    apply_certificates(id);
    apply_trusted_facts(id, current_target);
    if (structural_targets_.count(key) != 0 && candidate_ &&
        evidence_satisfies(options_.required_evidence, EvidenceLevel::Structural)) {
      set_status(id, ProofObligationStatus::DischargedStructuralDerivation,
                 "Layer-17 structural derivation is available at structural level",
                 provenance_one(candidate_->id, "layer17-structural-candidate", candidate_->scope.quotient_scope.theory_version,
                                "structural evidence is not a formal proof"),
                 {evidence_one("structural_derivation", "layer17", candidate_->scope.quotient_scope.theory_version,
                                "candidate")});
      add_evidence_node(id, candidate_->id, ProofObligationStatus::DischargedStructuralDerivation,
                        plan_.provenance);
    }

    const auto matching_rules = matching_rule_indices(current_target);
    for (const auto rule_index : matching_rules) apply_rule(id, rules_[rule_index]);
    active_stack_.pop_back();
  }

  void mark_missing_lineage_rules() {
    for (const auto& rule_id : missing_lineage_rules_) {
      const auto validity = condition_judgment(context_, "proof_rule_validity", rule_id);
      const auto obligation_id = add_obligation(
          validity, "validity of missing Layer-17 rule " + rule_id, rule_id,
          provenance_one(rule_id, "layer17-lineage", theory_.version,
                         "Layer-17 lineage lacks a Layer-18 proof-rule contract"));
      set_status(obligation_id, ProofObligationStatus::Unsupported,
                 "Layer-17 rule was used without explicit proof-safe provenance",
                 provenance_one(rule_id, "layer18-rule-boundary", theory_.version,
                                "search rule cannot silently become proof rule"));
    }
  }

  void finalize() {
    // Rule nodes are evaluated to a fixed point because a rule application may
    // depend on a shared obligation produced by another branch.
    for (std::size_t round = 0; round <= plan_.obligations.size() + plan_.nodes.size(); ++round) {
      bool changed = false;
      for (auto& node : plan_.nodes) {
        if (node.kind != ProofNodeKind::RuleApplication) continue;
        const auto rule_found = rules_by_id_.find(node.rule_id);
        if (rule_found == rules_by_id_.end()) continue;
        const auto& rule = rules_[rule_found->second];
        if (!rule.proof_safe) {
          changed |= update_node_status(node, ProofObligationStatus::Unsupported);
          continue;
        }
        std::vector<const ProofObligation*> dependencies;
        for (const auto& edge : plan_.edges) {
          if (edge.source_id != node.id || edge.kind != ProofEdgeKind::DependsOn) continue;
          const auto* dependency_node = node_by_id(edge.target_id);
          if (!dependency_node || dependency_node->obligation_id.empty()) continue;
          dependencies.push_back(obligation(dependency_node->obligation_id));
        }
        ProofObligationStatus next = ProofObligationStatus::DischargedStructuralDerivation;
        for (const auto* dependency : dependencies) {
          if (!dependency) continue;
          if (dependency->status == ProofObligationStatus::Falsified) {
            next = ProofObligationStatus::Falsified;
            break;
          }
          if (dependency->status == ProofObligationStatus::Contradicted) {
            next = ProofObligationStatus::Contradicted;
            break;
          }
          if (dependency->status == ProofObligationStatus::BlockedUnknown) {
            next = ProofObligationStatus::BlockedUnknown;
            break;
          }
          if (dependency->status == ProofObligationStatus::Unsupported) {
            next = ProofObligationStatus::Unsupported;
            break;
          }
          if (dependency->status == ProofObligationStatus::Unresolved) {
            next = ProofObligationStatus::Unresolved;
            break;
          }
          if (!evidence_satisfies(options_.required_evidence, evidence_level_for_status(dependency->status))) {
            next = ProofObligationStatus::Unresolved;
            break;
          }
        }
        changed |= update_node_status(node, next);
        if (next == ProofObligationStatus::DischargedStructuralDerivation && !node.obligation_id.empty()) {
          const auto* owner = obligation(node.obligation_id);
          if (owner && (owner->status == ProofObligationStatus::Unresolved ||
                        owner->status == ProofObligationStatus::BlockedUnknown)) {
            set_status(node.obligation_id, next, "explicit proof-safe rule application has all required premises",
                       rule.provenance, {evidence_one("proof_rule_application", "layer18", theory_.version, rule.id)});
            changed = true;
          }
        }
      }
      if (!changed) break;
    }
    for (const auto& cycle : plan_.cycles) {
      for (const auto& key : cycle) {
        const auto found = obligation_by_key_.find(key);
        if (found != obligation_by_key_.end() && plan_.obligations[found->second].status == ProofObligationStatus::Unresolved)
          set_status(plan_.obligations[found->second].id, ProofObligationStatus::BlockedUnknown,
                     "obligation belongs to a circular dependency", {});
      }
    }
    plan_.accounting.unique_obligations = plan_.obligations.size();
    plan_.accounting.automatically_discharged = 0;
    plan_.accounting.open = plan_.accounting.unknown = plan_.accounting.falsified = 0;
    plan_.accounting.contradicted = plan_.accounting.cyclic = plan_.accounting.unsupported = 0;
    plan_.accounting.numerically_supported = 0;
    std::set<std::string> cycle_keys;
    for (const auto& cycle : plan_.cycles) cycle_keys.insert(cycle.begin(), cycle.end());
    plan_.unresolved_obligation_ids.clear();
    for (const auto& obligation_value : plan_.obligations) {
      const auto status = obligation_value.status;
      if (is_non_numeric_discharge(status)) {
        ++plan_.accounting.automatically_discharged;
      } else if (status == ProofObligationStatus::NumericallySupported) {
        ++plan_.accounting.numerically_supported;
      } else if (status == ProofObligationStatus::Unresolved) {
        ++plan_.accounting.open;
        plan_.unresolved_obligation_ids.push_back(obligation_value.id);
      } else if (status == ProofObligationStatus::BlockedUnknown) {
        if (cycle_keys.count(obligation_value.target.canonical()) != 0)
          ++plan_.accounting.cyclic;
        else
          ++plan_.accounting.unknown;
        plan_.unresolved_obligation_ids.push_back(obligation_value.id);
      } else if (status == ProofObligationStatus::Falsified) {
        ++plan_.accounting.falsified;
        plan_.unresolved_obligation_ids.push_back(obligation_value.id);
      } else if (status == ProofObligationStatus::Contradicted) {
        ++plan_.accounting.contradicted;
        plan_.unresolved_obligation_ids.push_back(obligation_value.id);
      } else if (status == ProofObligationStatus::Unsupported) {
        ++plan_.accounting.unsupported;
        plan_.unresolved_obligation_ids.push_back(obligation_value.id);
      }
    }
    plan_.accounting.generated_obligations = plan_.accounting.unique_obligations + plan_.accounting.duplicate_obligations;
    choose_plan_status();
  }

  void initialize_candidate_root(const reasoning::SolutionCandidate* candidate) {
    if (!candidate) return;
    const auto root_id = add_obligation(candidate->target, "target structural derivation", candidate->id,
                                         provenance_one(candidate->id, "layer17-structural-candidate",
                                                        candidate->scope.quotient_scope.theory_version,
                                                        "Layer-17 candidate is input evidence only"));
    add_root(root_id);
    expand(root_id);
  }

  void initialize_direct_root(const Judgment& target) {
    const auto root_id = add_obligation(target, "target proof obligation", {},
                                        provenance_one(target.id, "layer18-target", theory_.version,
                                                       "target-only proof planning input"));
    add_root(root_id);
    expand(root_id);
  }

  void add_lineage_obligations(const reasoning::GoalSearchResult& search,
                               const reasoning::SolutionCandidate& candidate) {
    for (const auto& state : search.forward_states) {
      if (std::find(candidate.forward_lineage.begin(), candidate.forward_lineage.end(), state.id) ==
          candidate.forward_lineage.end())
        continue;
      const auto id = add_obligation(state.judgment, "forward lineage " + state.id, state.id, state.judgment.provenance);
      expand(id);
    }
    for (const auto& state : search.goal_states) {
      if (std::find(candidate.backward_lineage.begin(), candidate.backward_lineage.end(), state.id) ==
          candidate.backward_lineage.end())
        continue;
      auto state_target = state.target;
      if (state_target.context_id.empty()) state_target.context_id = state.context.id;
      if (state_target.regime.id.empty()) state_target.regime = state.context.active_regime;
      const auto id = add_obligation(state_target, "backward goal " + state.id, state.id, state.provenance);
      expand(id);
      if (!state.rule_used.empty()) {
        const auto rule_found = rules_by_id_.find(state.rule_used);
        if (rule_found == rules_by_id_.end()) missing_lineage_rules_.insert(state.rule_used);
      }
    }
    for (const auto& state : search.goal_states) {
      if (std::find(candidate.backward_lineage.begin(), candidate.backward_lineage.end(), state.id) ==
          candidate.backward_lineage.end())
        continue;
      for (const auto& condition : state.constraints) {
        auto condition_target = condition_judgment(context_, "rule_condition", condition.constraint.canonical());
        const auto condition_id = add_obligation(condition_target, "condition " + condition.constraint.canonical(),
                                                  state.id, state.provenance);
        apply_constraint_state(condition_id, condition, state.provenance);
      }
    }
  }

  void add_candidate_conditions(const reasoning::SolutionCandidate& candidate) {
    for (const auto& condition : candidate.unresolved_conditions) {
      auto target = condition_judgment(context_, "candidate_condition", condition.constraint.canonical());
      const auto id = add_obligation(target, "candidate unresolved condition", candidate.id,
                                      provenance_one(candidate.id, "layer17-constraint", theory_.version,
                                                     "candidate explicitly retained this unresolved condition"));
      apply_constraint_state(id, condition,
                             provenance_one(candidate.id, "layer17-constraint", theory_.version, "candidate constraint"));
    }
    for (const auto& [variable_id, expression] : candidate.substitution.expressions) {
      const auto id = add_obligation(definedness_judgment(context_, expression), "defined substitution " + variable_id,
                                     candidate.id,
                                     provenance_one(candidate.id, "layer17-substitution", theory_.version,
                                                    "substitution requires a typed term"));
      const auto type = semantic::type_check(expression, theory_, context_);
      if (type.status == semantic::TypeCheckStatus::Valid)
        set_status(id, ProofObligationStatus::DischargedStructuralDerivation, "Layer-15 type checker accepted substitution",
                   provenance_one("layer15.type_check", "layer15-semantic-core", theory_.version, type.type.canonical()),
                   {evidence_one("type_checked", "layer15", theory_.version, "valid")});
      else if (type.status == semantic::TypeCheckStatus::Invalid)
        set_status(id, ProofObligationStatus::Falsified, type.reason,
                   provenance_one("layer15.type_check", "layer15-semantic-core", theory_.version, type.reason));
      else
        set_status(id, ProofObligationStatus::BlockedUnknown, type.reason,
                   provenance_one("layer15.type_check", "layer15-semantic-core", theory_.version, type.reason));
    }
  }

  void apply_constraint_state(const SemanticId& id, const reasoning::ConstraintState& state,
                              const Provenance& provenance) {
    switch (state.status) {
      case reasoning::ConstraintStatus::Satisfied:
        set_status(id, ProofObligationStatus::DischargedStructuralDerivation, "Layer-17 recorded condition as satisfied",
                   provenance, {evidence_one("structured_condition", "layer17", theory_.version, "satisfied")});
        break;
      case reasoning::ConstraintStatus::Violated:
        set_status(id, ProofObligationStatus::Contradicted, state.reason,
                   provenance_one(id, "layer18-condition", theory_.version, state.reason));
        break;
      case reasoning::ConstraintStatus::Unknown:
        set_status(id, ProofObligationStatus::BlockedUnknown, state.reason,
                   provenance_one(id, "layer18-condition", theory_.version, state.reason));
        break;
    }
  }

  void replay_statuses(const ProofPlan& previous) {
    // Existing topology and identity are retained.  Evidence-backed statuses
    // are recomputed; structural statuses are retained only when the source
    // plan actually records a Layer-17 candidate.
    for (auto& obligation_value : plan_.obligations) {
      obligation_value.required_evidence = to_string(options_.required_evidence);
      const auto old_found = std::find_if(previous.obligations.begin(), previous.obligations.end(),
                                          [&](const auto& item) { return item.id == obligation_value.id; });
      if (old_found == previous.obligations.end()) continue;
      obligation_value.status = ProofObligationStatus::Unresolved;
      obligation_value.reason = "replay requires current evidence";
      obligation_value.evidence.clear();
      if (old_found->status == ProofObligationStatus::DischargedStructuralDerivation &&
          !previous.structural_candidate_id.empty()) {
        obligation_value.status = old_found->status;
        obligation_value.reason = old_found->reason;
        obligation_value.evidence = old_found->evidence;
        continue;
      }
      apply_certificates(obligation_value.id);
      apply_trusted_facts(obligation_value.id, obligation_value.target);
      if (old_found->status == ProofObligationStatus::Falsified || old_found->status == ProofObligationStatus::Contradicted)
        obligation_value.status = old_found->status;
    }
  }

private:
  ProofPlan& plan_;
  const Theory& theory_;
  const Context& context_;
  const std::vector<ProofRule>& rules_;
  const std::vector<ProofCertificate>& certificates_;
  ProofPlanningOptions options_;
  const reasoning::SolutionCandidate* candidate_{nullptr};
  std::map<std::string, std::size_t> obligation_by_key_;
  std::map<std::string, std::size_t> rules_by_id_;
  std::set<std::string> structural_targets_;
  std::set<std::string> lineage_rule_ids_;
  std::set<std::string> missing_lineage_rules_;
  std::set<std::string> expanded_;
  std::vector<std::string> active_stack_;

  ProofObligation* obligation(const SemanticId& id) {
    const auto found = std::find_if(plan_.obligations.begin(), plan_.obligations.end(),
                                    [&](const auto& item) { return item.id == id; });
    return found == plan_.obligations.end() ? nullptr : &*found;
  }
  const ProofObligation* obligation(const SemanticId& id) const {
    const auto found = std::find_if(plan_.obligations.begin(), plan_.obligations.end(),
                                    [&](const auto& item) { return item.id == id; });
    return found == plan_.obligations.end() ? nullptr : &*found;
  }
  ProofPlanNode* node_by_id(const SemanticId& id) {
    const auto found = std::find_if(plan_.nodes.begin(), plan_.nodes.end(),
                                    [&](const auto& item) { return item.id == id; });
    return found == plan_.nodes.end() ? nullptr : &*found;
  }
  const ProofPlanNode* node_by_id(const SemanticId& id) const {
    const auto found = std::find_if(plan_.nodes.begin(), plan_.nodes.end(),
                                    [&](const auto& item) { return item.id == id; });
    return found == plan_.nodes.end() ? nullptr : &*found;
  }
  SemanticId node_for_obligation(const SemanticId& obligation_id) const {
    const auto found = std::find_if(plan_.nodes.begin(), plan_.nodes.end(),
                                    [&](const auto& item) {
                                      return item.kind == ProofNodeKind::Obligation &&
                                             item.obligation_id == obligation_id;
                                    });
    return found == plan_.nodes.end() ? SemanticId{} : found->id;
  }

  void add_obligation_node(const ProofObligation& obligation_value) {
    ProofPlanNode node;
    node.kind = ProofNodeKind::Obligation;
    node.obligation_id = obligation_value.id;
    node.context_id = obligation_value.context.id;
    node.regime_id = obligation_value.regime.id;
    node.status = obligation_value.status;
    node.label = obligation_value.label;
    node.provenance = obligation_value.provenance;
    node.refresh_id();
    plan_.nodes.push_back(std::move(node));
  }

  void add_evidence_node(const SemanticId& obligation_id, const SemanticId& source_id,
                         ProofObligationStatus status, const Provenance& provenance) {
    ProofPlanNode node;
    node.kind = ProofNodeKind::Evidence;
    node.obligation_id = obligation_id;
    node.certificate_id = source_id;
    node.context_id = plan_.context.id;
    node.regime_id = plan_.regime.id;
    node.status = status;
    node.label = "evidence " + source_id;
    node.provenance = provenance;
    node.refresh_id();
    if (std::none_of(plan_.nodes.begin(), plan_.nodes.end(), [&](const auto& item) { return item.id == node.id; })) {
      plan_.nodes.push_back(node);
      add_edge(node.id, node_for_obligation(obligation_id), ProofEdgeKind::Supports, source_id);
    }
  }

  void add_edge(const SemanticId& source, const SemanticId& target, ProofEdgeKind kind, const SemanticId& branch) {
    if (source.empty() || target.empty()) return;
    ProofPlanEdge edge;
    edge.source_id = source;
    edge.target_id = target;
    edge.kind = kind;
    edge.branch_id = branch;
    edge.context_id = plan_.context.id;
    edge.regime_id = plan_.regime.id;
    edge.refresh_id();
    if (std::none_of(plan_.edges.begin(), plan_.edges.end(), [&](const auto& item) { return item.id == edge.id; }))
      plan_.edges.push_back(std::move(edge));
  }

  void set_status(const SemanticId& id, ProofObligationStatus status, const std::string& reason,
                  const Provenance& provenance, const std::vector<Evidence>& evidence = {}) {
    auto* value = obligation(id);
    if (!value) return;
    const bool old_is_terminal = is_terminal_discharge(value->status) ||
                                 value->status == ProofObligationStatus::NumericallySupported;
    const bool new_is_failure = status == ProofObligationStatus::Falsified ||
                                status == ProofObligationStatus::Contradicted;
    if (old_is_terminal && !new_is_failure) return;
    value->status = status;
    value->reason = reason;
    if (!provenance.entries.empty()) value->provenance = provenance;
    value->evidence = evidence;
    for (auto& node : plan_.nodes)
      if (node.kind == ProofNodeKind::Obligation && node.obligation_id == id) node.status = status;
  }

  bool update_node_status(ProofPlanNode& node, ProofObligationStatus status) {
    if (node.status == status) return false;
    node.status = status;
    return true;
  }

  std::vector<std::size_t> matching_rule_indices(const Judgment& target) const {
    std::vector<std::size_t> result;
    for (std::size_t index = 0; index < rules_.size(); ++index) {
      const auto& rule = rules_[index];
      const auto match = reasoning::match_judgment(rule.conclusion, rule.pattern_context, target, theory_, context_);
      if (match.status == reasoning::MatchStatus::Match) result.push_back(index);
    }
    std::sort(result.begin(), result.end(), [&](std::size_t left, std::size_t right) {
      return rules_[left].id < rules_[right].id;
    });
    return result;
  }

  void apply_rule(const SemanticId& obligation_id, const ProofRule& rule) {
    ProofPlanNode rule_node;
    rule_node.kind = ProofNodeKind::RuleApplication;
    rule_node.obligation_id = obligation_id;
    rule_node.rule_id = rule.id;
    rule_node.status = ProofObligationStatus::Unresolved;
    rule_node.label = rule.name;
    rule_node.provenance = rule.provenance;
    rule_node.refresh_id();
    if (std::any_of(plan_.nodes.begin(), plan_.nodes.end(), [&](const auto& item) { return item.id == rule_node.id; })) return;
    plan_.nodes.push_back(rule_node);
    add_edge(node_for_obligation(obligation_id), rule_node.id,
             options_.retain_alternatives ? ProofEdgeKind::Alternative : ProofEdgeKind::DerivedBy, rule.id);

    if (!rule.proof_safe) {
      const auto target = condition_judgment(context_, "proof_rule_validity", rule.id);
      const auto validity = add_obligation(target, "proof validity of " + rule.id, rule.id, rule.provenance);
      set_status(validity, ProofObligationStatus::Unsupported,
                 "rule has no explicit proof-safe contract", rule.provenance);
      add_edge(rule_node.id, node_for_obligation(validity), ProofEdgeKind::DependsOn, rule.id);
      return;
    }
    const auto regime = context_.active_regime.compare(rule.regime);
    if (regime == semantic::RegimeCompatibility::Incompatible) {
      update_node_status(*node_by_id(rule_node.id), ProofObligationStatus::Contradicted);
      return;
    }
    if (regime == semantic::RegimeCompatibility::Unknown) {
      update_node_status(*node_by_id(rule_node.id), ProofObligationStatus::BlockedUnknown);
      return;
    }
    const auto match = reasoning::match_judgment(rule.conclusion, rule.pattern_context,
                                                 obligation(obligation_id)->target, theory_, context_);
    if (match.status == reasoning::MatchStatus::Unknown) {
      update_node_status(*node_by_id(rule_node.id), ProofObligationStatus::BlockedUnknown);
      return;
    }
    if (match.status != reasoning::MatchStatus::Match) {
      update_node_status(*node_by_id(rule_node.id), ProofObligationStatus::Unsupported);
      return;
    }
    for (const auto& condition : rule.conditions) {
      auto target = condition_judgment(context_, "rule_condition", condition.canonical());
      const auto condition_id = add_obligation(target, "condition " + condition.canonical(), rule.id, rule.provenance);
      const auto compatibility = context_.satisfies({condition});
      if (compatibility == semantic::RegimeCompatibility::Compatible)
        set_status(condition_id, ProofObligationStatus::DischargedStructuralDerivation,
                   "context explicitly satisfies rule condition",
                   provenance_one(context_.id, "context-regime", theory_.version, condition.canonical()),
                   {evidence_one("structured_context", "layer18", theory_.version, "satisfied")});
      else if (compatibility == semantic::RegimeCompatibility::Incompatible)
        set_status(condition_id, ProofObligationStatus::Contradicted, "rule condition is incompatible with context",
                   provenance_one(rule.id, "layer18-rule-condition", theory_.version, condition.canonical()));
      else
        set_status(condition_id, ProofObligationStatus::BlockedUnknown, "rule condition is unknown in context",
                   provenance_one(rule.id, "layer18-rule-condition", theory_.version, condition.canonical()));
      add_dependency(obligation_id, condition_id);
      add_edge(rule_node.id, node_for_obligation(condition_id), ProofEdgeKind::DependsOn, rule.id);
    }
    for (const auto& premise : rule.premises) {
      auto instantiated = reasoning::instantiate_judgment(premise, match.substitution);
      const auto premise_id = add_obligation(instantiated, "premise of " + rule.id, rule.id, rule.provenance);
      add_dependency(obligation_id, premise_id);
      add_edge(rule_node.id, node_for_obligation(premise_id), ProofEdgeKind::DependsOn, rule.id);
      expand(premise_id);
    }
  }

  void generate_semantic_conditions(const SemanticId& obligation_id, const Judgment& target) {
    if (!checked_semantics_.insert(obligation_id).second) return;
    const auto regime = context_.active_regime.compare(target.regime);
    if (options_.generate_regime_obligations) {
      const auto regime_target = condition_judgment(context_, "validity_regime", target.regime.canonical());
      const auto regime_id = add_obligation(regime_target, "validity regime for " + target.id, target.id,
                                             provenance_one(target.id, "layer18-regime", theory_.version,
                                                            "regime compatibility is explicit"));
      if (regime == semantic::RegimeCompatibility::Compatible || regime == semantic::RegimeCompatibility::Equal)
        set_status(regime_id, ProofObligationStatus::DischargedStructuralDerivation,
                   "context/regime compatibility is known", provenance_one(context_.id, "context-regime", theory_.version,
                                                                             "compatible"),
                   {evidence_one("structured_regime", "layer15", theory_.version, "compatible")});
      else if (regime == semantic::RegimeCompatibility::Incompatible)
        set_status(regime_id, ProofObligationStatus::Contradicted, "target regime is incompatible with context",
                   provenance_one(target.id, "layer18-regime", theory_.version, "incompatible"));
      else
        set_status(regime_id, ProofObligationStatus::BlockedUnknown, "target/context regime overlap is unknown",
                   provenance_one(target.id, "layer18-regime", theory_.version, "unknown"));
      add_dependency(obligation_id, regime_id);
    }
    for (const auto& condition : target.side_conditions) {
      const auto condition_target = condition_judgment(context_, "side_condition", condition.canonical());
      const auto condition_id = add_obligation(condition_target, "side condition " + condition.canonical(), target.id,
                                               provenance_one(target.id, "layer18-side-condition", theory_.version,
                                                              "condition required by target judgment"));
      const auto compatibility = context_.satisfies({condition});
      if (compatibility == semantic::RegimeCompatibility::Compatible)
        set_status(condition_id, ProofObligationStatus::DischargedStructuralDerivation,
                   "context satisfies side condition", provenance_one(context_.id, "context-regime", theory_.version,
                                                                       condition.canonical()));
      else if (compatibility == semantic::RegimeCompatibility::Incompatible)
        set_status(condition_id, ProofObligationStatus::Contradicted, "side condition is incompatible",
                   provenance_one(target.id, "layer18-side-condition", theory_.version, "incompatible"));
      else
        set_status(condition_id, ProofObligationStatus::BlockedUnknown, "side condition is unknown",
                   provenance_one(target.id, "layer18-side-condition", theory_.version, "unknown"));
      add_dependency(obligation_id, condition_id);
    }
    if (options_.generate_typing_obligations) {
      for (const auto& operand : target.operands) {
        const auto type = semantic::type_check(operand, theory_, context_);
        const auto type_target = condition_judgment(context_, "type_check", operand ? operand->canonical() : "null");
        const auto type_id = add_obligation(type_target, "typing of target expression", target.id,
                                             provenance_one(target.id, "layer18-typing", theory_.version,
                                                            "expression typing is a proof prerequisite"));
        if (type.status == semantic::TypeCheckStatus::Valid)
          set_status(type_id, ProofObligationStatus::DischargedStructuralDerivation,
                     "Layer-15 type checker accepted expression", provenance_one("layer15.type_check", "layer15-semantic-core",
                                                                                   theory_.version, type.type.canonical()),
                     {evidence_one("type_checked", "layer15", theory_.version, "valid")});
        else if (type.status == semantic::TypeCheckStatus::Invalid)
          set_status(type_id, ProofObligationStatus::Falsified, type.reason,
                     provenance_one("layer15.type_check", "layer15-semantic-core", theory_.version, type.reason));
        else
          set_status(type_id, ProofObligationStatus::BlockedUnknown, type.reason,
                     provenance_one("layer15.type_check", "layer15-semantic-core", theory_.version, type.reason));
        add_dependency(obligation_id, type_id);
      }
    }
    if (target.kind == semantic::JudgmentKind::Equality) {
      const auto rewrite = semantic::rewrite_safety(target, theory_, context_);
      const auto rewrite_target = condition_judgment(context_, "rewrite_safety", target.canonical());
      const auto rewrite_id = add_obligation(rewrite_target, "rewrite safety for equality " + target.id, target.id,
                                             provenance_one(target.id, "layer18-rewrite", theory_.version,
                                                            "exact equality requires explicit rewrite safety"));
      if (rewrite.safety == semantic::RewriteSafety::Allowed)
        set_status(rewrite_id, ProofObligationStatus::DischargedStructuralDerivation,
                   "Layer-15 rewrite safety accepted equality", provenance_one("layer15.rewrite_safety", "layer15-semantic-core",
                                                                                theory_.version, rewrite.reason),
                   {evidence_one("rewrite_safety", "layer15", theory_.version, "allowed")});
      else if (rewrite.safety == semantic::RewriteSafety::Rejected)
        set_status(rewrite_id, ProofObligationStatus::Falsified, rewrite.reason,
                   provenance_one("layer15.rewrite_safety", "layer15-semantic-core", theory_.version, rewrite.reason));
      else
        set_status(rewrite_id, ProofObligationStatus::BlockedUnknown, rewrite.reason,
                   provenance_one("layer15.rewrite_safety", "layer15-semantic-core", theory_.version, rewrite.reason));
      add_dependency(obligation_id, rewrite_id);
    }
  }

  void apply_certificates(const SemanticId& obligation_id) {
    for (const auto& certificate : certificates_) {
      if (certificate.obligation_id != obligation_id || certificate.status != CertificateStatus::Accepted) continue;
      if (!has_nonempty_provenance(certificate.provenance)) continue;
      if (!evidence_satisfies(options_.required_evidence, certificate.evidence_level)) continue;
      plan_.certificates.push_back(certificate);
      auto status = status_for_evidence(certificate.evidence_level, false);
      set_status(obligation_id, status, "accepted backend-neutral certificate envelope",
                 certificate.provenance,
                 {evidence_one("certificate", certificate.backend, "layer18-envelope-v1", certificate.id)});
      add_evidence_node(obligation_id, certificate.id, status, certificate.provenance);
    }
  }

  void apply_trusted_facts(const SemanticId& obligation_id, const Judgment& target) {
    bool unknown = false;
    for (const auto& fact : theory_.facts) {
      if (fact.kind != target.kind || is_weak_kind(fact.kind)) continue;
      const auto match = reasoning::match_judgment(fact, context_, target, theory_, context_);
      if (match.status == reasoning::MatchStatus::Unknown) {
        unknown = true;
        continue;
      }
      if (match.status != reasoning::MatchStatus::Match) continue;
      if (fact.status == EpistemicStatus::Falsified) {
        set_status(obligation_id, ProofObligationStatus::Falsified, "matching Theory fact is falsified",
                   provenance_one(fact.id, "theory-fact", theory_.version, "falsified"));
        continue;
      }
      if (!has_nonempty_provenance(fact.provenance)) continue;
      const auto allowed_evidence = std::set<std::string>{"machine_executable_equality", "symbolic_derivation",
                                                            "formal_certificate", "type_checked", "numeric_certificate"};
      const bool explicit_evidence = has_evidence_type(fact, allowed_evidence);
      if (!explicit_evidence && fact.status != EpistemicStatus::StructuralDerivation &&
          fact.status != EpistemicStatus::SymbolicVerification && fact.status != EpistemicStatus::FormalVerification)
        continue;
      if (fact.kind == semantic::JudgmentKind::Equality &&
          semantic::rewrite_safety(fact, theory_, context_).safety != semantic::RewriteSafety::Allowed)
        continue;
      EvidenceLevel level = EvidenceLevel::TrustedFact;
      if (fact.status == EpistemicStatus::FormalVerification || has_evidence_type(fact, {"formal_certificate"}))
        level = EvidenceLevel::Formal;
      else if (fact.status == EpistemicStatus::SymbolicVerification || has_evidence_type(fact, {"symbolic_derivation"}))
        level = EvidenceLevel::Symbolic;
      else if (fact.status == EpistemicStatus::NumericalSupport)
        level = EvidenceLevel::NumericalSupportOnly;
      if (!evidence_satisfies(options_.required_evidence, level)) continue;
      const auto status = status_for_evidence(level, true);
      set_status(obligation_id, status, "exact semantic Theory fact matched with trusted evidence",
                 provenance_one(fact.id, "theory-fact", theory_.version, "exact semantic match"),
                 {evidence_one("trusted_fact", "layer18", theory_.version, fact.id)});
      add_evidence_node(obligation_id, fact.id, status,
                        provenance_one(fact.id, "theory-fact", theory_.version, "exact semantic match"));
    }
    if (unknown && obligation(obligation_id) && obligation(obligation_id)->status == ProofObligationStatus::Unresolved)
      set_status(obligation_id, ProofObligationStatus::BlockedUnknown,
                 "a possible Theory match has unknown semantic compatibility",
                 provenance_one(target.id, "layer18-fact-match", theory_.version, "unknown"));
  }

  void choose_plan_status() {
    if (!plan_.cycles.empty()) {
      plan_.status = ProofPlanStatus::Cyclic;
      plan_.status_reason = "one or more proof dependency cycles were retained as unresolved";
      return;
    }
    if (plan_.accounting.falsified != 0) {
      plan_.status = ProofPlanStatus::Falsified;
      plan_.status_reason = "at least one proof obligation is explicitly falsified";
      return;
    }
    if (plan_.accounting.contradicted != 0) {
      plan_.status = ProofPlanStatus::Contradicted;
      plan_.status_reason = "at least one proof obligation conflicts with the active context/regime";
      return;
    }
    if (plan_.accounting.unknown != 0) {
      plan_.status = ProofPlanStatus::BlockedUnknown;
      plan_.status_reason = "at least one proof prerequisite has UNKNOWN semantic status";
      return;
    }
    if (plan_.accounting.unsupported != 0) {
      plan_.status = ProofPlanStatus::Unsupported;
      plan_.status_reason = "a required rule, evidence type, or provenance contract is unsupported";
      return;
    }
    const bool all_roots = std::all_of(plan_.root_obligation_ids.begin(), plan_.root_obligation_ids.end(), [&](const auto& id) {
      const auto* root = obligation(id);
      if (!root) return false;
      if (root->status == ProofObligationStatus::NumericallySupported)
        return options_.required_evidence == EvidenceLevel::NumericalSupportOnly;
      return is_terminal_discharge(root->status) &&
             evidence_satisfies(options_.required_evidence, evidence_level_for_status(root->status));
    });
    if (plan_.accounting.open != 0 || !all_roots) {
      plan_.status = ProofPlanStatus::IncompleteOpenObligations;
      plan_.status_reason = "proof plan retains OPEN obligations at the requested evidence level";
      return;
    }
    plan_.status = ProofPlanStatus::CompleteAtRequiredLevel;
    plan_.status_reason = options_.required_evidence == EvidenceLevel::NumericalSupportOnly
                              ? "complete at explicitly requested numerical-support-only level; not a proof"
                              : "all obligations are discharged at the requested limited evidence level";
  }

  std::set<SemanticId> checked_semantics_;
};

void initialize_plan(ProofPlan& plan, const Judgment& target, const Theory& theory, const Context& context,
                     ProofPlanningOptions options, const reasoning::SolutionCandidate* candidate) {
  plan.target = normalized(target, context);
  plan.context = context;
  plan.regime = plan.target.regime;
  plan.required_evidence = options.required_evidence;
  plan.structural_candidate_id = candidate ? candidate->id : SemanticId{};
  plan.provenance = provenance_one(candidate ? candidate->id : plan.target.id,
                                   candidate ? "layer17-to-layer18" : "layer18-planner",
                                   theory.version,
                                   candidate ? "structural candidate converted to proof obligations"
                                             : "target-only proof plan");
}

void finalize_plan_id(ProofPlan& plan) {
  plan.refresh_id();
}

}  // namespace

