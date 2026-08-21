// Layer 21 constructor catalog.
std::vector<ConstructorSchema> ConstructorCatalog::default_schemas() {
  auto make = [](SemanticId id, ConstructorFamily family, std::string name, std::size_t arity,
                 std::string output, std::size_t cost, bool open, bool unknown,
                 std::vector<std::string> inputs, std::vector<std::string> side) {
    ConstructorSchema schema;
    schema.id = std::move(id);
    schema.family = family;
    schema.name = std::move(name);
    schema.arity = arity;
    schema.output_type_derivation = std::move(output);
    schema.construction_cost = cost;
    schema.depth_cost = 1;
    schema.input_expression_requirements = std::move(inputs);
    schema.generated_side_conditions = std::move(side);
    schema.required_properties = schema.generated_side_conditions;
    switch (family) {
      case ConstructorFamily::Composition: schema.guaranteed_properties = {"COMPOSITION_FORM"}; break;
      case ConstructorFamily::Adjoint: schema.guaranteed_properties = {"ADJOINT_CANDIDATE_FORM"}; break;
      case ConstructorFamily::InverseCandidate: schema.guaranteed_properties = {"INVERSE_CANDIDATE_FORM"}; break;
      case ConstructorFamily::Commutator: schema.guaranteed_properties = {"COMMUTATOR_FORM"}; break;
      case ConstructorFamily::Conjugation: schema.guaranteed_properties = {"CONJUGATION_FORM"}; break;
      case ConstructorFamily::IndexedInstantiation: schema.guaranteed_properties = {"INDEXED_INSTANTIATION_FORM"}; break;
      case ConstructorFamily::AntiCommutator: schema.guaranteed_properties = {"ANTI_COMMUTATOR_FORM"}; break;
      case ConstructorFamily::RestrictionExtension: schema.guaranteed_properties = {"RESTRICTION_EXTENSION_FORM"}; break;
    }
    schema.usable_in_open_discovery = open;
    schema.usable_in_goal_directed_synthesis = true;
    schema.allow_unknown_prerequisites = unknown;
    schema.provenance.entries.push_back({schema.id, "layer21-schema-catalog", "layer21-v1", schema.name});
    return schema;
  };
  std::vector<ConstructorSchema> result;
  result.push_back(make("layer21.schema.composition.v1", ConstructorFamily::Composition, "typed composition", 2,
                        "A:X->Y, B:Y->Z => B compose A:X->Z", 1, true, false,
                        {"operator expression", "operator expression"}, {"outer domain equals inner codomain"}));
  result.push_back(make("layer21.schema.adjoint.v1", ConstructorFamily::Adjoint, "adjoint candidate", 1,
                        "A:V->W => Adjoint(A):W->V", 2, false, true,
                        {"operator expression"}, {"inner-product/Hilbert-like structure on both spaces"}));
  result.push_back(make("layer21.schema.inverse.left.v1", ConstructorFamily::InverseCandidate, "left inverse candidate", 1,
                        "A:V->W => B:W->V with B compose A = I_V", 3, false, true,
                        {"operator expression"}, {"left inverse law"}));
  result.push_back(make("layer21.schema.inverse.right.v1", ConstructorFamily::InverseCandidate, "right inverse candidate", 1,
                        "A:V->W => B:W->V with A compose B = I_W", 3, false, true,
                        {"operator expression"}, {"right inverse law"}));
  result.push_back(make("layer21.schema.inverse.two-sided.v1", ConstructorFamily::InverseCandidate, "two-sided inverse candidate", 1,
                        "A:V->W => B:W->V with both inverse laws", 4, false, true,
                        {"operator expression"}, {"left and right inverse laws"}));
  result.push_back(make("layer21.schema.commutator.v1", ConstructorFamily::Commutator, "explicit commutator", 2,
                        "[A,B] = A compose B - B compose A for compatible endomorphisms", 4, false, true,
                        {"endomorphism", "endomorphism"}, {"additive/linear structure"}));
  result.push_back(make("layer21.schema.conjugation.v1", ConstructorFamily::Conjugation, "conjugation candidate", 2,
                        "T:V->W, A:W->W => T^-1 compose A compose T:V->V", 5, false, true,
                        {"transform", "endomorphism on transform target"}, {"transform invertibility"}));
  auto indexed = make("layer21.schema.indexed-instantiation.v1", ConstructorFamily::IndexedInstantiation,
                      "indexed family instantiation", 1, "A_k with declared index substitutions", 1, true, false,
                      {"indexed operator family"}, {"declared index parameters and offsets"});
  indexed.parameter_constraints = {"preserve family identity", "preserve declared index relationships"};
  result.push_back(std::move(indexed));
  return result;
}

std::vector<ConstructorSchema> ConstructorCatalog::schemas_for(const ConstructorGrammarPolicy& policy) {
  auto all = default_schemas();
  std::vector<ConstructorSchema> result;
  for (const auto& schema : all)
    if (enabled_schema(schema, policy)) result.push_back(schema);
  return result;
}

