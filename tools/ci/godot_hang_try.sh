#!/usr/bin/env bash
# (temporary, Stage 797) the suite 48 times, LAB_SOUND=$1: how many hang at Godot's exit, and where
set -u
v=$(cat engines/godot/GODOT_VERSION 2> /dev/null || echo 4.7-stable)
curl -fsSL --retry 5 -o "$RUNNER_TEMP/g.zip" "https://github.com/godotengine/godot/releases/download/$v/Godot_v${v}_linux.x86_64.zip"
unzip -q "$RUNNER_TEMP/g.zip" -d "$RUNNER_TEMP/g"; G="$RUNNER_TEMP/g/Godot_v${v}_linux.x86_64"
export GODOT_BIN=$G LAB_SOUND=$1 GODOT="$G"
mkdir -p "$OUT"
cmake -S native -B native/build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCHEM_BUILD_EXTENSION=ON -DCHEM_BUILD_TESTS=OFF -DCHEM_EXTENSION_OUTPUT_DIR="$PWD/engines/godot/bin" > /dev/null || exit 1
make native PICTURES=0 JOBS_EXT=4 > "$OUT/build.log" 2>&1 || { tail -30 "$OUT/build.log"; exit 1; }
one() {
	export HOME="$RUNNER_TEMP/h$1"; mkdir -p "$HOME"
	"$GODOT" --headless --path engines/godot -s addons/gut/gut_cmdln.gd -gconfig= -gdir=res://tests -gprefix=test_ -gsuffix=.gd -gexit > "$OUT/$1.log" 2>&1 &
	p=$!
	for _ in $(seq 90); do kill -0 $p 2> /dev/null || { wait $p; echo "$1 ended $?"; return; }; sleep 1; done
	echo "$1 HUNG"; sudo gdb -p $p -batch -ex "thread apply all bt 14" > "$OUT/$1.stacks" 2>&1; kill -9 $p
}
export -f one
"$G" --headless --path engines/godot --import > /dev/null 2>&1
seq 48 | xargs -P 4 -I{} bash -c 'one {}' | tee "$OUT/all.txt"
echo "LAB_SOUND=$1: hung $(grep -c HUNG "$OUT/all.txt") of 48"; grep -c "Passing Tests" "$OUT"/*.log | grep -vc ":0"
for f in $(ls "$OUT"/*.stacks 2> /dev/null | head -2); do grep -vE "^\[New|^warning" "$f" | cut -c1-200 | head -90; done
