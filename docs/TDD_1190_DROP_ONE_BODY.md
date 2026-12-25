# TDD 1190: a drop as one body, a stirred surface met

GAME_SPEC §11 (A falling drop seen), §13.4 (What it brings, where it lands), §18 SM1, §20 `falling_drop`. The user's
look at the plume bench ("Drop plumes, to try"), verbatim:

1. "Drops over stirred liquids behave very strangely, animating from the settled liquid height, and in general feel
   wrong. When stirring, the drop animation may fade quicker (due to the effect of stirring), and it should start at
   the bottom of the stir cone, not at an irrelevant height."
2. "The drops start looking good, then as they go through the air they look super strange, a different colour than
   when it was growing, not a smooth visual change but a sudden shift in colour, shape and size, and some drops even
   have a strange outline for some unknown reason. It looks very flat and cartoonish. Then they reach the surface and
   turn into plumes but it doesn't really look realistic enough."

The screen alone changes: the kernel and the lab are unchanged, and no record moves.

## 1. Causes

**Three bodies, three drawings.** The drop hanging at a tip is a body of the optical pass (an ellipsoid of the liquid
it leaves from, `blob`): its colour is its liquid's absorbance through its own thickness, and it bends what is behind
it. Stage 1087 drew the falling drop as something else: a flat capsule laid over the pass in the draw list
(`paint_falls`), its colour 3 times its liquid's absorbance (`data/drops.json` `fall_absorbance_times`), at most 0.8
opaque, its leading half laid twice (a step in colour down its length), a clear liquid's a dark rim (rgba 20, 32, 48,
80) about a white middle. That rim is the outline the user saw. So in the frame a drop let go, its colour, its edge and
its shape changed at once. And the plume did not take over from the drop: it came in from nothing over `ARRIVE_S`
(0.3 s, a smoothstep), so in the frame the drop landed it vanished, and for some frames nothing was there.

**Why Stage 174's drop was "not seen".** Stage 1087 laid its mask because a falling drop drawn as a body was not
seen. This stage found why (§3: the scene had the body where the screen placed it, and the truth drew it down to a
fixed row and no further): the pass meets one thing of a layer on a pixel's line, the first the line meets (GAME_SPEC
§12.3, "Nothing meets another thing of its own layer"). The burette's drop was of its vessel's layer, the bench's, as
the beaker it falls into is; over the beaker's rectangle the beaker's wall is met first, and the drop not at all. It
vanished at the top of the beaker's rectangle, some 30 px over the surface at the bench's zoom.

**The plume's top at the level.** The falling drop already ended on the stirred surface (`lands_at` took the vortex on
the vessel's axis). But the plume's grid was laid from the liquid's level down (`head[4] = drawn(l.liquid_level)`): over
a stirred liquid its first frames stood a vortex's height over where the drop went in, in the liquid round the cone.
And the plume was placed on the vessel's axis, whatever column the drop fell down.

**Seen a lab step on.** The lab lets a drop go within its step, so the first frame that drew it falling found it up to
1.4 frames on: 3 to 9 px lower and smeared by as much, at once (§3, the first runs after the body).

**A lone drop drew no plume.** Stage 716 took a landing for drops' by whether its tap still dripped as it landed
(`lab_pouring.cpp`, `landed_drops = drips_m3_s > 0`). One drop with its tap shut behind it, as a person who wants one
drop does, landed as no drop's, and the screen noted no plume (the user's rule: the landing plume draws for every drop).

**Stray pixels in the falling drop** (the coordinator, at the first evidence: dark, purple, brown and cyan pixels along
its edge and inside it). Two causes, measured (the test of §4, phase 4, at every frame of the fall):
- The strips were read by the reference's exact tracer (`optics_area_truth`), one ray a band at the pixel's middle.
  Through a drop one ray turns with its wavelength (at one pixel 0.39, 0.12, 0.05 of the room's light at 450, 550,
  650 nm) and with a quarter pixel's move (0.15 against 0.67): 112 stray pixels over the still drop's fall, 225 over
  the stirred one's (run 51668550333). The screen does not show these: they are the reference's sampling.
- The screen's own pass (`optics_pixel`): 1, 3, 2, 2 a frame still and 8, 7, 2, 3 stirred (none hanging; run
  51675483070), short dark runs of 1 to 4 px across the drop's axis. Drawn long by what it fell in the frame, the drop
  bent as a rod of that length, a strong upright cylinder lens: what lay behind it (the meniscus line, the graduations,
  the beaker's rim) came through shrunk into fragments a pixel reads at one point. Not the layer's edge, a normal, or
  the ray limits.

**Its fading.** It already fades by the stir's blend time (`plume_kept`: the shorter of Stage 697's stirred time and
the landing's own); §3 measures that it does.

## 2. Fixes

- **One body.** The falling drop is the body that hung, of the pass as it was (`ui_compose.cpp`, the tip's and the lip's
  drops): its own liquid (what left, `Aloft::made`), its own volume, its colour its liquid's absorbance through its own
  thickness. It is drawn long along its way by what it fell in the frame's lab time (Stage 1087's smear, kept so that a
  drop on screen for a few frames is seen): an ellipsoid as wide as the drop, from where it was then to where it is. As
  it lets go it has not yet moved, so it is the ball that hung; it lengthens as it speeds up. Nothing is laid over the
  pass: `paint_falls` is gone, and with it the rim and the 3 times. `Ui::falling_drops` still notes where each drop is
  (and its colour at its own absorbance), for the tests.
- **Seen to the surface.** The falling drop is a layer nearer the eye than its vessel, as a held vessel's stream is
  (`fall_layer`): so the pass meets it before the vessel it falls into, and sees that vessel through it. Under the rim
  it is drawn in front of the vessel's front wall, not bent by it (§20 `falling_drop`; seen straight on, a shift under
  a pixel).
- **From rest where it hung.** The screen keeps the age at which it first drew each drop falling (`fall_first`, by its
  vessel and the lab's second it left) and draws its fall from rest there, its age running faster by what it was then
  so that it lands when the lab lands it (`falls_s`): at the first frame it is the ball that hung, in its place.
- **A drop's landing by its arrival.** The lab counts what lands in each step by how it left (`Air::landed_drops_m3`,
  `landed_else_m3`, from each `Aloft::drop`), and a landing is drops' when all of it left as drops, whatever the tap does
  after; for the screen alone (derived, not saved or digested).
- **It bends by its share of the frame.** A place the streak crosses has the ball over it for 2r of the streak's
  length and is seen straight the rest of the frame; the drop bends by that share (`OpticsBody::bends`, its liquid's
  index drawn 1 + (n - 1) 2r / its length, in the scene's rows, so the pass and the reference read the same). Hanging,
  it is the ball and bends wholly. Its colour (its absorbance through its thickness) is unchanged. The time average
  itself (a blend of the ball's image and the place seen straight) needs a second, unbent path through what is behind
  the drop in the pass: not built here (§7).
- **Why no darkening.** The 3 times was for a drop on screen for a few frames. At its own absorbance a 1 M copper
  sulfate drop of 4.6 mm lets through some ... of red; a 0.2 M one ... (§3). Both are seen. A dilute or a clear drop is
  seen by what it bends, as a real one is.
- **The plume holds the drop.** `plume_kept` draws a plume whole from its landing: its run's first frame is the drop
  just under the surface (the solver starts it there, its top 0.05 of its radius down), at its liquid's own colour
  (band 1 of `PLUME_SHARES`) through its thickness. So the frame the drop is gone from the air, it is there under the
  surface.
- **The stirred surface.** `lands_at` takes the screen's column the drop falls down and gives the surface where that
  upright crosses the vortex's cone (`vortex_dip`: the cone's height less its slope out to the column; on the axis, the
  cone's tip). The plume's grid begins there (`ItemView::Plume::top_cm`, the scene's head row `drawn(level - top_cm)`;
  the stirred surface's own level, which a vortex raises at the glass, less the cone), its run's floor still the
  vessel's floor (what spreads on the floor is drawn on it; a first try that kept the drop's own size under the cone put
  the run's floor under the vessel's, and the plume lab's flask, stirred, showed nothing). A tip's plume is placed on
  the tip's own column as the screen draws the tip now, the vessel's axis for a lip's.

## 3. Measured

`native/tests/game/test_drop_body.cpp`, frames of 1/60 s; what is seen read by the truth's own pixel, with what the
draw list lays over the pass laid over it as the screen does. The drop is found down the tip's column as rows darker
than the same picture before the tap was opened (each row the median of the column and the two beside it: the truth
has lone specks, a caustic's, at a lens's edge); its colour is the median over its rows of what each channel lets
through, its width across its middle row.

Colour step: the largest change of a channel's transmittance; sizes in px at the test's zoom (4 times).

| hand-over | 0.2 M, still: before | after | 1 M, stirred: before | after |
|---|---|---|---|---|
| tip to air: colour step | 0.28 (darkness 0.14 to 0.42) | 0.007 | 0.28 (0.57 to 0.85) | 0.021 |
| tip to air: tall, wide | 14 to 17, 10 to 22 | 10 to 10, 14 to 13 | 14 to 17, 14 to 27 | 14 to 14, 14 to 14 |
| tip to air: moved | (a step of the lab on) | 0.06 | | 0.09 |
| air to plume: colour step | 0.38 (no plume) | 0.010 | 0.28 (no plume) | 0.096 |
| air to plume: the plume's first frame, tall and wide | (none) | 9, 11 | (none) | 12, 17 |
| the drop's foot against the surface it meets | | its last frame's foot 31 px over it, a frame's fall (30.5 px) | past the window | 62 px over the cone, a frame's fall (78 px); nothing drawn over it |
| the stirred plume: summed absorbance down the column, at 1.5 blend times (5.7 s) | | | | 0.023 of its most, 3.22 (0.05^1.5 is 0.011) |

Before: run 51599453846 (the unfixed code, 3bbb48cab). After: run 51650771716 (e36a5380), the three tests passing;
the branch's gate on 654987dae (run 51651012277) passing, the drop body tests among it.

The stirred plume's first frame was 4 px tall at first (a colour step 0.16): its run was the one solved for the still
depth (16 radii), squeezed into the 1.2 cm under the cone. Its run is now the one for the depth under the surface met
(8 radii), so it is near the drop's own size.

The digests: with and without the lab's landing change, the records made on the runners of titration,
titration_curve, redox_titration and glassware are the same byte for byte (runs 15dffe2c7, cde4f524d).

## 4. Tests

| phase | test | state |
|---|---|---|
| 1 | `drop as one body, person-paced: a copper sulfate drop into still water keeps its colour, size and place from the tip through the air into its plume (Stage 1190)` | built |
| 2 | `drop as one body, person-paced: over stirred water the drop meets the stir's cone where it is, and its plume begins there and fades by the stir's blend time (Stage 1190)` | built |
| 3 | `drop as one body, person-paced: one copper sulfate drop, its tap shut as it lets go, lands as a drop and its plume is drawn (Stage 1190)` | built |

| 4 | `drop as one body, person-paced: a falling copper sulfate drop has no stray pixels inside it, still or stirred, at any frame of its fall (Stage 1190)` | built |

Phase 4's limit, set before any was read: no pixel whose 3 x 3 lies inside the drop's drawn ellipse (shrunk by 1.5 px)
differs from the median of its eight neighbours by more than 0.2 in any channel (sRGB), read as the screen's own pass
shows it.

Expectations the behaviour changed:

- Stage 174's `stream: a dripping burette's drop hangs at its tip ...` held the falling drop at g t^2 / 2 under the tip by
  the lab's age. It now holds it at the same law from the frame that first drew it, its age caught up by its landing
  (the drop drawn from rest there, §2); its limit (1.5 px) unchanged.
- Stage 174's same test and `a lip's ...` (`test_stream.cpp`) held that a drop in the air is no body of the pass; it now
  is one exactly while the screen places it.
- Stage 1087's `test_falling_drop.cpp` read the mask; it now reads the drop's body and that nothing is laid over the
  pass.

## 5. Evidence

`~/Library/Caches/chem-game-v2/evidence/stage-1190/` (not committed): `before_still.png`, `before_stirred.png` (the
unfixed code), `after_still.png`, `after_stirred.png`, `after_shut.png` (a frame each, 1/60 s, from the last hanging
frame through the fall to the plume), `after_wide_*.png` (the whole vessel, 6 and 60 frames after landing), the
numbers in `before.txt` and `after.txt`. The after strips are read as the screen's own pass shows them (`DROP_SHOTS_PASS`,
run 51685899030); the reference tracer's, with its sampling's specks, are kept in `reference_tracer/`.

Before: the drop let go as a two-tone capsule, twice as dark and some 10 px wider at once, with a dark rim; it was gone
at the beaker's rim; after it, nothing. After: hanging, falling and plume are one colour; the drop lengthens as it
speeds up (its smear over the frame) and is seen to the surface; it goes on under the surface as a soft blob that sinks
and spreads (still) or, stirred, begins at the cone's foot and is gone by the stir's blend time.

Judgement, plainly: the sudden shift in colour, shape and size and the outline are gone; the user would no longer see
those. The user would likely still call the landing flat: no splash, no crater, no ring forming, and the plume is a
soft featureless blob; the long smear of the last frames reads as a needle. On the screen's pass the coloured specks
are gone: one small dark dot is left in one or two early frames where the drop crosses the beaker's rim (known wrong,
below). Those are §6.3's order.

## 6. The realism design (for the inbox; not built)

No picture was downloaded; each source is described as read. "Full": its text (and, where said, its figures) read;
"captions": its text and captions, not its plates; "summary": a search's summary or a citing page only.

### 6.1 What real drops look like

- **Leaving a tip.** Shi, Brenner and Nagel 1994, "A cascade of structure in a drop falling from a faucet", Science
  265:219, doi:10.1126/science.265.5169.219 (full, with figures, from a course's copy). Fig. 1: five liquids, water
  to glycerol, at a 1.5 mm nozzle just before they break, lit from behind by a flash of some 5 us. Water's drop is
  round under a short conical neck; a viscous liquid draws a long thread; the neck leaves a satellite drop. Lit from
  behind, each drop is a dark silhouette with a bright window in its middle: a clear ball's own lensing (the light at
  its edge turned away from the eye).
- **Falling.** Worthington 1908, "A Study of Splashes" (Project Gutenberg 39831; captions): a drop let go oscillates
  between long and flat as it falls, so its shape as it lands varies.
- **Into water from a few centimetres: the closest match.** Worthington 1895, "The Splash of a Drop" (Project
  Gutenberg 27125; text and captions, drawings made by flash): Series II, a 5.1 mm drop of milky water falling some
  8 cm, drawn at 0, 9.7, 39, 98, 110 and 167 ms. The drop flattens into a hollow with a beaded rim; the rim closes over
  it; a nearly upright column rises out of it and breaks into drops; a second hollow forms; then a ring with a milky core
  shoots down. Ring size, speed and lifetime are not given in the text.
- **The crater's time.** Wilkens, Auerbach and van Heijst, arXiv 1305.0403 (full): a 3 mm drop from 9.7 cm (We 82)
  opens a crater widest near 8 ms. (Its pool is 1.1 mm deep, so its rings are no guide.)
- **The coloured ring.** Peck and Sigurdson 1994, Phys. Fluids 6:564, and 1995, Exp. Fluids 18:351,
  doi:10.1007/BF00211391 (summary): 2.6 mm dyed drops into clear water at We 17 to 25, multiple exposures of the first
  70 ms; the ring trails a filament (a "stalk") and sheds three to five loops. Thomson and Newall 1885, Proc. R. Soc.
  Lond. 39:417, doi:10.1098/rspl.1885.0034 (summary, of a Nature report): an ink drop from a moderate height makes a
  descending ring that grows uneven and splits into smaller rings, which split again. A classroom kit hosted by CMU
  (https://www.cmu.edu/cnast/pdfs/13_09_20-vortex-lab_updated.pdf, full; no photographs): rings form best when the drop
  just touches the water; above about 8 cm the ring is slower and spread; it cascades into smaller rings up to four
  times.

### 6.2 Ours beside them, after the fixes

Against Shi, Brenner and Nagel's Fig. 1: our hanging drop is round and refracts what is behind it, but is not a dark
silhouette with a bright window (lit from in front, not behind: the room's light). Against Worthington's Series II: at
9.7 ms a real drop has opened a hollow with a beaded rim and at 39 to 110 ms a column stands out of it; ours, in the
frame after it lands (17 ms), is a ball just under the surface, which flattens as it sinks: no hollow, no column, no
rim. Against Peck and Sigurdson, and Thomson and Newall: a real ring forms in the first 70 ms, trails a stalk, and
splits; ours sinks as one blob that widens, with no stalk and no splitting. The colour holds as a real one does: a
drop's absorbance through its own thickness, diluting as it spreads.

### 6.3 What is missing, and the order

| what | seen by a person at 60 Hz? | cost | order |
|---|---|---|---|
| The entry crater, its rim and the column (Worthington jet): 20 to 170 ms at our heights | yes: 1 to 10 frames, at the very hand-over the user judged | Stage 1186's splash (built separately): a plume-sized read of an (r, z, age) table and a shift of what lies behind (TDD 1087 §4) | 1 |
| The ring's stalk and its splitting into smaller rings (Peck and Sigurdson; Thomson and Newall) | yes: what is watched for seconds after the landing | the solver is about its axis, so a split is three-dimensional: either a seeded azimuthal wobble in the play (cheap, declared) or a 3D solve (costly); a stalk is in the axisymmetric solve already if its resolution holds it | 2 |
| A highlight on a clear drop and its lensing of what is behind | partly: the pass now bends what is behind the drop (it is its body), and mirrors the room where the pass does for any liquid surface | none more if the pass's Fresnel holds for a small body; else a highlight term for bodies of the air | 3 (check first) |
| Shape oscillation while falling | barely: a 4.6 mm water drop's first mode (omega^2 = 8 sigma / (rho R^3), derived) rings at some 35 Hz, 1.7 frames a period, so at 60 Hz it is sampled under twice a period (a wobble aliased to some 25 Hz); its decay, R^2 / (5 nu), some 1 s, outlasts the fall | small: the ellipsoid's axis ratio by a phase from its leaving, averaged over the frame's exposure (which the smear already is) | 4 |
| The neck and the satellite drop at leaving | no: under a millisecond | small | not built |

Recommended: the splash first (it is what turns "a ball goes in" into a splash at the very frames the user judged),
then the ring's splitting, then a check of the clear drop's highlight, the oscillation last and small; not the neck,
which a person at 60 Hz does not see.

## 7. Not done

- **Carried round.** The plume is solved about its own axis and drawn so: over a stirred liquid it begins at the cone
  and fades by the stir's blend time, but it is not swept round with the swirl. A swirl's carry is the ring's
  splitting's kind of three-dimensional work (§6.3, 2).
- **A streak's view as the time average** (the backlog, its own stage): a place the streak crosses shows the ball's
  image for 2r / L of the frame and what is behind it straight the rest, a blend of the view alone, its absorbance
  kept (blended through the body's own cover, the streak would fade to 2r / L of its colour and jump at its landing),
  in the pass and the reference alike: a second, unbent path through what is behind the drop, the O-checks and
  screenshots again. This stage's weaker lens stands for it (§20 `falling_drop`) and leaves the known wrong above.
- **The splash** at the hand-over is Stage 1186's, built apart (§6.3, 1).
- **The truth's specks.** The truth has lone bright pixels (a caustic's) at a lens's edge, the drop's among them; the
  tests read medians past them, and the screen's pass is not changed for them here.
- **No SM1 walk row** was added: the hand-overs are held by this stage's person-paced tests, frame by frame.

## Known wrong, awaiting the user

| what | measured | limit | why it stands |
|---|---|---|---|
| Stray pixels inside the falling drop (phase 4's test, a WARN) | still: 2 pixels, the most 0.27; stirred: 2, the most 0.34 (run 51679245414); four pixels in all, on the drop's axis where its first frames cross the beaker's rim | 0.2, as set before any was read | the drop drawn long bends by its share of the frame (a weaker lens), not as the time average of its ball's view: the nearly round early drop (2r / L 0.47, 0.57) still shows the rim's edge as a 2-pixel fragment. Before: 10 and 20 on the pass, 112 and 225 on the reference. The blend of the view alone, its absorbance kept, along a second unbent path, is its own stage (§7) |

## 8. Phases

| Phase | What | State |
|---|---|---|
| 1190.1 | Tests failing on the unfixed code | done |
| 1190.2 | The fixes | done |
| 1190.3 | Evidence, the realism design, the docs | done |
| 1190.4 | No stray pixels in the falling drop | done, four pixels known wrong (above) |
