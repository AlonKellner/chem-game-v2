#!/bin/sh
# (temporary) tally.sh ID: what ID's equilibrium solves come to in its play
R=$(native/build-core/chem_tool pace "$1" --no-samples 2> /tmp/tally.$$); T=$(grep TALLY /tmp/tally.$$)
echo "T $1 | $T | $(echo "$R" | grep -oE '"(steps|work)":[^,}]*' | tr '\n' ' ')" | tee "$OUT/$1.txt"
