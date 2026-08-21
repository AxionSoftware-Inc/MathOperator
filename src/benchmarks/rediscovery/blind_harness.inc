const char* to_string(BlindOutcome outcome) {
  switch (outcome) {
    case BlindOutcome::Exact: return "exact";
    case BlindOutcome::StructuralEquivalent: return "structural_equivalent";
    case BlindOutcome::Partial: return "partial";
    case BlindOutcome::Missed: return "missed";
    case BlindOutcome::FalsePositive: return "false_positive";
    case BlindOutcome::NegativeControlPass: return "negative_control_pass";
    case BlindOutcome::InvalidBenchmark: return "invalid_benchmark";
  }
  return "unknown";
}

namespace {

struct MaskedFixture {
  atlas::Atlas atlas;
  std::map<std::string, std::string> source_to_blind;
  int leakage_events{0};
};

bool references_any(const atlas::ExpressionPtr& expression, const std::set<std::string>& ids) {
  if (!expression) return false;
  if (expression->kind == atlas::Expression::Kind::OperatorReference && ids.contains(expression->value)) return true;
  return std::any_of(expression->children.begin(), expression->children.end(),
                     [&](const auto& child) { return references_any(child, ids); });
}

atlas::ExpressionPtr remap_expression(const atlas::ExpressionPtr& expression,
                                       const std::map<std::string, std::string>& ids) {
  if (!expression) return nullptr;
  auto value = expression->value;
  if (expression->kind == atlas::Expression::Kind::OperatorReference) {
    const auto it = ids.find(value);
    if (it == ids.end()) return nullptr;
    value = it->second;
  }
  std::vector<atlas::ExpressionPtr> children;
  children.reserve(expression->children.size());
  for (const auto& child : expression->children) {
    auto mapped = remap_expression(child, ids);
    if (child && !mapped) return nullptr;
    children.push_back(std::move(mapped));
  }
  return std::make_shared<atlas::Expression>(expression->kind, std::move(value), std::move(children));
}

std::string relation_key(const std::string& source, atlas::RelationKind kind, const std::string& target) {
  return source + "|" + atlas::to_string(kind) + "|" + target;
}

bool hidden_relation(const std::set<std::string>& hidden, const std::string& source,
                     const atlas::OperatorRelation& relation) {
  return hidden.contains(relation_key(source, relation.kind, relation.target_id)) ||
         hidden.contains(source + "->" + relation.target_id);
}

bool target_pair_relation(const BlindRediscoveryCase& benchmark, const std::string& source,
                          const std::string& target) {
  if (benchmark.target.kind == BlindTarget::Kind::NoForbiddenComposition) return false;
  return (source == benchmark.target.first_operator && target == benchmark.target.second_operator) ||
         (source == benchmark.target.second_operator && target == benchmark.target.first_operator);
}

MaskedFixture mask_for_blind_search(const atlas::Atlas& source, const BlindRediscoveryCase& benchmark) {
  MaskedFixture fixture;
  const auto all = source.all();
  int operator_index = 0;
  for (const auto* op : all) {
    if (!benchmark.hidden_operator_ids.contains(op->id))
      fixture.source_to_blind[op->id] = "blind.op." + std::to_string(operator_index++);
  }

  int space_index = 0;
  for (const auto& original : source.spaces()) {
    auto space = original;
    space.name = "space_" + std::to_string(space_index++);
    fixture.atlas.add_space(std::move(space));
  }

  for (const auto* original : all) {
    if (benchmark.hidden_operator_ids.contains(original->id)) continue;
    const auto mapped = fixture.source_to_blind.at(original->id);
    auto op = *original;
    op.id = mapped;
    op.name = "operator_" + std::to_string(operator_index++);
    op.symbol.clear();
    op.mathematical_domain.clear();
    op.provenance_category.clear();
    op.aliases.clear();
    op.parameters.clear();
    op.invariants.clear();
    op.theorems.clear();
    op.applications.clear();
    op.limitations.clear();
    op.sources.clear();
    op.coordinate_definition.clear();
    op.coordinate_free_definition.clear();
    op.discrete_definition.clear();
    op.numerical_stability.clear();
    op.complexity.clear();
    op.evidence.clear();
    op.verification = atlas::VerificationStatus::Proposed;
    op.definition = references_any(original->definition, benchmark.hidden_operator_ids)
                        ? nullptr
                        : remap_expression(original->definition, fixture.source_to_blind);
    op.relations.clear();
    for (const auto& original_relation : original->relations) {
      if (benchmark.hidden_operator_ids.contains(original_relation.target_id) ||
          hidden_relation(benchmark.hidden_relation_keys, original->id, original_relation) ||
          target_pair_relation(benchmark, original->id, original_relation.target_id)) continue;
      const auto target = fixture.source_to_blind.find(original_relation.target_id);
      if (target == fixture.source_to_blind.end()) continue;
      op.relations.push_back({original_relation.kind, target->second, {}, {}});
    }
    fixture.atlas.add(std::move(op));
  }

  int identity_index = 0;
  for (const auto& original : source.identities()) {
    if (benchmark.hidden_identity_ids.contains(original.id)) continue;
    if (references_any(original.left, benchmark.hidden_operator_ids) ||
        references_any(original.right, benchmark.hidden_operator_ids)) continue;
    const bool target_pair_statement =
        benchmark.target.kind != BlindTarget::Kind::NoForbiddenComposition &&
        ((references_any(original.left, {benchmark.target.first_operator}) &&
          references_any(original.right, {benchmark.target.second_operator})) ||
         (references_any(original.left, {benchmark.target.second_operator}) &&
          references_any(original.right, {benchmark.target.first_operator})));
    if (target_pair_statement) continue;
    auto identity = original;
    identity.id = "blind.identity." + std::to_string(identity_index++);
    identity.name = "visible_statement";
    identity.assumptions.clear();
    identity.dimension_constraints.clear();
    identity.regularity_constraints.clear();
    identity.counterexamples.clear();
    identity.sources.clear();
    identity.required_structures.clear();
    identity.applicable_domains.clear();
    identity.canonical_form.clear();
    identity.provenance_category.clear();
    identity.metric.clear();
    identity.orientation.clear();
    identity.boundary.clear();
    identity.scalar_field.clear();
    identity.object_grade.clear();
    identity.curvature.clear();
    identity.geometry_regime.clear();
    identity.evidence.clear();
    identity.verification = atlas::VerificationStatus::Proposed;
    identity.left = remap_expression(original.left, fixture.source_to_blind);
    identity.right = remap_expression(original.right, fixture.source_to_blind);
    if (!identity.left || !identity.right) continue;
    fixture.atlas.add_identity(std::move(identity));
  }

  for (const auto& hidden_id : benchmark.hidden_identity_ids)
    if (fixture.atlas.find_identity(hidden_id)) ++fixture.leakage_events;
  for (const auto& hidden_id : benchmark.hidden_operator_ids)
    if (fixture.atlas.find(hidden_id)) ++fixture.leakage_events;
  for (const auto* op : fixture.atlas.all()) {
    for (const auto& relation : op->relations) {
      if (relation.target_id.rfind("blind.op.", 0) != 0) ++fixture.leakage_events;
    }
  }
  return fixture;
}

bool contains_operator_pair(const patterns::StructuralPattern& pattern,
                            const std::string& first, const std::string& second) {
  return std::find(pattern.operators.begin(), pattern.operators.end(), first) != pattern.operators.end() &&
         std::find(pattern.operators.begin(), pattern.operators.end(), second) != pattern.operators.end();
}

BlindRediscoveryResult score_blind_result(const BlindRediscoveryCase& benchmark,
                                          const MaskedFixture& fixture,
                                          const patterns::PatternReport& patterns,
                                          const synthesis::CandidateReport& candidates) {
  // This is the external benchmark scorer. The masked discovery path above
  // receives no BlindTarget and only produces generic structural observations.
  BlindRediscoveryResult result;
  result.benchmark_id = benchmark.id;
  result.description = benchmark.description;
  {
    std::vector<std::string> ids;
    ids.reserve(candidates.accepted.size() + candidates.rejected.size());
    for (const auto& candidate : candidates.accepted) ids.push_back(candidate.id);
    for (const auto& candidate : candidates.rejected) ids.push_back(candidate.id);
    std::sort(ids.begin(), ids.end());
    std::uint64_t hash = 1469598103934665603ULL;
    for (const auto& id : ids) {
      for (const unsigned char byte : id) {
        hash ^= byte;
        hash *= 1099511628211ULL;
      }
      hash ^= 0xffU;
      hash *= 1099511628211ULL;
    }
    std::ostringstream digest;
    digest << std::hex << hash;
    result.candidate_id_digest = digest.str();
  }
  result.graph_candidates = patterns.graph_candidates;
  result.compatible_edges = patterns.graph.size();
  result.pattern_candidates = patterns.pattern_candidates;
  result.retained_patterns = patterns.patterns.size();
  result.generated_candidates = candidates.raw_candidates;
  result.canonical_classes = candidates.accepted.size() + candidates.rejected.size();
  result.canonical_duplicates = candidates.duplicate_candidates;
  result.rejected_candidates = candidates.rejected.size();
  result.truncated = patterns.truncated;
  result.numerical_experiments = 0;

  const auto first = fixture.source_to_blind.find(benchmark.target.first_operator);
  const auto second = fixture.source_to_blind.find(benchmark.target.second_operator);
  const bool endpoints_visible = first != fixture.source_to_blind.end() && second != fixture.source_to_blind.end();
  const bool composition_found = endpoints_visible && std::any_of(
      patterns.graph.begin(), patterns.graph.end(), [&](const auto& edge) {
        return edge.inner == first->second && edge.outer == second->second;
      });
  const bool zero_found = endpoints_visible && std::any_of(
      patterns.patterns.begin(), patterns.patterns.end(), [&](const auto& pattern) {
        return pattern.type == patterns::PatternType::ZeroComposition &&
               pattern.operators.size() == 2 && pattern.operators[0] == first->second &&
               pattern.operators[1] == second->second;
      });
  const bool family_found = endpoints_visible && std::any_of(
      patterns.patterns.begin(), patterns.patterns.end(), [&](const auto& pattern) {
        return pattern.type == patterns::PatternType::OperatorFamily &&
               contains_operator_pair(pattern, first->second, second->second);
      });

  if (benchmark.negative_control || benchmark.target.kind == BlindTarget::Kind::NoForbiddenComposition) {
    if (composition_found) {
      result.outcome = BlindOutcome::FalsePositive;
      result.explanation = "forbidden type/near-miss composition was emitted by the structural graph";
    } else {
      result.outcome = BlindOutcome::NegativeControlPass;
      result.explanation = "the forbidden construction was not emitted";
    }
  } else if (benchmark.target.kind == BlindTarget::Kind::Composition) {
    if (composition_found) {
      result.outcome = BlindOutcome::StructuralEquivalent;
      result.discoveries.push_back("compose(" + second->second + "," + first->second + ")");
      result.explanation = "the hidden fact was matched by an external scorer against a visible typed composition";
    } else {
      result.outcome = BlindOutcome::Missed;
      result.explanation = "no target-shaped typed composition survived the blind mask";
    }
  } else if (benchmark.target.kind == BlindTarget::Kind::ZeroComposition) {
    if (zero_found) {
      result.outcome = BlindOutcome::Exact;
      result.discoveries.push_back("zero_compose(" + second->second + "," + first->second + ")");
      result.explanation = "a zero-composition pattern was recovered without numerical execution";
    } else if (composition_found) {
      result.outcome = BlindOutcome::Partial;
      result.discoveries.push_back("compose(" + second->second + "," + first->second + ")");
      result.explanation = "the composition was visible, but the hidden zero property was not recovered";
    } else {
      result.outcome = BlindOutcome::Missed;
      result.explanation = "neither the target composition nor its zero property was recovered";
    }
  } else if (benchmark.target.kind == BlindTarget::Kind::Relation) {
    if (family_found) {
      result.outcome = BlindOutcome::Partial;
      result.discoveries.push_back("family(" + first->second + "," + second->second + ")");
      result.explanation = "endpoint structure remained visible, but the hidden relation itself was not recovered";
    } else {
      result.outcome = BlindOutcome::Missed;
      result.explanation = "the hidden relation was not recovered from visible structural data";
    }
  }
  return result;
}

void accumulate_blind(BlindRediscoveryScorecard& score, const BlindRediscoveryResult& result) {
  score.graph_candidates += result.graph_candidates;
  score.compatible_edges += result.compatible_edges;
  score.patterns += result.retained_patterns;
  score.generated_candidates += result.generated_candidates;
  score.canonical_classes += result.canonical_classes;
  score.canonical_duplicates += result.canonical_duplicates;
  score.rejected_candidates += result.rejected_candidates;
  score.numerical_experiments += result.numerical_experiments;
  switch (result.outcome) {
    case BlindOutcome::Exact: ++score.exact; break;
    case BlindOutcome::StructuralEquivalent: ++score.structural; break;
    case BlindOutcome::Partial: ++score.partial; break;
    case BlindOutcome::Missed: ++score.missed; break;
    case BlindOutcome::FalsePositive: ++score.false_positive; break;
    case BlindOutcome::NegativeControlPass: ++score.negative_control_pass; break;
    case BlindOutcome::InvalidBenchmark: ++score.invalid_benchmarks; break;
  }
}

atlas::Atlas subset_atlas(const atlas::Atlas& source, size_t limit) {
  const auto all = source.all();
  std::set<std::string> kept;
  for (size_t i = 0; i < std::min(limit, all.size()); ++i) kept.insert(all[i]->id);
  std::set<std::string> hidden;
  for (const auto* op : all) if (!kept.contains(op->id)) hidden.insert(op->id);
  atlas::Atlas subset;
  for (const auto& space : source.spaces()) subset.add_space(space);
  for (const auto* original : all) {
    if (!kept.contains(original->id)) continue;
    auto op = *original;
    op.relations.erase(std::remove_if(op.relations.begin(), op.relations.end(),
                                      [&](const auto& relation) { return !kept.contains(relation.target_id); }),
                       op.relations.end());
    subset.add(std::move(op));
  }
  for (const auto& original : source.identities()) {
    if (references_any(original.left, hidden) || references_any(original.right, hidden)) continue;
    subset.add_identity(original);
  }
  return subset;
}

std::vector<std::string> canonical_classes(const synthesis::CandidateReport& report) {
  std::vector<std::string> result;
  result.reserve(report.accepted.size() + report.rejected.size());
  for (const auto& candidate : report.accepted) result.push_back(candidate.canonical_form);
  for (const auto& candidate : report.rejected) result.push_back(candidate.canonical_form);
  return result;
}

}  // namespace

BlindRediscoveryReport BlindRediscoveryHarness::run(
    const atlas::Atlas& source, const std::vector<BlindRediscoveryCase>& cases) const {
  BlindRediscoveryReport report;
  report.engine_knows_targets = false;
  for (const auto& benchmark : cases) {
    const auto fixture = mask_for_blind_search(source, benchmark);
    BlindRediscoveryResult result;
    if (fixture.leakage_events > 0) {
      result.benchmark_id = benchmark.id;
      result.description = benchmark.description;
      result.outcome = BlindOutcome::InvalidBenchmark;
      result.explanation = "declared hidden target information remained in the masked Atlas";
      report.score.leakage_events += fixture.leakage_events;
      ++report.score.invalid_benchmarks;
      report.results.push_back(std::move(result));
      continue;
    }
    const auto structural = patterns::PatternAnalyzer{}.analyze(fixture.atlas, benchmark.pattern_budget);
    const auto candidates = synthesis::CandidateSynthesizer{}.synthesize(fixture.atlas, structural);
    result = score_blind_result(benchmark, fixture, structural, candidates);
    accumulate_blind(report.score, result);
    report.results.push_back(std::move(result));
  }
  const int positive_cases = report.score.exact + report.score.structural + report.score.partial + report.score.missed;
  const int positive_hits = report.score.exact + report.score.structural + report.score.partial;
  const int negative_controls = report.score.negative_control_pass + report.score.false_positive;
  report.score.exact_rate = positive_cases == 0 ? 0.0 : static_cast<double>(report.score.exact) / positive_cases;
  report.score.structural_rate = positive_cases == 0 ? 0.0 : static_cast<double>(report.score.structural) / positive_cases;
  report.score.structural_recovery_rate = positive_cases == 0 ? 0.0 : static_cast<double>(report.score.exact + report.score.structural) / positive_cases;
  report.score.partial_rate = positive_cases == 0 ? 0.0 : static_cast<double>(report.score.partial) / positive_cases;
  report.score.miss_rate = positive_cases == 0 ? 0.0 : static_cast<double>(report.score.missed) / positive_cases;
  report.score.false_positive_rate = negative_controls == 0 ? 0.0 : static_cast<double>(report.score.false_positive) / negative_controls;
  report.score.negative_control_pass_rate = negative_controls == 0 ? 0.0 : static_cast<double>(report.score.negative_control_pass) / negative_controls;
  report.score.useful_signal_rate = positive_cases == 0 ? 0.0 : static_cast<double>(positive_hits) / positive_cases;
  report.score.recall = report.score.structural_recovery_rate;
  report.score.precision = report.score.exact + report.score.structural + report.score.false_positive == 0
                               ? 0.0
                               : static_cast<double>(report.score.exact + report.score.structural) /
                                     static_cast<double>(report.score.exact + report.score.structural + report.score.false_positive);
  report.score.false_discovery_rate = 1.0 - report.score.precision;
  return report;
}

std::string BlindRediscoveryHarness::export_text(const BlindRediscoveryReport& report) const {
  std::ostringstream out;
  out << "Target-blind rediscovery regression\n"
      << "Engine knows targets: " << (report.engine_knows_targets ? "yes" : "no") << "\n"
      << "Exact: " << report.score.exact << "\n"
      << "Structural: " << report.score.structural << "\n"
      << "Partial: " << report.score.partial << "\n"
      << "Missed: " << report.score.missed << "\n"
      << "False positives: " << report.score.false_positive << "\n"
      << "Negative controls passed: " << report.score.negative_control_pass << "\n"
      << "Invalid benchmarks: " << report.score.invalid_benchmarks << "\n"
      << "Leakage events: " << report.score.leakage_events << "\n"
      << "Graph candidates: " << report.score.graph_candidates << "\n"
      << "Compatible edges: " << report.score.compatible_edges << "\n"
      << "Retained patterns: " << report.score.patterns << "\n"
      << "Generated candidates: " << report.score.generated_candidates << "\n"
      << "Canonical classes: " << report.score.canonical_classes << "\n"
      << "Canonical duplicates: " << report.score.canonical_duplicates << "\n"
      << "Rejected candidates: " << report.score.rejected_candidates << "\n"
      << "Numerical experiments: " << report.score.numerical_experiments << "\n"
      << "Exact rate: " << report.score.exact_rate << "\n"
      << "Structural rate: " << report.score.structural_rate << "\n"
      << "Full structural recovery rate: " << report.score.structural_recovery_rate << "\n"
      << "Partial rate: " << report.score.partial_rate << "\n"
      << "Miss rate: " << report.score.miss_rate << "\n"
      << "False-positive rate: " << report.score.false_positive_rate << "\n"
      << "Negative-control pass rate: " << report.score.negative_control_pass_rate << "\n"
      << "Useful signal rate (includes partial): " << report.score.useful_signal_rate << "\n"
      << "Precision: " << report.score.precision << "\n"
      << "Deprecated recall compatibility field: " << report.score.recall << "\n";
  for (const auto& result : report.results) {
    out << result.benchmark_id << ": " << to_string(result.outcome) << " — " << result.explanation << "\n";
    out << "  candidate_id_digest: " << result.candidate_id_digest << "\n";
    for (const auto& discovery : result.discoveries) out << "  discovery: " << discovery << "\n";
  }
  return out.str();
}

std::string BlindRediscoveryHarness::export_json(const BlindRediscoveryReport& report) const {
  std::ostringstream out;
  out << "{\"engine_knows_targets\":" << (report.engine_knows_targets ? "true" : "false")
      << ",\"exact\":" << report.score.exact
      << ",\"structural\":" << report.score.structural
      << ",\"partial\":" << report.score.partial
      << ",\"missed\":" << report.score.missed
      << ",\"false_positive\":" << report.score.false_positive
      << ",\"negative_control_pass\":" << report.score.negative_control_pass
      << ",\"invalid_benchmarks\":" << report.score.invalid_benchmarks
      << ",\"leakage_events\":" << report.score.leakage_events
      << ",\"generated_candidates\":" << report.score.generated_candidates
      << ",\"canonical_classes\":" << report.score.canonical_classes
      << ",\"canonical_duplicates\":" << report.score.canonical_duplicates
      << ",\"numerical_experiments\":" << report.score.numerical_experiments
      << ",\"exact_rate\":" << report.score.exact_rate
      << ",\"structural_rate\":" << report.score.structural_rate
      << ",\"structural_recovery_rate\":" << report.score.structural_recovery_rate
      << ",\"partial_rate\":" << report.score.partial_rate
      << ",\"miss_rate\":" << report.score.miss_rate
      << ",\"false_positive_rate\":" << report.score.false_positive_rate
      << ",\"negative_control_pass_rate\":" << report.score.negative_control_pass_rate
      << ",\"useful_signal_rate\":" << report.score.useful_signal_rate
      << ",\"precision\":" << report.score.precision
      << ",\"recall\":" << report.score.recall << "}";
  return out.str();
}
