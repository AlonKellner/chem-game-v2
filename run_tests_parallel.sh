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
# (Stage 1405, docs/TDD_1405_A_HOME_OF_ITS_OWN.md) user:// in a home of the suite's own, empty and gone after it: in the player's, an
# experiment they had authored lengthened the list the tests press, and the tests wrote among their saves and exports
# What is removed at the end is what mktemp made and nothing else: with no home made, nothing runs and nothing is removed
# (the temp dir's path as it really is: macOS's ends in a slash, and on the // that made four tests failed; one mktemp keeps it, another not)
SUITE_TMP=$(cd "${TMPDIR:-/tmp}" > /dev/null && pwd -P) || SUITE_TMP=""
[ -n "$SUITE_TMP" ] && SUITE_HOME=$(mktemp -d "$SUITE_TMP/chem_gut_home.XXXXXX") || SUITE_HOME=""
ours() { [ -n "$SUITE_TMP" ] && case "$1" in "$SUITE_TMP"/chem_gut_home.*/*|*..*) return 1 ;; "$SUITE_TMP"/chem_gut_home.?*) [ -d "$1" ] ;; *) return 1 ;; esac; }
if ! ours "$SUITE_HOME"; then
	echo "!! no home made for the suite in ${TMPDIR:-/tmp} (mktemp gave '$SUITE_HOME'); not running it"
	exit 1
fi
trap 'ours "$SUITE_HOME" && rm -rf "$SUITE_HOME"' EXIT
mkdir -p "$SUITE_HOME/Library/Application Support" || exit 1
at_home() { env -u XDG_DATA_HOME HOME="$SUITE_HOME" "$@"; }
# every script of the project parses
for f in $(cd engines/godot && find tests $( [ -d scripts ] && echo scripts ) $( [ -d tools ] && echo tools ) -name "*.gd"); do
	if out=$(at_home "$GODOT" --headless --path engines/godot --check-only -s "res://$f" 2>&1 | grep -E "Parse Error|SCRIPT ERROR"); then
		echo "!! res://$f does not parse:"
		echo "$out" | sed 's/^/   /'
		exit 1
	fi
done
# (Stage 1733) the game itself, opened by a tool, keeps to the folder it is given (Windows: held by the package's smoke alone)
case "$(uname -s)" in Darwin|Linux) at_home python3 -I tools/own_user.py --try "$GODOT" || exit 1 ;; esac
LOG=$(mktemp "${TMPDIR:-/tmp}/chem_gut.XXXXXX")
# (Stage 797) at most SUITE_MOST_S (it takes some 20 s), and one stopped by it fails: hung, it held a runner two hours
at_home perl -e 'alarm shift; exec @ARGV' "${SUITE_MOST_S:-300}" "$GODOT" --headless --path engines/godot -s addons/gut/gut_cmdln.gd -gconfig= -gdir=res://tests -gprefix=test_ -gsuffix=.gd -gexit > "$LOG" 2>&1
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
if grep -qE "ObjectDB instances? (was |were )?leaked|resources? still in use" <<< "$clean"; then
	echo "!! objects leaked at exit (see $LOG)"
	status=1
fi
[ "${fail:-0}" != 0 ] && status=1
# (Stage 1405) held to it: what the tests wrote is there (Windows keeps user:// by APPDATA, not HOME: as before)
case "$(uname -s)" in Darwin|Linux)
	if [ -z "$(find "$SUITE_HOME" -type d -path "*app_userdata/*" -print -quit)" ]; then
		echo "!! the suite wrote nothing in its own home ($SUITE_HOME): it ran in the player's folder"
		status=1
	fi ;;
esac
echo "Passing (the Godot host's suite): ${pass:-0}   Failing: ${fail:-0}   Wall: $(( $(date +%s) - start ))s (log: $LOG)"
exit $status
