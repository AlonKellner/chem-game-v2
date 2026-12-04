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
| 174.7 | Docs; the commit gate, an uncached lab check and the pre-land; the user's look | done: not passed (2026-12-04; "The user's look" below) |
| 174.8 | A lip's drop: its liquid's own length its rim; what is owed stands out over the lip, no ball; drawn back when nothing passes | done |
| 174.9 | Let go, a hand turns back slowly while its liquid runs | done |
| 174.10 | The air between: a stream kept as it left (began, ended), its front falling from the lip and its last falling on from its top; an outlet's the same | done |
| 174.11 | Docs; the changed and new cases under the sanitizers, an uncached lab check, the commit gate, the GPU, the pre-land; the user's second look | done but for the look: main merged (Stages 180, 181), every lab entry uncached again on the merged tree (1,034 pass), the gate and the pre-land |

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

## The user's look (2026-12-04), and what it changed

Not passed. Three notes, in the user's words:

1. "The final drops which accumulate on the rim look huge, much larger than the ones created by the stream
   separating into beads. Is that intended? Is that simulated properly? I am not too eager to have this kind of
   hanging drop simulation, I'm more inclined toward having the non flat liquid surface due to surface tension,
   and when the shape is too extreme for the tension to hold - a pour flow should start. The pour flow could be
   drops or a stream or change in mid air, but drops are on the move. The accumulation which makes the big drops
   should just be the surface tension stretched to the extreme."
2. "When I release my left click, the pouring animation immediately stops, while I expect the liquid to simulate
   as if it's tilted back, slowing down with the appropriate flow at each angle."
3. "In general the transition between the modes of streaming-dripping-stopping are jarring ... when I start
   pouring I want the stream to start high and animate as it gets lower, when the flow stops I want it to stop at
   the top and the rest of the air suspended shape to continue falling ... the flow input should not affect a
   liquid section which is far from the lip ... start at the top - then it liquid fills from top to bottom, stop
   at the top - then the liquid is removed from top to bottom."

**To the questions of note 1.** The lip's 0.20 mL drop was not a measurement: it was the fit's widest tip taken
for a lip (a flat wet face 14 mm across), my reading of "a wide wet edge", with no source for a drop leaving a
beaker's lip. A drop that drips is rightly larger than the beads a thread breaks into (it is held back by a rim's
whole tension, a bead by one wavelength of a thin thread), but not by that much at a lip.

**What was done** (174.8 to 174.10; GAME_SPEC §11 Drops and The air between, §12.3 A drop, §13 Let go):

- **A lip's drop** leaves by a neck of the liquid's own capillary length: 0.072 mL of the demo's acid (0.20
  before), beside a bead's 0.03 mL at its weakest stream. Chosen, not measured, and said so in the spec.
- **No ball at a lip.** What is owed to the next drop is the vessel's liquid standing out over the lip: the
  stream's path's beginning, cut short (`trace::stream` takes where it ends), by `owed / drop` of the capillary
  length. Owed and not passed any more (the liquid back under the lip), it is drawn back within 0.2 s
  (`LIP_BACK_S`), none landing. **A burette's tip keeps the drop that hangs** (a tip of glass has a rim; a
  titration's half drop is that drop): the user's to say if that goes too.
- **Let go** (`Ui::Impl::untilt_pace`): back at 0.05 of the tilt a second while it runs or drips (1.67 before,
  at once), then by how far its liquid is under the lip to the old pace.
- **The air between.** The lab keeps each stream as it left (`Item::streamed`: began, ended, last rate, a lip's
  head); the picture draws the stream to its front, and an ended stream as a thread falling on from its top in
  the form it had. The stream's matter is the receiving vessel's at once, as before the stage (see Open).
- **Found on the way**: a stream's stepping (both tracers) took its step from the section's least radius (0.2 mm
  at a nose) while reading how far off the surface was by the section as it is: past a cut stream's end, where
  the section is nothing, a step went over the whole body (165 of 1,879 rays through a stream cut on its
  shoulder met a surface from a medium it did not bound). The step is by the section as it is now, and a
  stream's steps are 320 a stretch (the truth's; 96 before) and 400 turns (the pass's; 144): a lip's thin tongue
  seen along its depth takes a hundred and more.

**What was measured** (the cases named are the tests'):

- `ui: let go, a hand turns the bottle back slowly ...`: let go at 15 mL/s, the stream runs 24 frames more (0.4
  s), each less than the last; drops for 12 frames; its last is seen in the air 6 frames after it stopped at the
  lip; upright after 86 frames (1.4 s; 0.6 before). Some millilitres more are in the flask.
- `stream: a hand's stream begins at the lip ...`: the front is in the air 8 frames, lower at each, no further
  along its path than a fall in the time allows; stopped, the lip is bare at once and the tail is seen 8 frames,
  its top lower at 7, its foot on the surface throughout. O9 holds over a stream cut short and over the tail.
- `stream: what a lip's law owes its next drop ...`: 600 frames of dripping: no ball; the liquid stands out by
  `owed / drop` of 2.64 mm exactly, 2.636 mm at the most; a drop is in the air 588 frames, on the beaker's
  middle. O9 over the lip's mouth (by itself the tongue is 756 rays, 8 of them told apart at the bottle's own
  rim's meeting of surfaces: none at the liquid).
- `stream: a burette opened wide ...`: its front in the air 3 frames (its drops 23 px apart at the last); shut,
  its last 3 frames.
- `drops: a stream is kept as it left ...`, `drops: what stood out over a lip ...`: the record's times to a
  step; the flask gains at every frame of a stream and nothing after it is shut; a lab saved with a stream in the
  air loads to the same digest and carries on to the same; what stood out is back in 3 to 13 frames.
- `stream shape: cut short ...`: cut just over the lip, on the shoulder and on the way down: to its end the whole
  stream's section to 1e-12, past its end nothing, and closed (under 1 ray in 200 a sliver).
- `drops: a vessel held barely past ...`: 103 drops of 0.0716 mL in 10 s from the lip.
- **Every lab test, uncached** (1,028 entries, 56 minutes on a loaded machine): one failed, `play: the play a host
  times ...`: the cost play put its bottle down 0.75 s after it let go, and at the slow turn back the bottle was
  still in the pour; the stir after it found no flask's control. **Two plays wait longer for the turn back**:
  `data/plays/cost.json` 120 frames more after its `rest` mark (its `stir` mark begins a second later after the
  pour than it did: its numbers are not the earlier stages' like for like), `data/plays/ghost.json`'s `back
  upright` 300 frames for 120. With them every entry passes. The new and changed cases under ASan and UBSan
  (drops, the stream's shape, the stream, the play, the ghost, the pour, the clock, a hand's pours on the screen:
  46 cases): clean.
- **The GPU** (Apple M3 Pro; a play at the host's 120 frames a second, a picture every five frames, zoomed 1.5
  times): turning, the liquid stands out over the lip; a first drop falls; the stream begins at the lip and its
  front is seen a third of the way, two thirds, then at its breaking with its drops under it. Let go: the stream
  thins, its foot breaking higher; it ends at the lip and its thread is seen apart from the lip, falling; then
  single drops, further apart each time, and the bottle upright.
- **The GPU's cost** (Apple M3 Pro; the cost play as it is now on the stage as it stood, d4f67989, and on the
  rework, turn about, three times, the machine at a load of 20 to 30 from other sessions; ms a frame): poured
  12.10, 13.46 and 12.64 before, 12.37, 12.34 and 13.02 after; stirred 21.4, 22.6 and 21.7 before, 20.4, 20.7 and
  21.2 after; a weak stream zoomed 1.5 times, running: 24.3, 24.4 and 28.4 before, 25.0, 30.6 and 26.3 after.
  Nothing the rework costs shows in what is like for like. The 90 frames after a pour is let go (`rest`) are 12.5
  to 13.3 ms where they were 6.6 to 8.4: the stream runs on through most of them now. A first try, at a load of
  50 to 100, could not be read (the settled frames, with no stream in them, ran from 6.3 to 9.6 ms from one run to
  the next), and a play started then sat in the pass's Metal compile past its ten minutes' limit.

## Open

- **Dripping and a stream are two regimes** of the simulation, with a step in what leaves where the law's rate
  crosses the tip's stream's (1.7 mL/s at a lip). Since the rework the picture has no step there: the stream ends
  at the lip and its last falls away while the lip's liquid begins to stand out toward a drop.
- **A stream's matter lands as it leaves** (the simulation's transfer is the step's, as before the stage): the
  receiving vessel's level begins to rise a fall's time (0.2 s at the most on a bench) before the front is seen
  to land, and stops as the stream ends at the lip, while its last is still seen falling. Delaying the transfer
  was looked at and not taken: the lip's law reads the pouring vessel's own level, so the matter would have to
  leave at once and be nowhere for the fall (a cell of the air between is the kernel's to give, not this
  stage's), or stay in the pouring vessel and feed its own law a fall late (unstable in a narrow vessel).
- **A stream's width follows its rate at once along all its length**: only its beginning and its end are of when
  they left. A rate that changes fast is seen to change the whole stream together (the user: "this does not mean
  that all liquid must be quantized").
- **A tail begins at its shoulder's foot**: the half centimetre round the shoulder is gone in the frame the
  stream ends, and the tail's top holds at the foot for the frame or two its last takes round the shoulder.
- **A burette's tip keeps the drop that hangs** (above): the user's to say.
- **A drop is a ball**: the one that hangs at a tip is not a pendant's pear, nor does a falling one wobble. A
  lip's drop appears whole on its stream's axis as the liquid at the lip draws back: the tongue is not seen to
  neck and part.
- **A stream's steps through a thin wide tongue** are by its thickness whichever way the ray goes: a ray along
  its depth takes a hundred steps where the section's own chord along the ray would give its far side in a few.
  Not taken here (the pass's hot loop: its cost is by how many places its code is inlined at, Stage 172); a
  zoomed pour's frame may be dear by it.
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
