# TDD Stage 1504: the bead puzzle's entry says it names no work

Data's bookkeeping; Watch; found by Gate, 2026-12-25 23:19 UTC.

`tools/references.py` lets an entry of `data/sources.json` without `refs` pass with a warning until 2026-12-26 01:00 UTC
(`GRACE_UNTIL`), then fails it. Main had one left: `puzzles/bead_hangs.json/**` (Stage 1465, landed 22:35). From 01:00 it
would have failed every gate and train.

The entry is a design (the bench's sizes and amounts); it names no work, so `refs` is `[]`, as every other puzzle's. The
nylon's density and the salt water's are other files' values, with their own entries. The time limit isn't touched.

Checked: `references` on this tree with its grace turned off passes (it fails so on main's e88ed68ff); `check_sources`
passes; `data/CREDITS.md` is unchanged.
