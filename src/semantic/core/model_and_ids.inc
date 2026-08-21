const char* to_string(EpistemicStatus status) {
  switch (status) {
    case EpistemicStatus::Observation: return "observation";
    case EpistemicStatus::StructuralCandidate: return "structural_candidate";
    case EpistemicStatus::Conjecture: return "conjecture";
    case EpistemicStatus::StructuralDerivation: return "structural_derivation";
    case EpistemicStatus::NumericalSupport: return "numerical_support";
    case EpistemicStatus::SymbolicVerification: return "symbolic_verification";
    case EpistemicStatus::FormalVerification: return "formal_verification";
    case EpistemicStatus::Falsified: return "falsified";
    case EpistemicStatus::Unresolved: return "unresolved";
  }
  return "unknown";
}

const char* to_string(MigrationClass value) {
  switch (value) {
    case MigrationClass::FullyStructured: return "fully_structured";
    case MigrationClass::PartiallyStructured: return "partially_structured";
    case MigrationClass::LegacyUnparsed: return "legacy_unparsed";
    case MigrationClass::Unsupported: return "unsupported";
  }
  return "unknown";
}

const char* to_string(ConstraintKind value) {
  switch (value) {
    case ConstraintKind::Dimension: return "dimension";
    case ConstraintKind::Geometry: return "geometry";
    case ConstraintKind::Domain: return "domain";
    case ConstraintKind::Regularity: return "regularity";
    case ConstraintKind::Boundary: return "boundary";
    case ConstraintKind::Parameter: return "parameter";
    case ConstraintKind::DiscreteContinuous: return "discrete_continuous";
    case ConstraintKind::Structure: return "structure";
    case ConstraintKind::Index: return "index";
    case ConstraintKind::Generic: return "generic";
  }
  return "unknown";
}

const char* to_string(ConstraintRelation value) {
  switch (value) {
    case ConstraintRelation::Equals: return "equals";
    case ConstraintRelation::NotEquals: return "not_equals";
    case ConstraintRelation::AtLeast: return "at_least";
    case ConstraintRelation::AtMost: return "at_most";
    case ConstraintRelation::In: return "in";
    case ConstraintRelation::Has: return "has";
    case ConstraintRelation::Unknown: return "unknown";
  }
  return "unknown";
}

const char* to_string(RegimeCompatibility value) {
  switch (value) {
    case RegimeCompatibility::Compatible: return "compatible";
    case RegimeCompatibility::Incompatible: return "incompatible";
    case RegimeCompatibility::Equal: return "equal";
    case RegimeCompatibility::Unknown: return "unknown";
  }
  return "unknown";
}

const char* to_string(TypeCheckStatus value) {
  switch (value) {
    case TypeCheckStatus::Valid: return "valid";
    case TypeCheckStatus::Invalid: return "invalid";
    case TypeCheckStatus::Unknown: return "unknown";
  }
  return "unknown";
}

const char* to_string(ExpressionKind value) {
  switch (value) {
    case ExpressionKind::VariableReference: return "variable";
    case ExpressionKind::SymbolReference: return "symbol";
    case ExpressionKind::OperatorReference: return "operator";
    case ExpressionKind::IndexedOperatorReference: return "indexed_operator";
    case ExpressionKind::ParameterizedOperatorReference: return "parameterized_operator";
    case ExpressionKind::OperatorApplication: return "application";
    case ExpressionKind::Composition: return "composition";
    case ExpressionKind::Addition: return "addition";
    case ExpressionKind::ScalarMultiplication: return "scalar_multiplication";
    case ExpressionKind::DirectSum: return "direct_sum";
    case ExpressionKind::Adjoint: return "adjoint";
    case ExpressionKind::InverseCandidate: return "inverse_candidate";
    case ExpressionKind::Commutator: return "commutator";
    case ExpressionKind::Conjugation: return "conjugation";
    case ExpressionKind::Literal: return "literal";
    case ExpressionKind::Zero: return "zero";
    case ExpressionKind::Identity: return "identity";
  }
  return "unknown";
}

const char* to_string(JudgmentKind value) {
  switch (value) {
    case JudgmentKind::Equality: return "equality";
    case JudgmentKind::Implication: return "implication";
    case JudgmentKind::Equivalence: return "equivalence";
    case JudgmentKind::Membership: return "membership";
    case JudgmentKind::Definedness: return "definedness";
    case JudgmentKind::Inclusion: return "inclusion";
    case JudgmentKind::Commutation: return "commutation";
    case JudgmentKind::InverseLaw: return "inverse_law";
    case JudgmentKind::Annihilation: return "annihilation";
    case JudgmentKind::Nilpotence: return "nilpotence";
    case JudgmentKind::Decomposition: return "decomposition";
    case JudgmentKind::Approximation: return "approximation";
    case JudgmentKind::Correspondence: return "correspondence";
    case JudgmentKind::Analogy: return "analogy";
    case JudgmentKind::GenericRelation: return "generic_relation";
  }
  return "unknown";
}

const char* to_string(RewriteDirection value) {
  switch (value) {
    case RewriteDirection::None: return "none";
    case RewriteDirection::Forward: return "forward";
    case RewriteDirection::Reverse: return "reverse";
    case RewriteDirection::Both: return "both";
  }
  return "unknown";
}

const char* to_string(RewriteSafety value) {
  switch (value) {
    case RewriteSafety::Allowed: return "allowed";
    case RewriteSafety::Rejected: return "rejected";
    case RewriteSafety::Unknown: return "unknown";
  }
  return "unknown";
}

const char* to_string(ProofObligationStatus value) {
  switch (value) {
    case ProofObligationStatus::Unresolved: return "unresolved";
    case ProofObligationStatus::DischargedTrustedFact: return "discharged_trusted_fact";
    case ProofObligationStatus::DischargedStructuralDerivation: return "discharged_structural_derivation";
    case ProofObligationStatus::DischargedSymbolicCertificate: return "discharged_symbolic_certificate";
    case ProofObligationStatus::DischargedFormalCertificate: return "discharged_formal_certificate";
    case ProofObligationStatus::NumericallySupported: return "numerically_supported";
    case ProofObligationStatus::Unsupported: return "unsupported";
    case ProofObligationStatus::Falsified: return "falsified";
    case ProofObligationStatus::BlockedUnknown: return "blocked_unknown";
    case ProofObligationStatus::Contradicted: return "contradicted";
  }
  return "unknown";
}

const char* to_string(ConflictStatus value) {
  switch (value) {
    case ConflictStatus::NoContradiction: return "no_contradiction";
    case ConflictStatus::Contradiction: return "contradiction";
    case ConflictStatus::PotentialConflict: return "potential_conflict";
    case ConflictStatus::DisjointRegimes: return "disjoint_regimes";
    case ConflictStatus::Incomparable: return "incomparable";
    case ConflictStatus::Unknown: return "unknown";
  }
  return "unknown";
}

SemanticId deterministic_id(std::string_view prefix, std::string_view canonical) {
  std::uint64_t hash = 1469598103934665603ULL;
  for (const unsigned char byte : std::string(prefix) + "|" + std::string(canonical)) {
    hash ^= byte;
    hash *= 1099511628211ULL;
  }
  std::ostringstream out;
  out << prefix << "." << std::hex << std::setw(16) << std::setfill('0') << hash;
  return out.str();
}
