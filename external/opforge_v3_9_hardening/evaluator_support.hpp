#pragma once

#include <fstream>
#include <map>
#include <string>

namespace opforge_v3_9_external {

inline std::map<std::string, std::string> load_expected() {
  std::map<std::string, std::string> expected;
  std::ifstream input(std::string(OPFORGE_V3_9_EXTERNAL_ROOT) + "/expected_v1.tsv");
  std::string line;
  while (std::getline(input, line)) {
    if (line.empty() || line.front() == '#') continue;
    const auto tab = line.find('\t');
    if (tab == std::string::npos) continue;
    expected.emplace(line.substr(0, tab), line.substr(tab + 1));
  }
  return expected;
}

inline bool matches(const std::map<std::string, std::string>& expected,
                    const std::string& id, const std::string& observed,
                    bool replay_valid) {
  const auto found = expected.find(id);
  if (found == expected.end()) return false;
  const bool terminal = observed == "PROVED" || observed == "FALSIFIED";
  return found->second == observed && replay_valid == terminal;
}

}  // namespace opforge_v3_9_external
