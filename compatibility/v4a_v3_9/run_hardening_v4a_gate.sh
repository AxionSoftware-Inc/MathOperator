#!/bin/sh
set -eu

usage() {
  echo "usage: $0 --repository PATH --build PATH --runner PATH --input PATH --digest PATH --expected PATH --output PATH" >&2
  exit 2
}

repository=
build_directory=
runner=
input=
digest=
expected=
output=
while [ "$#" -gt 0 ]; do
  case "$1" in
    --repository|--build|--runner|--input|--digest|--expected|--output)
      [ "$#" -ge 2 ] || usage
      case "$1" in
        --repository) repository=$2 ;;
        --build) build_directory=$2 ;;
        --runner) runner=$2 ;;
        --input) input=$2 ;;
        --digest) digest=$2 ;;
        --expected) expected=$2 ;;
        --output) output=$2 ;;
      esac
      shift 2
      ;;
    *)
      usage
      ;;
  esac
done

[ -n "$repository" ] && [ -n "$build_directory" ] && [ -n "$runner" ] &&
  [ -n "$input" ] && [ -n "$digest" ] && [ -n "$expected" ] &&
  [ -n "$output" ] || usage
repository=$(cd "$repository" && pwd)
build_directory=$(cd "$build_directory" && pwd)
[ -x "$runner" ] || { echo "hardening runner is not executable: $runner" >&2; exit 1; }
[ -f "$input" ] && [ -f "$digest" ] && [ -f "$expected" ] || {
  echo "hardening gate input, digest, or evaluator file is missing" >&2
  exit 1
}

output_directory=$(dirname "$output")
mkdir -p "$output_directory"
temporary_root=$(mktemp -d "${TMPDIR:-/tmp}/opforge-v4a-hardening-gate.XXXXXX")
trap 'rm -rf "$temporary_root"' EXIT HUP INT TERM

expected_digest=$(awk 'NR == 1 { print $1; exit }' "$digest")
actual_digest=$(shasum -a 256 "$input" | awk '{ print $1 }')
[ "$actual_digest" = "$expected_digest" ] || {
  echo "hardening input digest mismatch" >&2
  exit 1
}

"$runner" > "$temporary_root/first.log" 2>&1
"$runner" > "$temporary_root/second.log" 2>&1
cmp -s "$temporary_root/first.log" "$temporary_root/second.log" || {
  echo "hardening runner output is not byte-identical" >&2
  diff -u "$temporary_root/first.log" "$temporary_root/second.log" >&2 || true
  exit 1
}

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
  /^ENGINE_RESULT: / {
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
    if (cases != 18 || accepted == 0 || bad) exit 1
    printf "%d\t%d\t%d\n", cases, accepted, unresolved
  }
' "$temporary_root/first.log" > "$temporary_root/stats" || {
  echo "hardening engine output is malformed or not replay-valid" >&2
  exit 1
}

awk '/^CASE_ID: / { id=$2 } /^ENGINE_RESULT: / { print id "\t" $2 }' \
  "$temporary_root/first.log" | sort > "$temporary_root/actual.tsv"
awk -F '\t' '!/^#/ && NF >= 2 { print $1 "\t" $2 }' "$expected" | sort > \
  "$temporary_root/expected.tsv"
cmp -s "$temporary_root/actual.tsv" "$temporary_root/expected.tsv" || {
  echo "hardening evaluator comparison failed" >&2
  diff -u "$temporary_root/expected.tsv" "$temporary_root/actual.tsv" >&2 || true
  exit 1
}

leakage_output="$temporary_root/leakage.tsv"
sh "$repository/compatibility/v4a_v3_9/run_leakage_isolation_scan.sh" \
  --repository "$repository" \
  --library "$build_directory/libopforge_v4a_algebra.a" \
  --output "$leakage_output"
grep -q '^overall=PASS$' "$leakage_output" || {
  echo "hardening leakage isolation did not pass" >&2
  exit 1
}

stats=$(cat "$temporary_root/stats")
case_count=$(printf '%s\n' "$stats" | awk -F '\t' '{ print $1 }')
accepted_count=$(printf '%s\n' "$stats" | awk -F '\t' '{ print $2 }')
unresolved_count=$(printf '%s\n' "$stats" | awk -F '\t' '{ print $3 }')
printf 'repository=%s\n' "$repository" > "$output"
printf 'input=%s\n' "$input" >> "$output"
printf 'input_sha256=%s\n' "$actual_digest" >> "$output"
printf 'case_count=%s\n' "$case_count" >> "$output"
printf 'accepted_count=%s\n' "$accepted_count" >> "$output"
printf 'open_unknown_count=%s\n' "$unresolved_count" >> "$output"
printf 'runner_output_sha256=%s\n' "$(shasum -a 256 "$temporary_root/first.log" | awk '{ print $1 }')" >> "$output"
printf 'byte_identical_repeat=true\n' >> "$output"
printf 'evaluator_comparison=PASS\n' >> "$output"
printf 'leakage_isolation=PASS\n' >> "$output"
printf 'overall=PASS\n' >> "$output"
