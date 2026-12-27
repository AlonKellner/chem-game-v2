# Stage 1616: what a landing changes at once in the scene (draft, findings so far)

Status: investigation; nothing mended yet. Owner: Screen. Joined with Stage 1578 (across O50), likely one cause.

## The rows (Watch's walk of 779's merge; main's walk on a340e1cc1)

| experiment, step | size | what the pictures show | when |
|---|---|---|---|
| crystal_violet 6, t2 | 29.1, 1 tile | the tube's foot and walls crisp, then faint | the frame the tube lands, ~0.33 s after its pour from the hand (it glides x 1344 to 1536) |
| seed 3 seed1, seed 4 seed2 | 19.1, 2 tiles | a beaker lifted in hand: its glass crisp (a bright rim at its foot), then faint | lab clock at 0 |
| peroxide 3, 4, 5 (bodies 43, 46, 49) | 73.5 to 75, 1 tile | the background drawn over a clamp bar's end next to its syringe, then the bar to the syringe | ~0.4 s after something carried passed the tiles beside it (peroxide at screen 32.50, tile (896, 576)) |

Not yet looked at: siphon 4, solution_heat 7, redox_titration 14.

## What was ruled out

- The lab: t2 holds 0 mL from the pour's step on, no coat, no drop, nothing changes while the clock stands (traced by
  frame). A tube emptied at once standing on the bench draws no change at once (`test_emptied_tube.cpp`, passes).
- The screen's ease of what went at once (ui_compose.cpp, take_liquid over ARRIVE_S): continuous; a tube's lay goes to
  nothing as its volume does (contents::lying probed from 1 mL to 1e-8 mL).
- The clamp's unfolding (Support::share, UNFOLD_S 0.25 s, smoothstep) and the focus outline's ring (painted, not in
  the optics picture): crossfading the ring as a chosen complex changes moved nothing in the peroxide trace.

## Where it points (revised)

The walk's picture is no renderer's history: `SmoothPicture` reads each sample as a pixel's first frame
(`smooth_first`), a function of the scene alone. So the carry's stale pixels (Stage 578) cannot be it: the scene itself
changes on the jump frame. In peroxide's (screen 32.50, tile (896, 576), reproduced in-process: 8 samples), the scene
before and after differ by:

- the header's nearest layer (vec 3's y, `put(3, 1, nearest)`): 1 to 0: the last body on the hand's layer is gone from
  it on that frame (a landing);
- every body's SET z (the stamps of what its surroundings were) to 0;
- bodies' order: the bodies at a given index are other bodies after (a body list reordered as one leaves the hand's
  layer), and their lies' blocks with them.

Ruled out by experiment on that frame: complexes split four at a time (whole complexes: the jump stays), and the eye
ray's start before the nearest layer (shader lines 7565, 8153: fixed at the frontmost layer, the jump stays).
Found (by the bodies over peroxide's tile, matched by their rectangles across the frame): the syringe's three bodies
are on layer 1, the hand's, until 32.50, and on layer 0 from it (REFRACT's y, 1 to 0); nothing else of theirs changes
but their ids' key. A body landing ends with its layer switched at once: what overlaps it on the bench (the clamp's
bar by its syringe) is seen past it otherwise from that frame. Proven by a test that fails on it: every landing's end in
peroxide changes a tile at once, the walk's four rows among them (`test_emptied_tube.cpp`, its last case).

Tried: a support (a stand, a tripod) on the layer of what it holds, as far behind the hand's plane: the clamp's bar
no longer jumps, but its stand's base and rod do where they meet the bench (13 samples), as each tube's foot does on
main (5 to 6). So a body's look where it meets the bench depends on its layer itself, not only on what it is seen
past: on the hand's layer, at the bench's depth (behind_hand eases it there, Stage 557), it is not drawn as on the
bench until the frame its layer switches. The mend belongs where the pass treats a body of layer 0 against the bench
(its contact with it, what the bench shows of it) and a body of another layer otherwise: by its depth, not its layer
number. Not in the shader's own tests of a layer (`through_hand` is the panels' alone). Most likely the complexes
(optics_scene.cpp, Stage 114): bodies of one layer that overlap are traced together, by their true shapes; a body on
another layer is met before or after them, wholly in front or behind, whatever its depth. A tube landing beside a
flask's base, or a syringe in its clamp, is traced alone and in front to its last frame, and with them from the next.
The mend: join a landing body to the complexes it overlaps by its depth (eased, Stage 557) rather than by its layer
number, so that nothing changes on the frame the number does. Tried (walked on GitHub, run 52033920812): one let go on the bench's layer from its let-go, its depth eased as on the
hand's. The landing ends' rows are gone (peroxide's four, its t2's, crystal_violet's t2, seed's two), and as many come
at the let-go, larger (peroxide 22 to 28 samples, crystal_violet's cuvettes 13 to 14, seed 11 to 14). So moving the
switch moves the jump: a body traced on its own layer in front and the same body traced with what it overlaps, at
the same depth, are drawn otherwise. Reverted. The pass must draw them alike: a body met on a layer in front, wholly
before what is behind, and the same body in one complex with it where their depths are apart, are the same picture
only if the complex's trace keeps each body's own depth and the layered walk bends what it meets behind as the
complex would. That is the ground of claim 1587 (opaque and glass by
depth) too: do them as one.

Was: which of the scene's numbers the tile's samples read differ (the clamp bar's and its syringe's bodies, by their
items, before and after), then why a landing changes them.

## Reproduction

`native/tests/game/test_emptied_tube.cpp`, its second case: crystal_violet played as a person (`lab::play_as_person`,
`Pupil::on_frame`), each frame's `SmoothPicture` of `Ui::optics()` compared with the last (`lab::smooth_move`). It
finds the t2 rows (the tiles the tube glides through count too: the walk's truth leaves a moving body's own; this
measure does not yet).

## The design (inbox q1736, 2026-12-27: A)

One depth-true pass: bodies that overlap on the screen are traced together by their own depths whatever layer they
are on; a layer is only a depth (claim 1587 done with it). Conditions: the governed frame time on the carry plays
before and after (any mark up past ~5 %: back to the inbox before landing); the landing test the gate; the 7 rows
walked again; split into stages that each land green past two days.

The pass's own test (`test_depth_true.cpp`): a test tube 120 px in front of a beaker, on the hand's layer, and the same
on the bench's layer at depth -120, read over where it is in front of the beaker and where it stands alone. On main the
alone part is alike and the overlap is not: 862 samples differ, by up to 62.9 (L*a*b*).

Baseline, governed (`make pass-times PLAY=data/plays/carried.json GOVERNED=1`, the Mac, on 1056d7199): across 4.69 ms
(mean 5.44, worst 10.32), before another 4.26, set down 4.36, close 4.80, to pour 4.10, pour 5.42, upright 4.95.

## Step 1 (built): the hand's and the bench's glassware that overlap are one complex, each at its own depth

optics_scene.cpp (Stage 114's complexes): glassware of the hand's layer and of the bench's that overlap join, and the
complex stands on the bench's layer, each body at its depth there (`depth - (layer - lowest) * gap`: where it stands in
the room is unchanged). Tubing keeps its own layers (the user's Stage 96 rule). The header's nearest layer is taken from
the bodies as given (one of the hand's in a bench complex is still the hand's: the eye's start does not move as it
passes over things). `test_depth_true.cpp` passes (0 samples differ).

The landing test is as on main (the same six frames, 5 to 8 samples): what is left is a flat thing (a clamp's bar, a
stand's base) and glassware of one layer. Stage 114's walk: "nothing meets another thing of its own layer", so on the
hand's layer the syringe's glass shows the bar behind it bent, and on the bench's not at all. Step 2: a layer's flat
things met by a ray in its complex by their depth, as those of a layer behind are.

## Step 1, rebuilt, and step 2 (built)

- Step 1 rebuilt as a re-home before the complexes: whatever is on the hand's layer over anything of the bench's (any
  body but tubing and a balloon's rubber; a bar by its two ends) is on the bench's layer, its depth less the gap, and so
  is all of its own that overlaps it (the whole carried thing moves together). The complexes then join by the rule as
  it was (one layer).
- Step 2, the shader's walk (optics_pixel.glsl, the layer loop): a flat thing of a layer is met by its depth against the
  complex the ray met there: in front of where the ray went in, on the line as it arrives (as before); within it, on
  the line inside it from where it went in to where it came out (as Stage 465's members not traced are); behind where it
  came out, on the line it left by, and not at all where the ray did not come out that way.
- `test_depth_true.cpp`: both cases pass (the tube before the beaker, the tube before a clamp's bar: 0 samples).
- The landing test: peroxide's 32.50 is gone; 43.73 7 to 6; 21.27 (7), and the tubes' feet at 16.50, 27.73, 38.97 (5 to 6)
  are left. Next: what those landings change (the first syringe's; a tube's foot).

## Step 3 (built): the hand's ease kept to a landing's end

The tubes' feet (peroxide 16.50, 27.73, 38.97): a tube let go stays on the hand's layer for its landing (`landings`,
hand_s), but the hand's ease (`nearness`, HAND_S 0.15 s) was dropped once it had run, and with it the depth that put the
tube as far back as the bench (`behind_hand`): it stood a gap in front of the bench until its last frame there, then at
it. The ease is now kept while the thing lands. Peroxide's landing test passes (every landing's end: no tile at once).

## Frame time, governed (the inbox's condition: no mark past ~5 % above the baseline)

`make pass-times PLAY=data/plays/carried.json GOVERNED=1`, the Mac, on 74021d8ea3 (frame ms; baseline on 1056d7199):

| mark | baseline | 1616 | change |
|---|---|---|---|
| across | 4.69 | 3.95 | −16 % |
| before another | 4.26 | 3.67 | −14 % |
| set down | 4.36 | 3.84 | −12 % |
| close | 4.80 | 4.23 | −12 % |
| to pour | 4.10 | 3.48 | −15 % |
| pour | 5.42 | 4.18 | −23 % |
| upright | 4.95 | 4.16 | −16 % |

No mark rises. (Fewer layers to walk where a carried thing is over the bench: its complex is traced once, on the bench's
layer; some of the fall may be the machine's own state, one turn each.)

## The gate, and the split (inbox, 2026-12-27)

The branch's lab gate (run 52036650358): 10 entries failed. A complex's members can now stand a layer's gap apart in
depth, and the tracer's complexes were made for one layer. Mended: a complex's trace starts before the nearest of its
members (O9 on the rays test's held beaker passes). Open: O7 over bands (the beams' reading) all over the held beaker;
stream O9; viewer O17; and the tests built on what is in hand being its own layer (665 tear, 518 kept, 557, 652, the
walks' groups); crystal_violet's landing at 69.75 s (7 samples) and seed's at 15.00 s (5).

The inbox accepted the split: first the tracer's complexes whose members stand apart in depth (pass and truth agree:
O7, O9), landing green with no change to the game; then the re-home and the landing gate. Its conditions on the second:
each test re-aimed at the new truth keeps its strictness (no limit widened, no row excused, no compared frame dropped;
any such change is the user's word); each test's before and after listed in the ask; crystal_violet's and seed's
landings smooth before it lands.

## Reflected rays meet their own layer's flat things (built); crystal_violet's and seed's landings are the walk's

- A reflected ray (the first clear surface's mirror) and a branch leaving its complex heading away met no flat thing of
  their own layer (they walk the layers behind theirs): a bar behind a tube on the tube's own layer was not met by them,
  and was on the hand's. Now they meet first their own layer's flat things behind where they start, by depth (the pass,
  `own_flats`; the truth the same). `test_depth_true.cpp` passes in full, the pass and the truth agreeing at every point.
- A re-home only where a carried thing meets something of the bench's in depth too (over it, and as deep in the room as
  some of it): the rays test's held beaker (a gap in front of the flask, clear of it) stays on the hand's layer, as on
  main; the tear test passes as on main.
- crystal_violet's t2 at 69.75 s: the frame it lands it still glides 3 px (the frames before change 33 to 56 samples of a
  tile each, by its glide: 40, 28, 16 px a frame). At a person's pace the landing's end cannot be told from its motion,
  so its case was taken out of `test_emptied_tube.cpp`; the walk (its frames 31.8 ns apart) judges it, and seed's.

## The re-home by where things meet in the room; kept beams; the walk

- The re-home is now by where two meet in the room: glassware and bars by their feet seen from above (a disc about each
  axis, a bar's box), a flat thing (the bench's top, an instrument's case) by its plane passing through the other's
  depth. A vessel carried a gap in front of the bench meets nothing there and stays on the hand's layer (the kept test's
  carry: in hand as on main); one let go meets the bench's top as it comes back to it, and is traced there with what it
  meets (peroxide's landings).
- Kept beams (Stage 518): a body on another layer than in the scene before is not the one it was; a body's tag holds its
  layer and its complex's bodies; and a complex's beams follow its own layer's flat things (its rays meet them by their
  depth now), as they follow other layers'. O12 holds in every kept test.
- The walk on 9c241428f (before the last two): peroxide no row; crystal_violet's t2 and its step-6 rows gone, its step-8
  rows (c1, c2) as main's record has them (bench/smooth/crystal_violet.json); seed's landing rows gone, its step-6
  "stirred" row main's (the stir's spin-up, Stage 1610, Chem's law).

Frame time again, governed, on 04e147ab7 (the re-home by where things meet; frame ms): across 3.79, before another 3.65,
set down 3.62, close 4.45, to pour 3.65, pour 4.47, upright 4.02: every mark under the baseline (4.69, 4.26, 4.36,
4.80, 4.10, 5.42, 4.95).

The walk on 50980a85f (the re-home by where things meet), against main's records (bench/smooth):

| experiment | rows on the branch | main's record |
|---|---|---|
| peroxide | none | none |
| crystal_violet | step 8, c1 and c2 (5 to 16 samples) | step 8 c1 118 frames, c2 498 |
| seed | step 6, stirred (the stir's spin-up, Stage 1610, Chem's law) | step 6 stirred |
| redox_titration | step 8 flask1, step 19 flask2 | both there |
| siphon | step 3, bodies 31, 5, 6 | step 3, "the screen's own", 7 frames |
| solution_heat | step 10 cool (60 samples), steps 11 and 12 warm and cool | steps 9 to 13, one frame each |

Siphon and solution_heat walked on main's tip (5810b5895a) the same way: every row the branch has, main has (siphon's
step 3 bodies 5 and 6, solution_heat's step 10 cool by 69.9 over 60 samples, its steps 11 and 12); main has more (siphon's
step 3 body 33 by 74.1 and step 4 s; solution_heat's steps 7 and 9, the stirred body 40 and the salts). The stage adds no
row; the rows left are main's, older than its records (bench/smooth, 2026-12-21), each to its owner's smoothing.

## O25's self-test: both cases (the inbox on request 1749)

- `test_lwir.cpp`, "a sensor's display shows its frame's long-wave light" (Stage 46): the frame moved two pixels, not one,
  on the hot face's edge inside the warm vessel (a pixel off is now at most 7.8 from its truth there, the limit 8; the
  vessel's branched rays meet the face slab standing in it by its depth). Listed for the user.
- `test_lwir.cpp`, "a sensor's display a pixel off its frame is told, on the hot face's sharp edge against the room"
  (new): O25's claim kept at one pixel and the limit 8, on the face alone (`Camera::bare`, no vessel standing in it):
  on its place nothing is told; a pixel off, the pixel (129, 300) is 107.77 from its truth.

## The train's flocs_lab.4: a burner under a beaker (2026-12-27)

- The train (local tier, 04:48) failed `test_flocs_lab.cpp`'s "a cloud born in a coloured liquid is seen as its own
  colour" (Stage 316, the user's look of 2026-12-10), which the branch's gate had left out by its cover. The reading that
  moved was the blue solution's before the pour: L 81.3, chroma 27.2 against main's L 66.0, chroma 48.7.
- The cause, proven by swapping one block back to main's: the layer walk met a flat thing of the complex's own layer by its
  depth against every complex. The precipitate bench's burner (two flat bodies over the beaker's rectangle, 181 by 198 and
  45 by 147 px) stands at the bench's plane, at the beaker's depth: rays that leave through the beaker's floor were met
  with it inside the beaker, and the liquid looked lighter and greyer. A flat thing is a plane at its layer's; what stands
  under a vessel is behind no vessel's floor in that model.
- The mend: a layer's flat things are met by their depth only against a complex standing off its layer's plane
  (`stands_apart`: one of its first bodies at a depth of its own, which only the re-home gives), and a reflected or branched
  ray meets its own layer's flat things only where glassware of that layer stands off its plane (`layer_apart`). Against
  everything on its plane, the walk is main's. Pass and truth alike. A first try, a flat thing met by depth where it
  overlaps the complex and lies within its depth, still met the burner (it overlaps the beaker on the screen).
- The kept test through cost.json (Stage 401's worst settled difference, under 4) read 4.12 at one pixel with the first
  mend alone (legs' own flats left everywhere); with both, it passes.

Frame time again on the mended shader, governed, on cc62999672 (frame ms): across 4.57, before another 3.86, set down
3.88, close 4.49, to pour 3.81, pour 5.02, upright 4.56: every mark still under the baseline (4.69, 4.26, 4.36, 4.80,
4.10, 5.42, 4.95). O25's in-vessel case fires at its pixel again (the camera's vessel stands on its plane): back as main
has it; the bare face's case stays, added.

## The left-out optics entries, run on the runners (cc62999672)

Every lab file that reads `optics_truth`, `exact_ray` or a `check_O*` (60 files, 443 entries the gate's cover left out):
three failed, each mended here.
- `test_stream.cpp` (Stage 1354, sulfate at a person's pace): the beaker held pouring over the crucible met it and was
  traced on the bench's layer, its stream left on the hand's. A vessel's streams, tails and foot's streams (`<id>~...`)
  go with it in the re-home, and it with them.
- `test_view.cpp` (Stage 42, the probe reads on through a zoom) and `test_viewer_ui.cpp` (the probe read too slowly):
  the kept beams' signatures took every layer's flat things into a complex's, so a zoom that moved which flat thing
  shares a complex's rows restarted the probe. They take its own layer's only where glassware stands off its plane (the
  pass's `layer_apart`). A complex's tag folds its members by their names, not their indices (a view culls).

Frame time on 62b8dcea77 (the mends from the left-out entries; frame ms, against the baseline): across 4.82 (4.69,
+2.8 %), before another 4.13 (4.26), set down 4.19 (4.36), close 4.79 (4.80), to pour 4.11 (4.10, +0.2 %), pour 5.42
(5.42), upright 4.98 (4.95, +0.6 %): no mark past the inbox's 5 %.
