#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*a hand's pour begun again*,*what is in the air falls*,*approach hands over to its pour*,*a lab saved with a rivulet running*" 2>&1 | grep -E "MESSAGE|ERROR|test cases|logged|values" | cut -c1-420 | sed "s/^/X /"
