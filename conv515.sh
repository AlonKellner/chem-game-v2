#!/bin/sh
# (Stage 515, temporary) one part of alum, its samples against short steps: conv515.sh SWITCHES_PART
set -e
part=${1##*_}; sw=${1%_*}
for s in $(echo "$sw" | tr '+' ' '); do case $s in base) export NO1=1 NO3=1 NO4=1;; nuc) export NUC=3;; esac; done
native/build-core/chem_tool pace alum --part "$part" --converge 1 > "$OUT/conv_$1.json" 2> "$OUT/conv_$1.err"
