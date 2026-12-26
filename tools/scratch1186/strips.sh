#!/bin/bash
# (Stage 1186, scratch) a short strip on a runner: 33 to 150 ms after the landing, every other 1/120 s frame, the surface to the floor; $1 still|stirred, $2 the out dir
case "$1" in still*) F="drop splash? person-paced: a copper sulfate drop into still*" ;; stirred*) F="drop splash? person-paced: over stirred*" ;; esac
patch -p1 < tools/scratch1186/window.patch && cmake --build native/build-core --target lab_tests > "$2/build.txt" 2>&1
DROP_SHOTS_WINDOW=1 DROP_SHOTS="$2" DROP_SHOTS_STEP=1 native/build-core/lab_tests -tc="$F" -s > "$2/log.txt" 2>&1
tail -4 "$2/log.txt"
patch -R -p1 < tools/scratch1186/window.patch
true
