#!/usr/bin/env bash
# The repository's merge drivers (Stage 118, docs/WORKFLOW.md, "Merging main"), registered in its git config (one
# config for every worktree of a clone). .gitattributes names them; git uses a driver only once it is registered, so
# the Makefile runs this (quietly; it does something only when a driver is missing or changed).
#   tables  tools/merge_tables.py: the data's JSON merged by value, main's first
#   golden  tools/merge_golden.sh: a session's record kept and marked for re-recording on the merged build
#   keep    (Stage 204) ours kept: an experiment's golden record, which its check holds the merged build to by its readings
#   added   (Stage 275) tools/merge_added.py: the documents each stage adds lines to, both sides' added lines kept
#   budget  (Stage 358) tools/merge_budget.sh: the shader's budgets kept and marked, written again on the merged source
#   records (Stage 359) tools/merge_records.py: an experiment's records (bench/verify, data/pace.json, times.json,
#           shares.json) merged by experiment; one both sides made, one side's kept and marked, made again on the merge
#   pending (Stage 456) tools/merge_lines.py: bench/verify/shares_pending.txt by experiment, an id taken out by either
#           side staying out
#   changelog (Stage 358) tools/merge_changelog.py: CHANGELOG.md by git's union, then settled (a released stage's
#             Unreleased copy dropped, the Unreleased entries first)
#   sections (Stage 1937) tools/merge_sections.py: the puzzles' walk-throughs a puzzle at a time, and the tests' lists a row at a time
#
# The drivers run from a copy in the git directory every worktree shares (its chem-drivers/), not from a worktree's
# tools/: a branch merging main for the first time has no tools/merge_tables.py in its tree until the merge is done.
set -euo pipefail
cd "$(dirname "$0")/.."
common=$(git rev-parse --path-format=absolute --git-common-dir)
dest="$common/chem-drivers"
mkdir -p "$dest"
# (Stage 1144) main's copy where main has one, not this worktree's: every make runs this, and one in a branch from before a
# driver's change put the old driver back for every session (2026-12-24: merge_records.py, installed again at 08:02)
for f in merge_tables.py merge_golden.sh merge_added.py merge_changelog.py merge_budget.sh merge_records.py merge_lines.py merge_sections.py; do
	if ! cmp -s "tools/$f" "$dest/$f"; then
		new="$dest/$f.tmp.$$"
		git show "origin/main:tools/$f" > "$new" 2> /dev/null || cp "tools/$f" "$new"
		if cmp -s "$new" "$dest/$f"; then
			unlink "$new"
			continue
		fi
		mv "$new" "$dest/$f"
		chmod +x "$dest/$f"
		echo "setup_git: $f installed in $dest"
	fi
done
want() { # name, description, driver
	[ "$(git config --get "merge.$1.driver" 2> /dev/null || true)" = "$3" ] && return 0
	git config "merge.$1.name" "$2"
	git config "merge.$1.driver" "$3"
	echo "setup_git: merge driver '$1' registered"
}
want tables "the data's JSON merged by value (tools/merge_tables.py)" "python3 -I '$dest/merge_tables.py' %O %A %B %P"
want golden "a session's record kept, marked for re-recording (tools/merge_golden.sh)" "'$dest/merge_golden.sh' %O %A %B %P"
want added "both sides' added lines kept (tools/merge_added.py)" "python3 -I '$dest/merge_added.py' %O %A %B %P"
want changelog "CHANGELOG.md by union, then settled (tools/merge_changelog.py)" "python3 -I '$dest/merge_changelog.py' %O %A %B %P"
want budget "the shader's budgets: ours kept, marked to be written again (tools/merge_budget.sh)" "'$dest/merge_budget.sh' %O %A %B %P"
want records "an experiment's records by experiment, one both changed marked (tools/merge_records.py)" "python3 -I '$dest/merge_records.py' %O %A %B %P"
want pending "the shares' pending list by experiment, one taken out staying out (tools/merge_lines.py)" "python3 -I '$dest/merge_lines.py' %O %A %B %P"
want sections "a document by its sections, a list by its rows (tools/merge_sections.py)" "python3 -I '$dest/merge_sections.py' %O %A %B %P"
want keep "ours kept: an experiment's golden record, held to by its readings (Stage 204)" "true"
# a new worktree's godot-cpp (the extension's build and the godot_api check read it): from the clone's own modules
if [ -f .gitmodules ] && [ ! -f native/extern/godot-cpp/CMakeLists.txt ]; then
	git submodule update --init --quiet native/extern/godot-cpp && echo "setup_git: godot-cpp checked out"
fi
# (nothing else in the shared config: other sessions' merges, and the scripts some resolve conflicts with, see what
# they saw before; a driver acts only where a branch's .gitattributes names it)
