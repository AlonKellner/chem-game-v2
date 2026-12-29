# TDD 1743: what is let go comes to its picture at rest

Five rows of main's smooth walk (SM1), made smooth and not recorded, and the demo's screenshots played to their end.
GAME_SPEC §12.3 "A layer is only a depth", §11 "The air between", §18 SM1.

| Row of main's walk (run 52436608510) | What changed in one frame | Now |
|---|---|---|
| hydrogen_volume 4, molar_volume 4 (47.2, 17 tiles) | the syringe let go beside its clamp: its plunger's edge, and the clamp's end seen in its glass | smooth |
| charles 6 (9.9, 10 tiles, 9 frames alike) | the syringe let down into its bath: its plunger's edge, as its foot passes the bath's mouth | smooth |
| quota 14 (48.0, 1 tile) | the drop under the funnel's stem, light blue, dark at once as more slurry is poured | smooth |
| quota 13 (26.1, 1 tile) | an amount poured on the funnel's paper in one step of a quarter second: two drops falling and a third hanging, each whole under the stem at once | smooth |

**The syringe.** A flat thing of a layer (a plunger, a clamp's bar) is met in one of two ways by a ray that goes through glass
of that layer: where the line of sight crosses it (at rest), or by its depth against the glass (Stage 1616, where the glass stands
off the layer's plane). The second way was taken until the glass was a thousandth of a pixel from the plane, then the first, in one
frame. And it was taken for the syringe's own plunger too, which is as deep as the syringe is, wherever the hand holds it.

Now the choice is a share (`stands_apart(k, met, root)`): the smaller of how far the glass stands off the plane and how far the flat
thing is from the glass in depth, over 4 pixels (`APART_PX`). A plunger is as deep as its syringe: 0, always drawn as at rest.
What is on the plane: 1 until the glass is 4 pixels from it, then less, to 0. Stage 1710's rule for a print on the glass
(`lies_on`) is this one's first half, and is gone.

**The drop.** What falls from an outlet knows its own liquid (Stage 208), but its haze was read from the vessel as it is now. The lab
lets no solids out by an outlet (`Outflow::carried` is 0 there), so none are drawn: a drop under a filter is its filtrate.

**The drops that begin.** A drop first seen part of its way down is drawn from the stem, at rest (Stage 1190), but at its whole size, so
drops the lab made within one step were there at once. Now what a tip drips swells from nothing over the 0.3 s of any arrival (`ARRIVE_S`,
by the screen's clock where the lab stands) where it began to drip (nothing hung from it nor fell) within more than 0.05 s of the lab's
clock between two looks (`DRIP_JUMP_S`), or by a command with no step. A tap opened as the lab runs is as it was: what hangs grows from
next to nothing by itself. The first try swelled every tip's first drops, and Stage 174's `stream: a dripping burette's drop hangs at its
tip, a ball of what is owed that grows` failed by it, rightly. A screen's first look at a tip that drips already shows it whole.
At a clock fast enough that a frame is over 0.05 s (above three times), any drip begins so.

**Whose rows.** These rows are older than Stage 1710, which made most of them smaller and changed the name they are told under.
They were first seen between 69eee8b20 and 2ca60a809; which stage of that range began them was not searched.

| Phase | What | Test (each fails on main by the row it names) |
|---|---|---|
| 1 | the share, in the pass and in the reference | `hydrogen_volume: the syringe let go beside its clamp ...`, `charles: the syringe let down into its bath ...` (`test_sm1_rows.cpp`) |
| 2 | no solids drawn out of an outlet | `quota: the drop that falls from the funnel's stem ...` |
| 2b | a tip that begins to drip within a jump of the clock: its drops swell | `quota: an amount poured on the funnel's paper in one step ...` |
| 3 | `make screenshots` plays the demo to its end | the run itself (below) |
| 4 | the infrared view has no glare | `glare drawn: the infrared view has none, and the visible has its own again after it` (`test_glare_drawn.cpp`) |

**Tried and left out.** A second rule put every held glass that reaches the bench's plane on the bench's layer. The rows are smooth
without it, so it is not here. Stage 1636's rule for bars cannot go: without it the barium's row comes back (110.1 over 2 tiles).

**Left as it is.** A ray that ends in the glass, or leaves it sideways, has no way out to share: there the choice still turns at
once, at half the share. A reflected ray's own choice (`stands_off`) still turns at a thousandth of a pixel. No walk has shown either.

## The walks

`make smooth-check` on the runners, each row held to main's walk 52436608510 or 52483729929:
- 16 experiments at 192bd5196 (run 52521122692): hydrogen_volume 4, molar_volume 4, charles 6 and quota 14 are gone; nothing is new or worse than main's.
- 8 experiments with a dripping tip at e5789413c, the first try of the drops' rule (quota, sulfate, hardness, standardise, titration, separate,
  separating_funnel, yield): quota 13 is gone too. One row is not in main's walk: yield 14, the funnel by 6.2 over 4 tiles. It is not this
  stage's: the same step walked on the base, 850d78969, has the same jump to the last digit, and it stays with either rule of
  `ui_compose.cpp` switched off. Main's walk was of 0af35bf38, before Stages 1733, 1734, 1673, 1714, 1729, 1740 and 1738.
- At the tip, with the rule as it is: quota's steps 12 to 14 by the two tests, and the drop, stream, row and glare tests (26 cases).

## The screenshots

`make screenshots` stopped after 4 of its shots, three runs of three: since Stage 773 the demo asks for an ice bath and for the wash
water to be put in it, and the script made neither gesture, so the tutorial's clock stood.

**What it hid.** The first whole run found the infrared shot off in 76,416 pixels (18 recorded). The eye's glare (Stage 1332) takes a
pixel's light past the display's white and draws it again with its veil. In the infrared view a pixel holds the band's signal, the
room's its 1, so every body at the room's temperature and over was drawn near white over the camera's palette. A player who opens
the debug panel's infrared view on the GPU sees this (by the code, since Stage 1332). The angle at the eye is now 0 in that view, which is how
the host is told to draw no glare. After it: 6 pixels off, and the flask, the condenser and the bench in their own colours.

In the 4_boiling shot the wash water's card covers the rig: O4 is measured with the panels hidden, so it does not touch the check.

**Against main.** The same script on main's code (850d78969), on the same Mac: pixels visibly off, the most of one run.

| Shot | Recorded (2026-12-22) | main | this stage |
|---|---|---|---|
| 4_infrared | 18 | 76,413 | 6 |
| 12_goal_editor | 0 | 10 | 10 |
| 1_set_up | 0 | 1 | 1 |
| the other twelve, together | 42 | 1 | 6 |

So `make screenshots` still fails, by two shots that are as on main (at most 11 on the eye metric, where 8 is visible). Their record is not made again here:
it is a golden, and waits for an approval. What moved them since 2026-12-22 was not searched.
