#!/bin/sh
# (Stage 515, temporary) conv515.sh SWITCHES_PART: one part of alum, its samples against short steps; SWITCHES_CASE: a
# converge case, guided and at 1/60 s, against 1/240 s
set -e
part=${1##*_}; sw=${1%_*}
for s in $(echo "$sw" | tr '+' ' '); do case $s in base) export NO1=1 NO3=1 NO4=1;; nuc) export NUC=3;; nux) export NUC=10;; trap) export TRAP=1;; esac; done
case $part in
[0-3]) native/build-core/chem_tool pace alum --part "$part" --converge 1 > "$OUT/conv_$1.json" 2> "$OUT/conv_$1.err";;
*) native/build-core/chem_tool converge "data/converge/$part.json" 0.00416666666666667 0.0166666666666667 0 > "$OUT/conv_$1.txt" 2>&1;;
esac
