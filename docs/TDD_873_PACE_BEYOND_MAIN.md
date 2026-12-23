# TDD 873: a train blamed for pace parts only beyond main's own tip

Tooling only: no behaviour of the lab and no record moves.

## Why (2026-12-23 01:03; the inbox's A on q495)

At 01:03 the game train 7f5e7873f was refused on alum's pace parts: part 1 was 1.38 of data/pace.json's. Watch's figures:
- part 1 now holds 76 samples where the record's holds 59;
- alum's total is 1.07 of the record;
- some of the cost is likely Stage 768's, which is already on main and fixed forward by 867.

The conductor then re-made the train merge by merge. Each merge was judged only against data/pace.json. Where main's own tip fails that check, the first merge checked is blamed, whatever it changes. Here that merge was 683, the optics fix for main's ghost.1.

| Phase | What | Test |
|---|---|---|
| 1 | When every refusal is a parted experiment's pace parts, the train measures them on main's own tip the same way: make core, then check_pace.py --make-parts, in a kept worktree of main's tip, kept by tip (main_parts_fail). If main fails them too, they are main's own failure (main_owes_parts): they go to the errors ledger (errors.py report, one text from tip to tip, to Watch, who finds the owner; the tip and figures in the train's log), and main's rows in data/pace.json are kept. The check runs again without making those parts (land.parts_to_make), so no slower figure is written. A merge is blamed only for what it adds. | train self_test_873 |

What stays:
- The absolute 25 % limit against data/pace.json.
- A refusal of anything else, or of parts main holds, as before.
- Where main's figure isn't known (not built), the train is judged as before.

Left for later: a merge that makes main's own failure worse is not caught here (its parts aren't made); the ledger's entry and main's next pace check say so.
