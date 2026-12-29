# TDD 1734: Fable reads a science stage's final version

The user was asked how much of the science reviewing Fable does, and answered on 2026-12-29 (08:08 UTC): "Fable: C." Option C, as
the Judge put it: Opus reads each round of a science stage; Fable reads the final version once, whole, and nothing lands
without its pass.

**Before.** `tools/review/routing.json` sends a change of the kernel, the optics, the shaders or the data to the route `science`,
and that route's model, Fable, read every round of it.

**Now.** Which files need which route is as it was. `routing.json` has one more field, `rounds`: a route named there (`science`)
is read each round by the route it gives (`full`, Opus), and by its own model on the final version. Every other route, the
budgets and the rule on who needs a review (`required.json`, the user's file) are untouched.

| Phase | What | Test (`tools/review_gate_test.py`) |
|---|---|---|
| 1 | Both locks (the sign-off's and the land's) ask for Fable's pass as well as the rounds' | `final_read`: a science stage with Opus's passes alone is refused at both; with Fable's on the final version it goes through; an ordinary stage asks nothing of Fable |
| 2 | After Fable's pass only `docs/`, `CHANGELOG.md` and main merged may follow | a kernel file, a tool or `GAME_SPEC.md` changed after it: refused, the file named |
| 3 | `make review` makes the read itself, once the rounds have passed, the inbox has ruled and every blocker and major is answered | `runs_final`: the order of the runs, their models, and that nothing is spent before |
| 4 | A stage Fable blocks: its mend is read by Opus as any round is, then by Fable, going on from its own review | the same |
| 5 | `make review-finals`: by stage, what Fable blocked that the rounds had passed, and what the author answered | the same |

**Kept apart.** The read is a record of its own (`reviews/final/<sha>.json`), so a round's never passes for it, nor it for a
round's. Fable is not told what Opus found: what it finds alone is what the count is for. The Judge owes the user that count
after about ten stages.

**Stages under way.** A round that Fable read before this rule came to main counts as the final read of that commit.

**Not changed, and worth knowing.** A stage that `required.json` asks no review of is still not made to have one, science or
not. The inbox's override (`REVIEW_OVERRIDE='why'`) goes past both reads, as it went past the one.
