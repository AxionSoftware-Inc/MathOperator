#include "opforge/semantic/layer23/semantic_index.hpp"

#include <algorithm>
#include <sstream>

namespace opforge::rich {
namespace {

const char* state_name(SemanticKnowledgeState state) {
  switch (state) {
    case SemanticKnowledgeState::Declared: return "DECLARED";
    case SemanticKnowledgeState::Derived: return "DERIVED";
    case SemanticKnowledgeState::Open: return "OPEN";
    case SemanticKnowledgeState::Unknown: return "UNKNOWN";
  }
  return "UNKNOWN";
}

SemanticKnowledgeState state_for(RichFactKind kind) {
  switch (kind) {
    case RichFactKind::DeclaredPropertyFact: return SemanticKnowledgeState::Declared;
    case RichFactKind::DerivedProperty: return SemanticKnowledgeState::Derived;
    case RichFactKind::OpenPropertyCandidate: return SemanticKnowledgeState::Open;
    case RichFactKind::UnknownProperty: return SemanticKnowledgeState::Unknown;
  }
  return SemanticKnowledgeState::Unknown;
}

std::string endpoint(std::string value) {
  for (int depth = 0; depth < 4 && value.rfind("type[", 0) == 0; ++depth) {
    const auto colon = value.find(':', 5);
    if (colon == std::string::npos) break;
    const auto length = static_cast<std::size_t>(std::stoul(value.substr(5, colon - 5)));
    const auto start = colon + 1;
    if (start + length > value.size()) break;
    value = value.substr(start, length);
  }
  return value;
}

std::pair<std::string, std::string> operator_endpoints(const TypeRef& type) {
  if (type.constructor != "Operator" || type.arguments.size() != 2) return {};
  return {endpoint(type.arguments[0].value), endpoint(type.arguments[1].value)};
}

std::string join(const std::vector<std::string>& values) {
  std::ostringstream out;
  for (const auto& value : values) out << value.size() << ':' << value;
  return out.str();
}

}  // namespace

const char* to_string(SemanticKnowledgeState state) { return state_name(state); }

std::string SemanticIndexMetrics::canonical() const {
  return std::to_string(primitive_total) + "|" + std::to_string(type_slice) + "|" +
         std::to_string(semantic_slice) + "|" + std::to_string(relevant_slice) + "|" +
         std::to_string(declared_properties) + "|" + std::to_string(derived_properties) + "|" +
         std::to_string(open_properties) + "|" + std::to_string(unknown_properties) + "|" +
         std::to_string(declared_relations) + "|" + std::to_string(derived_relations) + "|" +
         std::to_string(open_relations) + "|" + std::to_string(unknown_relations);
}

std::string SemanticIndexQuery::canonical() const {
  std::vector<std::string> properties;
  for (const auto property : required_properties) properties.emplace_back(to_string(property));
  std::vector<std::string> relations;
  for (const auto relation : required_relations) relations.emplace_back(to_string(relation));
  return target_type.canonical() + "|" + join(properties) + "|" + join(relations) + "|" + std::to_string(max_depth);
}

std::string SemanticSlice::canonical() const {
  const auto encode = [](const std::vector<SemanticId>& values) {
    std::ostringstream out;
    for (const auto& value : values) out << value.size() << ':' << value;
    return out.str();
  };
  return encode(type_admitted) + "|" + encode(semantic_admitted) + "|" + encode(relevant);
}

RichSemanticIndex RichSemanticIndex::build(const RichTheory& theory) {
  RichSemanticIndex index;
  index.theory_ = &theory;
  index.metrics_.primitive_total = theory.semantic_theory.operators.size();
  for (const auto& [id, declaration] : theory.semantic_theory.operators) {
    const auto [domain, codomain] = operator_endpoints(TypeRef::operator_type(declaration.domain, declaration.codomain));
    index.by_signature_[domain + "->" + codomain].push_back(id);
  }
  for (const auto& fact : theory.operator_properties) {
    const auto state = state_for(fact.fact_kind);
    index.property_index_[fact.property][state].push_back(fact.operator_id);
    switch (state) {
      case SemanticKnowledgeState::Declared: ++index.metrics_.declared_properties; break;
      case SemanticKnowledgeState::Derived: ++index.metrics_.derived_properties; break;
      case SemanticKnowledgeState::Open: ++index.metrics_.open_properties; break;
      case SemanticKnowledgeState::Unknown: ++index.metrics_.unknown_properties; break;
    }
  }
  for (const auto& relation : theory.space_relations) {
    const auto state = state_for(relation.fact_kind);
    index.relation_index_[relation.kind][state].push_back(relation.left + "->" + relation.right);
    switch (state) {
      case SemanticKnowledgeState::Declared: ++index.metrics_.declared_relations; break;
      case SemanticKnowledgeState::Derived: ++index.metrics_.derived_relations; break;
      case SemanticKnowledgeState::Open: ++index.metrics_.open_relations; break;
      case SemanticKnowledgeState::Unknown: ++index.metrics_.unknown_relations; break;
    }
  }
  for (auto& [_, ids] : index.by_signature_) std::sort(ids.begin(), ids.end());
  return index;
}

std::vector<SemanticId> RichSemanticIndex::operators_by_signature(const std::string& domain,
                                                                  const std::string& codomain) const {
  const auto found = by_signature_.find(domain + "->" + codomain);
  return found == by_signature_.end() ? std::vector<SemanticId>{} : found->second;
}

std::vector<SemanticId> RichSemanticIndex::operators_with_property(OperatorProperty property,
                                                                   SemanticKnowledgeState state) const {
  const auto property_found = property_index_.find(property);
  if (property_found == property_index_.end()) return {};
  const auto state_found = property_found->second.find(state);
  return state_found == property_found->second.end() ? std::vector<SemanticId>{} : state_found->second;
}

RichStatus RichSemanticIndex::property_status(const SemanticId& operator_id, OperatorProperty property,
                                              std::vector<SemanticId>* provenance) const {
  if (!theory_) return RichStatus::Unknown;
  const auto facts = theory_->facts_for(operator_id, property);
  bool open = false;
  for (const auto* fact : facts) {
    if (fact->fact_kind == RichFactKind::DeclaredPropertyFact || fact->fact_kind == RichFactKind::DerivedProperty) {
      if (provenance) provenance->push_back(fact->id);
      return RichStatus::Satisfied;
    }
    if (fact->fact_kind == RichFactKind::OpenPropertyCandidate) open = true;
  }
  return open ? RichStatus::Unknown : RichStatus::Unknown;
}

RichStatus RichSemanticIndex::relation_status(SpaceRelationKind kind, const SemanticId& left,
                                               const SemanticId& right, std::vector<SemanticId>* provenance) const {
  if (!theory_) return RichStatus::Unknown;
  for (const auto& relation : theory_->space_relations) {
    if (relation.kind != kind || relation.left != left || relation.right != right) continue;
    if (relation.fact_kind == RichFactKind::DeclaredPropertyFact || relation.fact_kind == RichFactKind::DerivedProperty) {
      if (provenance) provenance->push_back(relation.id);
      return RichStatus::Satisfied;
    }
    if (relation.fact_kind == RichFactKind::OpenPropertyCandidate) return RichStatus::Unknown;
    return RichStatus::Unknown;
  }
  return RichStatus::Unknown;
}

std::vector<SemanticId> RichSemanticIndex::relevant_operators(const SemanticIndexQuery& query) const {
  return slice(query).relevant;
}

SemanticSlice RichSemanticIndex::slice(const SemanticIndexQuery& query) const {
  SemanticSlice result;
  if (!theory_) return {};
  const auto [target_domain, target_codomain] = operator_endpoints(query.target_type);
  std::set<std::string> forward{target_domain};
  std::set<std::string> backward{target_codomain};
  std::set<SemanticId> type_ids;
  for (std::size_t level = 0; level <= query.max_depth; ++level) {
    std::set<std::string> next_forward = forward;
    std::set<std::string> next_backward = backward;
    for (const auto& [id, declaration] : theory_->semantic_theory.operators) {
      const auto [domain, codomain] = operator_endpoints(TypeRef::operator_type(declaration.domain, declaration.codomain));
      if (forward.contains(domain) || backward.contains(codomain)) {
        type_ids.insert(id);
        next_forward.insert(codomain);
        next_backward.insert(domain);
      }
    }
    forward = std::move(next_forward);
    backward = std::move(next_backward);
  }
  if (type_ids.empty())
    for (const auto& [id, _] : theory_->semantic_theory.operators) type_ids.insert(id);
  result.type_admitted.assign(type_ids.begin(), type_ids.end());
  std::set<SemanticId> semantic_ids;
  for (const auto& id : type_ids) {
    bool accepted = true;
    for (const auto property : query.required_properties)
      if (property_status(id, property) == RichStatus::Violated) accepted = false;
    if (accepted) semantic_ids.insert(id);
  }
  result.semantic_admitted.assign(semantic_ids.begin(), semantic_ids.end());
  // Missing/open semantic prerequisites stay in the relevant slice.  The
  // index is a conservative admission index, not a truth oracle: only an
  // explicit contradiction may prune a primitive here.
  result.relevant = result.semantic_admitted;
  return result;
}

}  // namespace opforge::rich
