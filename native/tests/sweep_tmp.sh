#!/bin/bash
export LAB_SPARSE=3
for v in 0 1 2; do
  echo "VARIANT $v"
  RIVV=$v native/build-core/lab_tests -tc="TEMPRIVV*" -s 2>&1 | grep -E "^RIV" | head -70
done | sed "s/^/X /"
