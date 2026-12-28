#!/bin/bash
# TEMPSWEEP (to be removed): the bar's cases on three builds of the pour's pace and ease
mkdir -p /tmp/sw
B=native/build-core/lab_tests
PACE=1 NORAMP=1 $B -tc="bar target by side*" > /tmp/sw/one.txt 2>&1 &
PACE=2 NORAMP=1 $B -tc="bar target by side*" > /tmp/sw/two.txt 2>&1 &
$B -tc="bar target by side*" > /tmp/sw/ease.txt 2>&1 &
wait
for f in one two ease; do echo BUILD $f; grep -E "ERROR|doctest\] test cases" /tmp/sw/$f.txt | cut -c1-160; done
