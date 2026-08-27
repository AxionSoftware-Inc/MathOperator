#include "opforge/v4a/model.hpp"

#include <algorithm>
#include <charconv>
#include <functional>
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
                                       const std::vector<Rational>& values) {
  std::vector<Matrix> result;
  Matrix current = Matrix::zero(dimension, dimension);
  const std::size_t count = dimension * dimension;
  const std::size_t maximum = 100000;
  std::function<void(std::size_t)> generate = [&](std::size_t index) {
    if (result.size() >= maximum) return;
    if (index == count) {
      result.push_back(current);
      return;
    }
    const auto row = index / dimension;
    const auto column = index % dimension;
    for (const auto& value : values) {
      current.at(row, column) = value;
      generate(index + 1);
      if (result.size() >= maximum) return;
    }
  };
  generate(0);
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
         ",regime=" + regime_id + "," + model_description + ",left=" + target_left.canonical() +
         ",right=" + target_right.canonical() +
         (left_evaluation ? ",left-evaluation=" + left_evaluation->canonical() : "") +
         (right_evaluation ? ",right-evaluation=" + right_evaluation->canonical() : "") + ")";
}

ModelSearchResult find_counterexample(const ModelSearchRequest& request) {
  ModelSearchResult result;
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
    candidates[symbol] = candidate_matrices(*domain, request.entry_values);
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
    certificate.context_id = request.context_id;
    certificate.regime_id = request.regime_id;
    certificate.left_evaluation = left;
    certificate.right_evaluation = right;
    certificate.target_left = left.result.value.matrix_value;
    certificate.target_right = right.result.value.matrix_value;
    result.certificate = std::move(certificate);
    result.status = SearchStatus::Found;
    result.reason = "exact finite rational model satisfies premises and separates target";
    found = true;
  };
  search(0);
  if (!found && result.status == SearchStatus::NotFound)
    result.reason = result.models_checked >= request.max_models
                        ? "model search bound exhausted without an exact witness"
                        : "no exact finite model in the requested search space";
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
    std::string validation_reason;
    if (!validate(certificate.declaration, certificate.assignment, &validation_reason)) {
      if (reason) *reason = "model declaration/assignment validation failed: " + validation_reason;
      return false;
    }
    replay_model.dimensions = certificate.declaration.dimensions;
    replay_model.assignments = certificate.assignment.operators;
    if (replay_model.canonical() != certificate.model.canonical()) {
      if (reason) *reason = "legacy model view does not match separated declaration and assignment";
      return false;
    }
    if (certificate.left_evaluation.has_value() != certificate.right_evaluation.has_value()) {
      if (reason) *reason = "counterexample evaluation traces are incomplete";
      return false;
    }
    if (certificate.left_evaluation && certificate.right_evaluation) {
      std::string trace_reason;
      if (!replay(*certificate.left_evaluation, certificate.target.left,
                  certificate.declaration, certificate.assignment, &trace_reason) ||
          !replay(*certificate.right_evaluation, certificate.target.right,
                  certificate.declaration, certificate.assignment, &trace_reason)) {
        if (reason) *reason = "counterexample evaluation trace replay failed: " + trace_reason;
        return false;
      }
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

}  // namespace opforge::v4a::model
