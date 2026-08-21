#pragma once

#include "opforge/atlas/model.hpp"

#include <cstddef>
#include <string>

namespace opforge::evaluation26b {

struct RunOptions {
  std::string report_directory{"reports"};
  std::string source_label{"AtlasLoader::load(atlas)"};
  std::string lean_executable;
  // V2 refactors use a branch-local freeze baseline.  The v1 release manifest
  // remains the default reference for callers that do not opt into it.
  std::string production_freeze_manifest{"reports/layer26b_production_freeze.json"};
};

// Layer26b is evaluation-only.  It owns no constructor, rule, search, Atlas,
// semantic, verification, or formal behavior; it only calls the frozen APIs
// and scores their serialized output against external gold.
struct RunSummary {
  bool passed{false};
  std::size_t primary_cases{0};
  std::size_t fresh_cases{0};
  std::size_t duplicate_cases{0};
  std::string verdict;
  std::string manifest_digest;
  std::string report_digest;
};

RunSummary run_independent_blind_evaluation(const atlas::Atlas&, const RunOptions& = {});

}  // namespace opforge::evaluation26b
