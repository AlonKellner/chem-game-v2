#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*over the brim*,*rivulet*,*Stage 1707*" 2>&1 | grep -E -B3 -A9 "ERROR:|lengths; coat x|went back" | cut -c1-600 | head -250 | sed "s/^/X /"
