#pragma once

#include "opforge/semantic/layer23.hpp"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace opforge::rich {

// V2.3 semantic knowledge is deliberately indexed by epistemic state.  The
// index never turns an absent fact into a negative fact: absent/ambiguous data
// remains UNKNOWN and is kept out of trusted quotient decisions.
enum class SemanticKnowledgeState { Declared, Derived, Open, Unknown };

const char* to_string(SemanticKnowledgeState);

struct SemanticIndexMetrics {
  std::size_t primitive_total{0};
  std::size_t type_slice{0};
  std::size_t semantic_slice{0};
  std::size_t relevant_slice{0};
  std::size_t declared_properties{0};
  std::size_t derived_properties{0};
  std::size_t open_properties{0};
  std::size_t unknown_properties{0};
  std::size_t declared_relations{0};
  std::size_t derived_relations{0};
  std::size_t open_relations{0};
  std::size_t unknown_relations{0};

  std::string canonical() const;
};

struct SemanticIndexQuery {
  TypeRef target_type{TypeRef::unknown()};
  std::vector<OperatorProperty> required_properties;
  std::vector<SpaceRelationKind> required_relations;
  std::size_t max_depth{1};

  std::string canonical() const;
};

struct SemanticSlice {
  std::vector<SemanticId> type_admitted;
  std::vector<SemanticId> semantic_admitted;
  std::vector<SemanticId> relevant;

  std::string canonical() const;
};

class RichSemanticIndex {
public:
  static RichSemanticIndex build(const RichTheory&);

  const SemanticIndexMetrics& metrics() const { return metrics_; }
  std::vector<SemanticId> operators_by_signature(const std::string& domain,
                                                 const std::string& codomain) const;
  std::vector<SemanticId> operators_with_property(OperatorProperty,
                                                  SemanticKnowledgeState) const;
  RichStatus property_status(const SemanticId&, OperatorProperty,
                             std::vector<SemanticId>* provenance = nullptr) const;
  RichStatus relation_status(SpaceRelationKind, const SemanticId&, const SemanticId&,
                            std::vector<SemanticId>* provenance = nullptr) const;
  SemanticSlice slice(const SemanticIndexQuery&) const;
  std::vector<SemanticId> relevant_operators(const SemanticIndexQuery&) const;

private:
  const RichTheory* theory_{nullptr};
  SemanticIndexMetrics metrics_;
  std::map<std::string, std::vector<SemanticId>> by_signature_;
  std::map<OperatorProperty, std::map<SemanticKnowledgeState, std::vector<SemanticId>>> property_index_;
  std::map<SpaceRelationKind, std::map<SemanticKnowledgeState, std::vector<std::string>>> relation_index_;
};

}  // namespace opforge::rich
