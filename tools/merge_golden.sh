#!/usr/bin/env bash
# A merge driver for the goldens (Stage 118, docs/WORKFLOW.md, "Merging main"): a session's record is a digest after
# every command, so two sides that each changed it differ on every line and no line merge is right. Neither side's
# is right either: the merged code makes its own. So it takes ours (the file stays well formed) and leaves a mark,
# the git directory's golden_rerecord, naming the file: the goldens gate fails while it stands, and `make land`
# (tools/land.py) plays the sessions on the merged build and re-records them where every measured result is one
# side's (or asks the user). `make sessions APPROVED=1` and `make goldens-merged` clear it.
#
#   merge_golden.sh BASE OURS THEIRS PATH      # git's driver (%O %A %B %P)
#   merge_golden.sh --clear                    # the mark emptied: the merged build's records are recorded
set -uo pipefail
if [ "${1:-}" = --clear ]; then
	mark="$(git rev-parse --git-dir)/golden_rerecord"
	[ -e "$mark" ] && : > "$mark"
	exit 0
fi
ours=$2
theirs=$3
path=${4:-$2}
cmp -s "$ours" "$theirs" && exit 0 # (both sides alike: nothing to re-record)
# (Stage 1442) one side main's of now, the other an older one of main's: neither side made it, main's of now, no mark
newer=$(python3 -I "$(dirname "$0")/merge_records.py" --newer "$ours" "$theirs" "$path" 2> /dev/null)
if [ -n "$newer" ]; then
	[ "$newer" = theirs ] && { cat "$theirs" > "$ours" || exit 1; }
	echo "merge_golden: $path: main's of now, the other side's being an older one of main's" >&2
	exit 0
fi
# (CHEM_GOLDEN_MARK: a dry run's own file, `make land-check`'s merge-tree, so a look leaves no mark)
mark="${CHEM_GOLDEN_MARK:-$(git rev-parse --git-dir)/golden_rerecord}"
grep -qxF "$path" "$mark" 2> /dev/null || echo "$path" >> "$mark"
echo "merge_golden: $path changed on both sides: ours kept, to be re-recorded on the merged build ($mark)" >&2
exit 0
