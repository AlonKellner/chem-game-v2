# TDD 1623: SM1 rows on main: the balloon going onto the flask made smooth, a vessel made where another lay its own to every kept answer; the flames' Copper rows are the cable's

Session Torch. Main's smooth walk, run 52005635878 at a340e1cc1, found new and worse rows in two experiments, the
smooth-blame putting them on Stage 1293 (flames, the inbox's q1746) and Stage 1429 (fizz, q1747). GAME_SPEC §13
"A balloon's shape", §18 SM1; the user's rule: an SM1 row is made smooth, never recorded.

## What changed at once

Found from the walk's own artifacts (`walks-5`, `walks-7`), two walks of fizz and flames on the runners with their
pictures (`chem_tool smooth ID --shots`), and the same play walked here (SmoothScreen, SmoothWalk, SmoothMeasure{}).

**(A) flames, step 24 "Copper" (111.1 over 3 tiles, 14 frames) and step 25 (111.1 over 11 tiles, 5 frames): not this
stage's.** The tile at (1248, 960) is the copper sulfate beaker's, under the viewer's probe cable, which sags across
the bench from the viewer to the flame. The walk's picture shows the blue beaker behind the cable in the frame before
and in front of it in the frame after: taken up, it goes to the hand's layer at once. The body is named `body 52` / `body 54`
because the cable's role (`viewer/probe cable N`) is not among the walk's names for roles (`smooth.cpp`, `role_of`).
Barium, the other beaker under the cable, has the same rows at step 21 and 22 (74.1 over 2 tiles); Stage 1571
found the same rows by probing (its branch, `test_carry_layer.cpp`), and run 51923164213 had the step 25 one already
(111.4, body 54, x 1248). Its cause is the renderer's layers: Screen's depth-true pass, Stage 1616 (signed and
queued). The 11 tiles of step 25 are the flame's as copper enters it (`body 4`, `burner/flame`, 25.4), the same row as
every other salt's (Ba's 27.9 over 11 tiles), Stage 1575's salt dip from nought. Nothing is built for (A).

**(B) fizz, step 3 "It fizzes and fills" (75.3 over 30 tiles, 8 frames): Stage 1429's, two mechanisms in one row.**

1. *The balloon put on the flask* (75.3 over 2 tiles, the step's first frame, the lab's 0.017 s). In hand the balloon is
   its least shape on its own neck (5 mm): a 34.6 x 22.6 px box. Let go on the flask, the lab puts it on the mouth, and
   its neck was held at the mouth's outside radius at once (`balloon_mouth_cm`, 1.70 cm): its slack shape on the mouth,
   3.40 cm across and 0.32 cm high, drawn in the box it had as a ball (the scene's two frames: the body's rect the
   same, its scale 0.0425 to 0.0984 cm a pixel). The picture: a red ball in the flask's neck, then a hairline.
2. *The balloon as it fills* (14 to 18 over 16 to 30 tiles, at 67 to 87 s of the lab's clock). Between the two
   frames the balloon's drawn shape moved by its held quarter pixel (184.14 to 184.51 mL; its box 0.06 to 0.12 px; its
   wall 0.0110 to 0.0110 cm), nothing else of the scene but the stand's clamp following it by 0.04 px and the shape's
   block, yet the truth's picture of the whole balloon changed: a round, crisp balloon and a narrower one with a soft
   glow about its outline, in turn at each release. Two things were found:
   - The truth (`optics_reference.cpp`) took a vessel's traced shape from `trace::revolved_of`, kept by the vessel's
     place in memory alone. Stage 1429 makes a balloon's rubber afresh as it fills (`balloon::vessel`, which keeps 256
     and lets them go; the walk's replays make many), and a rubber made where an earlier one had lain was traced as that
     one. The screen's own scene builder already made a balloon's shape by what it is (1429); the truth did not.
   - With that alone mended, the same walk here (fizz from its first step to 72 s) still found the balloon at its
     hold's releases: 8 rows, 10.9 to 19.6 on the eye over 2 to 30 tiles, at 20 to 62 s, the truth's pictures a crisp
     balloon and one with a soft pink glow over and beyond its outline and another lower part. Its shell is under a
     pixel (wall 0.11 mm, 0.21 px at 23.5 px/cm; its top 0.45 px), so the first reading was the trace's hit-or-miss on
     a sub-pixel shell, and a chord rule (such a shell absorbing by its path length) was agreed with Screen and the
     inbox. **It was not the cause, and is not built.** The two pictures (one at 20.9 s, 200 x 200 px about the
     balloon) differ across whole rows of its lower part and its top (by 4 to 39 in a channel over some 100 px of a
     row), not in single pixels at its outline, and the same picture at a shape moved a twentieth of a pixel is not a
     whole lower part's change. Every other answer worked out of a vessel's shape and kept by its place in memory alone
     was the same fault as `revolved_of`'s: its wall's rings (`walls::rings_kept`), what lies in it and how it pours
     (`contents::`: its sections and rims, `below`, `full_tilt`, `lying`, the sediment's, the pour's tables), the lab's
     own shape of it (`Lab::Impl::shape_of`). Keyed by place and serial (below), the same walk to 72 s finds **no**
     balloon row (4349 frames). So whether the game's pass also samples the shell hit-or-miss was not asked: no row
     is left for a chord rule to mend.

## What is built

1. **A balloon's neck is rolled onto a mouth and off it over 0.3 s** (`Ui::Impl::necks`, `necks_follow`, `NECK_S`;
   `ui_compose.cpp`, `ui_geometry.cpp`): the radius it is drawn at goes from where it was to the one it is held at by
   smoothstep over the screen's clock, as a screw cap is put on (Stage 644); its box follows, being its shape's.
   First seen, it is as it is (a bench opened with a balloon on). While it rolls the hand is at work (`unfolding()`),
   so the walk's screens are never placed in the middle of it. The lab's is on or off at once.
2. **A vessel made where another lay is its own to every answer kept of its shape** (`glass::Vessel::Serial`,
   `glass::Known`): a vessel made or copied is numbered anew (a process-wide count; the glassware table's, made once,
   keep theirs), and every answer worked out of a vessel's shape and kept by its place in memory (`trace::revolved_of`,
   `walls::rings_kept`, `contents::`'s nine, `Lab::Impl::shape_of`, the pour's `Held`) is kept by its place and its
   serial. General: any vessel made while the screen runs (a balloon's rubber; glassware.cpp's `trial` copies in a
   loop). The answers asked of the outline itself (`widest`, the level search) were already kept by what they read.
   Its size in `glassgen.cpp` (648 to 656, 664 to 672 bytes): the serial is not written.

## Tests (`test_sm1_fizz.cpp`; every limit written before the number was read)

| test | main's code | this stage |
| --- | --- | --- |
| the balloon put on the flask at a person's pace: walked from step 2, the hand at rest, to step 3's 0.5 s (the walk's measure); no balloon body changed at once | 1 (75.3 on the eye, 2 tiles, the lab's 0.017 s: the walk's row) | 0 |
| the fill at a person's pace to 90 s (some 185 mL at 67 to 71 s, the shape moving by a twentieth of a pixel), frame by frame: each frame's rubber put where the last lay (as the allocator may), its traced shape and its wall's rings held to its own | 145 of 188 frames another's | 0 |
| a vessel made where another lay (a 250 mL beaker, then a conical flask, in one place): `below` at two turns, `full_tilt`, its rings, its traced shape, held to the flask's own | another's | its own |

Walked here, not kept (some 3 minutes each): the fizz from its first step to 72 s on main's code found the balloon at
67.9, 68.5, 69.8 and 70.4 s (14.2 to 41.9 over 7 to 25 tiles) in one run and none before 69 s in another (where the
allocator puts things); with the neck's roll and `revolved_of` alone, 8 rows at 20 to 62 s (10.9 to 19.6 over 2 to 30
tiles); with this stage, none of the balloon (one row at the walk's first frame, the lab's 0 s, body 27: the walk
started from step 1 before its first hand, not the balloon's).

## What is left

- (A) to Screen's Stage 1616; once it is on main, the flames walk is checked against it (Torch).
- (B) 2 is held to main's next walk (fizz step 3); a sub-pixel shell's chord rule is built only if a row is left that
  is the trace's own.
- The walk names a body by its item alone; the cable's role is not among `role_of`'s, so the row says `body 52`.

## Records

The screen alone changes; the lab's digests do not move. The fizz smooth record (bench/smooth/fizz.json) is not made
again: the rows were never recorded, and main's next walk holds it.
