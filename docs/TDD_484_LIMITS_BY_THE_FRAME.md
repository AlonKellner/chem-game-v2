# Stage 484: the limits on a ray lifted while the frame holds (T-REN-ZOOM-2)

The user, 2026-12-14, with the choice of Stage 465's limits (docs/TDD_465_ZOOM_MEASURED.md §10, §11): *we might want
either the governor itself or an equivalent mechanism to turn the optimizations on and off when the frame rate drops,
similar to how the rendering features are enabled as the shaders compile, but driven by the frame rate and its
limiting factors.* And at Stage 465's sign-off: start it.

Stage 465 made five limits on a ray the picture's constants: a bench at the fitted view, whose frame has room, is
drawn with them as a bath seen at 6x is. This stage makes them a frame's values: the picture starts limited, a limit
is lifted where the frame has room for it, and comes back when the frame is missed. The CPU's frames and the truth are
the picture with none, as they were; a view whose frame has room reaches it.

## 1. The design

**Levels.** The five limits are lifted in an order, a level at a time. The order is by what a limit's lifting shows
for what it costs (TDD 465 §3: the tubes at 6x, the sampled pixels visibly apart of 32,400 and the share of the
frame):

| Level | Lifts | Shows (tubes, bottle) | Costs (tubes at 6x) |
|---|---|---|---|
| 0 | nothing: Stage 465's five | | |
| 1 | the meetings: sixteen a body, four turnings back | 99 and 127; 9 and 15 | 6 % and 20 % |
| 2 | the branch inside a vessel (three legs) | 100; 5 | 26 % |
| 3 | the wavelengths (four a ray) | 85; 50 | 32 % |
| 4 | a one-way pixel's corrections: the picture with none | 39; 0 | 10 % at 6x, 32 % at 2.4x, the bottle's settling 5 to 19 ms |

(TDD 465 §11 guessed the one-way pixels' corrections first. They are last: they show the least and cost a still
picture the most.)

**The limits are a frame's values.** The host gives the passes the level's five numbers in the frame's parameters
(the push constant's `plain`, above its bit: no byte more, the block is at Vulkan's least guaranteed 128); the
per-pixel source reads each where it read a define. One compiled pass serves every level: a change of level costs no
compile. §2 measures what that costs against the constants folded by the device.

**A lift is a change of what a pixel's rays are**, so what was kept of them is of the lower level: the count of
lifts (its low six bits, the frame's tag) is added into a refracting pixel's shape key, and a lattice corner, a kept
beam and a pixel's history keyed before the lift are traced again as any whose key moved: at once where they are few,
in turns where they are many (Stage 464: at most 4,096 of a vessel's own pixels a frame, each within four frames).
The last level changes no ray's way (the one-way pixels ask their corrections again), but a pixel at rest asks only
where its key moved, so its lift moves the tag as the others do (§3).

**A lowering traces nothing again.** What was traced with fewer limits is the better picture, and stays until
something else moves its key (the view, the vessel, what is in it); the rays traced from then on are the lower
level's. §3 measures that it costs no more than the lower level's own picture.

**Who sets the level**: `lab::Detail` (`lab/governor.hpp`), engine-free, beside the rays' governor and fed the same
two numbers a frame (the frame's time, its CPU's part), whether the rays' budget is whole, and the frame's load (the
pixels read by their own rays: the vessels' rectangles on the screen).

- **By trial, not by prediction.** A frame that keeps the target says nothing of how much room it has: a window
  with vsync shows every kept frame as one refresh. So a lift is a probe, as the rays' governor's raise is (Stage
  293): after frames kept for a wait (half a second at first), while the rays' budget is whole.
- **A lift goes as far as nothing is known against.** The level goes up through every step that has not failed under
  this load: a light bench is at the picture with none in one lift, its pixels traced again once (level by level
  they were traced again four times in two seconds).
- **Frames missed bring it down by what they missed by**, each step counted at its usual cost (`STEP`: 1.3, 1.35,
  1.5, 1.4, TDD 465 §3), one level at least. Every step passed on the way down is known to fail under that load: a
  later lift stops before it, and it is tried alone.
- **A lift that misses is blamed for its own load only.** Where the frames missed soon after a lift and under the
  load it was made under, the level does not go below where the lift started, and the step up from where it lands
  waits four times as long before its next trial (a minute at the most). Under another load (the view drawn nearer,
  a pour begun: the load moved by a quarter) no wait grows. A load fallen by a quarter is a new one: what failed
  under the old is forgotten, every wait the first again. So a steady load tries what it cannot afford ever more
  rarely, and no level flickers.
- **Frames are missed where the last ten fell a refresh and a quarter behind** (`TREND`): each frame's time over
  its refresh is summed, a frame counted a refresh over at the most and half a refresh under at the least. Two
  dropped refreshes are a trend, and so is every frame an eighth over; a late frame the next one makes up (a
  display's pacing: 9.6 ms, then 7.0) is nothing, and one slow frame (the host's own, one in some 36; a picture
  saved) is under it. Such frames lower nothing, and the wait does not start again at them (§4).
- **Level 0 is the rays' governor's.** While the level is above 0 the rays' budget is left whole; at level 0 a missed
  frame is answered by the budget, as before this stage.
- The governor off (a setting, `LAB_GOVERNOR=0`, a timing's `PLAIN=1`): level 0. A limit the environment asks is
  that at every level (`make run FULL=1`: the picture with none, fixed; a study's version).

## 2. Measured first: a limit as a frame's value against a constant

`LAB_LIMITS_LIVE=1` (a study's switch of this stage's first commit): the five read from the frame's parameters.

Tubes in a bath (`zoom.json`, each pass waited for, two turns, the mark's mean frame, ms; the turns' spread 0.5 at the
median):

| Mark | The game's five, constants | the same, a frame's values | None, constants | none, a frame's values |
|---|---|---|---|---|
| hold at the fit | 9.2 | 8.7 | 11.2 | 11.4 |
| hold 1.6x | 10.6 | 10.4 | 16.2 | 16.7 |
| hold 2.4x | 12.7 | 13.1 | 38.7 | 40.7 |
| hold 3.8x | 17.7 | 18.3 | 54.2 | 56.1 |
| hold 6x | 25.0 | 25.8 | 62.7 | 64.2 |
| arriving at 6x | 26.3 | 26.9 | 66.7 | 68.5 |

A limit the device cannot fold costs 2 to 4 % of a heavy frame (0.6 to 0.8 ms of 25 at the game's five, 1.5 to 2 of
63 with none), and nothing the turns can tell apart at the fit. One compiled pass serves every level.

The other plays, the same way (ms): the cost play's marks are the same to a tenth (the pour 19.3 and 19.3, at rest
after it 21.0 and 21.0), the nested vessels seen close 11.6 against 12.1. The cold compile of every pass with the
limits a frame's values: 38 s on the clock (139 s summed over the threads), against 37 s with constants (TDD 465 §10).

## 3. A change of level on the CPU

The limits' build of the headless study (`chem_tool study pass --limits`, the single build's source with the limits
as variables) changes level between two frames: `--level N` from the start, `--lift MARK` to the picture with none as
a mark begins, `--lower MARK` back. The bottle (`zoom_beaker.json`, every 12th pixel of every 16th frame: 8,040
sampled pixels), held at 6x at the play's end, against the frames with none:

| | Visibly apart at the end | Rays in the last mark |
|---|---|---|
| Level 0 throughout | 15 | 3,840 |
| Lifted as it settles at 6x, the tag moved | 0 | 3,804 |
| the same, the tag not moved | 15 | 3,840 |
| Level 3 throughout | 0 | 0 |
| Level 3, lifted to the last as it settles, the tag not moved | 0 | 0: the same frames, bit for bit |
| Lifted as it arrives at 6x, lowered as it settles, the tag not moved | 1 | 0 |
| the same, the tag moved at the lowering too | 15 | 4,224 |

- Without the tag a lift at rest changes nothing (the kept beams are level 0's and are read as they are); with it the
  picture is the one with none within the settling.
- The last level's lift needs the tag as well: a pixel at rest does not ask until its key moves.
- **A lowering that moves no tag is the better picture and the cheaper**: what was kept at the higher level stays (1
  pixel visibly apart, where level 0's own picture has 15), and its pixels, settled already, trace nothing, where
  level 0's own still ask. A first form of this stage moved the tag at a lowering too (measured in the six frames
  after one, the kept picture traced 30 % more rays than level 0's: its pixels finishing their corrections); held
  until it rests, it traces fewer. So a lowering moves none.

ctest `pass_limits` holds the first, second, third and sixth rows.

## 4. The rules on the GPU

`make pass-times PLAY=... GOVERNED=1 TURNS=2 WITH='<level 0's five> <none>'`: a player's frame (the governor on,
no pass waited for), the level free against the five pinned and none pinned, two turns each, the mark's mean frame
(ms) and the free level's mean over the mark. Another session's game window stood open through these runs, and the
window's frames were paced to the display's refresh: 8.33 ms is the floor, and a mark that is held saves a picture
(one frame of some 55 ms: 8.9 where 8.3). As a player's window is.

**What the first runs showed, and what was changed for it:**

1. *The level stood at 0 on a still bottle at the fit, 250 frames through.* The host has a frame of 12 to 15 ms one
   in some 36 (every 190 ms) among frames of 4 to 7; the wait started again at each and never came to its half
   second. One slow frame no longer starts it again.
2. *A lift a level at a time traced the picture again four times in two seconds.* A lift now goes through every step
   not known to fail under the load.
3. *Every lift was taken back within a second, at every view* (the level's mean 0.0 to 1.1 where none pinned cost the
   same as the five). A paced window's frames come late and are made up (9.6 ms, then 7.0); two such in ten frames
   were read as two misses. Frames are now missed where the last ten fell a refresh and a quarter behind.
4. *Frames missed as a view arrived were blamed on the lift before it*, which then waited two seconds under a level
   its frames kept. A lift is blamed for its own load only.

**As built** (the third run; free, its level; the five pinned; none pinned):

| Mark | Free | Level | Five | None |
|---|---|---|---|---|
| A bottle (`zoom_beaker.json`), held at the fit | 8.9 | 4.0 | 8.9 | 8.9 |
| arriving at 1.6x | 8.7 | 2.3 | 8.3 | 9.0 |
| held at 1.6x | 8.9 | 4.0 | 8.9 | 8.9 |
| arriving at 2.4x | 9.2 | 2.3 | 8.3 | 13.8 |
| held at 2.4x | 9.2 | 4.0 | 8.9 | 9.0 |
| arriving at 3.8x | 10.3 | 0.5 | 9.0 | 16.4 |
| held at 3.8x | 9.4 | 2.1 | 9.0 | 9.3 |
| arriving at 6x | 11.3 | 0.3 | 10.2 | 13.1 |
| held at 6x | 8.9 | 0.0 | 9.2 | 10.5 |
| The cost play (`cost.json`), settled | 8.3 | 4.0 | 8.3 | 8.3 |
| a vessel carried | 8.3 | 4.0 | 8.3 | 9.0 |
| poured by hand | 19.2 | 0.3 | 19.2 | 19.5 |
| at rest after the pour | 20.8 | 0.0 | 20.7 | 21.1 |
| stirred | 8.3 | 3.3 | 8.3 | 8.5 |
| the lab run fast | 8.4 | 2.5 | 8.4 | 8.5 |
| Nested vessels (`nested.json`), settled | 8.6 | 0.2 | 8.5 | 10.9 |
| seen close | 11.0 | 0.0 | 11.3 | 43.7 |
| carried | 8.4 | 1.0 | 8.3 | 10.6 |
| set down | 8.7 | 1.5 | 8.7 | 8.7 |
| Tubes in a bath (`zoom.json`), settling at the fit | 9.2 | 0.3 | 8.7 | 12.5 |
| held at the fit | 9.0 | 0.0 | 9.0 | 14.4 |
| held at 2.4x | 12.9 | 0.0 | 12.8 | 22.3 |
| held at 6x | 20.4 | 0.0 | 21.7 | 41.5 |

- **Where the frame has room the picture is the one with none** (the bottle to 2.4x, the cost play settled, carried
  and stirred) **at the five's frame**; where it has some, a level between (the bottle at 3.8x, the lab run fast);
  where it has none, the five (the tubes at every view, the pour, the nested vessels seen close), where none pinned
  costs half as much again to four times.
- **A view arrived at with a level lifted costs its arrival more than the five's** (the bottle arriving at 2.4x 9.2
  where 8.3, at 3.8x 10.3 where 9.0): the level comes down in its first frames, not before them. Under none pinned
  the same arrivals are 13.8 and 16.4.
- **A new load is explored once.** The tubes settling at the fit (the play's first mark): five changes of level in a
  second and a half, 0.5 ms on the mark's mean (by the rules, not read frame by frame: lifted through every step,
  brought down by what a paced frame shows, a whole refresh at a time, then one step tried alone and taken back);
  after it the level stands at 0, and the step is tried again after 2, 8, 32 and 60 seconds.
- **A view arrived at is climbed again a step at a time** (the bottle's series: at 1.6x level 3 on arriving and 4
  after 43 frames; at 2.4x 2, 3, then 4 tried and taken back within 5 frames; at 3.8x 0, 1, then 2 tried and taken
  back; at 6x 1 tried and taken back within 6): the steps the arrival passed on its way down are known to fail under
  the new load until each is tried.

Per frame (`LAB_PLAY_SERIES=1 LAB_PLAY_LEVELS=1 make pass-cost PLAY=...`: the level under each frame's time): a lift's
own frames are one late frame (11.9 ms at the bottle's fit, 13.5 at 1.6x), no more.

A look's aid: `LAB_LEVEL_PRINT=1 make run` says each change of level in the terminal.

## 5. Tests

- `native/tests/game/test_detail.cpp` (8 cases): the limits at each level; **O40** (`lab::check_detail`) on five
  loads with a display's whole refreshes and without, and on three loads that change; its self-test (a Detail that
  tries a failed lift again at once, one that never lifts, one that keeps its level under a load come by itself); a
  lift taken back waits four times as long, and a load fallen by a quarter is tried at once; no lift while the rays'
  budget is lowered, none with the governor off, nothing learnt of a stall; a host's slow frame one in 36 neither
  lowers nor delays; the tag moves with a lift alone; frames missed as a view comes closer are the view's.
- ctest `pass_limits` (`tools/test_pass_limits.sh`): §3's rows.
- ctest `capi` (`native/tests/capi/smoke.c`): `cg_ui_frame_detail` and `cg_ui_ray_limits`: off, level 0; a light
  bench at the picture with none in one lift; frames of three refreshes lower the level and leave the rays' budget
  and the tag; a struct not its own refused.
- ctest `shader_compiles`, `shader_budget` (the budgets written again: the limits' literal, the tag in the key).

## 6. Open

- **A run of the limits' study that differed once.** One run of `pass_limits` in sixteen gave 5 pixels visibly apart
  after the lift at rest where the others gave 0 (the same binary, eight at once the same digests). Not found again;
  the test's bound (half of level 0's 15) allows it. If it comes back: the limits' build's variables are set between
  two frames of the study, the first place to look.
- **The load is the vessels' area on the screen.** A pour or a boil is a load the area does not show: a step that
  failed while it lasted keeps its longer wait (a minute at the most) after it ends, until the view moves.
- **The host's slow frame**, one in some 36 at a still bottle (12 to 15 ms among frames of 4 to 7): not this
  stage's, and no longer in its way; its cause is not looked for here.

## 7. Phases

| Phase | What | Outcome |
|---|---|---|
| 1 | The limits read from the frame's parameters, timed against the constants; the cold compile | Done (§2): 2 to 4 % of a heavy frame, the compile as it was |
| 2 | The lifts' tag in the shape key; a change of level on the CPU (the limits' build changes level between frames) | Done (§3): a lift traces again, a lowering keeps |
| 3 | `lab::Detail` and O40 on modelled frames; the C API; the host | Done (§1, §5) |
| 4 | The GPU: the plays governed, levels by mark; the rules changed for what the frames showed | Done (§4), three runs |
| 5 | The user's look and the sign-off | Signed off (2026-12-14) |
