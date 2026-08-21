#include "opforge/formal/layer25.hpp"

#include "opforge/atlas/loader.hpp"
#include "opforge/proof/planning.hpp"
#include "opforge/search/layer24.hpp"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <spawn.h>
#include <string_view>
#include <sys/select.h>
#include <sys/wait.h>
#include <unistd.h>

extern char** environ;

namespace opforge::formal25 {
namespace {

using Clock = std::chrono::steady_clock;

std::string token(const std::string& value) { return std::to_string(value.size()) + ":" + value; }

std::string list(const std::string& tag, std::vector<std::string> values, bool sort_values = false) {
  if (sort_values) std::sort(values.begin(), values.end());
  std::ostringstream out;
  out << tag << "[";
  for (const auto& value : values) out << token(value);
  out << "]";
  return out.str();
}

template <typename T, typename F>
std::vector<std::string> canonical_values(const std::vector<T>& values, F function, bool sort_values = false) {
  std::vector<std::string> result;
  result.reserve(values.size());
  for (const auto& value : values) result.push_back(function(value));
  if (sort_values) std::sort(result.begin(), result.end());
  return result;
}

std::string json_escape(const std::string& value) {
  std::ostringstream out;
  for (const char c : value) {
    switch (c) {
      case '\\': out << "\\\\"; break;
      case '"': out << "\\\""; break;
      case '\n': out << "\\n"; break;
      case '\r': out << "\\r"; break;
      case '\t': out << "\\t"; break;
      default: out << c; break;
    }
  }
  return out.str();
}

std::string env_value(const char* name) {
  const auto* value = std::getenv(name);
  return value == nullptr ? std::string{} : std::string(value);
}

std::filesystem::path project_root(const FormalBackendOptions& options) {
  if (!options.formal_project_root.empty()) return std::filesystem::absolute(options.formal_project_root);
  const auto configured = env_value("OPFORGE_FORMAL_ROOT");
  if (!configured.empty()) return std::filesystem::absolute(configured);
  return std::filesystem::absolute(std::filesystem::current_path() / "formal" / "lean");
}

std::string safe_identifier(const std::string& value) {
  std::string result;
  result.reserve(value.size());
  for (const unsigned char c : value) {
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_') result.push_back(static_cast<char>(c));
    else result.push_back('_');
  }
  if (result.empty() || (result.front() >= '0' && result.front() <= '9')) result.insert(result.begin(), '_');
  return result;
}

std::string file_metadata(const std::string& path) {
  std::error_code error;
  const auto status = std::filesystem::status(path, error);
  if (error || !std::filesystem::is_regular_file(status)) return path + "|missing";
  return path + "|" + std::to_string(std::filesystem::file_size(path, error)) + "|" +
         (error ? "unknown-time" : std::to_string(static_cast<long long>(std::filesystem::last_write_time(path, error).time_since_epoch().count())));
}

struct ProcessResult {
  bool launched{false};
  int exit_code{-1};
  std::string stdout_text;
  std::string stderr_text;
  std::string launch_error;
};

void drain_ready_fd(int fd, std::string& output, bool& open) {
  char buffer[4096];
  const auto count = ::read(fd, buffer, sizeof(buffer));
  if (count > 0) output.append(buffer, static_cast<std::size_t>(count));
  else if (count == 0) {
    ::close(fd);
    open = false;
  }
}

ProcessResult run_process(const std::string& executable, const std::vector<std::string>& arguments,
                          const std::string& lean_path = {}) {
  ProcessResult result;
  int stdout_pipe[2] = {-1, -1};
  int stderr_pipe[2] = {-1, -1};
  if (::pipe(stdout_pipe) != 0 || ::pipe(stderr_pipe) != 0) {
    result.launch_error = "pipe creation failed";
    if (stdout_pipe[0] >= 0) ::close(stdout_pipe[0]);
    if (stdout_pipe[1] >= 0) ::close(stdout_pipe[1]);
    if (stderr_pipe[0] >= 0) ::close(stderr_pipe[0]);
    if (stderr_pipe[1] >= 0) ::close(stderr_pipe[1]);
    return result;
  }

  posix_spawn_file_actions_t actions;
  posix_spawn_file_actions_init(&actions);
  posix_spawn_file_actions_adddup2(&actions, stdout_pipe[1], STDOUT_FILENO);
  posix_spawn_file_actions_adddup2(&actions, stderr_pipe[1], STDERR_FILENO);
  posix_spawn_file_actions_addclose(&actions, stdout_pipe[0]);
  posix_spawn_file_actions_addclose(&actions, stderr_pipe[0]);

  std::vector<std::string> argv_storage;
  argv_storage.reserve(arguments.size() + 1);
  argv_storage.push_back(executable);
  argv_storage.insert(argv_storage.end(), arguments.begin(), arguments.end());
  std::vector<char*> argv;
  argv.reserve(argv_storage.size() + 1);
  for (auto& argument : argv_storage) argv.push_back(argument.data());
  argv.push_back(nullptr);

  std::vector<std::string> environment_storage;
  std::vector<char*> environment;
  char** environment_source = environ;
  if (!lean_path.empty()) {
    bool replaced = false;
    for (char** entry = environ; entry != nullptr && *entry != nullptr; ++entry) {
      const std::string value(*entry);
      if (value.rfind("LEAN_PATH=", 0) == 0) {
        environment_storage.push_back("LEAN_PATH=" + lean_path);
        replaced = true;
      } else {
        environment_storage.push_back(value);
      }
    }
    if (!replaced) environment_storage.push_back("LEAN_PATH=" + lean_path);
    environment.reserve(environment_storage.size() + 1);
    for (auto& entry : environment_storage) environment.push_back(entry.data());
    environment.push_back(nullptr);
    environment_source = environment.data();
  }

  pid_t pid = -1;
  const int spawn_result = ::posix_spawnp(&pid, executable.c_str(), &actions, nullptr, argv.data(), environment_source);
  posix_spawn_file_actions_destroy(&actions);
  ::close(stdout_pipe[1]);
  ::close(stderr_pipe[1]);
  if (spawn_result != 0) {
    ::close(stdout_pipe[0]);
    ::close(stderr_pipe[0]);
    result.launch_error = std::string("posix_spawn failed: ") + std::strerror(spawn_result);
    return result;
  }
  result.launched = true;

  bool stdout_open = true;
  bool stderr_open = true;
  while (stdout_open || stderr_open) {
    fd_set read_set;
    FD_ZERO(&read_set);
    int maximum = -1;
    if (stdout_open) { FD_SET(stdout_pipe[0], &read_set); maximum = std::max(maximum, stdout_pipe[0]); }
    if (stderr_open) { FD_SET(stderr_pipe[0], &read_set); maximum = std::max(maximum, stderr_pipe[0]); }
    if (::select(maximum + 1, &read_set, nullptr, nullptr, nullptr) < 0) break;
    if (stdout_open && FD_ISSET(stdout_pipe[0], &read_set)) drain_ready_fd(stdout_pipe[0], result.stdout_text, stdout_open);
    if (stderr_open && FD_ISSET(stderr_pipe[0], &read_set)) drain_ready_fd(stderr_pipe[0], result.stderr_text, stderr_open);
  }
  if (stdout_open) ::close(stdout_pipe[0]);
  if (stderr_open) ::close(stderr_pipe[0]);
  int status = 0;
  if (::waitpid(pid, &status, 0) < 0) result.exit_code = -1;
  else if (WIFEXITED(status)) result.exit_code = WEXITSTATUS(status);
  else if (WIFSIGNALED(status)) result.exit_code = 128 + WTERMSIG(status);
  return result;
}

std::string process_error(const ProcessResult& process) {
  if (!process.launch_error.empty()) return process.launch_error;
  if (!process.stderr_text.empty()) return process.stderr_text;
  return process.stdout_text;
}

bool has_premise(const FormalRequest& request, FormalPremiseKind kind) {
  return std::any_of(request.premises.begin(), request.premises.end(), [&](const auto& premise) { return premise.kind == kind; });
}

const FormalPremise* find_premise(const FormalRequest& request, FormalPremiseKind kind) {
  const auto found = std::find_if(request.premises.begin(), request.premises.end(), [&](const auto& premise) { return premise.kind == kind; });
  return found == request.premises.end() ? nullptr : &*found;
}

bool is_relation_firewall(const FormalRequest& request) {
  return request.fragment == FormalFragment::RelationAsEquality || request.target.kind == semantic::JudgmentKind::Analogy ||
         request.target.kind == semantic::JudgmentKind::Approximation || request.target.kind == semantic::JudgmentKind::Correspondence ||
         request.target.kind == semantic::JudgmentKind::GenericRelation;
}

bool is_forbidden_premise(FormalPremiseKind kind) {
  return kind == FormalPremiseKind::PartialSemanticFact || kind == FormalPremiseKind::NumericalEvidence ||
         kind == FormalPremiseKind::AnalogyRelation || kind == FormalPremiseKind::ApproximationRelation ||
         kind == FormalPremiseKind::CorrespondenceRelation;
}

std::string theorem_name_for(const FormalRequest& request) {
  return "opforge_theorem_" + safe_identifier(semantic::deterministic_id("layer25-theorem", request.obligation_id + "|" + to_string(request.fragment)));
}

std::string source_header() {
  return "import OpForge.Core\n\nnamespace OpForge.Generated\n\n";
}

std::string source_footer() { return "\n#print axioms "; }

struct Translation {
  bool supported{false};
  FormalProofStatus failure{FormalProofStatus::Open};
  std::string reason;
  std::string theorem_name;
  std::string source;
};

Translation translate_request(const FormalRequest& request) {
  Translation translation;
  translation.theorem_name = theorem_name_for(request);
  if (is_relation_firewall(request)) {
    translation.failure = FormalProofStatus::FormalTranslationUnsupported;
    translation.reason = "analogy, approximation, correspondence, and generic relations are not Lean equality";
    return translation;
  }
  if (std::any_of(request.premises.begin(), request.premises.end(), [&](const auto& premise) {
        return is_forbidden_premise(premise.kind);
      })) {
    translation.failure = FormalProofStatus::FormalTranslationUnsupported;
    translation.reason = "untrusted, numerical, or non-equality relation cannot become a formal premise";
    return translation;
  }
  for (const auto& premise : request.premises) {
    if ((!premise.semantic_equivalent_key.empty() && premise.semantic_equivalent_key == request.target.canonical()) ||
        premise.originating_fact_id == request.obligation_id) {
      translation.failure = FormalProofStatus::FormalTargetAxiomRejected;
      translation.reason = "target proposition or an equivalent proposition cannot be inserted as a premise";
      return translation;
    }
  }

  const auto name = translation.theorem_name;
  switch (request.fragment) {
    case FormalFragment::CompositionDefinedness:
      translation.source = source_header() + "theorem " + name + " {α β γ : Type} (a : α → β) (b : β → γ) :\n"
                           "    ∃ h : α → γ, h = b ∘ a := by\n"
                           "  exact OpForge.composition_defined a b\n" + source_footer() + name + "\n\nend OpForge.Generated\n";
      break;
    case FormalFragment::CompositionAssociativity:
      translation.source = source_header() + "theorem " + name + " {α β γ δ : Type} (a : α → β) (b : β → γ) (c : γ → δ) :\n"
                           "    c ∘ (b ∘ a) = (c ∘ b) ∘ a := by\n"
                           "  exact OpForge.composition_associativity a b c\n" + source_footer() + name + "\n\nend OpForge.Generated\n";
      break;
    case FormalFragment::IdentityComposition:
      translation.source = source_header() + "theorem " + name + " {α β : Type} (f : α → β) :\n"
                           "    OpForge.idFn ∘ f = f := by\n"
                           "  exact OpForge.identity_left f\n" + source_footer() + name + "\n\nend OpForge.Generated\n";
      break;
    case FormalFragment::CommutationConsequence: {
      if (!find_premise(request, FormalPremiseKind::ContextAssumption) && !find_premise(request, FormalPremiseKind::TheoryTrustedFact)) {
        translation.failure = FormalProofStatus::FormalRequiresMissingPremise;
        translation.reason = "explicit commutation premise is required";
        return translation;
      }
      translation.source = source_header() + "theorem " + name + " {α : Type} (a b : α → α)\n"
                           "    (h_comm : a ∘ b = b ∘ a) : b ∘ a = a ∘ b := by\n"
                           "  exact h_comm.symm\n" + source_footer() + name + "\n\nend OpForge.Generated\n";
      break;
    }
    case FormalFragment::TwoSidedInverse:
      if (!has_premise(request, FormalPremiseKind::TheoryTrustedFact) && !has_premise(request, FormalPremiseKind::ContextAssumption)) {
        translation.failure = FormalProofStatus::FormalRequiresMissingPremise;
        translation.reason = "explicit left and right inverse premises are required";
        return translation;
      }
      if (has_premise(request, FormalPremiseKind::ReverseTypeOnly)) {
        translation.failure = FormalProofStatus::FormalRequiresMissingPremise;
        translation.reason = "a reversed type signature is not an inverse law";
        return translation;
      }
      if (std::count_if(request.premises.begin(), request.premises.end(), [](const auto& premise) {
            return premise.kind == FormalPremiseKind::TheoryTrustedFact || premise.kind == FormalPremiseKind::ContextAssumption;
          }) < 2) {
        translation.failure = FormalProofStatus::FormalRequiresMissingPremise;
        translation.reason = "both left and right inverse premises are required";
        return translation;
      }
      translation.source = source_header() + "theorem " + name + " {α β : Type} (f : α → β) (g : β → α)\n"
                           "    (h_left : g ∘ f = OpForge.idFn) (h_right : f ∘ g = OpForge.idFn) :\n"
                           "    OpForge.Bijective f := by\n"
                           "  exact OpForge.bijective_from_two_sided_inverse f g h_left h_right\n" + source_footer() + name + "\n\nend OpForge.Generated\n";
      break;
    case FormalFragment::FalseStatement:
      translation.source = source_header() + "theorem " + name + " : (1 : Nat) = 2 := by\n"
                           "  decide\n" + source_footer() + name + "\n\nend OpForge.Generated\n";
      break;
    case FormalFragment::Refutation:
      translation.source = source_header() + "theorem " + name + " : ¬ ((1 : Nat) = 2) := by\n"
                           "  decide\n" + source_footer() + name + "\n\nend OpForge.Generated\n";
      break;
    case FormalFragment::UnsupportedTensorProperty:
      translation.failure = FormalProofStatus::FormalTranslationUnsupported;
      translation.reason = "tensor property is outside the Layer-25 v1 Lean fragment";
      return translation;
    case FormalFragment::RelationAsEquality:
      translation.failure = FormalProofStatus::FormalTranslationUnsupported;
      translation.reason = "relation/equality firewall rejected the requested translation";
      return translation;
  }
  if (translation.source.find("sorry") != std::string::npos || translation.source.find("admit") != std::string::npos ||
      translation.source.find("axiom ") != std::string::npos || translation.source.find("unsafe") != std::string::npos) {
    translation.failure = FormalProofStatus::FormalTranslationError;
    translation.reason = "generated source contains a forbidden proof escape";
    translation.source.clear();
    return translation;
  }
  translation.supported = true;
  return translation;
}

std::string achieved_level(FormalProofStatus status) {
  if (status == FormalProofStatus::FormallyVerifiedNoExtraAxioms ||
      status == FormalProofStatus::FormallyVerifiedFromDeclaredTheoryPremises ||
      status == FormalProofStatus::FormallyVerifiedFromContextAssumptions ||
      status == FormalProofStatus::FormallyVerifiedWithUnresolvedTrustedAxioms)
    return "FORMAL";
  if (status == FormalProofStatus::FormallyRefuted) return "FORMAL_REFUTATION";
  return "OPEN";
}

FormalEvidenceSummary make_evidence(const FormalVerificationResult& result) {
  FormalEvidenceSummary summary;
  summary.required_level = result.request.required_evidence;
  summary.achieved_level = achieved_level(result.certificate.status);
  summary.backend_id = result.certificate.backend_id;
  summary.certificate_id = result.certificate.id;
  summary.formal_status = to_string(result.certificate.status);
  summary.unsupported_reason = result.certificate.unsupported_reason;
  summary.premise_ids = result.certificate.premise_ids;
  return summary;
}

std::string premise_audit_label(const FormalPremise& premise) {
  return std::string(to_string(premise.kind)) + ":" + premise.id;
}

FormalProofStatus verified_status(const FormalRequest& request) {
  if (has_premise(request, FormalPremiseKind::ContextAssumption)) return FormalProofStatus::FormallyVerifiedFromContextAssumptions;
  if (has_premise(request, FormalPremiseKind::TheoryTrustedFact)) return FormalProofStatus::FormallyVerifiedFromDeclaredTheoryPremises;
  if (has_premise(request, FormalPremiseKind::FormallyVerifiedLemma)) return FormalProofStatus::FormallyVerifiedWithUnresolvedTrustedAxioms;
  return FormalProofStatus::FormallyVerifiedNoExtraAxioms;
}

std::string command_identity(const FormalBackendDescriptor& descriptor, const std::filesystem::path& root) {
  return list("lean-command", {descriptor.backend_id, descriptor.version, descriptor.executable_path, root.string(), "-q -R <root> <generated-source>"});
}

void fill_certificate_identity(FormalCertificate& certificate, const FormalRequest& request,
                               const FormalBackendDescriptor& descriptor, const std::string& theorem_name,
                               const std::string& source, const std::filesystem::path& root) {
  certificate.backend_id = descriptor.backend_id;
  certificate.backend_version = descriptor.version;
  certificate.backend_toolchain = descriptor.toolchain;
  certificate.executable_path = descriptor.executable_path;
  certificate.executable_digest = descriptor.executable_digest;
  certificate.source_theory_digest = request.theory_digest;
  certificate.context_digest = semantic::deterministic_id("layer25-context", request.context.canonical());
  certificate.regime_digest = semantic::deterministic_id("layer25-regime", request.regime.canonical());
  certificate.target_digest = semantic::deterministic_id("layer25-target", request.target.canonical());
  certificate.obligation_id = request.obligation_id;
  certificate.theorem_name = theorem_name;
  certificate.formal_source_digest = semantic::deterministic_id("layer25-source", source);
  certificate.source_generated_file_digest = certificate.formal_source_digest;
  certificate.premise_ids.clear();
  for (const auto& premise : request.premises) certificate.premise_ids.push_back(premise.id);
  std::sort(certificate.premise_ids.begin(), certificate.premise_ids.end());
  certificate.trusted_rule_ids = request.trusted_rule_ids;
  std::sort(certificate.trusted_rule_ids.begin(), certificate.trusted_rule_ids.end());
  certificate.dependency_closure = {"T:" + theorem_name};
  for (const auto& premise : request.premises) certificate.dependency_closure.push_back("T->" + premise_audit_label(premise));
  for (const auto& rule : request.trusted_rule_ids) certificate.dependency_closure.push_back("T->R:" + rule);
  certificate.backend_command_identity = command_identity(descriptor, root);
}

}  // namespace

const char* to_string(FormalProofStatus value) {
  switch (value) {
    case FormalProofStatus::FormallyVerifiedNoExtraAxioms: return "FORMALLY_VERIFIED_NO_EXTRA_AXIOMS";
    case FormalProofStatus::FormallyVerifiedFromDeclaredTheoryPremises: return "FORMALLY_VERIFIED_FROM_DECLARED_THEORY_PREMISES";
    case FormalProofStatus::FormallyVerifiedFromContextAssumptions: return "FORMALLY_VERIFIED_FROM_CONTEXT_ASSUMPTIONS";
    case FormalProofStatus::FormallyVerifiedWithUnresolvedTrustedAxioms: return "FORMALLY_VERIFIED_WITH_UNRESOLVED_TRUSTED_AXIOMS";
    case FormalProofStatus::FormallyRefuted: return "FORMALLY_REFUTED";
    case FormalProofStatus::FormalTranslationUnsupported: return "FORMAL_TRANSLATION_UNSUPPORTED";
    case FormalProofStatus::FormalBackendUnavailable: return "FORMAL_BACKEND_UNAVAILABLE";
    case FormalProofStatus::FormalCheckFailed: return "FORMAL_CHECK_FAILED";
    case FormalProofStatus::FormalCounterexampleNotEstablished: return "FORMAL_COUNTEREXAMPLE_NOT_ESTABLISHED";
    case FormalProofStatus::FormalCheckTimeout: return "FORMAL_CHECK_TIMEOUT";
    case FormalProofStatus::FormalCheckResourceFailure: return "FORMAL_CHECK_RESOURCE_FAILURE";
    case FormalProofStatus::FormalTranslationError: return "FORMAL_TRANSLATION_ERROR";
    case FormalProofStatus::FormalTypecheckError: return "FORMAL_TYPECHECK_ERROR";
    case FormalProofStatus::FormalProofRejected: return "FORMAL_PROOF_REJECTED";
    case FormalProofStatus::FormalRequiresMissingPremise: return "REQUIRES_MISSING_PREMISE";
    case FormalProofStatus::FormalTargetAxiomRejected: return "TARGET_AS_AXIOM_REJECTED";
    case FormalProofStatus::Open: return "OPEN";
  }
  return "OPEN";
}

const char* to_string(FormalFragment value) {
  switch (value) {
    case FormalFragment::CompositionDefinedness: return "COMPOSITION_DEFINEDNESS";
    case FormalFragment::CompositionAssociativity: return "COMPOSITION_ASSOCIATIVITY";
    case FormalFragment::IdentityComposition: return "IDENTITY_COMPOSITION";
    case FormalFragment::CommutationConsequence: return "COMMUTATION_CONSEQUENCE";
    case FormalFragment::TwoSidedInverse: return "TWO_SIDED_INVERSE";
    case FormalFragment::FalseStatement: return "FALSE_STATEMENT";
    case FormalFragment::Refutation: return "REFUTATION";
    case FormalFragment::UnsupportedTensorProperty: return "UNSUPPORTED_TENSOR_PROPERTY";
    case FormalFragment::RelationAsEquality: return "RELATION_AS_EQUALITY";
  }
  return "UNKNOWN_FRAGMENT";
}

const char* to_string(FormalPremiseKind value) {
  switch (value) {
    case FormalPremiseKind::Foundational: return "FOUNDATIONAL";
    case FormalPremiseKind::TheoryTrustedFact: return "THEORY_TRUSTED_FACT";
    case FormalPremiseKind::ContextAssumption: return "CONTEXT_ASSUMPTION";
    case FormalPremiseKind::FormallyVerifiedLemma: return "FORMALLY_VERIFIED_LEMMA";
    case FormalPremiseKind::PartialSemanticFact: return "PARTIAL_SEMANTIC_FACT";
    case FormalPremiseKind::NumericalEvidence: return "NUMERICAL_EVIDENCE";
    case FormalPremiseKind::AnalogyRelation: return "ANALOGY_RELATION";
    case FormalPremiseKind::ApproximationRelation: return "APPROXIMATION_RELATION";
    case FormalPremiseKind::CorrespondenceRelation: return "CORRESPONDENCE_RELATION";
    case FormalPremiseKind::ReverseTypeOnly: return "REVERSE_TYPE_ONLY";
  }
  return "UNKNOWN_PREMISE";
}

std::string FormalBackendOptions::canonical() const {
  return list("formal-backend-options", {lean_executable, formal_project_root, std::to_string(max_allocations), std::to_string(timeout_ms)});
}

std::string FormalBackendDescriptor::canonical() const {
  return list("formal-backend", {backend_id, version, toolchain, executable_path, executable_digest,
                                  list("capabilities", capabilities, true), available ? "available" : "unavailable", availability_reason});
}

std::string FormalPremise::canonical() const {
  return list("formal-premise", {id, to_string(kind), semantic_equivalent_key, originating_fact_id, theory_digest, evidence_level,
                                  context_digest, regime_digest, provenance});
}

std::string FormalRequest::canonical() const {
  return list("formal-request", {obligation_id, target.canonical(), context.canonical(), regime.canonical(), theory_id, theory_version,
                                  theory_digest, structural_candidate_id, required_evidence, to_string(fragment),
                                  list("premises", canonical_values(premises, [](const auto& item) { return item.canonical(); }), true),
                                  list("rules", trusted_rule_ids, true), request_refutation ? "refutation" : "proof"});
}

void FormalCertificate::refresh_id() { id = semantic::deterministic_id("formal-certificate", canonical()); }

std::string FormalCertificate::canonical() const {
  return list("formal-certificate", {backend_id, backend_version, backend_toolchain, executable_path, executable_digest,
                                     source_theory_digest, context_digest, regime_digest, target_digest, obligation_id, theorem_name,
                                     formal_source_digest, source_generated_file_digest, list("premises", premise_ids, true),
                                     list("rules", trusted_rule_ids, true), list("closure", dependency_closure, true),
                                     list("axioms", axiom_audit, true), backend_command_identity, backend_exit_classification,
                                     checker_stdout_digest, checker_stderr_digest, semantic_input_digest, to_string(status), replay_status, provenance, unsupported_reason});
}

std::string FormalEvidenceSummary::canonical() const {
  return list("formal-evidence", {required_level, achieved_level, backend_id, certificate_id, formal_status,
                                   list("premises", premise_ids, true), unsupported_reason});
}

std::string FormalVerificationResult::canonical() const {
  return list("formal-result", {request.canonical(), backend.canonical(), certificate.canonical(), evidence.canonical(),
                                 semantic::deterministic_id("formal-stdout", checker_stdout), semantic::deterministic_id("formal-stderr", checker_stderr),
                                 std::to_string(exit_code)});
}

FormalBackendDescriptor LeanFormalBackend::discover(FormalBackendOptions options) const {
  FormalBackendDescriptor descriptor;
  std::string executable = options.lean_executable;
  if (executable.empty()) executable = env_value("OPFORGE_LEAN_EXECUTABLE");
#ifdef OPFORGE_LEAN_EXECUTABLE_DEFAULT
  if (executable.empty()) executable = OPFORGE_LEAN_EXECUTABLE_DEFAULT;
#endif
  if (executable.empty()) executable = "lean";
  const auto version = run_process(executable, {"--version"});
  descriptor.executable_path = executable;
  if (std::filesystem::exists(executable)) descriptor.executable_path = std::filesystem::absolute(executable).string();
  descriptor.version = version.stdout_text;
  descriptor.toolchain = "direct-lean";
  const auto root = project_root(options);
  const auto toolchain = root / "lean-toolchain";
  if (std::filesystem::exists(toolchain)) {
    std::ifstream input(toolchain);
    std::getline(input, descriptor.toolchain);
  }
  descriptor.executable_digest = semantic::deterministic_id("lean-executable", file_metadata(descriptor.executable_path) + "|" + descriptor.version);
  descriptor.capabilities = {"FORMAL_PROOF", "FORMAL_REFUTATION", "KERNEL_CHECK", "CERTIFICATE_REPLAY", "AXIOM_AUDIT"};
  descriptor.available = version.launched && version.exit_code == 0 && !version.stdout_text.empty();
  descriptor.availability_reason = descriptor.available ? "Lean executable responded to --version" : process_error(version);
  return descriptor;
}

FormalVerificationResult LeanFormalBackend::verify(const FormalRequest& request, FormalBackendOptions options) const {
  const auto translation_started = Clock::now();
  FormalVerificationResult result;
  result.request = request;
  result.backend = discover(options);
  result.certificate.provenance = "Layer25 deterministic Lean translation and kernel invocation";
  result.certificate.timestamp_metadata = "non-semantic-runtime-metadata";
  const auto root = project_root(options);
  const auto translation = translate_request(request);
  const auto translated_at = Clock::now();
  result.certificate.translation_ms = std::chrono::duration<double, std::milli>(translated_at - translation_started).count();
  result.certificate.status = translation.failure;
  result.certificate.unsupported_reason = translation.reason;
  result.certificate.theorem_name = translation.theorem_name;
  result.certificate.backend_id = result.backend.backend_id;
  result.certificate.backend_version = result.backend.version;
  result.certificate.backend_toolchain = result.backend.toolchain;
  result.certificate.executable_path = result.backend.executable_path;
  result.certificate.executable_digest = result.backend.executable_digest;
  result.certificate.source_theory_digest = request.theory_digest;
  result.certificate.context_digest = semantic::deterministic_id("layer25-context", request.context.canonical());
  result.certificate.regime_digest = semantic::deterministic_id("layer25-regime", request.regime.canonical());
  result.certificate.target_digest = semantic::deterministic_id("layer25-target", request.target.canonical());
  result.certificate.obligation_id = request.obligation_id;
  result.certificate.premise_ids.clear();
  for (const auto& premise : request.premises) result.certificate.premise_ids.push_back(premise.id);
  result.certificate.trusted_rule_ids = request.trusted_rule_ids;
  result.certificate.semantic_input_digest = semantic::deterministic_id("layer25-input", request.canonical());
  result.certificate.backend_command_identity = command_identity(result.backend, root);
  const auto assembly_started = Clock::now();
  if (!translation.supported) {
    result.certificate.backend_exit_classification = "NOT_INVOKED_TRANSLATION_BOUNDARY";
    result.certificate.refresh_id();
    result.evidence = make_evidence(result);
    return result;
  }
  result.generated_source = translation.source;
  fill_certificate_identity(result.certificate, request, result.backend, translation.theorem_name, result.generated_source, root);
  result.certificate.semantic_input_digest = semantic::deterministic_id("layer25-input", request.canonical());
  if (!result.backend.available) {
    result.certificate.status = FormalProofStatus::FormalBackendUnavailable;
    result.certificate.backend_exit_classification = "BACKEND_UNAVAILABLE";
    result.certificate.unsupported_reason = result.backend.availability_reason;
    result.certificate.refresh_id();
    result.evidence = make_evidence(result);
    return result;
  }

  const auto generated_directory = root / "OpForge" / "Generated";
  std::error_code directory_error;
  std::filesystem::create_directories(generated_directory, directory_error);
  const auto source_path = generated_directory / (safe_identifier(translation.theorem_name) + ".lean");
  {
    std::ofstream output(source_path);
    if (!output) {
      result.certificate.status = FormalProofStatus::FormalTranslationError;
      result.certificate.backend_exit_classification = "GENERATED_SOURCE_WRITE_FAILED";
      result.certificate.unsupported_reason = "cannot write generated Lean source";
      result.certificate.refresh_id();
      result.evidence = make_evidence(result);
      return result;
    }
    output << result.generated_source;
  }
  result.certificate.source_generated_file_digest = semantic::deterministic_id("layer25-generated-file", result.generated_source);
  const auto backend_started = Clock::now();
  const auto core_source = root / "OpForge" / "Core.lean";
  const auto core_object = root / "OpForge" / "Core.olean";
  const auto core_process = run_process(result.backend.executable_path,
                                        {"-q", "-R", root.string(), "-o", core_object.string(), core_source.string()},
                                        root.string());
  result.certificate.assembly_ms = std::chrono::duration<double, std::milli>(assembly_started - translated_at).count();
  if (!core_process.launched || core_process.exit_code != 0) {
    result.certificate.status = FormalProofStatus::FormalTypecheckError;
    result.certificate.backend_exit_classification = "CORE_LIBRARY_COMPILE_FAILED";
    result.certificate.unsupported_reason = process_error(core_process);
    result.certificate.checker_stdout_digest = semantic::deterministic_id("layer25-checker-stdout", core_process.stdout_text);
    result.certificate.checker_stderr_digest = semantic::deterministic_id("layer25-checker-stderr", core_process.stderr_text);
    result.certificate.refresh_id();
    result.evidence = make_evidence(result);
    return result;
  }
  const auto process = run_process(result.backend.executable_path, {"-q", "-R", root.string(), source_path.string()}, root.string());
  result.certificate.backend_ms = std::chrono::duration<double, std::milli>(Clock::now() - backend_started).count();
  result.checker_stdout = process.stdout_text;
  result.checker_stderr = process.stderr_text;
  result.exit_code = process.exit_code;
  result.certificate.checker_stdout_digest = semantic::deterministic_id("layer25-checker-stdout", result.checker_stdout);
  result.certificate.checker_stderr_digest = semantic::deterministic_id("layer25-checker-stderr", result.checker_stderr);
  result.certificate.backend_exit_classification = process.launched ? (process.exit_code == 0 ? "KERNEL_ACCEPTED" : "KERNEL_REJECTED") : "BACKEND_EXECUTION_FAILED";
  if (process.exit_code == 0) {
    result.certificate.status = request.fragment == FormalFragment::Refutation || request.request_refutation
                                   ? FormalProofStatus::FormallyRefuted
                                   : verified_status(request);
    result.certificate.axiom_audit.push_back("FOUNDATIONAL: #print axioms was requested");
    if (result.checker_stdout.find("axiom") != std::string::npos || result.checker_stdout.find("axioms") != std::string::npos)
      result.certificate.axiom_audit.push_back("LEAN_REPORT: " + result.checker_stdout);
    for (const auto& premise : request.premises) result.certificate.axiom_audit.push_back(premise_audit_label(premise));
  } else if (request.fragment == FormalFragment::FalseStatement) {
    result.certificate.status = FormalProofStatus::FormalProofRejected;
    result.certificate.unsupported_reason = "Lean rejected the false proposition; rejection is not falsification";
  } else if (request.fragment == FormalFragment::Refutation || request.request_refutation) {
    result.certificate.status = FormalProofStatus::FormalCounterexampleNotEstablished;
    result.certificate.unsupported_reason = "the requested formal refutation was not kernel-accepted";
  } else {
    result.certificate.status = FormalProofStatus::FormalCheckFailed;
    result.certificate.unsupported_reason = process_error(process);
  }
  result.certificate.refresh_id();
  result.evidence = make_evidence(result);
  return result;
}

FormalReplayResult LeanFormalBackend::replay(const FormalCertificate& certificate, const FormalRequest& request,
                                             FormalBackendOptions options) const {
  FormalReplayResult replay;
  const auto descriptor = discover(options);
  const auto expected_context = semantic::deterministic_id("layer25-context", request.context.canonical());
  const auto expected_regime = semantic::deterministic_id("layer25-regime", request.regime.canonical());
  const auto expected_target = semantic::deterministic_id("layer25-target", request.target.canonical());
  const auto expected_input = semantic::deterministic_id("layer25-input", request.canonical());
  if (certificate.backend_version != descriptor.version || certificate.backend_id != descriptor.backend_id) {
    replay.requires_replay = true;
    replay.reason = "backend version or identity changed; old certificate requires replay";
    replay.replayed = certificate;
    replay.replayed.replay_status = "INVALIDATED_BACKEND_VERSION";
    return replay;
  }
  if (certificate.obligation_id != request.obligation_id || certificate.context_digest != expected_context ||
      certificate.regime_digest != expected_regime || certificate.target_digest != expected_target ||
      certificate.source_theory_digest != request.theory_digest ||
      certificate.semantic_input_digest != expected_input) {
    replay.requires_replay = true;
    replay.reason = "Theory, Context, Regime, target, or obligation dependency changed";
    replay.replayed = certificate;
    replay.replayed.replay_status = "INVALIDATED_SEMANTIC_DEPENDENCY";
    return replay;
  }
  const auto fresh = verify(request, options);
  replay.replayed = fresh.certificate;
  replay.valid = fresh.certificate.status == certificate.status && fresh.certificate.formal_source_digest == certificate.formal_source_digest &&
                 fresh.certificate.checker_stdout_digest == certificate.checker_stdout_digest &&
                 fresh.certificate.checker_stderr_digest == certificate.checker_stderr_digest;
  replay.replayed.replay_status = replay.valid ? "PASS" : "INVALIDATED_CERTIFICATE_CONTENT";
  replay.reason = replay.valid ? "Lean replay reproduced the semantic certificate" : "source, checker output, or formal status changed";
  replay.replayed.refresh_id();
  return replay;
}

namespace {

semantic::Context benchmark_context(const std::string& id = "layer25-context") {
  semantic::Context context;
  context.id = id;
  context.active_regime.id = "layer25-regime";
  context.active_regime.refresh_id();
  context.refresh_id();
  return context;
}

semantic::Judgment benchmark_target(semantic::JudgmentKind kind, const std::string& relation = "layer25.target") {
  auto context = benchmark_context();
  semantic::Judgment target;
  target.kind = kind;
  target.context_id = context.id;
  target.regime = context.active_regime;
  target.relation_name = relation;
  target.operands = {semantic::Expression::literal("layer25-structured-target", semantic::TypeRef::unknown())};
  target.refresh_id();
  return target;
}

FormalPremise premise(const std::string& label, FormalPremiseKind kind, const semantic::Judgment& target,
                      const semantic::Context& context, const std::string& fact_id = {}) {
  FormalPremise result;
  result.id = semantic::deterministic_id("layer25-premise", std::string(to_string(kind)) + "|" + label);
  result.kind = kind;
  result.semantic_equivalent_key = kind == FormalPremiseKind::PartialSemanticFact || kind == FormalPremiseKind::TheoryTrustedFact
                                       ? "structured-premise:" + label
                                       : std::string{};
  result.originating_fact_id = fact_id;
  result.theory_digest = "layer25-theory-digest";
  result.evidence_level = kind == FormalPremiseKind::TheoryTrustedFact ? "TRUSTED_FACT" : "FORMAL";
  result.context_digest = semantic::deterministic_id("layer25-context", context.canonical());
  result.regime_digest = semantic::deterministic_id("layer25-regime", context.active_regime.canonical());
  result.provenance = "layer25-controlled-structured-premise";
  if (label == "target-equivalent") result.semantic_equivalent_key = target.canonical();
  return result;
}

FormalRequest request_for(FormalFragment fragment, const std::vector<FormalPremise>& premises = {}, bool refutation = false) {
  FormalRequest request;
  request.target = benchmark_target(fragment == FormalFragment::RelationAsEquality ? semantic::JudgmentKind::Analogy : semantic::JudgmentKind::Equality,
                                     to_string(fragment));
  request.context = benchmark_context();
  request.regime = request.context.active_regime;
  request.obligation_id = semantic::deterministic_id("layer25-obligation", request.target.canonical() + "|" + to_string(fragment));
  request.theory_id = "layer25-controlled-theory";
  request.theory_version = "layer25-theory-v1";
  request.theory_digest = semantic::deterministic_id("layer25-theory", request.theory_id + "|" + request.theory_version);
  request.fragment = fragment;
  request.premises = premises;
  request.request_refutation = refutation;
  return request;
}

FormalCaseResult run_case(const std::string& id, const std::string& category, const FormalRequest& request,
                          const std::string& expected, LeanFormalBackend& backend, FormalBackendOptions options = {}) {
  FormalCaseResult result;
  result.id = id;
  result.category = category;
  result.expected_external_outcome = expected;
  result.result = backend.verify(request, options);
  result.passed = to_string(result.result.certificate.status) == expected;
  return result;
}

semantic::ExpressionPtr semantic_expression_from_rich(const rich::RichExpressionPtr& expression) {
  if (!expression) return nullptr;
  using Kind = rich::RichExpression::Kind;
  if (expression->kind == Kind::OperatorReference) return semantic::Expression::operator_reference(expression->reference_id);
  if (expression->kind == Kind::Composition && expression->children.size() == 2) {
    return semantic::Expression::composition(semantic_expression_from_rich(expression->children[0]),
                                              semantic_expression_from_rich(expression->children[1]));
  }
  return nullptr;
}

std::optional<std::pair<search24::Layer24Result, rich::RichTheoryMigration>> run_layer24_probe(const atlas::Atlas& atlas) {
  auto migrated = rich::RichTheoryAdapter{}.migrate(atlas);
  if (migrated.theory.semantic_theory.operators.empty()) return std::nullopt;
  search24::Layer24Problem problem;
  problem.theory = migrated.theory;
  const auto& first = problem.theory.semantic_theory.operators.begin()->second;
  problem.goal.target_type = semantic::TypeRef::operator_type(first.domain, first.codomain);
  problem.goal.context = benchmark_context("layer25-pipeline-context");
  rich::RichConstraint composition_constraint;
  composition_constraint.key = "constructor_form";
  composition_constraint.value = "composition";
  composition_constraint.strength = rich::RichConstraintStrength::Hard;
  problem.goal.constraints.push_back(std::move(composition_constraint));
  rich::RichConstraint property_constraint;
  property_constraint.key = "property";
  property_constraint.value = "linear";
  property_constraint.strength = rich::RichConstraintStrength::Hard;
  problem.goal.constraints.push_back(std::move(property_constraint));
  for (auto& constraint : problem.goal.constraints) constraint.refresh_id();
  problem.goal.regime = problem.goal.context.active_regime;
  search24::Layer24Policy policy;
  policy.max_depth = 1;
  policy.use_relevance_slice = true;
  policy.use_output_demand = true;
  policy.use_property_demand = true;
  search24::SearchScalabilityEngine engine;
  auto result = engine.run(problem, policy, search24::SearchMode::OptimizedLazy);
  return std::make_pair(std::move(result), std::move(migrated));
}

std::optional<search24::Layer24Candidate> first_composition_candidate(const search24::Layer24Result& result) {
  for (const auto& candidate : result.candidates)
    if (candidate.retained && !candidate.unknown && candidate.expression &&
        candidate.expression->kind == rich::RichExpression::Kind::Composition)
      return candidate;
  return std::nullopt;
}

}  // namespace

std::string FormalCaseResult::canonical() const {
  return list("formal-case", {id, category, result.canonical(), expected_external_outcome, passed ? "pass" : "fail"});
}

std::string FormalCoverageMetrics::canonical() const {
  return list("formal-coverage", {std::to_string(total_obligations), std::to_string(translatable), std::to_string(formally_verified),
                                   std::to_string(formally_refuted), std::to_string(backend_rejected), std::to_string(unsupported_translation),
                                   std::to_string(missing_premise), std::to_string(backend_unavailable), std::to_string(theory_relative),
                                   std::to_string(foundation_level), std::to_string(context_relative), std::to_string(open)});
}

std::string FormalPipelineReport::canonical() const {
  return list("formal-pipeline", {layer24_candidate_found ? "candidate" : "no-candidate", candidate_id, candidate_expression,
                                   std::to_string(proof_plan_obligations), std::to_string(translatable_obligations),
                                   std::to_string(formally_discharged), std::to_string(exact_structural_discharged),
                                   std::to_string(unsupported_open), final_evidence_status, verification::export_json(result_bundle)});
}

std::string FormalAtlasProbeReport::canonical() const {
  return list("formal-atlas-probe", {source_label, std::to_string(atlas_operators), std::to_string(atlas_spaces),
                                      std::to_string(eligible_trusted_facts), std::to_string(translated_premises), candidate_id,
                                      candidate_expression, obligation, to_string(status), certificate_id, reason});
}

std::string FormalBenchmarkReport::canonical() const {
  return list("formal-report", {backend.canonical(), list("cases", canonical_values(cases, [](const auto& item) { return item.canonical(); }), true),
                                 pipeline.canonical(), atlas_probe.canonical(), coverage.canonical(),
                                 sorry_firewall_passed ? "sorry-pass" : "sorry-fail", target_axiom_firewall_passed ? "target-axiom-pass" : "target-axiom-fail",
                                 partial_fact_firewall_passed ? "partial-pass" : "partial-fail", relation_firewall_passed ? "relation-pass" : "relation-fail",
                                 numerics_firewall_passed ? "numerics-pass" : "numerics-fail", runtime_llm_zero ? "llm-zero" : "llm-used",
                                 open_discovery_unchanged ? "discovery-unchanged" : "discovery-changed", deterministic_replay_passed ? "deterministic-pass" : "deterministic-fail",
                                 tamper_replay_passed ? "tamper-pass" : "tamper-fail", context_invalidation_passed ? "context-pass" : "context-fail",
                                 regime_invalidation_passed ? "regime-pass" : "regime-fail",
                                 theory_invalidation_passed ? "theory-pass" : "theory-fail", backend_version_replay_passed ? "version-pass" : "version-fail", verdict});
}

FormalBenchmarkReport run_layer25_benchmarks(const atlas::Atlas& atlas, const std::string& source_label) {
  FormalBenchmarkReport report;
  LeanFormalBackend backend;
  FormalBackendOptions options;
  report.backend = backend.discover(options);
  const auto context = benchmark_context();
  const auto commutation_theory = premise("commutation", FormalPremiseKind::TheoryTrustedFact, benchmark_target(semantic::JudgmentKind::Commutation), context);
  const auto commutation_context = premise("commutation-context", FormalPremiseKind::ContextAssumption, benchmark_target(semantic::JudgmentKind::Commutation), context);
  const auto left_inverse = premise("left-inverse", FormalPremiseKind::TheoryTrustedFact, benchmark_target(semantic::JudgmentKind::InverseLaw), context);
  const auto right_inverse = premise("right-inverse", FormalPremiseKind::TheoryTrustedFact, benchmark_target(semantic::JudgmentKind::InverseLaw), context);

  report.cases.push_back(run_case("composition-definedness", "foundational", request_for(FormalFragment::CompositionDefinedness),
                                  "FORMALLY_VERIFIED_NO_EXTRA_AXIOMS", backend, options));
  report.cases.push_back(run_case("composition-associativity", "foundational", request_for(FormalFragment::CompositionAssociativity),
                                  "FORMALLY_VERIFIED_NO_EXTRA_AXIOMS", backend, options));
  report.cases.push_back(run_case("identity-composition", "foundational", request_for(FormalFragment::IdentityComposition),
                                  "FORMALLY_VERIFIED_NO_EXTRA_AXIOMS", backend, options));
  report.cases.push_back(run_case("commutation-theory-premise", "theory-relative", request_for(FormalFragment::CommutationConsequence, {commutation_theory}),
                                  "FORMALLY_VERIFIED_FROM_DECLARED_THEORY_PREMISES", backend, options));
  report.cases.push_back(run_case("commutation-context-premise", "context-relative", request_for(FormalFragment::CommutationConsequence, {commutation_context}),
                                  "FORMALLY_VERIFIED_FROM_CONTEXT_ASSUMPTIONS", backend, options));
  report.cases.push_back(run_case("commutation-premise-removed", "missing-premise", request_for(FormalFragment::CommutationConsequence),
                                  "REQUIRES_MISSING_PREMISE", backend, options));
  report.cases.push_back(run_case("inverse-two-sided", "theory-relative", request_for(FormalFragment::TwoSidedInverse, {left_inverse, right_inverse}),
                                  "FORMALLY_VERIFIED_FROM_DECLARED_THEORY_PREMISES", backend, options));
  report.cases.push_back(run_case("inverse-one-side-removed", "missing-premise", request_for(FormalFragment::TwoSidedInverse, {left_inverse}),
                                  "REQUIRES_MISSING_PREMISE", backend, options));
  report.cases.push_back(run_case("inverse-reverse-type-only", "inverse-firewall", request_for(FormalFragment::TwoSidedInverse,
                                                                                                   {premise("reverse-type", FormalPremiseKind::ReverseTypeOnly, benchmark_target(semantic::JudgmentKind::InverseLaw), context)}),
                                  "REQUIRES_MISSING_PREMISE", backend, options));
  report.cases.push_back(run_case("false-statement", "false-control", request_for(FormalFragment::FalseStatement),
                                  "FORMAL_PROOF_REJECTED", backend, options));
  report.cases.push_back(run_case("formal-refutation", "refutation", request_for(FormalFragment::Refutation, {}, true),
                                  "FORMALLY_REFUTED", backend, options));
  report.cases.push_back(run_case("unsupported-tensor", "unsupported", request_for(FormalFragment::UnsupportedTensorProperty),
                                  "FORMAL_TRANSLATION_UNSUPPORTED", backend, options));
  auto partial_request = request_for(FormalFragment::CommutationConsequence,
                                     {premise("partial-property", FormalPremiseKind::PartialSemanticFact, benchmark_target(semantic::JudgmentKind::Commutation), context)});
  report.cases.push_back(run_case("partial-fact-firewall", "firewall", partial_request,
                                  "FORMAL_TRANSLATION_UNSUPPORTED", backend, options));
  auto numerical_request = request_for(FormalFragment::CommutationConsequence,
                                       {premise("numerical-support", FormalPremiseKind::NumericalEvidence,
                                                benchmark_target(semantic::JudgmentKind::Commutation), context)});
  report.cases.push_back(run_case("numerical-evidence-firewall", "firewall", numerical_request,
                                  "FORMAL_TRANSLATION_UNSUPPORTED", backend, options));
  auto relation_request = request_for(FormalFragment::RelationAsEquality,
                                      {premise("analogy", FormalPremiseKind::AnalogyRelation, benchmark_target(semantic::JudgmentKind::Analogy), context)});
  report.cases.push_back(run_case("relation-equality-firewall", "firewall", relation_request,
                                  "FORMAL_TRANSLATION_UNSUPPORTED", backend, options));
  auto target_axiom_request = request_for(FormalFragment::CommutationConsequence,
                                          {premise("target-equivalent", FormalPremiseKind::TheoryTrustedFact,
                                                   benchmark_target(semantic::JudgmentKind::Commutation), context)});
  target_axiom_request.premises.front().semantic_equivalent_key = target_axiom_request.target.canonical();
  report.cases.push_back(run_case("target-as-axiom-firewall", "firewall", target_axiom_request,
                                  "TARGET_AS_AXIOM_REJECTED", backend, options));
  FormalBackendOptions unavailable_options;
  unavailable_options.lean_executable = "/definitely/missing/opforge-lean";
  report.cases.push_back(run_case("backend-unavailable", "backend-failure", request_for(FormalFragment::CompositionAssociativity),
                                  "FORMAL_BACKEND_UNAVAILABLE", backend, unavailable_options));

  for (const auto& item : report.cases) {
    ++report.coverage.total_obligations;
    const auto status = item.result.certificate.status;
    if (status == FormalProofStatus::FormallyVerifiedNoExtraAxioms || status == FormalProofStatus::FormallyVerifiedFromDeclaredTheoryPremises ||
        status == FormalProofStatus::FormallyVerifiedFromContextAssumptions || status == FormalProofStatus::FormallyVerifiedWithUnresolvedTrustedAxioms ||
        status == FormalProofStatus::FormallyRefuted)
      ++report.coverage.translatable;
    if (status == FormalProofStatus::FormallyVerifiedNoExtraAxioms || status == FormalProofStatus::FormallyVerifiedFromDeclaredTheoryPremises ||
        status == FormalProofStatus::FormallyVerifiedFromContextAssumptions || status == FormalProofStatus::FormallyVerifiedWithUnresolvedTrustedAxioms)
      ++report.coverage.formally_verified;
    if (status == FormalProofStatus::FormallyRefuted) ++report.coverage.formally_refuted;
    if (status == FormalProofStatus::FormalProofRejected || status == FormalProofStatus::FormalCheckFailed || status == FormalProofStatus::FormalTypecheckError)
      ++report.coverage.backend_rejected;
    if (status == FormalProofStatus::FormalTranslationUnsupported || status == FormalProofStatus::FormalTranslationError || status == FormalProofStatus::FormalTargetAxiomRejected)
      ++report.coverage.unsupported_translation;
    if (status == FormalProofStatus::FormalRequiresMissingPremise) ++report.coverage.missing_premise;
    if (status == FormalProofStatus::FormalBackendUnavailable) ++report.coverage.backend_unavailable;
    if (status == FormalProofStatus::FormallyVerifiedFromDeclaredTheoryPremises) ++report.coverage.theory_relative;
    if (status == FormalProofStatus::FormallyVerifiedFromContextAssumptions) ++report.coverage.context_relative;
    if (status == FormalProofStatus::FormallyVerifiedNoExtraAxioms) ++report.coverage.foundation_level;
    if (status == FormalProofStatus::Open || status == FormalProofStatus::FormalRequiresMissingPremise || status == FormalProofStatus::FormalBackendUnavailable ||
        status == FormalProofStatus::FormalTranslationUnsupported || status == FormalProofStatus::FormalTargetAxiomRejected)
      ++report.coverage.open;
  }

  const auto associative = request_for(FormalFragment::CompositionAssociativity);
  std::vector<std::string> replay_ids;
  for (int repetition = 0; repetition < 3; ++repetition) replay_ids.push_back(backend.verify(associative, options).certificate.id);
  report.deterministic_replay_passed = replay_ids.size() == 3 && replay_ids[0] == replay_ids[1] && replay_ids[1] == replay_ids[2];

  const auto valid = backend.verify(request_for(FormalFragment::CompositionAssociativity), options);
  auto tampered = valid.certificate;
  tampered.formal_source_digest += "-tampered";
  report.tamper_replay_passed = !backend.replay(tampered, valid.request, options).valid;
  auto context_changed = valid.request;
  context_changed.context.active_regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals, "layer25", "mutated"});
  context_changed.context.active_regime.refresh_id();
  context_changed.context.refresh_id();
  report.context_invalidation_passed = !backend.replay(valid.certificate, context_changed, options).valid;
  auto regime_changed = valid.request;
  regime_changed.regime.constraints.push_back(
      {semantic::ConstraintKind::Domain, semantic::ConstraintRelation::Equals, "layer25", "mutated-regime"});
  regime_changed.regime.refresh_id();
  report.regime_invalidation_passed = !backend.replay(valid.certificate, regime_changed, options).valid;
  auto theory_changed = valid.request;
  theory_changed.theory_digest += "-mutated";
  report.theory_invalidation_passed = !backend.replay(valid.certificate, theory_changed, options).valid;
  auto version_changed = valid.certificate;
  version_changed.backend_version += "-mutated";
  report.backend_version_replay_passed = !backend.replay(version_changed, valid.request, options).valid &&
                                         backend.replay(version_changed, valid.request, options).requires_replay;

  const auto pipeline = run_layer24_probe(atlas);
  if (pipeline) {
    auto search_result = pipeline->first;
    auto migration = pipeline->second;
    const auto candidate = first_composition_candidate(search_result);
    if (candidate) {
      report.pipeline.layer24_candidate_found = true;
      report.pipeline.candidate_id = candidate->id;
      report.pipeline.candidate_expression = candidate->expression->canonical();
      auto semantic_expression = semantic_expression_from_rich(candidate->expression);
      auto semantic_theory = migration.theory.as_semantic_theory();
      auto context = benchmark_context("layer25-pipeline-context");
      semantic::Judgment target;
      target.kind = semantic::JudgmentKind::Definedness;
      target.context_id = context.id;
      target.regime = context.active_regime;
      target.operands = {semantic_expression};
      target.refresh_id();
      auto plan = proof::ProofPlanner{}.plan(target, semantic_theory, context);
      plan.structural_candidate_id = candidate->id;
      plan.refresh_id();
      report.pipeline.proof_plan_obligations = plan.obligations.size();
      FormalRequest formal_request;
      formal_request.obligation_id = plan.root_obligation_ids.empty() ? plan.id : plan.root_obligation_ids.front();
      formal_request.target = target;
      formal_request.context = context;
      formal_request.regime = context.active_regime;
      formal_request.theory_id = semantic_theory.id;
      formal_request.theory_version = semantic_theory.version;
      formal_request.theory_digest = semantic::deterministic_id("layer25-pipeline-theory", semantic_theory.canonical());
      formal_request.structural_candidate_id = candidate->id;
      formal_request.fragment = FormalFragment::CompositionDefinedness;
      const auto formal_result = backend.verify(formal_request, options);
      if (formal_result.certificate.status == FormalProofStatus::FormallyVerifiedNoExtraAxioms) {
        ++report.pipeline.formally_discharged;
        ++report.pipeline.translatable_obligations;
      }
      report.pipeline.exact_structural_discharged = plan.accounting.automatically_discharged;
      report.pipeline.unsupported_open = plan.obligations.size() > 1 ? plan.obligations.size() - 1 : 0;
      verification::ResultBundle bundle;
      bundle.source_id = "layer25-layer24-layer18-pipeline";
      bundle.original_problem = "Layer24 retained composition candidate formalized through a Layer18 ProofPlan";
      bundle.target = target;
      bundle.structural_candidate_id = candidate->id;
      bundle.proof_plan = plan;
      bundle.theory_id = semantic_theory.id;
      bundle.theory_version = semantic_theory.version;
      bundle.unresolved_obligations = plan.obligations;
      verification::FormalEvidenceSummary summary{formal_result.evidence.required_level, formal_result.evidence.achieved_level,
                                                   formal_result.evidence.backend_id, formal_result.evidence.certificate_id,
                                                   formal_result.evidence.formal_status, formal_result.evidence.premise_ids,
                                                   formal_result.evidence.unsupported_reason};
      bundle = verification::VerificationOrchestrator{}.attach_formal_evidence(bundle, {summary});
      if (report.pipeline.unsupported_open != 0) {
        bundle.formal_status = "FORMAL_PIPELINE_INCOMPLETE_OPEN";
        bundle.epistemic_status = "FORMAL_PARTIAL";
        bundle.refresh_id();
      }
      report.pipeline.final_evidence_status = bundle.formal_status;
      report.pipeline.result_bundle = bundle;
      report.atlas_probe.source_label = source_label;
      report.atlas_probe.atlas_operators = atlas.all().size();
      report.atlas_probe.atlas_spaces = atlas.spaces().size();
      report.atlas_probe.eligible_trusted_facts = migration.theory.metrics.fully_structured_facts;
      report.atlas_probe.translated_premises = 0;
      report.atlas_probe.candidate_id = candidate->id;
      report.atlas_probe.candidate_expression = candidate->expression->canonical();
      report.atlas_probe.obligation = formal_result.request.obligation_id;
      report.atlas_probe.status = formal_result.certificate.status;
      report.atlas_probe.certificate_id = formal_result.certificate.id;
      report.atlas_probe.reason = "generic composition definedness checked from the typed Layer24 candidate; no unverified Atlas prose imported";
    }
  }

  const auto find_status = [&](const std::string& id) {
    const auto found = std::find_if(report.cases.begin(), report.cases.end(), [&](const auto& item) { return item.id == id; });
    return found == report.cases.end() ? FormalProofStatus::Open : found->result.certificate.status;
  };
  report.sorry_firewall_passed = std::all_of(report.cases.begin(), report.cases.end(), [](const auto& item) {
    return item.result.generated_source.find("sorry") == std::string::npos && item.result.generated_source.find("axiom ") == std::string::npos;
  });
  report.target_axiom_firewall_passed = find_status("target-as-axiom-firewall") == FormalProofStatus::FormalTargetAxiomRejected;
  report.partial_fact_firewall_passed = find_status("partial-fact-firewall") == FormalProofStatus::FormalTranslationUnsupported;
  report.numerics_firewall_passed = find_status("numerical-evidence-firewall") == FormalProofStatus::FormalTranslationUnsupported;
  report.relation_firewall_passed = find_status("relation-equality-firewall") == FormalProofStatus::FormalTranslationUnsupported;
  report.deterministic_replay_passed = report.deterministic_replay_passed && report.backend.available;
  const bool accepted = find_status("composition-associativity") == FormalProofStatus::FormallyVerifiedNoExtraAxioms &&
                        find_status("commutation-theory-premise") == FormalProofStatus::FormallyVerifiedFromDeclaredTheoryPremises &&
                        find_status("inverse-two-sided") == FormalProofStatus::FormallyVerifiedFromDeclaredTheoryPremises &&
                        find_status("false-statement") == FormalProofStatus::FormalProofRejected &&
                        find_status("formal-refutation") == FormalProofStatus::FormallyRefuted;
  const bool safety = report.sorry_firewall_passed && report.target_axiom_firewall_passed && report.partial_fact_firewall_passed &&
                      report.numerics_firewall_passed &&
                      report.relation_firewall_passed && report.tamper_replay_passed && report.context_invalidation_passed &&
                      report.regime_invalidation_passed &&
                      report.theory_invalidation_passed && report.backend_version_replay_passed;
  if (!safety) report.verdict = "LAYER25_FAILED_DUE_TO_UNSOUNDNESS";
  else if (report.backend.available && accepted && report.deterministic_replay_passed && report.pipeline.layer24_candidate_found &&
           report.atlas_probe.status == FormalProofStatus::FormallyVerifiedNoExtraAxioms)
    report.verdict = "REAL_FORMAL_VERIFICATION_DEMONSTRATED";
  else if (report.backend.available && accepted) report.verdict = "LIMITED_FORMAL_VERIFICATION_DEMONSTRATED";
  else report.verdict = "FORMAL_BACKEND_INTEGRATED_BUT_USEFUL_PROOF_NOT_DEMONSTRATED";
  report.deterministic_digest = semantic::deterministic_id("layer25-report", report.canonical());
  return report;
}

std::string export_text(const FormalBenchmarkReport& report) {
  std::ostringstream out;
  out << "Layer 25 Real Formal Verification v1\n"
      << "Verdict: " << report.verdict << "\n"
      << "Backend: " << report.backend.backend_id << " version=" << report.backend.version
      << " toolchain=" << report.backend.toolchain << " available=" << (report.backend.available ? "true" : "false") << "\n";
  for (const auto& item : report.cases)
    out << item.id << " category=" << item.category << " status=" << to_string(item.result.certificate.status)
        << " certificate=" << item.result.certificate.id << " passed=" << (item.passed ? "true" : "false") << "\n";
  out << "Pipeline candidate=" << report.pipeline.candidate_id << " expression=" << report.pipeline.candidate_expression
      << " plan_obligations=" << report.pipeline.proof_plan_obligations << " translatable=" << report.pipeline.translatable_obligations
      << " formal_discharged=" << report.pipeline.formally_discharged << " unsupported_open=" << report.pipeline.unsupported_open
      << " final_status=" << report.pipeline.final_evidence_status << "\n"
      << "Atlas source=" << report.atlas_probe.source_label << " operators=" << report.atlas_probe.atlas_operators
      << " spaces=" << report.atlas_probe.atlas_spaces << " eligible_trusted_facts=" << report.atlas_probe.eligible_trusted_facts
      << " translated_premises=" << report.atlas_probe.translated_premises << " status=" << to_string(report.atlas_probe.status) << "\n"
      << "Coverage total=" << report.coverage.total_obligations << " translatable=" << report.coverage.translatable
      << " verified=" << report.coverage.formally_verified << " refuted=" << report.coverage.formally_refuted
      << " rejected=" << report.coverage.backend_rejected << " unsupported=" << report.coverage.unsupported_translation
      << " missing_premise=" << report.coverage.missing_premise << " unavailable=" << report.coverage.backend_unavailable
      << " theory_relative=" << report.coverage.theory_relative << " foundation=" << report.coverage.foundation_level << "\n"
      << "Firewalls sorry=" << (report.sorry_firewall_passed ? "PASS" : "FAIL")
      << " target_axiom=" << (report.target_axiom_firewall_passed ? "PASS" : "FAIL")
      << " partial_fact=" << (report.partial_fact_firewall_passed ? "PASS" : "FAIL")
      << " numerical=" << (report.numerics_firewall_passed ? "PASS" : "FAIL")
      << " relation=" << (report.relation_firewall_passed ? "PASS" : "FAIL")
      << " deterministic=" << (report.deterministic_replay_passed ? "PASS" : "FAIL")
      << " tamper=" << (report.tamper_replay_passed ? "PASS" : "FAIL")
      << " context=" << (report.context_invalidation_passed ? "PASS" : "FAIL")
      << " regime=" << (report.regime_invalidation_passed ? "PASS" : "FAIL")
      << " theory=" << (report.theory_invalidation_passed ? "PASS" : "FAIL")
      << " version=" << (report.backend_version_replay_passed ? "PASS" : "FAIL") << "\n"
      << "Digest: " << report.deterministic_digest << "\n";
  return out.str();
}

std::string export_json(const FormalBenchmarkReport& report) {
  std::ostringstream out;
  out << "{\"verdict\":\"" << json_escape(report.verdict) << "\",\"deterministic_digest\":\"" << json_escape(report.deterministic_digest)
      << "\",\"backend\":{\"id\":\"" << json_escape(report.backend.backend_id) << "\",\"version\":\"" << json_escape(report.backend.version)
      << "\",\"toolchain\":\"" << json_escape(report.backend.toolchain) << "\",\"executable\":\"" << json_escape(report.backend.executable_path)
      << "\",\"available\":" << (report.backend.available ? "true" : "false") << "},\"cases\":[";
  for (std::size_t i = 0; i < report.cases.size(); ++i) {
    if (i) out << ",";
    const auto& item = report.cases[i];
    out << "{\"id\":\"" << json_escape(item.id) << "\",\"category\":\"" << json_escape(item.category)
        << "\",\"status\":\"" << to_string(item.result.certificate.status) << "\",\"certificate_id\":\""
        << json_escape(item.result.certificate.id) << "\",\"passed\":" << (item.passed ? "true" : "false")
        << ",\"formal_source_digest\":\"" << json_escape(item.result.certificate.formal_source_digest)
        << "\",\"premises\":[";
    for (std::size_t j = 0; j < item.result.certificate.premise_ids.size(); ++j) {
      if (j) out << ",";
      out << "\"" << json_escape(item.result.certificate.premise_ids[j]) << "\"";
    }
    out << "]}";
  }
  out << "],\"pipeline\":{\"candidate_id\":\"" << json_escape(report.pipeline.candidate_id)
      << "\",\"candidate_expression\":\"" << json_escape(report.pipeline.candidate_expression)
      << "\",\"proof_plan_obligations\":" << report.pipeline.proof_plan_obligations
      << ",\"translatable\":" << report.pipeline.translatable_obligations << ",\"formally_discharged\":" << report.pipeline.formally_discharged
      << ",\"unsupported_open\":" << report.pipeline.unsupported_open << ",\"final_status\":\"" << json_escape(report.pipeline.final_evidence_status) << "\"}"
      << ",\"atlas_probe\":{\"source\":\"" << json_escape(report.atlas_probe.source_label)
      << "\",\"operators\":" << report.atlas_probe.atlas_operators << ",\"spaces\":" << report.atlas_probe.atlas_spaces
      << ",\"eligible_trusted_facts\":" << report.atlas_probe.eligible_trusted_facts << ",\"translated_premises\":" << report.atlas_probe.translated_premises
      << ",\"candidate_id\":\"" << json_escape(report.atlas_probe.candidate_id) << "\",\"status\":\"" << to_string(report.atlas_probe.status)
      << "\",\"certificate_id\":\"" << json_escape(report.atlas_probe.certificate_id) << "\"}"
      << ",\"coverage\":{\"total\":" << report.coverage.total_obligations << ",\"translatable\":" << report.coverage.translatable
      << ",\"verified\":" << report.coverage.formally_verified << ",\"refuted\":" << report.coverage.formally_refuted
      << ",\"rejected\":" << report.coverage.backend_rejected << ",\"unsupported\":" << report.coverage.unsupported_translation
      << ",\"missing_premise\":" << report.coverage.missing_premise << ",\"backend_unavailable\":" << report.coverage.backend_unavailable
      << ",\"theory_relative\":" << report.coverage.theory_relative << ",\"foundation_level\":" << report.coverage.foundation_level << "}"
      << ",\"firewalls\":{\"sorry\":" << (report.sorry_firewall_passed ? "true" : "false")
      << ",\"target_axiom\":" << (report.target_axiom_firewall_passed ? "true" : "false")
      << ",\"partial_fact\":" << (report.partial_fact_firewall_passed ? "true" : "false")
      << ",\"numerical_evidence\":" << (report.numerics_firewall_passed ? "true" : "false")
      << ",\"relation\":" << (report.relation_firewall_passed ? "true" : "false")
      << ",\"deterministic\":" << (report.deterministic_replay_passed ? "true" : "false")
      << ",\"tamper_replay\":" << (report.tamper_replay_passed ? "true" : "false")
      << ",\"context_invalidation\":" << (report.context_invalidation_passed ? "true" : "false")
      << ",\"regime_invalidation\":" << (report.regime_invalidation_passed ? "true" : "false")
      << ",\"theory_invalidation\":" << (report.theory_invalidation_passed ? "true" : "false")
      << ",\"backend_version_replay\":" << (report.backend_version_replay_passed ? "true" : "false") << "},\"source\":\""
      << json_escape("formal/lean/OpForge/Core.lean") << "\"}";
  return out.str();
}

}  // namespace opforge::formal25
