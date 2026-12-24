# TDD 1144: an accepted cost survives a merge where main only measured it again

Tooling only: no behaviour of the lab and no record moves.

Stage 1095 keeps an experiment's accepted work ceilings (`work_all`, `work_most`, `work_why`) through a merge where the branch
alone changed them. But main's figures are measured again as trains land, and an instruction count comes out 0.02 to 0.2 %
off: main then "changed" them too, and main's were taken without the why. 946 lost `antacid`'s and `yield`'s approvals so at
its merge of 2026-12-24 07:40 (840e35036; yield's `work_most` on main 602057904, then 601935329), and its author put them
back by hand.

Now a side has changed the ceilings only where its why changed, a figure came or went, or a figure moved by more than
0.5 %. Where main's own code made the experiment dearer or cheaper than that, main's stand as before, and the branch asks
again: what was accepted was a cost beside main's old one. Nothing is loosened: a ceiling taken so is one that was accepted.

| Where | Test |
|---|---|
| `tools/merge_records.py` `measured_again`, in `work_kept` (the driver, and `land.one_side`) | `--self-test`: 946's yield measured again (kept); made cheaper, at 100x too, accepted on main, a figure gone (main's) |

Replayed on 946's merge (its two parents and their base): four entries changed on both sides, no why lost, and the four
ceilings are those its author restored by hand. On main no why has been lost since 2026-12-23 20:00.
