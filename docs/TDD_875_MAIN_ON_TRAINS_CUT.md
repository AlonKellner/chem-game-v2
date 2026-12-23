# TDD 875: main's pace parts played on the train's own cut points

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch's figures, 2026-12-23 01:40; the Inbox: "the same samples on both sides")

On its own cut points, main passes alum's parts: 1.064 to 1.079 of the record, 1.078 to 1.131 at 100x. That figure includes 768's 6.9 % (9.8 % at 100x), owed to 867.

7f5e7873f's part 1 was over because its merge re-cut the parts: 76 samples where the record's part holds 59. Stage 873 measured main on main's own cut, so main passed and the train's branch was still blamed.

| Phase | What | Test |
|---|---|---|
| 1 | main_parts_figures(..., cut_from=scratch): the merged tree's bench/verify/parts.json and each experiment's points.jsonl are copied into main's kept worktree. Main's build plays them (resuming the merged tree's points), then they're put back. Kept by tip and by the cut's hash. Where main's build can't resume them, the figures aren't known and the train is refused as before. The merge is then judged by 873's margin over main's part, on the same samples. | train self-test (cut_files) |
