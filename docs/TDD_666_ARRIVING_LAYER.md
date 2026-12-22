# TDD 666: a new layer drawn growing as it arrives (Stage 666)

GAME_SPEC §11 (a pour's flow at the frame's clock, Stage 265), §12.8 and §18 SM1. The stirred blend time's first part:
the inbox's question 115 (A, 2026-12-21, on the user's behalf) split it in three stages, one each:

1. **This stage**: a new layer drawn growing as it arrives (the screen; no digest moves).
2. The kernel's blend-time law (Grenville's correlation, gated at its source's conditions; BL1 with its self-test), on in
   the game by default, `mixing.blend` off for tests and comparison.
3. The fresh layer drawn as a fading streak (a look at its sign-off: the starch's blue coming and going).

## 1. The rows

The lab lays a step's liquid whole. A gentle pour (Stage 47) lays its liquid as a layer of its own on what is there; a
vessel's first liquid is all there at its first step. Stage 265 draws the liquid on from its step only for a flow (two
steps' change of one sign, on the top layer); a layer that was not there is not a flow, and came into the picture in
one frame. The SM1 rows it made, owned by this stage:

| Experiment | Step | Row (by eye) | Whose |
|---|---|---|---|
| triiodide | 4 "Stopper it" | 117.7, 125.0 | Stage 644's Open (the starch's layer) |
| density_column | 5 "10 % on that" | 48.1 | the inbox's |
| specific_heat | 2, 6 | 13.2, 11.3 | the Mod/Liquids session's, under q102 |

## 2. The law

`note_flows` (each step, at `refresh`) has each vessel's liquid as its steps change it (Stage 265). What a step gained
beyond the rate of the step before is no flow: it came at once (`Flowing::arriving`). It is given to the vessel's layers
from the top down (a liquid laid is laid on top; those under it keep their place), each share noted with its layer's place
from the floor, the screen's clock and its volume. So a new layer, a first liquid and more of a liquid already there are
one case. A new layer that gained nothing is what was there already, parted into a layer of its own, and is drawn whole.
Steps noted over `RUNS_ON_S` (0.1 s of the screen's clock) apart are no flow, so a pour after a pour comes in as the first
did. A gain that moves the level by under `SEEN_FLOW_PX` is not noted. An arrival is over after `ARRIVE_S`; where its layer
is made one with the one under it, it goes on there. A vessel seen for the first time is not arriving: what a bench opens
with is there. A limit: a denser liquid poured in at once goes to the floor, and is drawn as if its volume came on top: the
level is smooth, the boundary under it is not.

**The other side of a pour.** The vessel poured from loses at once what the other gains. That was there before and hidden:
a walk names a moment by the tile that moved most, and the vessel filled moved more (lechatelier 6 and 7's `cobalt`,
48.6 and 51.1; extraction 26's `beaker_b`, 28.4). So a loss beyond the flow of the step before is noted too, of the top
layer, and drawn going over the same 0.3 s. A vessel emptied, or one that lost a layer whole, is as it is at once: it has
nothing left to draw the loss with (extraction's pipettes, triiodide 34's beaker: rows of the record, as before).

**What freezes neither came nor went.** Water that froze in its tube left the liquid, was noted as a loss, and was drawn
going while its ice already stood there: the ice's top moved 3.84 cm in a step (`lab_tests` "freezing: salt water's ice
comes to be a block with no jump", the runners' gate on e31fa2897). So a gain or a loss is no more than what all the
vessel holds, its solids too, changed by the same way (`Flowing::all`).

**A pair's two labs.** `flowing` was the screen's, noted for the lab shown alone, so the other half was drawn on by the
wrong lab's flows (since Stage 265; too small to see until a gain was eased: "shadow sides: a half draws what one screen
draws of its lab", the same gate). It is a face's now, each lab's noted from its own view.

**A command with no step.** A change was noted only where the lab had stepped since the last. While a tutorial's clock
stands for a gesture, a command (the pipette drawn up to its mark) changes a vessel with no step: its 25 mL were noted
at the next step, 2 s on, with the pipette in the flask's neck and running, and drawn coming in while it ran out
(vinegar 3, 7.3; hardness 2, 11.9: the walks of df4482b74; with the pipette's easing off, none). A vessel's liquid or
all it holds changed since its last note, at the same step, is noted now too, as a change at once. `lab_tests` "smooth:
what a command draws up while the clock stands comes in over a third of a second as well, not at the next step": the
pipette filled from the vinegar while paused, 36.5 cm drawn, at most 6.9 cm a frame; without it, all 36.5 cm in one.

`drawn_item` draws an arriving layer less what of its gain has yet to come, gain x (1 - smoothstep(age / `ARRIVE_S`)):
its liquid, its dissolved and mixing volumes and its contents (amounts, masses, volumes) by the share left, and the
vessel's liquid and condensed volume less what that takes, so its level comes up with it. `ARRIVE_S` is 0.3 s of the
screen's clock, some 18 frames. `arriving()` keeps the screen composing while one is drawn (`unfolding()`).

The lab's layer is the lab's at once: the step's liquid, every reading, the notebook, the digest. Only the drawing eases.

## 3. Tests and walks

- `lab_tests` "smooth: a vessel's first liquid, and a layer laid on it, grow into the picture over a third of a second
  (Stage 666)": density_column's bench, the 26 % salt poured whole into the empty cylinder, then the 20 % laid on it
  gently; the cylinder's truth colour down its middle read each frame for 40 frames. Each change is seen (over 0.5) and
  no frame takes 35 % of it: with the change, 21 % and 15 %; without it (`comes` forced false), 100 % of each in one
  frame, and the test fails.
- Local walks, the first 1300 frames (`chem_tool smooth ID --frames 1300`): before, density_column 24.4 (step 3), 48.1
  (5), 11.1 (7); specific_heat 13.2 (2); triiodide 31.7 (3), 117.7 (4). After, each "SM1 holds".

- **When a layer comes.** It is dated from the frame that first shows it, not from the lab's step that made it: a
  command's steps (a pour's, a wait's, an advance's) all run between two frames, so the person sees none of them (dated
  by its step, the walks' rows all came back). Two picture tests read a layer one frame after the commands that laid it,
  and now let the screen run the 0.3 s first: `sides_optics` (Stage 112, after a 5 s advance) and `density_column`'s
  picture (Stage 485, four layers poured and waited on). Nothing they check changed. The train's full gate found a third (actions run 50993850375):
  the `demo` fixture (`test_demo_record.cpp`) took each command's scene one frame after it, and `optics.12` (Stage 10)
  read the flask's blue there: b* 0.6, not under -15. The fixture now pauses the screen and runs it 20 frames after each
  command, the lab's step unchanged (checked), so each scene shows what was poured: b* -22.4 dissolved, -60.4 boiled
  down.

- "smooth: a layer that parts from what is there already stays seen: the surface under a gentle pour never falls (Stage
  666)": the drawn surface over the 20 % pour falls by nothing; with every new layer eased whole, by 0.23 cm in a frame.
- **The first walk of all 93** (3171c23bd, `run/stage-666/aeea4b69a`, before the gain was told from the split): 38 rows
  gone, 24 new or worse. The base commit's own walk (e51bafa77, `run/HEAD/a248c0c95`, the 15 experiments with one) has 13
  of the 24, none this stage's: demo 31, quota 6, heating_curve 10, mixtures 11, separating_funnel 14, iodine_clock 12,
  alum 4, 5 and 18, ammine 5 and 6, specific_heat 6, extraction 27. Eleven were this stage's: vinegar 3, hardness 2,
  lechatelier 6 and 7, emulsion 14, extraction 4, 6, 15, 17 and 26, density_column 16. A trace of each rise in the count
  showed why for some: at extraction's 18.80 s the funnel gains 10.67 mL, its top layer's, and 2.10 mL of its water
  parts under it, which was drawn gone and coming back.

- "smooth: more of the same liquid poured in at once raises the surface over a third of a second, and what it is
  poured from falls as long (Stage 666)": 8 mL on 8 mL of the same salt water, 1.92 cm in all, at most 0.23 cm in a frame;
  the bottle's fall held to the same share a frame.

- **The split told from the gain** (07f9d9007, the eight experiments nearest, `run/stage-666/e3316a47a`): emulsion 14,
  extraction 4, 6, 15 and 17 and density_column 16 gone. Left: the vessels poured from (above), and vinegar 3 and
  hardness 2, which were not a first drop (below).
- **Any sudden gain** (f84a79d15, the same eight and specific_heat, triiodide: `run/stage-666/df4482b74`): specific_heat 2
  and 6 gone, density_column 3, 5, 7 and 9 gone, triiodide's 117.7 and 125.0 gone. extraction 41 and 49 (stirring that
  makes the starch's layer one with the water at once) 82.6 and 85.6 against the record's 80.4 and 82.8: within its
  margin (25 % and 2), and part (2)'s to make smooth.

The scope of the whole walk: every vessel that gains a layer or its first liquid, so every experiment that pours: all
93 (`make smooth-check`).

- **The one full walk on the final code** (833b2e433, `run/stage-666/196d137d6`, actions run 50916133926, 479.5 min):
  all 93 walked to their end, no frame unresolved. 56 rows gone: all four of the stage's own (triiodide 4 and 15, 117.7
  and 125.0; density_column 5, 48.1; specific_heat 2 and 6, 13.2 and 5.2), and others a pour or a pipette made at once
  (vinegar 5, hardness 1, lechatelier 1, 2, 4 and 5, extraction 38 and 46, calorimeter, carbonate_curve,
  redox_titration, precipitate, prepare, titration, standard, standardise, buffer, conductivity, copper_cycle,
  partial_molar_volume, separate, dumas, activity_series). None of the first walk's eleven of this stage's is found
  (vinegar 3, lechatelier 6 and 7, emulsion 14, extraction 4, 6, 15, 17 and 26, density_column 16; hardness 2's are the
  base's). 12 new or worse, every one on the base's own walk (e51bafa77) and none this stage's: demo 31, quota 6,
  heating_curve 10, mixtures 11, separating_funnel 14, iodine_clock 12, alum 4, 5 and 18, ammine 5 and 6, hardness 2
  (its rows at 31.96 s and 35.03 s, 10.4). Those twelve are left unrecorded, as they are; the records drop the rows gone
  (84 written by `smooth_record.py write`, the nine with a base row by dropping only their gone rows). One full walk was
  spent before the rule of one (3171c23bd), and this one; the narrow walks between are above.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 666.1 | The arriving layer drawn growing; the test, failing without it | Done |
| 666.2 | All 93 walked; the rows gone recorded, main's new rows left as they are | Done |
| 666.3 | Docs, gate, the sign-off asked of the inbox with a look | Signed (inbox request 174) |

## Open

- Part (2), the kernel's blend-time law: its plan asked of the inbox when this stage lands.
