# Stage 588: SM1 fixes, part 3: main's walk after Stage 557 (R-SMOOTH-1; GAME_SPEC §12.5, §13.1, §18 SM1)

Main's smooth.yml has failed since 2026-12-16. After Stage 557, 54 of the rows it finds are main's own, against the
record of what stands (`bench/smooth/`). This stage pictures every one of them. It mends those that are the screen's
answer to the hand, or the screen's drawing of the lab, and lists the rest by family for the user.

## 1. What changed

- **A flame comes and goes** (GAME_SPEC §12.5). A spirit burner lit or put out, or a Bunsen's valve turned, drew its
  flame at its new level in one frame. Now the flame is drawn going to the new level over `FLAME_S` (0.25 s of the lab's
  clock), its light from none or to none with it (`flames_shown`, one for each burner drawn: the bench's and the supply
  box's apart), going out as it last burned (`FlameShown::lit`); a spirit burner capped is smothered at once. It reads the lab's clock as the frame has it (`view.ticks`), never the lab's own: compose does not wait
  for the step thread (Stage 512).
- **What is clicked stands where it is until the pointer moves it** (GAME_SPEC §13.1). A click picks an item up
  (Stage 27). A burner has no rise to make, so it was the hand's at once: on the hand's layer, and drawn after
  everything else. Under a tripod, its flame came before the gauze in one frame as it was clicked, and went back behind
  it as its valve was turned: `heating_curve` 14, `mixtures` 13 and `copper_cycle` 5, "the burner off", by 61 to 64.
  These were found as "the screen's own" because the walk names an item by its first body only, and a flame is a later
  body of its burner. Now an item becomes the hand's only once the pointer has moved it (`hand_follow`), and the item
  being dragged is drawn apart, after the rest, only once the hand has it (`drag_apart`). Until then it is drawn in its
  place in the bench's order, as it stood. The pass settles a tie between two members as deep by which comes later
  (`optics_pixel.glsl`), so the order alone moved the picture.
- **`chem_tool smooth --pictures N`**: as many of a walk's changes pictured as asked (six until now).

## 2. Main's rows, by family

Every experiment with a row new or worse on main was walked with 40 pictures (run/stage-588/6e9dd1ae8, before the fixes
in §1): 58 rows new or worse against the record.

| Family | Rows left on main (a33b173b6) | What the pictures show | Here |
|---|---|---|---|
| The burner clicked for its valve | `heating_curve` 14, `mixtures` 13, `copper_cycle` 5, `solubility` 4, 7, 10, 13 ("its temperature, and its solubility") | the flame before the gauze at once (§1) | mended |
| A bottle taken up | `copper_cycle` 6 | the acid's bottle drawn at once, by 72.9 | mended |
| Ice melting | `heating_curve` 10, 12, 13; `freezing_point` 13, 14; `freezing_ideal` 8; `mixtures` 11 | the cup's contents drawn white, then clear, at once as the ice goes | left |
| A salt's last crystal | `solubility` 6, 9, 12 (two) | a tube's crystals gone at once | left |
| The clocks | `iodine_clock` 8, 11 to 14 | a beaker's colour turned at the clock's moment | left |
| A spectrophotometer blanked | `rates` 7, 14, 21, 28 ("until it reads 0.050") | the cuvette's stirred suspension drawn anew at the same lab time: the lab's view changes on the command | left |
| A pour seen arriving | `precipitate` 3, 7, 8; `demo` 31, 36, 39; `yield` 9, 14; `quota` 15 | the liquid at its new level in a frame | left |
| What is handed in | `quota` 16 | the crystals in a funnel gone at once | left |
| Mixing | `specific_heat` 6, `galvanic_cell` 3, `crystal_violet` 6 and 8, `copper_cycle` 7 and 8 | a colour or a level changed together | left |
| Others | `alum` 16, 18, 19; `antacid` 9; `partial_molar_volume` 7; `redox_titration` 22; `settle_or_spin` 2; `solution_heat` 11; `vacuum` 15; `demo` 17 | one each | left |

## 3. The walk against main's

Every experiment walked on this stage (3fad519f1, main a33b173b6 merged; run/stage-588/2f6dd54a6) and on main
a33b173b6 itself (run/HEAD/06b4d4623): 55 rows new or worse against the record on main, 53 on the stage. The stage
mends 8 of main's (the two families "mended" in §2). It had 6 of its own, each mended and walked again
(run/stage-588/872812a0c, aa0a33dc0, eleven experiments: none of the stage's own left):

- `rate` 9, by 67.6: the valve turned down, the flame's floor was found from the lab's level, short, while the flame was
  still drawn tall on its way down, so it was drawn through the beaker. Its floor is found from its level as drawn
  (`flame_gap_m`, `flame_over_m` take the item as drawn).
- `fizz` 2 and `demo` 5, a balloon by 14.1: a supply pressed in its box was neither painted (its box's picture is not
  painted under what is dragged) nor traced until the pointer moved it. A supply, and what is in the cabinet, the outbox
  or the trash, is the hand's as it is pressed, as before.
- `ammine` 11 (101.8) and `dumas` 12, out of the bath: what rises out of a vessel is traced in it, and must come after
  it in the order to be the innermost; kept in its own place it was drawn behind the bath's glass until it was the hand's.
  What is in a vessel is drawn apart as it is pressed, as before.

The 47 rows left were main's own, listed in §2 as "left"; the user approved recording them (2026-12-20).

**Again on main bb8bc1baa** (main merged: Stages 565, 572, 579, 581, 582, 584, 585, 587 and others, whose records took
most of the 47 in the meantime). Every experiment walked on the stage (49ff53754; run/stage-588/f47074099) and on main
(run/HEAD/36b7214ae): main 12 rows new or worse, the stage the same 12 and one more, and some 33 recorded rows gone on the
stage alone (the burner on and off in `precipitate`, `vacuum`, `quota`, `rate`, `vapour`, `combustion`,
`combustion_ideal`, `heating_curve`, `mixtures`, `copper_cycle`, `solubility`; a switch clicked in `electroplating`,
`iodide_electrolysis`, `battery`; `salts_ph`'s four; and others). The one more, `combustion_ideal` 5 "Cap it" (23.1, the
record's 9.9): a spirit burner capped had its flame going out drawn as the lab has it, unlit, turned yellow at once, and
drawn as it last burned its foot shone where the cap now is. A flame going out is drawn as it last burned
(`FlameShown::lit`), and one capped is smothered at once, as the cap comes: on main the cap comes in one frame, a row of
the record. Walked again: `combustion_ideal` has none new or worse.

**Again on main f740a9f00 and 8e1ac1688** (main merged: Stages 589, 595, 605, 607, 608, 610, 613, 616, 619, 621, 623,
624, 633, 637, 646, 647 and others). On f740a9f00 the stage's walk (a02cd2c66; run/stage-588/f1d371df2) and main's
(run/HEAD/aab046901) give the same rows new or worse, to the value, but `rate` 10 (main 14.2, the stage 5.6). On
8e1ac1688 the same again (99fe9fa03, run/stage-588/bb56e0edb; main's ten experiments with rows, run/HEAD/a9445224d).
The stage brings no row of its own. Main's rows not in its records, each found at its land merge (the ten experiments
walked at each of 621, 633, 637, 646 and 623's merges): `charles` 3 and 6 came with Stage 646; `fizz` 2,
`hydrogen_volume` 3, `quota` 16, `ammine` 9, `density_column` 5, `vinegar` 5, `lechatelier` 8, `freezing_ideal` 2 (both
labs) and `freezing_point` 3 with Stage 647; 621, 623, 633 and 637 brought none. The records are written from the walk on
99fe9fa03 (main's `dumas` and `triiodide` kept as their stages made them; main 869e73f64 merged after, changing no
record): every row of main's stands, with the user's approval (§4), and the rows the stage mends are gone.

## 4. Open

- 557's Open 8 (`titration` and `titration_curve` 5, `siphon` 4; recorded, 2026-12-19) is not the rise. The pipette is
  set down on a square where it stands taller than the room: while it lands it is on the hand's layer, and its top shows
  in the band over the room; when it is the bench's again, that top is cut at the room's edge in one frame. The bench's
  layer ends at the edge for every pixel at once. A smooth version needs the edge to cut it gradually: deferred.
- The families "left" in §2 are the lab's own changes drawn at once (a phase gone, a colour at its moment, a pour
  arriving), each a stage of its own.

- Main's 12 rows on bb8bc1baa, recorded as standing with the user's approval (2026-12-20, through the Inbox: "Both
  approved, proceed with your recommendations"), each with its owner: `extraction` 2, 13, 25, 36, 38 and 46 (Stage 572's
  experiment) and `iodine_clock` 12: this track's, after 588; `dumas` 12 (with its bath's overflow stage),
  `freezing_ideal` 8 and 9, `freezing_point` 12 ("the jump back") and `specific_heat` 4: Stage 589's (a wall's heat).
- Main's rows since, recorded as standing with the user's approval (2026-12-21, inbox request 82: "record all of main's
  current SM1 rows as standing, each with its attributed owner"): Stage 652 (Artifact's) owns the rows from 646 and 647
  (§3); this track's next stage owns `iodine_clock` 14, `rate` 10, `specific_heat` 16, `partial_molar_volume` 4,
  `heating_curve` 13 and `freezing_point` 12 at 168 s (the ice-salt bath's stir lifting the ice in one step: Stage 645's
  probe); Mod owns `freezing_ideal` 9 and `freezing_point` 12, the jump back. `extraction` 2, 13, 25 and 36 are gone on
  main (Stage 623); 38 and 46 and `iodine_clock` 12 stay this track's. `freezing_ideal` 8 is gone.
- After Stage 645 landed (main db20bade8 merged), `freezing_ideal` and `freezing_point` walked again on the merged build
  (run/stage-588/51d248e20) and their records written from it. Main's walk of the two alone (run/HEAD/346e640d7) gives
  the same rows: three more of main's, not in 645's records, stand with the same approval: `freezing_ideal` 4 and
  `freezing_point` 5 "Colder than ice" (the bath, 20.3 and 19.9) and `freezing_point` 11 (the water, 8.3), owned with
  645's rows (Mod's).

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1 | The pictures of main's rows; the flame's ease; what is clicked stands | done |
| 2 | Every lab entry and every experiment's walk, against main's at the same base | done: the lab entries pass on the runners, every one at every sample (run/stage-588/3eab0a3d2, 99fe9fa03); the walks (§3) |
| 3 | The rows left: recorded or not, by the user | done: all of main's recorded as standing, each with its owner (§4; 2026-12-20 and inbox request 82, 2026-12-21) |
| 4 | Signed off | |
