#!/bin/bash
# TEMPRUN (to be removed)
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*over the brim*uneven frames*" 2>&1 | grep -E "^OVT" | sed 's/^/X /'
