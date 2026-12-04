# TDD 174: Drops (Stage 174)

## The request

The user, 2026-12-03 (`docs/roadmap/ROADMAP.md`, T-LIQ-3; R-LIQ-3 and its part of R-LIQ-8):

> Single drops: Surface tension, viscosity and other parameters should be accounted for to decide the liquid
> behavior when pouring ... a slow or thin stream forms drops, both in animation and in simulation, each drop should
> have a finite volume.

and at Stage 172's first look, 2026-12-04: "When I pour from a vessel, I can't seem to see it transition to
individual drops at any point, even at the literal last poured drops". Drops and bubbles are drawn at their true
size (the user, 2026-12-03); every animation is a closed form of the simulation's time and its parameters, and
changes smoothly as they do (R-LIQ-8).

## Phases

| Phase | Work | State |
|-------|------|-------|
| 174.1 | The laws, pure (`lab/drops.hpp`): a tip's drop (Tate's law with Lando and Oakley's fit of Harkins and Brown), dripping or a stream (Clanet and Lasheras), a stream's length before it breaks (Weber's, Lienhard and Day's water), a thread's own breaking (Rayleigh); `data/drops.json`, its rows in `docs/DATA_SOURCES.md` and `data/sources.json`, a test at each source's conditions | done |
| 174.2 | The simulation: an outlet under its jetting rate lets its liquid go in whole drops (what its law passes owed to the drop that hangs; a drop's matter its source's until it lands, then one transfer); the same at a lip as a pour ends; saved and digested | done |
| 174.3 | The picture: the drop that hangs, drops falling (each a closed form of the time since it left), a stream's end broken into drops beyond its length | done |
| 174.4 | Smooth changes: sweeps of bore, tension, viscosity and speed with no step in a drop's size, a stream's rate or its length; a hand's weak stream broken into drops under its length, so a pour dies away through them | done |
| 174.5 | Records: what a burette's delivery by the drop moves, judged by the records' readings | done: nothing (no session's record is of an outlet or a hand's pour; every tutorial's checks hold) |
| 174.6 | The GPU: the drops seen there; the cost against main like for like | done |
| 174.7 | Docs; the commit gate, an uncached lab check and the pre-land; the user's look | open |

## What was measured

- **A tip's drop** (`drops: measured, water from a stalagmometer's flat end ...`): from a flat glass end 5.14 mm
  across, water at 20 °C: 74.39 mg by the fit, 74.36 mg measured (Šklubalová and Zatloukal 2007), 0.62 of Tate's.
  A burette's tip 3 mm across its rim: 0.05 mL a drop. A wide wet edge (a lip): 0.22 mL at the most, the fit's
  widest.
- **Dripping, or a stream**: a tip of 1 mm bore and 2 mm over its glass goes over at a Weber number of 4.3, 0.44
  mL/s of water.
- **A stream's length**: 12 diameters times the root of its Weber number (Lienhard and Day's own water 11.5 ± 0.5).
- **A thread's breaking**: the relation's greatest at `ka = 0.697`, searched; a drop 1.89 of the thread's radius.

- **In the lab** (`drops: a burette's tap barely open ...`, `drops: opened wide ...`, `drops: a lab saved ...`,
  `drops: a vessel held barely past ...`): a burette's tap at a fiftieth passes 0.0146 mL/s and delivers 6 drops of
  0.0433 mL in 20 s, the seventh hanging, the flask gaining nothing in 1,194 of 1,200 frames; turned down from wide
  open in tenths, the stream becomes drops with no rate between skipped; a lab saved with a drop hanging and one in
  the air digests as the one it was saved from, then and ten seconds on; the demo's bottle held just past where
  its lip lets go drips 36 drops of 0.202 mL in 10 s and streams when turned further.
- **On the screen** (`stream: a dripping burette's drop hangs at its tip ...`, `stream: an open burette's stream
  ...`): the drop that hangs is a ball of what is owed, at the tip on its axis, wider at 100 and more of 240 frames
  (it grows frame by frame), 2 to 5 pixels across when whole (a twentieth of a millilitre, 4.4 mm); the drop that
  has left is under the tip by `g t² / 2` to a pixel and a half, and no lower than the flask's surface. The pass
  follows a drop's rays as the truth does (O9 over its box). An open burette's thread (0.07 cm, 1.4 m/s) breaks
  some centimetres under its tip: its column ends there and three and more of its drops go on to the surface. A
  ball's shape (`stream shape: a drop is a ball ...`): a straight ray's chord through it a sphere's to three
  parts in a thousand, its volume a sphere's to 3 %.
- **Smooth changes** (`drops: as a tip widens ...`): a tip a half percent wider, a drop 1.2 % larger at the most and
  the stream's rate 3 %; a two-hundredth more spirit in water, a drop 1 % smaller; 2 % thicker, a stream's length
  under 2 % longer; 1 % faster, 1.1 % longer. **A hand's weak stream** (`stream: a hand's weak stream breaks ...`):
  the demo's bottle, turned a five-hundredth of its tilt at a time: drops, then its weakest stream at 1.8 mL/s,
  whose body ends over the beaker's surface with its drops going on to it; past 20 mL/s it runs whole.
- **The GPU** (Apple M3 Pro): a command-held beaker's dripping pour, zoomed: the drop that hangs under the lip is
  there, a ball over the middle of the beaker under it. The cost play on main (0.176.2) and here, turn about,
  twice, ms a frame: poured 12.38 and 12.45 on main, 12.56 and 12.62 here; stirred 30.37 and 30.45, 30.02 and
  30.05; fast 13.16 and 13.27, 13.04 and 13.05; the marks under 8.4 ms are the display's own 120 a second on both.
  Nothing it costs shows. O4 (`make screenshots`): every picture's visible pixels as they were (3_pour_panel 8,
  6_monitor_editor 3, 4_boiling 4, 4_infrared 1, 5_crystals, 10_notices and 13_debug 3, 14_held 5, 7_chosen 1, the
  rest 0).
- **Closing** (2026-12-04): every lab test uncached, 1,015 entries, passing; the stage's new and changed tests under
  ASan and UBSan (the lesson of Stage 179), passing; the commit gate and the pre-land.
- **What it moved**: of the screen's, the pours', the experiments' and the plays' tests (236 entries: every
  tutorial played to its checks, the titrations among them) one changed, a pour's test that took what runs under
  a lip's hold for a stream. No session's record is of an outlet or a hand's pour.

## Open

- **Dripping and a stream are two looks**, with a step between them where the law's rate crosses the tip's
  stream's: a lip that streams at 1.8 mL/s still runs some centimetres before it breaks, so the breaking does not
  climb to the lip before the drops begin there. The change is the simulation's (what leaves is then owed to a
  drop), as a real tip's is abrupt; what the plan hoped for, one look sliding into the other, is not what a tip
  does.
- **A drop is a ball**: the one that hangs is not a pendant's pear, nor does a falling one wobble; a drop hanging
  under a lip hangs where its stream would come down, a little off the lip's own edge.
- **The drops in the air are sixteen at the most** from a broken stream and six from a tip: a long fall's lowest
  drops are not drawn.
- **A drop that lands** makes no ring and no splash, and the liquid it lands in does not move (not taken: the
  user, 2026-12-03).
- **An outlet's rate** is its law's at the level as the step began (chem-game-v2-8d's finding at 100 times the
  clock's speed, its `docs/TDD_173_CONVERGED_AT_100X.md` §3): as it was; a drop's counting neither mends nor
  worsens it.

- **Clanet and Lasheras's paper was not read** beyond its abstract: the limit is their formula with no measured
  point of theirs to hold it to. That a stream goes back to drops at a lower rate than drops went to a stream
  (their hysteresis) is not modelled.
- **A drop formed fast is larger** than a slowly formed one (the fit is for slow dripping), and a viscous liquid's
  differs by some percent: not modelled.
- **A viscous thread's** fastest disturbance is longer than Rayleigh's, and its stream goes over to drops at a lower
  Weber number: the first not modelled, the second not either.
