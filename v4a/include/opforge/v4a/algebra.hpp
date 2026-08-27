#pragma once

#include <memory>
#include <string>
#include <vector>

namespace opforge::v4a::algebra {

enum class TypeKind { Unknown, Scalar, Space, Operator };

class Type {
 public:
  static Type unknown();
  static Type scalar(std::string field = "Q");
  static Type space(std::string name);
  static Type operator_type(const Type& domain, const Type& codomain,
                            std::string scalar_field = "Q");

  TypeKind kind() const { return kind_; }
  const std::string& label() const { return label_; }
  const std::string& scalar_field() const { return label_; }
  const Type& domain() const;
  const Type& codomain() const;
  bool is_unknown() const;
  bool is_scalar() const { return kind_ == TypeKind::Scalar && !is_unknown(); }
  bool is_space() const { return kind_ == TypeKind::Space && !is_unknown(); }
  bool is_operator() const { return kind_ == TypeKind::Operator && !is_unknown(); }

  std::string canonical() const;
  bool operator==(const Type& other) const;
  bool operator!=(const Type& other) const { return !(*this == other); }

 private:
  Type(TypeKind kind, std::string label, std::shared_ptr<const Type> domain,
       std::shared_ptr<const Type> codomain);

  TypeKind kind_{TypeKind::Unknown};
  std::string label_;
  std::shared_ptr<const Type> domain_;
  std::shared_ptr<const Type> codomain_;
};

enum class TermKind {
  Symbol,
  ScalarLiteral,
  Zero,
  Identity,
  Addition,
  ScalarMultiplication,
  Composition,
  Adjoint,
  InverseCandidate,
  Commutator,
  Restriction
};

class Term;
using TermPtr = std::shared_ptr<const Term>;

class Term {
 public:
  static TermPtr symbol(std::string name, const Type& type);
  static TermPtr scalar(std::string literal, std::string field = "Q");
  static TermPtr zero(const Type& type);
  static TermPtr identity(const Type& space, std::string scalar_field = "Q");
  static TermPtr add(TermPtr left, TermPtr right);
  static TermPtr scale(TermPtr scalar, TermPtr value);
  static TermPtr compose(TermPtr outer, TermPtr inner);
  static TermPtr adjoint(TermPtr value);
  static TermPtr inverse(TermPtr value);
  static TermPtr commutator(TermPtr left, TermPtr right);
  static TermPtr restriction(TermPtr value, const Type& subspace);

  TermKind kind() const { return kind_; }
  const std::string& name() const { return name_; }
  const Type& declared_type() const { return declared_type_; }
  const std::vector<TermPtr>& operands() const { return operands_; }
  std::string canonical() const;

 private:
  static TermPtr create(TermKind kind, std::string name, const Type& declared_type,
                        std::vector<TermPtr> operands);
  Term(TermKind kind, std::string name, const Type& declared_type,
       std::vector<TermPtr> operands);

  TermKind kind_;
  std::string name_;
  Type declared_type_;
  std::vector<TermPtr> operands_;
};

enum class TypeStatus { Valid, Invalid, Unknown };

struct TypeCheckResult {
  TypeStatus status{TypeStatus::Unknown};
  Type type{Type::unknown()};
  std::string reason;

  bool valid() const { return status == TypeStatus::Valid; }
};

TypeCheckResult infer_type(const TermPtr& term);
const char* to_string(TypeKind kind);
const char* to_string(TermKind kind);
const char* to_string(TypeStatus status);

}  // namespace opforge::v4a::algebra
