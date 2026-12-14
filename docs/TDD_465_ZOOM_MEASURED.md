# TDD 465: the zoom's cost measured, and what limits on a ray would spare (T-REN-ZOOM-1)

Stage 465 (GAME_SPEC §12.3; §19; R-GPU-5; the user, 2026-12-14). Zooming into a vessel drops the frame rate and
leaves the picture grainy for seconds. The user asked where the cost is and for the ways to hold 120 frames a second
with a picture that looks right, and offered limits such as "a ray refracts at most twice": *a refracted image that is
not refracted again is hard to notice, as one reflection a ray already is; test which limits bring a significant
gain, show me those, and I choose the trade*.

This stage changes nothing a player sees. It builds the measure (two plays that zoom, a count of the frames a view
takes to settle, seven limits on a ray as a study's knobs, each off unless asked), measures, and shows the user the
limits that gain. What is taken is Stage 2's of the track (`docs/roadmap/ROADMAP.md`, T-REN-ZOOM), after the user's
choice.

## 1. What was built

**The plays.** `data/plays/zoom.json` (Le Chatelier's bench: three stoppered tubes standing in a steaming bath, a
picture that changes at every step of the lab) and `data/plays/zoom_beaker.json` (one 500 mL bottle of acid, a picture
that does not change), each seen at the fit and then four times closer by 1.25 squared (1.6x, 2.4x, 3.8x, 6x), with a mark
for each view's arrival (24 frames), its settling (120) and a hold (70), and a shot at each hold.

**The limits** (§3), in the per-pixel source under `#ifdef`s, as Stage 221's `LAB_TRACE_MOST` is: the Godot host
writes each one asked in its environment as a define before a pass's source (`optics_compute.cpp`), so a pass with a
limit is another shader, compiled for the study. With none asked the source is main's, token for token: ctest
`shader_budget` counts the source as the game holds it (`tools/check_shader_budget.py`, `held()`: a study's blocks
left out, their `#else` kept) and its counts are main's, to the line.

| Knob | Values | What a ray past it does |
|---|---|---|
| `LAB_TRACE_MOST` (Stage 221) | 16 (the game), fewer | A ray that has met so many surfaces of a body goes straight on with what they passed |
| `LAB_TRACE_TURNS` | 4 (the game), fewer | The same, for the times a ray is turned back inside a body (total internal reflection) |
| `LAB_BENT_MOST` | all (the game), 2, 1 | A vessel behind those that have bent the ray is met as it lies: its colour and depth where the straight ray crosses it, as a flat thing is |
| `LAB_MEMBERS_BENT` | all together (the game), 1, 0 | Of a vessel and what stands in it (a tube in a bath). 1: each is traced alone, the ray carried from one to the next (no ray passes from the bath's water into a tube's glass and on in one trace). 0: only the outer vessel bends the ray; what stands in it is met as it lies, flat, along the ray's line |
| `LAB_LEGS` | 3 (the game), 2, 1 | 2: no branch inside a vessel (Stage 133's second reflection); the branch's share of the light shows the wall at the pixel. 1: no reflection walked at all; a surface's reflected share shows the wall at the pixel too |
| `LAB_NODES` | 4 (the game), 2, 1 | A ray is traced at 2 wavelengths (or 1, at 550 nm) and the others land where those do (2: between them, linearly); a prism's and a grating's rays keep 4 |
| `LAB_ONE_WAY` | 1 (the game), 0 | The eighths of its corrections a pixel asks whose rays all go one way (Stage 201: an eighth of 128 points). 0: none, the beam's estimate shown as it is: the plan's third stage, tried early |

**On the CPU**: `chem_tool study pass --play data/plays/zoom.json --limits` steps the pass's frames through a third
build of the per-pixel source, the headless host's own (`native/hosts/headless/pass_limits.cpp`: `optics_single.cpp`
under other names with `OPTICS_LIMITS_HOST`, each knob read from the environment once; `OpticsFrames::single_from`
puts it in the single build's place). The lab's library does not hold it. ctest `pass_limits`: none asked, the single
build's frames digest for digest; `LAB_NODES=1`, fewer rays.

**On the GPU**: `make pass-times PLAY=data/plays/zoom.json PLAIN=1 WITH='LAB_NODES=1 LAB_LEGS=2' OUT=limits_zoom` times
the tree's source with each knob set as a version of its own, turn about with none (`tools/pass_times.py --with`);
`SHOTS=dir` keeps each version's pictures at the play's shots. `tools/limits_page.py` writes
`build/limits/index.html` from the pictures and the tables: each limit's picture beside today's, or in its place at
a click, with the milliseconds.

**The frames a view takes to settle**: `chem_tool study retrace --play FILE --after N` (the study of Stage 347, now
for any play) steps N frames more once the play is over and says after how many the picture was settled (under a
thousandth of the sampled pixels reading anything, eight frames running).

**A lattice by the rays' geometry**: `native/tests/game/test_grid.cpp`, a second study beside Stage 201's
(`LAB_GRID_STUDY=1 make check LTC="grid: *rays*"`), §5.

## 2. The zoom's cost

On main 43d2fd9b, an M3 Pro. The GPU: `make pass-times PLAIN=1` (the governor off, the rays' budget whole at 300,000
points a frame, nothing waited for), three turns, a mark's mean frame (TDD 449). The CPU: the pass's own frames in
single precision, every 8th pixel across and down (`study retrace`; a count times 64 is the screen's).

**The GPU's frame, ms** (8.33 is 120 frames a second):

| View | Bottle: arriving | settling | held | Tubes in a bath: arriving | settling | held |
|---|---|---|---|---|---|---|
| fit | | 5.5 | 5.7 | | 13.1 | 11.5 |
| 1.6x | 7.3 | 5.5 | 5.9 | 32.6 | 25.7 | 15.9 |
| 2.4x | 11.9 | 6.3 | 5.9 | 39.1 | 39.9 | 37.1 |
| 3.8x | 18.6 | 11.1 | 6.1 | 49.7 | 50.7 | 52.0 |
| 6x | 21.7 | 19.1 | 9.4 | 64.1 | 59.6 | 60.2 |

**What the frames do, a sampled frame of the hold** (CPU):

| View | Bottle: pixels read | corrections | Tubes: pixels read | stepped in full | beams traced again | corrections |
|---|---|---|---|---|---|---|
| fit | 1 | 0 | 84 | 0 | 0 | 11 |
| 1.6x | 0 | 0 | 318 | 9 | 9 | 507 |
| 2.4x | 9 | 1 | 1,277 | 25 | 24 | 1,763 |
| 3.8x | 45 | 11 | 2,374 | 49 | 38 | 1,673 |
| 6x | 1,384 | 820 | 3,917 | 135 | 114 | 1,406 |

**The frames a view takes to settle** once it rests (`study retrace --after 3000`, the rays' budget whole):

| View | Bottle | Tubes in a bath |
|---|---|---|
| fit | 123 frames (1.0 s) | never: 97 pixels read a frame still |
| 1.6x | 118 (1.0 s) | never: 262 |
| 2.4x | 138 (1.2 s) | never: 565 |
| 3.8x | 179 (1.5 s) | never: 1,260 |
| 6x | 263 (2.2 s) | never: 2,996 (9 % of the screen, every frame) |

What these say:

- **A picture that does not change is cheap once it has settled, at any view**: the held bottle is 5.7 to 6.1 ms up
  to 3.8x. Its cost is the arrival (every beam traced: 22 ms at 6x) and the settling (every refracting pixel asks its
  128 points of corrections; at 6x they are still being paid when the hold is timed, 9.4 ms).
- **A picture that changes never settles, and its cost follows its area on the screen**: the bath steams and the
  tubes' equilibria move, so at every step of the lab the bodies' colours change and every pixel of them is coloured
  again (the lean pass), some beams are traced again (at 6x, 114 a sampled frame, 7,300 on the screen: half because
  what lies on their rays' rows changed, half because the body their inner branch looks into changed colour, Stage
  133's guard), and their histories start again (266 a sampled frame). 60 ms at 6x against 11.5 at the fit, for 46
  times the pixels read.
- The rays' budget (the governor's one lever) reaches the corrections alone; what is coloured again and traced
  again is outside it.

## 3. The limits: what each spares

On main a354cee6 (Stages 460 and 462 merged: a graded column's rays are in the source), the same machine. Each limit is
a version of the tree's source, timed turn about with none asked (`make pass-times ... WITH=`, two turns, the mark's
mean frame); bold is apart from today beyond the turns' own spread (their median 0.5 ms). The plan's rule for
*significant*: a tenth of a heavy mark's mean frame, or 1 ms at a mark over 8.33 ms.

**Tubes in a bath, the frame's own time** (`PLAIN=1`: the governor off, the rays' budget whole), ms:

| Asked | fit | 1.6x | 2.4x | 3.8x | 6x | arriving at 6x |
|---|---|---|---|---|---|---|
| none (today) | 10.7 | 15.5 | 37.4 | 52.9 | 61.4 | 65.1 |
| `LAB_TRACE_MOST=4` | 10.6 | **15.1** | **36.2** | **49.0** | **57.5** | **62.1** |
| `LAB_TRACE_TURNS=0` | **10.2** | **14.0** | **30.0** | **44.5** | **49.0** | **52.2** |
| `LAB_MEMBERS_BENT=1` (each alone) | **9.4** | **13.9** | **29.9** | **47.9** | **54.4** | **56.4** |
| `LAB_MEMBERS_BENT=0` (flat) | **9.1** | **11.7** | **18.9** | **35.5** | **34.1** | **35.6** |
| `LAB_LEGS=2` | **9.1** | **11.4** | **21.2** | **37.9** | **45.3** | **47.0** |
| `LAB_NODES=2` | **10.5** | **15.0** | 37.4 | 52.4 | **59.2** | **63.6** |
| `LAB_NODES=1` | **9.3** | **13.5** | **32.0** | **43.3** | **41.5** | **44.4** |
| `LAB_ONE_WAY=0` | 11.1 | **14.7** | **25.3** | **41.4** | **55.2** | **61.7** |
| `LAB_LEGS=2`, `LAB_NODES=2` | **9.0** | **11.1** | **20.6** | **36.6** | **43.9** | **45.2** |
__GOOD_PLAIN__
| `LAB_LEGS=2`, `LAB_MEMBERS_BENT=0` | **9.2** | **10.9** | **15.2** | **27.2** | **28.6** | **29.0** |
| those two, `LAB_NODES=1`, `LAB_TRACE_TURNS=0`, `LAB_TRACE_MOST=4` | **9.1** | **10.7** | **13.8** | **22.2** | **22.4** | **22.1** |
| all six (`LAB_ONE_WAY=0` too) | **9.1** | **10.5** | **11.1** | **13.7** | **17.4** | **18.2** |

**Tubes in a bath, a player's frame** (`GOVERNED=1`: the governor at work, so today's frame is shorter and its picture
grainier for longer), ms:

| Asked | fit | 1.6x | 2.4x | 3.8x | 6x | arriving at 6x |
|---|---|---|---|---|---|---|
| none (today) | 12.4 | 16.7 | 22.0 | 32.6 | 38.8 | 41.1 |
| `LAB_LEGS=2` | **9.1** | **12.2** | **17.1** | **22.0** | **31.1** | **30.5** |
| `LAB_MEMBERS_BENT=0` | **9.1** | **13.4** | **16.4** | **19.8** | **26.2** | **25.0** |
| `LAB_ONE_WAY=0` | **10.2** | **14.3** | **20.5** | **28.6** | 43.5 | 43.1 |
| `LAB_LEGS=2`, `LAB_NODES=2` | **9.0** | **12.9** | **16.5** | **22.9** | **30.8** | **28.6** |
__GOOD_GOVERNED__
| `LAB_LEGS=2`, `LAB_MEMBERS_BENT=0` | **9.1** | **12.9** | **15.0** | **17.3** | **23.6** | **21.7** |
| those two, `LAB_NODES=1`, `LAB_TRACE_TURNS=0`, `LAB_TRACE_MOST=4` | **8.7** | **9.9** | **13.1** | **14.3** | **18.4** | **16.0** |
| all six | **8.7** | **10.2** | **10.9** | **13.4** | **17.1** | **16.9** |

**The bottle** (plain; it holds 5.5 to 5.8 ms up to 3.8x whatever is asked), ms:

| Asked | arriving at 6x | settling at 6x | held at 6x |
|---|---|---|---|
| none (today) | 21.5 | 19.1 | 9.2 |
| `LAB_LEGS=2` | **16.6** | **14.4** | **7.2** |
| `LAB_NODES=1` | **18.1** | **16.1** | 14.9 (slower: its pixels ask corrections for longer) |
| `LAB_LEGS=2`, `LAB_NODES=2` | **20.5** | **18.7** | **7.3** |
| `LAB_ONE_WAY=0` | **10.5** | **5.0** | **5.7** |
| `LAB_ONE_WAY=0`, `LAB_LEGS=2`, `LAB_NODES=2` | **12.7** | **5.3** | **5.7** |
__GOOD_BOTTLE__

**Two tubes in an ice bath** (`data/plays/nested.json`, plain), ms:

| Asked | settled, 1x | seen close (16x) | a tube carried | the bench whole |
|---|---|---|---|---|
| none (today) | 11.6 | 53.2 | 10.9 | 14.1 |
| `LAB_LEGS=2` | **9.3** | **43.2** | **8.9** | **10.9** |
| `LAB_MEMBERS_BENT=1` | 12.3 | **49.9** | 14.8 | 13.8 |
| `LAB_MEMBERS_BENT=0` | **9.3** | **20.1** | 11.2 | **9.9** |
| `LAB_NODES=1` | 11.3 | **18.1** | **8.3** | 13.6 |
| `LAB_TRACE_TURNS=0` | 11.7 | **42.2** | 11.3 | 14.3 |
| the five of the tubes' table | **8.7** | **10.4** | **8.3** | **8.5** |

**The fitted view's own play** (`data/plays/cost.json`, plain): no limit moves its heavy marks. Pouring is 19.4 ms
today and 18.2 to 18.6 with any limit, the rest after it 21.0 and 19.7 to 20.2 (differences within the turns'
spread): that time is not the rays'. Carrying and stirring go from 8.3 to 6.5 to 7.0 with `LAB_LEGS=2`,
`LAB_NODES=1` or `LAB_TRACE_TURNS=0` alike. `LAB_BENT_MOST=1` moves nothing but the carried marks (7.0), as the CPU
said it would (§7).

**On the CPU** (`study pass --limits`, the tracer's work as a part of today's over the whole play; at the 6x hold, the
sampled pixels of 32,400 visibly apart from today's on the eye metric, a context and not the verdict):

| Asked | Tubes: work | visibly apart at 6x | Bottle: work | visibly apart at 6x |
|---|---|---|---|---|
| `LAB_TRACE_MOST=4` | 0.98 | 99 | 0.99 | 9 |
| `LAB_TRACE_TURNS=0` | 0.90 | 127 | 0.97 | 15 |
| `LAB_BENT_MOST=1` | 1.00 | 0 | 1.00 | 0 |
| `LAB_MEMBERS_BENT=1` | 0.95 | 603 | 1.04 | 0 |
| `LAB_MEMBERS_BENT=0` | 0.72 | 1,074 | 1.00 | 0 |
| `LAB_LEGS=2` | 0.77 | 100 | 0.88 | 5 |
| `LAB_NODES=2` | 0.88 | 23 | 0.94 | 0 |
| `LAB_NODES=1` | 0.63 | 85 | 0.86 | 50 |
| `LAB_ONE_WAY=0` | 0.95 | 39 | 0.71 | 0 |
| `LAB_LEGS=2`, `LAB_NODES=1`, `LAB_TRACE_TURNS=0`, `LAB_TRACE_MOST=4` | 0.50 | 359 | 0.74 | 40 |
| those four and `LAB_ONE_WAY=0` | 0.45 | 272 | 0.56 | 16 |

__LIMITS_SAY__

## 4. The pictures, and the look

__PICTURES__

## 5. A coarse lattice with the rays' geometry interpolated

Stage 201 filled a block's inner pixels with its corners' colours and found 41 to 53 % of a close bath fillable.
The plan's fifth stage would interpolate the rays' geometry instead (where a ray lands, what its surfaces passed, its
chords) and shade each pixel itself. Measured here on the truth's own tracer (`optics_ray`, three wavelengths), a
window of 256 x 256 pixels at the middle of the vessels: a block of k pixels is filled where its four corners' rays go
one way and every inner pixel's own ray is within a tolerance of the corners' bilinear one; it is *told* smooth by
its corners and one ray more, its middle's.

Pixels filled, and the rays traced as a part of one a pixel (under 100 %: the lattice spares rays):

| Scene | Blocks of | within 0.25 px, 0.5 % | within 1 px, 2 % |
|---|---|---|---|
| A bottle at 6x | 2 | 90 % filled, 59 % of the rays | 93 %, 55 % |
| | 4 | 78 %, 34 % | 88 %, 24 % |
| | 8 | 54 %, 49 % | 75 %, 28 % |
| A bottle at 2.4x | 4 | 25 %, 86 % | 54 %, 57 % |
| Tubes in a bath at 6x | 2 | 31 %, 113 % | 46 %, 98 % |
| | 4 | 13 %, 97 % | 30 %, 81 % |
| | 8 | 0 %, 102 % | 11 %, 91 % |
| Tubes in a bath at 2.4x | 4 | 0 %, 109 % | 15 %, 94 % |

(The tolerance: an inner ray's landing in pixels, and what its surfaces passed and its chords as a part of the light.
A block is told smooth wrongly in 0 to 0.3 % of blocks: the middle ray is a safe test.)

A lone bottle seen close is smooth: blocks of 4 trace a quarter to a third of the rays. Round tubes in a round bath
are not: the rays through two curved liquids bend too unevenly for four corners to say where the pixels between
land, and the lattice spares nothing where the frame is worst. A bilinear lattice is not worth a stage for the heavy
scenes; a cache of the beams themselves, kept in the vessel's frame (the track's Stage 6), spares the same rays with
no error, and is the better use of the same idea.

## 6. What this means for the track

__RANKING__

## 7. Open

- **The bench's infrared mark in single precision is not the same from run to run** on main (43d2fd9b): `chem_tool
  study pass --only bench --build single` gives another digest for mark 9 (`infrared`) at each run, in main's own
  build as in this stage's (six runs, six digests; its pixels read 19,017 to 22,749). `make pass-ab BASE=main` therefore
  says "another" on that one mark whatever the change (125 pixels, the worst 2.3 on the eye metric, none visible).
  Every other mark of the thirteen plays is main's, bit for bit, in double and in single precision. Not this stage's
  to find: something of that mark reads a value it did not write, or the clock.
- `LAB_BENT_MOST` reaches only a vessel held in front of another: the walk meets one vessel (with what stands in it) a
  layer, and a bench's vessels stand side by side in one layer. Its gain is the carried marks' alone.
- Each limit's cold compile on the device is not timed here (a define folds on the device, not in the SPIR-V the gate
  counts): Stage 2's, for the limits taken.

## 8. Tests

- ctest `pass_limits` (`tools/test_pass_limits.sh`): the limits' build with none asked steps the single build's frames
  (digests and rays, every mark of `zoom_beaker.json`); with `LAB_NODES=1` the frames move and the rays are fewer.
- ctest `shader_budget` (`tools/check_shader_budget.py --self-test`): a study's block is not counted, its `#else` is.
- ctest `shader_compiles`: the fourteen passes as the host assembles them, none asked, within their budgets (each
  limit's define compiles too: `tools/pass_compile.py --define OPTICS_NODES_ASKED=1`, by hand).
- `tools/limits_page.py --self-test` (ctest `limits_page_self_test`): two pictures apart in three pixels of sixteen,
  a table's gain, the page's pairs.
- `tools/pass_times.py --self-test` as it was.
- Studies, asserting nothing: `LAB_GRID_STUDY=1` (§5); `study retrace --after`.

## 9. Phases

| Phase | What | Outcome |
|---|---|---|
__PHASES__
