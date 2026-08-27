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
    --repository|--build|--output)
      [ "$#" -ge 2 ] || usage
      case "$1" in
        --repository) repository=$2 ;;
        --build) build_directory=$2 ;;
        --output) output=$2 ;;
      esac
      shift 2
      ;;
    *)
      usage
      ;;
  esac
done

[ -n "$repository" ] && [ -n "$build_directory" ] && [ -n "$output" ] || usage
repository=$(cd "$repository" && pwd)
build_directory=$(cd "$build_directory" && pwd)
[ -f "$build_directory/libopforge_v4a_algebra.a" ] || {
  echo "production library is missing: $build_directory/libopforge_v4a_algebra.a" >&2
  exit 1
}

output_directory=$(dirname "$output")
mkdir -p "$output_directory"
temporary_root=$(mktemp -d "${TMPDIR:-/tmp}/opforge-v4a-fresh-blind.XXXXXX")
trap 'rm -rf "$temporary_root"' EXIT HUP INT TERM

input_digest_count=0
while IFS="$(printf '\t')" read -r input_name digest_name; do
  input_path="$repository/external/opforge_v4a/$input_name"
  digest_path="$repository/external/opforge_v4a/$digest_name"
  [ -f "$input_path" ] || { echo "missing fresh input: $input_path" >&2; exit 1; }
  [ -f "$digest_path" ] || { echo "missing fresh digest: $digest_path" >&2; exit 1; }
  expected_digest=$(awk 'NR == 1 { print $1; exit }' "$digest_path")
  actual_digest=$(shasum -a 256 "$input_path" | awk '{ print $1 }')
  [ "$actual_digest" = "$expected_digest" ] || {
    echo "fresh input digest mismatch: $input_name" >&2
    exit 1
  }
  input_digest_count=$((input_digest_count + 1))
done <<EOF
a7_fresh_inputs.md	a7_fresh_inputs.sha256
batch4_hard_inputs.md	batch4_hard_inputs.sha256
batch5_fresh_inputs.md	batch5_fresh_inputs.sha256
batch6_post_freeze_inputs.md	batch6_post_freeze_inputs.sha256
EOF

runner_manifest="$temporary_root/runners.tsv"
printf '%s\t%s\n' \
  a7_fresh "$build_directory/opforge_v4a_external_a7_fresh" \
  batch4_hard "$build_directory/opforge_v4a_external_batch4_hard" \
  batch5_fresh "$build_directory/opforge_v4a_external_batch5_fresh" \
  batch6_post_freeze "$build_directory/opforge_v4a_external_batch6_post_freeze" \
  > "$runner_manifest"

printf 'repository=%s\n' "$repository" > "$output"
printf 'suite=fresh blind generalization\n' >> "$output"
printf 'input_digest_count=%s\n' "$input_digest_count" >> "$output"

runner_count=0
while IFS="$(printf '\t')" read -r runner_name runner_path; do
  [ -x "$runner_path" ] || { echo "missing fresh runner: $runner_path" >&2; exit 1; }
  first_log="$temporary_root/$runner_name.first.log"
  second_log="$temporary_root/$runner_name.second.log"
  "$runner_path" > "$first_log" 2>&1
  "$runner_path" > "$second_log" 2>&1
  if ! cmp -s "$first_log" "$second_log"; then
    echo "fresh blind repeat is not byte-identical: $runner_name" >&2
    diff -u "$first_log" "$second_log" >&2 || true
    exit 1
  fi

  stats_file="$temporary_root/$runner_name.stats"
  awk '
    function finish_case() {
      if (!in_case) return
      if (!seen_result || !seen_replay) bad = 1
      if (result == "PROVED" || result == "FALSIFIED") {
        if (replay != "true") bad = 1
        accepted++
      } else if (result == "OPEN_UNKNOWN") {
        if (replay != "false") bad = 1
        unresolved++
      } else {
        bad = 1
      }
    }
    /^CASE_ID: / {
      finish_case()
      cases++
      in_case = 1
      seen_result = 0
      seen_replay = 0
      result = ""
      replay = ""
    }
    /^(ENGINE_RESULT|TERMINAL): / {
      if (!in_case || seen_result) bad = 1
      seen_result = 1
      result = $2
    }
    /^EVIDENCE_REPLAY_VALID: / {
      if (!in_case || seen_replay) bad = 1
      seen_replay = 1
      replay = $2
    }
    END {
      finish_case()
      if (cases == 0 || accepted == 0 || bad) exit 1
      printf "%d\t%d\t%d\n", cases, accepted, unresolved
    }
  ' "$first_log" > "$stats_file" || {
    echo "fresh blind runner output is malformed or not replay-valid: $runner_name" >&2
    exit 1
  }
  stats=$(cat "$stats_file")
  case_count=$(printf '%s\n' "$stats" | awk -F '\t' '{ print $1 }')
  accepted_count=$(printf '%s\n' "$stats" | awk -F '\t' '{ print $2 }')
  unresolved_count=$(printf '%s\n' "$stats" | awk -F '\t' '{ print $3 }')
  first_digest=$(shasum -a 256 "$first_log" | awk '{ print $1 }')
  printf 'fresh_runner=%s\tcases=%s\taccepted=%s\topen_unknown=%s\toutput_sha256=%s\tbyte_identical=true\tresult=PASS\n' \
    "$runner_name" "$case_count" "$accepted_count" "$unresolved_count" "$first_digest" >> "$output"
  runner_count=$((runner_count + 1))
done < "$runner_manifest"

leakage_output="$temporary_root/leakage.tsv"
sh "$repository/compatibility/v4a_v3_9/run_leakage_isolation_scan.sh" \
  --repository "$repository" \
  --library "$build_directory/libopforge_v4a_algebra.a" \
  --output "$leakage_output"
grep -q '^overall=PASS$' "$leakage_output" || {
  echo "fresh blind gate leakage scan did not pass" >&2
  exit 1
}

printf 'runner_count=%s\n' "$runner_count" >> "$output"
printf 'leakage_isolation_scan=PASS\n' >> "$output"
printf 'overall=PASS\n' >> "$output"
