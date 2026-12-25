#!/usr/bin/env bash
# (Stage 1355, docs/TDD_1355_A_SMALLER_TREE.md) What a crash, an abort and an ASan report show of a build's debug information
# (native/build-core, RelWithDebInfo): each by the platform's own tools, file and line to be seen in all three.
#   bash tools/lines_shown.sh          # after make core (macOS: the system's crash reports; Linux: gdb, installed if missing)
set -u
B=native/build-core
X=$PWD/$B/chem_tool
T=$(mktemp -d)
trap 'rm -rf "$T"' EXIT
echo "== $(uname -s), lab.cpp built with:$(grep 'game/src/lab.cpp.o' $B/compile_commands.json | head -1 | grep -oE ' -g[a-z0-9-]*' | sort -u | tr '\n' ' ')"
cat > "$T/report.py" <<'E'
import glob, json, os, sys, time
found = None
for _ in range(30):  # (the system writes its report some seconds later)
    for path in glob.glob(os.path.expanduser("~/Library/Logs/DiagnosticReports/chem_tool-*.ips")):
        try:
            d = json.loads(open(path).read().split("\n", 1)[1])
        except (ValueError, IndexError):
            continue
        if d.get("pid") == int(sys.argv[1]) and time.time() - os.path.getmtime(path) < 300:
            found = d
    if found:
        break
    time.sleep(2)
if not found:
    sys.exit("  no report of this process in 60 s")
print("  the report:", found["exception"].get("signal"))
shown = 0
for thread in found["threads"]:
    for f in thread.get("frames", []):
        i = found["usedImages"][f["imageIndex"]]
        if i.get("name") == "chem_tool" and shown < 5:
            print("  ", (f.get("symbol") or "?")[:70], f.get("sourceFile"), f.get("sourceLine"))
            shown += 1
E
for SIGNAL in SEGV ABRT; do
	echo "== a run ended by SIG$SIGNAL while an experiment is verified"
	"$X" verify titration > "$T/out" 2>&1 &
	P=$!
	sleep 3
	if [ "$(uname -s)" = Darwin ]; then
		kill -$SIGNAL $P || echo "  it had ended"
		wait $P 2> /dev/null
		python3 -I "$T/report.py" $P
	else
		command -v gdb > /dev/null || sudo apt-get install -y -q gdb > /dev/null 2>&1
		sudo -n true 2> /dev/null && AS=sudo || AS=
		(
			sleep 3
			kill -$SIGNAL $P
		) &
		$AS gdb -p $P -batch -ex "continue" -ex "thread apply all bt 8" 2> /dev/null | grep -E "received signal|^#.* at .*:[0-9]+$" | head -7 | cut -c1-200
		kill -9 $P 2> /dev/null
		wait $P 2> /dev/null
	fi
done
echo "== an ASan report of a planted overflow (planted.cpp:3), built with each flag"
printf '#include <vector>\nint at(const int *p, int i) {\n\treturn p[i];\n}\nint main(int c, char **) {\n\tstd::vector<int> v(4);\n\treturn at(v.data(), 3 + c);\n}\n' > "$T/planted.cpp"
for g in -g -gline-tables-only; do
	${CXX:-c++} -std=c++20 -O1 -fno-omit-frame-pointer -fno-inline -fsanitize=address $g "$T/planted.cpp" -o "$T/planted" || continue
	echo "  $g:"
	"$T/planted" 2>&1 | grep -E "ERROR|#[01] " | head -3 | sed "s#$T/##g" | cut -c1-160
done
