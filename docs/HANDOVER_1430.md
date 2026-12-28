# Stage 1430 handover (balloon bursts), parked at tip c36bb896f7 on stage-1430

## Decided (by the user, via the Inbox, 2026-12-27)
- **q1788 (c)**: the slack balloon's 10x case stays `may_fail`, row `slack_balloon_step_10x`, owner Pack; the limit stays one step.
- **q1759 (a)**: the slack hole limit is 1.2 times the heat balance's time, 10.8 s, plus the ordering check 2.4 to 3.5.

## Answered by the user (the user, 2026-12-28 07:44Z, user_words.md; Judge-verified)
- **Leak test: "Recommendation approved".** The plain textbook leak test (the reference as first written, no t_in / t_mean factor; its text is in
  `docs/TDD_1430_BALLOON_BURSTS.md`, "Waits for the user's answer") STAYS, marked KNOWN-WRONG in `native/tests/known_wrongs.json` (owner Pack, until
  the kernel's gas exchange is mended); the changed test is KEPT beside it as a second one. The fresh round adds the row and the `may_fail` case
  (a new case counts +1 in the doctest count rule: do not skip it).
- **Burst shapes: "Recommendation approved".** The holed and torn balloons' own shapes are the very NEXT balloon stage; 1430 lands WITHOUT them (say so
  in the ask); the TDD and CHANGELOG stop calling it open.

## The review's open list (tip c36bb896f7, Fable, whole diff)
1. A holed balloon on a flask still inflates like a whole one; no test reaches it.
2. The demo's fail does not fire for a holed balloon (a burner under it never shows "press reset"): the player is stuck.
3. The notice's "358 C" and "melted" to be worded as the model's bound.
Minors: the torn edge is forgotten even if its disconnect was refused; the first-step latex edge can be refused (`Wall`); `sim.cpp`'s
starved-child change has no kernel test; CHANGELOG line 13 still says the slack limit is "Open, asked of the user".
**The fresh round begins with (1) and (2)** (what the player meets), then the notice wording and the minors, then the leak row above. The branch stays parked until then.

## Owed
- **The pop guard** (`burst_balloons` makes nothing while the world is booked): not reproduced; the test passes without it too (runs 52208990440, 52211126031).
- **The spirit rows**: "hold to the step actually taken" was tried; it made the 1x/10x/100x runs identical; reverted.
- **The step-sequence figures**: the same physics gives holes at 9.052 s (1x frame cuts), 9.099 s (natural steps), 9.264 s (10x frame cuts); runs
  52232791030 and 52233408057; suspected cause (the edges' mean of a step's starting temperatures) for Pack to prove.

## The probe branch
`tmp-1430-probe` is deleted on origin; its last commit was `3ec75d2439` ("temp: probe 6"), still in the local reflog until a gc
(`git branch tmp-1430-probe 3ec75d2439`). Run 52232791030 (probe 5): a frame loop and a step loop cut at the same frames, one after the other, at 10x
(never parted; hole 9.264 s). Run 52233408057 (probe 6): one step a call at 1x and 10x (the same 599 steps, hole 9.0988 s). Filters: `probe*`.

## Green runs, reviews
Gate on c36bb896f7: run 52234550312. Kernel-check: run 52238848180. Earlier: gate 52217881099, kernel-check 52223232665. Seven reviews so far
(the last on c36bb896f7).
