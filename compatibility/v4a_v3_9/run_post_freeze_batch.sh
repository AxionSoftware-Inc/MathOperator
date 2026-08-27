#!/bin/sh
set -eu

usage() {
  echo "usage: $0 --runner PATH --input PATH --digest PATH --expected PATH --output PATH" >&2
  exit 2
}

runner=
input=
digest=
expected=
output=
while [ "$#" -gt 0 ]; do
  case "$1" in
    --runner|--input|--digest|--expected|--output)
      [ "$#" -ge 2 ] || usage
      case "$1" in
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

[ -n "$runner" ] && [ -n "$input" ] && [ -n "$digest" ] &&
  [ -n "$expected" ] && [ -n "$output" ] || usage

output_directory=$(dirname "$output")
mkdir -p "$output_directory"
temporary_root=$(mktemp -d "${TMPDIR:-/tmp}/opforge-v4a-post-freeze.XXXXXX")
trap 'rm -rf "$temporary_root"' EXIT HUP INT TERM

expected_digest=$(awk 'NR == 1 { print $1; exit }' "$digest")
actual_digest=$(shasum -a 256 "$input" | awk '{ print $1 }')
[ "$actual_digest" = "$expected_digest" ] || {
  echo "post-freeze input digest mismatch" >&2
  exit 1
}

if ! "$runner" > "$temporary_root/engine.log" 2>&1; then
  echo "post-freeze runner failed" >&2
  sed -n '1,80p' "$temporary_root/engine.log" >&2
  exit 1
fi

awk '
  /^CASE_ID: / {
    if (in_case && (!seen_result || !seen_replay)) bad = 1
    if (++case_count > 1 && seen_ids[$2]++) bad = 1
    case_id = $2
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
    if ((result == "PROVED" || result == "FALSIFIED") && replay != "true") bad = 1
  }
  /^$/ {
    if (in_case && (!seen_result || !seen_replay)) bad = 1
    if (in_case) print case_id "\t" result "\t" replay
    in_case = 0
  }
  END {
    if (in_case && (!seen_result || !seen_replay)) bad = 1
    if (in_case) print case_id "\t" result "\t" replay
    if (case_count == 0 || bad) exit 1
  }
' "$temporary_root/engine.log" > "$temporary_root/actual.tsv" || {
  echo "post-freeze engine output is malformed or not replay-valid" >&2
  exit 1
}

awk -F '\t' '!/^#/ && $1 != "case_id" && NF >= 2 { print $1 "\t" $2 }' \
  "$expected" | sort > "$temporary_root/expected.tsv"
awk -F '\t' '{ print $1 "\t" $2 }' "$temporary_root/actual.tsv" | sort > \
  "$temporary_root/actual_classifications.tsv"
cmp -s "$temporary_root/expected.tsv" "$temporary_root/actual_classifications.tsv" || {
  echo "post-freeze evaluator comparison failed" >&2
  diff -u "$temporary_root/expected.tsv" "$temporary_root/actual_classifications.tsv" >&2 || true
  exit 1
}

printf 'input=%s\n' "$input" > "$output"
printf 'input_sha256=%s\n' "$actual_digest" >> "$output"
printf 'expected_comparison=PASS\n' >> "$output"
printf 'case_count=%s\n' "$(awk 'END { print NR }' "$temporary_root/actual.tsv")" >> "$output"
cat "$temporary_root/actual.tsv" >> "$output"
printf 'overall=PASS\n' >> "$output"
