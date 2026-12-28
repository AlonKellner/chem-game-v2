#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*over the brim*uneven frames*" 2>&1 | grep -E "^(OVF|RN )" | awk '/^OVF/{on=1} on{print}' | head -200 | sed "s/^/X /"
