#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

int main() {
  const std::filesystem::path root{OPFORGE_SOURCE_DIR};
  const auto template_root = root / "evaluation/v3_8d_release_evaluation";
  const std::vector<std::string> forbidden = {
      "runner::CaseInput", "runner::adapt_case", "causal_valid =",
      "ordering_valid =", "causal_root_target_proved =", "CausalEvent event",
      "hardening::aggregate_cases", "hardening::score_release", "hardening::CaseRecord"};
  std::size_t scanned = 0;
  for (const auto& entry : std::filesystem::directory_iterator(template_root)) {
    if (!entry.is_regular_file() ||
        (entry.path().extension() != ".cpp" && entry.path().extension() != ".hpp")) continue;
    const auto name = entry.path().filename().string();
    if (name != "future_attempt_template.cpp" && name != "future_attempt_template.hpp") continue;
    std::ifstream input(entry.path());
    const std::string text((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    ++scanned;
    for (const auto& token : forbidden) {
      if (text.find(token) != std::string::npos) {
        std::cerr << "release-attempt source guard rejected " << entry.path() << ": " << token << '\n';
        return 1;
      }
    }
  }
  if (scanned != 2) {
    std::cerr << "release-attempt source guard did not scan canonical template files\n";
    return 1;
  }
  std::cout << "release-attempt source guard PASS\n";
  return 0;
}
