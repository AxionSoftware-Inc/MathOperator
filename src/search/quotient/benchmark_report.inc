std::string export_text(const QuotientSearchResult& result) {
  std::ostringstream out;
  out << "Termination: " << to_string(result.termination) << "\n"
      << "Termination reason: " << result.termination_reason << "\n"
      << "Raw constructions: " << result.metrics.raw_constructions << "\n"
      << "Type valid/invalid/unknown: " << result.metrics.type_valid << "/" << result.metrics.type_invalid << "/"
      << result.metrics.type_unknown << "\n"
      << "Regime compatible/incompatible/unknown: " << result.metrics.regime_compatible << "/"
      << result.metrics.regime_incompatible << "/" << result.metrics.regime_unknown << "\n"
      << "Lossless reductions: " << result.metrics.lossless_reductions << "\n"
      << "Lossy reductions: " << result.metrics.lossy_reductions << "\n"
      << "Unresolved candidates: " << result.metrics.unresolved_candidates << "\n"
      << "Retained classes: " << result.metrics.retained_classes << "\n"
      << "Peak retained frontier: " << result.metrics.peak_retained_frontier << "\n"
      << "Runtime ms: " << std::fixed << std::setprecision(3) << result.metrics.runtime_ms << "\n"
      << "Ledger digest: " << result.ledger.record_digest << "\n";
  for (const auto& [reason, count] : result.ledger.counts)
    out << "Ledger[" << to_string(reason) << "]: " << count << "\n";
  const auto preview = std::min<std::size_t>(result.classes.size(), 16);
  for (std::size_t index = 0; index < preview; ++index) {
    const auto& equivalence_class = result.classes[index];
    out << "Class " << equivalence_class.id << " members=" << equivalence_class.member_count
        << " type=" << semantic::to_string(equivalence_class.type_status) << " representative="
        << equivalence_class.representative.id << "\n";
  }
  if (result.classes.size() > preview) out << "Class preview omitted=" << (result.classes.size() - preview) << "\n";
  return out.str();
}
std::string export_json(const QuotientSearchResult& result) {
  std::ostringstream out;
  out << "{\"termination\":\"" << to_string(result.termination) << "\",\"termination_reason\":\""
      << json_escape(result.termination_reason) << "\",\"raw_constructions\":" << result.metrics.raw_constructions
      << ",\"type_valid\":" << result.metrics.type_valid << ",\"type_invalid\":" << result.metrics.type_invalid
      << ",\"type_unknown\":" << result.metrics.type_unknown << ",\"lossless_reductions\":"
      << result.metrics.lossless_reductions << ",\"lossy_reductions\":" << result.metrics.lossy_reductions
      << ",\"unresolved_candidates\":" << result.metrics.unresolved_candidates << ",\"retained_classes\":"
      << result.metrics.retained_classes << ",\"peak_retained_frontier\":" << result.metrics.peak_retained_frontier
      << ",\"ledger_digest\":\"" << json_escape(result.ledger.record_digest) << "\",\"ledger_counts\":{";
  bool first = true;
  for (const auto& [reason, count] : result.ledger.counts) {
    if (!first) out << ',';
    first = false;
    out << "\"" << to_string(reason) << "\":" << count;
  }
  out << "},\"classes\":[";
  for (std::size_t index = 0; index < result.classes.size(); ++index) {
    if (index) out << ',';
    const auto& equivalence_class = result.classes[index];
    out << "{\"id\":\"" << json_escape(equivalence_class.id) << "\",\"structural_key\":\""
        << json_escape(equivalence_class.structural_key) << "\",\"member_count\":"
        << equivalence_class.member_count << ",\"member_digest\":\""
        << json_escape(equivalence_class.member_digest) << "\"}";
  }
  out << "]}";
  return out.str();
}

std::string export_text(const Layer16BenchmarkReport& report) {
  std::ostringstream out;
  out << "Finite exhaustive benchmark:\n" << export_text(report.finite.exhaustive)
      << "Finite budget benchmark:\n" << export_text(report.finite.budgeted)
      << "Synthetic raw constructions: " << report.synthetic.requested_raw_constructions << "\n"
      << export_text(report.synthetic.result);
  for (const auto& run : report.scaling)
    out << "Atlas quotient scaling operators=" << run.operators << "\n" << export_text(run.result);
  return out.str();
}

std::string export_json(const Layer16BenchmarkReport& report) {
  const auto summary_json = [](const QuotientSearchResult& result) {
    std::ostringstream summary;
    summary << "{\"termination\":\"" << to_string(result.termination)
            << "\",\"raw_constructions\":" << result.metrics.raw_constructions
            << ",\"type_valid\":" << result.metrics.type_valid
            << ",\"type_invalid\":" << result.metrics.type_invalid
            << ",\"type_unknown\":" << result.metrics.type_unknown
            << ",\"lossless_reductions\":" << result.metrics.lossless_reductions
            << ",\"lossy_reductions\":" << result.metrics.lossy_reductions
            << ",\"unresolved_candidates\":" << result.metrics.unresolved_candidates
            << ",\"retained_classes\":" << result.metrics.retained_classes
            << ",\"peak_retained_frontier\":" << result.metrics.peak_retained_frontier
            << ",\"ledger_digest\":\"" << json_escape(result.ledger.record_digest) << "\",\"ledger_counts\":{";
    bool first = true;
    for (const auto& [reason, count] : result.ledger.counts) {
      if (!first) summary << ',';
      first = false;
      summary << "\"" << to_string(reason) << "\":" << count;
    }
    summary << "}}";
    return summary.str();
  };
  std::ostringstream out;
  out << "{\"finite_exhaustive\":" << export_json(report.finite.exhaustive)
      << ",\"finite_budgeted\":" << export_json(report.finite.budgeted)
      << ",\"synthetic_raw_constructions\":" << report.synthetic.requested_raw_constructions
      << ",\"synthetic\":" << summary_json(report.synthetic.result) << ",\"scaling\":[";
  for (std::size_t index = 0; index < report.scaling.size(); ++index) {
    if (index) out << ',';
    out << "{\"operators\":" << report.scaling[index].operators << ",\"result\":"
        << summary_json(report.scaling[index].result) << "}";
  }
  out << "]}";
  return out.str();
}
