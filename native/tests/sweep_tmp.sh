#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*Stage 1707*" 2>&1 | grep -E -B3 -A9 "ERROR:|largest move back|differs between" | cut -c1-500 | head -250 | sed "s/^/X /"
native/build-core/lab_tests -tc="*Stage 1707*" 2>&1 | grep -E "test cases|assertions" | sed "s/^/X /"
