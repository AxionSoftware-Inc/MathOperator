#!/bin/sh

set -eu

repository=""
reference="math-core-v3.9.0-hardened"
expected_commit="4a737709000afa279ed582726ab928a19599c5df"
output=""
classification_output=""

while [ "$#" -gt 0 ]; do
  case "$1" in
    --repository)
      repository=$2
      shift 2
      ;;
    --reference)
      reference=$2
      shift 2
      ;;
    --commit)
      expected_commit=$2
      shift 2
      ;;
    --output)
      output=$2
      shift 2
      ;;
    --classification-output)
      classification_output=$2
      shift 2
      ;;
    *)
      echo "unknown argument: $1" >&2
      exit 2
      ;;
  esac
done

if [ -z "$repository" ] || [ -z "$output" ]; then
  echo "--repository and --output are required" >&2
  exit 2
fi

actual_commit=$(git -C "$repository" rev-parse --verify "$reference^{commit}")
if [ "$actual_commit" != "$expected_commit" ]; then
  echo "frozen V3.9 reference resolves to $actual_commit, expected $expected_commit" >&2
  exit 1
fi

temporary_root=$(mktemp -d)
source_root="$temporary_root/frozen-source"
build_root="$temporary_root/frozen-build"
worktree_created=false

cleanup() {
  if [ "$worktree_created" = true ]; then
    git -C "$repository" worktree remove --force "$source_root" >/dev/null 2>&1 || true
  fi
  rm -rf "$temporary_root"
}
trap cleanup EXIT INT TERM

git -C "$repository" worktree add --detach "$source_root" "$reference" >/dev/null
worktree_created=true

cmake -S "$source_root" -B "$build_root" \
  -DCMAKE_BUILD_TYPE=Release \
  -DOPFORGE_BUILD_TESTS=ON
cmake --build "$build_root" --parallel 4 --target \
  opforge_v3_9_operator_algebra_tests \
  opforge_v3_9_normalization_tests \
  opforge_v3_9_proof_tests \
  opforge_v3_9_model_tests \
  opforge_v3_9_verification_tests \
  opforge_v3_9_scheduler_tests \
  opforge_v3_9_x01_x12_evaluator \
  opforge_v3_9_hard_batch_evaluator

mkdir -p "$(dirname "$output")"
if [ -n "$classification_output" ]; then
  mkdir -p "$(dirname "$classification_output")"
  : > "$classification_output"
fi
{
  echo "reference=$reference"
  echo "commit=$actual_commit"
  echo "suite=V3.9 frozen core plus frozen external evaluators"
} > "$output"

failed=0
for test_name in \
  opforge_v3_9_operator_algebra_tests \
  opforge_v3_9_normalization_tests \
  opforge_v3_9_proof_tests \
  opforge_v3_9_model_tests \
  opforge_v3_9_verification_tests \
  opforge_v3_9_scheduler_tests \
  opforge_v3_9_x01_x12_evaluator \
  opforge_v3_9_hard_batch_evaluator; do
  if ctest --test-dir "$build_root" --output-on-failure -R "^${test_name}$"; then
    echo "$test_name=PASS" >> "$output"
  else
    echo "$test_name=FAIL" >> "$output"
    failed=1
  fi
done

if [ -n "$classification_output" ]; then
  "$build_root/opforge_v3_9_x01_x12_evaluator" >> "$classification_output"
  "$build_root/opforge_v3_9_hard_batch_evaluator" >> "$classification_output"
fi

if [ "$failed" -ne 0 ]; then
  exit 1
fi

echo "V3.9 frozen compatibility suite passed: 8/8"
