#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*nothing pours with the pointer in the gap*,*a pour by hand held still waits*,*pointer coming late*,*a person pours the top of a layered*,*once the pour has begun*,*tick*" 2>&1 | grep -E -A7 "ERROR|TEST CASE" | cut -c1-360 | sed "s/^/X /"
native/build-core/lab_tests -tc="*a rivulet's top never steps back*" 2>&1 | grep -E "MESSAGE|ERROR|test cases" | cut -c1-300 | sed "s/^/X /"
