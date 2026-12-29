#!/usr/bin/env bash
# (Stage 1405) run_tests_parallel.sh's home for the Godot suite, on a throwaway project with a stand-in for Godot: with no home
# made nothing is run and nothing removed; made, the suite's user:// is there and it is gone after; not used, the suite fails.
#   tools/test_suite_home.sh [the script to test]
set -uo pipefail
SCRIPT="${1:-$(cd "$(dirname "$0")/.." && pwd)/run_tests_parallel.sh}"
D=$(mktemp -d "${TMPDIR:-/tmp}/chem_suite_home_test.XXXXXX") && [ -n "$D" ] && [ -d "$D" ] || exit 1
R=$(cd "$D" && pwd -P)  # as the script finds it
trap 'rm -rf "$D"' EXIT
bad=0
fail() { echo "!! $1"; bad=1; }

fresh() {  # a project, a folder beside it, a player's home and an empty temp dir, each with a file to miss
	rm -rf "$D/repo" "$D/other" "$D/player" "$D/tmp" "$D/bin" "$D/ran"
	mkdir -p "$D/repo/engines/godot/tests" "$D/repo/tools" "$D/other" "$D/player" "$D/tmp" "$D/bin"
	touch "$D/repo/kept" "$D/repo/engines/godot/tests/a.gd" "$D/other/kept" "$D/player/kept"
	cp "$SCRIPT" "$D/repo/run_tests_parallel.sh"
	cat > "$D/godot" <<-'EOF'
		#!/usr/bin/env bash
		echo ran >> "$RAN"
		case "$*" in *--check-only*) exit 0 ;; esac
		[ -n "${NO_WRITE:-}" ] || mkdir -p "$HOME/Library/Application Support/Godot/app_userdata/Chem"
		echo "Passing Tests 1"
	EOF
	chmod +x "$D/godot"
	# (Stage 1733) a stand-in for the try of the game in a folder of its own: how it ends is TRY_ENDS
	printf 'import os, sys\nsys.exit(int(os.environ.get("TRY_ENDS", "0")))\n' > "$D/repo/tools/own_user.py"
}
run() {  # TMPDIR, then what else its environment has
	local t=$1; shift
	env HOME="$D/player" TMPDIR="$t" RAN="$D/ran" GODOT_BIN="$D/godot" SKIP_BUILD=1 "$@" bash "$D/repo/run_tests_parallel.sh" > "$D/out" 2>&1
}
whole() {
	[ -f "$D/repo/kept" ] && [ -f "$D/repo/engines/godot/tests/a.gd" ] && [ -f "$D/repo/run_tests_parallel.sh" ] || fail "$1: the project was touched"
	[ -f "$D/other/kept" ] || fail "$1: a folder beside it was removed"
	[ "$(ls -A "$D/player")" = kept ] || fail "$1: the player's home was written in"
}
refused() {
	[ "$2" != 0 ] || fail "$1: it exits 0"
	[ ! -e "$D/ran" ] || fail "$1: Godot was run"
	whole "$1"
}

fresh; run "$D/none"; refused "a temp dir that is not there" $?
fresh; chmod 500 "$D/tmp"
if touch "$D/tmp/probe" 2>/dev/null; then rm -f "$D/tmp/probe"  # (root writes everywhere)
else run "$D/tmp"; refused "a temp dir that can't be written" $?; fi
chmod 700 "$D/tmp"
for says in "" "$R/other" "$R/tmp/chem_gut_home.x/../../other" "$R/tmp/chem_gut_home.none"; do
	fresh; printf '#!/bin/sh\necho "%s"\n' "$says" > "$D/bin/mktemp"; chmod +x "$D/bin/mktemp"; mkdir "$D/tmp/chem_gut_home.x"
	run "$D/tmp" PATH="$D/bin:$PATH"; refused "mktemp says '$says'" $?
done
# (a mktemp that tidies a // in its template, as the runners' does, and one that keeps it)
for t in "$R/tmp" "$R/tmp/" "$R//tmp"; do for tidy in "" 1; do
	fresh
	[ -z "$tidy" ] || { printf '#!/usr/bin/env bash\nexec "%s" "${@//\/\///}"\n' "$(command -v mktemp)" > "$D/bin/mktemp"; chmod +x "$D/bin/mktemp"; }
	run "$t" PATH="$D/bin:$PATH"; r=$?
	[ $r = 0 ] && [ -e "$D/ran" ] || { fail "a good run in $t: exits $r"; cat "$D/out"; }
	[ -z "$(find "$D/tmp" -name 'chem_gut_home*')" ] || fail "a good run in $t: its home is left"
	whole "a good run in $t"
done; done
fresh; run "$D/tmp" NO_WRITE=1; [ $? != 0 ] || fail "nothing written in its home: it exits 0"
whole "nothing written in its home"
fresh; run "$D/tmp" TRY_ENDS=1; [ $? != 0 ] || fail "the game not kept to its folder: it exits 0"
! grep -q "Passing Tests" "$D/out" || fail "the game not kept to its folder: the suite was played"
whole "the game not kept to its folder"
[ $bad = 0 ] && echo "suite_home: ok"
exit $bad
