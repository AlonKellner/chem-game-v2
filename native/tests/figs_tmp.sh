#!/bin/bash
export LAB_SPARSE=3 TRACE_AIM=1
native/build-core/lab_tests -tc="*part way up a layer the layers*" 2>&1 | grep -E "^AIM|ERROR|logged" | tail -60 | sed "s/^/T /"
