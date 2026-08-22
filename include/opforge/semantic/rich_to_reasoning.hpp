#pragma once

#include "opforge/reasoning/bidirectional.hpp"
#include "opforge/semantic/layer23.hpp"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace opforge::rich {

enum class TranslationStatus {
  Translated,
  Unsupported,
  Unknown
};

const char* to_string(TranslationStatus);

struct RichToReasoningRequest {
  const RichTheory& theory;
  const RichProblem& problem;
  semantic::Judgment target;
  reasoning::GoalSearchScope scope;
};

struct TranslationResult {
  TranslationStatus status{TranslationStatus::Unknown};
  reasoning::Problem problem;
  std::string reason;
  std::vector<std::string> notes;
  std::size_t translated_visible_operands{0};
  std::size_t preserved_rich_facts{0};
  std::size_t preserved_rich_relations{0};
  std::size_t preserved_rich_space_metadata{0};

  bool executable() const { return status == TranslationStatus::Translated; }
  std::string canonical() const;
};

class RichToReasoningAdapter {
public:
  TranslationResult translate(const RichToReasoningRequest&) const;
};

std::string rich_to_reasoning_adapter_version();
std::string rich_to_reasoning_adapter_digest();

}  // namespace opforge::rich
