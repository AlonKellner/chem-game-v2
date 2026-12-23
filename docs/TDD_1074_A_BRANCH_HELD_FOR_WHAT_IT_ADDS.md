# TDD 1074: a branch's own pace hold refuses it for what it adds

Tooling only: no behaviour of the lab and no record moves. No limit in `data/pace.json` moves.

On 2026-12-23 Stage 992 made `syringes` dearer on main (198 to 283.5 M instructions at 100x, 1.39 of the record, limit 1.25).
A train let that through as main's own (Stage 974: it plays main's tip beside the merge). A branch's own hold at its land
(`pace_held`, Stage 676) looked at the record alone, so 914, which had merged that main, was refused for it, and so would be
every branch touching the game or the kernel until main is mended (Stage 1071, Chem's).

| Phase | What | Test |
|---|---|---|
| 1 | `tools/main_holds.py` keeps the figures of main's last 12 holds with their tips (`paces`), held or not | `main_holds.py --self-test`: 15 tips, the newest 12 kept |
| 2 | `land.py main_pace`: main's figures only of the very main the branch has merged: a tip that nothing which moves an instruction tells from the merge base. None else, and none with `LAND_PACE_BESIDE=0` | `land.py self-test` (1074): alike, another main, none measured, off |
| 3 | `check_pace.py --hold` beside them: an experiment over its record passes where main itself is over, and by no more than `owed_over` (5 %) above main, the rule of a known slowdown | `check_pace.py --self-test`: as dear as main passes; dearer, main within its record, another figure than main's dear one, no figures: refused |

Stricter than a train's rule, which allows the record's margin (25 %) over main. Each pass is said, with main's tip and the
error ledger's owner and note:

    !! pace: main's own: syringes: ... 1.39 of the record's ...; main at 63c86248b is as dear (Chem: ... Stage 992 ...)

On the measured figures of that day: main's own second run passes, the same with 8 % more at 100x is refused, and either
without main's figures is refused as before. Main's own hold is unchanged: it fails, and says so, until main is mended.
