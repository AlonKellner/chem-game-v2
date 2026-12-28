#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*over the brim*,*rivulet*,*Stage 1707*" 2>&1 | grep -E -B3 -A9 "ERROR:|frame [0-9]+: top|turned back|differs between" | cut -c1-500 | head -250 | sed "s/^/X /"
