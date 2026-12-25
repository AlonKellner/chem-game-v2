#!/usr/bin/env bash
# (Stage 1394, docs/TDD_1394_A_REFUSED_REQUEST.md) A step's outputs: runs the command given; its lines name=value go to
# $GITHUB_OUTPUT (and are said), every other line to stderr. GitHub refuses the whole file, and fails the step, for one
# line that is not name=value: a notice, or the JSON gh prints where a request is refused. The command's exit is this one's.
set -uo pipefail
"$@" | while IFS= read -r line || [ -n "$line" ]; do
	if [[ $line =~ ^[A-Za-z_][A-Za-z0-9_-]*= ]]; then
		printf '%s\n' "$line" >> "${GITHUB_OUTPUT:?}"
		printf '%s\n' "$line"
	else
		printf '%s\n' "$line" >&2
	fi
done
exit "${PIPESTATUS[0]}"
