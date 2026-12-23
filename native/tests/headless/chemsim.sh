#!/bin/sh
# chemsim's tests (Stage 711, T-HEAD-2; docs/TDD_710_CHEMSIM_COMMANDS.md): the binary run as a person runs it, its
# output and its exit code. sh chemsim.sh BINARY REPO_ROOT CASE (a ctest entry a case: native/CMakeLists.txt)
set -u
bin=$1 root=$2 case=$3
case $bin in /*) ;; *) bin=$(pwd)/$bin ;; esac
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
	# every verb's help ends with an example that runs as written (TDD 710 §2): in the order help lists them, in a
	# folder beside the repository's data (run's makes the save the later ones read)
	mkdir -p "$out/ex" && ln -s "$root/data" "$out/ex/data" && cd "$out/ex" || exit 1
	for v in $("$bin" help | sed -n 's/^  \([a-z]*\) .*/\1/p'); do
		ex=$("$bin" help "$v" | sed -n '/^example:/{n;s/^  [^ ]* //;p;}')
		[ -n "$ex" ] || { no "$v: no example"; continue; }
		eval "exits 0 \"\$bin\" $ex" < /dev/null
	done ;;
resume)
	# (Stage 717) a lab saved and gone on with is the lab that never stopped: run --from and step against one run
	exits 0 "$bin" -q run "$here/short.json" --save "$out/whole.json" --digest; whole=$(cat "$out/stdout")
	exits 0 "$bin" -q run "$here/lit.json" --save "$out/lit.json" --digest
	exits 0 "$bin" -q run "$here/wait30.json" --from "$out/lit.json" --digest; [ "$(cat "$out/stdout")" = "$whole" ] || no "run --from: another lab"
	exits 0 "$bin" step "$out/lit.json" --for 30s --save "$out/stepped.json"
	exits 0 "$bin" diff "$out/whole.json" "$out/stepped.json"; grep -q '^the same lab' "$out/stdout" || no "step: another lab"
	exits 0 "$bin" step "$out/lit.json" --for 0.5m; cmp -s "$out/stdout" "$out/stepped.json" || no "step to stdout: another save"
	exits 0 "$bin" diff "$out/lit.json" "$out/whole.json" --json; grep -q '"same": false' "$out/stdout" || no "diff --json"
	grep -q '"what": "celsius"' "$out/stdout" || no "diff: the flask's temperature not among the changes"
	exits 2 "$bin" run "$here/wait30.json" --from "$out/lit.json" --bench data/benches/pressure.json
	exits 2 "$bin" step "$out/lit.json" --for 30; exits 2 "$bin" step "$out/lit.json"; exits 2 "$bin" step no_such_save.json --for 1s
	exits 2 "$bin" step "$here/short.json" --for 1s ;;
until)
	exits 0 "$bin" -q run "$here/short.json" --until 10s --save "$out/u10.json"
	exits 0 "$bin" show "$out/u10.json" --json; grep -q '"seconds": 10.0' "$out/stdout" || no "--until 10s: not at 10 s"
	exits 0 "$bin" -q run "$here/short.json" --until 1m --save "$out/u60.json"
	exits 0 "$bin" show "$out/u60.json" --json; grep -q '"seconds": 60.0' "$out/stdout" || no "--until 1m: not at 60 s"
	exits 2 "$bin" run "$here/short.json" --until soon ;;
save)
	exits 0 "$bin" -q run "$here/short.json" --save "$out/s.json" --out "$out/run"
	exits 0 "$bin" read "$out/s.json" flask; grep -q '^flask celsius ' "$out/stdout" || no "read flask"
	exits 0 "$bin" read "$out/s.json" --json; grep -q '"format": "chemsim-readings/1"' "$out/stdout" || no "read --json"
	exits 0 "$bin" show "$out/s.json" flask; grep -q '^  H2O(l) ' "$out/stdout" || no "show flask: no water"
	exits 0 "$bin" show "$out/s.json" --json; grep -q '"format": "chemsim-show/1"' "$out/stdout" || no "show --json"
	exits 0 "$bin" export "$out/s.json" --format csv; cmp -s "$out/stdout" "$out/run/notebook.csv" || no "export SAVE: not run's notebook"
	exits 0 "$bin" export "$out/run" --format wide --out "$out/w.csv"; cmp -s "$out/w.csv" "$out/run/notebook-wide.csv" || no "export RUN"
	exits 0 "$bin" do "$out/s.json" '{"do": "valve", "burner": "burner", "to": 0}' --save "$out/off.json"
	exits 1 "$bin" do "$out/s.json" '{"do": "heat", "burner": "burner", "vessel": "no_such_flask"}'
	exits 2 "$bin" do "$out/s.json" '{"do": "valve", "burner": "burner", "to": 0, "too": 1}'; grep -q too "$out/stderr" || no "do: the stray key not named"
	exits 2 "$bin" do "$out/s.json" 'not json'; exits 2 "$bin" export "$out/s.json" --format xml; exits 2 "$bin" read ;;
words)
	# (Stage 717, q202) the phrase table as the binary has it: each example means its JSON, field for field
	exits 0 "$bin" help words --json; cp "$out/stdout" "$out/words.json"
	python3 -I -c 'import json,sys; rows=json.load(open(sys.argv[1]))["phrases"]; assert len(rows) >= 20, len(rows); open(sys.argv[2], "w").write("".join(r["example"] + "\n" for r in rows))' "$out/words.json" "$out/ex.chem" || no "help words --json"
	exits 0 "$bin" check --json "$out/ex.chem"
	python3 -I -c '
import json, sys
rows = json.load(open(sys.argv[1]))["phrases"]
got = json.load(open(sys.argv[2]))["files"][0]["session"]["script"]
bad = [(r["example"], g, r["means"]) for r, g in zip(rows, got) if g != r["means"]]
for b in bad: print("FAIL (words): %s: %s, not %s" % b, file=sys.stderr)
sys.exit(1 if bad or len(got) != len(rows) else 0)' "$out/words.json" "$out/stdout" || no "a phrase does not mean its JSON"
	# a script in words is the lab its JSON twin is
	exits 0 "$bin" -q run "$here/short.json" --digest; json_digest=$(cat "$out/stdout")
	exits 0 "$bin" -q run "$here/short.chem" --digest; [ "$(cat "$out/stdout")" = "$json_digest" ] || no "short.chem: not short.json's lab"
	# the fields by name, key=value, units, and refusals that say why
	exits 0 "$bin" check --json "$here/short.chem"; grep -q '"seconds": 30' "$out/stdout" || no "wait 30s"
	printf 'bench x.json\nheat burner burner vessel flask\nheat vessel=flask burner=burner\nwait 0.5m\n' > "$out/f.chem"
	exits 0 "$bin" check --json "$out/f.chem"; [ "$(grep -c '"seconds": 30' "$out/stdout")" = 1 ] || no "wait 0.5m"
	printf 'heat flask with burner\nwait 30\n' > "$out/bad.chem"
	exits 2 "$bin" check "$out/bad.chem"; grep -q 'line 2: seconds: 30 wants its unit' "$out/stderr" || no "a bare number: not refused by line"
	printf 'valve burner 1\n' > "$out/nobench.chem"; exits 2 "$bin" run "$out/nobench.chem"; grep -q 'names no bench' "$out/stderr" || no "no bench"
	exits 2 "$bin" do "$here/short.chem" 'frobnicate flask'; grep -q 'no command "frobnicate"' "$out/stderr" || no "an unknown verb"
	exits 0 "$bin" help words fields; grep -q '^  valve takes burner (required), to (required)' "$out/stdout" || no "help words fields" ;;
shell)
	# (Stage 718) a lab kept open, fed lines: the lab short.json's script makes, undo the lab before, save a save
	exits 0 "$bin" -q run "$here/short.json" --digest; whole=$(cat "$out/stdout")
	exits 0 "$bin" -q run "$here/lit.json" --save "$out/lit.json" --digest; lit=$(cat "$out/stdout")
	printf 'heat flask with burner\n{"do": "valve", "burner": "burner", "to": 1}\nwait 30s\ndigest\nclock\n' > "$out/in"
	exits 0 "$bin" shell data/benches/pressure.json < "$out/in"; [ "$(sed -n 1p "$out/stdout")" = "$whole" ] || no "shell: not short.json's lab"
	[ "$(sed -n 2p "$out/stdout")" = "30.000 s" ] || no "clock"
	printf 'wait 30s\nwait 10s\nundo\nundo\ndigest\nundo\nsave %s\nquit\nwait 1s\n' "$out/back.json" > "$out/in"
	exits 0 "$bin" shell "$out/lit.json" < "$out/in"; [ "$(cat "$out/stdout")" = "$lit" ] || no "undo: not the lab before"
	grep -q 'nothing to undo' "$out/stderr" || no "undo past the start"
	exits 0 "$bin" diff "$out/lit.json" "$out/back.json"; grep -q '^the same lab' "$out/stdout" || no "save in the shell"
	printf 'read flask celsius\nshow flask --json\nexport wide\n' > "$out/in"
	exits 0 "$bin" shell "$out/lit.json" < "$out/in"; grep -q '^flask celsius ' "$out/stdout" || no "read in the shell"
	grep -q '"format": "chemsim-show/1"' "$out/stdout" || no "show --json in the shell"
	printf 'heat flask with no_such_burner\nwait 30\nwait 1s\ndigest\n' > "$out/in"
	exits 1 "$bin" shell "$out/lit.json" < "$out/in"; [ "$(wc -l < "$out/stdout")" = 1 ] || no "the shell stopped at a refusal"
	grep -q 'wants its unit' "$out/stderr" || no "the shell's refusal not said"
	exits 2 "$bin" shell; exits 2 "$bin" shell no_such_file.json; exits 2 "$bin" shell "$here/short.json" < /dev/null ;;
tty)
	# (Stage 718, q207) the shell's keys on a pseudo-terminal (chemsim_tty.py)
	exits 0 "$bin" -q run "$here/lit.json" --save "$out/lit.json" --digest
	python3 -I "$here/chemsim_tty.py" "$bin" "$out/lit.json" "$out/history" > "$out/tty" 2>&1 || { no "the shell on a terminal"; cat "$out/tty" >&2; }
	grep -q 'the clock at 60' "$out/tty" || no "the clock after two waits of 30 s" ;;
*) no "no case $case"; ;;
esac
exit $failed
