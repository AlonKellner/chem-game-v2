# TDD 569: a separating funnel

T-SEP-13, part 2 (`docs/roadmap/SEPARATION.md`; T10 of `docs/CURRICULUM.md`; R-SEP-3, R-SEP-6). On Stage 560's drops and shaking. The
user's choices (2026-12-17):

- **The funnel first:** the funnel, its tap and one separation experiment. Extraction, a solute that passes from one liquid to
  the other (iodine from water into cyclohexane), is the next stage: it wants measured data and a law of its own.
- **Separate and weigh** is the experiment (year 1): a blue copper sulfate solution and cyclohexane are shaken, left to clear, and run
  off one after the other, the tap closed at the line between them; both weighed, for how much of each came back.

## Phases

| Phase | What | Status |
|---|---|---|
| 569.1 | Sources: the funnel's dimensions | Done: Corning's PYREX 6402-250 (`docs/DATA_SOURCES.md`) |
| 569.2 | Spec: an outlet's flow driven by the pressure in its vessel; a stoppered vessel stood over another | Done: GAME_SPEC §13 An outlet, §6 Parting |
| 569.3 | The glass, its tap, its place in the cabinet | Done: `native/tests/game/test_separating_funnel.cpp` |
| 569.4 | The screen: its picture, its tap, carried with its stopper in | Done: `data/plays/funnel.json`, its pictures on the GPU |
| 569.5 | The experiment, strict, by hand, free, by keys | Done: all four |
| 569.6 | Records, docs, the user's look | No other experiment's record moved, to the digest; 40 shakes run off, 8 shut taps. The user's look: to come, with 18 changes at once (the pour's beaker, the stand, the balance: those of every experiment that has them) |

## 1. What holds the liquid up

A burette's flow was set by its liquid's head alone. A funnel is shaken with its stopper in and may be opened so, and then it hardly runs:
what leaves makes room for the gas over it, whose pressure falls under the room's until it holds the rest up. 12 cm of water is
1.2 kPa, 1.2 % of the room's pressure, so some 1.2 % of the gas's volume runs out, 2 mL, and no more. The law is every outlet's, not the
funnel's: the pressure over the tap is the head's and the gas's less the room's, and no step runs past where they are level.

The first test of it failed T2 by 1.1e-9 J/K a step: 0.04 mL left a funnel 18 Pa under the room, its gas grew by as much against the
room's pressure, and nothing had paid for the 7e-7 J. What pays is the liquid's fall. A drain books none of it (pours and drains are
kinematic), which costs nothing in an open vessel; in a shut one that much of the fall is now booked as gravity's, in the row that a
slug's falling liquid has (`Fell`; Z1 reads its mass, its fall and its weight), at the pressure the gas comes to.

## 2. Salt water in an oil

The first play through failed T2, in the flask, not the funnel: the world's entropy fell by 4.5e-6 J/K in a step. The last of the oil,
falling on the oil already there, churned a little of the blue solution under it into the oil (4.1e7 quanta of water with its copper
and sulfate). The cell then held more water than the oil keeps, so it parted, and the water went back **without its ions**: they stayed
with the oil's trace of water, 3.6 mol/kg where the solution was 0.2. Work had unmixed a solution and nothing had paid for it.

The rule in the column (Stage 99, Stage 256) sent what is dissolved with its solvent only where at least half of the cell's solvent went.
Here less than half did. It now goes in its share whatever the share is, so each part is as strong as the whole was. The kernel's
test: 20 g of cyclohexane with half as much brine again as it can keep, over a brine; after a step, the trace in the oil has the
strength it came with within 1 %, the water that left for the air (5.0e-6 mol) counted. Before, it was half as strong again.

## 3. The experiment

- **Where to close the tap.** Run to 0.8 mL of the line, the flask of oil held 0.9 g of the blue solution and weighed 4 % too much: the
  answer is not the cyclohexane alone. At a twentieth open the line is watched down to 0.15 mL, and both answers are within
  1.5 %.
- **By keys** a tap moves by hundredths, and a step whose check is met asks for nothing more: each check on the tap is met at the
  play's own value alone. The runner presses once more where the value is off by a rounding error (0.05), so "nearly shut" and
  "watch the line" are two steps.

## Open

- **A shut funnel with one liquid in it** keeps all of it: its liquid is then the vessel's own cell, and a shut cell lets nothing out
  (Stage 28). With two it runs its 2 mL.

- **Air let in at the tap.** A real funnel left so gurgles now and then, a bubble of air up its stem for a gulp of liquid down. Here it
  stands still.
- **Venting upside down.** Shaken with a volatile liquid, a real funnel is turned over and its tap opened to let the pressure out. Here
  the stopper is lifted.
- **Extraction** (a solute shared between the two liquids): the next stage.
