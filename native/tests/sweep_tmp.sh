#!/bin/bash
# TEMPSWEEP (to be removed): three builds of the pour's pace and ease, the nudge sweep of Stage 1673
mkdir -p /tmp/sw
B=native/build-core/lab_tests
PACE=1 NORAMP=1 $B -tc="TEMPSWEEP*" > /tmp/sw/one.txt 2>&1 &
PACE=2 NORAMP=1 $B -tc="TEMPSWEEP*" > /tmp/sw/two.txt 2>&1 &
$B -tc="TEMPSWEEP*" > /tmp/sw/ease.txt 2>&1 &
wait
for f in one two ease; do echo BUILD $f; grep -E "SWEEP|ERROR" /tmp/sw/$f.txt | cut -c1-120; done
