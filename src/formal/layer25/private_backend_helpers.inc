// Layer 25 private process, translation, and premise helpers.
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
