# The mishaps: a handover (Mishap, resting 2026-12-28 to 2027-01-02)

Figures here are of 2026-12-28 02:00 UTC, measured on the commits they name. Session Mishap rests by the inbox's word
(question 1846) until 2027-01-02 01:00 UTC or until the inbox wakes it. **Stage 924 stays Mishap's row and nobody else
builds it**; the seven leftovers of Stages 1644 and 1663 are Screen's, with their notice-line stage (sent with files and
lines, 2026-12-28 01:5x).

## What landed, and what it leaves behind

| Stage | On main | What a player meets |
| --- | --- | --- |
| 1644, the worst bar | `6df37b270` (request 1842) | A safety goal that is LOST stays lost: the chip, the pill, the bar and Storage's slot cross to "lost" together over a quarter second, and the bar does not fill again as the bars heal |
| 1663, the solids' room | `dc14908e8` (request 1843) | A tilt never asks a vessel to hold less than its solids do: `s` on a beaker of crushed ice is held back to the room above the ice, and a line above the bench says "the solids stay packed in the beaker" |

Both stages were blocked by a review for the same fault twice over -- **a mend with no case that fails without it**, and
**a document that claims what the code does not do**. The cure that worked, both times, was to disable the mend and run
the case: 1644's lost-goal bar fails 12/13 ("2 rectangles to 3") with `goal_way`'s lost branch off. Whoever takes this
row should expect the same demand and should measure before writing the sentence.

## Stage 924, the half-burnt magnesium: the next work, from `c6e460414`

The branch is `stage-924`, worktree `.claude/worktrees/mishap-8`, main merged clean at `c6e460414` on 2026-12-28 and
nothing else begun. It holds Stages 1280 and 946.

- **What is wrong on its tip** (Watch measured, on `b5ce8c6758`, two days before): `crucible_lab.1` leaves 0.0045 mol of
  magnesium where the limit is 0.0005 (flare 3.0, floor 30), and `kept.1` is 8.85 off a limit of 8. **Both pass on
  main**, so this is the stage's own.
- **The first step**: `kept.1` may have moved with Stages 1684 and 1681 -- the merge at `c6e460414` is newer than
  Watch's reading, so re-measure both before changing anything, then look at the crucible.
- **After it**: the three converge tests that never flare go with Stage 946, not with 924.

## The queue behind it

1. The three flare tests that pass though nothing burns (with 946).
2. The stoppered shake that never ends when a bench saved mid-shake is loaded.
3. T-MISHAP-7's floor glass at 204 C boiling, still owed.
4. The design question for option B of q1809 (solids leaving a tilted vessel) and T-SAFE-4's carried-vessel arm: both
   go to the inbox before any code.

## Two things about the tooling, learnt the hard way tonight

- **An ask's pace stamp must come from ONE pace-hold over every short experiment** (`tools/ask_complete.py`, the
  `stamp["every"]` branch). Runs with `ONLY=` record only their own ids, so splitting the catalogue passes each part and
  still leaves the ask refusing, and the two refusals then ask for each other in a loop. The whole catalogue is about
  358 s against LOCAL_MOST_S 300 s, so it needs `make pace-hold LOCAL=only REASON='...'` once, with the machine free of
  a player; mine printed "88 of 88 experiments' instructions held".
- **A review's answers are the findings list itself** with `answer` and `how` added to each entry, written to
  `reviews/answers/<sha>.json`. An `{"answers": [...]}` object is read as a fault ("cannot be read (AttributeError)")
  and `make review` refuses until it parses.
