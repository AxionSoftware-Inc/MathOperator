#pragma once

#include "opforge/formal/layer25.hpp"
#include "opforge/research/v3/artifact.hpp"
#include "opforge/verification/layer19.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace opforge::research::v3 {

// V3.5 keeps candidate, epistemically supported, and trusted knowledge
// distinct.  These values describe a research object, not a proof strength
// ordering.
enum class LemmaLifecycleState {
  Generated,
  Open,
  StructurallySupported,
  VerificationPending,
  VerifiedExact,
  VerifiedFormal,
  TrustedDerived,
  Invalidated,
  Falsified,
  Unsupported
};

enum class LemmaDependencyKind { Required, Alternative };

const char* to_string(LemmaLifecycleState value);
const char* to_string(LemmaDependencyKind value);

struct LemmaDependency {
  StableId dependency_id;
  LemmaDependencyKind kind{LemmaDependencyKind::Required};

  std::string canonical() const;
};

struct LemmaConsumerReference {
  StableId state_id;
  StableId goal_id;
  StableId strategy_id;
  StableId branch_scope;

  std::string canonical() const;
};

// A first-class V3.5 lemma object.  Identity contains only mathematical
// content, context/regime, and assumption/branch scope.  Origin and
// generation provenance are retained for audit but are not identity inputs.
struct LemmaRecord {
  StableId lemma_id;
  semantic::Judgment statement;
  semantic::Context context;
  semantic::ValidityRegime regime;
  StableId origin_state_id;
  StableId origin_strategy_id;
  semantic::Provenance generation_provenance;
  std::vector<LemmaDependency> dependencies;
  std::vector<semantic::ProofObligation> proof_obligations;
  std::vector<StableId> verification_request_ids;
  std::vector<StableId> verification_certificate_ids;
  std::vector<StableId> evidence_refs;
  std::vector<StableId> assumption_scope;
  StableId branch_scope;
  LemmaLifecycleState lifecycle{LemmaLifecycleState::Generated};
  bool trusted{false};
  bool invalidated{false};
  std::size_t reuse_count{0};
  std::vector<LemmaConsumerReference> consumers;

  std::string identity_canonical() const;
  void refresh_id();
  std::string canonical() const;
};

struct LemmaPromotionEvidence {
  TrustRoute route{TrustRoute::ExactVerificationCertificate};
  std::vector<StableId> evidence_refs;
  std::optional<verification::VerificationRequest> exact_request;
  std::optional<verification::VerificationCertificate> exact_certificate;
  std::optional<formal25::FormalRequest> formal_request;
  std::optional<formal25::FormalCertificate> formal_certificate;
  bool allow_trusted_structural_derivation{false};

  std::string canonical() const;
};

struct LemmaPromotionResult {
  bool accepted{false};
  std::string reason;
  LemmaRecord lemma;
};

struct LemmaReuseResult {
  bool accepted{false};
  std::string reason;
  LemmaRecord lemma;
};

// A bounded deterministic session store.  It owns candidate history and
// trusted visibility; consumers never receive open or invalidated records
// through available_trusted().
class LemmaRepository {
public:
  bool empty() const { return records.empty(); }
  const std::vector<LemmaRecord>& records_view() const { return records; }

  const LemmaRecord* find(const StableId& lemma_id) const;
  LemmaRecord* find_mutable(const StableId& lemma_id);
  const LemmaRecord* find_identity(const LemmaRecord& candidate) const;

  bool record_candidate(LemmaRecord candidate, std::string* reason = nullptr);

  LemmaPromotionResult promote_verified(const StableId& lemma_id,
                                        LemmaPromotionEvidence evidence,
                                        const semantic::Theory& theory);

  LemmaReuseResult record_reuse(const StableId& lemma_id,
                                const semantic::Context& context,
                                const semantic::ValidityRegime& regime,
                                const std::vector<StableId>& visible_assumptions,
                                const StableId& branch_scope,
                                LemmaConsumerReference consumer);

  std::vector<const LemmaRecord*> available_trusted(const semantic::Context& context,
                                                    const semantic::ValidityRegime& regime,
                                                    const std::vector<StableId>& visible_assumptions,
                                                    const StableId& branch_scope = {}) const;

  std::vector<StableId> invalidate(const StableId& dependency_id);
  std::vector<StableId> stale_consumers() const;
  std::string canonical() const;

private:
  std::vector<LemmaRecord> records;
  std::vector<StableId> invalidation_history;
};

}  // namespace opforge::research::v3
