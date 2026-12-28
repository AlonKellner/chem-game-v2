#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*over the brim*,*rivulet*,*Stage 1707*" 2>&1 | grep -E -B3 -A9 "ERROR:|TEMPU|lengths; coat x" | cut -c1-700 | head -300 | sed "s/^/X /"
