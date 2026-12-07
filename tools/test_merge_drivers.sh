#!/usr/bin/env bash
# ctest merge_drivers (Stage 118): the merge drivers in a scratch repository. Main and a branch each add a CHANGELOG
# entry at the top, append to the species table, add to a sources path's {a,b} list, extend the same prose, and
# change a golden; merged:
#   no conflict; both CHANGELOG entries; main's species first, then the branch's; the {a,b} list holding both; the
#   prose holding both; the golden ours and marked; and an edit both sides made unlike, a conflict (git's markers).
# Then a branch from before the drivers (no .gitattributes) merging main: by main's attributes (--attr-source).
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
cp "$src/tools/merge_tables.py" "$src/tools/merge_golden.sh" "$src/tools/merge_added.py" "$src/tools/setup_git.sh" tools/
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
echo "merge drivers: ok"
