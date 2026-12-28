#!/bin/bash
# TEMPRUN (to be removed): the two items in parallel
export LAB_SPARSE=3
B=native/build-core/lab_tests
$B -tc="bar target by side*" 2>&1 | grep -E "ERROR|logged|values|test cases" | grep -v "kn :=" | sed 's/^/BAR /' &
$B -tc="*over the brim*uneven frames*" 2>&1 | grep -E "ERROR|values|frame [0-9]+:|poured over|test cases" | sed 's/^/OVB /' &
wait
