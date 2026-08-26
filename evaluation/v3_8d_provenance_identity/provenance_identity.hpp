#pragma once

#include <string>

namespace opforge::evaluation::v38d_provenance {

// This is the source identity embedded in every V3.8D release-capable
// evaluator binary at configure/build time.  The SHA-256 values are
// fingerprints of the committed path sets, not manually copied release
// constants: production is include/ + src/, evaluator is the canonical
// release/projection/hardening/Attempt-14 path set, and fixture is the
// frozen Attempt-14 manifest content.
struct FrozenSourceIdentity {
  std::string source_commit;
  std::string source_tree;
  std::string production_paths_sha256;
  std::string evaluator_paths_sha256;
  std::string fixture_source_sha256;
  bool operator==(const FrozenSourceIdentity&) const = default;
};

const FrozenSourceIdentity& authoritative_frozen_source_identity();

bool is_hex_digest(const std::string& value, std::size_t length);
bool validate_authoritative_frozen_source_identity(
    const FrozenSourceIdentity& value, std::string* error = nullptr);

// Used only for A1/A2 and binary binding.  The caller's path is shell-quoted
// before invoking the platform SHA-256 utility.
bool sha256_file(const std::string& path, std::string& digest,
                 std::string* error = nullptr);

}  // namespace opforge::evaluation::v38d_provenance
