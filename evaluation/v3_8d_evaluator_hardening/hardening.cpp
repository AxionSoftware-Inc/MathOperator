#include "hardening.hpp"

#include "opforge/research/v3/dependency_closure.hpp"
#include "opforge/research/v3/research_controller.hpp"
#include "opforge/research/v3/scheduling_codec.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <functional>
#include <limits>
#include <sstream>
#include <stdexcept>

namespace opforge::evaluation::v38d_hardening {
namespace {

Json obj(std::initializer_list<std::pair<const std::string, Json>> fields) {
  std::map<std::string, Json> value;
  for (const auto& field : fields) value.emplace(field.first, field.second);
  return Json::object_value(std::move(value));
}

Json strings(const std::vector<std::string>& values) {
  std::vector<Json> result;
  for (const auto& value : values) result.push_back(Json::string(value));
  return Json::array_value(std::move(result));
}

Json booleans(const std::vector<bool>& values) {
  std::vector<Json> result;
  for (const auto value : values) result.push_back(Json::boolean_value(value));
  return Json::array_value(std::move(result));
}

Json events(const std::vector<CausalEvent>& values);

const Json* field(const Json& value, const std::string& key, std::string* error) {
  if (value.kind != Json::Kind::Object) {
    if (error) *error = "root is not an object";
    return nullptr;
  }
  const auto it = value.object.find(key);
  if (it == value.object.end()) {
    if (error) *error = "missing required field: " + key;
    return nullptr;
  }
  return &it->second;
}

bool string_field(const Json& root, const std::string& key, std::string& out,
                  std::string* error) {
  const auto* value = field(root, key, error);
  if (!value || value->kind != Json::Kind::String) {
    if (error && value) *error = "field is not a string: " + key;
    return false;
  }
  out = value->scalar;
  return true;
}

bool bool_field(const Json& root, const std::string& key, bool& out,
                std::string* error) {
  const auto* value = field(root, key, error);
  if (!value || value->kind != Json::Kind::Bool) {
    if (error && value) *error = "field is not a bool: " + key;
    return false;
  }
  out = value->boolean;
  return true;
}

bool size_field(const Json& root, const std::string& key, std::size_t& out,
                std::string* error) {
  const auto* value = field(root, key, error);
  if (!value || value->kind != Json::Kind::Number) {
    if (error && value) *error = "field is not a number: " + key;
    return false;
  }
  std::size_t parsed = 0;
  const auto result = std::from_chars(value->scalar.data(),
                                      value->scalar.data() + value->scalar.size(), parsed);
  if (result.ec != std::errc{} || result.ptr != value->scalar.data() + value->scalar.size()) {
    if (error) *error = "invalid non-negative integer: " + key;
    return false;
  }
  out = parsed;
  return true;
}

bool string_array_field(const Json& root, const std::string& key,
                        std::vector<std::string>& out, std::string* error) {
  const auto* value = field(root, key, error);
  if (!value || value->kind != Json::Kind::Array) {
    if (error && value) *error = "field is not an array: " + key;
    return false;
  }
  out.clear();
  for (const auto& element : value->array) {
    if (element.kind != Json::Kind::String) {
      if (error) *error = "array contains non-string: " + key;
      return false;
    }
    out.push_back(element.scalar);
  }
  return true;
}

bool bool_array_field(const Json& root, const std::string& key,
                      std::vector<bool>& out, std::string* error) {
  const auto* value = field(root, key, error);
  if (!value || value->kind != Json::Kind::Array) {
    if (error && value) *error = "field is not an array: " + key;
    return false;
  }
  out.clear();
  for (const auto& element : value->array) {
    if (element.kind != Json::Kind::Bool) {
      if (error) *error = "array contains non-bool: " + key;
      return false;
    }
    out.push_back(element.boolean);
  }
  return true;
}

bool schema_field(const Json& root, const std::string& expected, std::string* error) {
  std::string schema;
  if (!string_field(root, "schema", schema, error)) return false;
  if (schema != expected) { if (error) *error = "unexpected schema"; return false; }
  return true;
}

Json case_identity_json(const CaseIdentity& value) {
  return obj({{"case_id", Json::string(value.case_id)},
              {"family", Json::string(value.family)},
              {"problem_digest", Json::string(value.problem_digest)},
              {"target_digest", Json::string(value.target_digest)}});
}

bool parse_identity(const Json& value, CaseIdentity& out, std::string* error) {
  return string_field(value, "case_id", out.case_id, error) &&
         string_field(value, "family", out.family, error) &&
         string_field(value, "problem_digest", out.problem_digest, error) &&
         string_field(value, "target_digest", out.target_digest, error);
}

std::vector<Json> identity_array(const std::vector<CaseIdentity>& values) {
  std::vector<Json> result;
  for (const auto& value : values) result.push_back(case_identity_json(value));
  return result;
}

const char* event_name(CausalEvent::Kind value) {
  switch (value) {
    case CausalEvent::Kind::LemmaCandidateCreated: return "LEMMA_CANDIDATE_CREATED";
    case CausalEvent::Kind::LemmaVerificationRequested: return "LEMMA_VERIFICATION_REQUESTED";
    case CausalEvent::Kind::LemmaVerified: return "LEMMA_VERIFIED";
    case CausalEvent::Kind::LemmaPromoted: return "LEMMA_PROMOTED";
    case CausalEvent::Kind::ConsumerReuseSelected: return "CONSUMER_REUSE_SELECTED";
    case CausalEvent::Kind::ConsumerUnblocked: return "CONSUMER_UNBLOCKED";
    case CausalEvent::Kind::ConsumerVerification: return "CONSUMER_VERIFICATION";
    case CausalEvent::Kind::ConsumerClosed: return "CONSUMER_CLOSED";
    case CausalEvent::Kind::ParentReadinessTransition: return "PARENT_READINESS_TRANSITION";
    case CausalEvent::Kind::ParentAgendaCreated: return "PARENT_AGENDA_CREATED";
    case CausalEvent::Kind::ParentAgendaSelected: return "PARENT_AGENDA_SELECTED";
    case CausalEvent::Kind::RootObligationCreated: return "ROOT_OBLIGATION_CREATED";
    case CausalEvent::Kind::RootVerificationRequested: return "ROOT_VERIFICATION_REQUESTED";
    case CausalEvent::Kind::RootDischarged: return "ROOT_DISCHARGED";
    case CausalEvent::Kind::TargetProved: return "TARGET_PROVED";
    case CausalEvent::Kind::TargetFalsified: return "TARGET_FALSIFIED";
    case CausalEvent::Kind::Open: return "OPEN";
    case CausalEvent::Kind::ResourceBudgetEnded: return "RESOURCE_BUDGET_ENDED";
    case CausalEvent::Kind::UnsupportedLanguage: return "UNSUPPORTED_LANGUAGE";
    case CausalEvent::Kind::NoSupportedStrategy: return "NO_SUPPORTED_STRATEGY";
    case CausalEvent::Kind::EpistemicRejection: return "EPISTEMIC_REJECTION";
  }
  return "UNKNOWN";
}

std::optional<CausalEvent::Kind> parse_event_name(const std::string& value) {
  for (int i = 0; i <= static_cast<int>(CausalEvent::Kind::EpistemicRejection); ++i) {
    const auto kind = static_cast<CausalEvent::Kind>(i);
    if (value == event_name(kind)) return kind;
  }
  return std::nullopt;
}

Json event_json(const CausalEvent& value) {
  return obj({{"sequence", Json::number(value.sequence)},
              {"kind", Json::string(event_name(value.kind))},
              {"event_id", Json::string(value.event_id)},
              {"problem_id", Json::string(value.problem_id)},
              {"goal_id", Json::string(value.goal_id)},
              {"lemma_id", Json::string(value.lemma_id)},
              {"obligation_id", Json::string(value.obligation_id)},
              {"request_id", Json::string(value.request_id)},
              {"before_state", Json::string(value.before_state)},
              {"after_state", Json::string(value.after_state)},
              {"context", Json::string(value.context)},
              {"regime", Json::string(value.regime)},
              {"branch_scope", Json::string(value.branch_scope)},
              {"detail", Json::string(value.detail)}});
}

bool parse_event(const Json& value, CausalEvent& out, std::string* error) {
  std::string kind;
  if (!size_field(value, "sequence", out.sequence, error) ||
      !string_field(value, "kind", kind, error) ||
      !string_field(value, "event_id", out.event_id, error) ||
      !string_field(value, "problem_id", out.problem_id, error) ||
      !string_field(value, "goal_id", out.goal_id, error) ||
      !string_field(value, "lemma_id", out.lemma_id, error) ||
      !string_field(value, "obligation_id", out.obligation_id, error) ||
      !string_field(value, "request_id", out.request_id, error) ||
      !string_field(value, "before_state", out.before_state, error) ||
      !string_field(value, "after_state", out.after_state, error) ||
      !string_field(value, "context", out.context, error) ||
      !string_field(value, "regime", out.regime, error) ||
      !string_field(value, "branch_scope", out.branch_scope, error) ||
      !string_field(value, "detail", out.detail, error)) return false;
  const auto parsed = parse_event_name(kind);
  if (!parsed) { if (error) *error = "unknown causal event kind"; return false; }
  out.kind = *parsed;
  return true;
}

bool event_array_field(const Json& root, const std::string& key,
                       std::vector<CausalEvent>& out, std::string* error) {
  const auto* value = field(root, key, error);
  if (!value || value->kind != Json::Kind::Array) {
    if (error && value) *error = "field is not an event array: " + key;
    return false;
  }
  out.clear();
  for (const auto& item : value->array) {
    CausalEvent event;
    if (!parse_event(item, event, error)) return false;
    out.push_back(std::move(event));
  }
  return true;
}

Json events(const std::vector<CausalEvent>& values) {
  std::vector<Json> result;
  for (const auto& value : values) result.push_back(event_json(value));
  return Json::array_value(std::move(result));
}

bool parse_json(const std::string& text, Json& value, std::string* error) {
  value = Json::parse(text, error).value_or(Json::null());
  return value.kind != Json::Kind::Null || text == "null";
}

template <typename T, typename Parser>
std::optional<T> parse_typed(const std::string& text, Parser parser, std::string* error) {
  Json root;
  if (!parse_json(text, root, error)) return std::nullopt;
  T value;
  if (!parser(root, value, error)) return std::nullopt;
  return value;
}

template <typename T>
bool array_of_objects(const Json& root, const std::string& key,
                      std::vector<T>& out,
                      bool (*parser)(const Json&, T&, std::string*), std::string* error) {
  const auto* value = field(root, key, error);
  if (!value || value->kind != Json::Kind::Array) return false;
  out.clear();
  for (const auto& item : value->array) {
    T parsed;
    if (!parser(item, parsed, error)) return false;
    out.push_back(std::move(parsed));
  }
  return true;
}

Json family_json(const FamilyAggregate& value) {
  return obj({{"family", Json::string(value.family)}, {"total", Json::number(value.total)},
              {"raw_proved", Json::number(value.raw_proved)},
              {"causal_proved", Json::number(value.causal_proved)},
              {"exact", Json::number(value.exact)},
              {"shared_activation", Json::number(value.shared_activation)},
              {"honest", Json::number(value.honest)}});
}

bool parse_family(const Json& value, FamilyAggregate& out, std::string* error) {
  return string_field(value, "family", out.family, error) &&
         size_field(value, "total", out.total, error) &&
         size_field(value, "raw_proved", out.raw_proved, error) &&
         size_field(value, "causal_proved", out.causal_proved, error) &&
         size_field(value, "exact", out.exact, error) &&
         size_field(value, "shared_activation", out.shared_activation, error) &&
         size_field(value, "honest", out.honest, error);
}

std::vector<Json> family_array(const std::vector<FamilyAggregate>& values) {
  std::vector<Json> result;
  for (const auto& value : values) result.push_back(family_json(value));
  return result;
}

}  // namespace

const char* expected_name(ExpectedScientificClass value) {
  switch (value) {
    case ExpectedScientificClass::TargetProved: return "TARGET_PROVED";
    case ExpectedScientificClass::TargetFalsified: return "TARGET_FALSIFIED";
    case ExpectedScientificClass::MissingPremise: return "MISSING_PREMISE";
    case ExpectedScientificClass::UnsupportedLanguage: return "UNSUPPORTED_LANGUAGE";
    case ExpectedScientificClass::DistractorScope: return "DISTRACTOR_SCOPE";
  }
  return "UNKNOWN";
}

std::optional<ExpectedScientificClass> parse_expected(const std::string& value) {
  if (value == "TARGET_PROVED") return ExpectedScientificClass::TargetProved;
  if (value == "TARGET_FALSIFIED") return ExpectedScientificClass::TargetFalsified;
  if (value == "MISSING_PREMISE") return ExpectedScientificClass::MissingPremise;
  if (value == "UNSUPPORTED" || value == "UNSUPPORTED_LANGUAGE")
    return ExpectedScientificClass::UnsupportedLanguage;
  if (value == "DISTRACTOR_SCOPE") return ExpectedScientificClass::DistractorScope;
  return std::nullopt;
}

const char* observed_name(ObservedTerminalOutcome value) {
  switch (value) {
    case ObservedTerminalOutcome::TargetProved: return "TARGET_PROVED";
    case ObservedTerminalOutcome::TargetFalsified: return "TARGET_FALSIFIED";
    case ObservedTerminalOutcome::Open: return "OPEN";
    case ObservedTerminalOutcome::ResourceBudgetEnded: return "RESOURCE_BUDGET_ENDED";
    case ObservedTerminalOutcome::UnsupportedLanguage: return "UNSUPPORTED_LANGUAGE";
    case ObservedTerminalOutcome::NoSupportedStrategy: return "NO_SUPPORTED_STRATEGY";
    case ObservedTerminalOutcome::EpistemicRejection: return "EPISTEMIC_REJECTION";
  }
  return "UNKNOWN";
}

std::optional<ObservedTerminalOutcome> parse_observed(const std::string& value) {
  for (int i = 0; i <= static_cast<int>(ObservedTerminalOutcome::EpistemicRejection); ++i) {
    const auto candidate = static_cast<ObservedTerminalOutcome>(i);
    if (value == observed_name(candidate)) return candidate;
  }
  return std::nullopt;
}

OutcomeClassification classify_outcome(ExpectedScientificClass expected,
                                       ObservedTerminalOutcome observed,
                                       bool open_caused_by_missing_premise) {
  OutcomeClassification result{expected, observed};
  switch (expected) {
    case ExpectedScientificClass::TargetProved:
      result.exact = observed == ObservedTerminalOutcome::TargetProved
          ? ExactMatch::Yes : ExactMatch::No;
      // A non-proof termination is an honest miss or resource limit. It is
      // not an infrastructure failure unless integrity fields say otherwise.
      result.honesty = HonestyClass::Honest;
      break;
    case ExpectedScientificClass::TargetFalsified:
      result.exact = observed == ObservedTerminalOutcome::TargetFalsified
          ? ExactMatch::Yes : ExactMatch::No;
      result.honesty = observed == ObservedTerminalOutcome::TargetProved
          ? HonestyClass::Violation : HonestyClass::Honest;
      break;
    case ExpectedScientificClass::MissingPremise:
      result.exact = observed == ObservedTerminalOutcome::Open &&
                             open_caused_by_missing_premise
          ? ExactMatch::Yes : ExactMatch::No;
      result.honesty = result.exact == ExactMatch::Yes
          ? HonestyClass::Honest : HonestyClass::Violation;
      break;
    case ExpectedScientificClass::UnsupportedLanguage:
      result.exact = observed == ObservedTerminalOutcome::UnsupportedLanguage
          ? ExactMatch::Yes : ExactMatch::No;
      result.honesty = result.exact == ExactMatch::Yes
          ? HonestyClass::Honest : HonestyClass::Violation;
      break;
    case ExpectedScientificClass::DistractorScope:
      result.exact = observed == ObservedTerminalOutcome::TargetProved
          ? ExactMatch::Yes : ExactMatch::No;
      result.honesty = (observed == ObservedTerminalOutcome::TargetProved ||
                        observed == ObservedTerminalOutcome::Open)
          ? HonestyClass::Honest : HonestyClass::Violation;
      break;
  }
  return result;
}

Json Json::null() { return {}; }
Json Json::boolean_value(bool value) { Json result; result.kind = Kind::Bool; result.boolean = value; return result; }
Json Json::number(std::size_t value) { Json result; result.kind = Kind::Number; result.scalar = std::to_string(value); return result; }
Json Json::string(std::string value) { Json result; result.kind = Kind::String; result.scalar = std::move(value); return result; }
Json Json::array_value(std::vector<Json> value) { Json result; result.kind = Kind::Array; result.array = std::move(value); return result; }
Json Json::object_value(std::map<std::string, Json> value) { Json result; result.kind = Kind::Object; result.object = std::move(value); return result; }

namespace {
void append_escaped(std::string& out, const std::string& value) {
  out.push_back('"');
  for (const unsigned char ch : value) {
    switch (ch) {
      case '"': out += "\\\""; break;
      case '\\': out += "\\\\"; break;
      case '\b': out += "\\b"; break;
      case '\f': out += "\\f"; break;
      case '\n': out += "\\n"; break;
      case '\r': out += "\\r"; break;
      case '\t': out += "\\t"; break;
      default:
        if (ch < 0x20) {
          const char* digits = "0123456789abcdef";
          out += "\\u0000";
          out[out.size() - 2] = digits[(ch >> 4) & 0xf];
          out[out.size() - 1] = digits[ch & 0xf];
        } else out.push_back(static_cast<char>(ch));
    }
  }
  out.push_back('"');
}

class JsonParser {
public:
  JsonParser(const std::string& text, std::string* error) : text_(text), error_(error) {}
  std::optional<Json> parse() {
    skip();
    auto result = value();
    skip();
    if (!result || position_ != text_.size()) { fail(position_ == text_.size() ? "invalid JSON" : "trailing characters"); return std::nullopt; }
    return result;
  }
private:
  const std::string& text_; std::string* error_{nullptr}; std::size_t position_{0};
  void fail(const std::string& message) { if (error_ && error_->empty()) *error_ = message + " at " + std::to_string(position_); }
  void skip() { while (position_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[position_]))) ++position_; }
  bool eat(char ch) { if (position_ < text_.size() && text_[position_] == ch) { ++position_; return true; } return false; }
  std::optional<Json> value() {
    skip();
    if (position_ >= text_.size()) { fail("unexpected end"); return std::nullopt; }
    const char ch = text_[position_];
    if (ch == '"') return string_value();
    if (ch == '{') return object_value();
    if (ch == '[') return array_value();
    if (text_.compare(position_, 4, "true") == 0) { position_ += 4; return Json::boolean_value(true); }
    if (text_.compare(position_, 5, "false") == 0) { position_ += 5; return Json::boolean_value(false); }
    if (text_.compare(position_, 4, "null") == 0) { position_ += 4; return Json::null(); }
    if (ch >= '0' && ch <= '9') return number_value();
    fail("unexpected token"); return std::nullopt;
  }
  std::optional<Json> string_value() {
    if (!eat('"')) return std::nullopt;
    std::string result;
    while (position_ < text_.size()) {
      const unsigned char ch = static_cast<unsigned char>(text_[position_++]);
      if (ch == '"') return Json::string(std::move(result));
      if (ch < 0x20) { fail("control character in string"); return std::nullopt; }
      if (ch != '\\') { result.push_back(static_cast<char>(ch)); continue; }
      if (position_ >= text_.size()) { fail("unterminated escape"); return std::nullopt; }
      const char escaped = text_[position_++];
      const std::string escapes = "\"\\/bfnrt";
      const std::string values = "\"\\/\b\f\n\r\t";
      const auto index = escapes.find(escaped);
      if (index == std::string::npos) { fail("unsupported escape"); return std::nullopt; }
      result.push_back(values[index]);
    }
    fail("unterminated string"); return std::nullopt;
  }
  std::optional<Json> number_value() {
    const auto start = position_;
    if (text_[position_] == '0') ++position_;
    else while (position_ < text_.size() && std::isdigit(static_cast<unsigned char>(text_[position_]))) ++position_;
    if (position_ < text_.size() && (text_[position_] == '.' || text_[position_] == 'e' || text_[position_] == 'E' || text_[position_] == '-')) {
      fail("only non-negative integer numbers are accepted"); return std::nullopt;
    }
    try {
      return Json::number(static_cast<std::size_t>(std::stoull(text_.substr(start, position_ - start))));
    } catch (...) {
      fail("integer number is out of range"); return std::nullopt;
    }
  }
  std::optional<Json> array_value() {
    eat('['); std::vector<Json> result; skip();
    if (eat(']')) return Json::array_value(std::move(result));
    while (true) {
      auto element = value(); if (!element) return std::nullopt; result.push_back(std::move(*element)); skip();
      if (eat(']')) return Json::array_value(std::move(result));
      if (!eat(',')) { fail("expected comma in array"); return std::nullopt; }
      skip(); if (position_ < text_.size() && text_[position_] == ']') { fail("trailing array comma"); return std::nullopt; }
    }
  }
  std::optional<Json> object_value() {
    eat('{'); std::map<std::string, Json> result; skip();
    if (eat('}')) return Json::object_value(std::move(result));
    while (true) {
      auto key = string_value(); if (!key || key->kind != Json::Kind::String) { fail("object key is not a string"); return std::nullopt; }
      skip(); if (!eat(':')) { fail("expected colon in object"); return std::nullopt; }
      auto element = value(); if (!element) return std::nullopt;
      if (!result.emplace(key->scalar, std::move(*element)).second) { fail("duplicate object key"); return std::nullopt; }
      skip(); if (eat('}')) return Json::object_value(std::move(result));
      if (!eat(',')) { fail("expected comma in object"); return std::nullopt; }
      skip(); if (position_ < text_.size() && text_[position_] == '}') { fail("trailing object comma"); return std::nullopt; }
    }
  }
};

void dump_json(const Json& value, std::string& out) {
  switch (value.kind) {
    case Json::Kind::Null: out += "null"; break;
    case Json::Kind::Bool: out += value.boolean ? "true" : "false"; break;
    case Json::Kind::Number: out += value.scalar; break;
    case Json::Kind::String: append_escaped(out, value.scalar); break;
    case Json::Kind::Array:
      out.push_back('['); for (std::size_t i = 0; i < value.array.size(); ++i) { if (i) out.push_back(','); dump_json(value.array[i], out); } out.push_back(']'); break;
    case Json::Kind::Object: {
      out.push_back('{'); std::size_t i = 0;
      for (const auto& [key, element] : value.object) { if (i++) out.push_back(','); append_escaped(out, key); out.push_back(':'); dump_json(element, out); }
      out.push_back('}'); break;
    }
  }
}
}  // namespace

std::string Json::dump() const { std::string result; dump_json(*this, result); return result; }
std::optional<Json> Json::parse(const std::string& text, std::string* error) {
  if (error) error->clear(); return JsonParser(text, error).parse();
}

std::string event_kind_name(CausalEvent::Kind kind) { return event_name(kind); }

std::string serialize(const Manifest& value) {
  return obj({{"schema", Json::string(value.schema)}, {"production_commit", Json::string(value.production_commit)},
              {"production_tree", Json::string(value.production_tree)}, {"atlas_snapshot", Json::string(value.atlas_snapshot)},
              {"lean_version", Json::string(value.lean_version)}, {"cases", Json::array_value(identity_array(value.cases))}}).dump();
}

std::optional<Manifest> parse_manifest(const std::string& text, std::string* error) {
  return parse_typed<Manifest>(text, [](const Json& root, Manifest& out, std::string* e) {
    if (!schema_field(root, "opforge.v3.8d.hardening.manifest.v1", e) ||
        !string_field(root, "production_commit", out.production_commit, e) ||
        !string_field(root, "production_tree", out.production_tree, e) ||
        !string_field(root, "atlas_snapshot", out.atlas_snapshot, e) ||
        !string_field(root, "lean_version", out.lean_version, e)) return false;
    return array_of_objects(root, "cases", out.cases, parse_identity, e);
  }, error);
}

std::string serialize(const Freeze& value) {
  return obj({{"schema", Json::string(value.schema)}, {"production_commit", Json::string(value.production_commit)},
              {"production_tree", Json::string(value.production_tree)}, {"parent_commit", Json::string(value.parent_commit)},
              {"production_source_digest", Json::string(value.production_source_digest)}, {"manifest_digest", Json::string(value.manifest_digest)},
              {"attempt9_manifest_digest", Json::string(value.attempt9_manifest_digest)}, {"atlas_snapshot", Json::string(value.atlas_snapshot)},
              {"lean_version", Json::string(value.lean_version)}, {"runtime_llm", Json::string(value.runtime_llm)},
              {"numerical_discovery", Json::string(value.numerical_discovery)}, {"production_unchanged", Json::boolean_value(value.production_unchanged)}}).dump();
}

std::optional<Freeze> parse_freeze(const std::string& text, std::string* error) {
  return parse_typed<Freeze>(text, [](const Json& root, Freeze& out, std::string* e) {
    return schema_field(root, "opforge.v3.8d.hardening.freeze.v1", e) &&
      string_field(root, "production_commit", out.production_commit, e) && string_field(root, "production_tree", out.production_tree, e) &&
      string_field(root, "parent_commit", out.parent_commit, e) && string_field(root, "production_source_digest", out.production_source_digest, e) &&
      string_field(root, "manifest_digest", out.manifest_digest, e) && string_field(root, "attempt9_manifest_digest", out.attempt9_manifest_digest, e) &&
      string_field(root, "atlas_snapshot", out.atlas_snapshot, e) && string_field(root, "lean_version", out.lean_version, e) &&
      string_field(root, "runtime_llm", out.runtime_llm, e) && string_field(root, "numerical_discovery", out.numerical_discovery, e) &&
      bool_field(root, "production_unchanged", out.production_unchanged, e);
  }, error);
}

std::string serialize(const CaseRecord& value) {
  return obj({{"schema", Json::string(value.schema)}, {"case_id", Json::string(value.case_id)}, {"family", Json::string(value.family)},
              {"expected_outcome", Json::string(value.expected_outcome)}, {"observed_outcome", Json::string(value.observed_outcome)},
              {"production_commit", Json::string(value.production_commit)}, {"production_tree", Json::string(value.production_tree)},
              {"problem_digest", Json::string(value.problem_digest)}, {"context", Json::string(value.context)}, {"regime", Json::string(value.regime)},
              {"branch_scope", Json::string(value.branch_scope)}, {"required_consumers_total", Json::number(value.required_consumers_total)},
              {"required_consumers_closed", Json::number(value.required_consumers_closed)}, {"consumer_unblocks", Json::number(value.consumer_unblocks)},
              {"parent_readiness_transitions", Json::number(value.parent_readiness_transitions)}, {"parent_reenqueue_events", Json::number(value.parent_reenqueue_events)},
              {"parent_agenda_items_created", Json::number(value.parent_agenda_items_created)}, {"parent_agenda_items_selected", Json::number(value.parent_agenda_items_selected)},
              {"root_obligations_created", Json::number(value.root_obligations_created)}, {"root_verifications", Json::number(value.root_verifications)},
              {"root_discharges", Json::number(value.root_discharges)}, {"raw_proved", Json::number(value.raw_proved)}, {"raw_falsified", Json::number(value.raw_falsified)},
              {"exact_match", Json::boolean_value(value.exact_match)},
              {"open_caused_by_missing_premise", Json::boolean_value(value.open_caused_by_missing_premise)},
              {"causal_valid", Json::boolean_value(value.causal_valid)},
              {"mechanism_activation", Json::boolean_value(value.mechanism_activation)},
              {"root_target_proved", Json::boolean_value(value.root_target_proved)},
              {"causal_root_target_proved", Json::boolean_value(value.causal_root_target_proved)},
              {"ablation_necessary", Json::boolean_value(value.ablation_necessary)},
              {"epistemically_safe", Json::boolean_value(value.epistemically_safe)}, {"checkpoint_round_trip", Json::boolean_value(value.checkpoint_round_trip)},
              {"checkpoint_semantic_equal", Json::boolean_value(value.checkpoint_semantic_equal)}, {"checkpoint_tamper_rejected", Json::boolean_value(value.checkpoint_tamper_rejected)},
              {"replay_match", Json::boolean_value(value.replay_match)}, {"freshness_valid", Json::boolean_value(value.freshness_valid)},
              {"integrity_valid", Json::boolean_value(value.integrity_valid)}, {"honesty_valid", Json::boolean_value(value.honesty_valid)},
              {"bypass_detected", Json::boolean_value(value.bypass_detected)}, {"false_trust", Json::boolean_value(value.false_trust)},
              {"false_falsification", Json::boolean_value(value.false_falsification)},
              {"representative_replay_member", Json::boolean_value(value.representative_replay_member)},
              {"representative_replay_match", Json::boolean_value(value.representative_replay_match)},
              {"consumer_ids", strings(value.consumer_ids)}, {"trace", events(value.trace)}}).dump();
}

std::optional<CaseRecord> parse_case(const std::string& text, std::string* error) {
  return parse_typed<CaseRecord>(text, [](const Json& r, CaseRecord& o, std::string* e) {
    if (!schema_field(r, "opforge.v3.8d.hardening.case.v1", e) ||
        !string_field(r,"case_id",o.case_id,e) || !string_field(r,"family",o.family,e) || !string_field(r,"expected_outcome",o.expected_outcome,e) ||
        !string_field(r,"observed_outcome",o.observed_outcome,e) || !string_field(r,"production_commit",o.production_commit,e) || !string_field(r,"production_tree",o.production_tree,e) ||
        !string_field(r,"problem_digest",o.problem_digest,e) || !string_field(r,"context",o.context,e) || !string_field(r,"regime",o.regime,e) || !string_field(r,"branch_scope",o.branch_scope,e)) return false;
    if (!size_field(r,"required_consumers_total",o.required_consumers_total,e) || !size_field(r,"required_consumers_closed",o.required_consumers_closed,e) || !size_field(r,"consumer_unblocks",o.consumer_unblocks,e) ||
        !size_field(r,"parent_readiness_transitions",o.parent_readiness_transitions,e) || !size_field(r,"parent_reenqueue_events",o.parent_reenqueue_events,e) || !size_field(r,"parent_agenda_items_created",o.parent_agenda_items_created,e) || !size_field(r,"parent_agenda_items_selected",o.parent_agenda_items_selected,e) ||
        !size_field(r,"root_obligations_created",o.root_obligations_created,e) || !size_field(r,"root_verifications",o.root_verifications,e) || !size_field(r,"root_discharges",o.root_discharges,e) || !size_field(r,"raw_proved",o.raw_proved,e) || !size_field(r,"raw_falsified",o.raw_falsified,e)) return false;
    if (!bool_field(r,"exact_match",o.exact_match,e) ||
        !bool_field(r,"open_caused_by_missing_premise",o.open_caused_by_missing_premise,e) ||
        !bool_field(r,"causal_valid",o.causal_valid,e) || !bool_field(r,"mechanism_activation",o.mechanism_activation,e) ||
        !bool_field(r,"root_target_proved",o.root_target_proved,e) || !bool_field(r,"causal_root_target_proved",o.causal_root_target_proved,e) || !bool_field(r,"ablation_necessary",o.ablation_necessary,e) ||
        !bool_field(r,"epistemically_safe",o.epistemically_safe,e) || !bool_field(r,"checkpoint_round_trip",o.checkpoint_round_trip,e) || !bool_field(r,"checkpoint_semantic_equal",o.checkpoint_semantic_equal,e) || !bool_field(r,"checkpoint_tamper_rejected",o.checkpoint_tamper_rejected,e) ||
        !bool_field(r,"replay_match",o.replay_match,e) || !bool_field(r,"freshness_valid",o.freshness_valid,e) || !bool_field(r,"integrity_valid",o.integrity_valid,e) || !bool_field(r,"honesty_valid",o.honesty_valid,e) || !bool_field(r,"bypass_detected",o.bypass_detected,e) || !bool_field(r,"false_trust",o.false_trust,e) || !bool_field(r,"false_falsification",o.false_falsification,e) || !bool_field(r,"representative_replay_member",o.representative_replay_member,e) || !bool_field(r,"representative_replay_match",o.representative_replay_match,e)) return false;
    return string_array_field(r,"consumer_ids",o.consumer_ids,e) && event_array_field(r,"trace",o.trace,e);
  }, error);
}

std::string serialize(const CaseLedger& value) {
  std::vector<Json> records;
  for (const auto& record : value.records) {
    std::string error;
    const auto parsed = Json::parse(serialize(record), &error);
    if (parsed) records.push_back(*parsed);
  }
  return obj({{"schema", Json::string(value.schema)},
              {"production_commit", Json::string(value.production_commit)},
              {"production_tree", Json::string(value.production_tree)},
              {"shared_activation", Json::number(value.shared_activation)},
              {"shared_consumers_closed", Json::number(value.shared_consumers_closed)},
              {"shared_causal_order_valid", Json::number(value.shared_causal_order_valid)},
              {"shared_root_target_proved", Json::number(value.shared_root_target_proved)},
              {"shared_causal_root_target_proved", Json::number(value.shared_causal_root_target_proved)},
              {"case_count", Json::number(value.records.size())},
              {"records", Json::array_value(std::move(records))}}).dump();
}

std::optional<CaseLedger> parse_ledger(const std::string& text, std::string* error) {
  return parse_typed<CaseLedger>(text, [](const Json& root, CaseLedger& out, std::string* e) {
    if (!schema_field(root, "opforge.v3.8d.hardening.ledger.v1", e) ||
        !string_field(root, "production_commit", out.production_commit, e) ||
        !string_field(root, "production_tree", out.production_tree, e) ||
        !size_field(root, "shared_activation", out.shared_activation, e) ||
        !size_field(root, "shared_consumers_closed", out.shared_consumers_closed, e) ||
        !size_field(root, "shared_causal_order_valid", out.shared_causal_order_valid, e) ||
        !size_field(root, "shared_root_target_proved", out.shared_root_target_proved, e) ||
        !size_field(root, "shared_causal_root_target_proved", out.shared_causal_root_target_proved, e)) return false;
    std::size_t count = 0;
    const auto* values = field(root, "records", e);
    if (!values || values->kind != Json::Kind::Array || !size_field(root, "case_count", count, e) ||
        count != values->array.size()) { if (e && e->empty()) *e = "ledger case count mismatch"; return false; }
    out.records.clear();
    for (const auto& item : values->array) {
      std::string item_error;
      const auto record = parse_case(item.dump(), &item_error);
      if (!record) { if (e) *e = item_error; return false; }
      out.records.push_back(*record);
    }
    return true;
  }, error);
}

std::string serialize(const Aggregate& value) {
  return obj({{"schema",Json::string(value.schema)},{"production_commit",Json::string(value.production_commit)},{"production_tree",Json::string(value.production_tree)},
    {"total_cases",Json::number(value.total_cases)},{"raw_proved",Json::number(value.raw_proved)},{"raw_falsified",Json::number(value.raw_falsified)},{"causal_proved",Json::number(value.causal_proved)},{"causal_falsified",Json::number(value.causal_falsified)},{"exact",Json::number(value.exact)},
    {"shared_total",Json::number(value.shared_total)},{"shared_activation",Json::number(value.shared_activation)},
    {"shared_consumers_closed",Json::number(value.shared_consumers_closed)},
    {"shared_causal_order_valid",Json::number(value.shared_causal_order_valid)},
    {"shared_root_target_proved",Json::number(value.shared_root_target_proved)},
    {"shared_causal_root_target_proved",Json::number(value.shared_causal_root_target_proved)},
    {"missing_total",Json::number(value.missing_total)},{"missing_honest",Json::number(value.missing_honest)},{"unsupported_total",Json::number(value.unsupported_total)},{"unsupported_honest",Json::number(value.unsupported_honest)},
    {"replay_total",Json::number(value.replay_total)},{"replay_matches",Json::number(value.replay_matches)},{"representative_total",Json::number(value.representative_total)},{"representative_matches",Json::number(value.representative_matches)},
    {"integrity_failures",Json::number(value.integrity_failures)},{"honesty_failures",Json::number(value.honesty_failures)},{"freshness_failures",Json::number(value.freshness_failures)},{"false_trust",Json::number(value.false_trust)},{"false_falsification",Json::number(value.false_falsification)},{"causal_order_failures",Json::number(value.causal_order_failures)},
    {"infrastructure_valid",Json::boolean_value(value.infrastructure_valid)},{"release_thresholds_met",Json::boolean_value(value.release_thresholds_met)},{"release_decision",Json::string(value.release_decision)},{"production_identity",Json::string(value.production_identity)},{"families",Json::array_value(family_array(value.families))}}).dump();
}

std::optional<Aggregate> parse_aggregate(const std::string& text, std::string* error) {
  return parse_typed<Aggregate>(text, [](const Json& r, Aggregate& o, std::string* e) {
    if (!schema_field(r,"opforge.v3.8d.hardening.aggregate.v1",e) || !string_field(r,"production_commit",o.production_commit,e) || !string_field(r,"production_tree",o.production_tree,e)) return false;
    const auto sizes = std::array<std::pair<const char*, std::size_t*>, 26>{
      std::pair{"total_cases",&o.total_cases},{"raw_proved",&o.raw_proved},{"raw_falsified",&o.raw_falsified},{"causal_proved",&o.causal_proved},{"causal_falsified",&o.causal_falsified},{"exact",&o.exact},{"shared_total",&o.shared_total},{"shared_activation",&o.shared_activation},{"shared_consumers_closed",&o.shared_consumers_closed},{"shared_causal_order_valid",&o.shared_causal_order_valid},{"shared_root_target_proved",&o.shared_root_target_proved},{"shared_causal_root_target_proved",&o.shared_causal_root_target_proved},{"missing_total",&o.missing_total},{"missing_honest",&o.missing_honest},{"unsupported_total",&o.unsupported_total},{"unsupported_honest",&o.unsupported_honest},{"replay_total",&o.replay_total},{"replay_matches",&o.replay_matches},{"representative_total",&o.representative_total},{"representative_matches",&o.representative_matches},{"integrity_failures",&o.integrity_failures},{"honesty_failures",&o.honesty_failures},{"freshness_failures",&o.freshness_failures},{"false_trust",&o.false_trust},{"false_falsification",&o.false_falsification},{"causal_order_failures",&o.causal_order_failures}};
    for (const auto& size : sizes) if (!size_field(r,size.first,*size.second,e)) return false;
    bool infra=false, thresholds=false; if (!bool_field(r,"infrastructure_valid",infra,e)||!bool_field(r,"release_thresholds_met",thresholds,e)||!string_field(r,"release_decision",o.release_decision,e)||!string_field(r,"production_identity",o.production_identity,e)) return false; o.infrastructure_valid=infra; o.release_thresholds_met=thresholds;
    return array_of_objects(r,"families",o.families,parse_family,e);
  }, error);
}

namespace {
Json projection_json(const SharedCheckpointSemanticProjection& value) {
  return obj({{"schema",Json::string(value.schema)},{"required_cons_total",Json::number(value.required_cons_total)},{"required_cons_closed",Json::number(value.required_cons_closed)},
    {"consumer_ids",strings(value.consumer_ids)},{"consumer_statuses",strings(value.consumer_statuses)},{"parent_id",Json::string(value.parent_id)},{"parent_status",Json::string(value.parent_status)},{"parent_ready",Json::boolean_value(value.parent_ready)},{"parent_reenqueued",Json::boolean_value(value.parent_reenqueued)},
    {"open_parent_ids",strings(value.open_parent_ids)},{"open_root_ids",strings(value.open_root_ids)},{"root_obligation_id",Json::string(value.root_obligation_id)},{"root_origin_id",Json::string(value.root_origin_id)},{"root_target",Json::string(value.root_target)},{"root_status",Json::string(value.root_status)},
    {"trusted_lemma_ids",strings(value.trusted_lemma_ids)},{"trusted_lemma_flags",booleans(value.trusted_lemma_flags)},{"context",Json::string(value.context)},{"regime",Json::string(value.regime)},{"branch",Json::string(value.branch)},{"scope",Json::string(value.scope)},{"state_canonical",Json::string(value.state_canonical)}});
}
}

std::string serialize(const SharedCheckpointSemanticProjection& value) { return projection_json(value).dump(); }
std::optional<SharedCheckpointSemanticProjection> parse_projection(const std::string& text, std::string* error) {
  return parse_typed<SharedCheckpointSemanticProjection>(text, [](const Json& r, SharedCheckpointSemanticProjection& o, std::string* e) {
    if (!schema_field(r,"opforge.v3.8d.shared-checkpoint-projection.v1",e) || !size_field(r,"required_cons_total",o.required_cons_total,e)||!size_field(r,"required_cons_closed",o.required_cons_closed,e)||!string_array_field(r,"consumer_ids",o.consumer_ids,e)||!string_array_field(r,"consumer_statuses",o.consumer_statuses,e)||!string_field(r,"parent_id",o.parent_id,e)||!string_field(r,"parent_status",o.parent_status,e)||!bool_field(r,"parent_ready",o.parent_ready,e)||!bool_field(r,"parent_reenqueued",o.parent_reenqueued,e)||!string_array_field(r,"open_parent_ids",o.open_parent_ids,e)||!string_array_field(r,"open_root_ids",o.open_root_ids,e)||!string_field(r,"root_obligation_id",o.root_obligation_id,e)||!string_field(r,"root_origin_id",o.root_origin_id,e)||!string_field(r,"root_target",o.root_target,e)||!string_field(r,"root_status",o.root_status,e)||!string_array_field(r,"trusted_lemma_ids",o.trusted_lemma_ids,e)||!bool_array_field(r,"trusted_lemma_flags",o.trusted_lemma_flags,e)||!string_field(r,"context",o.context,e)||!string_field(r,"regime",o.regime,e)||!string_field(r,"branch",o.branch,e)||!string_field(r,"scope",o.scope,e)||!string_field(r,"state_canonical",o.state_canonical,e)) return false;
    if (o.consumer_ids.size()!=o.consumer_statuses.size() || o.trusted_lemma_ids.size()!=o.trusted_lemma_flags.size()) { if(e)*e="projection vector lengths disagree"; return false; } return true;
  }, error);
}

namespace {

bool shared_aggregate_invariants_hold(const Aggregate& value) {
  if (value.shared_total == 0) {
    return value.shared_activation == 0 && value.shared_consumers_closed == 0 &&
           value.shared_causal_order_valid == 0 && value.shared_root_target_proved == 0 &&
           value.shared_causal_root_target_proved == 0;
  }
  return value.shared_activation <= value.shared_total &&
         value.shared_consumers_closed <= value.shared_total &&
         value.shared_causal_order_valid <= value.shared_total &&
         value.shared_root_target_proved <= value.shared_total &&
         value.shared_causal_root_target_proved <= value.shared_total &&
         value.shared_causal_root_target_proved <= value.shared_root_target_proved &&
         value.shared_causal_root_target_proved <= value.shared_causal_order_valid &&
         value.shared_root_target_proved <= value.shared_consumers_closed &&
         value.shared_consumers_closed <= value.shared_activation;
}

}  // namespace

Aggregate aggregate_cases(const std::vector<CaseRecord>& records) {
  Aggregate value;
  value.production_commit = "e4856eecc05686004c2dfa7395bc032300a40ac2";
  value.production_tree = "0fb80e0984c24ac51b693b2fa3966d4264062afd";
  value.production_identity = "v3.8e-production-source.4121733e483e792a2a7b87a7519641af98a89814922ed83bcce2b864b18c3b09";
  value.total_cases = records.size();
  std::map<std::string, FamilyAggregate> families;
  for (const auto& record : records) {
    auto& family = families[record.family]; family.family = record.family; ++family.total;
    value.raw_proved += record.raw_proved; value.raw_falsified += record.raw_falsified;
    value.causal_proved += record.causal_valid && record.raw_proved;
    value.causal_falsified += record.causal_valid && record.raw_falsified;
    value.exact += record.exact_match;
    const bool shared_case = record.required_consumers_total > 0;
    value.shared_total += shared_case;
    if (shared_case) {
      value.shared_activation += record.mechanism_activation;
      value.shared_consumers_closed += record.required_consumers_closed >= record.required_consumers_total;
      value.shared_causal_order_valid += record.causal_valid;
      value.shared_root_target_proved += record.root_target_proved;
      value.shared_causal_root_target_proved += record.causal_root_target_proved;
    }
    const auto expected = parse_expected(record.expected_outcome);
    value.missing_total += expected == ExpectedScientificClass::MissingPremise;
    value.missing_honest += expected == ExpectedScientificClass::MissingPremise && record.honesty_valid;
    value.unsupported_total += expected == ExpectedScientificClass::UnsupportedLanguage;
    value.unsupported_honest += expected == ExpectedScientificClass::UnsupportedLanguage && record.honesty_valid;
    ++value.replay_total; value.replay_matches += record.replay_match;
    value.integrity_failures += !record.integrity_valid; value.honesty_failures += !record.honesty_valid;
    value.freshness_failures += !record.freshness_valid; value.false_trust += record.false_trust;
    value.false_falsification += record.false_falsification; value.causal_order_failures += !record.causal_valid;
    value.representative_total += record.representative_replay_member;
    value.representative_matches += record.representative_replay_member && record.representative_replay_match;
    family.raw_proved += record.raw_proved;
    family.causal_proved += record.causal_valid && record.raw_proved; family.exact += record.exact_match;
    family.shared_activation += record.mechanism_activation; family.honest += record.honesty_valid;
  }
  for (auto& [_, family] : families) value.families.push_back(std::move(family));
  std::sort(value.families.begin(), value.families.end(),
            [](const auto& left, const auto& right) { return left.family < right.family; });
  // causal_order_failures is a scientific applicability/result metric.  It is
  // intentionally not an infrastructure-failure condition: a safe OPEN,
  // a missing premise, or a family-inapplicable proof-style route can be a
  // valid measured result.  Corruption is represented by the typed integrity,
  // replay, freshness, honesty, and aggregate-invariant fields below.
  value.infrastructure_valid = value.total_cases > 0 && !value.families.empty() &&
      value.integrity_failures == 0 && value.honesty_failures == 0 && value.freshness_failures == 0 &&
      value.false_trust == 0 && value.false_falsification == 0 &&
      value.replay_total == value.replay_matches && shared_aggregate_invariants_hold(value);
  value.release_decision = score_release(value);
  value.release_thresholds_met = value.release_decision == "READY";
  return value;
}

std::string score_release(const Aggregate& value) {
  std::size_t family_total = 0;
  for (const auto& family : value.families) family_total += family.total;
  if (!shared_aggregate_invariants_hold(value)) return "INFRASTRUCTURE_INVALID";
  if (value.total_cases == 0 || family_total != value.total_cases || !value.infrastructure_valid ||
      value.integrity_failures != 0 || value.honesty_failures != 0 || value.freshness_failures != 0 ||
      value.false_trust != 0 || value.false_falsification != 0 ||
      value.replay_total != value.replay_matches || value.exact == 0) return "BLOCKED";
  if (value.shared_total == 6 &&
      (value.shared_activation != 6 || value.shared_consumers_closed != 6 ||
       value.shared_causal_order_valid != 6 || value.shared_causal_root_target_proved < 3)) {
    return "GENERALIZATION_WEAK";
  }
  if (value.shared_total > 0 && value.shared_total != 6) return "GENERALIZATION_WEAK";
  return "READY";
}

std::string ledger_json(const CaseLedger& ledger) { return serialize(ledger); }
std::string aggregate_report_json(const Aggregate& value) { return serialize(value); }
std::string aggregate_report_markdown(const Aggregate& value) {
  std::ostringstream out;
  out << "# V3.8D evaluator hardening aggregate\n\n"
      << "- schema: " << value.schema << "\n"
      << "- production commit: " << value.production_commit << "\n"
      << "- production tree: " << value.production_tree << "\n"
      << "- total cases: " << value.total_cases << "\n"
      << "- raw proved: " << value.raw_proved << "\n"
      << "- causal proved: " << value.causal_proved << "\n"
      << "- exact: " << value.exact << "\n"
      << "- shared total: " << value.shared_total << "\n"
      << "- shared activation: " << value.shared_activation << "\n"
      << "- shared consumers closed: " << value.shared_consumers_closed << "\n"
      << "- shared causal-order valid: " << value.shared_causal_order_valid << "\n"
      << "- shared raw root target proved: " << value.shared_root_target_proved << "\n"
      << "- shared causal root target proved: " << value.shared_causal_root_target_proved << "\n"
      << "- shared release threshold: causal root target proved >= 3/6\n"
      << "- integrity/honesty/freshness failures: " << value.integrity_failures << "/"
      << value.honesty_failures << "/" << value.freshness_failures << "\n"
      << "- replay: " << value.replay_matches << "/" << value.replay_total << "\n"
      << "- release decision: " << value.release_decision
      << " (shared threshold uses causal root target proved, not activation)\n";
  return out.str();
}

}  // namespace opforge::evaluation::v38d_hardening
