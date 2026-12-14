# TDD 465: the zoom's cost measured, and what limits on a ray would spare (T-REN-ZOOM-1)

Stage 465 (GAME_SPEC §12.3; §19; R-GPU-5; the user, 2026-12-14). Zooming into a vessel drops the frame rate and
leaves the picture grainy for seconds. The user asked where the cost is and for the ways to hold 120 frames a second
with a picture that looks right, and offered limits such as "a ray refracts at most twice": *a refracted image that is
not refracted again is hard to notice, as one reflection a ray already is; test which limits bring a significant
gain, show me those, and I choose the trade*.

The stage builds the measure (two plays that zoom, a count of the frames a view takes to settle, seven limits on a
ray as a study's knobs), measures, and shows the user the limits that gain (§1 to §9, with every limit off unless
asked). **The user chose (2026-12-14): every limit shown but the inner vessels drawn flat is acceptable, and is the
game's default** (§10). What turns them off again while the frame holds is the track's next stage (§11).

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
| `LAB_LEGS` | 3 (the game), 2, 1 | 2: no branch inside a vessel (Stage 133's second reflection); the branch's share of the light shows the wall at the pixel (§10: crossing its vessel as the ray did). 1: no reflection walked at all; a surface's reflected share shows the wall at the pixel too |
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
| the four whose pictures hold (§4): `LAB_LEGS=2`, `LAB_NODES=1`, `LAB_TRACE_TURNS=0`, `LAB_TRACE_MOST=4` | **8.2** | **10.0** | **15.2** | **26.3** | **27.1** | **27.2** |
| those four and `LAB_ONE_WAY=0` | **8.4** | **10.1** | **11.4** | **15.5** | **20.7** | **22.3** |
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
| the four whose pictures hold | **8.7** | **11.8** | **13.1** | **15.5** | **19.3** | **17.7** |
| those four and `LAB_ONE_WAY=0` | **8.7** | **10.5** | **11.4** | **15.4** | **18.9** | **18.4** |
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
| the four whose pictures hold | **12.7** | **12.3** | 10.6 |
| those four and `LAB_ONE_WAY=0` | **7.8** | **5.4** | **6.2** |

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

What these say, limit by limit (the tubes at 6x, the frame's own time; today 61.4 ms):

| Limit | Spares | Significant? |
|---|---|---|
| What stands in a vessel drawn flat (`LAB_MEMBERS_BENT=0`) | 27.3 ms (44 %) | Yes, the most; its picture does not hold (§4) |
| One wavelength a ray (`LAB_NODES=1`) | 19.9 ms (32 %); the ice bath seen close 53 to 18 ms | Yes |
| No branch inside a vessel (`LAB_LEGS=2`) | 16.1 ms (26 %); 2.3 ms at the fit | Yes |
| No ray turned back inside a body (`LAB_TRACE_TURNS=0`) | 12.4 ms (20 %) | Yes |
| What stands in a vessel traced alone (`LAB_MEMBERS_BENT=1`) | 7.0 ms (11 %); none on the ice bath | Barely, and for another picture |
| A one-way pixel asks nothing (`LAB_ONE_WAY=0`) | 6.2 ms (10 %) at 6x, 12.1 ms (32 %) at 2.4x; the bottle's arrival at 6x halved, its settling 19 to 5 ms | Yes (the plan's third stage) |
| Four meetings a body (`LAB_TRACE_MOST=4`) | 3.9 ms (6 %) | By the 1 ms rule alone |
| Two wavelengths a ray (`LAB_NODES=2`) | 2.2 ms (4 %), nothing from 2.4x to 3.8x | No |
| One vessel bends a ray (`LAB_BENT_MOST=1`) | nothing but a carried vessel's marks | No |

- **The user's "a refracted image is not refracted again" is two limits here, and neither is where the cost is.** A
  vessel behind another (`LAB_BENT_MOST`) is rare on a bench: vessels stand side by side. A vessel inside another
  (`LAB_MEMBERS_BENT`): tracing each alone, so that no ray is refracted by the bath and then by a tube in one trace,
  spares a tenth. What spares 44 % is not tracing the inner vessels at all, and then their glass is not drawn.
- **The gains do not add**: the four whose pictures hold spare 55 % together (27.1 ms) where their sum would be 84 %;
  with the one-way pixels asking nothing, 66 % (20.7 ms).
- **No set of limits holds 8.33 ms on the tubes at 6x**: 20.7 ms ungoverned, 18.9 governed, with all five. On a
  picture that does not change they do: the bottle arrives at 6x in 7.8 ms, settles in 5.4 and is held in 6.2.
- **At the fitted view the limits spare little**: 1.6 to 2.6 ms of the tubes' 10.7, nothing of the cost play's pour.
- The governor already trades the picture for the frame (38.8 ms at 6x governed against 61.4): under it the limits'
  gain is in the picture's grain as much as in the frame.

## 4. The pictures, and the look

`build/limits/index.html` (`python3 -I tools/limits_page.py`, from the pictures the GPU took at each hold with the
rays' budget raised to 1,200,000 points, so that each is as settled as a changing picture gets): every limit at a
glance first, then a section a limit, each shot beside today's or in its place at a click. 142 pairs: the tubes and the
bottle at five views, the ice bath's four shots.

What I see in them (the user's eye is the verdict, not this):

| Limit | Its picture beside today's |
|---|---|
| `LAB_LEGS=2` | The tubes, the bottle and the ice bath as today's. What goes: faint orange streaks in the tubes' glass above the bath (the liquid's colour, seen by the second reflection), a little of the light inside the liquid |
| `LAB_NODES=2` | Not told from today's |
| `LAB_NODES=1` | As today's but for a few stray pixels at glass edges (the bottle's neck, the bath's side) |
| `LAB_TRACE_TURNS=0` | As today's, and the grainy band at the bath's water line is clean |
| `LAB_TRACE_MOST=4` | As today's |
| `LAB_ONE_WAY=0` | As today's |
| The four together, and with `LAB_ONE_WAY=0` | The tubes' liquid a little plainer (fewer lights in it), stray pixels at the bath's side; the bench at 2.4x as today's |
| `LAB_MEMBERS_BENT=1` | Another picture: the tubes stand where they lie, closer together (the bath's water no longer spreads them), their surfaces darker at the edge |
| `LAB_MEMBERS_BENT=0` | Does not hold: the inner vessels' glass is gone, so two tubes of clear water in the ice bath are not there at all; the tubes' liquid is too deep a red (the flat drawing's depth is the outline's width, the traced tube's its bore) |

The flat stand-in is the game's own flat drawing (as with no compute, Stage 244) at the place the bath's water puts
it. A fair picture of that limit would need an inner vessel's own cheap model (its bore, its glass drawn without a
trace): a stage's work, not a knob's, and not built here.

**The live look**, since motion shows what a still does not (each knob alone or together; the experiment "Le
Chatelier" for the tubes in a bath, zoomed with the wheel):

```
cd /Users/alonkellner/MyDir/Code/Personal/chem-game-v2/.claude/worktrees/stage-465 && make run
cd /Users/alonkellner/MyDir/Code/Personal/chem-game-v2/.claude/worktrees/stage-465 && LAB_LEGS=2 make run
cd /Users/alonkellner/MyDir/Code/Personal/chem-game-v2/.claude/worktrees/stage-465 && LAB_NODES=1 make run
cd /Users/alonkellner/MyDir/Code/Personal/chem-game-v2/.claude/worktrees/stage-465 && LAB_TRACE_TURNS=0 make run
cd /Users/alonkellner/MyDir/Code/Personal/chem-game-v2/.claude/worktrees/stage-465 && LAB_LEGS=2 LAB_NODES=1 LAB_TRACE_TURNS=0 LAB_TRACE_MOST=4 LAB_ONE_WAY=0 make run
```

(A limit asked is another shader: its first frames wait for its compile, some half a minute.)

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

1. **The limits are the user's choice** (the track's Stage 2), from: no branch inside a vessel, one wavelength a ray
   (a prism's and a grating's keep four), no ray turned back inside a body, four meetings a body. Together they
   halve the frame at 6x and their pictures are close to today's. Taken, each becomes a constant of the source and of
   the truth, so that the GPU is held to a truth with the same limit.
2. **A one-way pixel asking nothing is confirmed** (Stage 3): alone it brings the bottle to the floor at every view
   and its settling from 19 to 5 ms, with no pixel visibly apart. On the tubes it spares a third at 2.4x and a tenth
   at 6x, where the rims take the points it frees: the budget must be in milliseconds over what is traced, coloured
   and corrected, as planned, for the frame to follow.
3. **What is left at 6x after all of it, 20 ms, is the changing picture's own**: every pixel of the bath coloured
   again at each step of the lab, and the beams traced again. Stages 4 (keys that do not follow the zoom) and 5 (the
   kept beams in the vessel's frame) are where it goes, and the colour by a table after them.
4. **The coarse lattice is dropped** (§5): it spares nothing where the frame is worst.
5. **An inner vessel drawn without a trace** would spare the most of any limit (44 %), at the cost of its glass. It
   is not proposed; if the user wants that trade, it is a stage of its own (a cheap model of a vessel inside
   another), to be shown as these were.

## 7. Open

- **The bench's infrared mark in single precision is not the same from run to run** on main (43d2fd9b): `chem_tool
  study pass --only bench --build single` gives another digest for mark 9 (`infrared`) at each run, in main's own
  build as in this stage's (six runs, six digests; its pixels read 19,017 to 22,749). `make pass-ab BASE=main` therefore
  says "another" on that one mark whatever the change (125 pixels, the worst 2.3 on the eye metric, none visible).
  Every other mark of the thirteen plays is main's, bit for bit, in double and in single precision. Not this stage's
  to find: something of that mark reads a value it did not write, or the clock.
- `LAB_BENT_MOST` reaches only a vessel held in front of another: the walk meets one vessel (with what stands in it) a
  layer, and a bench's vessels stand side by side in one layer. Its gain is the carried marks' alone.
- The five limits' cold compile on the device, taken together, is main's (§10: 37 s against 40 s); each alone is not
  timed.
- **The screenshots' `O4` record is passed on main's own pass** (§10; `bench/o4/screenshots.json`): the pour panel 17
  to 20 visibly off where 16 are recorded, the boiling flask 7 to 8 where 2 are, with the limits unasked as with them
  at their full values (five runs, 2026-12-14, on main 38095181). A run on a354cee6 met the record; between them
  Stages 469, 316, 472, 470, 468 and 463 landed. For the stage that moved it (a `make screenshots` on each base
  finds which), or a re-record with the user's look (`O4_WRITE=1`); not re-recorded here, since nothing of this stage
  moved it.

## 8. Tests

- ctest `pass_limits` (`tools/test_pass_limits.sh`): the limits' build with none asked steps the single build's frames
  (digests and rays, every mark of `zoom_beaker.json`); with `LAB_NODES=1` the frames move and the rays are fewer. With the
  game's limits (read from the host's file) no mark is visibly apart from none in over 10 of a thousand pixels (§10).
- ctest `shader_budget` (`tools/check_shader_budget.py --self-test`): a study's block is not counted, its `#else` is.
  A taken limit's block is counted, its `#else` (the picture with none) is not (§10).
- ctest `shader_compiles`: the fourteen passes as the host assembles them, none asked, within their budgets (each
  limit's define compiles too: `tools/pass_compile.py --define OPTICS_NODES_ASKED=1`, by hand).
- `tools/limits_page.py --self-test` (ctest `limits_page_self_test`): two pictures apart in three pixels of sixteen,
  a table's gain, the page's pairs, the counts kept and a picture changed counted again.
- `tools/pass_times.py --self-test` as it was.
- Studies, asserting nothing: `LAB_GRID_STUDY=1` (§5); `study retrace --after`.

## 9. Phases

| Phase | What | Outcome |
|---|---|---|
| 1 | The plays; the limits' build on the CPU (`--limits`); the knobs `LAB_TRACE_TURNS`, `LAB_BENT_MOST`, `LAB_MEMBERS_BENT`, `LAB_LEGS`, `LAB_NODES` on the GPU and the CPU; `pass_times.py --with`, `--shots`, `--out`; `limits_page.py` | Done. None asked: main's frames bit for bit (`make pass-ab BASE=main`, but §7's mark), main's shader counts |
| 2 | The zoom's cost: the GPU's frame by view, the CPU's counts, the frames to settle (`retrace --play`, `--after`) | Done, §2 |
| 3 | A lattice by the rays' geometry | Done, §5: not worth a stage |
| 4 | Each limit timed (main 43d2fd9b) and its first pictures; `LAB_ONE_WAY` | Done. Two stand-ins were unfair in their pictures: with no branch the glass went grey (the branch's light lost), and the flat inner vessels were not drawn above the bath |
| 5 | The stand-ins made fair (a branch not walked keeps its light; inner vessels each alone, or flat past the outline too); main merged (Stages 460, 462); every limit and the sets timed again, governed too, on four plays; the pictures and the page | Done, §3, §4 |
| 6 | The user's look and choice | Done, 2026-12-14: every limit but the inner vessels drawn flat is acceptable and is the default |
| 7 | The five limits the host's defaults (`FULL=1` the picture with none; the CPU's frames and the truth as they were); the five on every study play; a branch not walked crosses its vessel as the ray did (mercury); `pass_limits` holds the game's limits; GAME_SPEC §12.3, §20 | §10 |
| 8 | The user's look at the game as it is now, and the sign-off | Signed off, 2026-12-14; the frame-rate mechanism (§11) asked for as the next stage |

## 10. The user's choice: the limits the game is drawn with

The user, 2026-12-14, on §3's table and §4's pictures: *almost all optimizations are acceptable; the only one which is
not is `LAB_MEMBERS_BENT=0`; make the rest enabled by default.* Taken: the five that gain and were shown together.

| Limit | The game's value | With none (`make run FULL=1`) |
|---|---|---|
| Legs walked (`LAB_LEGS`) | 2: no branch inside a vessel | 3 |
| Wavelengths a ray (`LAB_NODES`) | 1 (a prism's and a grating's rays keep 4) | 4 |
| Turned back inside a body (`LAB_TRACE_TURNS`) | 0 | 4 |
| Meetings a body (`LAB_TRACE_MOST`) | 4 | 16 |
| The eighths of its corrections a one-way pixel asks (`LAB_ONE_WAY`) | 0 | 1 |

Not taken: the inner vessels drawn flat (refused), each traced alone (`LAB_MEMBERS_BENT=1`: another picture for a tenth
at 6x, and a carried tube's frame a third longer on the ice bath), one vessel bending a ray (`LAB_BENT_MOST=1`:
nothing spared), two wavelengths (one is taken). They stay a study's knobs, off.

**How.** The limits are the GPU's alone. The host writes each as a define before every pass's source, always, with
the game's value unless the environment gives another (`optics_compute.cpp`); `make run FULL=1`, `make pass-times
FULL=1` give the values with none. The per-pixel source's other branch (`#else`) is the picture with none: the CPU's
frames (the lab's two builds), the truth, every test that holds one to the other and every digest are as they were.
The screenshots' `O4` (the GPU against the truth) is taken at `FULL`, so its record stands. ctest `shader_budget`
counts the source as the GPU holds it now (the taken limits' blocks in, their `#else` out: +1.0 % lines, 3
functions), ctest `shader_compiles` each pass with them (+1.3 to 1.7 % SPIR-V instructions before the device folds
them).

**A branch not walked crosses its vessel as the ray did.** Before taking `LAB_LEGS=2`, the five were run against
none on the study's thirteen plays (CPU, sampled pixels of 32,400 visibly apart at the worst mark). Twelve were
within 1 %; mercury in a beaker was 979 (3 %), by `LAB_LEGS=2` alone: its mercury showed grey, not near black
(pictured on the GPU: `build/limits/shots/mercury/`). The stand-in gave a branch's share the wall's light, right for
clear glass over the wall and wrong where the ray itself is dark. Walking only strong branches (a tenth of the
pixel's light or more) left 819 and kept a third of the gain, so it was dropped. The stand-in now sends the share
through the body whose surface turned it as the ray itself went (the same pass and chord, coloured where the beam is
read: geometry, so no colour is kept in it and nothing more is traced again), then to the wall's light at the pixel:
mercury 120 with `LAB_LEGS=2` alone, and the tubes better too (at the 6x hold 47 where it was 107).

The five together against none, with that stand-in (work: the tracer's, as a part of none's):

| Play | Work | Visibly apart at the worst mark, of 32,400 |
|---|---|---|
| bench (the cost play's) | 0.57 | 6 |
| tubes in a bath | 0.46 | 223 (carried) |
| nested (the ice bath) | 0.45 | 53 |
| mercury | 0.63 | 178 (carried) |
| thermal | 0.71 | 2 |
| viewer | 0.73 | 3 |
| layers | 0.58 | 56 |
| prism | 0.79 | 28 |
| tubing | 0.42 | 53 |
| lamps | 0.87 | 2 |
| free | 0.53 | 37 |
| iodide | 0.68 | 2 |
| barometer | 0.68 | 3 |

**Held by** ctest `pass_limits`: the limits read from the host's own file, the bottle's frames with them within 10
of a thousand sampled pixels visibly apart from the frames with none at every mark (2 measured). A limit added to the
host, or a stand-in made worse, fails there.

**On the GPU, the game as it is now against `FULL`** (two turns, the mark's mean frame, ms):

| Play, mark | The game | `FULL` |
|---|---|---|
| Tubes in a bath (`zoom.json`), each pass waited for: hold at the fit | 8.7 | 11.0 |
| hold 1.6x | 10.3 | 15.8 |
| hold 2.4x | 12.5 | 38.3 |
| hold 3.8x | 17.2 | 53.7 |
| hold 6x | 24.6 | 62.1 |
| arriving at 6x | 25.6 | 65.8 |
| The same, governed (a player's frame): hold at the fit | 8.5 | 11.1 |
| hold 2.4x | 12.1 | 20.8 |
| hold 3.8x | 15.3 | 28.6 |
| hold 6x | 19.4 | 40.5 |
| Mercury in a beaker (`mercury.json`): settled | 4.2 | 12.1 |
| at rest, close | 6.0 | 24.2 |
| carried | 3.4 | 5.4 |
| The cost play (`cost.json`): settled | 6.0 | 5.9 |
| a vessel carried | 6.8 | 7.7 |
| stirred | 7.0 | 7.8 |
| poured by hand | 19.1 | 19.3 |
| at rest after | 20.9 | 21.0 |

(The turns' spread: 0.1 to 0.2 ms at the median, 2.6 at the most, the governed play's.) The bath is 2.5 times cheaper
at 6x plain and twice governed, and the frame still grows with the view: 8.7 ms at the fit, 24.6 at 6x. The limits
do not make the zoom free; they more than halve it, and the track's later stages (the budget in milliseconds, the
keys that do not follow the zoom) are still wanted. The 6x hold is 24.6 ms where §3's set of five was 20.7: the
stand-in that crosses its vessel costs some 4 ms there (a share more is coloured a pixel), the price of mercury's and
the tubes' better picture. The pour and the rest after it do not move: their cost is not the rays' (TDD 449).

The pictures of both, settled, are in `build/limits/default/` (tubes in a bath, the bottle, the ice bath, mercury):
mercury is near black again, and the bath at 6x is §4's picture of the five, without the dark line the earlier
stand-in drew up the outer vessel's side.

The passes' cold compile (`make compile-cost BASE=main`): 37 s on the clock, main's 40 s (128 s and 130 s summed):
the same.

**The screenshots' `O4`** (the GPU's settled picture against the truth, at `FULL`) does not meet its record on this
base, and not by the limits: three runs with the host as it is now gave the pour panel 17 to 20 pixels visibly off
(16 recorded) and the boiling flask 7 to 8 (2 recorded); two runs with the limits unasked, the pass as it was before
the choice, gave 20 and 7 to 8 (and once 2 where 1 is recorded in three more shots). So asking a limit at its full
value draws what not asking it draws, and the record is passed by main's own pass since a354cee6 (a run on Stage 464's
base met it: 15 and 1). Not this stage's to re-record: §7.

## 11. Next: the limits lifted while the frame holds

The user, with the choice: *we might want either the governor itself or an equivalent mechanism to turn the
optimizations on and off when the frame rate drops, similar to how the rendering features are enabled as the shaders
compile, but driven by the frame rate and its limiting factors.* Proposed as the track's next stage (T-REN-ZOOM-2):

- **The limits become values a frame carries, not defines**: the per-pixel source reads them from the scene's header
  (as the CPU's limits build already reads each from a variable, §1), so one compiled pass serves every level and a
  level costs no compile. To measure first: what the passes lose where the device can no longer fold a constant
  (`make pass-times BASE=`), and the cold compile.
- **The governor sets them** beside the rays' budget, from what it already reads (the frame's mean, the CPU's part,
  whether the view or a vessel moves): the picture starts with the limits on, as the lean passes show it while the
  others compile; a limit is lifted when the frame has held under its target with room for it for a time and the
  view rests; it comes back when the frame passes the target. Each limit has its own measured cost and its own
  visibility, so they are lifted in an order: the one-way pixels' corrections first (the still bottle affords them at
  every view), the wavelengths last.
- **A change of level is a change of what a pixel's rays are**, so the pixels it touches start again: paced by the
  budget, most-changed first (the plan's third stage's budget in milliseconds), never the whole screen in one frame
  (every history starting again is a 74 ms frame at 6x).
- **Held by** the frame at each level on the zoom's plays, a view at rest reaching the picture with none (`O4` at
  the governor's own choice of level, not at `FULL` alone), and no level flickering at a mark's edge (a hysteresis,
  tested on a recorded trace of frames as Stage 293's rules are).
