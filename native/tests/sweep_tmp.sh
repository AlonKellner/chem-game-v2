#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*pressed anew after it was let go*,*the let-go judged*,*let go*turns the bottle back slowly*" 2>&1 | grep -E "MESSAGE: (LETGO|WORST|[0-9]+ fps, [0-9]+ mL left: let go)|ERROR|test cases" | cut -c1-420 | sed "s/^/X /"
