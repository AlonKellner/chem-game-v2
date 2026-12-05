# TDD 208: A layered vessel pours as layers, seen so (Stage 208)

The roadmap's T-LIQ track, T-LIQ-8 (R-LIQ-9). **No behaviour changes in the lab**: its law, its steps and every
digest as they were (what is in the air now says what it is made of: saved, not digested). What changes is what is
seen: a stream's and its drops' colour, where what falls is drawn, and a layered vessel's bands as it pours.

## The request

The user, 2026-12-05, at Stage 174's fourth look: "With two liquid layers the visual behavior is very strange, I
expect the top liquid to pour first, but the color of the stream is of the bottom liquid or some mixture. The liquid
which is actually mixed into the target vessel is the correct one, but the visual color of the stream and drops are
wrong"; "With two liquid layers, there's a strange non smooth motion happening when the top liquid is nearly fully
poured. Single liquid behaves much better"; "In general, it seems like multi layered liquid pouring is not well
thought out". Then: "Approved, land when appropriate, and proceed with layered pouring".

## What was found

| Phase | Work | State |
|-------|------|-------|
| 208.1 | A layered pour probed frame by frame (the hand, the lab's flow, its column, its clock) and on the GPU | done |
| 208.2 | What is in the air carries what it is made of; a stretch's colour a band of each alike run | done |
| 208.3 | What is in the air drawn at the frame's clock | done |
| 208.4 | A layered vessel's bands at its surface's own shape; the readout's layer count | done |
| 208.5 | Tests; docs; the commit gate, the pre-land; the user's look (2026-12-05: "LGTM, approved") | done |

- **The colour.** The lab drains a layered vessel's top layer at its lip (Stage 47), and its air cell holds what
  left; but the screen drew every stream and drop of a vessel as its liquid whole (`of_stream`: the vessel's
  contents over its liquid), the green and the blue mixed.
- **The vessel's own motion was smooth.** The hand's plan (its tilt and where it stands) is of the whole column, by
  the screen's clock times the speed; probed at 1/60, 1/30 and 1/20 s frames, no jump in its turn or its place
  through the top layer's end (`ZZ` probes, not kept). The lab's flow over the lip has a bump of 1.5 % as the lip's
  liquid turns from the green to the blue (its tension and viscosity are the blue's).
- **The lab's clock is uneven frame by frame.** It takes its steps whole (Stage 117, D1), each no longer than a
  frame's span, and what a frame overran is owed back: at 1x the lab's time a frame went from 0.004 to 0.029 s in
  the layered pour (one step, two, or a short one), most of all from a second after the top layer ran out (nearly
  every frame of the next 160). What is in the air was drawn by the lab's clock (each bit's time since it left): the
  stream's features (its colour's change, its drops) moved by a step one frame and two the next, while the hand
  over it moved by the frame's time. At 45 frames a second it is every frame (a step, then two). The single
  liquid's pour has it only near its end, its stream thin.
- **A layered vessel's bands as its top layer runs out.** Each band's top was the level a flat surface holding the
  layers under it would have; the surface is drawn of its own shape (Stage 165), and a lip it runs over stands its
  head over a flat level. A top layer thinner than that was drawn under the layers beneath it (and the scene's
  temperatures by height did not rise: O1 failed, frame 129 of the new test). Tipped far, the lowest band's level
  lay under the floor's height, and its middle (from the floor) over the next one's.
- **The readout said "layered: 0 layers"**: `text_of` takes doubles, and `%d` read an integer register. The same in
  the lab report's layered line, a tubing's refusal and the multimeter's counts.

## What was done

- **Lab** (`lab_pouring.cpp` `aired`): each length and drop in the air gains `made` (`Item::Aloft::Part`: species
  id, mol): of the cell it leaves from, each liquid or dissolved species, by the share of that cell's liquid that
  leaves (its liquid's volume at its temperature, as `drain_liquids` reckons it); two lengths joined (past
  `ALOFT_MOST`) add theirs. Saved (`"made"`, a list of `{species, mol}` in chem-save/2, `data/schema/chem-save-2.json`),
  not digested: the splitting of lengths and their landing are as before.
- **View**: `ItemView::Aloft::made` (a `LayerView`: its liquid, its species, at its vessel's temperature);
  `ItemView::leaving`, a layered vessel's layer at its lip (its own cell) or its outlet (its lowest), while it pours
  or drains.
- **Screen** (`ui_compose.cpp`): `of_stream` takes what a body is made of (its liquid that, the vessel's solids at
  their share of it). A stretch's lengths, from the lip on, are grouped where alike (no concentration apart by a
  fiftieth, `Ui::Impl::ALIKE`), at most sixteen (`trace::SLUGS_MOST`; the most alike neighbours joined), each a slug
  of its own liquid along the stream's path (`OpticsTube::Slug::layer`, Stage 96's bands): one body, no seam. A
  drop is its own; a breaking stream's drops the group's at their row; what stands out over a lip or hangs at a
  tip, `leaving`.
- **The frame's clock**: what is in the air is drawn at the lab's ticks plus what the frame owes it (`owed`, Stage
  117; nothing while paused or a speed's change): each bit's time since it left, and a breaking stream's drops'
  clock.
- **Bands** (`optics_scene.cpp` `bands_of`): each top at the level of the surface's own shape (`contents::lying`
  with the surface's `Liquid`); a band's middle between its bottom and its top, the lowest's bottom the floor's or
  its top where that is lower.
- `%.0f` for the five counts.

## What was measured

- `ui: a layered vessel poured by hand: its stream is the layer at its lip ...` (new): the layered beaker poured by
  hand into the empty one, every frame: the stream the green's liquid row (within 3 % of the beaker's top band's)
  for 122 frames, then 12 in which it has bands (at the lip the bluer, furthest down the greener), then the blue's
  for 192; never back; 61 drops seen, all the blue's; O1 every frame. Before: the stream was neither (the mixture).
- `ui: what is in the air falls at the frame's clock ...` (new): at 1/45 s frames, the blue's front down the stream
  frame by frame (past its first centimetre): 0.48, 0.78, 1.23, 1.82, 2.33 cm, each 1.3 to 1.6 times the last.
  Drawn by the lab's clock: 0.65, 0.64, 2.13, 1.54, 1.81 (3.3 times, then 0.72): the case fails there. At 1/60 s
  the same.
- On the GPU (`make pass-cost`, a play of the layered pour, 3-frame shots; the machine at a load of 30): the stream
  the green's colour while the green runs, the blue's front coming down it from the lip, then the blue; the beaker's
  green band thinning at the lip to nothing. The pour 19.5 ms a frame (19.0 before).

## Open

- **The lab's clock moves by whole steps**: the vessel's liquid, its level and what lands in the other move by a
  step, as before (a step's change is small; the stream's features were what showed it).
- **The colour's change down a stream is a few bands** (the layers' boundary is some cells of the column, Stage 47,
  each a liquid): where those cells are thin, its bands are as many.
