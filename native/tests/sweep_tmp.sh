#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*bar target by side*,*bar boundaries*,*twice as quick*,*bar's second at the lip*,*pass over*,*pair's chips*,*moved while it pours*,*top of a layered*,*bar is filled with what*" 2>&1 | grep -E "ERROR|test cases|assertions|all but" | cut -c1-300 | sed "s/^/X /"
