#!/bin/bash
# (Stage 1186, scratch) one strip run on a runner: $1 the item (still|stirred[_base]), $2 the out dir
case "$1" in still*) F="drop splash? person-paced: a copper sulfate drop into still*" ;; stirred*) F="drop splash? person-paced: over stirred*" ;; esac
case "$1" in *_base) patch -p1 < tools/scratch1186/baseline.patch && cmake --build native/build-core --target lab_tests > "$2/build.txt" 2>&1 ;; esac
DROP_TRACE=1 DROP_SHOTS="$2" DROP_SHOTS_STEP=1 native/build-core/lab_tests -tc="$F" -s > "$2/log.txt" 2>&1
tail -4 "$2/log.txt"
case "$1" in *_base) patch -R -p1 < tools/scratch1186/baseline.patch && cmake --build native/build-core --target lab_tests >> "$2/build.txt" 2>&1 ;; esac
true
