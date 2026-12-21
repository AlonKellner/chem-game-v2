# TDD 652: one layer in (Stage 652)

**In short:** a fix forward of Stages 646 and 647. Main's daily SM1 walk (Smooth, every land merge from f740a9f00 to
8e1ac1688) found rows those two stages brought: charles 3 and 6, ammine 9, lechatelier 8, and the vessels a hand holds
over another while the panel asks (fizz 2, hydrogen_volume 3, quota 16, density_column 5, vinegar 5, freezing_ideal 2,
freezing_point 3). Their asks had walked dumas alone. A vessel stood in another from the panel now goes down into it
on one layer with all its parts, in it once its foot is under the other's mouth; the rows that are a panel's command
moving contents at once (a tip, a fill to the mark), seen on the giver now that 647 holds it where it is, stand with
their owner.

The inbox's order (2026-12-21): find the cause on a few (ammine 9 and charles first), fix it, walk every experiment the
hand's path reaches before asking. No lab behaviour changes, no record of the lab does.

## 1. What was seen

### Charles 3 and 6: a plunger on the hand's layer

Both rows fall exactly `HAND_S` (0.15 s) after "stand it in" (step 3: the lab's 0.150 s; step 6: 64.404 s against
64.254 s), on an unnamed body ("body 2") about the syringe.

- "Stand it in" acts before `put_back()`, so as `lands()` takes the landing the syringe is "in" the beaker already, and
  Stage 646's `out_of` names that beaker: `let_into` is false and it has a landing (646: one set back in what it was
  lifted out of; 647: one held over the other, put in it, goes down into it from there).
- The scene puts a body standing in another on that one's layer (`within`, Stage 83: `optics_scene.cpp`, "a body standing
  in another is on that one's layer"): the syringe's glass was in the beaker from the first.
- Its parts (the plunger: its rod, its handle, its face) were laid with `lands_in_hand`, true for `HAND_S` of a landing:
  on the hand's layer, before the beaker's glass and its water, and then inside it at once. Before 646 nothing standing in
  a vessel had a landing, so this never arose.

Traced frame by frame (lab_tests, the scene's table): the syringe's glass on layer 0 throughout its way down; its four
parts on layer 1 until the ninth frame, then on 0, 241 values of the table changing in that frame. The walk's picture
(`charles_02`): the plunger opaque in front of the water, then seen through it.

### The tip rows: a tip seen where it is

A tip (`panel:tip:...`) moves its solid at once: the lab's command, with no stream as a pour has. The family stands on
main on the side that takes it (fizz 1 flask 36.3, hydrogen_volume 2 jar 138.2, quota 4 jar 20.6). Before 647 the
vessel tipped was drawn off in the screen's corner while the panel asked (its pointer the panel's pixels laid out as the
room's), and its emptying was not seen in the room; 647 holds it over the other's mouth, where it is.

- **fizz 2, jar 34.8 (13 tiles)**: the picture (`fizz_01`, 4.067 s, the lab's 0 s): the jar held over the flask with its
  heap of malachite, and the same jar empty in the next frame. Step 1's tip; step 2 begins as its check passes.
- **hydrogen_volume 3, jar 10.7 (3 tiles)**: the picture (`hydrogen_volume_01`, 10.367 s, the lab's 0 s): the jar
  held over the flask with its magnesium, and empty in the next frame. Step 2's tip.
- **vinegar 5, water 6.7 (2 tiles)**: the picture (`vinegar_01`, 45.767 s): the wash bottle held over the volumetric
  flask's mouth, its level lower in the next frame. Step 4's "fill to the mark" (`panel:mark`, the lab's `fill`): the same
  kind, a panel's command moving contents at once, here a liquid. Main's row of it, "4 To the mark, water 141.5", stands.
- **density_column 5, cylinder 48.1 (3 tiles)**: the picture (`density_column_02`, 12.9 s): the cylinder with its
  layers, and a layer more on top at once, the gentle pour's liquid arriving (the family of a liquid arriving at once,
  Dense's stirred-blend stage's, not a tip). Main's rows of that step, "salt_10 13.7" and "salt_20 58.4", are gone from
  the walk: the same arrival, seen on the cylinder now that the bottle is held over it.
- **quota 16, dish 63.2 (3 tiles)**: the picture (`quota_06`, 109.4 s), in a frame of 0 ns (a click, no time passing):
  the dish under the funnel without its crystals, then with them. Step 15's tip from the funnel, held over the dish since
  647; step 16 begins as its check passes. Main's rows of that tip, "15 Into the dish, funnel 141.8" and "16 Hand them in,
  funnel 65.0", are gone from the walk: the same tip, seen on the dish now that the funnel is over it, not before it.
- **freezing_point 3, salt ~15**: the picture (`freezing_point_01`, 10.367 s): the salt jar held over the bath with its
  heap, and in the next frame empty, the salt in the bath. Step 2's tip. **freezing_ideal 2** (both labs) is the same
  gesture on the same bench's salt jar and its row the same size; not pictured apart.
- **extraction 38 and 46, pipette 11.0 and 16.0 (2 tiles each)**: the pictures (`extraction_24`, 321.5 s; `extraction_34`,
  462.7 s), each in a frame of 31.8 ns (a click): the pipette standing in the beaker, empty, then full of its solution
  with the beaker's level lower. The pipette does not move; its liquid comes at once, as vinegar's "to the mark" does.
  Main's row of it, "39 Until it is empty, pipette 7.5", is gone from the walk: the same filling, now counted at the
  press that starts it.

The pictures of the family are in the stage's evidence (`build/s652/`: `fizz2_tip`, `hydrogen_volume3_tip`,
`vinegar5_mark`, `density_column5_arrival`, `quota16_tip`, `freezing_point3_tip`, `extraction38_pipette`,
`extraction46_pipette`). They stand, recorded in this stage:
the user took request 82 (a), a tip seen where it is; the tip falling over time is its own stage on this track, after
649's stripe. density_column 5 goes with the pour-arrival rows to Dense.

### lechatelier 8 and ammine 9: at the frame it is let go

With the first fix, lechatelier 8 stood (10.3, 195 tiles) and ammine 9 too (157.7, 2 tiles). Both pictures are the frame
"stand it in" is chosen (`lechatelier_11`, 66.2 s; `ammine_05`, 49.9 s): the cobalt tube held over the warm bath, its
surface drawn otherwise in the next frame; the beaker held over the ice bath with its deep-blue solution, and its glass
with no blue in the next. 647 holds what is in hand with its foot 4 px over the other's mouth; stood in it, it is "in"
that vessel from that frame, and the scene traces a body standing in another inside it (`within`), also one wholly over
the other's mouth.

Lifted out (Stage 557, 646), a vessel is in what it stood in until its foot is over the mouth, and the hand's from there:
going in is the same way back. With that (the second fix), lechatelier 8 is gone; ammine 9 stands (147.2, 3 tiles):

- **ammine 9 is motion past an occluder.** Probed frame by frame (the CPU picture of the beaker's middle, 6 to 26 px above
  its foot): held over the bath, its 40 mL is a deep-blue band about 8 px tall at its foot (54/45/85). The bath is
  crushed ice nearly to its mouth, and the ice hides what stands in it: at rest the band reads 235/244/247, as the truth
  has it (the `next_body` test says the same of the freezing point's ice bath). Going down at Stage 557's hand speed, 6 to
  10 px a frame, the band passes into the ice within one frame (226/227/226 the next). Before 646 the beaker was in the
  bath at once, and its jump was counted with step 8.
- The inbox's answer (question 96, on the user's behalf, 2026-12-21): it stands with its picture, owner the glide into a
  vessel (this track). Slowing every put-in for one thin band is the wrong trade.
- **SM1 counts a moving thing passing behind an occluder as a jump**: a band thinner than a frame's travel goes out of
  sight within one frame, though nothing jumped. A measure that knows motion is a later SM1 question for Smooth's track.

## 2. What changes (`native/game/src/ui_compose.cpp`, `ui_impl.hpp`)

- **`over_its_mouth(i)`**: one standing in a vessel on its way down into it (a landing `let_into` does not take: 646's
  set back in it, 647's held over it), its foot (as `seen`) still over that one's mouth (`seen(holder).y`, as
  `lift_need` has it).
- **`lands_in_hand`**: for one standing in a vessel with a landing, `over_its_mouth`: the hand's layer while over the
  mouth, the vessel's from there, its glass and its parts alike (no longer its parts by `HAND_S` while its glass was
  inside). `landed()` keeps `let_into`: it still goes down into it from over the mouth (647) and on its way from where
  it was lifted out (646).
- **The link to what it stands in** (`within`, Stage 83): not while `over_its_mouth`.
- `chem_tool smooth --shots-from K` (`native/hosts/headless/smooth.cpp`): pictures from the walk's K-th change on (the
  first six were all it pictured; lechatelier's was its eleventh).

## 3. Verification

- `lab_tests` "smooth: a syringe stood in a beaker from the panel goes down into it with its plunger on its glass's layer
  (Stage 652)" (`test_smooth_screen.cpp`): charles to step 1, then "stand it in" the cold water at a person's pace, and
  again into the hot water (lifted out of the cold), 40 frames after each. Every frame it is in the beaker, its plunger is
  on its glass's layer; while its foot is over the beaker's mouth it is not on the beaker's layer, and under it it is; it
  goes down into it by over half its height, by no more than a quarter of it in a frame. On main it fails: 9 frames apart
  for each beaker; with the first fix alone, a frame in the beaker while all of it was over it, for each.
- **Main's two known failures since 977d2c04d**, `lab_tests.footprint.6` and `lab_tests.next_body.7.0`: both pass on
  652 (release, on this Mac: 35 s and 135 s, on main's code 32 s and 145 s; on Linux's runners, run 50761408346). On main they failed only in the sanitizers'
  tree, by its time limits (450 s and 300 s, verify-main run 50706966471), not by a check. Their time is the optics':
  footprint.6 makes no screen at all, and next_body.7.0 one frame of it and then up to 600 of the optics' frames. Between
  main's last green verification (26c24fcef) and 977d2c04d only 637 (no game code) and 646 (the screen's landing)
  landed, so neither stage made them slower. 652 changes no time of theirs. Not this stage's: the sanitizers' time limits.

- **The walk of all 93 on 652's code** (run/stage-652/05f25d0c5, merged with main at 14576b6b5): 30 rows new or worse
  against the record. The same walk of 13 of those experiments on main's own commit 14576b6b5 gives 25 of the 30: 24 to the
  digit, and ammine 9 (146.5 on 652, 159.4 on main). 652 brings none of them. The other five (fizz 2, hydrogen_volume 3,
  quota 16, vinegar 5: the tip family; density_column 5: Dense's) were not walked there: each is attributed by its picture.
  Stage 588 has landed since and made the smooth records again, so the walk is made once more on the merge with it.

## Phases

| Phase | What | State |
|---|---|---|
| 652.1 | The rows' times against the gestures; charles traced frame by frame (the plunger's layer) | done |
| 652.2 | `lands_in_hand` by the place; the test | done |
| 652.3 | Each row's picture: the tip family; ammine 9 and lechatelier 8 a second cause; `over_its_mouth`; the test | done |
| 652.4 | The walk of every experiment the hand's path reaches; records | |

## Open

- **The tip family** (fizz 2, hydrogen_volume 3, quota 16, vinegar 5, freezing_ideal 2, freezing_point 3, extraction 38
  and 46): a tip moves its solid at once, a fill its liquid. Owner: the "tip falls over time" stage, this track, after 649's stripe.
- **ammine 9**: a thin band going down into crushed ice within a frame. Owner: the glide into a vessel, this track; and
  SM1's count of motion past an occluder, Smooth's track.
- **density_column 5**: a poured liquid arriving as a layer at once. Owner: Dense (the stirred-blend stage).
- **footprint.6, next_body.7.0 under the sanitizers**: their time limits, not a check. Owner: the dev cycle's sanitizers.
