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
| 1 | Where every refusal is a parted experiment's pace parts, the train plays those parts on main's own tip the same way (make core, then check_pace.py --parts-figures in a kept worktree of main's tip, nothing written there, kept by tip: main_parts_figures). Then it checks again with them beside (check_pace.py --make-parts ... --beside, land.parts_argv). | train self_test_873 |
| 2 | check_pace.main_own: a part over its record's is main's own failure when main's part is over the record's too, and the merge's is no more than the margin (25 %) over main's, at both caps. Such a part keeps the record's ceiling (no slower figure written) and is said (`main's own:`). A part worse than main's by more than the margin is the merge's, refused as before. | check_pace self-test (as dear, worse, main holds, main unknown, no x100) |
| 3 | The main's-own parts are logged with main's tip and figures, and told to the errors' ledger as one text from tip to tip (errors.py report "main: alum, ...: pace parts over the record's (a train's check, Stage 873)" Watch); Watch finds the owner (768 -> 867). | train self_test_873 |

What stays: the absolute 25 % against data/pace.json; a refusal of anything else as before; where main's figures aren't known (not built, a part failed), the train is judged as before.

The first build (request 497) dropped those parts from the check. It was rejected for not catching a merge that makes main's own failure worse; part 2 now compares against main's tip.
