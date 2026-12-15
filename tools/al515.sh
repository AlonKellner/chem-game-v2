#!/bin/sh
# (Stage 515, temporary) al515.sh GRAINS_DIVISOR: alum played whole at 1/60 s over DIVISOR, the grains corrected (1) or not (0)
g=${1%_*}; export STEP515=${1#*_}
[ "$g" = 0 ] && export GR515=1
for r in "warning 1 s" "crucible pH"; do
	CHEM_PACE_AT="$r" native/build-core/chem_tool pace alum --no-samples --to 21 > /dev/null 2> "$OUT/$1_$(echo $r | tr ' ' '_').txt" &
done
wait
