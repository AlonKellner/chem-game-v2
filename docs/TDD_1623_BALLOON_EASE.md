# TDD 1623: SM1 rows on main: the balloon going onto the flask made smooth, the truth's kept shapes mended; the flames' Copper rows are the cable's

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
     one. The screen's own scene builder already made a balloon's shape by what it is (1429); the truth did not. Fixed.
   - **Not fixed: the rows stand without it.** With the kept shape mended, the same walk here (fizz from its first step
     to 72 s) still finds the balloon at its hold's releases: 8 rows, 10.9 to 19.6 on the eye over 2 to 30 tiles, at 20
     to 62 s. At one (20.9 s) the two scenes differ only as above, and the truth's pictures are a crisp balloon and
     one with a soft pink glow over and beyond its outline. So the truth's trace of the thin shell (0.11 mm) answers a
     shape moved by a twentieth of a pixel with another picture of the whole balloon. Where in the trace is not found;
     it is the renderer's (the balloon's optics, Stage 1429's, traced as glass), and is left to Torch to place.

## What is built

1. **A balloon's neck is rolled onto a mouth and off it over 0.3 s** (`Ui::Impl::necks`, `necks_follow`, `NECK_S`;
   `ui_compose.cpp`, `ui_geometry.cpp`): the radius it is drawn at goes from where it was to the one it is held at by
   smoothstep over the screen's clock, as a screw cap is put on (Stage 644); its box follows, being its shape's.
   First seen, it is as it is (a bench opened with a balloon on). While it rolls the hand is at work (`unfolding()`),
   so the walk's screens are never placed in the middle of it. The lab's is on or off at once.
2. **The truth keeps a vessel's traced shape by its shape** (`trace::revolved_of`): each kept shape with the pieces it
   was made of, made again where the vessel at that place in memory is not made of them. General: any vessel made
   while the screen runs; the glassware's table, made once, is kept as before.

## Tests (`test_sm1_fizz.cpp`; every limit written before the number was read)

| test | main's code | this stage |
| --- | --- | --- |
| the balloon put on the flask at a person's pace: walked from step 2, the hand at rest, to step 3's 0.5 s (the walk's measure); no balloon body changed at once | 1 (75.3 on the eye, 2 tiles, the lab's 0.017 s: the walk's row) | 0 |
| the fill at a person's pace to 90 s, frame by frame: each frame's rubber put where the last lay, taken as the truth takes it, held to its own shape | 145 of 188 frames traced as another shape | 0 |

Walked here, not kept (some 3 minutes each): the fizz from its first step to 72 s on main's code found the balloon at
67.9, 68.5, 69.8 and 70.4 s (14.2 to 41.9 over 7 to 25 tiles) in one run and none before 69 s in another (where the
allocator puts things); with this stage, 8 rows at 20 to 62 s (10.9 to 19.6 over 2 to 30 tiles), and none at the
balloon's going on.

## What is left

- (A) to Screen's Stage 1616; once it is on main, the flames walk is checked against it (Torch).
- (B) 2: the truth's picture of the balloon at its hold's releases (above). Next to test: the trace through the shell
  at a shape moved by a twentieth of a pixel, pixel by pixel, the rays' surfaces met in each.
- The walk names a body by its item alone; the cable's role is not among `role_of`'s, so the row says `body 52`.

## Records

The screen alone changes; the lab's digests do not move. The fizz smooth record (bench/smooth/fizz.json) is not made
again: the rows were never recorded, and main's next walk holds it.
