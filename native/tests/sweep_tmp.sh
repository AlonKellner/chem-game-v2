#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*Stage 1707*,*rivulet*" 2>&1 | grep -E -A6 "ERROR|test cases|assertions" | cut -c1-300 | sed "s/^/X /"
