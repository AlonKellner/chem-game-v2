#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*approach hands over to its pour*,*a lab saved with a rivulet running*,*what is in the air falls*" 2>&1 | grep -E "MESSAGE|ERROR|test cases|logged|values" | cut -c1-400 | sed "s/^/X /"
