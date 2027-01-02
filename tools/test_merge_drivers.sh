#!/usr/bin/env bash
# ctest merge_drivers (Stage 118): the merge drivers in a scratch repository. Main and a branch each add a CHANGELOG
# entry at the top, append to the species table, add to a sources path's {a,b} list, extend the same prose, and
# change a golden; merged:
#   no conflict; both CHANGELOG entries; main's species first, then the branch's; the {a,b} list holding both; the
#   prose holding both; the golden ours and marked; and an edit both sides made unlike, a conflict (git's markers).
# Then a branch from before the drivers (no .gitattributes) merging main: by main's attributes (--attr-source).
# (Stage 358) the shader's budgets and CHANGELOG.md; (Stage 359) an experiment's records, one both sides made marked.
set -euo pipefail
src=$(cd "$(dirname "$0")/.." && pwd)
scratch=$(mktemp -d "${TMPDIR:-/tmp}/merge_drivers.XXXXXX")
trap 'rm -rf "$scratch"' EXIT
fail() { echo "FAIL: $*"; exit 1; }
cd "$scratch"
git init -q -b main repo
cd repo
git config user.email t@t
git config user.name t
mkdir -p tools data bench/sessions
cp "$src/tools/merge_tables.py" "$src/tools/merge_golden.sh" "$src/tools/merge_added.py" "$src/tools/merge_changelog.py" "$src/tools/merge_budget.sh" "$src/tools/merge_records.py" "$src/tools/merge_lines.py" "$src/tools/setup_git.sh" tools/
cp "$src/.gitattributes" .
cat > CHANGELOG.md << 'EOF'
# Changelog

## 0.1.0 (Stage 1)
- first
EOF
cat > data/species.json << 'EOF'
{
	"format": "chem-species/1",
	"species": [
		{"id": "water", "formula": "H2O"},
		{"id": "salt", "formula": "NaCl"}
	]
}
EOF
cat > data/sources.json << 'EOF'
{
	"entries": [
		{"data": ["species.json/species/{water,salt}/formula"], "design": "the first two, as written"}
	]
}
EOF
printf '{"digest": "aaaa", "i": 0}\n' > bench/sessions/demo.jsonl
printf 'pour 1 g\n' > bench/sessions/demo.results.txt
tools/setup_git.sh > /dev/null
git add -A
git commit -qm base
git branch stage-2
# main: Stage 3 lands first
python3 - << 'EOF'
import re
s = open("CHANGELOG.md").read().replace("# Changelog\n\n", "# Changelog\n\n## 0.3.0 (Stage 3)\n- main's\n\n")
open("CHANGELOG.md", "w").write(s)
s = open("data/species.json").read().replace('{"id": "salt", "formula": "NaCl"}', '{"id": "salt", "formula": "NaCl"},\n\t\t{"id": "lime", "formula": "CaO"}')
open("data/species.json", "w").write(s)
s = open("data/sources.json").read().replace("{water,salt}", "{water,salt,lime}").replace("as written", "as written; lime from main")
open("data/sources.json", "w").write(s)
EOF
printf '{"digest": "bbbb", "i": 0}\n' > bench/sessions/demo.jsonl
printf 'pour 2 g\n' > bench/sessions/demo.results.txt
git commit -qam "Stage 3"
# the branch
git switch -q stage-2
python3 - << 'EOF'
s = open("CHANGELOG.md").read().replace("# Changelog\n\n", "# Changelog\n\n## 0.2.0 (Stage 2)\n- the branch's\n\n")
open("CHANGELOG.md", "w").write(s)
s = open("data/species.json").read().replace('{"id": "salt", "formula": "NaCl"}', '{"id": "salt", "formula": "NaCl"},\n\t\t{"id": "soda", "formula": "Na2CO3"}')
open("data/species.json", "w").write(s)
s = open("data/sources.json").read().replace("{water,salt}", "{water,salt,soda}").replace("as written", "as written; soda from the branch")
open("data/sources.json", "w").write(s)
EOF
printf '{"digest": "cccc", "i": 0}\n' > bench/sessions/demo.jsonl
printf 'pour 3 g\n' > bench/sessions/demo.results.txt
git commit -qam "Stage 2"
git merge -q --no-edit main > merge.out 2>&1 || { cat merge.out; fail "the merge conflicted"; }
grep -q "Stage 3" CHANGELOG.md && grep -q "Stage 2" CHANGELOG.md || fail "CHANGELOG lost an entry"
python3 - << 'EOF' || fail "the merged data"
import json
ids = [s["id"] for s in json.load(open("data/species.json"))["species"]]
assert ids == ["water", "salt", "lime", "soda"], ids
e = json.load(open("data/sources.json"))["entries"][0]
assert e["data"] == ["species.json/species/{water,salt,lime,soda}/formula"], e["data"]
assert "lime from main" in e["design"] and "soda from the branch" in e["design"], e["design"]
EOF
grep -q cccc bench/sessions/demo.jsonl || fail "the golden is not ours"
grep -qx "bench/sessions/demo.jsonl" "$(git rev-parse --git-dir)/golden_rerecord" || fail "the golden is not marked"
# (Stage 1098; Watch: the results beside the records, written by the same play, held nearly every sessions' hold)
grep -q "pour 3 g" bench/sessions/demo.results.txt || fail "the session's results are not ours"
grep -qx "bench/sessions/demo.results.txt" "$(git rev-parse --git-dir)/golden_rerecord" || fail "the session's results are not marked"
# an edit both sides made unlike: a conflict, git's markers
git switch -q main
sed -i.bak 's/"H2O"/"OH2"/' data/species.json && rm data/species.json.bak
git commit -qam "main: water's formula"
git switch -q stage-2
sed -i.bak 's/"H2O"/"HOH"/' data/species.json && rm data/species.json.bak
git commit -qam "branch: water's formula"
if git merge -q --no-edit main > merge.out 2>&1; then fail "an unlike edit merged"; fi
grep -q '^<<<<<<<' data/species.json || fail "no markers for the unlike edit"
git merge --abort
# a branch from before the drivers: its tree has no .gitattributes; by main's (--attr-source)
git switch -q -c old "$(git rev-list --max-parents=0 HEAD)"
git rm -q --cached .gitattributes && rm .gitattributes && git commit -qm "no drivers yet"
python3 - << 'EOF'
s = open("data/species.json").read().replace('{"id": "salt", "formula": "NaCl"}', '{"id": "salt", "formula": "NaCl"},\n\t\t{"id": "sand", "formula": "SiO2"}')
open("data/species.json", "w").write(s)
EOF
git commit -qam "old branch: sand"
git --attr-source=main merge -q --no-edit main > merge.out 2>&1 || { cat merge.out; fail "the old branch's merge, by main's attributes, conflicted"; }
python3 -c "
import json
ids = [s['id'] for s in json.load(open('data/species.json'))['species']]
assert ids == ['water', 'salt', 'lime', 'sand'], ids
" || fail "the old branch's merged table"
# (Stage 1315) an entry without a name that main moved and the branch still has: once (tools/merge_tables.py's once); one
# both sides hold twice stays twice
python3 - "$src" << 'EOF' || fail "an entry main moved is there twice, or one that belongs twice is not"
import json, sys
sys.path.insert(0, sys.argv[1] + "/tools")
import merge_tables as M
text = lambda names: json.dumps({"entries": [{"data": [x]} for x in names]})
def merged(b, o, t):
    return "".join(e["data"][0] for e in json.loads(M.merge_texts(text(b), text(o), text(t)))["entries"])
assert merged("ab", "abp", "bap") == "bap", merged("ab", "abp", "bap")
assert merged("ab", "abp", "abq") == "abqp", merged("ab", "abp", "abq")
assert merged("aab", "aabp", "aabq") == "aabqp", merged("aab", "aabp", "aabq")
EOF
# (Stage 1640) GAME_SPEC.md's Version line changed on both sides: what is merged in (main) has it
git switch -q main
printf '# Spec\n\nVersion 0.1.0 (h).\n\n# A\n' > GAME_SPEC.md
git add GAME_SPEC.md && git commit -qm "the spec"
git switch -q -c stage-1640
printf '# Spec\n\nVersion 0.9.0 (h).\n\n# A\n- mine\n' > GAME_SPEC.md
git commit -qam "Stage 1640"
git switch -q main
printf '# Spec\n\nVersion 0.2.0 (h).\n\n# A\n' > GAME_SPEC.md
git commit -qam "a land"
git switch -q stage-1640
git merge -q --no-edit main > merge.out 2>&1 || { cat merge.out; fail "GAME_SPEC.md: the Version line alone, a conflict"; }
printf '# Spec\n\nVersion 0.2.0 (h).\n\n# A\n- mine\n' | cmp -s - GAME_SPEC.md || { cat GAME_SPEC.md; fail "GAME_SPEC.md: not main's Version line, or a line lost"; }
# (Stage 275) docs/ARCHITECTURE.md: both sides add a line at one place: both kept (tools/merge_added.py)
git switch -q main
mkdir -p docs
printf '# Map\n- (Stage 1) the first\n\n# Next\n' > docs/ARCHITECTURE.md
git add docs && git commit -qm "the map"
git switch -q -c stage-5
printf '# Map\n- (Stage 1) the first\n- (Stage 5) the branch\x27s\n\n# Next\n' > docs/ARCHITECTURE.md
git commit -qam "Stage 5"
git switch -q main
printf '# Map\n- (Stage 1) the first\n- (Stage 4) main\x27s\n\n# Next\n' > docs/ARCHITECTURE.md
git commit -qam "Stage 4"
git switch -q stage-5
git merge -q --no-edit main > merge.out 2>&1 || { cat merge.out; fail "docs/ARCHITECTURE.md: both added at one place, a conflict"; }
grep -q "(Stage 4) main's" docs/ARCHITECTURE.md && grep -q "(Stage 5) the branch's" docs/ARCHITECTURE.md \
	|| fail "docs/ARCHITECTURE.md: a side's line lost"
# (Stage 358) the shader's budgets, both sides grown: ours kept and marked, never a conflict; and CHANGELOG.md, where
# main released an entry the branch held as Unreleased: settled (the Unreleased copy gone, the branch's own first)
git switch -q main
printf '{\n\t"code_lines": 100\n}\n' > tools/shader_budget.json
printf '# Changelog\n\n## Unreleased (Stage 6)\n- six\n\n## 0.1.0 (Stage 1)\n- first\n' > CHANGELOG.md
git add tools/shader_budget.json CHANGELOG.md && git commit -qm "the budget; Stage 6 unreleased"
git switch -q -c stage-7
printf '{\n\t"code_lines": 120\n}\n' > tools/shader_budget.json
printf '# Changelog\n\n## Unreleased (Stage 7)\n- seven\n\n## Unreleased (Stage 6)\n- six\n\n## 0.1.0 (Stage 1)\n- first\n' > CHANGELOG.md
git commit -qam "Stage 7"
git switch -q main
printf '{\n\t"code_lines": 130\n}\n' > tools/shader_budget.json
printf '# Changelog\n\n## 0.6.0 (Stage 6)\n- six\n\n## 0.1.0 (Stage 1)\n- first\n' > CHANGELOG.md
git commit -qam "Stage 6 landed"
git switch -q stage-7
git merge -q --no-edit main > merge.out 2>&1 || { cat merge.out; fail "the budgets or CHANGELOG.md conflicted"; }
grep -q '"code_lines": 120' tools/shader_budget.json || fail "the budget is not ours"
grep -qx "tools/shader_budget.json" "$(git rev-parse --git-dir)/budget_rewrite" || fail "the budget is not marked"
[ "$(grep -c '^## ' CHANGELOG.md)" = 3 ] || { cat CHANGELOG.md; fail "CHANGELOG.md not settled"; }
head -3 CHANGELOG.md | grep -q "Unreleased (Stage 7)" || { cat CHANGELOG.md; fail "the branch's entry is not first"; }
grep -q "Unreleased (Stage 6)" CHANGELOG.md && { cat CHANGELOG.md; fail "Stage 6's Unreleased copy kept"; }
# (Stage 1097) data/CREDITS.md, both sides adding a source's line at one place: ours kept and marked, never a conflict
: > "$(git rev-parse --git-dir)/budget_rewrite"
git switch -q main
printf '# Credits\n\n- `a.json`: Someone 1990\n' > data/CREDITS.md
git add data/CREDITS.md && git commit -qm "credits"
git switch -q -c stage-1097
printf '# Credits\n\n- `a.json`: Someone 1990\n- `b.json`: Branch 2001\n' > data/CREDITS.md
git commit -qam "Stage 1097"
git switch -q main
printf '# Credits\n\n- `a.json`: Someone 1990\n- `c.json`: Main 2002\n' > data/CREDITS.md
git commit -qam "Stage 9 landed"
git switch -q stage-1097
git merge -q --no-edit main > merge.out 2>&1 || { cat merge.out; fail "data/CREDITS.md conflicted"; }
grep -q "Branch 2001" data/CREDITS.md || fail "the credits are not ours"
grep -qx "data/CREDITS.md" "$(git rev-parse --git-dir)/budget_rewrite" || fail "the credits are not marked"
# (Stage 1919) docs/roadmap/PUZZLE_PLACES.md, a puzzle put in on each side and the rows after it renumbered: ours kept and
# marked, never a conflict
: > "$(git rev-parse --git-dir)/budget_rewrite"
git switch -q main
mkdir -p docs/roadmap
printf '| 1 | a |\n| 2 | b |\n' > docs/roadmap/PUZZLE_PLACES.md
git add docs/roadmap/PUZZLE_PLACES.md && git commit -qm "places"
git switch -q -c stage-1919
printf '| 1 | a |\n| 2 | branch |\n| 3 | b |\n' > docs/roadmap/PUZZLE_PLACES.md
git commit -qam "Stage 1919"
git switch -q main
printf '| 1 | main |\n| 2 | a |\n| 3 | b |\n' > docs/roadmap/PUZZLE_PLACES.md
git commit -qam "Stage 14 landed"
git switch -q stage-1919
git merge -q --no-edit main > merge.out 2>&1 || { cat merge.out; fail "PUZZLE_PLACES.md conflicted"; }
grep -q "branch" docs/roadmap/PUZZLE_PLACES.md || fail "the places are not ours"
grep -qx "docs/roadmap/PUZZLE_PLACES.md" "$(git rev-parse --git-dir)/budget_rewrite" || fail "the places are not marked"
# (Stage 1111) data/simplifications.json, a row added on each side: merged by value, and GAME_SPEC.md (its §20 written
# from it) marked to be written again; one side's change alone marks nothing
: > "$(git rev-parse --git-dir)/budget_rewrite"
git switch -q main
printf '{\n\t"simplifications": [\n\t\t{"id": "a", "text": "one"}\n\t]\n}\n' > data/simplifications.json
git add data/simplifications.json && git commit -qm "simplifications"
git switch -q -c stage-1111
printf '{\n\t"simplifications": [\n\t\t{"id": "a", "text": "one"},\n\t\t{"id": "b", "text": "branch"}\n\t]\n}\n' > data/simplifications.json
git commit -qam "Stage 1111"
git switch -q main
git switch -q -c stage-1112
git merge -q --no-edit stage-1111 > merge.out 2>&1 || { cat merge.out; fail "one side's simplification did not merge"; }
[ -s "$(git rev-parse --git-dir)/budget_rewrite" ] && fail "one side's change alone marked GAME_SPEC.md"
git switch -q main
printf '{\n\t"simplifications": [\n\t\t{"id": "a", "text": "one"},\n\t\t{"id": "c", "text": "main"}\n\t]\n}\n' > data/simplifications.json
git commit -qam "Stage 1110 landed"
git switch -q stage-1111
git merge -q --no-edit main > merge.out 2>&1 || { cat merge.out; fail "data/simplifications.json conflicted"; }
grep -q '"branch"' data/simplifications.json && grep -q '"main"' data/simplifications.json || fail "a side's simplification lost"
grep -qx "GAME_SPEC.md" "$(git rev-parse --git-dir)/budget_rewrite" || fail "GAME_SPEC.md is not marked after both sides' simplifications"
# (Stage 359) an experiment's records: pace floors both sides made for one experiment (calorimeter), each side's own
# for another; and a golden record both changed: no conflict, the one taken whole from main, both marked, the rest
# merged by experiment
git switch -q main
mkdir -p bench/verify
printf '{\n\t"rules": {"steps_over": 0.1},\n\t"experiments": {\n\t\t"alum": {"all_steps": 10},\n\t\t"calorimeter": {"all_steps": 20},\n\t\t"ksp": {"all_steps": 30}\n\t}\n}\n' > data/pace.json
printf '{"digest": "c0"}\n' > bench/verify/ksp.jsonl
git add data/pace.json bench/verify && git commit -qm "the records"
git switch -q -c stage-8
sed -i.bak -e 's/"all_steps": 10/"all_steps": 11/' -e 's/"all_steps": 20/"all_steps": 21/' data/pace.json && rm data/pace.json.bak
printf '{"digest": "c8"}\n' > bench/verify/ksp.jsonl
git commit -qam "Stage 8"
git switch -q main
sed -i.bak -e 's/"all_steps": 30/"all_steps": 33/' -e 's/"all_steps": 20/"all_steps": 22/' data/pace.json && rm data/pace.json.bak
printf '{"digest": "cm"}\n' > bench/verify/ksp.jsonl
git commit -qam "main's records"
git switch -q stage-8
git merge -q --no-edit main > merge.out 2>&1 || { cat merge.out; fail "an experiment's records conflicted"; }
python3 -c 'import json,sys; e=json.load(open("data/pace.json"))["experiments"]; sys.exit(e != {"alum": {"all_steps": 11}, "calorimeter": {"all_steps": 22}, "ksp": {"all_steps": 33}})' \
	|| { cat data/pace.json; fail "data/pace.json not merged by experiment, calorimeter main's"; }
grep -q '"c8"' bench/verify/ksp.jsonl || fail "the golden record is not ours"
marks="$(git rev-parse --git-dir)/records_remake"
grep -qx "data/pace.json calorimeter" "$marks" && grep -qx "bench/verify/ksp.jsonl ksp" "$marks" || { cat "$marks"; fail "not marked"; }
[ "$(wc -l < "$marks")" -eq 2 ] || { cat "$marks"; fail "an experiment one side changed is marked"; }
# (Stage 1442) a branch whose records are only older ones of main's (brought in by a branch it stood on): main's of now,
# unmarked; the same the other way round; a record of the branch's own is still kept and marked
git switch -q main
python3 "$src/tools/merge_records.py" --clear
: > "$(git rev-parse --git-dir)/golden_rerecord"
git switch -q -c older-12 # (from before main's next two)
git switch -q main
for r in m1 m2; do
	printf '{"digest": "%s"}\n' $r > bench/verify/ksp.jsonl
	printf '%s\n' $r > bench/sessions/demo.jsonl
	git commit -qam "main's records $r"
done
git switch -q older-12
git checkout -q main~1 -- bench/verify/ksp.jsonl bench/sessions/demo.jsonl
git commit -qm "Stage 12, holding main's of before"
git switch -q -c own-13
printf '{"digest": "c13"}\n' > bench/verify/ksp.jsonl
printf 'c13\n' > bench/sessions/demo.jsonl
git commit -qam "Stage 13, its own records"
git switch -q older-12
git merge -q --no-edit main > merge.out 2>&1 || { cat merge.out; fail "main's older records conflicted"; }
grep -q '"m2"' bench/verify/ksp.jsonl && grep -qx m2 bench/sessions/demo.jsonl || fail "a branch's older record of main's was kept over main's of now"
[ ! -s "$marks" ] && [ ! -s "$(git rev-parse --git-dir)/golden_rerecord" ] || fail "main's own record of now is marked to be made again"
git switch -q -c try-12 main
git merge -q --no-edit older-12~1 > merge.out 2>&1 || { cat merge.out; fail "a branch of main's older records conflicted"; }
grep -q '"m2"' bench/verify/ksp.jsonl && grep -qx m2 bench/sessions/demo.jsonl || fail "main's records of now lost to a branch's older ones"
[ ! -s "$marks" ] && [ ! -s "$(git rev-parse --git-dir)/golden_rerecord" ] || fail "main's own record of now is marked, a branch merged into it"
git switch -q own-13
git merge -q --no-edit main > merge.out 2>&1 || { cat merge.out; fail "a branch's own records conflicted"; }
grep -q '"c13"' bench/verify/ksp.jsonl && grep -qx c13 bench/sessions/demo.jsonl || fail "a branch's own record was taken for main's older one"
grep -qx "bench/verify/ksp.jsonl ksp" "$marks" && grep -qx "bench/sessions/demo.jsonl" "$(git rev-parse --git-dir)/golden_rerecord" || fail "a branch's own record is not marked"
# (Stage 456) the shares' pending list: main took battery out (its shares written in), the branch added bell_jar beside
# it: battery stays out (git's union brought it back, Stage 438's merge, 2026-12-13; tools/merge_lines.py)
git switch -q main
printf '# pending\nbattery  # moved on stage-427\n' > bench/verify/shares_pending.txt
git add bench/verify/shares_pending.txt && git commit -qm "battery pending"
git switch -q -c stage-9
printf '# pending\nbattery  # moved on stage-427\nbell_jar  # moved on stage-9\n' > bench/verify/shares_pending.txt
git commit -qam "Stage 9"
git switch -q main
printf '# pending\n' > bench/verify/shares_pending.txt
git commit -qam "battery's shares written in"
git switch -q stage-9
git merge -q --no-edit main > merge.out 2>&1 || { cat merge.out; fail "the pending list conflicted"; }
[ "$(cat bench/verify/shares_pending.txt)" = "$(printf '# pending\nbell_jar  # moved on stage-9')" ] \
	|| { cat bench/verify/shares_pending.txt; fail "the pending list: an id taken out came back, or one added lost"; }
# (Stage 947) docs/roadmap/ROADMAP.md: rows added by both at one place kept; a row edited by both (827 and 828 on
# T-Y1-6) still stops for a person
git switch -q main
mkdir -p docs/roadmap
printf '| id | what |\n|---|---|\n| T-Y1-5 | five |\n| T-Y1-6 | six |\n' > docs/roadmap/ROADMAP.md
git add docs && git commit -qm "the roadmap"
git switch -q -c stage-11
printf '| id | what |\n|---|---|\n| T-Y1-5 | five |\n| T-Y1-6 | six |\n| T-Y1-8 | the branch\x27s |\n' > docs/roadmap/ROADMAP.md
git commit -qam "Stage 11"
git switch -q main
printf '| id | what |\n|---|---|\n| T-Y1-5 | five |\n| T-Y1-6 | six |\n| T-Y1-7 | main\x27s |\n' > docs/roadmap/ROADMAP.md
git commit -qam "Stage 10"
git switch -q stage-11
git merge -q --no-edit main > merge.out 2>&1 || { cat merge.out; fail "ROADMAP.md: both added at one place, a conflict"; }
[ "$(tail -2 docs/roadmap/ROADMAP.md)" = "$(printf '| T-Y1-8 | the branch\x27s |\n| T-Y1-7 | main\x27s |')" ] \
	|| { cat docs/roadmap/ROADMAP.md; fail "ROADMAP.md: a side's row lost, or not ours (the branch's) first"; }
git switch -q -c stage-13 main
sed -i.bak 's/| T-Y1-6 | six |/| T-Y1-6 | six, done by 13 |/' docs/roadmap/ROADMAP.md && rm docs/roadmap/ROADMAP.md.bak
git commit -qam "Stage 13"
git switch -q main
sed -i.bak 's/| T-Y1-6 | six |/| T-Y1-6 | six, done by 12 |/' docs/roadmap/ROADMAP.md && rm docs/roadmap/ROADMAP.md.bak
git commit -qam "Stage 12"
git switch -q stage-13
if git merge -q --no-edit main > merge.out 2>&1; then fail "ROADMAP.md: one row edited by both merged without a person"; fi
grep -q '^<<<<<<<' docs/roadmap/ROADMAP.md || fail "ROADMAP.md: the row edited by both not marked"
git merge --abort
for f in docs/DATA_SOURCES.md docs/roadmap/ROADMAP.md GAME_SPEC.md; do
	[ "$(git check-attr merge -- "$f" | sed 's/.*: //')" = added ] || fail "$f is not merged by added"
done
# (Stage 1097) the credits are written from the data: kept, marked, written again (merge_budget.sh)
[ "$(git check-attr merge -- data/CREDITS.md | sed 's/.*: //')" = budget ] || fail "data/CREDITS.md is not merged by budget"
[ "$(git check-attr merge -- docs/roadmap/PUZZLE_PLACES.md | sed 's/.*: //')" = budget ] || fail "PUZZLE_PLACES.md is not merged by budget"
# (Stage 1144) a branch from before a driver's change runs setup: main's driver stays; a driver main has not: the branch's
git update-ref refs/remotes/origin/main main
echo "# an old one" >> tools/merge_lines.py
tools/setup_git.sh > /dev/null
git show main:tools/merge_lines.py | cmp -s - .git/chem-drivers/merge_lines.py || fail "an older branch's setup put its own driver back"
echo "# someone's" >> .git/chem-drivers/merge_lines.py
tools/setup_git.sh > /dev/null
git show main:tools/merge_lines.py | cmp -s - .git/chem-drivers/merge_lines.py || fail "main's driver not put back"
git update-ref -d refs/remotes/origin/main
tools/setup_git.sh > /dev/null
cmp -s tools/merge_lines.py .git/chem-drivers/merge_lines.py || fail "no main known: the tree's own driver not installed"
[ -z "$(find .git/chem-drivers -name '*.tmp.*')" ] || fail "setup left a file half made"
echo "merge drivers: ok"
