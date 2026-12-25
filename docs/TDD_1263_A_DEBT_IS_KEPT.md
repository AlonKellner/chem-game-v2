# TDD 1263: an accepted pace debt is kept where both sides changed the row

A slowdown accepted as a debt stands in `data/pace.json` as the experiment's `owed`: why, who owes the mend, and the figures it was
accepted at. The ceilings stay as they were, and the figures in `owed` are a ceiling of their own (`tools/check_pace.py` `held`).

Where a branch and main have both changed an experiment's row, `tools/merge_records.py` takes main's row whole and puts back the
work ceilings and their why by three-way rules (Stages 1095, 1144). It did not know `owed`, so the debt was dropped without a word.
Stage 1167's `separate` was accepted at 0.953 G for its dearest sample (question 1126); main had made the row again, 3 % cheaper.
On 2026-12-24 at 20:40 the train 2da85d6da, eight stages, found `separate` at 1.58 of its record and began to make its records
merge by merge to find whose it was.

`owed` is now merged by itself: it is the side's that alone changed it since the base, and main's where both did. So a branch's new debt
stays, a debt paid on either side goes, and main's own debt stands. Why it may stay beside main's changed ceilings, where an accepted
ceiling may not (Stage 1144): its figures are absolute and its own. A cost over what was accepted, by more than the rule's margin,
fails as before.

Steps accepted with a reason (`steps_why`) were lost the same way: Stage 830's `charles`, 82 steps for 78 (question 694), was put back by
hand in Stage 890 when it merged main. They now stay where the branch gives a new `steps_why` and main's steps and their why are still
the base's. Steps moved without a reason, or moved on main too, go with the entry taken, as before, and are made again.

Stage 1205 pays 1167's debt and takes `owed` out: with 1167 on main unchanged since, the removal stands.

No accepted limit moves. Self-test: `tools/merge_records.py --self-test`: five cases of a debt, each merged both ways, and three of steps.
