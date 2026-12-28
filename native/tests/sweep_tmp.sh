#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="TEMPWAVE*" -s 2>&1 | grep -E "^WAVE" | head -400 | sed "s/^/X /"
