#!/bin/bash
# TEMPSWEEP (to be removed)
B=native/build-core/lab_tests
for p in 1 2; do echo PACE $p; PACE=$p NORAMP=1 $B -tc="bar target by side: at a person's pace, a pour aimed part way up a layer*" 2>&1 | grep -E "TR |ERROR|held" | cut -c1-230 | head -40; done
