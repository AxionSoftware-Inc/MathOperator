ScalingReport ScalingRegression::run(const atlas::Atlas& source, size_t medium_operator_count) const {
  const std::vector<std::pair<std::string, atlas::Atlas>> fixtures = {
      {"small-seed", atlas::make_vector_calculus_seed()},
      {"new-approximately-50-operator-subset", subset_atlas(source, medium_operator_count)},
      {"full-atlas", source}};
  ScalingReport report;
  for (const auto& [label, fixture] : fixtures) {
    const auto start = std::chrono::steady_clock::now();
    patterns::PatternBudget budget;
    budget.max_composition_checks = 200000;
    budget.max_graph_edges = 20000;
    budget.max_patterns = 20000;
    const auto structural = patterns::PatternAnalyzer{}.analyze(fixture, budget);
    const auto candidates = synthesis::CandidateSynthesizer{}.synthesize(fixture, structural);
    const auto classes = canonical_classes(candidates);
    research::CampaignConfig config;
    config.campaign_id = "C-scaling-" + label;
    config.atlas_snapshot = "scientific-regression-v1-" + label;
    config.mode = research::CampaignMode::StructuralExploration;
    config.budget = {1, 40, 0, 60000};
    config.pattern_budget = budget;
    config.max_candidate_leads = 64;
    config.enable_numerical_verification = false;
    config.run_numeric_diagnostics = false;
    const auto campaign = research::ResearchOrchestrator{}.run(fixture, config);
    ScalingRun run;
    run.id = "scale-" + label;
    run.label = label;
    run.operators = fixture.all().size();
    run.spaces = fixture.spaces().size();
    run.compatible_edges = structural.graph.size();
    run.raw_candidate_count = candidates.raw_candidates;
    run.canonical_classes = classes.size();
    run.canonical_duplicates = candidates.duplicate_candidates;
    run.rejected_candidates = candidates.rejected.size();
    run.pruned_candidates = campaign.pruned_candidates;
    run.maximum_retained_frontier = config.max_candidate_leads;
    run.numerical_experiments = campaign.numerical_experiments;
    run.truncated = structural.truncated || campaign.pruned_candidates > 0;
    run.runtime_ms = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - start).count();
    report.runs.push_back(std::move(run));
  }
  return report;
}

std::string ScalingRegression::export_text(const ScalingReport& report) const {
  std::ostringstream out;
  out << "Search-explosion scaling regression\n";
  for (const auto& run : report.runs) {
    out << run.id << " label=" << run.label
        << " operators=" << run.operators
        << " spaces=" << run.spaces
        << " compatible_edges=" << run.compatible_edges
        << " raw_candidates=" << run.raw_candidate_count
        << " canonical_classes=" << run.canonical_classes
        << " canonical_duplicates=" << run.canonical_duplicates
        << " rejected=" << run.rejected_candidates
        << " pruned=" << run.pruned_candidates
        << " maximum_retained_frontier=" << run.maximum_retained_frontier
        << " runtime_ms=" << run.runtime_ms
        << " numerical_experiments=" << run.numerical_experiments
        << " truncated=" << (run.truncated ? "yes" : "no") << "\n";
  }
  return out.str();
}

std::string ScalingRegression::export_json(const ScalingReport& report) const {
  std::ostringstream out;
  out << "{\"runs\":[";
  for (size_t i = 0; i < report.runs.size(); ++i) {
    if (i) out << ',';
    const auto& run = report.runs[i];
    out << "{\"id\":\"" << run.id << "\",\"operators\":" << run.operators
        << ",\"spaces\":" << run.spaces
        << ",\"compatible_edges\":" << run.compatible_edges
        << ",\"raw_candidates\":" << run.raw_candidate_count
        << ",\"canonical_classes\":" << run.canonical_classes
        << ",\"canonical_duplicates\":" << run.canonical_duplicates
        << ",\"rejected\":" << run.rejected_candidates
        << ",\"pruned\":" << run.pruned_candidates
        << ",\"maximum_retained_frontier\":" << run.maximum_retained_frontier
        << ",\"runtime_ms\":" << run.runtime_ms
        << ",\"numerical_experiments\":" << run.numerical_experiments
        << ",\"truncated\":" << (run.truncated ? "true" : "false") << "}";
  }
  out << "]}";
  return out.str();
}

std::vector<BlindRediscoveryCase> default_blind_rediscovery_cases() {
  using Kind = atlas::RelationKind;
  const auto key = [](const std::string& source, Kind kind, const std::string& target) {
    return relation_key(source, kind, target);
  };
  std::vector<BlindRediscoveryCase> cases;
  cases.push_back({"blind_laplacian_composition", "Laplacian-like composition with target operator and identities hidden",
                   {"id.vector.grad_div_laplacian", "atlas.identity.laplacian"},
                   {key("op.gradient", Kind::Factorization, "op.laplacian"),
                    key("op.divergence", Kind::Factorization, "op.laplacian")},
                   {"op.laplacian"},
                   {BlindTarget::Kind::Composition, "op.gradient", "op.divergence", Kind::RelatedTo}});
  cases.push_back({"blind_curl_gradient_zero", "Zero-composition fact with its identity hidden",
                   {"id.vector.curl_grad_zero"}, {}, {},
                   {BlindTarget::Kind::ZeroComposition, "op.gradient", "op.curl.3d", Kind::RelatedTo}});
  cases.push_back({"blind_exterior_nilpotence", "Nilpotence-style fact with duplicate identities hidden",
                   {"id.forms.d_squared", "atlas.identity.exterior_square"}, {}, {},
                   {BlindTarget::Kind::ZeroComposition, "form.exterior_derivative", "form.exterior_derivative", Kind::RelatedTo}});
  cases.push_back({"blind_projection_decomposition", "Decomposition relation and semantic identity hidden",
                   {"id.linear.symmetric_skew"}, {key("la.symmetric_projection", Kind::Decomposition, "la.skew_projection")}, {},
                   {BlindTarget::Kind::Relation, "la.symmetric_projection", "la.skew_projection", Kind::Decomposition}});
  cases.push_back({"blind_fourier_correspondence", "Transform correspondence hidden from the structural search",
                   {"id.transform.convolution_theorem"}, {key("transform.convolution", Kind::TransformCorrespondence, "transform.fourier")}, {},
                   {BlindTarget::Kind::Relation, "transform.convolution", "transform.fourier", Kind::TransformCorrespondence}});
  cases.push_back({"blind_continuous_discrete_analogy", "Continuous/discrete bridge hidden",
                   {"id.discrete.continuous_gradient"}, {key("op.gradient", Kind::DiscreteAnalog, "discrete.gradient")}, {},
                   {BlindTarget::Kind::Relation, "op.gradient", "discrete.gradient", Kind::DiscreteAnalog}});
  cases.push_back({"negative_type_incompatible", "Gradient composed with gradient must not be emitted",
                   {}, {}, {},
                   {BlindTarget::Kind::NoForbiddenComposition, "op.gradient", "op.gradient", Kind::RelatedTo}, true});
  cases.push_back({"negative_near_miss", "Divergence composed with divergence must not be emitted",
                   {}, {}, {},
                   {BlindTarget::Kind::NoForbiddenComposition, "op.divergence", "op.divergence", Kind::RelatedTo}, true});
  cases.push_back({"negative_missing_prerequisite", "A hidden divergence prerequisite must prevent the composition",
                   {}, {}, {"op.divergence"},
                   {BlindTarget::Kind::NoForbiddenComposition, "op.gradient", "op.divergence", Kind::RelatedTo}, true});
  return cases;
}
