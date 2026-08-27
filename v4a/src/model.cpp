#include "opforge/v4a/model.hpp"

#include <algorithm>
#include <charconv>
#include <functional>
#include <limits>
#include <numeric>
#include <sstream>
#include <utility>

namespace opforge::v4a::model {
namespace {

using algebra::Term;
using algebra::TermKind;
using algebra::TermPtr;
using algebra::Type;

std::int64_t absolute(std::int64_t value) { return value < 0 ? -value : value; }

std::optional<std::int64_t> parse_integer(const std::string& text) {
  std::int64_t value = 0;
  const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value);
  if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size()) return std::nullopt;
  return value;
}

std::optional<Rational> parse_rational(const std::string& text) {
  const auto slash = text.find('/');
  if (slash == std::string::npos) {
    const auto integer = parse_integer(text);
    return integer ? std::optional<Rational>(Rational(*integer)) : std::nullopt;
  }
  const auto numerator = parse_integer(text.substr(0, slash));
  const auto denominator = parse_integer(text.substr(slash + 1));
  if (!numerator || !denominator || *denominator == 0) return std::nullopt;
  return Rational(*numerator, *denominator);
}

EvaluationResult invalid(std::string reason) { return {false, {}, std::move(reason)}; }
EvaluationResult valid(Value value) { return {true, std::move(value), {}}; }

bool equal_values(const Value& left, const Value& right) {
  if (left.scalar != right.scalar) return false;
  return left.scalar ? left.scalar_value == right.scalar_value
                     : left.matrix_value == right.matrix_value;
}

void collect_symbols(const TermPtr& term, std::map<std::string, Type>& symbols,
                     std::string& reason) {
  if (!term || !reason.empty()) return;
  if (term->kind() == TermKind::Symbol) {
    const auto type = algebra::infer_type(term);
    if (type.status != algebra::TypeStatus::Valid || !type.type.is_operator()) {
      reason = "model search requires known operator-valued symbols";
      return;
    }
    const auto found = symbols.find(term->name());
    if (found != symbols.end() && found->second != type.type)
      reason = "symbol has conflicting operator types";
    else
      symbols.insert_or_assign(term->name(), type.type);
  }
  for (const auto& operand : term->operands()) collect_symbols(operand, symbols, reason);
}

void collect_symbols(const proof::Equality& equality, std::map<std::string, Type>& symbols,
                     std::string& reason) {
  collect_symbols(equality.left, symbols, reason);
  collect_symbols(equality.right, symbols, reason);
}

std::vector<Matrix> candidate_matrices(std::size_t dimension,
                                       const std::vector<Rational>& values,
                                       const ModelSearchPolicy& policy) {
  std::vector<Matrix> result;
  const auto contains_value = [&](const Rational& value) {
    return std::find(values.begin(), values.end(), value) != values.end();
  };
  if ((policy.family != MatrixFamily::Dense && !contains_value(Rational(0))) ||
      (policy.family == MatrixFamily::Projection && !contains_value(Rational(1))))
    return result;
  Matrix current = Matrix::zero(dimension, dimension);
  const std::size_t count = dimension * dimension;
  const std::size_t maximum = policy.max_candidates_per_symbol;
  std::function<void(std::size_t)> generate_dense = [&](std::size_t index) {
    if (result.size() >= maximum) return;
    if (index == count) {
      result.push_back(current);
      return;
    }
    const auto row = index / dimension;
    const auto column = index % dimension;
    for (const auto& value : values) {
      current.at(row, column) = value;
      generate_dense(index + 1);
      if (result.size() >= maximum) return;
    }
  };
  if (policy.family == MatrixFamily::Dense) {
    generate_dense(0);
    return result;
  }

  std::vector<Rational> nonzero_values;
  for (const auto& value : values) {
    if (value.is_zero()) continue;
    if (std::find(nonzero_values.begin(), nonzero_values.end(), value) == nonzero_values.end())
      nonzero_values.push_back(value);
  }
  if (policy.family == MatrixFamily::Projection) {
    std::function<void(std::size_t)> generate_projection = [&](std::size_t index) {
      if (result.size() >= maximum) return;
      if (index == dimension) {
        result.push_back(current);
        return;
      }
      current.at(index, index) = Rational(0);
      generate_projection(index + 1);
      if (result.size() >= maximum) return;
      current.at(index, index) = Rational(1);
      generate_projection(index + 1);
    };
    generate_projection(0);
    return result;
  }
  if (policy.family == MatrixFamily::Nilpotent ||
      policy.family == MatrixFamily::WeightedShift) {
    std::vector<std::pair<std::size_t, std::size_t>> positions;
    if (policy.family == MatrixFamily::WeightedShift) {
      for (std::size_t row = 0; row + 1 < dimension; ++row)
        positions.emplace_back(row, row + 1);
    } else {
      for (std::size_t row = 0; row < dimension; ++row)
        for (std::size_t column = row + 1; column < dimension; ++column)
          positions.emplace_back(row, column);
    }
    if (nonzero_values.empty()) nonzero_values.push_back(Rational(1));
    const auto nonzero_limit = policy.max_nonzero_entries == 0
                                   ? positions.size()
                                   : std::min(policy.max_nonzero_entries, positions.size());
    std::function<void(std::size_t, std::size_t)> generate_structured =
        [&](std::size_t index, std::size_t nonzero_count) {
          if (result.size() >= maximum) return;
          if (index == positions.size()) {
            result.push_back(current);
            return;
          }
          const auto [row, column] = positions[index];
          current.at(row, column) = Rational(0);
          generate_structured(index + 1, nonzero_count);
          if (result.size() >= maximum || nonzero_count >= nonzero_limit) return;
          for (const auto& value : nonzero_values) {
            current.at(row, column) = value;
            generate_structured(index + 1, nonzero_count + 1);
            if (result.size() >= maximum) return;
          }
        };
    generate_structured(0, 0);
    return result;
  }
  std::function<void(std::size_t, std::size_t)> generate_sparse =
      [&](std::size_t index, std::size_t nonzero_count) {
        if (result.size() >= maximum) return;
        if (index == count) {
          result.push_back(current);
          return;
        }
        const auto row = index / dimension;
        const auto column = index % dimension;
        current.at(row, column) = Rational(0);
        generate_sparse(index + 1, nonzero_count);
        if (result.size() >= maximum || nonzero_count >= policy.max_nonzero_entries) return;
        for (const auto& value : nonzero_values) {
          current.at(row, column) = value;
          generate_sparse(index + 1, nonzero_count + 1);
          if (result.size() >= maximum) return;
        }
      };
  generate_sparse(0, 0);
  return result;
}

bool satisfy_facts(const std::vector<proof::Fact>& facts, const Model& model) {
  for (const auto& fact : facts) {
    if (fact.kind != proof::FactKind::Invertible || !fact.term) continue;
    const auto evaluated = evaluate(fact.term, model);
    if (!evaluated.valid || evaluated.value.scalar || !evaluated.value.matrix_value.inverse()) return false;
  }
  return true;
}

bool satisfy_equalities(const std::vector<proof::Equality>& equalities, const Model& model) {
  for (const auto& equality : equalities) {
    const auto left = evaluate(equality.left, model);
    const auto right = evaluate(equality.right, model);
    if (!left.valid || !right.valid || !equal_values(left.value, right.value)) return false;
  }
  return true;
}

bool identity_side(const proof::Equality& equality, TermPtr& identity,
                  TermPtr& expression) {
  if (equality.left && equality.left->kind() == TermKind::Identity) {
    identity = equality.left;
    expression = equality.right;
    return true;
  }
  if (equality.right && equality.right->kind() == TermKind::Identity) {
    identity = equality.right;
    expression = equality.left;
    return true;
  }
  return false;
}

bool shift_isometry_relation(const proof::Equality& equality, TermPtr& symbol) {
  TermPtr identity;
  TermPtr expression;
  if (!identity_side(equality, identity, expression) || !expression ||
      expression->kind() != TermKind::Composition || expression->operands().size() != 2)
    return false;
  const auto& outer = expression->operands()[0];
  const auto& inner = expression->operands()[1];
  if (!outer || outer->kind() != TermKind::Adjoint || outer->operands().size() != 1 ||
      !inner || outer->operands()[0]->canonical() != inner->canonical())
    return false;
  const auto type = algebra::infer_type(inner);
  if (type.status != algebra::TypeStatus::Valid || !type.type.is_operator() ||
      type.type.domain() != type.type.codomain() || type.type.scalar_field() != "C")
    return false;
  symbol = inner;
  return true;
}

bool shift_coisometry_relation(const proof::Equality& equality, const TermPtr& symbol) {
  TermPtr identity;
  TermPtr expression;
  if (!identity_side(equality, identity, expression) || !expression ||
      expression->kind() != TermKind::Composition || expression->operands().size() != 2)
    return false;
  const auto& outer = expression->operands()[0];
  const auto& inner = expression->operands()[1];
  return outer && inner && outer->canonical() == symbol->canonical() &&
         inner->kind() == TermKind::Adjoint && inner->operands().size() == 1 &&
         inner->operands()[0]->canonical() == symbol->canonical();
}

bool has_decomposed_model(const ExactCounterexampleCertificate& certificate) {
  return !certificate.declaration.dimensions.empty() ||
         !certificate.declaration.operator_types.empty() ||
         !certificate.assignment.operators.empty();
}

std::string entry_domain_canonical(const std::vector<Rational>& values) {
  std::string result = "entry-domain[";
  for (const auto& value : values) result += value.canonical() + ";";
  return result + "]";
}

std::string search_space_canonical(const ModelDeclaration& declaration,
                                   const ModelSearchPolicy& policy,
                                   const std::vector<Rational>& values,
                                   std::size_t search_bound) {
  return declaration.canonical() + "," + policy.canonical() + "," +
         entry_domain_canonical(values) + ",search-bound=" +
         std::to_string(search_bound);
}

bool valid_entry_domain(const std::vector<Rational>& values) {
  if (values.empty()) return false;
  for (const auto& value : values)
    if (!value.valid()) return false;
  return true;
}

bool matrix_entries_in_domain(const Matrix& matrix,
                              const std::vector<Rational>& values) {
  for (std::size_t row = 0; row < matrix.rows(); ++row)
    for (std::size_t column = 0; column < matrix.columns(); ++column)
      if (std::find(values.begin(), values.end(), matrix.at(row, column)) == values.end())
        return false;
  return true;
}

std::size_t matrix_nonzero_entries(const Matrix& matrix) {
  std::size_t count = 0;
  for (std::size_t row = 0; row < matrix.rows(); ++row)
    for (std::size_t column = 0; column < matrix.columns(); ++column)
      if (!matrix.at(row, column).is_zero()) ++count;
  return count;
}

bool matrix_matches_policy(const Matrix& matrix, const ModelSearchPolicy& policy,
                           const std::vector<Rational>& values) {
  if (!matrix.valid() || !matrix_entries_in_domain(matrix, values)) return false;
  if (policy.family == MatrixFamily::Dense) return true;
  if (policy.family == MatrixFamily::SparseBoundedEntries)
    return matrix_nonzero_entries(matrix) <= policy.max_nonzero_entries;
  if (matrix.rows() != matrix.columns()) return false;
  if (policy.family == MatrixFamily::Projection) {
    const auto square = matrix.multiply(matrix);
    if (!square || *square != matrix) return false;
    for (std::size_t row = 0; row < matrix.rows(); ++row) {
      for (std::size_t column = 0; column < matrix.columns(); ++column) {
        if (row == column) {
          if (matrix.at(row, column) != Rational(0) &&
              matrix.at(row, column) != Rational(1))
            return false;
        } else if (!matrix.at(row, column).is_zero()) {
          return false;
        }
      }
    }
    return true;
  }
  const auto nonzero_limit = policy.max_nonzero_entries == 0
                                 ? matrix.rows() * matrix.columns()
                                 : policy.max_nonzero_entries;
  if (matrix_nonzero_entries(matrix) > nonzero_limit) return false;
  for (std::size_t row = 0; row < matrix.rows(); ++row) {
    for (std::size_t column = 0; column < matrix.columns(); ++column) {
      const bool allowed = policy.family == MatrixFamily::WeightedShift
                               ? column == row + 1
                               : column > row;
      if (!allowed && !matrix.at(row, column).is_zero()) return false;
    }
  }
  return policy.family == MatrixFamily::Nilpotent ||
         policy.family == MatrixFamily::WeightedShift;
}

bool declaration_matches_certificate(const ExactCounterexampleCertificate& certificate,
                                      std::string& reason) {
  std::vector<TermPtr> roots{certificate.target.left, certificate.target.right};
  for (const auto& premise : certificate.premises) {
    roots.push_back(premise.left);
    roots.push_back(premise.right);
  }
  for (const auto& fact : certificate.facts)
    if (fact.kind == proof::FactKind::Invertible) roots.push_back(fact.term);
  const auto expected = declare(roots, certificate.declaration.dimensions, &reason);
  if (!reason.empty()) return false;
  if (expected.canonical() != certificate.declaration.canonical()) {
    reason = "counterexample declaration does not match its typed target and premises";
    return false;
  }
  return true;
}

bool prime_modulus(std::uint64_t value) {
  if (value < 2) return false;
  if (value % 2 == 0) return value == 2;
  for (std::uint64_t divisor = 3; divisor <= value / divisor; divisor += 2)
    if (value % divisor == 0) return false;
  return true;
}

std::uint64_t add_mod(std::uint64_t left, std::uint64_t right,
                      std::uint64_t modulus) {
  if (left >= modulus - right) return left - (modulus - right);
  return left + right;
}

std::uint64_t multiply_mod(std::uint64_t left, std::uint64_t right,
                           std::uint64_t modulus) {
  std::uint64_t result = 0;
  while (right != 0) {
    if (right & 1U) result = add_mod(result, left, modulus);
    right >>= 1U;
    if (right != 0) left = add_mod(left, left, modulus);
  }
  return result;
}

bool same_field(const FiniteField& left, const FiniteField& right) {
  return left.valid() && right.valid() && left.modulus() == right.modulus();
}

std::string finite_field_label(const FiniteField& field) {
  return "F" + std::to_string(field.modulus());
}

}  // namespace

Rational::Rational(std::int64_t numerator, std::int64_t denominator) {
  if (denominator == 0) {
    numerator_ = 0;
    denominator_ = 0;
    return;
  }
  if (denominator < 0) {
    numerator = -numerator;
    denominator = -denominator;
  }
  const auto divisor = std::gcd(absolute(numerator), denominator);
  numerator_ = numerator / divisor;
  denominator_ = denominator / divisor;
}

std::string Rational::canonical() const {
  return denominator_ == 1 ? std::to_string(numerator_)
                           : std::to_string(numerator_) + "/" + std::to_string(denominator_);
}

Rational Rational::operator+(const Rational& other) const {
  return Rational(numerator_ * other.denominator_ + other.numerator_ * denominator_,
                  denominator_ * other.denominator_);
}

Rational Rational::operator-(const Rational& other) const { return *this + (-other); }

Rational Rational::operator*(const Rational& other) const {
  return Rational(numerator_ * other.numerator_, denominator_ * other.denominator_);
}

Rational Rational::operator/(const Rational& other) const {
  return Rational(numerator_ * other.denominator_, denominator_ * other.numerator_);
}

Rational Rational::operator-() const { return Rational(-numerator_, denominator_); }

bool Rational::operator==(const Rational& other) const {
  return numerator_ == other.numerator_ && denominator_ == other.denominator_;
}

Matrix::Matrix(std::size_t rows, std::size_t columns)
    : rows_(rows), columns_(columns), values_(rows * columns) {}

Matrix Matrix::zero(std::size_t rows, std::size_t columns) { return Matrix(rows, columns); }

Matrix Matrix::identity(std::size_t dimension) {
  Matrix result(dimension, dimension);
  for (std::size_t index = 0; index < dimension; ++index) result.at(index, index) = Rational(1);
  return result;
}

const Rational& Matrix::at(std::size_t row, std::size_t column) const {
  return values_[row * columns_ + column];
}

Rational& Matrix::at(std::size_t row, std::size_t column) {
  return values_[row * columns_ + column];
}

std::optional<Matrix> Matrix::add(const Matrix& other) const {
  if (rows_ != other.rows_ || columns_ != other.columns_) return std::nullopt;
  Matrix result(rows_, columns_);
  for (std::size_t row = 0; row < rows_; ++row)
    for (std::size_t column = 0; column < columns_; ++column)
      result.at(row, column) = at(row, column) + other.at(row, column);
  return result;
}

std::optional<Matrix> Matrix::subtract(const Matrix& other) const {
  if (rows_ != other.rows_ || columns_ != other.columns_) return std::nullopt;
  Matrix result(rows_, columns_);
  for (std::size_t row = 0; row < rows_; ++row)
    for (std::size_t column = 0; column < columns_; ++column)
      result.at(row, column) = at(row, column) - other.at(row, column);
  return result;
}

std::optional<Matrix> Matrix::multiply(const Matrix& other) const {
  if (columns_ != other.rows_) return std::nullopt;
  Matrix result = Matrix::zero(rows_, other.columns_);
  for (std::size_t row = 0; row < rows_; ++row) {
    for (std::size_t column = 0; column < other.columns_; ++column) {
      Rational value;
      for (std::size_t index = 0; index < columns_; ++index)
        value = value + at(row, index) * other.at(index, column);
      result.at(row, column) = value;
    }
  }
  return result;
}

Matrix Matrix::transpose() const {
  Matrix result(columns_, rows_);
  for (std::size_t row = 0; row < rows_; ++row)
    for (std::size_t column = 0; column < columns_; ++column)
      result.at(column, row) = at(row, column);
  return result;
}

std::optional<Matrix> Matrix::inverse() const {
  if (rows_ != columns_) return std::nullopt;
  const auto dimension = rows_;
  Matrix augmented = Matrix::zero(dimension, dimension * 2);
  for (std::size_t row = 0; row < dimension; ++row) {
    for (std::size_t column = 0; column < dimension; ++column) {
      augmented.at(row, column) = at(row, column);
      augmented.at(row, dimension + column) = row == column ? Rational(1) : Rational(0);
    }
  }
  for (std::size_t pivot = 0; pivot < dimension; ++pivot) {
    std::size_t pivot_row = pivot;
    while (pivot_row < dimension && augmented.at(pivot_row, pivot).is_zero()) ++pivot_row;
    if (pivot_row == dimension) return std::nullopt;
    if (pivot_row != pivot) {
      for (std::size_t column = 0; column < dimension * 2; ++column)
        std::swap(augmented.at(pivot, column), augmented.at(pivot_row, column));
    }
    const auto pivot_value = augmented.at(pivot, pivot);
    for (std::size_t column = 0; column < dimension * 2; ++column)
      augmented.at(pivot, column) = augmented.at(pivot, column) / pivot_value;
    for (std::size_t row = 0; row < dimension; ++row) {
      if (row == pivot) continue;
      const auto factor = augmented.at(row, pivot);
      if (factor.is_zero()) continue;
      for (std::size_t column = 0; column < dimension * 2; ++column)
        augmented.at(row, column) = augmented.at(row, column) - factor * augmented.at(pivot, column);
    }
  }
  Matrix result = Matrix::zero(dimension, dimension);
  for (std::size_t row = 0; row < dimension; ++row)
    for (std::size_t column = 0; column < dimension; ++column)
      result.at(row, column) = augmented.at(row, dimension + column);
  return result;
}

std::string Matrix::canonical() const {
  std::string result = std::to_string(rows_) + "x" + std::to_string(columns_) + "[";
  for (const auto& value : values_) result += value.canonical() + ";";
  return result + "]";
}

bool Matrix::valid() const {
  for (const auto& value : values_)
    if (!value.valid()) return false;
  return true;
}

bool Matrix::operator==(const Matrix& other) const {
  return rows_ == other.rows_ && columns_ == other.columns_ && values_ == other.values_;
}

std::string Model::canonical() const {
  std::string result = "model(dimensions=";
  for (const auto& [space, dimension] : dimensions)
    result += space + ":" + std::to_string(dimension) + ";";
  result += ",assignments=";
  for (const auto& [symbol, matrix] : assignments) result += symbol + ":" + matrix.canonical() + ";";
  return result + ")";
}

std::string ModelDeclaration::canonical() const {
  std::string result = "model-declaration(dimensions=";
  for (const auto& [space, dimension] : dimensions)
    result += space + ":" + std::to_string(dimension) + ";";
  result += ",operator-types=";
  for (const auto& [symbol, type] : operator_types)
    result += symbol + ":" + type.canonical() + ";";
  return result + ")";
}

std::optional<std::size_t> ModelDeclaration::dimension(const Type& space) const {
  if (!space.is_space()) return std::nullopt;
  const auto found = dimensions.find(space.label());
  return found == dimensions.end() ? std::nullopt : std::optional<std::size_t>(found->second);
}

std::string ModelAssignment::canonical() const {
  std::string result = "model-assignment(operators=";
  for (const auto& [symbol, matrix] : operators)
    result += symbol + ":" + matrix.canonical() + ";";
  return result + ")";
}

ModelDeclaration declare(const std::vector<TermPtr>& roots,
                         std::map<std::string, std::size_t> dimensions,
                         std::string* reason) {
  ModelDeclaration declaration;
  declaration.dimensions = std::move(dimensions);
  std::map<std::string, Type> symbols;
  std::string local_reason;
  for (const auto& root : roots) collect_symbols(root, symbols, local_reason);
  if (local_reason.empty()) {
    declaration.operator_types = std::move(symbols);
    for (const auto& [symbol, type] : declaration.operator_types) {
      (void)symbol;
      if (!declaration.dimension(type.domain()) || !declaration.dimension(type.codomain())) {
        local_reason = "model declaration is missing a referenced space dimension";
        break;
      }
    }
  }
  if (reason) *reason = local_reason;
  return declaration;
}

bool validate(const ModelDeclaration& declaration, const ModelAssignment& assignment,
              std::string* reason) {
  if (assignment.operators.size() != declaration.operator_types.size()) {
    if (reason) *reason = "model assignment is not complete for its declaration";
    return false;
  }
  for (const auto& [symbol, type] : declaration.operator_types) {
    const auto assigned = assignment.operators.find(symbol);
    if (assigned == assignment.operators.end()) {
      if (reason) *reason = "model assignment is missing an operator symbol";
      return false;
    }
    const auto rows = declaration.dimension(type.codomain());
    const auto columns = declaration.dimension(type.domain());
    if (!rows || !columns || assigned->second.rows() != *rows ||
        assigned->second.columns() != *columns) {
      if (reason) *reason = "operator assignment shape does not match its declared type";
      return false;
    }
  }
  for (const auto& [symbol, matrix] : assignment.operators) {
    (void)matrix;
    if (declaration.operator_types.find(symbol) == declaration.operator_types.end()) {
      if (reason) *reason = "model assignment contains an undeclared operator symbol";
      return false;
    }
  }
  if (reason) reason->clear();
  return true;
}

AssignmentResult assign(const ModelDeclaration& declaration,
                        std::map<std::string, Matrix> operators) {
  AssignmentResult result;
  result.assignment.operators = std::move(operators);
  result.valid = validate(declaration, result.assignment, &result.reason);
  return result;
}

FiniteField::FiniteField(std::uint64_t modulus)
    : modulus_(prime_modulus(modulus) &&
                       modulus <= static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())
                   ? modulus
                   : 0) {}

std::string FiniteField::canonical() const {
  return valid() ? finite_field_label(*this) : "invalid-finite-field";
}

FiniteFieldElement::FiniteFieldElement(FiniteField field, std::int64_t value)
    : field_(std::move(field)) {
  if (!field_.valid()) return;
  const auto modulus = field_.modulus();
  if (value >= 0) {
    value_ = static_cast<std::uint64_t>(value) % modulus;
    return;
  }
  const auto magnitude = static_cast<std::uint64_t>(-(value + 1)) + 1;
  const auto remainder = magnitude % modulus;
  value_ = remainder == 0 ? 0 : modulus - remainder;
}

std::string FiniteFieldElement::canonical() const {
  return field_.canonical() + ":" + std::to_string(value_);
}

FiniteFieldElement FiniteFieldElement::operator+(
    const FiniteFieldElement& other) const {
  if (!same_field(field_, other.field_)) return {};
  return FiniteFieldElement(field_, static_cast<std::int64_t>(
                                      add_mod(value_, other.value_, field_.modulus())));
}

FiniteFieldElement FiniteFieldElement::operator-(
    const FiniteFieldElement& other) const {
  if (!same_field(field_, other.field_)) return {};
  const auto modulus = field_.modulus();
  const auto difference = value_ >= other.value_ ? value_ - other.value_
                                                  : modulus - (other.value_ - value_);
  return FiniteFieldElement(field_, static_cast<std::int64_t>(difference));
}

FiniteFieldElement FiniteFieldElement::operator*(
    const FiniteFieldElement& other) const {
  if (!same_field(field_, other.field_)) return {};
  return FiniteFieldElement(field_, static_cast<std::int64_t>(
                                      multiply_mod(value_, other.value_, field_.modulus())));
}

FiniteFieldElement FiniteFieldElement::operator-() const {
  if (!field_.valid() || value_ == 0) return *this;
  return FiniteFieldElement(field_, static_cast<std::int64_t>(field_.modulus() - value_));
}

bool FiniteFieldElement::operator==(const FiniteFieldElement& other) const {
  return field_.valid() == other.field_.valid() &&
         (!field_.valid() || field_.modulus() == other.field_.modulus()) &&
         value_ == other.value_;
}

std::optional<FiniteFieldElement> FiniteFieldElement::inverse() const {
  if (!field_.valid() || value_ == 0) return std::nullopt;
  std::uint64_t exponent = field_.modulus() - 2;
  FiniteFieldElement base = *this;
  FiniteFieldElement result(field_, 1);
  while (exponent != 0) {
    if (exponent & 1U) result = result * base;
    exponent >>= 1U;
    if (exponent != 0) base = base * base;
  }
  return result;
}

FiniteFieldMatrix::FiniteFieldMatrix(FiniteField field, std::size_t rows,
                                     std::size_t columns)
    : field_(std::move(field)), rows_(rows), columns_(columns),
      values_(rows * columns) {}

FiniteFieldMatrix FiniteFieldMatrix::zero(FiniteField field, std::size_t rows,
                                          std::size_t columns) {
  return FiniteFieldMatrix(std::move(field), rows, columns);
}

FiniteFieldMatrix FiniteFieldMatrix::identity(FiniteField field,
                                              std::size_t dimension) {
  FiniteFieldMatrix result = zero(field, dimension, dimension);
  if (!result.field_.valid()) return result;
  for (std::size_t index = 0; index < dimension; ++index)
    result.values_[index * dimension + index] = 1 % result.field_.modulus();
  return result;
}

FiniteFieldElement FiniteFieldMatrix::at(std::size_t row, std::size_t column) const {
  return FiniteFieldElement(field_, static_cast<std::int64_t>(values_[row * columns_ + column]));
}

void FiniteFieldMatrix::set(std::size_t row, std::size_t column, std::int64_t value) {
  values_[row * columns_ + column] = FiniteFieldElement(field_, value).value();
}

std::optional<FiniteFieldMatrix> FiniteFieldMatrix::add(
    const FiniteFieldMatrix& other) const {
  if (!same_field(field_, other.field_) || rows_ != other.rows_ ||
      columns_ != other.columns_)
    return std::nullopt;
  FiniteFieldMatrix result = zero(field_, rows_, columns_);
  for (std::size_t index = 0; index < values_.size(); ++index)
    result.values_[index] = add_mod(values_[index], other.values_[index], field_.modulus());
  return result;
}

std::optional<FiniteFieldMatrix> FiniteFieldMatrix::subtract(
    const FiniteFieldMatrix& other) const {
  if (!same_field(field_, other.field_) || rows_ != other.rows_ ||
      columns_ != other.columns_)
    return std::nullopt;
  FiniteFieldMatrix result = zero(field_, rows_, columns_);
  for (std::size_t index = 0; index < values_.size(); ++index) {
    result.values_[index] = values_[index] >= other.values_[index]
                                ? values_[index] - other.values_[index]
                                : field_.modulus() - (other.values_[index] - values_[index]);
  }
  return result;
}

std::optional<FiniteFieldMatrix> FiniteFieldMatrix::multiply(
    const FiniteFieldMatrix& other) const {
  if (!same_field(field_, other.field_) || columns_ != other.rows_)
    return std::nullopt;
  FiniteFieldMatrix result = zero(field_, rows_, other.columns_);
  for (std::size_t row = 0; row < rows_; ++row) {
    for (std::size_t column = 0; column < other.columns_; ++column) {
      std::uint64_t value = 0;
      for (std::size_t index = 0; index < columns_; ++index)
        value = add_mod(value,
                        multiply_mod(values_[row * columns_ + index],
                                     other.values_[index * other.columns_ + column],
                                     field_.modulus()),
                        field_.modulus());
      result.values_[row * result.columns_ + column] = value;
    }
  }
  return result;
}

FiniteFieldMatrix FiniteFieldMatrix::scale(const FiniteFieldElement& scalar) const {
  if (!same_field(field_, scalar.field())) return {};
  FiniteFieldMatrix result = zero(field_, rows_, columns_);
  for (std::size_t index = 0; index < values_.size(); ++index)
    result.values_[index] = multiply_mod(values_[index], scalar.value(), field_.modulus());
  return result;
}

FiniteFieldMatrix FiniteFieldMatrix::transpose() const {
  FiniteFieldMatrix result = zero(field_, columns_, rows_);
  for (std::size_t row = 0; row < rows_; ++row)
    for (std::size_t column = 0; column < columns_; ++column)
      result.values_[column * result.columns_ + row] = values_[row * columns_ + column];
  return result;
}

std::optional<FiniteFieldMatrix> FiniteFieldMatrix::inverse() const {
  if (!field_.valid() || rows_ != columns_) return std::nullopt;
  const auto dimension = rows_;
  FiniteFieldMatrix augmented = zero(field_, dimension, dimension * 2);
  for (std::size_t row = 0; row < dimension; ++row) {
    for (std::size_t column = 0; column < dimension; ++column) {
      augmented.values_[row * augmented.columns_ + column] = values_[row * columns_ + column];
      augmented.values_[row * augmented.columns_ + dimension + column] =
          row == column ? 1 % field_.modulus() : 0;
    }
  }
  for (std::size_t pivot = 0; pivot < dimension; ++pivot) {
    std::size_t pivot_row = pivot;
    while (pivot_row < dimension &&
           augmented.values_[pivot_row * augmented.columns_ + pivot] == 0)
      ++pivot_row;
    if (pivot_row == dimension) return std::nullopt;
    if (pivot_row != pivot) {
      for (std::size_t column = 0; column < augmented.columns_; ++column)
        std::swap(augmented.values_[pivot * augmented.columns_ + column],
                  augmented.values_[pivot_row * augmented.columns_ + column]);
    }
    const auto pivot_value = augmented.at(pivot, pivot);
    const auto reciprocal = pivot_value.inverse();
    if (!reciprocal) return std::nullopt;
    for (std::size_t column = 0; column < augmented.columns_; ++column)
      augmented.values_[pivot * augmented.columns_ + column] =
          multiply_mod(augmented.values_[pivot * augmented.columns_ + column],
                       reciprocal->value(), field_.modulus());
    for (std::size_t row = 0; row < dimension; ++row) {
      if (row == pivot) continue;
      const auto factor = augmented.at(row, pivot);
      if (factor.value() == 0) continue;
      for (std::size_t column = 0; column < augmented.columns_; ++column) {
        const auto product = multiply_mod(
            factor.value(), augmented.values_[pivot * augmented.columns_ + column],
            field_.modulus());
        const auto offset = row * augmented.columns_ + column;
        augmented.values_[offset] = augmented.values_[offset] >= product
                                        ? augmented.values_[offset] - product
                                        : field_.modulus() - (product - augmented.values_[offset]);
      }
    }
  }
  FiniteFieldMatrix result = zero(field_, dimension, dimension);
  for (std::size_t row = 0; row < dimension; ++row)
    for (std::size_t column = 0; column < dimension; ++column)
      result.values_[row * dimension + column] =
          augmented.values_[row * augmented.columns_ + dimension + column];
  return result;
}

std::string FiniteFieldMatrix::canonical() const {
  std::string result = field_.canonical() + ":" + std::to_string(rows_) + "x" +
                       std::to_string(columns_) + "[";
  for (const auto value : values_) result += std::to_string(value) + ";";
  return result + "]";
}

bool FiniteFieldMatrix::operator==(const FiniteFieldMatrix& other) const {
  return same_field(field_, other.field_) && rows_ == other.rows_ &&
         columns_ == other.columns_ && values_ == other.values_;
}

std::string FiniteFieldModelAssignment::canonical() const {
  std::string result = "finite-field-assignment(operators=";
  for (const auto& [symbol, matrix] : operators)
    result += symbol + ":" + matrix.canonical() + ";";
  return result + ")";
}

bool validate_finite_field(const ModelDeclaration& declaration, FiniteField field,
                           const FiniteFieldModelAssignment& assignment,
                           std::string* reason) {
  if (!field.valid()) {
    if (reason) *reason = "finite-field declaration requires a prime modulus";
    return false;
  }
  if (assignment.operators.size() != declaration.operator_types.size()) {
    if (reason) *reason = "finite-field assignment is not complete for its declaration";
    return false;
  }
  for (const auto& [symbol, type] : declaration.operator_types) {
    if (type.scalar_field() != finite_field_label(field)) {
      if (reason) *reason = "operator scalar field does not match finite-field modulus";
      return false;
    }
    const auto assigned = assignment.operators.find(symbol);
    const auto rows = declaration.dimension(type.codomain());
    const auto columns = declaration.dimension(type.domain());
    if (assigned == assignment.operators.end() || !rows || !columns ||
        !same_field(assigned->second.field(), field) || assigned->second.rows() != *rows ||
        assigned->second.columns() != *columns) {
      if (reason) *reason = "finite-field matrix assignment shape or field is invalid";
      return false;
    }
  }
  for (const auto& [symbol, matrix] : assignment.operators) {
    (void)matrix;
    if (declaration.operator_types.find(symbol) == declaration.operator_types.end()) {
      if (reason) *reason = "finite-field assignment contains an undeclared symbol";
      return false;
    }
  }
  if (reason) reason->clear();
  return true;
}

FiniteFieldAssignmentResult assign_finite_field(
    const ModelDeclaration& declaration, FiniteField field,
    std::map<std::string, FiniteFieldMatrix> operators) {
  FiniteFieldAssignmentResult result;
  result.assignment.operators = std::move(operators);
  result.valid = validate_finite_field(declaration, field, result.assignment, &result.reason);
  return result;
}

std::string FiniteFieldModel::canonical() const {
  return "finite-field-model(" + declaration.canonical() + "," + assignment.canonical() + ")";
}

FiniteFieldValue FiniteFieldValue::scalar_value_of(const FiniteFieldElement& value) {
  FiniteFieldValue result;
  result.scalar = true;
  result.scalar_value = value;
  return result;
}

FiniteFieldValue FiniteFieldValue::matrix_value_of(const FiniteFieldMatrix& value) {
  FiniteFieldValue result;
  result.scalar = false;
  result.matrix_value = value;
  return result;
}

std::string FiniteFieldValue::canonical() const {
  return scalar ? "scalar(" + scalar_value.canonical() + ")"
                : "matrix(" + matrix_value.canonical() + ")";
}

std::string FiniteFieldEvaluationResult::canonical() const {
  return "finite-field-evaluation(valid=" + std::string(valid ? "true" : "false") +
         ";value=" + value.canonical() + ";reason=" + reason + ")";
}

std::string InfiniteModel::canonical() const {
  std::string result = "infinite-model(assignments=";
  for (const auto& [symbol, kind] : assignments) {
    result += symbol + ":";
    result += kind == InfiniteOperatorKind::UnilateralShift ? "unilateral-shift" : "unknown";
    result += ";";
  }
  return result + ")";
}

std::optional<std::size_t> Model::dimension(const Type& space) const {
  if (!space.is_space()) return std::nullopt;
  const auto found = dimensions.find(space.label());
  return found == dimensions.end() ? std::nullopt : std::optional<std::size_t>(found->second);
}

Value Value::scalar_value_of(const Rational& value) {
  Value result;
  result.scalar = true;
  result.scalar_value = value;
  return result;
}

Value Value::matrix_value_of(const Matrix& value) {
  Value result;
  result.scalar = false;
  result.matrix_value = value;
  return result;
}

std::string Value::canonical() const {
  return scalar ? "scalar(" + scalar_value.canonical() + ")"
                : "matrix(" + matrix_value.canonical() + ")";
}

std::string EvaluationResult::canonical() const {
  return "evaluation(valid=" + std::string(valid ? "true" : "false") +
         ";value=" + value.canonical() + ";reason=" + reason + ")";
}

EvaluationResult evaluate(const TermPtr& term, const Model& model) {
  if (!term) return invalid("null term");
  switch (term->kind()) {
    case TermKind::ScalarLiteral: {
      const auto scalar = parse_rational(term->name());
      return scalar ? valid(Value::scalar_value_of(*scalar)) : invalid("scalar literal is not exact rational");
    }
    case TermKind::Symbol: {
      const auto type = algebra::infer_type(term);
      if (type.status != algebra::TypeStatus::Valid) return invalid("symbol type is unresolved");
      if (type.type.is_scalar()) return invalid("scalar symbol assignments are not supported by this model");
      const auto found = model.assignments.find(term->name());
      if (found == model.assignments.end()) return invalid("operator assignment is missing");
      return valid(Value::matrix_value_of(found->second));
    }
    case TermKind::Zero: {
      const auto type = algebra::infer_type(term);
      if (type.status != algebra::TypeStatus::Valid) return invalid("zero type is unresolved");
      if (type.type.is_scalar()) return valid(Value::scalar_value_of(Rational(0)));
      if (!type.type.is_operator()) return invalid("zero type is not evaluable");
      const auto rows = model.dimension(type.type.domain());
      const auto columns = model.dimension(type.type.codomain());
      if (!rows || !columns) return invalid("space dimension is missing");
      return valid(Value::matrix_value_of(Matrix::zero(*columns, *rows)));
    }
    case TermKind::Identity: {
      const auto type = algebra::infer_type(term);
      if (type.status != algebra::TypeStatus::Valid || !type.type.is_operator())
        return invalid("identity type is unresolved");
      const auto dimension = model.dimension(type.type.domain());
      if (!dimension || type.type.domain() != type.type.codomain()) return invalid("identity dimension is unresolved");
      return valid(Value::matrix_value_of(Matrix::identity(*dimension)));
    }
    case TermKind::Addition: {
      if (term->operands().size() != 2) return invalid("addition arity is invalid");
      const auto left = evaluate(term->operands()[0], model);
      const auto right = evaluate(term->operands()[1], model);
      if (!left.valid || !right.valid) return invalid("addition operand evaluation failed");
      if (left.value.scalar && right.value.scalar)
        return valid(Value::scalar_value_of(left.value.scalar_value + right.value.scalar_value));
      if (left.value.scalar || right.value.scalar) return invalid("addition mixes scalar and matrix values");
      const auto sum = left.value.matrix_value.add(right.value.matrix_value);
      return sum ? valid(Value::matrix_value_of(*sum)) : invalid("matrix addition dimensions do not match");
    }
    case TermKind::ScalarMultiplication: {
      if (term->operands().size() != 2) return invalid("scalar multiplication arity is invalid");
      const auto scalar = evaluate(term->operands()[0], model);
      const auto value = evaluate(term->operands()[1], model);
      if (!scalar.valid || !value.valid || !scalar.value.scalar) return invalid("scalar multiplication is not evaluable");
      if (value.value.scalar) return valid(Value::scalar_value_of(scalar.value.scalar_value * value.value.scalar_value));
      Matrix result = Matrix::zero(value.value.matrix_value.rows(), value.value.matrix_value.columns());
      for (std::size_t row = 0; row < result.rows(); ++row)
        for (std::size_t column = 0; column < result.columns(); ++column)
          result.at(row, column) = scalar.value.scalar_value * value.value.matrix_value.at(row, column);
      return valid(Value::matrix_value_of(result));
    }
    case TermKind::Composition: {
      if (term->operands().size() != 2) return invalid("composition arity is invalid");
      const auto outer = evaluate(term->operands()[0], model);
      const auto inner = evaluate(term->operands()[1], model);
      if (!outer.valid || !inner.valid || outer.value.scalar || inner.value.scalar)
        return invalid("composition requires matrix values");
      const auto product = outer.value.matrix_value.multiply(inner.value.matrix_value);
      return product ? valid(Value::matrix_value_of(*product)) : invalid("matrix composition dimensions do not match");
    }
    case TermKind::Adjoint: {
      if (term->operands().size() != 1) return invalid("adjoint arity is invalid");
      const auto value = evaluate(term->operands()[0], model);
      if (!value.valid || value.value.scalar) return invalid("adjoint requires a matrix value");
      return valid(Value::matrix_value_of(value.value.matrix_value.transpose()));
    }
    case TermKind::InverseCandidate: {
      if (term->operands().size() != 1) return invalid("inverse arity is invalid");
      const auto value = evaluate(term->operands()[0], model);
      if (!value.valid || value.value.scalar) return invalid("inverse requires a matrix value");
      const auto inverse = value.value.matrix_value.inverse();
      return inverse ? valid(Value::matrix_value_of(*inverse)) : invalid("matrix is not invertible");
    }
    case TermKind::Commutator: {
      if (term->operands().size() != 2) return invalid("commutator arity is invalid");
      const auto left = evaluate(term->operands()[0], model);
      const auto right = evaluate(term->operands()[1], model);
      if (!left.valid || !right.valid || left.value.scalar || right.value.scalar)
        return invalid("commutator requires matrix values");
      const auto lr = left.value.matrix_value.multiply(right.value.matrix_value);
      const auto rl = right.value.matrix_value.multiply(left.value.matrix_value);
      if (!lr || !rl) return invalid("commutator dimensions do not match");
      const auto difference = lr->subtract(*rl);
      return difference ? valid(Value::matrix_value_of(*difference)) : invalid("commutator dimensions do not match");
    }
    case TermKind::Restriction:
      return invalid("restriction evaluation requires a structured subspace model");
  }
  return invalid("unsupported term kind");
}

namespace {

FiniteFieldEvaluationResult finite_invalid(std::string reason) {
  return {false, {}, std::move(reason)};
}

FiniteFieldEvaluationResult finite_valid(FiniteFieldValue value) {
  return {true, std::move(value), {}};
}

bool finite_type_matches(const Type& type, const FiniteField& field) {
  return (type.is_scalar() || type.is_operator()) &&
         type.scalar_field() == finite_field_label(field);
}

std::optional<FiniteFieldElement> rational_to_finite_field(const Rational& rational,
                                                            const FiniteField& field) {
  const FiniteFieldElement numerator(field, rational.numerator());
  const FiniteFieldElement denominator(field, rational.denominator());
  const auto inverse = denominator.inverse();
  if (!inverse) return std::nullopt;
  return numerator * *inverse;
}

FiniteFieldEvaluationResult evaluate_finite_field_internal(
    const TermPtr& term, const FiniteFieldModel& model) {
  if (!term) return finite_invalid("null term");
  const auto type = algebra::infer_type(term);
  if (type.status != algebra::TypeStatus::Valid)
    return finite_invalid("term type is unresolved or invalid");
  if ((type.type.is_scalar() || type.type.is_operator()) &&
      !finite_type_matches(type.type, model.field))
    return finite_invalid("term scalar field does not match finite-field model");

  switch (term->kind()) {
    case TermKind::ScalarLiteral: {
      const auto parsed = parse_rational(term->name());
      if (!parsed) return finite_invalid("scalar literal is not an exact rational");
      const auto value = rational_to_finite_field(*parsed, model.field);
      return value ? finite_valid(FiniteFieldValue::scalar_value_of(*value))
                   : finite_invalid("scalar denominator is zero in the finite field");
    }
    case TermKind::Symbol: {
      if (!type.type.is_operator())
        return finite_invalid("finite-field scalar symbol assignments are unsupported");
      const auto found = model.assignment.operators.find(term->name());
      if (found == model.assignment.operators.end())
        return finite_invalid("finite-field operator assignment is missing");
      return finite_valid(FiniteFieldValue::matrix_value_of(found->second));
    }
    case TermKind::Zero: {
      if (type.type.is_scalar())
        return finite_valid(FiniteFieldValue::scalar_value_of(
            FiniteFieldElement(model.field, 0)));
      if (!type.type.is_operator()) return finite_invalid("zero type is not evaluable");
      const auto rows = model.declaration.dimension(type.type.codomain());
      const auto columns = model.declaration.dimension(type.type.domain());
      if (!rows || !columns) return finite_invalid("space dimension is missing");
      return finite_valid(FiniteFieldValue::matrix_value_of(
          FiniteFieldMatrix::zero(model.field, *rows, *columns)));
    }
    case TermKind::Identity: {
      if (!type.type.is_operator() || type.type.domain() != type.type.codomain())
        return finite_invalid("identity requires a typed endomorphism");
      const auto dimension = model.declaration.dimension(type.type.domain());
      if (!dimension) return finite_invalid("identity dimension is missing");
      return finite_valid(FiniteFieldValue::matrix_value_of(
          FiniteFieldMatrix::identity(model.field, *dimension)));
    }
    case TermKind::Addition: {
      if (term->operands().size() != 2) return finite_invalid("addition arity is invalid");
      const auto left = evaluate_finite_field_internal(term->operands()[0], model);
      const auto right = evaluate_finite_field_internal(term->operands()[1], model);
      if (!left.valid || !right.valid) return finite_invalid("addition evaluation failed");
      if (left.value.scalar && right.value.scalar)
        return finite_valid(FiniteFieldValue::scalar_value_of(
            left.value.scalar_value + right.value.scalar_value));
      if (left.value.scalar || right.value.scalar)
        return finite_invalid("addition mixes scalar and matrix values");
      const auto sum = left.value.matrix_value.add(right.value.matrix_value);
      return sum ? finite_valid(FiniteFieldValue::matrix_value_of(*sum))
                 : finite_invalid("finite-field matrix addition dimensions do not match");
    }
    case TermKind::ScalarMultiplication: {
      if (term->operands().size() != 2)
        return finite_invalid("scalar multiplication arity is invalid");
      const auto scalar = evaluate_finite_field_internal(term->operands()[0], model);
      const auto value = evaluate_finite_field_internal(term->operands()[1], model);
      if (!scalar.valid || !value.valid || !scalar.value.scalar)
        return finite_invalid("finite-field scalar multiplication is not evaluable");
      if (value.value.scalar)
        return finite_valid(FiniteFieldValue::scalar_value_of(
            scalar.value.scalar_value * value.value.scalar_value));
      return finite_valid(FiniteFieldValue::matrix_value_of(
          value.value.matrix_value.scale(scalar.value.scalar_value)));
    }
    case TermKind::Composition: {
      if (term->operands().size() != 2)
        return finite_invalid("composition arity is invalid");
      const auto outer = evaluate_finite_field_internal(term->operands()[0], model);
      const auto inner = evaluate_finite_field_internal(term->operands()[1], model);
      if (!outer.valid || !inner.valid || outer.value.scalar || inner.value.scalar)
        return finite_invalid("finite-field composition requires matrix values");
      const auto product = outer.value.matrix_value.multiply(inner.value.matrix_value);
      return product ? finite_valid(FiniteFieldValue::matrix_value_of(*product))
                     : finite_invalid("finite-field matrix composition dimensions do not match");
    }
    case TermKind::Adjoint: {
      if (term->operands().size() != 1) return finite_invalid("adjoint arity is invalid");
      const auto value = evaluate_finite_field_internal(term->operands()[0], model);
      if (!value.valid || value.value.scalar)
        return finite_invalid("finite-field adjoint requires a matrix value");
      return finite_valid(FiniteFieldValue::matrix_value_of(value.value.matrix_value.transpose()));
    }
    case TermKind::InverseCandidate: {
      if (term->operands().size() != 1) return finite_invalid("inverse arity is invalid");
      const auto value = evaluate_finite_field_internal(term->operands()[0], model);
      if (!value.valid || value.value.scalar)
        return finite_invalid("finite-field inverse requires a matrix value");
      const auto inverse = value.value.matrix_value.inverse();
      return inverse ? finite_valid(FiniteFieldValue::matrix_value_of(*inverse))
                     : finite_invalid("finite-field matrix is not invertible");
    }
    case TermKind::Commutator: {
      if (term->operands().size() != 2)
        return finite_invalid("commutator arity is invalid");
      const auto left = evaluate_finite_field_internal(term->operands()[0], model);
      const auto right = evaluate_finite_field_internal(term->operands()[1], model);
      if (!left.valid || !right.valid || left.value.scalar || right.value.scalar)
        return finite_invalid("finite-field commutator requires matrix values");
      const auto lr = left.value.matrix_value.multiply(right.value.matrix_value);
      const auto rl = right.value.matrix_value.multiply(left.value.matrix_value);
      if (!lr || !rl) return finite_invalid("finite-field commutator dimensions do not match");
      const auto difference = lr->subtract(*rl);
      return difference ? finite_valid(FiniteFieldValue::matrix_value_of(*difference))
                        : finite_invalid("finite-field commutator dimensions do not match");
    }
    case TermKind::Restriction:
      return finite_invalid("restriction evaluation requires a structured subspace model");
  }
  return finite_invalid("unsupported finite-field term kind");
}

}  // namespace

FiniteFieldEvaluationResult evaluate_finite_field(const TermPtr& term,
                                                  const FiniteFieldModel& model) {
  std::string validation_reason;
  if (!model.field.valid()) return finite_invalid("finite-field model has an invalid modulus");
  if (!validate_finite_field(model.declaration, model.field, model.assignment,
                             &validation_reason))
    return finite_invalid(std::move(validation_reason));
  return evaluate_finite_field_internal(term, model);
}

std::string FiniteFieldEvaluationTrace::canonical() const {
  return "finite-field-evaluation-trace(term=" + term_digest + ";model=" + model_digest +
         ";" + result.canonical() + ")";
}

FiniteFieldEvaluationTrace evaluate_finite_field_trace(const TermPtr& term,
                                                       const FiniteFieldModel& model) {
  FiniteFieldEvaluationTrace trace;
  trace.term_digest = term ? term->canonical() : "null";
  trace.model_digest = model.canonical();
  trace.result = evaluate_finite_field(term, model);
  return trace;
}

bool replay_finite_field(const FiniteFieldEvaluationTrace& trace, const TermPtr& term,
                         const FiniteFieldModel& model, std::string* reason) {
  if (trace.term_digest != (term ? term->canonical() : "null")) {
    if (reason) *reason = "finite-field trace term does not match replay term";
    return false;
  }
  if (trace.model_digest != model.canonical()) {
    if (reason) *reason = "finite-field trace model digest does not match replay model";
    return false;
  }
  if (!trace.result.valid) {
    if (reason) *reason = "finite-field trace does not contain a valid exact result";
    return false;
  }
  const auto current = evaluate_finite_field(term, model);
  if (current.canonical() != trace.result.canonical()) {
    if (reason) *reason = "finite-field trace result does not replay exactly";
    return false;
  }
  if (reason) reason->clear();
  return true;
}

ComplexRational::ComplexRational(Rational real, Rational imaginary)
    : real_(std::move(real)), imaginary_(std::move(imaginary)) {}

std::string ComplexRational::canonical() const {
  return "(" + real_.canonical() + "," + imaginary_.canonical() + ")";
}

ComplexRational ComplexRational::operator+(const ComplexRational& other) const {
  return {real_ + other.real_, imaginary_ + other.imaginary_};
}

ComplexRational ComplexRational::operator-(const ComplexRational& other) const {
  return {real_ - other.real_, imaginary_ - other.imaginary_};
}

ComplexRational ComplexRational::operator*(const ComplexRational& other) const {
  return {real_ * other.real_ - imaginary_ * other.imaginary_,
          real_ * other.imaginary_ + imaginary_ * other.real_};
}

ComplexRational ComplexRational::operator-() const {
  return {-real_, -imaginary_};
}

ComplexRational ComplexRational::conjugate() const {
  return {real_, -imaginary_};
}

std::optional<ComplexRational> ComplexRational::inverse() const {
  const auto norm = real_ * real_ + imaginary_ * imaginary_;
  if (norm.is_zero()) return std::nullopt;
  return ComplexRational(real_ / norm, (-imaginary_) / norm);
}

bool ComplexRational::operator==(const ComplexRational& other) const {
  return real_ == other.real_ && imaginary_ == other.imaginary_;
}

ComplexMatrix::ComplexMatrix(std::size_t rows, std::size_t columns)
    : rows_(rows), columns_(columns), values_(rows * columns) {}

ComplexMatrix ComplexMatrix::zero(std::size_t rows, std::size_t columns) {
  return ComplexMatrix(rows, columns);
}

ComplexMatrix ComplexMatrix::identity(std::size_t dimension) {
  ComplexMatrix result = zero(dimension, dimension);
  for (std::size_t index = 0; index < dimension; ++index)
    result.values_[index * dimension + index] = ComplexRational(Rational(1));
  return result;
}

ComplexRational ComplexMatrix::at(std::size_t row, std::size_t column) const {
  return values_[row * columns_ + column];
}

void ComplexMatrix::set(std::size_t row, std::size_t column, Rational real,
                        Rational imaginary) {
  values_[row * columns_ + column] =
      ComplexRational(std::move(real), std::move(imaginary));
}

std::optional<ComplexMatrix> ComplexMatrix::add(const ComplexMatrix& other) const {
  if (rows_ != other.rows_ || columns_ != other.columns_) return std::nullopt;
  ComplexMatrix result = zero(rows_, columns_);
  for (std::size_t index = 0; index < values_.size(); ++index)
    result.values_[index] = values_[index] + other.values_[index];
  return result;
}

std::optional<ComplexMatrix> ComplexMatrix::subtract(const ComplexMatrix& other) const {
  if (rows_ != other.rows_ || columns_ != other.columns_) return std::nullopt;
  ComplexMatrix result = zero(rows_, columns_);
  for (std::size_t index = 0; index < values_.size(); ++index)
    result.values_[index] = values_[index] - other.values_[index];
  return result;
}

std::optional<ComplexMatrix> ComplexMatrix::multiply(const ComplexMatrix& other) const {
  if (columns_ != other.rows_) return std::nullopt;
  ComplexMatrix result = zero(rows_, other.columns_);
  for (std::size_t row = 0; row < rows_; ++row) {
    for (std::size_t column = 0; column < other.columns_; ++column) {
      ComplexRational value;
      for (std::size_t index = 0; index < columns_; ++index)
        value = value + values_[row * columns_ + index] *
                            other.values_[index * other.columns_ + column];
      result.values_[row * result.columns_ + column] = std::move(value);
    }
  }
  return result;
}

ComplexMatrix ComplexMatrix::scale(const ComplexRational& scalar) const {
  ComplexMatrix result = zero(rows_, columns_);
  for (std::size_t index = 0; index < values_.size(); ++index)
    result.values_[index] = scalar * values_[index];
  return result;
}

ComplexMatrix ComplexMatrix::adjoint() const {
  ComplexMatrix result = zero(columns_, rows_);
  for (std::size_t row = 0; row < rows_; ++row)
    for (std::size_t column = 0; column < columns_; ++column)
      result.values_[column * result.columns_ + row] = values_[row * columns_ + column].conjugate();
  return result;
}

std::optional<ComplexMatrix> ComplexMatrix::inverse() const {
  if (rows_ != columns_) return std::nullopt;
  const auto dimension = rows_;
  ComplexMatrix augmented = zero(dimension, dimension * 2);
  for (std::size_t row = 0; row < dimension; ++row) {
    for (std::size_t column = 0; column < dimension; ++column) {
      augmented.values_[row * augmented.columns_ + column] = values_[row * columns_ + column];
      augmented.values_[row * augmented.columns_ + dimension + column] =
          row == column ? ComplexRational(Rational(1)) : ComplexRational();
    }
  }
  for (std::size_t pivot = 0; pivot < dimension; ++pivot) {
    std::size_t pivot_row = pivot;
    while (pivot_row < dimension &&
           augmented.values_[pivot_row * augmented.columns_ + pivot].is_zero())
      ++pivot_row;
    if (pivot_row == dimension) return std::nullopt;
    if (pivot_row != pivot) {
      for (std::size_t column = 0; column < augmented.columns_; ++column)
        std::swap(augmented.values_[pivot * augmented.columns_ + column],
                  augmented.values_[pivot_row * augmented.columns_ + column]);
    }
    const auto reciprocal = augmented.values_[pivot * augmented.columns_ + pivot].inverse();
    if (!reciprocal) return std::nullopt;
    for (std::size_t column = 0; column < augmented.columns_; ++column)
      augmented.values_[pivot * augmented.columns_ + column] =
          augmented.values_[pivot * augmented.columns_ + column] * *reciprocal;
    for (std::size_t row = 0; row < dimension; ++row) {
      if (row == pivot) continue;
      const auto factor = augmented.values_[row * augmented.columns_ + pivot];
      if (factor.is_zero()) continue;
      for (std::size_t column = 0; column < augmented.columns_; ++column) {
        const auto offset = row * augmented.columns_ + column;
        augmented.values_[offset] = augmented.values_[offset] -
                                     factor * augmented.values_[pivot * augmented.columns_ + column];
      }
    }
  }
  ComplexMatrix result = zero(dimension, dimension);
  for (std::size_t row = 0; row < dimension; ++row)
    for (std::size_t column = 0; column < dimension; ++column)
      result.values_[row * dimension + column] =
          augmented.values_[row * augmented.columns_ + dimension + column];
  return result;
}

std::string ComplexMatrix::canonical() const {
  std::string result = "C:" + std::to_string(rows_) + "x" + std::to_string(columns_) + "[";
  for (const auto& value : values_) result += value.canonical() + ";";
  return result + "]";
}

bool ComplexMatrix::operator==(const ComplexMatrix& other) const {
  return rows_ == other.rows_ && columns_ == other.columns_ && values_ == other.values_;
}

std::string ComplexModelAssignment::canonical() const {
  std::string result = "complex-assignment(operators=";
  for (const auto& [symbol, matrix] : operators)
    result += symbol + ":" + matrix.canonical() + ";";
  return result + ")";
}

bool validate_complex(const ModelDeclaration& declaration,
                      const ComplexModelAssignment& assignment,
                      std::string* reason) {
  if (assignment.operators.size() != declaration.operator_types.size()) {
    if (reason) *reason = "complex assignment is not complete for its declaration";
    return false;
  }
  for (const auto& [symbol, type] : declaration.operator_types) {
    if (!type.is_operator() || type.scalar_field() != "C") {
      if (reason) *reason = "complex declaration contains a non-C operator type";
      return false;
    }
    const auto found = assignment.operators.find(symbol);
    const auto rows = declaration.dimension(type.codomain());
    const auto columns = declaration.dimension(type.domain());
    if (found == assignment.operators.end() || !rows || !columns ||
        found->second.rows() != *rows || found->second.columns() != *columns) {
      if (reason) *reason = "complex matrix assignment shape is invalid";
      return false;
    }
  }
  for (const auto& [symbol, matrix] : assignment.operators) {
    (void)matrix;
    if (declaration.operator_types.find(symbol) == declaration.operator_types.end()) {
      if (reason) *reason = "complex assignment contains an undeclared symbol";
      return false;
    }
  }
  if (reason) reason->clear();
  return true;
}

ComplexAssignmentResult assign_complex(
    const ModelDeclaration& declaration,
    std::map<std::string, ComplexMatrix> operators) {
  ComplexAssignmentResult result;
  result.assignment.operators = std::move(operators);
  result.valid = validate_complex(declaration, result.assignment, &result.reason);
  return result;
}

std::string ComplexModel::canonical() const {
  return "complex-model(" + declaration.canonical() + "," + assignment.canonical() + ")";
}

ComplexValue ComplexValue::scalar_value_of(const ComplexRational& value) {
  ComplexValue result;
  result.scalar = true;
  result.scalar_value = value;
  return result;
}

ComplexValue ComplexValue::matrix_value_of(const ComplexMatrix& value) {
  ComplexValue result;
  result.scalar = false;
  result.matrix_value = value;
  return result;
}

std::string ComplexValue::canonical() const {
  return scalar ? "scalar(" + scalar_value.canonical() + ")"
                : "matrix(" + matrix_value.canonical() + ")";
}

std::string ComplexEvaluationResult::canonical() const {
  return "complex-evaluation(valid=" + std::string(valid ? "true" : "false") +
         ";value=" + value.canonical() + ";reason=" + reason + ")";
}

namespace {

ComplexEvaluationResult complex_invalid(std::string reason) {
  return {false, {}, std::move(reason)};
}

ComplexEvaluationResult complex_valid(ComplexValue value) {
  return {true, std::move(value), {}};
}

ComplexEvaluationResult evaluate_complex_internal(const TermPtr& term,
                                                  const ComplexModel& model) {
  if (!term) return complex_invalid("null term");
  const auto type = algebra::infer_type(term);
  if (type.status != algebra::TypeStatus::Valid)
    return complex_invalid("term type is unresolved or invalid");
  if ((type.type.is_scalar() || type.type.is_operator()) &&
      type.type.scalar_field() != "C")
    return complex_invalid("term scalar field is not C");

  switch (term->kind()) {
    case TermKind::ScalarLiteral: {
      const auto parsed = parse_rational(term->name());
      if (!parsed) return complex_invalid("scalar literal is not an exact rational");
      return complex_valid(ComplexValue::scalar_value_of(
          ComplexRational(*parsed)));
    }
    case TermKind::Symbol: {
      if (!type.type.is_operator())
        return complex_invalid("complex scalar symbol assignments are unsupported");
      const auto found = model.assignment.operators.find(term->name());
      if (found == model.assignment.operators.end())
        return complex_invalid("complex operator assignment is missing");
      return complex_valid(ComplexValue::matrix_value_of(found->second));
    }
    case TermKind::Zero: {
      if (type.type.is_scalar())
        return complex_valid(ComplexValue::scalar_value_of(ComplexRational()));
      if (!type.type.is_operator()) return complex_invalid("zero type is not evaluable");
      const auto rows = model.declaration.dimension(type.type.codomain());
      const auto columns = model.declaration.dimension(type.type.domain());
      if (!rows || !columns) return complex_invalid("space dimension is missing");
      return complex_valid(ComplexValue::matrix_value_of(
          ComplexMatrix::zero(*rows, *columns)));
    }
    case TermKind::Identity: {
      if (!type.type.is_operator() || type.type.domain() != type.type.codomain())
        return complex_invalid("identity requires a typed endomorphism");
      const auto dimension = model.declaration.dimension(type.type.domain());
      if (!dimension) return complex_invalid("identity dimension is missing");
      return complex_valid(ComplexValue::matrix_value_of(
          ComplexMatrix::identity(*dimension)));
    }
    case TermKind::Addition: {
      if (term->operands().size() != 2) return complex_invalid("addition arity is invalid");
      const auto left = evaluate_complex_internal(term->operands()[0], model);
      const auto right = evaluate_complex_internal(term->operands()[1], model);
      if (!left.valid || !right.valid) return complex_invalid("addition evaluation failed");
      if (left.value.scalar && right.value.scalar)
        return complex_valid(ComplexValue::scalar_value_of(
            left.value.scalar_value + right.value.scalar_value));
      if (left.value.scalar || right.value.scalar)
        return complex_invalid("addition mixes scalar and matrix values");
      const auto sum = left.value.matrix_value.add(right.value.matrix_value);
      return sum ? complex_valid(ComplexValue::matrix_value_of(*sum))
                 : complex_invalid("complex matrix addition dimensions do not match");
    }
    case TermKind::ScalarMultiplication: {
      if (term->operands().size() != 2)
        return complex_invalid("scalar multiplication arity is invalid");
      const auto scalar = evaluate_complex_internal(term->operands()[0], model);
      const auto value = evaluate_complex_internal(term->operands()[1], model);
      if (!scalar.valid || !value.valid || !scalar.value.scalar)
        return complex_invalid("complex scalar multiplication is not evaluable");
      if (value.value.scalar)
        return complex_valid(ComplexValue::scalar_value_of(
            scalar.value.scalar_value * value.value.scalar_value));
      return complex_valid(ComplexValue::matrix_value_of(
          value.value.matrix_value.scale(scalar.value.scalar_value)));
    }
    case TermKind::Composition: {
      if (term->operands().size() != 2)
        return complex_invalid("composition arity is invalid");
      const auto outer = evaluate_complex_internal(term->operands()[0], model);
      const auto inner = evaluate_complex_internal(term->operands()[1], model);
      if (!outer.valid || !inner.valid || outer.value.scalar || inner.value.scalar)
        return complex_invalid("complex composition requires matrix values");
      const auto product = outer.value.matrix_value.multiply(inner.value.matrix_value);
      return product ? complex_valid(ComplexValue::matrix_value_of(*product))
                     : complex_invalid("complex matrix composition dimensions do not match");
    }
    case TermKind::Adjoint: {
      if (term->operands().size() != 1) return complex_invalid("adjoint arity is invalid");
      const auto value = evaluate_complex_internal(term->operands()[0], model);
      if (!value.valid || value.value.scalar)
        return complex_invalid("complex adjoint requires a matrix value");
      return complex_valid(ComplexValue::matrix_value_of(value.value.matrix_value.adjoint()));
    }
    case TermKind::InverseCandidate: {
      if (term->operands().size() != 1) return complex_invalid("inverse arity is invalid");
      const auto value = evaluate_complex_internal(term->operands()[0], model);
      if (!value.valid || value.value.scalar)
        return complex_invalid("complex inverse requires a matrix value");
      const auto inverse = value.value.matrix_value.inverse();
      return inverse ? complex_valid(ComplexValue::matrix_value_of(*inverse))
                     : complex_invalid("complex matrix is not invertible");
    }
    case TermKind::Commutator: {
      if (term->operands().size() != 2)
        return complex_invalid("commutator arity is invalid");
      const auto left = evaluate_complex_internal(term->operands()[0], model);
      const auto right = evaluate_complex_internal(term->operands()[1], model);
      if (!left.valid || !right.valid || left.value.scalar || right.value.scalar)
        return complex_invalid("complex commutator requires matrix values");
      const auto lr = left.value.matrix_value.multiply(right.value.matrix_value);
      const auto rl = right.value.matrix_value.multiply(left.value.matrix_value);
      if (!lr || !rl) return complex_invalid("complex commutator dimensions do not match");
      const auto difference = lr->subtract(*rl);
      return difference ? complex_valid(ComplexValue::matrix_value_of(*difference))
                        : complex_invalid("complex commutator dimensions do not match");
    }
    case TermKind::Restriction:
      return complex_invalid("restriction evaluation requires a structured subspace model");
  }
  return complex_invalid("unsupported complex term kind");
}

}  // namespace

ComplexEvaluationResult evaluate_complex(const TermPtr& term,
                                         const ComplexModel& model) {
  std::string validation_reason;
  if (!validate_complex(model.declaration, model.assignment, &validation_reason))
    return complex_invalid(std::move(validation_reason));
  return evaluate_complex_internal(term, model);
}

std::string ComplexEvaluationTrace::canonical() const {
  return "complex-evaluation-trace(term=" + term_digest + ";model=" + model_digest +
         ";" + result.canonical() + ")";
}

ComplexEvaluationTrace evaluate_complex_trace(const TermPtr& term,
                                              const ComplexModel& model) {
  ComplexEvaluationTrace trace;
  trace.term_digest = term ? term->canonical() : "null";
  trace.model_digest = model.canonical();
  trace.result = evaluate_complex(term, model);
  return trace;
}

bool replay_complex(const ComplexEvaluationTrace& trace, const TermPtr& term,
                    const ComplexModel& model, std::string* reason) {
  if (trace.term_digest != (term ? term->canonical() : "null")) {
    if (reason) *reason = "complex trace term does not match replay term";
    return false;
  }
  if (trace.model_digest != model.canonical()) {
    if (reason) *reason = "complex trace model digest does not match replay model";
    return false;
  }
  if (!trace.result.valid) {
    if (reason) *reason = "complex trace does not contain a valid exact result";
    return false;
  }
  const auto current = evaluate_complex(term, model);
  if (current.canonical() != trace.result.canonical()) {
    if (reason) *reason = "complex trace result does not replay exactly";
    return false;
  }
  if (reason) reason->clear();
  return true;
}

EvaluationResult evaluate(const TermPtr& term, const ModelDeclaration& declaration,
                          const ModelAssignment& assignment) {
  std::string validation_reason;
  if (!validate(declaration, assignment, &validation_reason))
    return invalid(std::move(validation_reason));
  Model model;
  model.dimensions = declaration.dimensions;
  model.assignments = assignment.operators;
  return evaluate(term, model);
}

std::string EvaluationTrace::canonical() const {
  return "evaluation-trace(term=" + term_digest + ";declaration=" +
         declaration_digest + ";assignment=" + assignment_digest + ";" +
         result.canonical() + ")";
}

EvaluationTrace evaluate_trace(const TermPtr& term, const ModelDeclaration& declaration,
                               const ModelAssignment& assignment) {
  EvaluationTrace trace;
  trace.term_digest = term ? term->canonical() : "null";
  trace.declaration_digest = declaration.canonical();
  trace.assignment_digest = assignment.canonical();
  trace.result = evaluate(term, declaration, assignment);
  return trace;
}

bool replay(const EvaluationTrace& trace, const TermPtr& term,
            const ModelDeclaration& declaration, const ModelAssignment& assignment,
            std::string* reason) {
  if (trace.term_digest != (term ? term->canonical() : "null")) {
    if (reason) *reason = "evaluation trace term does not match replay term";
    return false;
  }
  if (trace.declaration_digest != declaration.canonical()) {
    if (reason) *reason = "evaluation trace declaration digest does not match replay declaration";
    return false;
  }
  if (trace.assignment_digest != assignment.canonical()) {
    if (reason) *reason = "evaluation trace assignment digest does not match replay assignment";
    return false;
  }
  if (!trace.result.valid) {
    if (reason) *reason = "evaluation trace does not contain a valid exact result";
    return false;
  }
  const auto current = evaluate(term, declaration, assignment);
  if (current.canonical() != trace.result.canonical()) {
    if (reason) *reason = "evaluation trace result does not replay exactly";
    return false;
  }
  if (reason) reason->clear();
  return true;
}

std::string ExactCounterexampleCertificate::canonical() const {
  const auto model_description = infinite_model
                                     ? infinite_model->canonical()
                                     : has_decomposed_model(*this)
                                           ? declaration.canonical() + "," + assignment.canonical()
                                           : model.canonical();
  return "counterexample(target=" + target.canonical() + ",context=" + context_id +
         ",regime=" + regime_id + ",policy=" + search_policy.canonical() +
         ",coverage=" + std::string(to_string(coverage)) + ",entry-values=" +
         std::to_string(entry_values.size()) + ",[" + [&]() {
           std::string values;
           for (const auto& value : entry_values) values += value.canonical() + ";";
           return values;
         }() + "]" +
         ",target-digest=" + target_digest + ",search-space-digest=" +
         search_space_digest + ",search-bound=" + std::to_string(search_bound) +
         ",models-checked=" + std::to_string(models_checked) + "," + model_description +
         ",left=" + target_left.canonical() +
         ",right=" + target_right.canonical() +
         (left_evaluation ? ",left-evaluation=" + left_evaluation->canonical() : "") +
         (right_evaluation ? ",right-evaluation=" + right_evaluation->canonical() : "") + ")";
}

ModelSearchResult find_counterexample(const ModelSearchRequest& request) {
  ModelSearchResult result;
  if (!request.policy.valid()) {
    result.status = SearchStatus::Invalid;
    result.reason = "model search policy has a zero candidate bound";
    return result;
  }
  if (!valid_entry_domain(request.entry_values)) {
    result.status = SearchStatus::Invalid;
    result.reason = "model search entry domain is empty or contains a non-exact value";
    return result;
  }
  if (request.max_models == 0) {
    result.status = SearchStatus::Invalid;
    result.reason = "model search requires a positive global model bound";
    return result;
  }
  if (!request.target.left || !request.target.right) {
    result.status = SearchStatus::Invalid;
    result.reason = "counterexample target has a null operand";
    return result;
  }
  if (!request.target.left || !request.target.right) return result;
  const auto left_type = algebra::infer_type(request.target.left);
  const auto right_type = algebra::infer_type(request.target.right);
  if (left_type.status != algebra::TypeStatus::Valid || right_type.status != algebra::TypeStatus::Valid ||
      left_type.type != right_type.type) {
    result.status = SearchStatus::Invalid;
    result.reason = "counterexample target is ill-typed";
    return result;
  }
  if (!left_type.type.is_operator()) {
    result.status = SearchStatus::Unsupported;
    result.reason = "exact matrix search currently requires an operator-valued target";
    return result;
  }
  std::map<std::string, Type> symbols;
  std::string reason;
  collect_symbols(request.target, symbols, reason);
  for (const auto& premise : request.premises) collect_symbols(premise, symbols, reason);
  for (const auto& fact : request.facts)
    if (fact.kind == proof::FactKind::Invertible) collect_symbols(fact.term, symbols, reason);
  if (!reason.empty()) {
    result.status = SearchStatus::Unsupported;
    result.reason = reason;
    return result;
  }
  std::vector<TermPtr> roots{request.target.left, request.target.right};
  for (const auto& premise : request.premises) {
    roots.push_back(premise.left);
    roots.push_back(premise.right);
  }
  for (const auto& fact : request.facts)
    if (fact.kind == proof::FactKind::Invertible) roots.push_back(fact.term);
  const auto declaration = declare(roots, request.dimensions, &reason);
  if (!reason.empty()) {
    result.status = SearchStatus::Unsupported;
    result.reason = reason;
    return result;
  }
  Model model;
  model.dimensions = declaration.dimensions;
  const auto domain_dimension = model.dimension(left_type.type.domain());
  const auto codomain_dimension = model.dimension(left_type.type.codomain());
  if (!domain_dimension || !codomain_dimension || *domain_dimension != *codomain_dimension) {
    result.status = SearchStatus::Unsupported;
    result.reason = "finite model requires a known square target space";
    return result;
  }
  std::map<std::string, std::vector<Matrix>> candidates;
  for (const auto& [symbol, type] : declaration.operator_types) {
    const auto domain = model.dimension(type.domain());
    const auto codomain = model.dimension(type.codomain());
    if (!domain || !codomain || *domain != *codomain) {
      result.status = SearchStatus::Unsupported;
      result.reason = "finite model requires known square symbol spaces";
      return result;
    }
    candidates[symbol] = candidate_matrices(*domain, request.entry_values, request.policy);
  }
  std::vector<std::string> names;
  for (const auto& [symbol, type] : declaration.operator_types) {
    (void)type;
    names.push_back(symbol);
  }
  bool found = false;
  std::function<void(std::size_t)> search = [&](std::size_t index) {
    if (found || result.models_checked >= request.max_models) return;
    if (index < names.size()) {
      for (const auto& candidate : candidates[names[index]]) {
        model.assignments.insert_or_assign(names[index], candidate);
        search(index + 1);
        if (found || result.models_checked >= request.max_models) return;
      }
      return;
    }
    ++result.models_checked;
    if (!satisfy_facts(request.facts, model) || !satisfy_equalities(request.premises, model)) return;
    const auto assignment_result = assign(declaration, model.assignments);
    if (!assignment_result.valid) return;
    const auto left = evaluate_trace(request.target.left, declaration,
                                     assignment_result.assignment);
    const auto right = evaluate_trace(request.target.right, declaration,
                                      assignment_result.assignment);
    if (!left.result.valid || !right.result.valid || left.result.value.scalar ||
        right.result.value.scalar || equal_values(left.result.value, right.result.value))
      return;
    ExactCounterexampleCertificate certificate;
    certificate.target = request.target;
    certificate.premises = request.premises;
    certificate.facts = request.facts;
    certificate.model = model;
    certificate.declaration = declaration;
    certificate.assignment = assignment_result.assignment;
    certificate.search_policy = request.policy;
    certificate.entry_values = request.entry_values;
    certificate.coverage = SearchCoverage::WitnessFound;
    certificate.target_digest = request.target.canonical();
    certificate.search_space_digest = search_space_canonical(
        declaration, request.policy, request.entry_values, request.max_models);
    certificate.search_bound = request.max_models;
    certificate.models_checked = result.models_checked;
    certificate.context_id = request.context_id;
    certificate.regime_id = request.regime_id;
    certificate.left_evaluation = left;
    certificate.right_evaluation = right;
    certificate.target_left = left.result.value.matrix_value;
    certificate.target_right = right.result.value.matrix_value;
    result.certificate = std::move(certificate);
    result.status = SearchStatus::Found;
    result.coverage = SearchCoverage::WitnessFound;
    result.reason = "exact finite rational model satisfies premises and separates target";
    found = true;
  };
  search(0);
  if (!found && result.status == SearchStatus::NotFound) {
    result.coverage = result.models_checked >= request.max_models
                          ? SearchCoverage::BoundLimited
                          : SearchCoverage::CompleteFiniteEnumeration;
    result.reason = result.models_checked >= request.max_models
                        ? "model search bound exhausted without an exact witness"
                        : "no exact finite model in the requested search space";
  }
  return result;
}

ModelSearchResult find_infinite_counterexample(const ModelSearchRequest& request) {
  ModelSearchResult result;
  if (!request.target.left || !request.target.right) {
    result.status = SearchStatus::Invalid;
    result.reason = "counterexample target has a null operand";
    return result;
  }
  if (!request.dimensions.empty()) {
    result.status = SearchStatus::Unsupported;
    result.reason = "infinite witness search cannot use finite dimensions";
    return result;
  }
  if (!request.facts.empty()) {
    result.status = SearchStatus::Unsupported;
    result.reason = "unilateral-shift witness currently supports equality premises only";
    return result;
  }

  TermPtr symbol;
  bool has_isometry = false;
  for (const auto& premise : request.premises) {
    TermPtr candidate;
    if (shift_isometry_relation(premise, candidate)) {
      if (symbol && symbol->canonical() != candidate->canonical()) {
        result.status = SearchStatus::Unsupported;
        result.reason = "infinite shift witness found multiple operator symbols";
        return result;
      }
      symbol = candidate;
      has_isometry = true;
    }
  }
  if (!has_isometry || !symbol || !shift_coisometry_relation(request.target, symbol)) {
    result.status = SearchStatus::Unsupported;
    result.reason = "no supported unilateral-shift counterexample schema matched";
    return result;
  }
  result.models_checked = 1;
  ExactCounterexampleCertificate certificate;
  certificate.target = request.target;
  certificate.premises = request.premises;
  certificate.facts = request.facts;
  certificate.infinite_model = InfiniteModel{{{symbol->name(), InfiniteOperatorKind::UnilateralShift}}};
  certificate.context_id = request.context_id;
  certificate.regime_id = request.regime_id;
  result.certificate = std::move(certificate);
  result.status = SearchStatus::Found;
  result.reason = "exact infinite unilateral-shift model satisfies A*A=I and separates AA*=I";
  return result;
}

bool replay(const ExactCounterexampleCertificate& certificate, std::string* reason) {
  if (certificate.infinite_model) {
    if (certificate.infinite_model->assignments.size() != 1 ||
        certificate.infinite_model->assignments.begin()->second !=
            InfiniteOperatorKind::UnilateralShift) {
      if (reason) *reason = "infinite model is not a unilateral-shift assignment";
      return false;
    }
    const auto assigned_symbol = certificate.infinite_model->assignments.begin()->first;
    TermPtr symbol;
    bool found_premise = false;
    for (const auto& premise : certificate.premises) {
      TermPtr candidate;
      if (!shift_isometry_relation(premise, candidate)) continue;
      if (candidate->name() != assigned_symbol) {
        if (reason) *reason = "infinite model assignment does not match premise";
        return false;
      }
      symbol = candidate;
      found_premise = true;
    }
    if (!found_premise || !symbol || !shift_coisometry_relation(certificate.target, symbol)) {
      if (reason) *reason = "unilateral-shift certificate schema does not replay";
      return false;
    }
    return true;
  }
  Model replay_model = certificate.model;
  if (has_decomposed_model(certificate)) {
    if (!certificate.target.left || !certificate.target.right) {
      if (reason) *reason = "counterexample target has a null operand";
      return false;
    }
    const auto left_type = algebra::infer_type(certificate.target.left);
    const auto right_type = algebra::infer_type(certificate.target.right);
    if (left_type.status != algebra::TypeStatus::Valid ||
        right_type.status != algebra::TypeStatus::Valid ||
        left_type.type != right_type.type || !left_type.type.is_operator()) {
      if (reason) *reason = "counterexample target is ill-typed during replay";
      return false;
    }
    if (certificate.coverage != SearchCoverage::WitnessFound) {
      if (reason) *reason = "counterexample certificate does not identify a found witness";
      return false;
    }
    if (certificate.target_digest.empty() ||
        certificate.target_digest != certificate.target.canonical()) {
      if (reason) *reason = "counterexample target digest does not match the target";
      return false;
    }
    if (!valid_entry_domain(certificate.entry_values)) {
      if (reason) *reason = "counterexample entry domain is empty or non-exact";
      return false;
    }
    if (!certificate.search_policy.valid()) {
      if (reason) *reason = "counterexample certificate has an invalid search policy";
      return false;
    }
    if (certificate.search_bound == 0 || certificate.models_checked == 0 ||
        certificate.models_checked > certificate.search_bound) {
      if (reason) *reason = "counterexample certificate has an invalid search bound record";
      return false;
    }
    std::string validation_reason;
    if (!declaration_matches_certificate(certificate, validation_reason)) {
      if (reason) *reason = validation_reason;
      return false;
    }
    if (!validate(certificate.declaration, certificate.assignment, &validation_reason)) {
      if (reason) *reason = "model declaration/assignment validation failed: " + validation_reason;
      return false;
    }
    if (certificate.search_space_digest != search_space_canonical(
            certificate.declaration, certificate.search_policy,
            certificate.entry_values, certificate.search_bound)) {
      if (reason) *reason = "counterexample search-space provenance does not replay";
      return false;
    }
    for (const auto& [symbol, matrix] : certificate.assignment.operators) {
      (void)symbol;
      if (!matrix_matches_policy(matrix, certificate.search_policy,
                                 certificate.entry_values)) {
        if (reason) *reason = "counterexample assignment violates its exact model policy";
        return false;
      }
    }
    if (!certificate.target_left.valid() || !certificate.target_right.valid()) {
      if (reason) *reason = "counterexample target values are not exact rationals";
      return false;
    }
    replay_model.dimensions = certificate.declaration.dimensions;
    replay_model.assignments = certificate.assignment.operators;
    if (replay_model.canonical() != certificate.model.canonical()) {
      if (reason) *reason = "legacy model view does not match separated declaration and assignment";
      return false;
    }
    if (!certificate.left_evaluation || !certificate.right_evaluation) {
      if (reason) *reason = "counterexample evaluation traces are incomplete";
      return false;
    }
    std::string trace_reason;
    if (!replay(*certificate.left_evaluation, certificate.target.left,
                certificate.declaration, certificate.assignment, &trace_reason) ||
        !replay(*certificate.right_evaluation, certificate.target.right,
                certificate.declaration, certificate.assignment, &trace_reason)) {
      if (reason) *reason = "counterexample evaluation trace replay failed: " + trace_reason;
      return false;
    }
    if (!certificate.left_evaluation->result.value.matrix_value.valid() ||
        !certificate.right_evaluation->result.value.matrix_value.valid() ||
        certificate.left_evaluation->result.value.matrix_value != certificate.target_left ||
        certificate.right_evaluation->result.value.matrix_value != certificate.target_right) {
      if (reason) *reason = "counterexample exact evaluation values do not match the witness";
      return false;
    }
  }
  for (const auto& [symbol, matrix] : replay_model.assignments) {
    (void)symbol;
    if (!matrix.valid()) {
      if (reason) *reason = "counterexample model contains a non-exact matrix value";
      return false;
    }
  }
  const auto left = evaluate(certificate.target.left, replay_model);
  const auto right = evaluate(certificate.target.right, replay_model);
  if (!left.valid || !right.valid || left.value.scalar || right.value.scalar) {
    if (reason) *reason = "target replay evaluation failed";
    return false;
  }
  if (!satisfy_facts(certificate.facts, certificate.model) ||
      !satisfy_equalities(certificate.premises, certificate.model)) {
    if (reason) *reason = "certificate premises or invertibility facts do not replay";
    return false;
  }
  if (equal_values(left.value, right.value) || left.value.matrix_value != certificate.target_left ||
      right.value.matrix_value != certificate.target_right) {
    if (reason) *reason = "certificate target witness does not replay";
    return false;
  }
  return true;
}

const char* to_string(SearchStatus status) {
  switch (status) {
    case SearchStatus::Found: return "found";
    case SearchStatus::NotFound: return "not_found";
    case SearchStatus::Unsupported: return "unsupported";
    case SearchStatus::Invalid: return "invalid";
  }
  return "unknown";
}

std::string ModelSearchPolicy::canonical() const {
  return "search-policy(family=" + std::string(to_string(family)) +
         ";max-nonzero=" + std::to_string(max_nonzero_entries) +
         ";max-candidates=" + std::to_string(max_candidates_per_symbol) + ")";
}

const char* to_string(MatrixFamily family) {
  switch (family) {
    case MatrixFamily::Dense: return "dense";
    case MatrixFamily::SparseBoundedEntries: return "sparse-bounded-entries";
    case MatrixFamily::Projection: return "projection";
    case MatrixFamily::Nilpotent: return "nilpotent";
    case MatrixFamily::WeightedShift: return "weighted-shift";
  }
  return "unknown";
}

const char* to_string(SearchCoverage coverage) {
  switch (coverage) {
    case SearchCoverage::WitnessFound: return "witness-found";
    case SearchCoverage::CompleteFiniteEnumeration: return "complete-finite-enumeration";
    case SearchCoverage::BoundLimited: return "bound-limited";
  }
  return "unknown";
}

}  // namespace opforge::v4a::model
