#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*checked-in JSON Schemas*,*a key declared*" 2>&1 | grep -E "ERROR|test cases|assertions" | cut -c1-200 | sed "s/^/X /"
