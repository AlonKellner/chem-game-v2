# TDD 947: the shared documents merged by both sides' added lines

Tooling only: no behaviour of the lab and no record moves.

## Why (Chem, through the Inbox, 2026-12-23)

Signed stages kept being refused at the land over four shared documents, where both sides had only added text: 827 (1 h 45 m lost), 880, 898 and 914, all on 2026-12-23. The four:
- docs/DATA_SOURCES.md
- docs/roadmap/ROADMAP.md
- data/CREDITS.md (written by tools/credits.py from data/sources.json)
- GAME_SPEC.md (its §20 written by tools/simplifications.py from data/simplifications.json)

ARCHITECTURE.md and REQUIREMENTS.md have merged by the `added` driver since Stage 275.

| Phase | What | Test |
|---|---|---|
| 1 | .gitattributes: the four merge by `added`. Where both sides added at one place, both are kept; a line either side changed or removed stays a conflict for a person (827 and 828 both edited T-Y1-6). | test_merge_drivers.sh: ROADMAP rows added by both kept; one row edited by both stops, marked; the four's attribute is `added` |
| 2 | merge_added.py: for the two written from data (by path: data/CREDITS.md, GAME_SPEC.md), both sides' added rows go theirs first, as merge_tables.py puts theirs' additions to the data first. The merge is then what the merged data writes, and their drift tests (credits_drift, simplifications_drift) hold it. The driver's arguments are unchanged, so an older copy in chem-drivers (setup_git.sh copies the last worktree's) still runs: it merges them ours first, and the drift test says so (`--write` mends it). | merge_added --self-test |
