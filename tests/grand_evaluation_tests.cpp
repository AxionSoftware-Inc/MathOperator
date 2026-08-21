#include "opforge/atlas/loader.hpp"
#include "opforge/evaluation/layer26.hpp"

#include <algorithm>
#include <cassert>

int main() {
  const auto atlas = opforge::atlas::AtlasLoader::load("atlas");
  const auto report = opforge::evaluation26::run_layer26_grand_evaluation(atlas, "AtlasLoader::load(atlas)");

  assert(report.manifest.frozen_before_measurement);
  assert(report.manifest.problem_ids.size() == 60);
  assert(report.cases.size() == 77);
  assert(report.manifest_matches_measured_cases);
  assert(report.practical_utility.primary_false_positive == 0);
  assert(report.leakage.passed());
  assert(report.determinism.passed);
  assert(report.production_atlas.actual_production_atlas);
  assert(report.production_atlas.operators == 98);
  assert(report.production_atlas.reference_equivalence_passed);
  assert(report.production_atlas.deterministic_replay_passed);
  assert(report.million_scale_unknown_control.raw_constructions == 1000000);
  assert(report.million_scale_unknown_control.lossless_reductions == 999995);
  assert(report.million_scale_unknown_control.retained_classes == 5);
  assert(report.million_scale_unknown_control.unknown_candidates == 5);
  assert(report.million_scale_unknown_control.unknown_reductions == 5);
  assert(report.million_scale_unknown_control.status == "INCOMPLETE_UNKNOWN");
  assert(!report.million_scale_unknown_control.relative_complete);
  assert(report.million_scale_unknown_control.accounting_consistent);
  assert(!report.million_scale_unknown_control.unknown_were_rejected);
  assert(!report.million_scale_unknown_control.unknown_were_proven_equivalent);
  assert(report.open_discovery.numerics == 0);
  assert(report.no_runtime_llm);
  assert(report.no_production_behavior_change);
  assert(report.verdict == "MATHEMATICS_CORE_V1_DEMONSTRATED" ||
         report.verdict == "LIMITED_MATHEMATICS_CORE_V1_DEMONSTRATED");

  if (report.formal.backend_available) {
    assert(report.formal.formally_verified == 6);
    assert(report.formal.formally_refuted == 1);
    assert(report.formal.replay_passed);
  } else {
    assert(report.formal.backend_unavailable >= 1);
  }
  return 0;
}
