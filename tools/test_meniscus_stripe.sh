#!/bin/bash
# ctest meniscus_stripe (Stage 702; GAME_SPEC §12.3; docs/TDD_702_THE_MENISCUS_STRIPE.md): a coloured liquid's surface
# seen from a little below, under the game's ray limits (lab::Detail::limits(0), `--level 0`), is the colour the frames
# with no limit give it. The surface turns the rays under it back whole; the game allows no turn and four meetings, so a
# ray was cut there and kept only the thin layer it had crossed: dichromate's surface a stripe of yellow (TDD 649 §5). A
# ray cut at a limit now takes its turn and the chord after it through the liquid, and ends there as it came. Held: at
# the close mark, of the surface's pixels, those yellower than the frames with none (green over red by more than
# GREENER) are at most MOST (601 before Stage 702, 36 after).
#   test_meniscus_stripe.sh <chem_tool>
set -u
tool=$1
MOST=100     # of the region's 2000 pixels
GREENER=0.25 # green over red, more than the frames with no limit
play=data/plays/meniscus.json
region=1128,824,200,10 # the surface's rows at the close mark, a pixel each (Stage 679: the bottle where the lab across the screen shows it, 790,505 before; Stage 1669: 926,824 before, the view 202 px to the right as the grid's own bounds keep it)
dir=$(mktemp -d "${TMPDIR:-/tmp}/meniscus.XXXXXX")
trap 'rm -rf "$dir"' EXIT
mkdir "$dir/none" "$dir/game"
run() { "$tool" study pass --play $play --region $region --step 1 --limits "$@" > /dev/null 2>&1; }
run --dump "$dir/none" &
run --level 0 --dump "$dir/game" &
wait
for d in none game; do
	test -s "$dir/$d/meniscus.limits.rgb" || { echo "meniscus_stripe: the $d frames are not dumped"; exit 1; }
done
python3 -I - "$dir/none/meniscus.limits.rgb" "$dir/game/meniscus.limits.rgb" "$MOST" "$GREENER" <<'EOF'
import struct, sys
def last_mark(path): # the dump: each mark's colours, a count and then that many doubles (pass.cpp)
	b = open(path, "rb").read()
	o, v = 0, ()
	while o < len(b):
		n = struct.unpack_from("<Q", b, o)[0]
		v = struct.unpack_from("<%dd" % n, b, o + 8)
		o += 8 + 8 * n
	return v
none, game = last_mark(sys.argv[1]), last_mark(sys.argv[2])
most, greener = int(sys.argv[3]), float(sys.argv[4])
if len(none) != len(game) or len(none) < 3 * 1000:
	sys.exit("meniscus_stripe: the two runs' close marks are not the same pixels")
lit = 0
yellow = 0
for i in range(0, len(none), 3):
	if none[i] > 0.3 and game[i] > 0.3:
		lit += 1
		if game[i + 1] / game[i] - none[i + 1] / none[i] > greener:
			yellow += 1
print("meniscus_stripe: %d of %d lit pixels at the surface yellower than with no limit (at most %d)" % (yellow, lit, most))
if lit < 1000:
	sys.exit("meniscus_stripe: the region holds too little of the liquid (%d lit pixels)" % lit)
if yellow > most:
	sys.exit("meniscus_stripe: the surface is a stripe of yellow under the game's limits")
EOF
