#include "opforge/v4a/algebra.hpp"

#include <sstream>
#include <utility>

namespace opforge::v4a::algebra {
namespace {

std::string token(const std::string& value) {
  return std::to_string(value.size()) + ":" + value;
}

TypeCheckResult invalid(std::string reason) {
  return {TypeStatus::Invalid, Type::unknown(), std::move(reason)};
}

TypeCheckResult unknown(std::string reason) {
  return {TypeStatus::Unknown, Type::unknown(), std::move(reason)};
}

TypeCheckResult valid(const Type& type) {
  return {TypeStatus::Valid, type, {}};
}

TypeCheckResult child_result(const TermPtr& term, const char* role,
                            bool& invalid_child, bool& unknown_child) {
  const auto result = infer_type(term);
  if (result.status == TypeStatus::Invalid) invalid_child = true;
  if (result.status == TypeStatus::Unknown) unknown_child = true;
  if (result.status == TypeStatus::Invalid || result.status == TypeStatus::Unknown) {
    return {result.status, Type::unknown(), std::string(role) + ": " + result.reason};
  }
  return result;
}

TypeCheckResult unresolved_children(bool invalid_child, bool unknown_child,
                                    const char* reason) {
  if (invalid_child) return invalid(reason);
  if (unknown_child) return unknown(reason);
  return valid(Type::unknown());
}

}  // namespace

Type::Type(TypeKind kind, std::string label, std::shared_ptr<const Type> domain,
           std::shared_ptr<const Type> codomain)
    : kind_(kind),
      label_(std::move(label)),
      domain_(std::move(domain)),
      codomain_(std::move(codomain)) {}

Type Type::unknown() { return Type(TypeKind::Unknown, {}, nullptr, nullptr); }

Type Type::scalar(std::string field) {
  return Type(TypeKind::Scalar, std::move(field), nullptr, nullptr);
}

Type Type::space(std::string name) {
  return Type(TypeKind::Space, std::move(name), nullptr, nullptr);
}

Type Type::operator_type(const Type& domain, const Type& codomain,
                        std::string scalar_field) {
  return Type(TypeKind::Operator, std::move(scalar_field),
              std::make_shared<const Type>(domain),
              std::make_shared<const Type>(codomain));
}

const Type& Type::domain() const {
  static const Type unknown_type = Type::unknown();
  return domain_ ? *domain_ : unknown_type;
}

const Type& Type::codomain() const {
  static const Type unknown_type = Type::unknown();
  return codomain_ ? *codomain_ : unknown_type;
}

bool Type::is_unknown() const {
  if (kind_ == TypeKind::Unknown || label_.empty()) return true;
  if (kind_ != TypeKind::Operator) return false;
  return !domain_ || !codomain_ || domain_->is_unknown() || codomain_->is_unknown();
}

std::string Type::canonical() const {
  switch (kind_) {
    case TypeKind::Unknown:
      return "unknown";
    case TypeKind::Scalar:
      return "scalar(" + token(label_) + ")";
    case TypeKind::Space:
      return "space(" + token(label_) + ")";
    case TypeKind::Operator:
      return "operator(" + token(label_) + "," + domain().canonical() + "," +
             codomain().canonical() + ")";
  }
  return "unknown";
}

bool Type::operator==(const Type& other) const {
  if (kind_ != other.kind_ || label_ != other.label_) return false;
  if (kind_ != TypeKind::Operator) return true;
  return domain() == other.domain() && codomain() == other.codomain();
}

Term::Term(TermKind kind, std::string name, const Type& declared_type,
           std::vector<TermPtr> operands)
    : kind_(kind),
      name_(std::move(name)),
      declared_type_(declared_type),
      operands_(std::move(operands)) {}

TermPtr Term::create(TermKind kind, std::string name, const Type& declared_type,
                     std::vector<TermPtr> operands) {
  return TermPtr(new Term(kind, std::move(name), declared_type, std::move(operands)));
}

TermPtr Term::symbol(std::string name, const Type& type) {
  return create(TermKind::Symbol, std::move(name), type, {});
}

TermPtr Term::scalar(std::string literal, std::string field) {
  return create(TermKind::ScalarLiteral, std::move(literal), Type::scalar(std::move(field)), {});
}

TermPtr Term::zero(const Type& type) {
  return create(TermKind::Zero, {}, type, {});
}

TermPtr Term::identity(const Type& space, std::string scalar_field) {
  return create(TermKind::Identity, {},
                Type::operator_type(space, space, std::move(scalar_field)), {});
}

TermPtr Term::add(TermPtr left, TermPtr right) {
  return create(TermKind::Addition, {}, Type::unknown(), {std::move(left), std::move(right)});
}

TermPtr Term::scale(TermPtr scalar_term, TermPtr value) {
  return create(TermKind::ScalarMultiplication, {}, Type::unknown(),
                {std::move(scalar_term), std::move(value)});
}

TermPtr Term::compose(TermPtr outer, TermPtr inner) {
  return create(TermKind::Composition, {}, Type::unknown(),
                {std::move(outer), std::move(inner)});
}

TermPtr Term::adjoint(TermPtr value) {
  return create(TermKind::Adjoint, {}, Type::unknown(), {std::move(value)});
}

TermPtr Term::inverse(TermPtr value) {
  return create(TermKind::InverseCandidate, {}, Type::unknown(), {std::move(value)});
}

TermPtr Term::commutator(TermPtr left, TermPtr right) {
  return create(TermKind::Commutator, {}, Type::unknown(),
                {std::move(left), std::move(right)});
}

TermPtr Term::restriction(TermPtr value, const Type& subspace) {
  // The subspace is a typed space witness carried by the immutable term. Its
  // inclusion into the operator domain remains a context-level obligation.
  return create(TermKind::Restriction, {}, Type::unknown(),
                {std::move(value), Term::symbol(subspace.label(), subspace)});
}

std::string Term::canonical() const {
  std::ostringstream out;
  switch (kind_) {
    case TermKind::Symbol:
      out << "symbol(" << token(name_) << "," << declared_type_.canonical() << ")";
      break;
    case TermKind::ScalarLiteral:
      out << "scalar-literal(" << token(name_) << "," << declared_type_.canonical() << ")";
      break;
    case TermKind::Zero:
      out << "zero(" << declared_type_.canonical() << ")";
      break;
    case TermKind::Identity:
      out << "identity(" << declared_type_.canonical() << ")";
      break;
    case TermKind::Addition:
      out << "add(";
      break;
    case TermKind::ScalarMultiplication:
      out << "scale(";
      break;
    case TermKind::Composition:
      out << "compose(";
      break;
    case TermKind::Adjoint:
      out << "adjoint(";
      break;
    case TermKind::InverseCandidate:
      out << "inverse(";
      break;
    case TermKind::Commutator:
      out << "commutator(";
      break;
    case TermKind::Restriction:
      out << "restriction(";
      break;
  }
  if (!operands_.empty()) {
    for (std::size_t index = 0; index < operands_.size(); ++index) {
      if (index != 0) out << ",";
      out << (operands_[index] ? operands_[index]->canonical() : "null");
    }
    out << ")";
  }
  return out.str();
}

TypeCheckResult infer_type(const TermPtr& term) {
  if (!term) return invalid("null term");

  switch (term->kind()) {
    case TermKind::Symbol:
    case TermKind::ScalarLiteral:
    case TermKind::Zero: {
      if (term->declared_type().is_unknown()) return unknown("term type is unknown");
      if (term->kind() == TermKind::Zero && !term->declared_type().is_scalar() &&
          !term->declared_type().is_operator())
        return invalid("zero must have a scalar or operator type");
      return valid(term->declared_type());
    }

    case TermKind::Identity: {
      const auto& type = term->declared_type();
      if (type.is_unknown()) return unknown("identity space is unknown");
      if (!type.is_operator() || type.domain() != type.codomain())
        return invalid("identity must be an endomorphism");
      return valid(type);
    }

    case TermKind::Addition: {
      if (term->operands().size() != 2) return invalid("addition requires two operands");
      bool invalid_child = false;
      bool unknown_child = false;
      const auto left = child_result(term->operands()[0], "left operand", invalid_child, unknown_child);
      const auto right = child_result(term->operands()[1], "right operand", invalid_child, unknown_child);
      if (invalid_child || unknown_child)
        return unresolved_children(invalid_child, unknown_child, "addition operand type is unresolved");
      if (left.type != right.type) return invalid("addition operands have different types");
      if (!left.type.is_scalar() && !left.type.is_operator())
        return invalid("addition requires scalar or operator operands");
      return valid(left.type);
    }

    case TermKind::ScalarMultiplication: {
      if (term->operands().size() != 2)
        return invalid("scalar multiplication requires scalar and value operands");
      bool invalid_child = false;
      bool unknown_child = false;
      const auto scalar = child_result(term->operands()[0], "scalar operand", invalid_child, unknown_child);
      const auto value = child_result(term->operands()[1], "value operand", invalid_child, unknown_child);
      if (invalid_child || unknown_child)
        return unresolved_children(invalid_child, unknown_child, "scalar multiplication operand type is unresolved");
      if (!scalar.type.is_scalar()) return invalid("left scalar multiplication operand is not scalar");
      if (!value.type.is_scalar() && !value.type.is_operator())
        return invalid("scalar multiplication value is not algebraic");
      if (scalar.type.scalar_field() != value.type.scalar_field())
        return invalid("scalar field does not match value field");
      return valid(value.type);
    }

    case TermKind::Composition: {
      if (term->operands().size() != 2) return invalid("composition requires outer and inner operands");
      bool invalid_child = false;
      bool unknown_child = false;
      const auto outer = child_result(term->operands()[0], "outer operand", invalid_child, unknown_child);
      const auto inner = child_result(term->operands()[1], "inner operand", invalid_child, unknown_child);
      if (invalid_child || unknown_child)
        return unresolved_children(invalid_child, unknown_child, "composition operand type is unresolved");
      if (!outer.type.is_operator() || !inner.type.is_operator())
        return invalid("composition requires operator operands");
      if (outer.type.scalar_field() != inner.type.scalar_field())
        return invalid("composition operands use different scalar fields");
      if (outer.type.domain() != inner.type.codomain())
        return invalid("outer operator domain does not match inner operator codomain");
      return valid(Type::operator_type(inner.type.domain(), outer.type.codomain(),
                                       outer.type.scalar_field()));
    }

    case TermKind::Adjoint:
    case TermKind::InverseCandidate: {
      if (term->operands().size() != 1) return invalid("unary operator constructor requires one operand");
      const auto child = infer_type(term->operands()[0]);
      if (child.status != TypeStatus::Valid)
        return {child.status, Type::unknown(), "unary operator operand type is unresolved"};
      if (!child.type.is_operator()) return invalid("unary operator constructor requires an operator");
      return valid(Type::operator_type(child.type.codomain(), child.type.domain(),
                                       child.type.scalar_field()));
    }

    case TermKind::Commutator: {
      if (term->operands().size() != 2) return invalid("commutator requires two operands");
      bool invalid_child = false;
      bool unknown_child = false;
      const auto left = child_result(term->operands()[0], "left operand", invalid_child, unknown_child);
      const auto right = child_result(term->operands()[1], "right operand", invalid_child, unknown_child);
      if (invalid_child || unknown_child)
        return unresolved_children(invalid_child, unknown_child, "commutator operand type is unresolved");
      if (!left.type.is_operator() || !right.type.is_operator())
        return invalid("commutator requires operator operands");
      if (left.type.scalar_field() != right.type.scalar_field() ||
          left.type.domain() != left.type.codomain() ||
          right.type.domain() != right.type.codomain() ||
          left.type.domain() != right.type.domain())
        return invalid("commutator requires compatible endomorphisms");
      return valid(left.type);
    }
    case TermKind::Restriction: {
      if (term->operands().size() != 2)
        return invalid("restriction requires an operator and subspace witness");
      bool invalid_child = false;
      bool unknown_child = false;
      const auto value = child_result(term->operands()[0], "restricted operator",
                                      invalid_child, unknown_child);
      const auto subspace = child_result(term->operands()[1], "subspace witness",
                                         invalid_child, unknown_child);
      if (invalid_child || unknown_child)
        return unresolved_children(invalid_child, unknown_child,
                                   "restriction type is unresolved");
      if (!value.type.is_operator())
        return invalid("restriction requires an operator-valued child");
      if (!subspace.type.is_space())
        return invalid("restriction requires a space-valued subspace witness");
      return valid(Type::operator_type(subspace.type, value.type.codomain(),
                                       value.type.scalar_field()));
    }
  }
  return unknown("unsupported term kind");
}

const char* to_string(TypeKind kind) {
  switch (kind) {
    case TypeKind::Unknown: return "unknown";
    case TypeKind::Scalar: return "scalar";
    case TypeKind::Space: return "space";
    case TypeKind::Operator: return "operator";
  }
  return "unknown";
}

const char* to_string(TermKind kind) {
  switch (kind) {
    case TermKind::Symbol: return "symbol";
    case TermKind::ScalarLiteral: return "scalar_literal";
    case TermKind::Zero: return "zero";
    case TermKind::Identity: return "identity";
    case TermKind::Addition: return "addition";
    case TermKind::ScalarMultiplication: return "scalar_multiplication";
    case TermKind::Composition: return "composition";
    case TermKind::Adjoint: return "adjoint";
    case TermKind::InverseCandidate: return "inverse_candidate";
    case TermKind::Commutator: return "commutator";
    case TermKind::Restriction: return "restriction";
  }
  return "unknown";
}

const char* to_string(TypeStatus status) {
  switch (status) {
    case TypeStatus::Valid: return "valid";
    case TypeStatus::Invalid: return "invalid";
    case TypeStatus::Unknown: return "unknown";
  }
  return "unknown";
}

}  // namespace opforge::v4a::algebra
