#!/bin/sh
# chemsim's tests (Stage 711, T-HEAD-2; docs/TDD_710_CHEMSIM_COMMANDS.md): the binary run as a person runs it, its
# output and its exit code. sh chemsim.sh BINARY REPO_ROOT CASE (a ctest entry a case: native/CMakeLists.txt)
set -u
bin=$1 root=$2 case=$3
here=$root/native/tests/headless
out=${TMPDIR:-/tmp}/chemsim_test.$$
mkdir -p "$out"
trap 'rm -rf "$out"' EXIT
cd "$root" || exit 1
failed=0
no() { echo "FAIL ($case): $*" >&2; failed=1; }
# exits CODE COMMAND...: the command's exit code is CODE
exits() { want=$1; shift; "$@" > "$out/stdout" 2> "$out/stderr"; got=$?; [ "$got" = "$want" ] || { no "exit $got, not $want: $*"; cat "$out/stderr" >&2; }; }

case $case in
help)
	exits 0 "$bin" help; grep -q '^  run ' "$out/stdout" || no "help lists no run"
	exits 0 "$bin" run --help; grep -q '^usage: .* run SCRIPT' "$out/stdout" || no "run --help"
	"$bin" help run > "$out/a"; "$bin" run --help > "$out/b"; cmp -s "$out/a" "$out/b" || no "help run and run --help differ"
	exits 2 "$bin"; exits 2 "$bin" no_such_verb; exits 2 "$bin" help no_such_verb
	exits 2 "$bin" species --no-such-option ;;
version)
	exits 0 "$bin" version; grep -q 'C API' "$out/stdout" || no "version"
	exits 0 "$bin" version --json; grep -q '"format": "chemsim-version/1"' "$out/stdout" || no "version --json"
	exits 0 "$bin" version --data data --json; grep -q '"data_hash"' "$out/stdout" || no "version --data"
	exits 2 "$bin" version --data no_such_folder ;;
species)
	exits 0 "$bin" species; [ "$(wc -l < "$out/stdout")" -ge 50 ] || no "species: fewer than 50"
	exits 0 "$bin" species water; grep -q '^water  *H2O ' "$out/stdout" || no "species water"
	exits 0 "$bin" species --json; grep -q '"format": "chemsim-species/1"' "$out/stdout" || no "species --json"
	exits 0 "$bin" species no_such_substance; [ ! -s "$out/stdout" ] || no "a query that matches nothing printed" ;;
reactions)
	exits 0 "$bin" reactions; [ "$(wc -l < "$out/stdout")" -ge 10 ] || no "reactions: fewer than 10"
	exits 0 "$bin" reactions malachite; grep -q -- '->' "$out/stdout" || no "reactions malachite"
	exits 0 "$bin" reactions --json; grep -q '"format": "chemsim-reactions/1"' "$out/stdout" || no "reactions --json" ;;
check)
	exits 0 "$bin" check data/benches/lab.json data/sessions/demo.json "$here/short.json"
	grep -q 'lab.json: chem-bench/2' "$out/stdout" || no "check: a bench"
	exits 2 "$bin" check "$here/not_a_session.json"; grep -q colour "$out/stderr" || no "check: the stray key not named"
	exits 2 "$bin" check "$here/chemsim.sh"; exits 2 "$bin" check no_such_file.json; exits 2 "$bin" check
	exits 2 "$bin" check --json data/benches/lab.json "$here/not_a_session.json"
	grep -q '"ok": false' "$out/stdout" && grep -q '"ok": true' "$out/stdout" || no "check --json" ;;
run)
	exits 0 "$bin" run "$here/short.json"; head -1 "$out/stdout" | grep -q , || no "run: no CSV notebook"
	grep -q 'every conservation law held' "$out/stderr" || no "run: the laws not said"
	exits 0 "$bin" -q run "$here/short.json" --digest; d1=$(cat "$out/stdout"); [ ! -s "$out/stderr" ] || no "-q wrote to stderr"
	echo "$d1" | grep -Eq '^[0-9a-f]{16,}$' || no "run --digest: $d1"
	exits 0 "$bin" run "$here/short.json" --json -q; grep -q "\"digest\": \"$d1\"" "$out/stdout" || no "run --json: not the digest"
	grep -q '"format": "chem-notebook/1"' "$out/stdout" || no "run --json: no notebook"
	exits 0 "$bin" -C "$here" run short.json --digest -q; [ "$(cat "$out/stdout")" = "$d1" ] || no "-C: another digest"
	exits 0 "$bin" run "$here/short.json" --data data --digest -q; [ "$(cat "$out/stdout")" = "$d1" ] || no "--data data: another digest"
	exits 0 "$bin" run "$here/short.json" --format json -q; grep -q '"format": "chem-notebook/1"' "$out/stdout" || no "--format json"
	# the lab chem_tool records: the pressure session's digest its record's last (bench/sessions, D1)
	exits 0 "$bin" -q run data/sessions/pressure.json --digest
	tail -1 bench/sessions/pressure.jsonl | grep -q "\"digest\":\"$(cat "$out/stdout")\"" || no "pressure: not its record's digest" ;;
run_out)
	exits 0 "$bin" -q run "$here/short.json" --out "$out/run" --save "$out/end.json"
	for f in notebook.json notebook.csv notebook-wide.csv final.save.json run.json; do [ -s "$out/run/$f" ] || no "--out: no $f"; done
	[ ! -s "$out/stdout" ] || no "--out: stdout not empty"
	cmp -s "$out/end.json" "$out/run/final.save.json" || no "--save and --out's save differ"
	exits 0 "$bin" check "$out/end.json" ;;
exits)
	exits 1 "$bin" run "$here/refused.json"; grep -q 'command 1 refused' "$out/stderr" || no "refused: the command not named"
	exits 2 "$bin" run "$here/not_a_session.json"; exits 2 "$bin" run no_such_script.json; exits 2 "$bin" run
	exits 2 "$bin" run "$here/short.json" --bench no_such_bench.json; exits 2 "$bin" run "$here/short.json" --format xml
	exits 2 "$bin" run "$here/short.json" --data no_such_folder ;;
examples)
	# every verb's help ends with an example that runs as written, from the repository's root (TDD 710 §2)
	for v in $("$bin" help | sed -n 's/^  \([a-z]*\) .*/\1/p'); do
		ex=$("$bin" help "$v" | sed -n '/^example:/{n;s/^  [^ ]* //;p;}')
		[ -n "$ex" ] || { no "$v: no example"; continue; }
		# shellcheck disable=SC2086
		exits 0 "$bin" $ex
	done ;;
*) no "no case $case"; ;;
esac
exit $failed
