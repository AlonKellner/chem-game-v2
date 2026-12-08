# Stage 264: over the brim and down the wall (T-LIQ-4)

GAME_SPEC §6 (Overflow), §11 (Over the brim); the roadmap's T-LIQ-4, R-LIQ-4 and R-LIQ-8.

The user asked for this on 2026-12-03: "a thin layer holds above the brim, a low arc; when tension fails, a thin coat runs down the outside until it joins a liquid, or gathers at the vessel's bottom and pours or drips to the next surface".

The user decided on 2026-12-06, after Stage 261:
- Two stages: this one, and Stage 265 for the tray, drawn as puddles on the bench.
- The coat is one rivulet under the spout or the low side, not a sheet all around.

Until this stage, an overflow went at once to an unseen tray. The world had one spill cell, and nothing stood over a brim.

## 1. What changes

### The kernel

`CellMeta` gains two fields:
- `brim` (m³): what an open rigid cell, or a column's top, may hold over its volume. The lab sets it before each step, from the liquid the vessel holds. It is derived, as `stirring` is.
- `spill_to`: the cell's own spill, which is its vessel's coat. When it is −1, the world's spill is used.

`overflow()` changes in two ways:
- It spills what is past `volume + brim` (for a column, `column_volume + brim`).
- It spills to the cell's own spill, or to the world's when the cell has none.

V2 holds a rigid open cell to its volume and its brim. A lab that never goes over a brim saves and digests as before.

### The lab

`lab/surface.hpp` gains the brim's hold: Gibbs' edge with Laplace's first integral (§11).
- `set_brims()` sets each vessel's hold before the step, and lowers it with its turn toward the lip's puddle (Stage 172).
- A vessel's coat (`<vessel>~coat`, a passing cell) is made the first time it lets go.
- Its lengths run down the outside wall at the rivulet's speed (`lab/rivulet.hpp`).
- Each length lands where the rivulet ends:
  - a bath's liquid, when the vessel stands in one;
  - the tray, when the vessel is on the bench;
  - the vessel it stands on;
  - otherwise, the drops or stream from its foot, by Stage 174's `aired`.

### The screen

- The bulge over the brim is drawn as the surface's shape.
- The rivulet is drawn on the outside wall at its width.
- A raised foot's drops are drawn as a lip's are.

## 2. Sources

All three are theory. No measured height of a liquid over a brim was found, and Towell and Rothfeld's and Ataki and Bart's tables were not readable, so the rows are marked design or theory in `data/sources.json` and `docs/DATA_SOURCES.md`.

| What | Source | Held by |
|---|---|---|
| The hold's edge: pinned while `ψ ≤ θ + 90°` | Gibbs; Oliver, Huh and Mason, J. Colloid Interface Sci. 59 (1977) 568, doi:10.1016/0021-9797(77)90052-2 | `test_brim.cpp`: `h = l sqrt(2(1 + sin θ))`, water at 20 °C 3.86 mm |
| A rivulet's flux | Duffy and Moffatt, Chem. Eng. J. 60 (1995) 141; Wilson and Duffy, J. Eng. Math. 42 (2002) 359, eqs. 55-60 | `test_rivulet.cpp`: the small-flux limit against the full `F(ma)` at an upright wall |
| A falling film's speeds (the sheet a rivulet as wide as its wall becomes) | Nusselt; Bird, Stewart and Lightfoot §2.2 | `test_rivulet.cpp`: surface speed 1.5 times the mean |

## 3. What was measured

**The hold.**
- Water stands 3.86 mm over a wide brim.
- A 50 mL beaker (the specific heat bench's dish) holds 6.02 mL over its 74.55 mL to the brim. That 74.55 mL counts its glass, which is in its cell: 11.1 mL.
- `over the brim: a dish filled past its brim ...`: 100 mL poured into it at once leaves 80.57 mL in the cell, its capacity and its hold. The other 30.5 mL runs onto the bench within ten seconds, every quantum accounted for.

**The rivulet's run.** Down a 250 mL beaker's outside it takes 0.54 s at 0.1 mL/s and 0.14 s at 10 mL/s.
- Without the fall's bound, 30 mL/s ran down a 50 mL beaker's 8 cm way in 0.02 s, faster than a fall. With it, the same takes 0.10 s.
- The way first ran across the flat base to the axis. It now ends at the base's edge, the outside's lowest place.

**On the screen** (`over the brim: what runs down a dish's outside as a hand pours past its brim ...`): a bottle held over the dish pours at up to 180 mL/s, falling to 8 mL/s by the sixth second.
- The rivulet is drawn in 842 of 960 frames, 4.9 px wide at the bench's scale, from the dish's brim to its foot.
- Its front moves at most 6.0 px a frame and never goes back up.
- After the pour stops, the pour's stretch runs off in 0.1 s.
- Two findings along the way:
  - A pour lands by bursts, leaving a few steps with nothing over the brim. A length now takes in what comes within a quarter second, so the rivulet is not cut into stretches.
  - The dish's water, warming, lets a few nanolitres over every other step. That is one length, about 50 µm wide, drawn at the least width anything is drawn at (§12.3), creeping down over some 170 s.

**Notices.** Before, the tray's notice ("spilled into the tray") fired every time the tray gained 0.01 g. A rivulet brings it its liquid over seconds, so in dumas it fired 340 times. Now there is one notice as a vessel runs over ("ran over its brim"), and the tray's notice is silent while a coat runs to it.

**Records** (on main after Stages 257, 260, 262 and 266; every session and 75 golden records the same, digest for
digest):
- separate, yield and quota moved within resolution (the most by 3e-5 of one), re-made.
- **dumas** beyond: its water bath stands at its brim, and now holds some 35 g over it (743.7 to 778.4 g of water) that
  before spilled at once; its warming lets a trickle over from then on.
- **ksp** beyond: "Fill it again" fills the burette some 3 mL past its brim. 0.4 mL stands over it; the rest runs
  down its outside and, the burette over flask B, drips from its tip into the flask. "To 10 mL more" waits on flask
  B's volume, so it ends 11 s sooner, the burette having given 2.7 mL less.
- The user approved both re-recorded (2026-12-07).
- **ksp's tutorial** (found by the pre-land: `lab_tests.experiments_e.1`). "Fill it again" said "type 30" with some
  35 mL still in the burette. The 4.5 mL past its top ran down its outside and dripped into flask B, acid that the
  scale never counted: the student's [OH-] in calcium chloride came out 17 % low (13.23 mL titrated for 15.96).
  Before this stage the tray took that excess, unseen. The step now says "type 20": the burette refills to some
  55 mL, as at its first fill, nothing runs over, and the titration gives 15.98 mL. ksp re-recorded again with the
  user's approval (2026-12-07): the refilled burette 53.9 g of water for 62.1, the overflow's notice gone; its
  person-paced time the same (19 min).
- **dumas's pace** (`data/pace.json`, ctest `pace_dumas`): 5043 steps for 4525, the most in a sample 473 for 269.
  Without this stage its worst sample, as the flask dries, is 269 steps (75x), bound by the flask held to its own
  share (`pinned`). With it, two samples there are bound instead by the heat its last acetone takes as it boils
  (`hidden`), the worst 473 steps (46x). The bath stands 35 g fuller, over its brim, so the flask sits deeper in it;
  that it is heated faster there is the likely cause, not shown. Re-made from three surveys of it, the slowest kept.

**L1.** A column's top (a burette's, ksp) may now hold over its column's volume within its brim. L1 had not been told and stopped ksp's strict run. L1 now holds it to `column_volume + brim`, with a self-test.

**The user's first look (2026-12-07): failed.** "The pouring stream flickers now", and no rivulet was seen. Poured
by hand (the bottle carried over the dish and held there), not by the rated pour the tests and the play used:
- **The stream's flicker, main's too** (main's build, the same probe, the same frames). A lab's step is taken whole and
  the frame's clock may lag it (`ahead` < 0, Stage 208). A bit whose tail landed in the step leaves the air. The one
  behind it, whose front left as that tail did, is then drawn at the lagging clock still short of the surface. So the
  stream stopped 7 to 9 px short of the dish for the frames the step spanned. Now a bit whose front has landed by the
  lab's clock, or lands within what the frame owes it, is drawn landed (`front_s`, `ui_compose.cpp`): the stream's foot
  moves 0.3 px a frame at most through a hand's pour, where it jumped 7 to 9.
- **The rivulet stalled and began again.** What was on the wall was reckoned from each length's whole at its mean
  rate (`m3 x (1 - arrived)`). A hand's pour slows from 138 to 2 mL/s, so that reckoning ran over what was there: what
  went over came out below nothing for a dozen frames at a time, nothing was counted over, and the length ran off and
  a new one began at the brim. Now a length's `m3` is what of it is on the wall, less what reaches its end each step,
  so what is there is known exactly. A length takes on what comes over while its rate since its end is its own within
  a width's tenth: a slowing pour is lengths each of its rate then, and a drop after a pour a bead of its own (before,
  each drop joined the pour's length and drew its top back up to the brim).
- A test of it (`over the brim: poured by hand past a dish's brim, ...`): the stream's foot within 3 px a frame, and
  the rivulet from the brim (0.06 px) to the bench all 228 frames it pours over. dumas re-made (its readings within
  resolution, 0.0027 of one at most); ksp, separate, yield and quota the same, digest for digest.

**The user's second look (2026-12-07): four points.**
> - The overflow should behave exactly like a pour in the geometrical sense, the surface and the overflowing rivulet
>   should be contiguous like the surface and stream when pouring, and the liquid should behave in the same manner as
>   well, beading into droplets when the flow is low enough, or increasing in size when the stream is stronger
> - The overflow should not follow the path a pour would take. Instead, it should follow the contour of the vessel,
>   until it reaches a point from which there is no getting any lower (a local minimum). When it reaches there, it
>   should just go straight down, as if it was a regular pouring stream
> - The rivulet should have a constant velocity and width, while the regular falling pouring stream should have the
>   thinning, accelerating and beading effects of gravity
> - Currently pouring streams don't seem to work correctly. First of all, they don't always reach the actual surface
>   they are being poured onto. Secondly, when pouring a large quantity it's obvious that the water goes through some
>   kind of "queueing" or buffering, where the stream exists a couple of moments before the liquid is actually added to
>   the liquid below, it has an unrealistic feel to it

Asked, the user chose the beads at the brim, as at a lip, and named the queueing "the level rises late".

- **Beads at the brim, as at a lip** (`follow_coats`). The brim is a lip at no tilt (Stage 174): its neck the liquid's
  capillary length, its drop Tate's with Harkins and Brown's factor at that rim (water: 0.0786 mL), and the rate its
  drops become a stream at, Clanet and Lasheras' at a tip twice the rim across (water: 1.71 mL/s). The rate is a mean
  over the last quarter second (`Item::coat_rate`, `COAT_RATE_S`), since a drop dripped into a full vessel comes over
  within one step. Below that rate, what comes over gathers on the brim's outer edge (`Item::coat_owed_m3`, drawn as a
  drop hanging there, `~hangs`) and leaves it a whole drop at a time, a bead (`Air::Aloft::drop`) down the wall. Above
  it, a rivulet, which takes with it what had gathered. Both are saved (`owed`, `rate`) and digested.
- **One speed, one width.** A rivulet's length runs down at one speed all the way (`rivulet::run_speed`: the law at
  its way's mean slope, no faster than a fall's mean over the way's height) and is drawn at one width (its section does
  not fall with the height). A bead runs at the speed of the slowest rivulet, so nothing jumps as one becomes the
  other: 0.097 s down a 50 mL beaker's outside. What leaves a raised foot is the stream or drops of a lip (Stage 174's
  `aired`, `stream::tip`), thinning and speeding as it falls, drawn from the foot straight down.
- **One body with the surface.** A rivulet's body begins under its vessel's surface, rises over the brim's top as
  high as it is thick, rounds its outer edge and runs down the outside as far off it as it is thick, to the foot
  (`rivulet::down`: the outside's lowest place) or a bath's level. In the picture's plane, at the vessel's right
  silhouette: the pass draws a stream's run along a path in that plane, so a rivulet on the front face is not drawn.
  At 27 mL/s it is 9 mm wide, as the law gives.
- **A stream into a full vessel stopped short of it**: its foot was put at the liquid's level over the brim, the
  bulge, which is not drawn. It now lands at the brim's height at most (`lands_at`), on the surface as drawn.
- **The level rising late** was not found on the CPU: a pour by hand into the layers bench's beaker at 4x, its kept
  frames' level within 1 to 3 px of fresh frames' every frame, the stream's arrivals in the lab as its front lands. The
  GPU's history is not ruled out (Open).
- Tests: `over the brim: a full dish dripped into lets what comes over go a drop at a time, ...` (water's beads, each
  a whole drop, at one speed, drawn on 438 of 480 frames, a drop hanging on all of them; the tray gets what was dripped
  within 3 %); the drawn-as-it-runs test holds the body's start inside the brim and its front's steps down the straight
  of the wall within a quarter of each other; the held-up test holds the foot's stream drawn; the hand's test holds the
  stream's foot within 2 px of the brim.

- **Records after main's Stage 256** (the humid room, which re-made every golden record). Git merged the record files
  line by line with no conflict, so this branch's dumas, ksp, quota, separate and yield were each half main's, half its
  own: four "moved beyond" on the runners, against neither run. Main's own build in its own tree reproduces them; in
  this tree it did not, which found it. Main's records taken whole, then judged against this stage's build:
  separate, quota and copper_cycle within resolution (7e-6 of one at most), re-made; yield the same; **dumas** (its
  bath 778.4 g of water for 743.8, over its brim, and its notice from 681 s) and **ksp** (the second fill "type 20":
  the burette's water 56.1 g for 61.7, the overflow's notice gone) beyond, as the user approved (2026-12-07), re-made
  on that approval. The beads move dumas's trickle's readings (its notices) and nothing else. `pace_dumas` passes on
  the pace re-made before; the person-paced times as kept (ksp 17 min for 18, dumas 33). Both sessions the same.

- **The user's third look (2026-12-08)**: "Things look generally better", and two points.
  - *"Rivulets sometimes flicker."* Found: a length that stopped coming over (a pour slowing to drips, each drip's
    length its own) was drawn joined to the surface for 0.05 s after its last bit, then in one frame from where that bit
    had run to: its part over the brim and its top third of the wall gone at once, 32 to 37 px at the bench's zoom, and
    the next drip's length drawn joined again. Now its top leaves the surface then and runs on over the brim and down at
    the run's speed (twice it while it is over the brim, so it is where its bit is once past it): 16 px a frame at most,
    within twice a front's 8.8. Test: `over the brim: what comes over as a hand's pour slows to drips is drawn joined to
    the surface while it comes, ...`. The GPU's frames of a hand's pour past a 50 mL beaker's brim (every fourth frame,
    `make pass-cost` with shots) show clear water's rivulet faintly, with single coloured pixels about it and the stream
    that change frame to frame: the pass's fresh estimate of a thin body that moves every frame (Open).
  - *"When pouring into a multi layered vessel the delay I was talking about happens."* Not found in the layers bench:
    by hand, into its layered beaker and into its empty one, the lab adds the liquid as the stream lands (0.65 s after
    the tilt in both), the lab's frames cost the same (12 to 25 ms on the CPU), the GPU's frames the same (23 ms by
    `make pass-times` GOVERNED=1, a play of both pours), and the GPU's frames every 33 ms of the lab's time show the
    stream on the layered surface 0.13 s after it leaves the lip and its bands mixing from 0.17 s after. Asked of the
    user: which vessel, and a recording.

- **The user's further asks (2026-12-08)**, with their answers to how:
  - *"Drops currently can hang indefinitely, I don't want that. Instead, drops on a rim (overflow or pour) should move
    slowly around the rim toward the rivulet/stream path entrance. Once they reach it they should fall/join, regardless
    of their size."* A drop on a rim leaves once it is whole or once it has been gathering `RIM_DROP_S` (10 s, the
    user's: "at most 10 seconds between drops, regardless of the flow"), whatever it is then: a trickle drips small drops
    at 10 s, then whole ones closer and closer as it quickens, then runs as a rivulet. At the brim the drop is drawn on
    its way round, a quarter turn from the front to the right (where the rivulet's way is), as far round as the more of
    its time's share of 10 s and its share of a whole drop, never back (`coat_hangs_along`, derived; `owed_began`,
    saved, for the brim and for a pouring lip). Tests: `a trickle over a brim leaves a drop at most every 10 s, ...` (a
    warmed full dish's expansion, nanolitres a second: 15 drops of 0.2 to 1.8 nL, each 10 s on its way, the last 2 s
    after the heat is off, none hanging after); `a vessel turned barely past where its lip lets go drips at most 10 s apart ...`: at a lip the hold
    stops the drip at 0.07 mL/s, a drop each second, before it is slow enough for the bound to act, and what stands
    out is drawn back; the bound is there for the lip all the same. A tip's drop (a burette's) hangs as it is.
  - *"The rivulet still flickers when I overflow a beaker in the two liquid layers scene ... As the flow rates change,
    the rivulet flickers."* Found: the whole rivulet was drawn about its newest length's width and depth, and a length
    begins each time the rate has moved by a half or so, so at each its whole way over the brim and off its wall and
    its width moved at once, 1.6 to 3.4 px at the bench's zoom. Now it is drawn about the brim's rate, a mean over the
    last quarter second (`coat_half_cm`, `coat_deep_cm`), lifted toward a younger newest length's where that is more
    (to nothing as it is a quarter second old): a pour's start, which the mean lags, is drawn as wide as it comes.
    Test: `as a hand's pour into a layered beaker runs over and slows, ...` (the layers bench's bottle by hand: under
    1.25 px a frame, 46 frames).
  - *Records*: every session digest for digest. Golden records: syringes, siphon and boyle within resolution (0.011 of
    one at most), re-made; **dumas** beyond: its bath's trickle over its brim, 681 notices as before and a 682nd at
    1580.8 s, the trickle's last drop, which hung on the brim for good, leaving after 10 s. Re-made on the user's
    approval (2026-12-08).

## Open

- **The user's sign-off (2026-12-08)**, to refine in a later stage:
  - *"The rivulet does not fall below the vessel after it reaches the bottom, and liquid is not visually reaching the
    tray."* A vessel on the bench: its rivulet ends at its foot, where the lab gives its liquid to the spill (the tray's
    cell); the tray draws no liquid yet (Stage 265, puddles), so nothing is seen past the foot.
  - *"The rivulet can still flicker, especially when the incoming flow is high."* Not yet looked for at a high flow
    (the tests hold a bottle's pour, up to 30 mL/s).
- **The level rising late** (the user's second and third looks): not reproduced on the CPU or the GPU in the layers
  bench (above). A recording of it on the user's screen, and the vessel it was seen in.
- **Speckle on a moving rivulet.** Its pixels are traced afresh every frame it moves, a few rays each; single
  coloured pixels about it change frame to frame (as about a falling stream). The pass's, not this stage's.
- **A bead's speed.** A bead runs at the slowest rivulet's speed, about a fall's. A real drop on clean glass is pinned
  and slides slower, leaving a trail; not modelled.

- **The bulge is not drawn.** What stands over the brim is in the cell, but the pass draws a vessel's liquid inside its glass: `trace::Inside` is cut by the inside's profile up to the brim. A body over the mouth needs:
  - an edge piece pinned at the brim's outer edge, at the law's arc;
  - its join with the inside's surface.

  For a later stage.
- **Where it lets go.** It always lets go on the screen's right. A beaker's spout, and a turned vessel's low side, where a real one lets go first, are not modelled. A turned vessel's coat is not drawn.
- **A balance's pan.** A vessel standing on a balance lets its coat go to the tray, not the pan, so the balance does not read what runs down.
- **A bulged vessel sealed.** Its hold is then nothing, and what stood over it spills at the step's end.
- **The sheet and the rivulet.** A rivulet as wide as half its wall's round becomes that wall's sheet (Nusselt), and their speeds do not meet at the width where they change over. Only flows of tens of millilitres a second reach it, and the fall's bound binds there first.
- **A trickle drawn at the least width.** A nanolitre-a-step trickle is drawn as thick as anything is (half a pixel and a little, Stage 172), not at its own tenth of a pixel.

## What was done

| Phase | Work | State |
|-------|------|-------|
| 264.1 | The kernel: `brim`, `spill_to`, `overflow()`, V1, V2, L1 (a column's top), save; `chem_tests` (and under the sanitizers) | done (the sanitizers' run at the close) |
| 264.2 | The lab: the hold's law, `set_brims`, the coat, the rivulet's run (no faster than a fall) and where it ends (the outside's lowest place); one notice as a vessel runs over; data rows and gate tests | done |
| 264.3 | The screen: the rivulet and the foot's drops; a person-paced test (a hand's pour past the brim, frame by frame). The bulge: Open | done |
| 264.4 | Records; docs; the commit gate; play-ready; the pre-land; the user's first look (failed: fixed) | done |
| 264.5 | The user's second look: beads at the brim, one speed and width, one body with the surface, a stream to a full vessel's brim; tests; records; the user's look | done ("generally better") |
| 264.6 | The user's third look: a stopped length's top runs on from the surface (no jump); the layered delay looked for on the CPU and the GPU; drops on a rim at most 10 s apart, round the brim to the rivulet's way; the rivulet drawn about its brim's mean rate; records; the user's look | done: signed off by the user (2026-12-08: "Approved, land 264 and proceed for now. However, it's still far from perfect and it'll need more refinement") |
