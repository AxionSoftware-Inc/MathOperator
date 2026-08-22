#pragma once

#include "opforge/research/v3/model.hpp"

#include <string>
#include <vector>

namespace opforge::research::v3 {

enum class TraceNodeKind {
  Problem,
  Goal,
  Conjecture,
  Lemma,
  StrategyAttempt,
  Construction,
  ProofPlan,
  VerificationRequest,
  VerificationCertificate,
  FailureRecord
};

enum class TraceEdgeKind {
  GeneratedFrom,
  DependsOn,
  AttemptedBy,
  ReducesTo,
  ProvedBy,
  RefutedBy,
  InvalidatedBy,
  Reuses,
  AlternativeTo
};

const char* to_string(TraceNodeKind value);
const char* to_string(TraceEdgeKind value);

struct TraceNode {
  StableId stable_id;
  TraceNodeKind kind{TraceNodeKind::Problem};
  StableId artifact_id;

  std::string canonical() const;
};

struct TraceEdge {
  StableId stable_id;
  StableId source_id;
  StableId target_id;
  TraceEdgeKind kind{TraceEdgeKind::DependsOn};

  std::string canonical() const;
};

struct ResearchTrace {
  std::vector<TraceNode> nodes;
  std::vector<TraceEdge> edges;

  void add_node(TraceNode node);
  void add_edge(TraceEdge edge);
  std::string canonical() const;
  StableId replay_identity() const;
};

}  // namespace opforge::research::v3
