#!/bin/sh
# (Stage 540, temporary) dump540.sh NUDGE FROM TO STEPS: alum's play with the room NUDGE kelvin warmer, every cell after each step
T=$(mktemp -d); R=$(pwd); mkdir -p $T/native/build-core; cp native/build-core/chem_tool $T/native/build-core/; cp -R data $T/data
python3 - "$1" "$T/data/benches/alum.json" <<'P'
import json,sys
d=json.load(open(sys.argv[2])); d.setdefault("room",{}); d["room"]["celsius"]=d["room"].get("celsius",20)+float(sys.argv[1]); json.dump(d,open(sys.argv[2],"w"))
P
cd $T; CHEM_DUMP="$2 $3" $T/native/build-core/chem_tool pace alum --no-samples --to $4 2> $T/err | gzip > "$OUT/d$1.gz"; cp $T/err "$OUT/d$1.err"
