#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*over the brim*poured by hand at 35*" 2>&1 | grep -E "^(OVF|OVY|RO )" | awk '/^OVF/{on=1} on{print}' | head -120 | sed "s/^/X /"
