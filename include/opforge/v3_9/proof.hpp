#pragma once

#include "opforge/v3_9/normalization.hpp"

#include <optional>
#include <string>
#include <vector>

namespace opforge::v3_9::proof {

struct Equality {
  algebra::TermPtr left;
  algebra::TermPtr right;
  std::string label;

  std::string canonical() const;
};

enum class GoalKind { Equality, Invertible, Contradiction };

struct Goal {
  GoalKind kind{GoalKind::Equality};
  Equality equality;
  algebra::TermPtr term;
  std::string label;

  static Goal equality_goal(Equality equality);
  static Goal invertible_goal(algebra::TermPtr term, std::string label = {});
  static Goal contradiction_goal(Equality equality);
  std::string canonical() const;
};

enum class FactKind { Equality, Invertible };

struct Fact {
  FactKind kind{FactKind::Equality};
  Equality equality;
  algebra::TermPtr term;
  std::string label;

  static Fact equality_fact(Equality equality);
  static Fact invertible_fact(algebra::TermPtr term, std::string label = {});
  std::string canonical() const;
};

struct ProofContext {
  std::vector<Fact> facts;
  std::string id;
  std::string regime_id{"default"};
  bool finite_dimensional{false};
  bool hilbert_space{false};
  bool banach_algebra{false};

  void refresh_id();
  std::string canonical() const;
  void add_equality(Equality equality);
  void add_invertible(algebra::TermPtr term, std::string label = {});
};

enum class ProofStatus { Proved, Unresolved, Rejected };

struct ProofStep {
  std::string rule;
  Equality conclusion;
  std::vector<std::string> premise_labels;
};

struct ProofCertificate {
  Equality target;
  std::string context_id;
  std::string regime_id{"default"};
  std::string theory_id;
  std::vector<ProofStep> steps;
};

struct GoalProofCertificate {
  Goal target;
  std::string context_id;
  std::string regime_id{"default"};
  std::string theory_id;
  algebra::TermPtr inverse_witness;
  std::optional<ProofCertificate> equality_certificate;
  std::optional<ProofCertificate> right_witness_certificate;
  std::optional<ProofCertificate> left_witness_certificate;
};

struct ProofResult {
  ProofStatus status{ProofStatus::Unresolved};
  ProofCertificate certificate;
  std::string reason;

  bool proved() const { return status == ProofStatus::Proved; }
};

struct GoalResult {
  ProofStatus status{ProofStatus::Unresolved};
  GoalProofCertificate certificate;
  std::string reason;

  bool proved() const { return status == ProofStatus::Proved; }
};

ProofResult prove(const Equality& target, const ProofContext& context,
                  const normalization::NormalizationTheory& theory =
                      normalization::NormalizationTheory::operator_algebra());

bool replay(const ProofCertificate& certificate, const ProofContext& context,
            const normalization::NormalizationTheory& theory =
                normalization::NormalizationTheory::operator_algebra());

GoalResult prove_goal(const Goal& goal, const ProofContext& context,
                      const normalization::NormalizationTheory& theory =
                          normalization::NormalizationTheory::operator_algebra());

bool replay(const GoalProofCertificate& certificate, const ProofContext& context,
            const normalization::NormalizationTheory& theory =
                normalization::NormalizationTheory::operator_algebra());

const char* to_string(FactKind kind);
const char* to_string(GoalKind kind);
const char* to_string(ProofStatus status);

}  // namespace opforge::v3_9::proof

