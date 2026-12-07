#!/usr/bin/env bash
# (Stage 284) A doctest binary run with a filter (make check TC=/LTC=/LSF=), failed where it matched no test case:
# doctest reports success on none (2026-12-07: a filter with a comma, which doctest splits at, matched nothing and
# passed, twice in two sessions). Its output as it runs; its own exit otherwise.
#   doctest_run.sh BINARY ARGS...
set -uo pipefail
out=$(mktemp "${TMPDIR:-/tmp}/doctest_run.XXXXXX")
trap 'rm -f "$out"' EXIT
"$@" 2>&1 | tee "$out"
rc=${PIPESTATUS[0]}
if grep -qE '^\[doctest\] test cases: +0 \|' "$out"; then
	echo "!! no test case matched the filter ($*): doctest splits -tc and -sf at commas; write a comma as ?" >&2
	exit 1
fi
exit "$rc"
