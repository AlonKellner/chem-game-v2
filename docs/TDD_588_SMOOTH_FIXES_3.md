# Stage 588: SM1 fixes, part 3: main's walk after Stage 557 (R-SMOOTH-1; GAME_SPEC §12.5, §13.1, §18 SM1)

Main's smooth.yml has failed since 2026-12-16. After Stage 557, 54 of the rows it finds are main's own, against the
record of what stands (`bench/smooth/`). This stage pictures every one of them. It mends those that are the screen's
answer to the hand, or the screen's drawing of the lab, and lists the rest by family for the user.

## 1. What changed

- **A flame comes and goes** (GAME_SPEC §12.5). A spirit burner lit or capped, or a Bunsen's valve turned, drew its
  flame at its new level in one frame. Now the flame is drawn going to the new level over `FLAME_S` (0.25 s of the lab's
  clock), its light from none or to none with it (`flames_shown`, one for each burner drawn: the bench's and the supply
  box's apart). It reads the lab's clock as the frame has it (`view.ticks`), never the lab's own: compose does not wait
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

| Family | Rows | What the pictures show | Here |
|---|---|---|---|
| The burner clicked for its valve | `heating_curve` 14, `mixtures` 13, `copper_cycle` 5 | the flame before the gauze at once (§1) | mended |
| Ice melting | `heating_curve` 10, 12, 13; `freezing_point` 13, 14; `freezing_ideal` 1, 2, 5, 6, 8; `mixtures` 11 | the cup's contents drawn white, then clear, at once as the ice goes | left |
| A salt's last crystal, its temperature | `solubility` 4, 6, 7, 9, 10, 12, 13 | a tube's crystals gone at once | left |
| The clocks | `iodine_clock` 8, 11 to 14 | a beaker's colour turned at the clock's moment | left |
| A spectrophotometer's cuvette | `rates` 7, 14, 21, 28 ("until it reads 0.050") | the cuvette's top drawn anew at once | left |
| A pour seen arriving | `precipitate` 3, 7, 8; `demo` 31, 36, 39; `yield` 9, 14; `quota` 15 | the liquid at its new level in a frame | left |
| What is handed in | `quota` 16 | the crystals in a funnel gone at once | left |
| Mixing | `specific_heat` 6, `galvanic_cell` 3, `crystal_violet` 6 and 8, `copper_cycle` 6 to 8 | a colour or level changed together | left |
| Others | `alum` 16, 18, 19; `antacid` 9; `partial_molar_volume` 7; `redox_titration` 22; `settle_or_spin` 2; `solution_heat` 11; `vacuum` 15; `demo` 17 | one each | left |

## 3. The walk against main's

(to be measured: every experiment walked on this stage and on main at the same base, a33b173b6)

## 4. Open

- 557's Open 8 (`titration` and `titration_curve` 5, `siphon` 4; recorded, 2026-12-19) is not the rise. The pipette is
  set down on a square where it stands taller than the room: while it lands it is on the hand's layer, and its top shows
  in the band over the room; when it is the bench's again, that top is cut at the room's edge in one frame. The bench's
  layer ends at the edge for every pixel at once. A smooth version needs the edge to cut it gradually: deferred.
- The families "left" in §2 are the lab's own changes drawn at once (a phase gone, a colour at its moment, a pour
  arriving), each a stage of its own.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1 | The pictures of main's rows; the flame's ease; what is clicked stands | done |
| 2 | Every lab entry and every experiment's walk, against main's at the same base | the lab entries pass on the runners, every one at every sample (run/stage-588/892560743); the walks (§3) |
| 3 | The user's look, and the rows left: recorded or not, by the user | |
| 4 | Signed off | |
