#!/bin/bash
export LAB_SPARSE=3
native/build-core/lab_tests -tc="*a rivulet's top never steps back*,*running pour's bars are a quarter*" 2>&1 | grep -E "MESSAGE|ERROR|test cases|logged|values" | cut -c1-420 | sed "s/^/X /"
