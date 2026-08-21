using reasoning::Problem;

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const char c : value) {
    switch (c) {
      case '\\': out << "\\\\"; break;
      case '"': out << "\\\""; break;
      case '\n': out << "\\n"; break;
      case '\r': out << "\\r"; break;
      case '\t': out << "\\t"; break;
      default: out << c; break;
    }
  }
  return out.str();
}

std::string q(const std::string& value) { return "\"" + json_escape(value) + "\""; }

std::string string_array(const std::vector<std::string>& values) {
  std::ostringstream out;
  out << "[";
  for (std::size_t i = 0; i < values.size(); ++i) {
    if (i) out << ",";
    out << q(values[i]);
  }
  out << "]";
  return out.str();
}

std::string hash_text(const std::string& value) {
  return semantic::deterministic_id("layer26b-digest", value);
}

std::string shell_hash(const std::string& path) {
  const std::string command = "shasum -a 256 " + path;
  FILE* pipe = ::popen(command.c_str(), "r");
  if (!pipe) return {};
  char buffer[512]{};
  std::string output;
  if (std::fgets(buffer, sizeof(buffer), pipe)) output = buffer;
  ::pclose(pipe);
  const auto space = output.find(' ');
  return space == std::string::npos ? std::string{} : output.substr(0, space);
}

Context empty_context() {
  Context context;
  context.active_regime.refresh_id();
  context.refresh_id();
  return context;
}

void add_structure(Context& context, const std::string& key, const std::string& value) {
  Assumption assumption;
  assumption.predicate = "fresh-evaluation-structure";
  assumption.constraint = Constraint{ConstraintKind::Structure, ConstraintRelation::Has, key, value};
  assumption.structure = MigrationClass::FullyStructured;
  assumption.refresh_id();
  context.assumptions.push_back(std::move(assumption));
  context.refresh_id();
}

TypeRef op_type(const std::string& domain, const std::string& codomain) {
  return TypeRef::operator_type(TypeRef::named(domain), TypeRef::named(codomain));
}

struct Spec {
  std::string id;
  std::string tier;
  std::string category;
  std::string family;
  std::string hidden_target;
  std::string expected_expression;
  std::string relation;
  std::vector<std::string> removed;
  std::vector<std::string> prerequisites;
  std::vector<std::string> fingerprint;
  std::string nearest_historical_family;
  std::string target_visibility{"target-public/path-hidden"};
  std::string path{"L21"};
  std::size_t depth{1};
  std::size_t budget{0};
  bool positive{true};
  bool opaque{false};
  bool ablated{false};
  Problem problem;
};

void add_operator(Theory& theory, const std::string& id, const TypeRef& domain, const TypeRef& codomain,
                  bool indexed = false) {
  OperatorDeclaration declaration;
  declaration.id = id;
  declaration.name = "operator";
  declaration.domain = domain;
  declaration.codomain = codomain;
  declaration.provenance = "fresh-evaluation-fixture";
  if (indexed) declaration.index_parameters = {"k"};
  theory.add_operator(std::move(declaration));
}

std::string op_id(std::size_t number, const std::string& role, bool opaque) {
  if (opaque) {
    static const std::map<std::string, std::string> ids{{"p", "op_017"}, {"q", "op_044"}, {"r", "op_063"},
                                                        {"s", "op_081"}, {"g", "op_029"}, {"x", "op_052"},
                                                        {"f", "op_071"}, {"d", "op_093"}};
    const auto found = ids.find(role);
    return found == ids.end() ? "op_" + std::to_string(100 + number) : found->second;
  }
  return "fresh.op." + std::to_string(number) + "." + role;
}

std::string negative_variant(std::size_t number) {
  static const std::vector<std::string> variants = {
      "false-required-property", "missing-space-relation", "wrong-tensor-structure", "wrong-index-offset",
      "missing-context-assumption", "regime-conflict", "partial-semantic-fact", "analogy-temptation",
      "inverse-signature-without-law", "unsupported-semantic-language"};
  return variants[number % variants.size()];
}
