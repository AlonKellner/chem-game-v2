#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*over the brim*poured by hand at 35*,*Stage 1707*" 2>&1 | grep -E -B3 -A9 "ERROR:" | cut -c1-500 | head -120 | sed "s/^/X /"
native/build-core/lab_tests -tc="*over the brim*poured by hand at 35*" 2>&1 | grep -E "^(OVF|RO |RN )" | awk '/^OVF/{on=1} on{print}' | head -150 | sed "s/^/X /"
