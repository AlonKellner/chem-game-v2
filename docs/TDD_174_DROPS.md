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
| 174.11 | Docs; the changed and new cases under the sanitizers, an uncached lab check, the commit gate, the GPU, the pre-land; the user's second look | done: not passed (2026-12-04; "The user's second look" below) |
| 174.12 | One model of what leaves: `lab/stream.hpp`; the air's cell and `Item::aloft`; landing when the fall is over; a pour ended in the air | done |
| 174.13 | The stream's shape from where it begins to where it ends, with a profile along it; the screen drawn from what is aloft alone | done |
| 174.14 | A hand's pour by the lab's clock: five seconds, a smooth step up and down; let go, the same way back | done |
| 174.15 | Docs; the kernel's and the changed cases under the sanitizers, an uncached lab check, the commit gate, the GPU, the pre-land; the user's third look | done: not passed (2026-12-05; "The user's third look" below) |
| 174.16 | A hand's four moves: to the pouring place by the screen's clock, turned to where its liquid first leaves its lip (`Lab::pour_starts`); five seconds of the lab's from the press; let go, what runs dies away; back by the screen's; each move from the speed the last left; the clock's speed by `[` and `]` | done |
| 174.17 | Docs; the commit gate, the pre-land; the user's fourth look | done: one layer passed, a jerk after the last drop (2026-12-05; "The user's fourth look" below) |
| 174.18 | The hand follows its stream's reach as it follows its tilt: no jump where the lip's film takes hold of its last drops | done |
| 174.19 | The commit gate, the pre-land; the user's sign-off; `pace_ksp` and `pace_vinegar` made again | done: signed off by the user (2026-12-05: "Approved, re-record both, GPU cost after landing, land") |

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

## The user's second look (2026-12-04), and the rework it led to

Not passed. "In realtime it looks good, but with x100 slowdown it looks bad. First it seems like the pouring liquid
is like it was before for a couple of frames, reaching the liquid surface immediately, and only then it stops and
starts falling over time. When I stop pouring it also looks strange and choppy. Investigate. The goal is to have a
smooth transition in all of those cases, ideally with a single generalized model of pouring simulation, with no
fallbacks and shortcuts at any code path". And, while it was in work: "a full pour from any vessel with any liquid
quantity should take 5 seconds of lab time until no liquid comes out (either empty or some residue is stuck),
assuming the pour is not released mid way. The profile of a pour should be a smooth step of flow, where it starts
slow, increases for 2.5 seconds, then decreases for 2.5 seconds until empty."

**What was found** (a pour by hand at 0.01 times the clock's speed, frame by frame):

1. **The stream whole for a frame or two** (read from the code, not caught on a frame): the screen took "it runs"
   from the vessel's law at its tilt as the view was made, and "where its liquid is" from what the last step had
   recorded. Where the two were of different moments (the frame the lip let go; the host's steps on their thread),
   a stream with no record of when it began was drawn whole: an old path of the code, left as a fallback.
2. **Stopping**: the stretch still on the lip's shoulder was dropped the frame the stream ended (the falling last
   was drawn from the shoulder's foot down only), and came back, a moment on, under the foot.
3. **The front went back up** as the hand turned back: where it was, was worked out from the lip's speed now.
4. **The vessel under it rose before the front landed**: a stream's matter was moved in the step it left.
5. **The whole stream thinned at once** as the rate fell.
6. **The hand moved by the screen's clock**: at a hundredth of the lab's speed it turned a hundred times faster
   than the liquid it poured.

Every one of them was the same thing: the first rework had put a front and a falling last onto a picture that was
still "the whole stream, at the rate there is now". **What was done** is in GAME_SPEC §11 (The air between), §12.3
(The air between), §13 (A hand's pace) and §6 (a passing cell):

- **One account** (`Item::aloft`, `Lab::Impl::aired`, replacing the drops' queue and the streams' record): all that
  leaves a lip or a tip, a stream's lengths and drops alike, with when it left, how it left and how long it falls.
- **Its matter in the air**: a cell of its own a pouring vessel (`<id>~aloft`, made when first needed; no vessel
  that never pours through the air has one, so no record of a session moves), a drain into it from the vessel and
  one from it into the vessel under. `CellMeta::passing`: the step's guide leaves such a cell's liquid out, as it
  does a cell's whose drain empties it each step (without it a draining burette took 144 steps where 140 were the
  test's bound). **The first try kept a stream's matter in the vessel it left until it landed** (as the first
  design's drops were): not taken, for the vessel's level, its instruments' readings and its own lip's law would
  each have had to leave the liquid in the air out, in a dozen places.
- **One model of the fall** (`lab/stream.hpp`), the lab's and the screen's: the screen had its own, and a drop at
  the surface waited for the lab or was gone before it got there.
- **The shape** takes where it begins and a profile; **the screen** draws what is aloft and nothing else.
- **The hand** turns by the lab's clock, to the tilt the vessel's own law gives the rate it means
  (`Lab::pour_tilt`): a plan of the rate, not a chase after it.
- **A lip holds a film** too thin to make a drop a second: without it a full bottle's last 0.3 mL came out as four
  drops over five seconds after the pour's five.

**What was measured** (the cases named are the tests'):

- `stream: at a hundredth of the clock's speed a pour is smooth ...` (a command's hold, 3,200 frames): in the air
  2,475 frames; no frame with liquid aloft and nothing drawn, none with something drawn and nothing aloft; its
  lowest never back up, and down by 0.16 px in a frame at the most; the beaker gains first at frame 978 (its fall,
  0.16 s of the clock) and never before its first bit's fall is over; stopped, its top never back up (975 frames);
  the pass follows its rays as the truth does with its front in the air and with its last in the air (O9).
- `ui: a hand turns what it pours fast ...; from its first drop a full pour takes five seconds ...`: 240.9 mL: the
  most 99.9 mL/s at 2.51 s (the plan's 96.4 at 2.5); 9.8 mL/s at the most in its first half second; 240.64 mL out
  by 5 s; the last drop lands at 5.58 s. 30.0 mL: the most 12.4 mL/s at 2.51 s (12.0); all of it out by 5 s; the
  last at 5.07 s. Up all the way to its most and down all the way from it, no step in it over a twentieth of its
  most.
- `ui: let go, a hand turns the bottle back ...`: let go at 15 mL/s: the stream runs 28 frames more, each less
  than the last; drops for 6; its last in the air 8; upright after 86 frames.
- `drops: a stream's liquid is in the air for its fall ...`: a burette opened wide: its fall 0.064 s; the flask
  gains nothing for 2 frames, then at every frame; shut, it gains on for the fall's time; what the burette lost is
  in the air or in the flask at every frame (to 0.03 mL: acid and base make water of it); a lab saved with it in
  the air loads to the same digest and carries on to the same.
- `drops: a pour ended with its stream in the air ...`: the vessel its own again at once, the air landing all the
  same, nothing made or lost; a lab that poured by a script alone has no cell of the air.
- `stream shape: cut short ...` (and the shape's other cases, with the profile's patch after each piece's).
- **The GPU** (Apple M3 Pro): a pour pressed and let go, a picture every tenth of a second: let go, the stream
  thins from the top, its foot breaking higher, leaves the lip and falls away, then single drops; the shape from
  where it begins, with its profile, is drawn there as on the CPU.
- **The GPU's cost while a hand pours is 37 ms a frame where it was 14** (the cost play as it is now, on the stage
  as it was handed over, 369094f6, and here, turn about, three times; ms a frame: poured 14.1, 13.8 and 14.3
  before, 37.2, 37.4 and 37.3 after; the 90 frames after letting go 14.0, 13.7 and 14.4 before, 38.5, 38.7 and 38.6
  after; stirred 22.9, 22.9 and 23.9 before, 24.2, 26.9 and 26.1 after; settled and carried 8.3 on both, the
  display's own). **It is the stronger pour's, not the model's**: a command's hold at one tilt (a strong stream for
  some seconds, the same law in both) costs 92 ms a frame on the stage as it was and 102 here, and stays over 100
  on both when little or nothing runs any more but the flask holds what was poured. A hand's pour was 30 mL/s at
  the most before and is 96 now (the user's five seconds). What costs is not found: it is not the stream's body
  (the frames stay dear once the bottle is all but empty); the vessel poured into, its liquid changing at every
  frame, is my guess, not a finding. See Open.
- **Two of the speed's records were over their margin, and are made again with the user's approval** (2026-12-05,
  at the sign-off; three surveys of the two, the CPU the slowest of them, Stage 163's rule; the other records as they
  were): `pace_ksp` the most steps in a sample 144 to 157 (at 100x's cap 116 to 130), `pace_vinegar` 142 to 158 (115
  to 131). As found before: `pace_ksp`
  and `pace_vinegar`: the most steps in a frame while a pipette runs out into a flask, 159 where the record has 143
  (and 132 for 116, 131 for 117 at 100 times' cap): 11 % and 12 % over, the margin a tenth. With the fall's time
  set to nothing the count is the record's again (143), and the tool names what holds the steps: `flask hidden 99;
  flask steam 10` where it was `flask hidden 92`. The pipette draws air from the flask's headspace from the moment
  it begins to drain; its liquid lands in the flask a fall later (0.17 s); between, the flask makes its headspace up
  with the room's dry air and its water gives it steam, and again the other way as the last of it lands: a real
  small thing, which the step's guide follows with 16 steps more in that frame. Every other speed's record holds
  (`pace_buffer`'s too, once the air's own cell was left out of the guide: before that its dissolved acid, all of
  it gone and come at every step, held 475 steps in a frame for the record's 263).
- **What it moved in other stages' tests**: the debug panel's pour and the filtering experiment's wait half a
  second, or allow a microgram, for what is in the air (`test_debug.cpp`, `test_experiments.cpp`: 3.7e-8 g of the
  crop crystallises in the filtrate on its way down); the kept beams' colour case takes its scene once the pour is
  over (`test_kept.cpp`); the cost play pours for 480 frames, four seconds of the host's (`data/plays/cost.json`:
  its marks are not the earlier stages' like for like).
- **Two tutorials' wash marks were inside a hand's error, and passed by their seed.** A typed amount is poured to
  within a tenth (`instruments::hand()`), drawn from the world's step count, which this stage moves (what a pipette
  runs out is a fall in the air). The gravimetric experiment's two washes of 10 mL drew 9.51 and 9.30 mL where they
  had drawn more, the bottle stood at 381.2 g for a mark of 381, and the strict clock stood (`lab_tests.
  experiments_e.21`, found by the uncached run, not by the commit gate's fast tier). The marks now hold for the
  worst hand, as the same tutorial's three pours of 20 mL already did (a gram's margin): `gravimetric.json` 391 to
  392 g (the worst leaves 391.02) and 381 to 383 g (382.05; one wash fewer leaves 389 at the least), and
  `ammine.json`'s third pour of ethanol 171 to 172 g (the worst leaves 171.6; one fewer, 174). No lab state moves.

## The user's third look (2026-12-05), and the hand's four moves

Not passed, for the hand alone: "I want pours to take 5 lab seconds from the moment I press the mouse button.
Currently the approach to make the surface meet the lip takes too long, I want it to animate as quick as possible
without being jarring to look at, not in lab time - but animation time, so it moves much faster than it should when
you click, and slows down when it reaches the actual start of the pour flow. Same when releasing the pour. Also, I
want to be able to speed up and down time with a keyboard shortcut ... The different animation phases make the
vessel jerk around horizontally and angularly ... Other than that, the animation looks and feels really good."

**What was found**: the hand turned by the lab's clock from the press at a pace of its own until its liquid ran
(at a hundredth of the clock's speed, a minute and more of the screen's to bring a bottle's surface to its lip);
the five seconds were counted from the first drop, not the press. Its moves were joined at their places but not at
their speeds: where the carry to the pouring place ended, where it began to tilt, where the plan took over, where it
was let go and where it came upright, how fast it turned jumped (110 deg/s and more from one frame to the next).

**What was done** (GAME_SPEC §13 A hand's pace; `Ui::Impl::hand_frame`):

- **Four moves**, two by the screen's clock and two by the lab's: to the pouring place, turned to the tilt at
  which its liquid first leaves its lip, in half a second (less for part of the way) on one curve, fast at first and
  slowing as it arrives; pouring, the rate the hand means planned from the press (five seconds) and the tilt
  followed critically damped, never back while held; let go, what runs dies away over 0.6 s of the lab's; back to the
  hand in half a second, slow at first, the approach's mirror. Each move starts at the speed the last left it with.
- **`Lab::pour_starts`**: the least tilt at which something leaves a vessel as it is (its liquid past the lip's hold
  and its film's, or a powder), by bisection on the vessel's own law; `Lab::Impl::film_holds` is the one rule the
  lab's pour and this share (a lip with no drop of its own yet works its drop out).
- **The clock's speed by keys**: `[` and `-` a stop of the slider down, `]`, `+` and `=` up (while nothing is typed).
- **The kept beams (O12) through a heap**: the cost play's last mark (the acid held upright over the flask, its
  malachite dissolving) left beams kept through a heap that had shrunk; the flat read's heap (its height and
  radius) now goes in its body's content tag, and a change in it re-traces its rows from the floor up.

**What was measured** (the cases named are the tests'):

- `ui: a hand's pour takes five seconds of the lab's clock from the press ...`: 240.9 mL: at its pouring place in 31
  frames of the screen's; the first out at 0.53 s of the lab's from the press; the most 99.5 mL/s at 2.56 s (the
  plan's 96.4 at 2.5); out by five seconds but what the lip keeps; the lip's last drop at 5.65 s. 30 mL: the most
  12.15 mL/s at 2.56 s (12.0); the last at 5.23 s. How fast it turns changes by 65 deg/s in a frame at the most (the
  bound, 75, is the half second's own curve over some 90 degrees), how fast its middle moves by under 120 px/s; never
  back while held.
- `ui: a hand goes to its pouring place, and back to the hand, in the same half second ...`: at 1x and at 0.01x,
  there in 31 frames, its surface at the lip, the lab's clock at its own speed meanwhile; let go before anything ran,
  in the hand again in 31; `[` `-` read 1/10x and 1/100x, `]` `+` `=` 10x.
- At 0.01x, frame by frame: the approach 30 frames; then the hand holds still at the go-tilt while the lip's first
  drop forms (0.14 s of the lab's, 14 of the screen's) and the plan builds; let go mid-pour, what runs dies away over
  3,600 frames, and it is back in the hand in 30.

## The user's fourth look (2026-12-05)

"With a single liquid layer it works wonderfully!" Two notes, one for this stage:

- "After the last drop, the vessel jerks suddenly to move the lip above the exact center of the target liquid, I
  expect it to not move or move smoothly, never jerk so suddenly." **Found**: the vessel in hand was placed by its
  stream's reach at the rate running that frame; where the lip's film takes hold of its last drops (a full bottle's
  0.32 mL/s to none, at 5.5 s) the reach steps, and the vessel moved 1.4 px in one frame (85 px/s in a frame).
  **Done**: the hand follows the reach as it follows its tilt, critically damped on the lab's clock (`Ui::Impl::
  reach_cm`, `lead_cm`), and the drawn stream's axis is the hand's, so neither the vessel nor what falls from it
  jumps. **Measured** (`ui: a hand's pour takes five seconds ...`): held at its pouring place, from its arrival past the
  last drop, its middle's speed changes by 2.2 px/s in a frame at the most, its turning's by 5.2 deg/s (where the
  approach hands over to the plan, its follower starting from rest; 0.9 for 30 mL; bounds 10 and 10).
- **Two long cases the commit gate's fast tier had not run** failed after the third look's hand (found by running
  them: not by this change, which they fail without as well): `walks: on the cost play's bench ...` took its
  pouring scene at 110 frames of the play's 120 a second, meant to be the bottle turned and not yet running; the hand
  is at its pouring place in half a second now and runs by then, a scene of groups the plain walk does not take: 45
  frames now, on its way and turned. `column: a layered vessel tipped to pour shows its layers ...` took its picture
  two seconds after the press: the five seconds' plan has poured most of the top layer by then (14 green samples for
  more than 20); a second now (31 green, 37 blue).
- Two layers (the user: "multi layered liquid pouring is not well thought out. We can make it a later stage of its
  own and land the current one first"): a later stage, below (Open).

## Open

- **Layered liquids, poured** (the user's fourth look): the lab pours the top layer, but the stream and its drops are
  drawn as the vessel's liquid as a whole (`ui_compose.cpp`'s `of_stream` takes every liquid in it: a mixture's colour,
  or the bottom's where it holds most); and as the top layer runs out the vessel moves unevenly (seen by the user;
  not looked into here: the lip's law and `pour_tilt` as the boundary between the layers comes up to the lip are the
  first place to look). A stage of its own in the T-LIQ track: what leaves a lip is the layer at it, what is aloft
  carries what it is made of, and the hand's plan follows the layer that runs.

- **Dripping and a stream are two regimes** of the simulation, with a step in what leaves where the law's rate
  crosses the tip's stream's (1.7 mL/s at a lip): a real tip's is abrupt too. On the screen the stream ends at
  the lip and its last falls away while the lip's liquid begins to stand out toward a drop.
- **A stretch leaving still is on the path of the stream as it leaves now**: what left a moment ago at another
  rate is drawn on the shoulder the stream has now, not the wider or tighter one it left on (below the shoulder
  every path is the one axis). A hand that changes the rate fast is seen to reshape the half centimetre at the lip.
- **A length is one way of leaving**: within a 120th of a second, or a tenth of the rate, what left is one length,
  as wide as its mean. And a stream's profile has eight places: a change sharper than an eighth of its stretch is
  drawn over that eighth.
- **The fall's height is the lab's** (the vessel's level under the lip, a lip a centimetre over its mouth), and the
  screen's surface under it is its own (a vortex's dip, a pool's top; an outlet as its stand holds it): where they
  differ the drawn fall is stretched to the screen's, so that landing is the same moment in both. A drop's speed on
  the screen is then off by that share (a tenth or so where an outlet stands higher than the lab takes it).
- **A burette's tip keeps the drop that hangs** (a tip of glass has a rim; a titration's half drop is that
  drop): the user's to say (asked at the sign-off, not answered: kept as it is).
- **A drop is a ball at a tip**: no pendant's pear, no wobble. A lip's drop is drawn round over its liquid's own
  time; it does not neck.
- **A stream's steps through a thin wide tongue** are by its thickness whichever way the ray goes: a ray along
  its depth takes a hundred steps where the section's own chord along the ray would give its far side in a few.
  Not taken here (the pass's hot loop: its cost is by how many places its code is inlined at, Stage 172).
- **A strong pour is dear on the GPU** (closed by Stage 207, `docs/TDD_207_POUR_SEARCH.md`: it was the hand's search
  for its tilt, on the CPU, 30 ms a frame; a pouring frame 14.7 ms now) (the user, at the sign-off: "GPU cost after landing", a stage of its own): 37 ms a frame while a hand pours a full bottle in its five seconds, and
  92 to 115 ms a frame under a command's hold at a steep tilt, on the stage as it was before this rework as much as
  after it (above). Not looked into further here: which body's pixels start again at every frame while a vessel
  takes a strong stream, and why they cost so much, is the next thing to find (the cost play's `pour` and `rest`
  marks now show it).
- **A script's pour is not a pour through the air** (an amount moved within its command, never on the screen), nor
  is a filter crucible's frit: as they were.
- **The last of a full bottle**: 0.3 mL of 241 stays behind the lip as its film at five seconds (the user: "or
  some residue is stuck"); the stream ends at 5.0 s from the press and the lip's last drop lands at 5.65 s.
- **A pour of a powder** is turned at its own pace once at its pouring place (`tilt_pace`), not by the plan of five
  seconds: a powder has no law of a rate by tilt to plan with.
- **Clanet and Lasheras's paper was not read** beyond its abstract: the limit is their formula with no measured
  point of theirs to hold it to. That a stream goes back to drops at a lower rate than drops went to a stream
  (their hysteresis) is not modelled.
- **A drop formed fast is larger** than a slowly formed one (the fit is for slow dripping), and a viscous liquid's
  differs by some percent: not modelled.
- **A viscous thread's** fastest disturbance is longer than Rayleigh's, and its stream goes over to drops at a lower
  Weber number: the first not modelled, the second not either.
