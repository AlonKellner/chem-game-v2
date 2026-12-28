#!/bin/bash
export LAB_SPARSE=3
for v in 0 1; do
RIVT=1 RIVV=$v native/build-core/lab_tests -tc="*over the brim*poured by hand at 35*" 2>&1 | grep -E "^PT |to and fro|lengths; coat" | sed -n 180,300p | sed "s/^/X$v /"
done
