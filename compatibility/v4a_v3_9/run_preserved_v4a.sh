#!/bin/sh
set -eu

usage() {
  echo "usage: $0 --repository PATH --build PATH --output PATH" >&2
  exit 2
}

repository=
build_directory=
output=
while [ "$#" -gt 0 ]; do
  case "$1" in
    --repository)
      [ "$#" -ge 2 ] || usage
      repository=$2
      shift 2
      ;;
    --build)
      [ "$#" -ge 2 ] || usage
      build_directory=$2
      shift 2
      ;;
    --output)
      [ "$#" -ge 2 ] || usage
      output=$2
      shift 2
      ;;
    *)
      usage
      ;;
  esac
done

[ -n "$repository" ] || usage
[ -n "$build_directory" ] || usage
[ -n "$output" ] || usage

repository=$(cd "$repository" && pwd)
build_directory=$(cd "$build_directory" && pwd)
output_directory=$(dirname "$output")
mkdir -p "$output_directory"

temporary_root=$(mktemp -d "${TMPDIR:-/tmp}/opforge-v4a-preserved.XXXXXX")
trap 'rm -rf "$temporary_root"' EXIT HUP INT TERM

input_files="x01_x12_inputs.md
batch2_b01_b20_inputs.md
batch3_c01_c30_inputs.md
a7_fresh_inputs.md
batch5_fresh_inputs.md"

digest_file_for() {
  case "$1" in
    x01_x12_inputs.md) echo "x01_x12_inputs.sha256" ;;
    batch2_b01_b20_inputs.md) echo "batch2_b01_b20_inputs.sha256" ;;
    batch3_c01_c30_inputs.md) echo "batch3_c01_c30_inputs.sha256" ;;
    a7_fresh_inputs.md) echo "a7_fresh_inputs.sha256" ;;
    batch5_fresh_inputs.md) echo "batch5_fresh_inputs.sha256" ;;
    *) echo "unknown input: $1" >&2; exit 1 ;;
  esac
}

digest_count=0
while IFS= read -r input_name; do
  input_path="$repository/external/opforge_v4a/$input_name"
  digest_path="$repository/external/opforge_v4a/$(digest_file_for "$input_name")"
  [ -f "$input_path" ] || { echo "missing input: $input_path" >&2; exit 1; }
  [ -f "$digest_path" ] || { echo "missing digest: $digest_path" >&2; exit 1; }
  expected_digest=$(awk 'NR == 1 { print $1; exit }' "$digest_path")
  actual_digest=$(shasum -a 256 "$input_path" | awk '{ print $1 }')
  [ "$actual_digest" = "$expected_digest" ] || {
    echo "input digest mismatch: $input_name" >&2
    exit 1
  }
  digest_count=$((digest_count + 1))
done <<EOF
$input_files
EOF

blindness_pattern='evaluator_only_expected|expected_v1|a7_fresh_expected|batch5_fresh_expected|x01_x12_inputs|batch2_b01_b20|batch3_c01_c30|batch4_hard|X0[1-9]|X1[0-2]|H0[1-9]|H1[0-5]|B5-[0-9]'
if rg -n -i -E "$blindness_pattern" \
    "$repository/v4a/src" "$repository/v4a/include" \
    > "$temporary_root/answer_blindness_scan.txt" 2>&1; then
  echo "production answer-blindness scan failed:" >&2
  sed -n '1,80p' "$temporary_root/answer_blindness_scan.txt" >&2
  exit 1
fi

runner_manifest="$temporary_root/runners.tsv"
printf '%s\t%s\n' \
  full_x01_x12 "$build_directory/opforge_v4a_external_full_suite" \
  batch2 "$build_directory/opforge_v4a_external_batch2" \
  batch3_remediation "$build_directory/opforge_v4a_external_batch3_remediation" \
  batch4_hard "$build_directory/opforge_v4a_external_batch4_hard" \
  a7_fresh "$build_directory/opforge_v4a_external_a7_fresh" \
  batch5_fresh "$build_directory/opforge_v4a_external_batch5_fresh" \
  > "$runner_manifest"

printf 'repository=%s\n' "$repository" > "$output"
printf 'suite=preserved V4-A external batches\n' >> "$output"
printf 'input_digest_count=%s\n' "$digest_count" >> "$output"
printf 'answer_blindness_scan=PASS\n' >> "$output"

runner_count=0
while IFS="$(printf '\t')" read -r runner_name runner_path; do
  [ -x "$runner_path" ] || { echo "missing runner: $runner_path" >&2; exit 1; }
  log_path="$temporary_root/$runner_name.log"
  if ! "$runner_path" > "$log_path" 2>&1; then
    echo "runner failed: $runner_name" >&2
    sed -n '1,80p' "$log_path" >&2
    exit 1
  fi
  case_count=$(grep -c '^CASE_ID: ' "$log_path" || true)
  result_count=$(grep -E -c '^(ENGINE_RESULT|TERMINAL): ' "$log_path" || true)
  replay_count=$(grep -c '^EVIDENCE_REPLAY_VALID: ' "$log_path" || true)
  [ "$case_count" -gt 0 ] || { echo "runner emitted no cases: $runner_name" >&2; exit 1; }
  [ "$result_count" -eq "$case_count" ] || {
    echo "runner result record mismatch: $runner_name" >&2
    exit 1
  }
  [ "$replay_count" -eq "$case_count" ] || {
    echo "runner replay record mismatch: $runner_name" >&2
    exit 1
  }
  awk '
    /^CASE_ID: / {
      if (in_case && (!seen_result || !seen_replay)) bad = 1
      in_case = 1
      seen_result = 0
      seen_replay = 0
      accepted = 0
    }
    /^(ENGINE_RESULT|TERMINAL): / {
      if (!in_case || seen_result) bad = 1
      seen_result = 1
      if ($2 == "PROVED" || $2 == "FALSIFIED") accepted = 1
    }
    /^EVIDENCE_REPLAY_VALID: / {
      if (!in_case || seen_replay) bad = 1
      seen_replay = 1
      if (accepted && $2 != "true") bad = 1
    }
    END {
      if (in_case && (!seen_result || !seen_replay)) bad = 1
      exit (bad ? 1 : 0)
    }
  ' "$log_path" || {
    echo "runner replay validation failed: $runner_name" >&2
    exit 1
  }
  printf 'runner=%s\tcases=%s\tresult=PASS\n' "$runner_name" "$case_count" >> "$output"
  runner_count=$((runner_count + 1))
done < "$runner_manifest"

printf 'runner_count=%s\n' "$runner_count" >> "$output"
printf 'overall=PASS\n' >> "$output"
