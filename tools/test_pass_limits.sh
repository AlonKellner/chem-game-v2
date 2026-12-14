#!/bin/bash
# ctest pass_limits (Stage 465): the study's limits on a ray (LAB_TRACE_MOST, LAB_TRACE_TURNS, LAB_BENT_MOST,
# LAB_MEMBERS_BENT, LAB_LEGS, LAB_NODES; docs/TDD_465_ZOOM_MEASURED.md) in the headless host's own build of the
# per-pixel source (`chem_tool study pass --limits`, pass_limits.cpp). With none asked that build's frames are the
# single build's, digest for digest and ray for ray: the limits' lines of the source change nothing unless asked. With
# one asked the frames move and the rays are fewer: a knob that does nothing is not timed as one that does.
# The limits the game's passes are compiled with (the host's defaults, read from its file: optics_compute.cpp) move
# few pixels: its frames with them, against the frames with none, differ visibly in no more than MOST of a thousand
# sampled pixels at any mark (the user's choice, TDD 465 §10: the picture with the limits is the picture with none, to
# the eye). A limit added to the host, or a stand-in made worse, fails here.
#   test_pass_limits.sh <chem_tool> [<the host's optics_compute.cpp>]
set -u
tool=$1
host=${2:-$(dirname "$0")/../native/hosts/godot/optics_compute.cpp}
MOST=10 # visibly apart, of a thousand sampled pixels, at the worst mark (2 measured, the bottle arriving at 6x)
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
# the game's limits: each `#define OPTICS_X_ASKED ` the host writes always, with the value it has when not asked
game=$(sed -n 's/.*godot::String("#define OPTICS_[A-Z_]*_ASKED ") + godot::String(std::getenv("\(LAB_[A-Z_]*\)") != nullptr ? std::getenv("LAB_[A-Z_]*") : "\([0-9]*\)").*/\1=\2/p' "$host" | tr '\n' ' ')
case "$game" in *LAB_LEGS=*LAB_NODES=*|*LAB_NODES=*LAB_LEGS=*) ;; *) echo "pass_limits: the host's limits are not read from $host ($game)"; exit 1 ;; esac
mkdir "$dir/dump"
"$tool" study pass --play $play --step 16 --every 12 --limits --dump "$dir/dump" > /dev/null || { echo "pass_limits: the frames with no limit are not dumped"; exit 1; }
env $game "$tool" study pass --play $play --step 16 --every 12 --limits --against "$dir/dump" > "$dir/game" 2>&1
worst=$(awk '$5 == "against:" { v = 1000 * $16 / $6; if (v > w) w = v; n++ } END { if (n < 20) print "none"; else printf "%d\n", w + 0.999 }' "$dir/game")
if [ "$worst" = none ] || [ "$worst" -gt $MOST ]; then
	echo "pass_limits: with the game's limits ($game) the frames are visibly apart from those with none in $worst of a thousand sampled pixels at a mark, over $MOST"
	grep against "$dir/game" | sort -k16 -n | tail -3
	exit 1
fi
echo "pass_limits: none asked, the single build's frames; LAB_NODES=1: rays $(rays "$dir/none") -> $(rays "$dir/nodes"); the game's ($game): $worst of a thousand pixels visibly apart at the worst mark"
