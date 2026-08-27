#pragma once

#include "opforge/v4a/proof.hpp"

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace opforge::v4a::model {

class Rational {
 public:
  Rational(std::int64_t numerator = 0, std::int64_t denominator = 1);

  std::int64_t numerator() const { return numerator_; }
  std::int64_t denominator() const { return denominator_; }
  bool valid() const { return denominator_ != 0; }
  bool is_zero() const { return numerator_ == 0; }
  std::string canonical() const;

  Rational operator+(const Rational& other) const;
  Rational operator-(const Rational& other) const;
  Rational operator*(const Rational& other) const;
  Rational operator/(const Rational& other) const;
  Rational operator-() const;
  bool operator==(const Rational& other) const;
  bool operator!=(const Rational& other) const { return !(*this == other); }

 private:
  std::int64_t numerator_{0};
  std::int64_t denominator_{1};
};

class Matrix {
 public:
  static Matrix zero(std::size_t rows, std::size_t columns);
  static Matrix identity(std::size_t dimension);

  std::size_t rows() const { return rows_; }
  std::size_t columns() const { return columns_; }
  const Rational& at(std::size_t row, std::size_t column) const;
  Rational& at(std::size_t row, std::size_t column);

  std::optional<Matrix> add(const Matrix& other) const;
  std::optional<Matrix> subtract(const Matrix& other) const;
  std::optional<Matrix> multiply(const Matrix& other) const;
  Matrix transpose() const;
  std::optional<Matrix> inverse() const;
  std::string canonical() const;
  bool valid() const;
  bool operator==(const Matrix& other) const;
  bool operator!=(const Matrix& other) const { return !(*this == other); }

 private:
  Matrix(std::size_t rows, std::size_t columns);

  std::size_t rows_{0};
  std::size_t columns_{0};
  std::vector<Rational> values_;
};

struct Model {
  std::map<std::string, std::size_t> dimensions;
  std::map<std::string, Matrix> assignments;

  std::string canonical() const;
  std::optional<std::size_t> dimension(const algebra::Type& space) const;
};

// A declaration describes the finite spaces and the typed operator symbols
// that a model is allowed to contain. It has no numerical assignments.
struct ModelDeclaration {
  std::map<std::string, std::size_t> dimensions;
  std::map<std::string, algebra::Type> operator_types;

  std::string canonical() const;
  std::optional<std::size_t> dimension(const algebra::Type& space) const;
};

// An assignment is the numerical part of a model. It is validated separately
// against a declaration, so incomplete or wrongly shaped matrices cannot be
// mistaken for a complete exact model.
struct ModelAssignment {
  std::map<std::string, Matrix> operators;

  std::string canonical() const;
};

struct AssignmentResult {
  bool valid{false};
  ModelAssignment assignment;
  std::string reason;
};

// Build a declaration from typed roots and finite space dimensions.
ModelDeclaration declare(const std::vector<algebra::TermPtr>& roots,
                         std::map<std::string, std::size_t> dimensions,
                         std::string* reason = nullptr);

// Validate and freeze a complete operator assignment for a declaration.
AssignmentResult assign(const ModelDeclaration& declaration,
                         std::map<std::string, Matrix> operators);
bool validate(const ModelDeclaration& declaration, const ModelAssignment& assignment,
              std::string* reason = nullptr);

enum class InfiniteOperatorKind { UnilateralShift };

struct InfiniteModel {
  std::map<std::string, InfiniteOperatorKind> assignments;

  std::string canonical() const;
};

struct Value {
  bool scalar{false};
  Rational scalar_value;
  Matrix matrix_value{Matrix::zero(0, 0)};

  static Value scalar_value_of(const Rational& value);
  static Value matrix_value_of(const Matrix& value);

  std::string canonical() const;
};

struct EvaluationResult {
  bool valid{false};
  Value value;
  std::string reason;

  std::string canonical() const;
};

EvaluationResult evaluate(const algebra::TermPtr& term, const Model& model);
EvaluationResult evaluate(const algebra::TermPtr& term,
                          const ModelDeclaration& declaration,
                          const ModelAssignment& assignment);

// Evaluation is a separate evidence object. Replay recomputes the result
// under the supplied declaration and assignment and checks all digests and
// exact values before accepting the trace.
struct EvaluationTrace {
  std::string term_digest;
  std::string declaration_digest;
  std::string assignment_digest;
  EvaluationResult result;

  std::string canonical() const;
};

EvaluationTrace evaluate_trace(const algebra::TermPtr& term,
                               const ModelDeclaration& declaration,
                               const ModelAssignment& assignment);
bool replay(const EvaluationTrace& trace, const algebra::TermPtr& term,
            const ModelDeclaration& declaration,
            const ModelAssignment& assignment, std::string* reason = nullptr);

// Exact prime-field backend. This is intentionally separate from the
// rational Matrix backend: a field tag is part of every value and cannot be
// silently ignored during arithmetic or replay.
class FiniteField {
 public:
  explicit FiniteField(std::uint64_t modulus = 0);

  std::uint64_t modulus() const { return modulus_; }
  bool valid() const { return modulus_ != 0; }
  std::string canonical() const;

 private:
  std::uint64_t modulus_{0};
};

class FiniteFieldElement {
 public:
  FiniteFieldElement(FiniteField field = FiniteField(), std::int64_t value = 0);

  const FiniteField& field() const { return field_; }
  std::uint64_t value() const { return value_; }
  bool valid() const { return field_.valid(); }
  std::string canonical() const;

  FiniteFieldElement operator+(const FiniteFieldElement& other) const;
  FiniteFieldElement operator-(const FiniteFieldElement& other) const;
  FiniteFieldElement operator*(const FiniteFieldElement& other) const;
  FiniteFieldElement operator-() const;
  bool operator==(const FiniteFieldElement& other) const;
  bool operator!=(const FiniteFieldElement& other) const { return !(*this == other); }
  std::optional<FiniteFieldElement> inverse() const;

 private:
  FiniteField field_;
  std::uint64_t value_{0};
};

class FiniteFieldMatrix {
 public:
  FiniteFieldMatrix() = default;
  static FiniteFieldMatrix zero(FiniteField field, std::size_t rows,
                                std::size_t columns);
  static FiniteFieldMatrix identity(FiniteField field, std::size_t dimension);

  const FiniteField& field() const { return field_; }
  std::size_t rows() const { return rows_; }
  std::size_t columns() const { return columns_; }
  FiniteFieldElement at(std::size_t row, std::size_t column) const;
  void set(std::size_t row, std::size_t column, std::int64_t value);

  std::optional<FiniteFieldMatrix> add(const FiniteFieldMatrix& other) const;
  std::optional<FiniteFieldMatrix> subtract(const FiniteFieldMatrix& other) const;
  std::optional<FiniteFieldMatrix> multiply(const FiniteFieldMatrix& other) const;
  FiniteFieldMatrix scale(const FiniteFieldElement& scalar) const;
  FiniteFieldMatrix transpose() const;
  std::optional<FiniteFieldMatrix> inverse() const;
  std::string canonical() const;
  bool operator==(const FiniteFieldMatrix& other) const;
  bool operator!=(const FiniteFieldMatrix& other) const { return !(*this == other); }

 private:
  FiniteFieldMatrix(FiniteField field, std::size_t rows, std::size_t columns);

  FiniteField field_;
  std::size_t rows_{0};
  std::size_t columns_{0};
  std::vector<std::uint64_t> values_;
};

struct FiniteFieldModelAssignment {
  std::map<std::string, FiniteFieldMatrix> operators;

  std::string canonical() const;
};

struct FiniteFieldAssignmentResult {
  bool valid{false};
  FiniteFieldModelAssignment assignment;
  std::string reason;
};

FiniteFieldAssignmentResult assign_finite_field(
    const ModelDeclaration& declaration, FiniteField field,
    std::map<std::string, FiniteFieldMatrix> operators);
bool validate_finite_field(const ModelDeclaration& declaration, FiniteField field,
                           const FiniteFieldModelAssignment& assignment,
                           std::string* reason = nullptr);

struct FiniteFieldModel {
  FiniteField field;
  ModelDeclaration declaration;
  FiniteFieldModelAssignment assignment;

  std::string canonical() const;
};

struct FiniteFieldValue {
  bool scalar{false};
  FiniteFieldElement scalar_value;
  FiniteFieldMatrix matrix_value;

  static FiniteFieldValue scalar_value_of(const FiniteFieldElement& value);
  static FiniteFieldValue matrix_value_of(const FiniteFieldMatrix& value);
  std::string canonical() const;
};

struct FiniteFieldEvaluationResult {
  bool valid{false};
  FiniteFieldValue value;
  std::string reason;

  std::string canonical() const;
};

FiniteFieldEvaluationResult evaluate_finite_field(
    const algebra::TermPtr& term, const FiniteFieldModel& model);

struct FiniteFieldEvaluationTrace {
  std::string term_digest;
  std::string model_digest;
  FiniteFieldEvaluationResult result;

  std::string canonical() const;
};

FiniteFieldEvaluationTrace evaluate_finite_field_trace(
    const algebra::TermPtr& term, const FiniteFieldModel& model);
bool replay_finite_field(const FiniteFieldEvaluationTrace& trace,
                         const algebra::TermPtr& term,
                         const FiniteFieldModel& model,
                         std::string* reason = nullptr);

// Exact Gaussian-rational complex backend. Complex values are represented as
// rational real/imaginary pairs; no floating-point promotion is involved.
class ComplexRational {
 public:
  ComplexRational(Rational real = Rational(), Rational imaginary = Rational());

  const Rational& real() const { return real_; }
  const Rational& imaginary() const { return imaginary_; }
  bool is_zero() const { return real_.is_zero() && imaginary_.is_zero(); }
  std::string canonical() const;

  ComplexRational operator+(const ComplexRational& other) const;
  ComplexRational operator-(const ComplexRational& other) const;
  ComplexRational operator*(const ComplexRational& other) const;
  ComplexRational operator-() const;
  ComplexRational conjugate() const;
  std::optional<ComplexRational> inverse() const;
  bool operator==(const ComplexRational& other) const;
  bool operator!=(const ComplexRational& other) const { return !(*this == other); }

 private:
  Rational real_;
  Rational imaginary_;
};

class ComplexMatrix {
 public:
  ComplexMatrix() = default;
  static ComplexMatrix zero(std::size_t rows, std::size_t columns);
  static ComplexMatrix identity(std::size_t dimension);

  std::size_t rows() const { return rows_; }
  std::size_t columns() const { return columns_; }
  ComplexRational at(std::size_t row, std::size_t column) const;
  void set(std::size_t row, std::size_t column, Rational real,
           Rational imaginary = Rational());

  std::optional<ComplexMatrix> add(const ComplexMatrix& other) const;
  std::optional<ComplexMatrix> subtract(const ComplexMatrix& other) const;
  std::optional<ComplexMatrix> multiply(const ComplexMatrix& other) const;
  ComplexMatrix scale(const ComplexRational& scalar) const;
  ComplexMatrix adjoint() const;
  std::optional<ComplexMatrix> inverse() const;
  std::string canonical() const;
  bool operator==(const ComplexMatrix& other) const;
  bool operator!=(const ComplexMatrix& other) const { return !(*this == other); }

 private:
  ComplexMatrix(std::size_t rows, std::size_t columns);

  std::size_t rows_{0};
  std::size_t columns_{0};
  std::vector<ComplexRational> values_;
};

struct ComplexModelAssignment {
  std::map<std::string, ComplexMatrix> operators;

  std::string canonical() const;
};

struct ComplexAssignmentResult {
  bool valid{false};
  ComplexModelAssignment assignment;
  std::string reason;
};

ComplexAssignmentResult assign_complex(
    const ModelDeclaration& declaration,
    std::map<std::string, ComplexMatrix> operators);
bool validate_complex(const ModelDeclaration& declaration,
                      const ComplexModelAssignment& assignment,
                      std::string* reason = nullptr);

struct ComplexModel {
  ModelDeclaration declaration;
  ComplexModelAssignment assignment;

  std::string canonical() const;
};

struct ComplexValue {
  bool scalar{false};
  ComplexRational scalar_value;
  ComplexMatrix matrix_value;

  static ComplexValue scalar_value_of(const ComplexRational& value);
  static ComplexValue matrix_value_of(const ComplexMatrix& value);
  std::string canonical() const;
};

struct ComplexEvaluationResult {
  bool valid{false};
  ComplexValue value;
  std::string reason;

  std::string canonical() const;
};

ComplexEvaluationResult evaluate_complex(const algebra::TermPtr& term,
                                         const ComplexModel& model);

struct ComplexEvaluationTrace {
  std::string term_digest;
  std::string model_digest;
  ComplexEvaluationResult result;

  std::string canonical() const;
};

ComplexEvaluationTrace evaluate_complex_trace(const algebra::TermPtr& term,
                                              const ComplexModel& model);
bool replay_complex(const ComplexEvaluationTrace& trace,
                    const algebra::TermPtr& term, const ComplexModel& model,
                    std::string* reason = nullptr);

enum class MatrixFamily {
  Dense,
  SparseBoundedEntries,
  Projection,
  Nilpotent,
  WeightedShift
};

struct ModelSearchPolicy {
  MatrixFamily family{MatrixFamily::Dense};
  std::size_t max_nonzero_entries{0};
  std::size_t max_candidates_per_symbol{100000};

  bool valid() const { return max_candidates_per_symbol > 0; }
  std::string canonical() const;
};

struct ExactCounterexampleCertificate {
  proof::Equality target;
  std::vector<proof::Equality> premises;
  std::vector<proof::Fact> facts;
  Model model;
  ModelDeclaration declaration;
  ModelAssignment assignment;
  ModelSearchPolicy search_policy;
  std::vector<Rational> entry_values;
  enum class SearchCoverage { WitnessFound, CompleteFiniteEnumeration, BoundLimited };
  SearchCoverage coverage{SearchCoverage::WitnessFound};
  std::string target_digest;
  std::string search_space_digest;
  std::size_t search_bound{0};
  std::size_t models_checked{0};
  std::optional<InfiniteModel> infinite_model;
  std::string context_id;
  std::string regime_id;
  std::optional<EvaluationTrace> left_evaluation;
  std::optional<EvaluationTrace> right_evaluation;
  Matrix target_left{Matrix::zero(0, 0)};
  Matrix target_right{Matrix::zero(0, 0)};

  std::string canonical() const;
};

enum class SearchStatus { Found, NotFound, Unsupported, Invalid };

using SearchCoverage = ExactCounterexampleCertificate::SearchCoverage;

struct ModelSearchRequest {
  proof::Equality target;
  std::vector<proof::Equality> premises;
  std::vector<proof::Fact> facts;
  std::map<std::string, std::size_t> dimensions;
  std::vector<Rational> entry_values{Rational(-1), Rational(0), Rational(1)};
  std::size_t max_models{500000};
  ModelSearchPolicy policy;
  std::string context_id;
  std::string regime_id;
};

struct ModelSearchResult {
  SearchStatus status{SearchStatus::NotFound};
  SearchCoverage coverage{SearchCoverage::CompleteFiniteEnumeration};
  std::optional<ExactCounterexampleCertificate> certificate;
  std::size_t models_checked{0};
  std::string reason;

  bool found() const { return status == SearchStatus::Found && certificate.has_value(); }
};

ModelSearchResult find_counterexample(const ModelSearchRequest& request);
ModelSearchResult find_infinite_counterexample(const ModelSearchRequest& request);
bool replay(const ExactCounterexampleCertificate& certificate, std::string* reason = nullptr);

const char* to_string(SearchStatus status);
const char* to_string(MatrixFamily family);
const char* to_string(SearchCoverage coverage);

}  // namespace opforge::v4a::model
