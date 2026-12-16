#!/bin/sh
# (Stage 540, temporary) al540.sh NUDGE: alum's play with the room NUDGE kelvin warmer: when its drying wait ends
T=$(mktemp -d); R=$(pwd); mkdir -p $T/native/build-core; cp native/build-core/chem_tool $T/native/build-core/; cp -R data $T/data
[ -d native/game ] && ln -s $R/native/game $T/native/game
python3 - "$1" "$T/data/benches/alum.json" <<'E'
import json,sys
d=json.load(open(sys.argv[2])); d.setdefault("room",{}); d["room"]["celsius"]=d["room"].get("celsius",20)+float(sys.argv[1]); json.dump(d,open(sys.argv[2],"w"))
E
cd $T; for r in "crucible water l g" "crucible ethanol l g" "flask potassium_alum s g"; do
	CHEM_PACE_AT="$r" $T/native/build-core/chem_tool pace alum --no-samples --to 21 > /dev/null 2> "$OUT/n$1_$(echo $r | cut -d' ' -f2).txt" &
done; wait
