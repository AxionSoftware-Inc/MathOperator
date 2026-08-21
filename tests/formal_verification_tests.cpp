#include "opforge/atlas/loader.hpp"
#include "opforge/formal/layer25.hpp"

#include <cassert>

int main() {
  const auto atlas = opforge::atlas::AtlasLoader::load("atlas");
  const auto report = opforge::formal25::run_layer25_benchmarks(atlas, "AtlasLoader::load(atlas)");
  assert(report.backend.available);
  assert(report.verdict == "REAL_FORMAL_VERIFICATION_DEMONSTRATED");
  assert(report.deterministic_replay_passed);
  assert(report.tamper_replay_passed);
  assert(report.context_invalidation_passed);
  assert(report.regime_invalidation_passed);
  assert(report.theory_invalidation_passed);
  assert(report.backend_version_replay_passed);
  assert(report.sorry_firewall_passed);
  assert(report.target_axiom_firewall_passed);
  assert(report.partial_fact_firewall_passed);
  assert(report.numerics_firewall_passed);
  assert(report.relation_firewall_passed);
  assert(report.pipeline.layer24_candidate_found);
  assert(report.pipeline.formally_discharged > 0);
  assert(report.atlas_probe.status == opforge::formal25::FormalProofStatus::FormallyVerifiedNoExtraAxioms);
  assert(report.coverage.formally_verified >= 5);
  assert(report.coverage.formally_refuted >= 1);
  return 0;
}
