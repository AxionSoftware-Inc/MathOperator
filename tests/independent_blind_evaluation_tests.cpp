#include "opforge/atlas/loader.hpp"
#include "opforge/evaluation/layer26b.hpp"

#include <cassert>
#include <iostream>

int main() {
  const auto atlas = opforge::atlas::AtlasLoader::load("atlas");
  opforge::evaluation26b::RunOptions options;
  options.report_directory = "reports";
  options.source_label = "AtlasLoader::load(atlas)";
  options.production_freeze_manifest = "reports/v2_architecture_refactor_freeze.json";
  const auto summary = opforge::evaluation26b::run_independent_blind_evaluation(atlas, options);
  assert(summary.primary_cases >= 50);
  assert(summary.fresh_cases == summary.primary_cases);
  assert(summary.duplicate_cases == 0);
  assert(summary.passed);
  std::cout << "independent blind evaluation passed cases=" << summary.primary_cases
            << " manifest=" << summary.manifest_digest << " digest=" << summary.report_digest << "\n";
  return 0;
}
