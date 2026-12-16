#!/bin/sh
# (Stage 548, temporary) nudged.sh ID@KELVIN: ID's strict play with its room KELVIN warmer, against its record: how far its readings move
I=${1%@*}; N=${1#*@}; R=$(pwd); T=$(mktemp -d); mkdir -p $T/native/build-core; cp native/build-core/chem_tool $T/native/build-core/; cp -R data $T/data; cp -R bench $T/bench
[ -d native/game ] && ln -s $R/native/game $T/native/game
python3 - "$I" "$N" "$T/data" <<'P'
import json,sys
i,n,d=sys.argv[1:]
e=next(e for e in json.load(open(d+'/experiments.json'))['experiments'] if e['id']==i); p=d+'/'+e['bench']
b=json.load(open(p)); r=b.setdefault('room',{}); r['celsius']=r.get('celsius',20)+float(n); json.dump(b,open(p,'w'))
P
cd $T; $T/native/build-core/chem_tool verify $I --modes strict --check bench/verify > "$OUT/$1.txt" 2>&1
cat "$OUT/$1.txt" | head -12; grep -q "^ok  " "$OUT/$1.txt"
