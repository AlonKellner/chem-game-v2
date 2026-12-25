# TDD 1203: a land writes the files made from data where a merge left them behind

`data/CREDITS.md` and GAME_SPEC §20 are written by scripts from `data/sources.json` and `data/simplifications.json`, and a check
each holds them to it. When main is merged into a branch and both sides changed the data, the merge driver keeps ours and marks the
file to be written again. A train's merge acts on the mark (Stages 358, 1097, 1111). A session's own merge does not: it has to
remember `make budgets`.

On 2026-12-24 Stages 1152 and 1177 each lost a gate (10 to 20 minutes, with runners short) to `credits_drift` alone.

**Now** `make land` asks both checks before it queues the tip (0.2 s together) and, where one fails, runs its writer and commits
that file alone. Where the writer does not mend it, the file is left as it was and the gate says so. Nothing else is written: not
the shader's budgets, whose writers need a compiler and measure, nor any record. A commit of these two files alone is one the queue
may follow without a new sign-off (Stage 1198). `LAND_WRITES=0`: as before.

Self-test: `self_test_1203` (behind; as it should be; one its writer cannot mend; off).
