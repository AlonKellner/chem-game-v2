#!/bin/bash
# TEMPFIG (to be removed)
export LAB_SPARSE=3
B=native/build-core/lab_tests
$B -tc="bar target by side*" 2>&1 | grep -E "ERROR|logged|values|test cases" | sed 's/^/ALL /' &
$B -tc="*true move of the pointer*" -s 2>&1 | grep -E "MESSAGE: MOVE" | sed 's/^/FIG /' &
wait
