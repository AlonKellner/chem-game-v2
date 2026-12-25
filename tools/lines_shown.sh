#!/usr/bin/env bash
# (Stage 1355, docs/TDD_1355_A_SMALLER_TREE.md) What a crash, an abort and an ASan report show of a build's debug information
# (native/build-core, RelWithDebInfo): each by the platform's own tools, file and line to be seen in all three.
#   bash tools/lines_shown.sh          # after make core (macOS: atos, lldb; Linux: gdb, installed on a runner if missing)
set -u
B=native/build-core
X=$PWD/$B/chem_tool
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
echo "== $(uname -s), lab.cpp built with:$(grep 'game/src/lab.cpp.o' $B/compile_commands.json | head -1 | grep -oE ' -g[a-z0-9-]*' | sort -u | tr '\n' ' ')"
echo "== a crash (SIGSEGV) while an experiment is verified"
"$X" verify titration > "$T/out" 2>&1 &
P=$!
sleep 3
if [ "$(uname -s)" = Darwin ]; then
	kill -SEGV $P
	wait $P 2> /dev/null
	sleep 15 # (the system writes its report)
	python3 -I - "$P" <<'E'
import glob, json, os, subprocess, sys
for path in sorted(glob.glob(os.path.expanduser("~/Library/Logs/DiagnosticReports/chem_tool-*.ips")), key=os.path.getmtime, reverse=True)[:5]:
    d = json.loads(open(path).read().split("\n", 1)[1])
    if d.get("pid") != int(sys.argv[1]):
        continue
    images, shown = d["usedImages"], 0
    for thread in d["threads"]:
        for f in thread.get("frames", []):
            i = images[f["imageIndex"]]
            if i.get("name") == "chem_tool" and shown < 5:
                at = subprocess.run(["atos", "-o", i["path"], "-l", hex(i["base"]), hex(i["base"] + f["imageOffset"])], capture_output=True, text=True).stdout.strip()
                print("  the report:", f.get("sourceFile"), f.get("sourceLine"), "| atos:", at[-90:])
                shown += 1
    break
else:
    print("  no report of this process was written")
E
	echo "== an abort, its backtrace"
	lldb -b -o "breakpoint set -r Lab::step" -o "run" -o "expr (void)abort()" -o "bt 8" -- "$X" verify titration 2>&1 | grep -E "frame #" | tail -8 | cut -c1-220
else
	command -v gdb > /dev/null || sudo apt-get install -y -q gdb > /dev/null 2>&1
	gdb -batch -ex "handle SIGSEGV stop" -p $P > /dev/null 2>&1
	kill -SEGV $P
	wait $P 2> /dev/null
	echo "  ended with $?"
	gdb -batch -ex "break lab::Lab::step" -ex "run" -ex "signal SIGSEGV" -ex "bt 8" --args "$X" verify titration 2> /dev/null | grep -E "^#|SIGSEGV" | head -9 | cut -c1-220
	echo "== an abort, its backtrace"
	gdb -batch -ex "break lab::Lab::step" -ex "run" -ex "signal SIGABRT" -ex "bt 8" --args "$X" verify titration 2> /dev/null | grep -E "^#|SIGABRT" | head -9 | cut -c1-220
fi
echo "== an ASan report of a planted overflow (planted.cpp:3), built with each flag"
printf '#include <vector>\nint at(const int *p, int i) {\n\treturn p[i];\n}\nint main(int c, char **) {\n\tstd::vector<int> v(4);\n\treturn at(v.data(), 3 + c);\n}\n' > "$T/planted.cpp"
for g in -g -gline-tables-only; do
	${CXX:-c++} -std=c++20 -O1 -fno-omit-frame-pointer -fno-inline -fsanitize=address $g "$T/planted.cpp" -o "$T/planted" || continue
	echo "  $g:"
	"$T/planted" 2>&1 | grep -E "ERROR|#[01] " | head -3 | sed "s#$T/##g" | cut -c1-160
done
