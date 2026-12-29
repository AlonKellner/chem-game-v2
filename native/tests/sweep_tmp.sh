#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*pressed anew after it was let go*" 2>&1 | grep -E "MESSAGE: LETGO|test cases" | cut -c1-800 | sed "s/^/X /"
