#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*a hand's pour begun again*" 2>&1 | grep -E "MESSAGE|ERROR|test cases|logged|values|DBG" | cut -c1-420 | sed "s/^/X /"
