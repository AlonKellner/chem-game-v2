#!/bin/bash
# TEMPFIG (to be removed): the true move's figures on main's behaviour and on the stage's
B=native/build-core/lab_tests
NOBAND=1 $B -tc="*true move of the pointer*" 2>&1 | grep -E "^MOVE" | sed 's/^/MAIN /' &
$B -tc="*true move of the pointer*" 2>&1 | grep -E "^MOVE|ERROR|test cases" | sed 's/^/BAND /' &
NOBAND=1 $B -tc="*whenever the hand*" 2>&1 | grep -E "ERROR|test cases|a nudge" | sed 's/^/MAINSWEEP /' &
$B -tc="*whenever the hand*,*drawn where the pour began*" 2>&1 | grep -E "ERROR|test cases|a nudge|not " | sed 's/^/BANDSWEEP /' &
wait
