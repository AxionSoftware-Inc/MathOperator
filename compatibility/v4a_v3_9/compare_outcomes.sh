#!/bin/sh

set -eu

repository=""
reference="math-core-v3.9.0-hardened"
expected_commit="4a737709000afa279ed582726ab928a19599c5df"
v4_x=""
v4_hard=""
output=""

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
    --v4-x)
      v4_x=$2
      shift 2
      ;;
    --v4-hard)
      v4_hard=$2
      shift 2
      ;;
    --output)
      output=$2
      shift 2
      ;;
    *)
      echo "unknown argument: $1" >&2
      exit 2
      ;;
  esac
done

if [ -z "$repository" ] || [ -z "$v4_x" ] || [ -z "$v4_hard" ] || [ -z "$output" ]; then
  echo "--repository, --v4-x, --v4-hard, and --output are required" >&2
  exit 2
fi
if [ ! -x "$v4_x" ] || [ ! -x "$v4_hard" ]; then
  echo "V4 external runner executable is missing or not executable" >&2
  exit 1
fi

temporary_root=$(mktemp -d)
v3_status="$temporary_root/v3_status.tsv"
v3_observed="$temporary_root/v3_observed.log"
v4_observed="$temporary_root/v4_observed.log"
v3_normalized="$temporary_root/v3_normalized.tsv"
v4_normalized="$temporary_root/v4_normalized.tsv"
v3_sorted="$temporary_root/v3_sorted.tsv"
v4_sorted="$temporary_root/v4_sorted.tsv"
trap 'rm -rf "$temporary_root"' EXIT INT TERM

sh "$(dirname "$0")/run_frozen_suite.sh" \
  --repository "$repository" \
  --reference "$reference" \
  --commit "$expected_commit" \
  --output "$v3_status" \
  --classification-output "$v3_observed"

{
  "$v4_x"
  "$v4_hard"
} > "$v4_observed"

normalize() {
  input=$1
  normalized=$2
  awk '
    function finish() {
      if (case_id != "") print case_id "\t" engine_result "\t" replay_valid;
      case_id = ""; engine_result = ""; replay_valid = "";
    }
    /^CASE_ID: / {
      finish();
      case_id = $0; sub(/^CASE_ID: /, "", case_id);
    }
    /^ENGINE_RESULT: / {
      engine_result = $0; sub(/^ENGINE_RESULT: /, "", engine_result);
    }
    /^EVIDENCE_REPLAY_VALID: / {
      replay_valid = $0; sub(/^EVIDENCE_REPLAY_VALID: /, "", replay_valid);
    }
    END { finish(); }
  ' "$input" > "$normalized"
}

normalize "$v3_observed" "$v3_normalized"
normalize "$v4_observed" "$v4_normalized"

validate() {
  input=$1
  label=$2
  awk -F '\t' -v label="$label" '
    NF != 3 { print label " has a malformed outcome row" > "/dev/stderr"; bad = 1; next }
    $1 == "" || $2 == "" || ($3 != "true" && $3 != "false") {
      print label " has an invalid outcome row" > "/dev/stderr"; bad = 1;
    }
    seen[$1]++
    END {
      for (id in seen) if (seen[id] != 1) {
        print label " has a duplicate case: " id > "/dev/stderr"; bad = 1;
      }
      exit bad
    }
  ' "$input"
}

validate "$v3_normalized" "V3"
validate "$v4_normalized" "V4"
sort "$v3_normalized" > "$v3_sorted"
sort "$v4_normalized" > "$v4_sorted"

mkdir -p "$(dirname "$output")"
{
  echo "reference=$reference"
  echo "commit=$expected_commit"
  echo "comparison=V3.9 frozen observed outcomes versus V4-A observed outcomes"
  if cmp -s "$v3_sorted" "$v4_sorted"; then
    echo "parity=PASS"
    echo "case_count=$(wc -l < "$v3_sorted" | tr -d ' ')"
  else
    echo "parity=FAIL"
    echo "v3_outcomes=$v3_sorted"
    echo "v4_outcomes=$v4_sorted"
    diff -u "$v3_sorted" "$v4_sorted" || true
    exit 1
  fi
} > "$output"

echo "V3.9/V4-A outcome and replay parity passed: $(wc -l < "$v3_sorted" | tr -d ' ') cases"
