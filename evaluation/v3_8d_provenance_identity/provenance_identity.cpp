#include "provenance_identity.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <filesystem>
#include <sstream>

#ifndef OPFORGE_V38D_FROZEN_SOURCE_COMMIT
#error "V3.8D provenance source identity must be configured by CMake"
#endif

namespace opforge::evaluation::v38d_provenance {
namespace {

std::string fail(std::string* error, const std::string& detail) {
  if (error) *error = detail;
  return detail;
}

std::string shell_quote(const std::string& value) {
  std::string result{"'"};
  for (const auto character : value) {
    if (character == '\'') result += "'\\''";
    else result += character;
  }
  result += "'";
  return result;
}

}  // namespace

const FrozenSourceIdentity& authoritative_frozen_source_identity() {
  static const FrozenSourceIdentity value{
      OPFORGE_V38D_FROZEN_SOURCE_COMMIT,
      OPFORGE_V38D_FROZEN_SOURCE_TREE,
      OPFORGE_V38D_PRODUCTION_PATHS_SHA256,
      OPFORGE_V38D_EVALUATOR_PATHS_SHA256,
      OPFORGE_V38D_FIXTURE_SOURCE_SHA256};
  return value;
}

bool is_hex_digest(const std::string& value, std::size_t length) {
  return value.size() == length && std::all_of(value.begin(), value.end(),
      [](unsigned char character) {
        return (character >= '0' && character <= '9') ||
            (character >= 'a' && character <= 'f') ||
            (character >= 'A' && character <= 'F');
      });
}

bool validate_authoritative_frozen_source_identity(
    const FrozenSourceIdentity& value, std::string* error) {
  if (!is_hex_digest(value.source_commit, 40) ||
      !is_hex_digest(value.source_tree, 40) ||
      !is_hex_digest(value.production_paths_sha256, 64) ||
      !is_hex_digest(value.evaluator_paths_sha256, 64) ||
      !is_hex_digest(value.fixture_source_sha256, 64)) {
    fail(error, "frozen provenance identity has malformed digest fields");
    return false;
  }
  if (value != authoritative_frozen_source_identity()) {
    fail(error, "declared provenance identity does not match the source bound into this binary");
    return false;
  }
  return true;
}

bool sha256_file(const std::string& path, std::string& digest, std::string* error) {
  std::error_code filesystem_error;
  const auto resolved = std::filesystem::weakly_canonical(path, filesystem_error);
  if (filesystem_error || !std::filesystem::is_regular_file(resolved, filesystem_error)) {
    fail(error, "cannot resolve regular file for SHA-256: " + path);
    return false;
  }
  const auto command = "LC_ALL=C shasum -a 256 " + shell_quote(resolved.string());
  FILE* pipe = ::popen(command.c_str(), "r");
  if (!pipe) {
    fail(error, "cannot execute SHA-256 utility");
    return false;
  }
  std::array<char, 256> buffer{};
  std::string output;
  while (std::fgets(buffer.data(), static_cast<int>(buffer.size()), pipe)) output += buffer.data();
  const int status = ::pclose(pipe);
  std::istringstream input(output);
  input >> digest;
  if (status != 0 || !is_hex_digest(digest, 64)) {
    fail(error, "SHA-256 utility did not return a digest");
    return false;
  }
  return true;
}

}  // namespace opforge::evaluation::v38d_provenance
