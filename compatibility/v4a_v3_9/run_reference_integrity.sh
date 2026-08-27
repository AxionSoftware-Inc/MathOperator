#!/bin/sh
set -eu

usage() {
  echo "usage: $0 --repository PATH --reference REF --commit HASH --original-reference REF --original-commit HASH --common-ancestor HASH --output PATH" >&2
  exit 2
}

repository=
reference=
expected_commit=
original_reference=
expected_original_commit=
expected_common_ancestor=
output=
while [ "$#" -gt 0 ]; do
  case "$1" in
    --repository|--reference|--commit|--original-reference|--original-commit|--common-ancestor|--output)
      [ "$#" -ge 2 ] || usage
      case "$1" in
        --repository) repository=$2 ;;
        --reference) reference=$2 ;;
        --commit) expected_commit=$2 ;;
        --original-reference) original_reference=$2 ;;
        --original-commit) expected_original_commit=$2 ;;
        --common-ancestor) expected_common_ancestor=$2 ;;
        --output) output=$2 ;;
      esac
      shift 2
      ;;
    *)
      usage
      ;;
  esac
done

[ -n "$repository" ] && [ -n "$reference" ] && [ -n "$expected_commit" ] &&
  [ -n "$original_reference" ] && [ -n "$expected_original_commit" ] &&
  [ -n "$expected_common_ancestor" ] && [ -n "$output" ] || usage

actual_commit=$(git -C "$repository" rev-parse --verify "$reference^{commit}")
[ "$actual_commit" = "$expected_commit" ] || {
  echo "hardened reference mismatch: $actual_commit" >&2
  exit 1
}

actual_original_commit=$(git -C "$repository" rev-parse --verify \
  "$original_reference^{commit}")
[ "$actual_original_commit" = "$expected_original_commit" ] || {
  echo "original V3.9 reference mismatch: $actual_original_commit" >&2
  exit 1
}

current_head=$(git -C "$repository" rev-parse --verify HEAD)
actual_common_ancestor=$(git -C "$repository" merge-base HEAD "$reference")
[ "$actual_common_ancestor" = "$expected_common_ancestor" ] || {
  echo "V4/frozen common ancestor mismatch: $actual_common_ancestor" >&2
  exit 1
}

git -C "$repository" merge-base --is-ancestor "$expected_common_ancestor" HEAD

for frozen_path in \
  src/v3_9/algebra.cpp \
  src/v3_9/model.cpp \
  include/opforge/v3_9/algebra.hpp \
  external/opforge_v3_9_hardening/x01_x12_evaluator.cpp; do
  git -C "$repository" cat-file -e "$actual_commit:$frozen_path"
done

if ! git -C "$repository" diff --quiet "$expected_common_ancestor..HEAD" -- \
  CMakeLists.txt src include evaluation tests; then
  echo "protected V3 path drift detected from the V4 branch base" >&2
  exit 1
fi

mkdir -p "$(dirname "$output")"
{
  echo "reference=$reference"
  echo "reference_commit=$actual_commit"
  echo "original_reference=$original_reference"
  echo "original_reference_commit=$actual_original_commit"
  echo "v4_head=$current_head"
  echo "common_ancestor=$actual_common_ancestor"
  echo "protected_v3_path_drift=NONE"
  echo "frozen_tree_required_paths=PRESENT"
  echo "overall=PASS"
} > "$output"
