#!/bin/bash
# SCRATCH: a strict run checked against the golden, its output kept
native/build-core/chem_tool verify "$1" --catalogue data/experiments.json --modes strict --check bench/verify > "$OUT/check.txt" 2>&1
true
