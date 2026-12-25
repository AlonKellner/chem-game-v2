# Stage 1293: a salt's glow follows the flame's heat

The second half of inbox question 1259's plan (`docs/TDD_1275_FLAME_EDGES.md` §1.5, fix 1). The user's look at Stage
1222: "their edges look too sharp, especially in dim lights and with the salts". Stage 1275 built the display's half
(the shoulder, Bezold-Brücke) and found the edges as sharp as before: the salt's light itself fell some three decades a
millimetre, because it was spread as the mantle's reaction sheet is (§1.3, cause 2). This stage gives the salt's light
its own field. Flames are named by their position in the blind strip (1st to 8th), never by their colour.

## 1. Design

- **One law for what glows by heat** (`thermal`, `src/flame_solve.cpp`): an emitter's density times the Boltzmann
  factor of its light, exp(-hc/(lambda k T)) over its value at 2000 K, at the gas's temperature (a methane flame's
  measured one by its mixture, Stage 535's, falling to the room's at a cold wall). The soot's channel was already this
  law at 0.6 um (Stage 313); it is now written once, and the soot's bits are as they were.
- **The fifth column, `GLOW`**: the burner's stream glowing by the same law at sodium's 589 nm, its density the gas's
  density times its share of the gas (the mixture fraction Z: the stream's share, conserved, carried and diffused as the
  solver carries it). A salt fed through the burner (Stage 1222: a photometer's feed through the bore) rides that
  stream, so wherever the stream is and the gas is hot its atoms glow: inside the sheet (hot products of the inner
  cone), across the outer mixing layer, up the plume. Its cycle's harmonics as the other channels' (Stage 314); a
  Meker's merged gas as its hot gas's (Stage 595).
- **What stays**: the flame's own chemiluminescence (CH*, C2*, the mantle's light) in the reaction sheet, its window in
  ln phi times its scalar dissipation, as before; the metals' lines and their brightness (Stage 1222: Planck's law times
  each line's equivalent width where the column is the most, each pixel's share of it as its column is of the most).
- **Its box**: the solver's box reaches where the glow's column passes 1e-5 of its most, as well as where the others pass
  1 % of theirs (a sodium flame at 1 % is some 570 display whites: cut at 1 % its edge would be a step of five whites).
- **On the screen**: a salt's light is a body of its own over the flame's box (`flame_glow`, in front of the flame's own),
  its field the flame's, its channel the fifth; the pass reads four channels a cell (a vec4), so the scene writes that
  body's field with the fifth in the first's place (`optics_layout::FIELD_GLOW`). The flame's own body, one layer with
  its soot and inner cone (the inbox's q359 A), no longer carries the metals' light.
- **Every rung solved again** (`SOLVER_REVISION`; `make flame-fields` on the runners, once).
- **The edge's width** (`data/simplifications.json` "flame_salt_edge"): no measured profile across a seeded flame's edge
  with the air was found. Thorin, Paiva and Schmidt 2023 (Anal. Chem. 95, 1140; its full text read) image atomic
  potassium within a nitrogen-shrouded flat flame, within 14 mm of the axis of an 18 mm flame: no profile crosses its
  edge with the air. Declared from the law: a 2.1 eV line's light falls a decade for some 300 to 400 K near 1800 to
  2200 K, so about a decade a millimetre across a Bunsen's mixing layer of a few millimetres; held within 0.5 to 1.5.

## 2. Tests (limits set before the numbers were read)

`native/tests/game/test_salt_glow.cpp` (the screen: the flames bench, a loop's drop of sodium and of barium, the view at
2x its first view and at rest, the row 200 px over the burner's mouth; the flame's own light the truth less the wall's,
the shown light through Stage 1275's display) and `native/tests/game/test_flame_glow.cpp` (the Bunsen's field at its
valve wide open and half open, at half its box's light's height). The screen's test builds on Stage 1275's tip and was
run there first (`run/stage-1293-tip`); the field's needs the fifth channel.

On Stage 1275's tip the screen measured 2.894 px a mm (view 4.93x). The view must be at rest and its scene made at it
before `Ui::eye_deg_per_px` is read: read before, it is the scene's last view's (the test's first runs read 0.59 px a mm,
the bench's first view's).

### The numbers (run/stage-1293-tip/10650def6 before, run/stage-1293/0af7f17cb after; 2.894 px a mm both)

| | before: decades a mm | before: shown 90-10 % | after: decades a mm | after: shown 90-10 % | limit |
|---|---|---|---|---|---|
| sodium, lit | 1.77 | 4.41 px | 1.08 | 3.75 px | 0.5-1.5; >= 3 px |
| sodium, 1 % | 1.77 | 1.48 px | 1.08 | 1.85 px | 0.5-1.5; >= 3 px |
| barium, lit | 1.77 | 2.04 px | 1.08 | 2.17 px | 0.5-1.5; >= 3 px |
| barium, 1 % | 1.77 | 1.62 px | 1.08 | 2.26 px | 0.5-1.5; >= 3 px |

The field (`test_flame_glow.cpp`): open 1, the glow 1 % at 4.95 mm, the mantle's at 5.15 mm (fails: the glow's reach
past the mantle's); 0.87 decades a mm (holds). Open 0.5: 0.5 decades a mm, the glow's 1 % at 9.75 mm past the mantle's
9.55 (holds).

The light now falls at the declared rate; its shown edge stays under 3 px. At 1 % the light is 2000 to 4000 room whites
at its most, and the display's 90 to 10 % ramp spans some 0.7 of a decade of it: a decade a millimetre is 2.7 px at this
view, so the shown edge is under 2 px whatever the field does.

### The look (8 flames by position, the bench's first view, lit and at 1 %)

The edges do not look soft. Before and after are alike at every position; the row profiles overlap. At the bench's first
view a millimetre is 0.59 px, so a decade a millimetre is under 2 px of light and the display's ramp under 1 px.
Potassium's flame at 1 % turned lilac (its light now shows beside the burner's blue: `test_flame_colours.cpp`'s
known-wrong check fires to be taken off).

### Regressions owed if the stage goes on

- `test_flame_floor.cpp` (Stage 648, light in most of the box's rows; a narrow flame's box under a body): the glow's
  box, at 1e-5 of its most, is taller than the plain flame's light, and under a body it passes the body's bottom.
- `test_flame_colours.cpp`: potassium's known-wrong check (an improvement: off the list).
