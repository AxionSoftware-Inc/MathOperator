namespace {

std::string category_for(const synthesis::OperatorCandidate& candidate) {
  if (candidate.construction_rule.find("compose") != std::string::npos)
    return "new composition candidate";
  if (!candidate.lineage.source_gaps.empty()) return "missing-role completion";
  if (!candidate.lineage.abstractions.empty()) return "operator-family unification";
  return "unclear";
}

std::string join(const std::vector<std::string>& values, const std::string& separator = ", ") {
  std::ostringstream out;
  for (size_t index = 0; index < values.size(); ++index) {
    if (index) out << separator;
    out << values[index];
  }
  return out.str();
}

std::string signature_text(const atlas::OperatorSignature& signature) {
  return signature.domain.id + " -> " + signature.codomain.id +
         " | order=" + std::to_string(signature.differential_order) +
         " | linear=" + (signature.linear ? "true" : "false") +
         " | local=" + (signature.local ? "true" : "false");
}

bool already_evaluated(const CampaignReport& report, const std::string& id) {
  return std::any_of(report.evaluations.begin(), report.evaluations.end(),
                     [&](const auto& evaluation) { return evaluation.candidate_id == id; });
}

void merge_candidate(std::vector<synthesis::OperatorCandidate>& candidates,
                     synthesis::OperatorCandidate candidate) {
  if (std::none_of(candidates.begin(), candidates.end(),
                   [&](const auto& existing) { return existing.id == candidate.id; })) {
    candidates.push_back(std::move(candidate));
  }
}

std::string frontier_bucket(const synthesis::OperatorCandidate& candidate) {
  const auto& signature = candidate.signature;
  return candidate.construction_rule + "|" + signature.domain.id + "->" + signature.codomain.id +
         "|order=" + std::to_string(signature.differential_order) +
         "|in=" + std::to_string(static_cast<int>(signature.input_kind)) +
         "|out=" + std::to_string(static_cast<int>(signature.output_kind)) +
         "|linear=" + (signature.linear ? "1" : "0") +
         "|local=" + (signature.local ? "1" : "0");
}

synthesis::CandidateReport bounded_candidate_frontier(const synthesis::CandidateReport& generated,
                                                       size_t limit, int& pruned) {
  if (generated.accepted.size() <= limit) return generated;
  synthesis::CandidateReport result;
  result.rejected = generated.rejected;
  if (limit == 0) {
    pruned += static_cast<int>(generated.accepted.size());
    return result;
  }
  std::map<std::string, std::vector<synthesis::OperatorCandidate>> buckets;
  for (const auto& candidate : generated.accepted) buckets[frontier_bucket(candidate)].push_back(candidate);
  for (auto& [_, bucket] : buckets) {
    std::sort(bucket.begin(), bucket.end(), [](const auto& left, const auto& right) {
      if (left.score.total() != right.score.total()) return left.score.total() > right.score.total();
      if (left.interestingness.total() != right.interestingness.total())
        return left.interestingness.total() > right.interestingness.total();
      return left.canonical_form < right.canonical_form;
    });
  }
  size_t depth = 0;
  while (result.accepted.size() < limit) {
    bool added = false;
    for (auto& [_, bucket] : buckets) {
      if (depth >= bucket.size()) continue;
      result.accepted.push_back(bucket[depth]);
      added = true;
      if (result.accepted.size() == limit) break;
    }
    if (!added) break;
    ++depth;
  }
  pruned += static_cast<int>(generated.accepted.size() - result.accepted.size());
  return result;
}

void append_unique(std::vector<std::string>& values, const std::string& value) {
  if (std::find(values.begin(), values.end(), value) == values.end()) values.push_back(value);
}

bool make_numeric_input(const atlas::OperatorSignature& signature, int resolution,
                        numerics::NumericObject& input) {
  numerics::Grid grid{3, resolution, resolution, resolution, 1.0 / std::max(1, resolution - 1)};
  if (signature.input_kind == atlas::ObjectKind::Scalar) {
    input = numerics::scalar_grid(grid, [](double x, double y, double z) { return x * x + y + z * z; });
    return true;
  }
  if (signature.input_kind == atlas::ObjectKind::Vector) {
    input.kind = numerics::NumericObject::Kind::Vector;
    input.grid = grid;
    input.components = 3;
    input.values.resize(grid.nx * grid.ny * grid.nz * 3);
    for (int z = 0; z < grid.nz; ++z) {
      for (int y = 0; y < grid.ny; ++y) {
        for (int x = 0; x < grid.nx; ++x) {
          const auto index = ((z * grid.ny + y) * grid.nx + x) * 3;
          input.values[index] = x * grid.step;
          input.values[index + 1] = y * grid.step;
          input.values[index + 2] = z * grid.step;
        }
      }
    }
    return true;
  }
  return false;
}

std::string false_interest_reason(const atlas::Atlas& atlas,
                                  const synthesis::OperatorCandidate& candidate) {
  std::string reason;
  const auto semantic = synthesis::compare_semantics(candidate.expression, atlas);
  if (semantic.equivalent) return semantic.explanation;
  if (synthesis::is_trivial(candidate.expression, atlas, &reason)) return reason;
  if (candidate.expression && candidate.expression->kind == atlas::Expression::Kind::Composition) {
    for (const auto& identity : atlas.identities()) {
      if (!identity.executable_equality) continue;
      if (identity.left && synthesis::canonical(identity.left) == candidate.canonical_form &&
          identity.right && identity.right->kind == atlas::Expression::Kind::OperatorReference &&
          atlas.find(identity.right->value)) {
        return "known operator recovery: " + identity.right->value;
      }
    }
  }
  if (candidate.signature.input_kind == atlas::ObjectKind::Unknown ||
      candidate.signature.output_kind == atlas::ObjectKind::Unknown)
    return "unsupported abstraction: object kind is unknown";
  if (!candidate.expression || candidate.lineage.source_patterns.empty()) return "repackaging: missing construction lineage";
  if (candidate.expression->kind == atlas::Expression::Kind::Composition && candidate.expression->children.size() == 2) {
    for (const auto& child : candidate.expression->children) {
      if (child && child->kind == atlas::Expression::Kind::OperatorReference &&
          (child->value == "la.identity" || child->value == "op.identity.scalar.r3"))
        return "identity wrapper";
      if (child && child->kind == atlas::Expression::Kind::OperatorReference &&
          (child->value == "la.zero" || child->value == "form.zero" || child->value == "discrete.zero" ||
           child->value.rfind("op.zero.", 0) == 0))
        return "trivial zero-operator wrapper";
    }
  }
  return {};
}

void add_numeric_stress(const atlas::Atlas& atlas, const synthesis::OperatorCandidate& candidate,
                        EvaluationReport& evaluation, int& experiment_counter, int max_experiments) {
  if (experiment_counter >= max_experiments) return;
  bool all_supported = true;
  bool any_supported = false;
  for (const int resolution : {8, 16, 32}) {
    if (experiment_counter >= max_experiments) break;
    Experiment experiment;
    experiment.id = "E-multiresolution-" + candidate.id + "-" + std::to_string(resolution);
    experiment.candidate_id = candidate.id;
    experiment.parameters = "resolution=" + std::to_string(resolution);
    experiment.type = ExperimentType::Numerical;
    numerics::NumericObject input;
    const bool input_supported = make_numeric_input(candidate.signature, resolution, input);
    const auto result = input_supported
                            ? numerics::NumericalExecutor{}.apply(candidate.expression, input, atlas)
                            : numerics::ExecutionResult{};
    experiment.status = result.supported ? ExperimentStatus::Pass : ExperimentStatus::Unsupported;
    experiment.generated_cases.push_back("resolution=" + std::to_string(resolution));
    experiment.evidence.push_back({experiment.id, "numerical_checked", result.backend, "0.25",
                                   "2026-08-15", candidate.canonical_form,
                                   result.supported ? "supported" : result.reason, "", -1});
    evaluation.experiments.push_back(std::move(experiment));
    ++experiment_counter;
    any_supported |= result.supported;
    all_supported &= result.supported;
  }
  if (all_supported && any_supported) {
    evaluation.scores.numerical_stability = 1.0;
    evaluation.epistemic_status = "numerically_supported_multiresolution";
  } else if (any_supported) {
    evaluation.scores.numerical_stability = 0.5;
  } else {
    evaluation.state = CandidateState::Unknown;
    evaluation.epistemic_status = "unsupported_numerical_backend";
    evaluation.failure_reason = "multiresolution numerical executor does not support this signature";
  }
}

}  // namespace
