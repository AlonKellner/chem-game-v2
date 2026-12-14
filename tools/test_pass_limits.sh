#!/bin/bash
# ctest pass_limits (Stage 465): the study's limits on a ray (LAB_TRACE_MOST, LAB_TRACE_TURNS, LAB_BENT_MOST,
# LAB_MEMBERS_BENT, LAB_LEGS, LAB_NODES; docs/TDD_465_ZOOM_MEASURED.md) in the headless host's own build of the
# per-pixel source (`chem_tool study pass --limits`, pass_limits.cpp). With none asked that build's frames are the
# single build's, digest for digest and ray for ray: the limits' lines of the source change nothing unless asked. With
# one asked the frames move and the rays are fewer: a knob that does nothing is not timed as one that does.
#   test_pass_limits.sh <chem_tool>
set -u
tool=$1
play=data/plays/zoom_beaker.json
dir=$(mktemp -d "${TMPDIR:-/tmp}/pass_limits.XXXXXX")
trap 'rm -rf "$dir"' EXIT
lines() { # a run's marks: each one's digest and rays (not its work: the two builds' instructions are their own)
	"$tool" study pass --play $play --step 16 --every 12 "$@" | awk '$1 == "pass" { print $4, $5, $9, $13 }'
}
lines --build single > "$dir/single" &
lines --limits > "$dir/none" &
LAB_NODES=1 lines --limits > "$dir/nodes" &
wait
test "$(wc -l < "$dir/single")" -ge 20 || { echo "pass_limits: the play has too few marks"; exit 1; }
cmp "$dir/single" "$dir/none" || { echo "pass_limits: with no limit asked, the limits build's frames are not the single build's"; exit 1; }
test "$(wc -l < "$dir/nodes")" -eq "$(wc -l < "$dir/none")" || { echo "pass_limits: LAB_NODES=1 did not run every mark"; exit 1; }
rays() { awk '{ s += $4 } END { print s }' "$1"; }
if cmp -s "$dir/none" "$dir/nodes" || [ "$(rays "$dir/nodes")" -ge "$(rays "$dir/none")" ]; then
	echo "pass_limits: LAB_NODES=1 left the rays as they were ($(rays "$dir/none") against $(rays "$dir/nodes"))"
	exit 1
fi
echo "pass_limits: none asked, the single build's frames; LAB_NODES=1: rays $(rays "$dir/none") -> $(rays "$dir/nodes")"
