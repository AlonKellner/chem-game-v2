#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*pour frame is its rounds*,*doubling the clock does not flash*,*what comes over as a hand's pour slows to drips*,*real frame rates of a hand's pour*,*pressed anew after it was let go*,*let go*turns the bottle back slowly*,*the let-go judged*" 2>&1 | grep -E "MESSAGE: (the steps|a piece|real)|ERROR|test cases|values|TEST CASE" | cut -c1-300 | sed "s/^/X /"
