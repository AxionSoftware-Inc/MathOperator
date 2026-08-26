#pragma once

#include "opforge/v3_9/proof.hpp"

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace opforge::v3_9::model {

class Rational {
 public:
  Rational(std::int64_t numerator = 0, std::int64_t denominator = 1);

  std::int64_t numerator() const { return numerator_; }
  std::int64_t denominator() const { return denominator_; }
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
};

struct EvaluationResult {
  bool valid{false};
  Value value;
  std::string reason;
};

EvaluationResult evaluate(const algebra::TermPtr& term, const Model& model);

struct ExactCounterexampleCertificate {
  proof::Equality target;
  std::vector<proof::Equality> premises;
  std::vector<proof::Fact> facts;
  Model model;
  std::optional<InfiniteModel> infinite_model;
  std::string context_id;
  std::string regime_id;
  Matrix target_left{Matrix::zero(0, 0)};
  Matrix target_right{Matrix::zero(0, 0)};

  std::string canonical() const;
};

enum class SearchStatus { Found, NotFound, Unsupported, Invalid };

struct ModelSearchRequest {
  proof::Equality target;
  std::vector<proof::Equality> premises;
  std::vector<proof::Fact> facts;
  std::map<std::string, std::size_t> dimensions;
  std::vector<Rational> entry_values{Rational(-1), Rational(0), Rational(1)};
  std::size_t max_models{500000};
  std::string context_id;
  std::string regime_id;
};

struct ModelSearchResult {
  SearchStatus status{SearchStatus::NotFound};
  std::optional<ExactCounterexampleCertificate> certificate;
  std::size_t models_checked{0};
  std::string reason;

  bool found() const { return status == SearchStatus::Found && certificate.has_value(); }
};

ModelSearchResult find_counterexample(const ModelSearchRequest& request);
ModelSearchResult find_infinite_counterexample(const ModelSearchRequest& request);
bool replay(const ExactCounterexampleCertificate& certificate, std::string* reason = nullptr);

const char* to_string(SearchStatus status);

}  // namespace opforge::v3_9::model

