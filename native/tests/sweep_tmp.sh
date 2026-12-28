#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*twice as quick*,*bar's second at the lip*,*pass over*,*pair's chips*,*moved while it pours*,*layered beaker*top of a layered*,*bar target by side*,*pointer coming late*,*bar is filled with what*" 2>&1 | grep -E "MESSAGE|ERROR|test cases|assertions|all but" | cut -c1-300 | sed "s/^/X /"
