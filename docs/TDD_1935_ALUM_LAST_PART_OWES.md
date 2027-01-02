# TDD 1935: alum's last part owes its pace again

Alum's play is split in four parts for its tests. When train 80309bafe cut it anew (Stage 1853 moved its play), every part lost its `owed`. The last part's record then said 1691 steps in a sample at 100x, as if that were its goal. Nobody
would have seen that it is still to be mended (Stage 1376, the guide).

This stage puts that debt back. It raises no figure and no margin. The Judge agreed on 2027-01-02.

| Last part, at 100x | to reach (the record) | owed (as the train measured it) |
|---|---|---|
| steps in all | 1370 | 4069 |
| most steps in a sample | 155 | 1691 |
| instructions in all | 30.6 G | 162.3 G |
| most instructions in a sample | 4.2 G | 73.0 G |

At 10x: 159 steps in a sample to reach, 1691 owed; 112.7 G instructions in all to reach, 197.7 G owed; 4.3 G in a sample to reach, 72.8 G owed.

**Which cut each was measured on.** The goals come from the cut before (parts of 69, 48, 51 and 45 samples, a sample a minute of the lab's clock). What is owed comes from the new cut (74, 56, 43 and 39).

- The last part: it began at sample 168 and begins at 173 now, and ends with the play in both. The new one lies within the old one, so what the old one was to reach is an upper limit for it. A goal measured on this cut might be lower.
- Parts 1 and 2 owed too. The new ones lie across the old borders (69, 117 and 168 before; 74, 130 and 173 now), so their old goals say nothing of them. They get none. The whole play's debt holds them: 215 steps in a sample at 100x to reach,
  1691 owed, under the same Stage 1376. It was never lost.

Made by `check_pace.debts_over_cut` (Stage 1938, which keeps the debt from now on); nothing was played again. Held by `check_pace.py --self-test` and the ctest entries `pace_alum*`.
