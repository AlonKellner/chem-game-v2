#!/usr/bin/env bash
# The Godot suite: the Godot host alone (engines/godot/tests); the game is
# tested natively (make check).
# Exit status nonzero if a test fails, a script does not load, or an object leaks.
#
#   ./run_tests_parallel.sh
#   SKIP_BUILD=1 ./run_tests_parallel.sh    # the extension is built already (gates.sh)
set -uo pipefail

GODOT="${GODOT_BIN:-godot}"
cd "$(dirname "$0")"

if [ -z "${SKIP_BUILD:-}" ] && ! GODOT_BIN="$GODOT" make native; then
	echo "!! native build failed (make native); not running the suite"
	exit 1
fi

start=$(date +%s)
# every script of the project parses
for f in $(cd engines/godot && find tests $( [ -d scripts ] && echo scripts ) $( [ -d tools ] && echo tools ) -name "*.gd"); do
	if out=$("$GODOT" --headless --path engines/godot --check-only -s "res://$f" 2>&1 | grep -E "Parse Error|SCRIPT ERROR"); then
		echo "!! res://$f does not parse:"
		echo "$out" | sed 's/^/   /'
		exit 1
	fi
done
LOG=$(mktemp "${TMPDIR:-/tmp}/chem_gut.XXXXXX")
# (Stage 797) at most SUITE_MOST_S (it takes some 20 s), and one stopped by it fails: hung, it held a runner two hours
perl -e 'alarm shift; exec @ARGV' "${SUITE_MOST_S:-300}" "$GODOT" --headless --path engines/godot -s addons/gut/gut_cmdln.gd -gconfig= -gdir=res://tests -gprefix=test_ -gsuffix=.gd -gexit > "$LOG" 2>&1
ended=$?
clean=$(sed 's/\x1b\[[0-9;]*m//g' "$LOG")
pass=$(grep -E "^Passing Tests" <<< "$clean" | awk '{print $3}')
fail=$(grep -E "^Failing Tests" <<< "$clean" | awk '{print $3}')
status=0
if [ "$ended" = 142 ]; then
	echo "!! the suite hung: stopped after ${SUITE_MOST_S:-300} s (see $LOG); its last lines:"
	tail -15 <<< "$clean" | sed 's/^/   /'
	status=1
fi
if [ -z "$pass" ]; then
	echo "!! the suite did not finish (see $LOG)"
	status=1
fi
if grep -qE "SCRIPT ERROR|Parse Error|Failed to load" <<< "$clean"; then
	echo "!! script errors (see $LOG):"
	grep -E "SCRIPT ERROR|Parse Error|Failed to load" <<< "$clean" | head -10 | sed 's/^/   /'
	status=1
fi
if grep -qE "ObjectDB instances leaked|resources still in use" <<< "$clean"; then
	echo "!! objects leaked at exit (see $LOG)"
	status=1
fi
[ "${fail:-0}" != 0 ] && status=1
echo "Passing (the Godot host's suite): ${pass:-0}   Failing: ${fail:-0}   Wall: $(( $(date +%s) - start ))s (log: $LOG)"
exit $status
