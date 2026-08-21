const char* to_string(CampaignMode mode) {
  switch (mode) {
    case CampaignMode::Rediscovery: return "rediscovery";
    case CampaignMode::BlindRediscovery: return "blind_rediscovery";
    case CampaignMode::StructuralExploration: return "structural_exploration";
    case CampaignMode::FailureDriven: return "failure_driven";
    case CampaignMode::SchemaDiscovery: return "schema_discovery";
    case CampaignMode::LeadFalsification: return "lead_falsification";
    case CampaignMode::ProblemDriven: return "problem_driven";
    case CampaignMode::DeepOpenDiscovery: return "deep_open_discovery";
    case CampaignMode::AxiomaticOpenDiscovery: return "axiomatic_open_discovery";
    case CampaignMode::UnknownStructureDiscovery: return "unknown_structure_discovery";
  }
  return "unknown";
}

const char* to_string(ActionType type) {
  switch (type) {
    case ActionType::InspectPattern: return "inspect_pattern";
    case ActionType::GeneralizePattern: return "generalize_pattern";
    case ActionType::InspectGap: return "inspect_gap";
    case ActionType::InspectMetaPattern: return "inspect_meta_pattern";
    case ActionType::PredictMissingRole: return "predict_missing_role";
    case ActionType::InduceSchema: return "induce_schema";
    case ActionType::TestSchema: return "test_schema";
    case ActionType::CompleteSchema: return "complete_schema";
    case ActionType::SearchClosure: return "search_closure";
    case ActionType::HypothesizeInvariant: return "hypothesize_invariant";
    case ActionType::TestCommutator: return "test_commutator";
    case ActionType::MapValidityRegion: return "map_validity_region";
    case ActionType::GeneralizeViaCorrection: return "generalize_via_correction";
    case ActionType::AnalyzeResidual: return "analyze_residual";
    case ActionType::SynthesizeCorrection: return "synthesize_correction";
    case ActionType::TestGeneralizedIdentity: return "test_generalized_identity";
    case ActionType::SynthesizeCandidate: return "synthesize_candidate";
    case ActionType::EvaluateCandidate: return "evaluate_candidate";
    case ActionType::DeepenCandidate: return "deepen_candidate";
    case ActionType::SearchCounterexample: return "search_counterexample";
    case ActionType::RunBenchmark: return "run_benchmark";
    case ActionType::ComparePatterns: return "compare_patterns";
    case ActionType::RevisitInconclusive: return "revisit_inconclusive";
    case ActionType::InspectGeometry: return "inspect_geometry";
    case ActionType::TestBoundary: return "test_boundary";
    case ActionType::TestRegularity: return "test_regularity";
    case ActionType::SearchDecisiveCounterexample: return "search_decisive_counterexample";
  }
  return "unknown";
}

bool ResearchMemory::has(const std::string& hash) const {
  for (const auto& bucket : {discovered_patterns, abstractions, gaps, generated_candidates,
                             rejected_candidates, counterexamples, experiments, reports,
                             decisions, failed_constructions, successful_constructions,
                             benchmark_history, false_interest_cases, unresolved_questions}) {
    if (std::find(bucket.begin(), bucket.end(), hash) != bucket.end()) return true;
  }
  return false;
}

void ResearchMemory::remember(std::vector<std::string>& bucket, const std::string& hash) {
  if (!has(hash)) bucket.push_back(hash);
}

static const std::vector<std::pair<const char*, std::vector<std::string> ResearchMemory::*>> memory_buckets{
    {"pattern", &ResearchMemory::discovered_patterns},
    {"abstraction", &ResearchMemory::abstractions},
    {"gap", &ResearchMemory::gaps},
    {"candidate", &ResearchMemory::generated_candidates},
    {"rejected", &ResearchMemory::rejected_candidates},
    {"counterexample", &ResearchMemory::counterexamples},
    {"experiment", &ResearchMemory::experiments},
    {"report", &ResearchMemory::reports},
    {"decision", &ResearchMemory::decisions},
    {"failed", &ResearchMemory::failed_constructions},
    {"success", &ResearchMemory::successful_constructions},
    {"benchmark", &ResearchMemory::benchmark_history},
    {"false_interest", &ResearchMemory::false_interest_cases},
    {"unresolved", &ResearchMemory::unresolved_questions}};

static bool write_memory(std::ofstream& out, const ResearchMemory& memory) {
  out << "OPFORGE_MEMORY_V0.3\n";
  for (const auto& [name, member] : memory_buckets) {
    for (const auto& value : memory.*member) out << name << "|" << value << "\n";
  }
  return true;
}

bool ResearchMemory::save(const std::string& path) const {
  std::ofstream out(path);
  return out && write_memory(out, *this);
}

ResearchMemory ResearchMemory::load(const std::string& path) {
  ResearchMemory memory;
  std::ifstream in(path);
  std::string line;
  while (std::getline(in, line)) {
    const auto split = line.find('|');
    if (split == std::string::npos) continue;
    const auto name = line.substr(0, split);
    const auto value = line.substr(split + 1);
    for (const auto& [bucket, member] : memory_buckets) {
      if (name == bucket) (memory.*member).push_back(value);
    }
  }
  return memory;
}

bool ResearchOrchestrator::save_checkpoint(const std::string& path, const CampaignState& state,
                                           const ResearchMemory& memory) const {
  std::ofstream out(path);
  if (!out) return false;
  out << "OPFORGE_CHECKPOINT_V0.3\n"
      << "campaign|" << state.id << "\n"
      << "cycle|" << state.cycle << "\n"
      << "actions|" << state.actions_executed << "\n"
      << "mode|" << to_string(state.mode) << "\n"
      << "atlas_snapshot|" << state.atlas_snapshot << "\n"
      << "search_contract|" << (state.search_contract_initialized ? "initialized" : "unset") << "\n"
      << "numerical_verification|" << (state.numerical_verification_enabled ? "true" : "false") << "\n"
      << "numeric_diagnostics|" << (state.numeric_diagnostics_enabled ? "true" : "false") << "\n"
      << "max_candidate_leads|" << state.max_candidate_leads << "\n"
      << "max_composition_checks|" << state.pattern_budget.max_composition_checks << "\n"
      << "max_graph_edges|" << state.pattern_budget.max_graph_edges << "\n"
      << "max_patterns|" << state.pattern_budget.max_patterns << "\n";
  return write_memory(out, memory);
}

std::pair<CampaignState, ResearchMemory> ResearchOrchestrator::load_checkpoint(const std::string& path) const {
  CampaignState state;
  ResearchMemory memory;
  std::ifstream in(path);
  std::string line;
  bool memory_section = false;
  while (std::getline(in, line)) {
    if (line == "OPFORGE_MEMORY_V0.1" || line == "OPFORGE_MEMORY_V0.2" || line == "OPFORGE_MEMORY_V0.3") {
      memory_section = true;
      continue;
    }
    const auto split = line.find('|');
    if (split == std::string::npos) continue;
    const auto key = line.substr(0, split);
    const auto value = line.substr(split + 1);
    if (memory_section) {
      for (const auto& [bucket, member] : memory_buckets) {
        if (key == bucket) (memory.*member).push_back(value);
      }
    } else if (key == "campaign") {
      state.id = value;
    } else if (key == "cycle") {
      state.cycle = std::stoi(value);
    } else if (key == "actions") {
      state.actions_executed = std::stoi(value);
    } else if (key == "atlas_snapshot") {
      state.atlas_snapshot = value;
    } else if (key == "search_contract") {
      state.search_contract_initialized = value == "initialized";
    } else if (key == "numerical_verification") {
      state.numerical_verification_enabled = value == "true";
    } else if (key == "numeric_diagnostics") {
      state.numeric_diagnostics_enabled = value == "true";
    } else if (key == "max_candidate_leads") {
      state.max_candidate_leads = static_cast<size_t>(std::stoul(value));
    } else if (key == "max_composition_checks") {
      state.pattern_budget.max_composition_checks = static_cast<size_t>(std::stoul(value));
    } else if (key == "max_graph_edges") {
      state.pattern_budget.max_graph_edges = static_cast<size_t>(std::stoul(value));
    } else if (key == "max_patterns") {
      state.pattern_budget.max_patterns = static_cast<size_t>(std::stoul(value));
    } else if (key == "mode") {
      if (value == "rediscovery") state.mode = CampaignMode::Rediscovery;
      else if (value == "blind_rediscovery") state.mode = CampaignMode::BlindRediscovery;
      else if (value == "failure_driven") state.mode = CampaignMode::FailureDriven;
      else if (value == "schema_discovery") state.mode = CampaignMode::SchemaDiscovery;
      else if (value == "lead_falsification") state.mode = CampaignMode::LeadFalsification;
      else if (value == "problem_driven") state.mode = CampaignMode::ProblemDriven;
      else if (value == "deep_open_discovery") state.mode = CampaignMode::DeepOpenDiscovery;
      else if (value == "axiomatic_open_discovery") state.mode = CampaignMode::AxiomaticOpenDiscovery;
      else if (value == "unknown_structure_discovery") state.mode = CampaignMode::UnknownStructureDiscovery;
      else state.mode = CampaignMode::StructuralExploration;
    }
  }
  return {state, std::move(memory)};
}
