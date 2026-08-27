#!/bin/sh
set -eu

usage() {
  echo "usage: $0 --repository PATH --library PATH --output PATH" >&2
  exit 2
}

repository=
library=
output=
while [ "$#" -gt 0 ]; do
  case "$1" in
    --repository|--library|--output)
      [ "$#" -ge 2 ] || usage
      case "$1" in
        --repository) repository=$2 ;;
        --library) library=$2 ;;
        --output) output=$2 ;;
      esac
      shift 2
      ;;
    *)
      usage
      ;;
  esac
done

[ -n "$repository" ] && [ -n "$library" ] && [ -n "$output" ] || usage
repository=$(cd "$repository" && pwd)
library=$(cd "$(dirname "$library")" && pwd)/$(basename "$library")
output_directory=$(dirname "$output")
mkdir -p "$output_directory"

temporary_root=$(mktemp -d "${TMPDIR:-/tmp}/opforge-v4a-leakage.XXXXXX")
trap 'rm -rf "$temporary_root"' EXIT HUP INT TERM

production_paths="$repository/v4a/src $repository/v4a/include"
case_pattern='X0[1-9]|X1[0-2]|B0[1-9]|B1[0-9]|B20|C0[1-9]|C1[0-9]|C20|C30|F0[1-9]|F10|H0[1-9]|H1[0-5]|PF0[1-9]|PF1[0-2]|B5-[0-9]+'
artifact_pattern='evaluator[_-]?only[_-]?expected|expected_v1|a7_fresh_expected|batch5_fresh_expected|batch6_post_freeze_expected|x01_x12_inputs|batch2_b01_b20|batch3_c01_c30|batch4_hard|a7_fresh_inputs|batch5_fresh_inputs|batch6_post_freeze_inputs'
filesystem_pattern='#include[[:space:]]*[<"](fstream|filesystem)|(^|[^[:alnum:]_])(ifstream|ofstream|fopen)([^[:alnum:]_]|$)'
preload_pattern='(^|[^[:alnum:]_])(gold|scorer|answer[[:space:]_-]+table|target[[:space:]_-]+preload|case[[:space:]_-]+specific|challenge[[:space:]_-]+specific)([^[:alnum:]_]|$)'

scan_forbidden() {
  scan_name=$1
  scan_pattern=$2
  shift 2
  if rg -n -i -E "$scan_pattern" "$@" > "$temporary_root/$scan_name.txt" 2>&1; then
    echo "production $scan_name scan failed:" >&2
    sed -n '1,80p' "$temporary_root/$scan_name.txt" >&2
    exit 1
  fi
}

scan_forbidden explicit_case_ids "$case_pattern" $production_paths
scan_forbidden evaluator_artifacts "$artifact_pattern" $production_paths
scan_forbidden filesystem_ingress "$filesystem_pattern" $production_paths
scan_forbidden target_preload "$preload_pattern" $production_paths

[ -f "$library" ] || { echo "production library is missing: $library" >&2; exit 1; }
library_sources=$(rg '^add_library\(opforge_v4a_algebra ' "$repository/v4a/CMakeLists.txt" || true)
[ -n "$library_sources" ] || { echo "production library source declaration missing" >&2; exit 1; }
case "$library_sources" in
  *external*|*expected*|*tests*|*evaluation*)
    echo "production library source boundary failed: $library_sources" >&2
    exit 1
    ;;
esac

if strings "$library" | rg -n -i -E "$case_pattern|$artifact_pattern" \
    > "$temporary_root/library_strings.txt" 2>&1; then
  echo "production library contains external fixture/scorer data:" >&2
  sed -n '1,80p' "$temporary_root/library_strings.txt" >&2
  exit 1
fi

printf 'repository=%s\n' "$repository" > "$output"
printf 'production_paths=v4a/src,v4a/include\n' >> "$output"
printf 'explicit_case_id_scan=PASS\n' >> "$output"
printf 'evaluator_artifact_scan=PASS\n' >> "$output"
printf 'filesystem_ingress_scan=PASS\n' >> "$output"
printf 'production_library_source_boundary=PASS\n' >> "$output"
printf 'production_library_strings_scan=PASS\n' >> "$output"
printf 'target_preload_scan=PASS\n' >> "$output"
printf 'evaluator_isolation=PASS\n' >> "$output"
printf 'overall=PASS\n' >> "$output"
