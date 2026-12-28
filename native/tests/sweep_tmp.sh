#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*rivulet*brim*Stage 1707*" -s 2>&1 | grep -E "^TAB" | sed "s/^/X /"
