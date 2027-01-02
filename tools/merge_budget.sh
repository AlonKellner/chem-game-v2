#!/usr/bin/env bash
# A merge driver for the files written from source (Stage 358, docs/WORKFLOW.md "Merging main"); (Stage 1097) and
# data/CREDITS.md, written from the data (tools/credits.py --write), the same way; (Stage 1919) and
# docs/roadmap/PUZZLE_PLACES.md (tools/puzzle_places.py --write). The shader's budgets: tools/shader_budget.json and
# tools/pass_budget.json are written from the per-pixel source (tools/check_shader_budget.py --write,
# tools/pass_compile.py --write: six seconds), so two stages that each grew the shader both change the same numbers
# and git's merge is a conflict (12-07 to 12-09: three branches left out of a train, 40 to 78 minutes each). Neither
# side's numbers are the merged source's. So it takes ours (the file stays well formed) and leaves a mark, the git
# directory's budget_rewrite, naming the file: the train writes the budgets again on the merged source and commits
# them; in a worktree, `make budgets` does (the gate says so while the mark stands).
#
#   merge_budget.sh BASE OURS THEIRS PATH      # git's driver (%O %A %B %P)
#   merge_budget.sh --clear                    # the mark emptied: the budgets are written on the merged source
set -uo pipefail
if [ "${1:-}" = --clear ]; then
	mark="$(git rev-parse --git-dir)/budget_rewrite"
	[ -e "$mark" ] && : > "$mark"
	exit 0
fi
ours=$2
theirs=$3
path=${4:-$2}
cmp -s "$ours" "$theirs" && exit 0 # (both sides alike: nothing to write again)
# (CHEM_BUDGET_MARK: a dry run's own file, a merge-tree's, so a look leaves no mark)
mark="${CHEM_BUDGET_MARK:-$(git rev-parse --git-dir)/budget_rewrite}"
grep -qxF "$path" "$mark" 2> /dev/null || echo "$path" >> "$mark"
echo "merge_budget: $path changed on both sides: ours kept, to be written again on the merged source ($mark)" >&2
exit 0
