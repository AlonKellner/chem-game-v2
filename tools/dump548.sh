#!/bin/sh
# (Stage 548, temporary) dump548.sh ID@KELVIN@STEPS: ID's play with its room KELVIN warmer, every cell after each step, and where each step of the tutorial stands
I=${1%%@*}; N=${1#*@}; TO=${N#*@}; N=${N%@*}; T=$(mktemp -d); mkdir -p $T/native/build-core; cp native/build-core/chem_tool $T/native/build-core/; cp -R data $T/data
python3 - "$I" "$N" "$T/data" <<'P'
import json,sys
i,n,d=sys.argv[1:]
e=next(e for e in json.load(open(d+'/experiments.json'))['experiments'] if e['id']==i); p=d+'/'+e['bench']
b=json.load(open(p)); b['room']['celsius']+=float(n); json.dump(b,open(p,'w'))
P
cd $T; CHEM_PACE_AT="none" CHEM_DUMP="0 1e12" $T/native/build-core/chem_tool pace $I --no-samples --to $TO 2> "$OUT/$I@$N.err" | gzip > "$OUT/$I@$N.gz"
