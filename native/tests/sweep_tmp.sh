#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*pointer coming late*,*nothing pours with the pointer in the gap*,*a person pours the top of a layered*,*a lab saved with a rivulet running*" 2>&1 | grep -E -A6 "ERROR|test cases|assertions" | cut -c1-300 | sed "s/^/X /"
