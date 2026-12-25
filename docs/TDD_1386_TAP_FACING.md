# Stage 1386: the water tap seen from the front (tap track T3)

The user (2026-12-24, the tap track): "the tap drawn facing the player, spout from the back toward the viewer". Session
Screen (2026-12-25): a press must mean what is drawn. The inbox (q1399, 2026-12-25), option B: the tap's footprint is
what hangs over its sink, its nozzle at its middle, its pillar drawn behind; a bench or a save from before is placed on
load so its spout stays where it was, the user's own tap bench never edited by hand.

## What changes

- **The lab** (`kinds.cpp`): a `water_tap`'s footprint is 4 squares by 2 (was 3 by 12, its foot), its spout at its
  middle (`spout_x_cm`: was reach_squares past its foot's right edge). What stands under it is what stands below its two
  rows, over its spout's column (`under_tap`, unchanged): its squares are free for a vessel, as a flask's under a
  burette's clamp. The sink (Stage 1373) is about its spout, so it is centred under the footprint.
- **Benches and saves from before** (`Item::hangs`, saved since 1386; the bench's item key `hangs`): a tap with no
  `hangs` was placed by its foot; on open (`lab.cpp`) and on load (`lab_save.cpp`) its column moves by
  `Impl::tap_shift_squares()` = 3 (its old foot) + 3 (reach) − 2 (half the new footprint) = 4, so its spout is where it
  was. The bench written back (`Lab::bench`) is the bench as opened: the user's file comes back as it was; a tap placed
  or taken out by a command since is folded with `hangs: true`. The save's format is unchanged (a new field, `since`).
- **The screen** (`ui_kinds.cpp`): `body_water_tap` front-on: its pillar and foot down to the bench at the sink's back,
  at a positive depth (behind, as the black card's); its neck seen end on, nearer than the pillar; its nozzle at its
  middle; its lever on the pillar's side, level shut, a quarter turn up at full. Carried, only what hangs is drawn.
- **Its size on the screen, and its squares** (session Screen's question): the tap is drawn as every instrument and every
  piece of glass is, at its own size (11.75 pixels a cm: its kind's 160 by 80 pixels, what hangs, and its pillar 41 cm
  down, within a laboratory gooseneck's 30 to 45 cm), standing on its footprint's floor at its footprint's middle; its 4
  by 2 squares are the grid's: where it stands, which squares are free under it, and its spout's column (the lab's).
  The drawing rules what is seen and pressed; the squares rule where things stand. They are not scaled to each other
  (a beaker's 250 mL body is not its 7 rows either): at the screen's default view a square is about 60 pixels, so what
  hangs is 160 of the footprint's 240 pixels wide, centred on the spout.
- **A press** (`ui_controls.cpp`, `item_at`): over its pillar, the tap is taken only where no item's area is in front of
  it there (the vessel standing in the sink takes the press, never the pillar), and with nothing carried (what is
  carried over the pillar is over the sink's squares: dropped there, it stands there). The pillar's margin is on every
  side, as the rects in front of it have theirs. `name_at` names the tap where `item_at` takes it, so a hover's name and
  a screen reader's are the press's.
- **The keys** (§13.18): the footprint's squares are the bench grid's stops, and Enter or the menu key there is the tap
  (`kb_square_point`, unchanged: the item a press takes at the square's middle); a square in the sink is what stands on
  it.

## Tests

- `test_tap_front.cpp` (lab): the user's own tap bench, as authored (its tap at [16, 12], no `hangs`), opens with its tap
  at column 20 over its 250 mL beaker, neither beaker moved, and is written back as it was; a tap placed now is written
  with `hangs` and opens where it was placed; a save from before (its tap's column 4 less, no `hangs`) loads with its
  spout where it was and fills the beaker as the one not saved.
- `test_ui_tap_front.cpp` (screen, a person's pace, session Screen's four): the beaker in the sink takes a press over
  the pillar, the pillar takes it where nothing stands before it, and pressed there the tap is chosen; a beaker carried
  at a person's pace, held down, onto the squares under the tap stands there and is what the tap runs into; water
  carried over the beaker under the tap, at its pillar, is offered to and poured into that beaker, never the tap; the
  tap by the keys: a footprint square means the tap, the arrows along it too, the menu key chooses it, and a square in
  the sink means the beaker standing there; the
  tap opened by a hand dragging its control turns and runs over frames (no frame's turn more than a quarter, no frame's
  fill more than 1.5 frames of its flow) (SM1).
- Unchanged and passing: `test_water_tap.cpp`, `test_tap_sink.cpp`, `test_ui_kinds.cpp`, `test_schema.cpp`.

## Left out

- No experiment has a tap: no record moves. The look (the user's) is on the play build.
