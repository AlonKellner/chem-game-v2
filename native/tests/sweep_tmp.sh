#!/bin/bash
export LAB_SPARSE=3
for f in 1.0 1.25 1.5 2.0; do
echo "FACTOR $f" | sed "s/^/X /"
BACKX=$f native/build-core/lab_tests -tc="*pressed anew after it was let go*" 2>&1 | grep -E "MESSAGE: [0-9]+ fps, [0-9]+ mL left: let go|ERROR|test cases" | cut -c1-420 | sed "s/^/X /"
done
