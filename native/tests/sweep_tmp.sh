#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*pressed anew after it was let go*,*approach hands over to its pour*,*a hand's pour begun again*" 2>&1 | grep -E "MESSAGE: (WORST|[0-9]+ fps, [0-9]+ mL left: let go)|ERROR|test cases|hand-over" | cut -c1-420 | sed "s/^/X /"
