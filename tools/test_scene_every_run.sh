#!/bin/bash
# ctest scene_every_run (Stage 1953): one program plays the sample plays several times, each in a process of its own, and the
# scene it gives the optical pass is the same each time, frame by frame (`chem_tool study pass --scenes`). A tag made of an
# address in memory, or of bytes never set, is another at every process: the picture then goes by chance, and only sometimes
# (a body's shape tag held its vessel's address, and one digest in several plays was another).
#   test_scene_every_run.sh <chem_tool>
set -u
tool=$1
RUNS=4
dir=$(mktemp -d "${TMPDIR:-/tmp}/scene_every_run.XXXXXX")
trap 'rm -rf "$dir"' EXIT
pids=()
for i in $(seq 1 $RUNS); do
	"$tool" study pass --scenes > "$dir/$i" 2> "$dir/$i.err" &
	pids+=($!)
done
for pid in "${pids[@]}"; do
	wait "$pid" || { echo "scene_every_run: a run failed"; cat "$dir"/*.err; exit 1; }
done
test "$(grep -c '^scene ' "$dir/1")" -ge 20 || { echo "scene_every_run: the plays have too few marks"; exit 1; }
bad=0
for i in $(seq 2 $RUNS); do
	cmp -s "$dir/1" "$dir/$i" || { bad=1; echo "scene_every_run: run $i gives the pass another scene than run 1, from:"; diff "$dir/1" "$dir/$i" | head -4; }
done
exit $bad
