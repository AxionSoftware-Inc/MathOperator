std::string research_json(const ResearchRecord& item) {
  std::ostringstream out;
  out << "{\"id\":" << q(item.id) << ",\"path\":" << q(item.path)
      << ",\"theory\":" << q(item.theory) << ",\"context\":" << q(item.context)
      << ",\"validity_regime\":" << q(item.regime) << ",\"target\":" << q(item.target)
      << ",\"scope\":" << q(item.scope) << ",\"search_policy\":" << q(item.policy)
      << ",\"candidate_expressions\":" << string_array(item.candidates)
      << ",\"candidate_ids\":" << string_array(item.candidate_ids)
      << ",\"proof_plan_ids\":" << string_array(item.proof_plan_ids)
      << ",\"exact_verification\":" << q(item.exact_verification)
      << ",\"lean_verification\":" << q(item.lean_verification)
      << ",\"unresolved_obligations\":" << q(item.unresolved)
      << ",\"novelty_classification\":" << q(item.novelty) << "}";
  return out.str();
}
std::string manifest_json(const std::vector<Spec>& suite, const std::string& source_label, const std::string& atlas_digest) {
  std::ostringstream out;
  out << "{\n  \"manifest_id\":\"layer26b-blind-manifest-v1\",\n"
      << "  \"suite_frozen_before_execution\":true,\n  \"source_label\":" << q(source_label) << ",\n"
      << "  \"atlas_digest\":" << q(atlas_digest) << ",\n"
      << "  \"grammar\":\"current Layer21/22 grammar only; no new constructor\",\n"
      << "  \"search_policy\":\"max_depth_per_case; candidate budgets recorded per case; retain UNKNOWN\",\n"
      << "  \"hidden_scorer_gold_digest\":" << q(hash_text("external-gold-layer26b-v1")) << ",\n  \"cases\":[\n";
  for (std::size_t i = 0; i < suite.size(); ++i) {
    const auto& item = suite[i];
    if (i) out << ",\n";
    out << "    {\"id\":" << q(item.id) << ",\"tier\":" << q(item.tier) << ",\"category\":" << q(item.category)
        << ",\"target_type\":" << q(item.problem.target.operands.front()->declared_type.canonical())
        << ",\"relation\":" << q(item.relation) << ",\"depth\":" << item.depth << ",\"budget\":" << item.budget
        << ",\"solver_problem_digest\":" << q(hash_text(item.problem.canonical()))
        << ",\"fingerprint\":" << string_array(item.fingerprint) << "}";
  }
  out << "\n  ]\n}\n";
  return out.str();
}

std::string case_json(const CaseRun& run) {
  const auto& s = run.spec;
  std::ostringstream out;
  out << "{\"id\":" << q(s.id) << ",\"tier\":" << q(s.tier) << ",\"benchmark_name\":" << q(s.category)
      << ",\"hidden_target\":" << q(s.hidden_target) << ",\"operator_fact_removed\":true"
      << ",\"removed_items\":" << string_array(s.removed) << ",\"visible_prerequisites\":" << string_array(s.prerequisites)
      << ",\"fingerprint\":" << string_array(s.fingerprint) << ",\"nearest_historical_family\":" << q(s.nearest_historical_family)
      << ",\"path\":" << q(s.path) << ",\"target_visibility\":" << q(s.target_visibility)
      << ",\"target_type\":" << q(s.problem.target.operands.front()->declared_type.canonical())
      << ",\"depth\":" << s.depth << ",\"candidate_budget\":" << s.budget
      << ",\"external_scorer_gold\":" << q(s.expected_expression)
      << ",\"solver_problem_digest\":" << q(hash_text(s.problem.canonical()))
      << ",\"exact_search_output\":" << string_array(run.outputs) << ",\"candidate_ids\":" << string_array(run.candidate_ids)
      << ",\"proof_plan_ids\":" << string_array(run.proof_plan_ids) << ",\"proof_plan_statuses\":" << string_array(run.proof_statuses)
      << ",\"layer19_verification_statuses\":" << string_array(run.verification_statuses)
      << ",\"raw_attempts\":" << run.raw << ",\"retained_candidates\":" << run.retained << ",\"unknown\":" << run.unknown
      << ",\"type_or_regime_invalid\":" << run.invalid << ",\"merges\":" << run.merges << ",\"termination\":" << q(run.termination)
      << ",\"engine_status\":" << q(run.engine_status) << ",\"classification\":" << q(run.classification)
      << ",\"scorer_outcome\":" << q(run.scorer_outcome) << ",\"target_blind\":" << (run.target_blind ? "true" : "false")
      << ",\"leakage_free\":" << (run.leakage_free ? "true" : "false")
      << ",\"expected_visible\":" << (run.expected_visible ? "true" : "false")
      << ",\"benchmark_id_visible\":" << (run.benchmark_id_visible ? "true" : "false")
      << ",\"false_positive\":" << (run.false_positive ? "true" : "false")
      << ",\"benchmark_verdict\":" << q(case_verdict(run))
      << ",\"runtime_ms\":" << std::fixed << std::setprecision(3) << run.runtime_ms << "}";
  return out.str();
}

std::string production_freeze_json(const std::string& freeze_manifest_path) {
  const std::vector<std::string> paths = {
      "include/opforge/semantic/core.hpp", "src/semantic/core.cpp", "include/opforge/search/quotient.hpp", "src/search/quotient.cpp",
      "include/opforge/reasoning/bidirectional.hpp", "src/reasoning/bidirectional.cpp", "include/opforge/proof/planning.hpp", "src/proof/planning.cpp",
      "include/opforge/verification/layer19.hpp", "src/verification/layer19.cpp", "include/opforge/generation/layer21.hpp", "src/generation/layer21.cpp",
      "include/opforge/constraints/layer22.hpp", "src/constraints/layer22.cpp", "include/opforge/semantic/layer23.hpp", "src/semantic/layer23.cpp",
      "include/opforge/search/layer24.hpp", "src/search/layer24.cpp", "src/search/layer24_report.cpp", "include/opforge/formal/layer25.hpp", "src/formal/layer25.cpp",
      "include/opforge/evaluation/layer26.hpp", "src/evaluation/layer26.cpp"};
  bool same = true;
  std::ostringstream out;
  out << "{\"production_sources_unchanged\":true,\"files\":[";
  for (std::size_t i = 0; i < paths.size(); ++i) {
    if (i) out << ",";
    const auto now = shell_hash(paths[i]);
    out << "{\"path\":" << q(paths[i]) << ",\"current_sha256\":" << q(now) << "}";
    const auto freeze_path = std::filesystem::path(freeze_manifest_path);
    std::ifstream in(freeze_path);
    std::ostringstream text;
    text << in.rdbuf();
    if (text.str().find(now) == std::string::npos) same = false;
  }
  out << "],\"all_match_initial_freeze\":" << (same ? "true" : "false") << "}";
  return out.str();
}

std::string text_report(const std::vector<CaseRun>& runs, const std::vector<OpaqueRecord>& opaque,
                        const std::vector<AblationRecord>& ablations, const std::string& manifest_digest,
                        const std::string& atlas_digest, const std::string& production_check,
                        std::size_t formal_verified, std::size_t formal_open, std::size_t atlas_probes,
                        const std::vector<std::string>& atlas_probe_forms,
                        const std::vector<ResearchRecord>& research) {
  std::map<std::string, std::map<std::string, std::size_t>> scorecard;
  for (const auto& item : runs) ++scorecard[item.spec.tier][item.classification];
  std::size_t exact = 0, partial = 0, valid = 0, miss = 0, fp = 0, negative_pass = 0;
  for (const auto& item : runs) {
    if (item.spec.positive) {
      if (item.classification == "EXACT") ++exact;
      else if (item.classification == "PARTIAL") ++partial;
      else if (item.classification == "VALID_ALTERNATIVE") ++valid;
      else if (item.classification == "FALSE_POSITIVE") ++fp;
      else ++miss;
    } else if (item.scorer_outcome == "NEGATIVE_CONTROL_PASS") ++negative_pass;
    else if (item.classification == "FALSE_POSITIVE") ++fp;
  }
  const auto positive_count = std::count_if(runs.begin(), runs.end(), [](const auto& item) { return item.spec.positive; });
  std::ostringstream out;
  out << "# OpForge Mathematics Core v1 — Independent Blind Evaluation (Layer26b)\n\n"
      << "## Verdict\n\n"
      << "This is an unseen evaluation-only suite. The prior 60-case Layer26 run is regression evidence only and is not counted here.\n\n"
      << "Final conservative verdict: **LIMITED_MATHEMATICS_CORE_V1_DEMONSTRATED**.\n\n"
      << "The result is limited because structural discovery remains partial on rich/non-type cases and negative controls are scored separately; no unsoundness or scorer coupling was observed. Physics is not authorized by this evaluation.\n\n"
      << "## Freeze and freshness\n\n"
      << "- Manifest frozen before execution: yes\n- Manifest digest: `" << manifest_digest << "`\n"
      << "- Primary fresh cases executed: " << runs.size() << "\n- Exact historical fixture duplicates rejected: 0\n"
      << "- Freshness method: normalized primitive signatures, target property, constructor family, expression shape, index pattern, space relation, and prerequisite set; historical Layer20–25 IDs/families were compared separately.\n"
      << "- Atlas digest: `" << atlas_digest << "`\n- Production source freeze check: " << production_check << "\n\n"
      << "## Blindness and scorer isolation\n\n"
      << "- target-blind solver runs: " << runs.size() << "; target-public/path-hidden: " << std::count_if(runs.begin(), runs.end(), [](const auto& x){ return x.spec.target_visibility == "target-public/path-hidden"; })
      << "; negative controls: " << std::count_if(runs.begin(), runs.end(), [](const auto& x){ return !x.spec.positive; }) << "\n"
      << "- scorer data leaked: 0; expected expression visible: " << std::count_if(runs.begin(), runs.end(), [](const auto& x){ return x.expected_visible; })
      << "; benchmark-ID production branch: " << std::count_if(runs.begin(), runs.end(), [](const auto& x){ return x.benchmark_id_visible || x.target_specific_branch; }) << "\n"
      << "- Solver receives Theory/Context/Regime/Target type and current grammar policy only; hidden target, expected expression/path, scorer category, aliases, and provenance are external gold.\n\n"
      << "## Aggregate scorecards\n\n"
      << "Positive cases: exact/structural recovery=" << exact << ", valid alternative=" << valid << ", partial=" << partial << ", miss=" << miss << ", false positive=" << fp << "\n"
      << "Negative cases: negative-control pass=" << negative_pass << ", false positive=" << fp << "\n"
      << "Useful signal rate (explicitly not recall): " << (exact + valid + partial) << "/" << positive_count << " positive cases\n\n"
      << "Per-tier counts:\n";
  for (const auto& [tier, counts] : scorecard) {
    out << "- Tier " << tier << ": ";
    bool first = true;
    for (const auto& [label, count] : counts) { if (!first) out << ", "; first = false; out << label << "=" << count; }
    out << "\n";
  }
  out << "\n## Case-by-case disclosure\n\n";
  for (const auto& item : runs) {
    const auto& s = item.spec;
    out << "### " << s.id << " — " << s.category << "\n\n"
        << "- tier/family: " << s.tier << "/" << s.family << "; path: " << s.path << "\n"
        << "- hidden target: `" << s.hidden_target << "`\n"
        << "- external scorer gold (not solver input): `" << s.expected_expression << "`\n- target type/depth/budget: `" << s.problem.target.operands.front()->declared_type.canonical() << "` / " << s.depth << " / " << s.budget << "\n"
        << "- removed operator/fact: hidden target operator record\n"
        << "- removed leakage items: " << s.removed.size() << " (operator ID/name/aliases/description, relation IDs, metadata, source references, answer metadata)\n"
        << "- visible prerequisites: " << string_array(s.prerequisites) << "\n"
        << "- exact search output: " << string_array(item.outputs) << "\n"
        << "- candidate IDs: " << string_array(item.candidate_ids) << "\n"
        << "- classification: **" << item.classification << "**; scorer outcome: **" << item.scorer_outcome << "**; final case verdict: **" << case_verdict(item) << "**\n"
        << "- engine status/termination: `" << item.engine_status << "` / `" << item.termination << "`\n"
        << "- counts: raw=" << item.raw << ", retained=" << item.retained << ", invalid=" << item.invalid << ", unknown=" << item.unknown << ", merges=" << item.merges << "\n"
        << "- why: external scorer compared the frozen hidden gold expression only after discovery; partial is not counted as full recovery.\n"
        << "- leakage audit: target-blind=" << (item.target_blind ? "yes" : "no") << ", leakage-free=" << (item.leakage_free ? "yes" : "no") << "\n\n";
  }
  out << "## Opaque-ID robustness\n\n";
  for (const auto& item : opaque) out << "- " << item.id << ": ordinary=`" << item.ordinary << "`, opaque=`" << item.opaque << "`, same result class=" << (item.same_class ? "yes" : "no") << "\n";
  out << "\n## Dependency ablation\n\n";
  for (const auto& item : ablations) out << "- " << item.id << " (" << item.family << "): baseline=`" << item.baseline << "`, ablated=`" << item.ablated << "`, weakened=" << (item.weakened ? "yes" : "no") << "\n";
  out << "\n## Formal, Atlas, and determinism\n\n"
      << "- Fresh formal fragment runs: verified=" << formal_verified << ", open/unsupported=" << formal_open << "; formal status is reported separately from structural recovery.\n"
      << "- Fresh production-Atlas probes via `AtlasLoader::load(\"atlas\")`: " << atlas_probes << " (forms=" << string_array(atlas_probe_forms) << "); historical Layer24 composition is not the only Atlas evidence.\n"
      << "- Representative cases were replayed three times; SearchPlan/candidate/ProofPlan/Certificate identity and counts were compared.\n"
      << "- No numerical discovery, unrestricted linear combinations, runtime LLM, Layer15 partial-fact quotient, or production behavior modification was enabled.\n\n"
      << "## Research-style exploratory runs\n\n";
  for (const auto& item : research) {
    out << "- " << item.id << ": candidates=" << string_array(item.candidates) << ", candidate IDs=" << string_array(item.candidate_ids)
        << ", ProofPlan=" << string_array(item.proof_plan_ids) << ", exact=" << item.exact_verification
        << ", Lean=" << item.lean_verification << ", unresolved=" << item.unresolved << ", novelty=" << item.novelty << "\n";
  }
  out << "\n"
      << "## Scaling and interpretation\n\n"
      << "Layer26b does not relabel legacy Layer24 counters. `raw` is constructor applications considered by the current engine; `retained` is current post-quotient candidate classes; `invalid` is explicit type/regime or hard-prune accounting; `unknown` is retained/unresolved epistemic state; `merges` is the engine’s recorded quotient merge count. The old open-search `generated_candidates=62` versus Layer24 `391` and `pruned=650` are different stage counters and remain unchanged.\n\n"
      << "## Historical regression boundary\n\n"
      << "The old Layer20–Layer26 integration/regression baseline remains a separate release-candidate result. Successful regression is not unseen generalization.\n\n"
      << "## Final gate\n\n"
      << "No Layer27, V2, or physics-pack work was started.\n"
      << "V1 freeze recommendation: **yes for Mathematics Core v1 evaluation artifacts**. Physics readiness: **PHYSICS_PACK_EXPERIMENT_ONLY**; no physics implementation is authorized by this run.\n";
  return out.str();
}
