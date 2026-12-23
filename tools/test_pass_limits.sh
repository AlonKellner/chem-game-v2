#!/bin/bash
# ctest pass_limits (Stage 465): the study's limits on a ray (LAB_TRACE_MOST, LAB_TRACE_TURNS, LAB_BENT_MOST,
# LAB_MEMBERS_BENT, LAB_LEGS, LAB_NODES; docs/TDD_465_ZOOM_MEASURED.md) in the headless host's own build of the
# per-pixel source (`chem_tool study pass --limits`, pass_limits.cpp). With none asked that build's frames are the
# single build's, digest for digest and ray for ray: the limits' lines of the source change nothing unless asked. With
# one asked the frames move and the rays are fewer: a knob that does nothing is not timed as one that does.
# The picture's level 0 (lab::Detail::limits(0), `--level 0`: Stage 465's five) moves few pixels: its frames, against
# the frames with none, differ visibly in no more than MOST of a thousand sampled pixels at any mark (the user's
# choice, TDD 465 §10: the picture with the limits is the picture with none, to the eye). A limit added to the level,
# or a stand-in made worse, fails here. (Stage 484) A lift is seen where nothing moves: the limits lifted to none as
# the bottle settles at 6x (`--lift`), its pixels held there are those of the frames with none (fewer than half of
# level 0's visibly apart); without the lifts' tag (`--lift-untagged`) they stay level 0's, so the tag is what does it.
#   test_pass_limits.sh <chem_tool>
set -u
tool=$1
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
# the picture's level 0 (lab::Detail::limits(0): Stage 465's five, the user's choice), against the frames with none
mkdir "$dir/dump"
"$tool" study pass --play $play --step 16 --every 12 --limits --dump "$dir/dump" > /dev/null || { echo "pass_limits: the frames with no limit are not dumped"; exit 1; }
against() { "$tool" study pass --play $play --step 16 --every 12 --limits --level 0 "$@" --against "$dir/dump" 2>&1; }
against > "$dir/game" &
# (Stage 484) and lifted to none as the bottle settles at 6x, where nothing moves after: with the lifts' tag, and without
against --lift "settle 6x" > "$dir/lifted" &
against --lift-untagged "settle 6x" > "$dir/untagged" &
# (Stage 521) and lifted there in turns, an eighth of the screen a frame. (Stage 679) On a play held at 6x the frames the lift
# at once has after its lift and one draw's expected wait more (data/plays/zoom_beaker_turns.json, its note): the turned
# tiles' fresh traces spend the budget until the last turn, and a pixel whose beam goes one way has its first batch by its
# tile's draw. Against the frames with none of that play
turned=data/plays/zoom_beaker_turns.json
mkdir "$dir/dump_turns"
( "$tool" study pass --play $turned --step 16 --every 12 --limits --dump "$dir/dump_turns" > /dev/null &&
	"$tool" study pass --play $turned --step 16 --every 12 --limits --level 0 --lift "settle 6x" --lift-turns 8 --against "$dir/dump_turns" 2>&1 ) > "$dir/turns" &
# and lifted as it arrives at 6x, lowered again as it settles: the tag as it is (a lowering traces nothing again)
against --lift "arrive 6x" --lower "settle 6x" > "$dir/lowered" &
wait
worst=$(awk '$5 == "against:" { v = 1000 * $16 / $6; if (v > w) w = v; n++ } END { if (n < 20) print "none"; else printf "%d\n", w + 0.999 }' "$dir/game")
if [ "$worst" = none ] || [ "$worst" -gt $MOST ]; then
	echo "pass_limits: at level 0 the frames are visibly apart from those with none in $worst of a thousand sampled pixels at a mark, over $MOST"
	grep against "$dir/game" | sort -k16 -n | tail -3
	exit 1
fi
# the last mark (held at 6x): the pixels visibly apart from the frames with none (level 0's: 15 until Stage 517, 5 since:
# the others were the wall's light over a narrow strip, not the limits)
last() { awk '$5 == "against:" { v = $16 } END { print v + 0 }' "$1"; }
stood=$(last "$dir/game"); lifted=$(last "$dir/lifted"); untagged=$(last "$dir/untagged")
if [ "$stood" -lt 4 ] || [ $((2 * lifted)) -gt "$stood" ]; then
	echo "pass_limits: lifted to none as it settles, the bottle held at 6x has $lifted pixels visibly apart from the frames with none, where level 0 has $stood: a lift's pixels are not traced again"
	exit 1
fi
turns=$(last "$dir/turns")
if [ "$turns" -gt "$lifted" ]; then
	echo "pass_limits: lifted to none in turns as it settles, the bottle held at 6x has $turns pixels visibly apart from the frames with none, where level 0 has $stood and a lift at once $lifted: a tile's turn is missed"
	exit 1
fi
if cmp -s <(grep -v "hold_6x" "$dir/turns" | sed 's/zoom_beaker_turns /zoom_beaker /') <(grep -v "hold_6x" "$dir/lifted"); then
	echo "pass_limits: a lift in turns settles as one at once, frame for frame: it is not taken in turns"
	exit 1
fi
if [ "$untagged" -le "$lifted" ]; then
	echo "pass_limits: the lifts' tag changes nothing ($untagged pixels visibly apart without it, $lifted with it): the test tells nothing"
	exit 1
fi
# a lowering leaves what was kept at the higher level: held at 6x after it, the picture is no further from the frames
# with none than level 0's, and traces no more rays (Stage 484 measured 1 visibly apart and no ray, where level 0 had 15 and 3,840)
last_rays() { awk '$1 == "pass" && $5 != "against:" { v = $13 } END { print v + 0 }' "$1"; }
lowered=$(last "$dir/lowered"); rays0=$(last_rays "$dir/game"); rays1=$(last_rays "$dir/lowered")
if [ "$lowered" -gt "$stood" ] || [ $((10 * rays1)) -gt $((11 * rays0)) ]; then
	echo "pass_limits: lowered again as it settles, the bottle held at 6x has $lowered pixels visibly apart from the frames with none and traces $rays1 rays, where level 0 has $stood and $rays0: a lowering costs more than its level"
	exit 1
fi
# (Stage 521) A lift waiting its turns moves nothing: raised as a bottle is carried across the bench, the limits as they
# were and no tile's turn come (a share of 1e-9 a frame), every mark from the carry on is the play's with no lift, its
# picture and its rays. What says whether a kept beam stands (Stage 518: nothing moved where its rays flew) tells a shape
# by the lifts its own tile has taken up, as what keeps it does; told by the last lift, no beam stood until its tile was lifted.
carried() { "$tool" study pass --play data/plays/cost.json --step 24 --every 1 --limits "$@" | awk '$1 == "pass" { print $4, $5, $9, $13 }'; }
carried > "$dir/carried" &
carried --lift carry --lift-turns 1000000000 > "$dir/waiting" &
wait
test "$(wc -l < "$dir/carried")" -ge 6 || { echo "pass_limits: the carry's play has too few marks"; exit 1; }
if ! cmp "$dir/carried" "$dir/waiting"; then
	echo "pass_limits: a lift that waits its turns changes the frames of a vessel carried (mark, digest, rays: with none, then waiting):"
	diff "$dir/carried" "$dir/waiting"
	exit 1
fi
# (Stage 517) the glass seams between Le Chatelier's tubes at 6x, every pixel of a strip over them settled (`--region`,
# `--rays` past what it asks): none shows less than no light (O45). Their rays land thousands of pixels off the screen,
# where a wall averaged as a difference of places read as many times itself, or as nothing: the dots on the seams
seams=data/plays/zoom_seams.json
strip=1380,700,110,6 # (Stage 679: across the seam at x 1440 between the first two tubes in their bath, where the lab across the screen shows them; 1000,424 before)
"$tool" study pass --play $seams --limits --level 0 --region $strip --step 1 --every 2 --rays 1000000000 --lift "hold 6x" > "$dir/seams" 2>&1
code=$?
if [ $code -ne 0 ] || ! grep -q "hold_6x" "$dir/seams"; then
	echo "pass_limits: the glass seams at 6x do not hold (or the play did not run):"
	grep "O45" "$dir/seams" || tail -3 "$dir/seams"
	exit 1
fi
# and lifted once they stand settled, they ask again: their key is a sum of several vessels' tags, where the lifts' was
# rounded away (none asked, until then)
again=$(awk '$5 == "hold_6x" && $14 == "corrections" { print $15 }' "$dir/seams")
if [ "${again:-0}" -lt 1000 ]; then
	echo "pass_limits: lifted to none as they stand settled, the glass seams at 6x asked for ${again:-no} corrections: their pixels were not told of the lift"
	exit 1
fi
echo "pass_limits: none asked, the single build's frames; LAB_NODES=1: rays $(rays "$dir/none") -> $(rays "$dir/nodes"); level 0: $worst of a thousand pixels visibly apart at the worst mark; lifted at rest: $stood -> $lifted visibly apart (in turns $turns, untagged $untagged); lowered again: $lowered visibly apart, $rays1 rays (level 0: $rays0)"
