#!/bin/bash
export LAB_SPARSE=3
for v in 0 1; do
  echo "VARIANT $v"
  RIVV=$v native/build-core/lab_tests -tc="TEMPRIVV*" -s 2>&1 | grep -E "^RIV" | head -70
done | sed "s/^/X /"
echo "X GAME"
RIVT=1 RIVV=0 native/build-core/lab_tests -tc="*over the brim*poured by hand at 35*" 2>&1 | grep -E "^PT " | sed -n 330,420p | sed "s/^/X /"
echo "X GAME1"
RIVT=1 RIVV=1 native/build-core/lab_tests -tc="*over the brim*poured by hand at 35*" 2>&1 | grep -E "^PT " | sed -n 330,420p | sed "s/^/X /"
