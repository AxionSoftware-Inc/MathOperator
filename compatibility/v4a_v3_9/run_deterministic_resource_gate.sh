#!/bin/sh
set -eu

usage() {
  echo "usage: $0 --runner PATH --output PATH" >&2
  exit 2
}

runner=
output=
while [ "$#" -gt 0 ]; do
  case "$1" in
    --runner|--output)
      [ "$#" -ge 2 ] || usage
      case "$1" in
        --runner) runner=$2 ;;
        --output) output=$2 ;;
      esac
      shift 2
      ;;
    *)
      usage
      ;;
  esac
done

[ -n "$runner" ] && [ -n "$output" ] || usage
[ -x "$runner" ] || {
  echo "determinism gate runner is not executable: $runner" >&2
  exit 1
}

output_directory=$(dirname "$output")
mkdir -p "$output_directory"
temporary_root=$(mktemp -d "${TMPDIR:-/tmp}/opforge-v4a-determinism.XXXXXX")
trap 'rm -rf "$temporary_root"' EXIT HUP INT TERM

"$runner" > "$temporary_root/first.log" 2>&1
"$runner" > "$temporary_root/second.log" 2>&1

if ! cmp -s "$temporary_root/first.log" "$temporary_root/second.log"; then
  echo "determinism gate failed: repeated runner output differs" >&2
  diff -u "$temporary_root/first.log" "$temporary_root/second.log" >&2 || true
  exit 1
fi

case_count=$(awk '/^CASE_ID: / { count++ } END { print count + 0 }' \
  "$temporary_root/first.log")
[ "$case_count" -gt 0 ] || {
  echo "determinism gate failed: runner emitted no cases" >&2
  exit 1
}

printf 'runner=%s\n' "$runner" > "$output"
printf 'case_count=%s\n' "$case_count" >> "$output"
printf 'first_sha256=%s\n' "$(shasum -a 256 "$temporary_root/first.log" | awk '{ print $1 }')" >> "$output"
printf 'second_sha256=%s\n' "$(shasum -a 256 "$temporary_root/second.log" | awk '{ print $1 }')" >> "$output"
printf 'byte_identical=true\n' >> "$output"
printf 'overall=PASS\n' >> "$output"
