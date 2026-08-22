// Layer 25 Lean backend discovery, execution, and replay.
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

LeanSourceCheckResult LeanFormalBackend::check_source(const std::string& source, const std::string& theorem_name,
                                                      FormalBackendOptions options) const {
  LeanSourceCheckResult result;
  result.backend = discover(options);
  result.source_digest = semantic::deterministic_id("lean-source", source);
  result.generated_file_digest = semantic::deterministic_id("lean-generated-file", source);
  if (!result.backend.available) {
    result.backend_exit_classification = "BACKEND_UNAVAILABLE";
    result.checker_stderr = result.backend.availability_reason;
    return result;
  }
  const auto root = project_root(options);
  const auto generated_directory = root / "OpForge" / "Generated";
  std::error_code directory_error;
  std::filesystem::create_directories(generated_directory, directory_error);
  const auto source_path = generated_directory / ("v24_" + safe_identifier(theorem_name) + ".lean");
  {
    std::ofstream output(source_path);
    if (!output) {
      result.backend_exit_classification = "GENERATED_SOURCE_WRITE_FAILED";
      result.checker_stderr = "cannot write generated Lean source";
      return result;
    }
    output << source;
  }
  const auto core_source = root / "OpForge" / "Core.lean";
  const auto core_object = root / "OpForge" / "Core.olean";
  const auto core_process = run_process(result.backend.executable_path,
                                        {"-q", "-R", root.string(), "-o", core_object.string(), core_source.string()},
                                        root.string());
  if (!core_process.launched || core_process.exit_code != 0) {
    result.backend_exit_classification = "CORE_LIBRARY_COMPILE_FAILED";
    result.checker_stdout = core_process.stdout_text;
    result.checker_stderr = process_error(core_process);
    result.exit_code = core_process.exit_code;
    return result;
  }
  const auto process = run_process(result.backend.executable_path, {"-q", "-R", root.string(), source_path.string()}, root.string());
  result.launched = process.launched;
  result.exit_code = process.exit_code;
  result.checker_stdout = process.stdout_text;
  result.checker_stderr = process.stderr_text;
  result.backend_exit_classification = process.launched ? (process.exit_code == 0 ? "KERNEL_ACCEPTED" : "KERNEL_REJECTED")
                                                         : "BACKEND_EXECUTION_FAILED";
  if (process.exit_code == 0) {
    std::istringstream lines(result.checker_stdout);
    std::string line;
    while (std::getline(lines, line)) {
      if (line.find("axiom") != std::string::npos || line.find("axioms") != std::string::npos)
        result.axiom_audit.push_back(line);
    }
  }
  return result;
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
