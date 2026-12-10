#!/bin/sh
# Stage 404's probe: one nudged bench's strict run, its readings into $OUT (compared run with run; no record of the repo's)
mkdir -p "$OUT/rec"
native/build-core/chem_tool verify --catalogue "data/chaos_$1.json" --modes strict --rec""ord "$OUT/rec" > "$OUT/run.txt" 2>&1
echo "exit $?" >> "$OUT/run.txt"
