# Stage 985: a thermometer's stem lands as it stands

SM1 on main (the walk of bc1bd1ebc, run 51288979723; again on 7fc09ec39): `thermometer` 3 and 5, three rows each, the
stem drawn faint (as it stands) and then solid (in hand), or back, in one frame, at lab time held (steps 3 and 5).

## The cause

A stem has two pictures (`ui_compose.cpp`, the tubings' loop):

- **As it stands** (the lab's, Stage 100): its foot in the vessel it stands in as far as the rim (`a`: the vessel,
  its port and rim), the rest lifted to its tubing layer (`FIRST_LAYER`, 2) by a bridge.
- **Held** (in hand, rising out, going in): straight from its bulb, on the bulb's layer, unlifted, traced within the
  vessel.

Each was right where it is used, but the change between them came in one frame, three times:

| When | Why |
|---|---|
| A landing's end (`going_in` false once the bulb is where it stands) | held, then as it stands |
| A click's press on it (`carrying` set at the press: `rising_out` though it had not moved) | as it stands, then held |
| That click's release | held, then as it stands |

## The fix

- `rising_out` asks that it has moved: `risen > 0`, or its bulb drawn off its place. A click that does not move it draws
  it as it stands.
- On its way down into what it stands in (`going_in`, with the lab's `a` its vessel), it is drawn as it will stand: its
  foot in the vessel as far as the rim *less what it has still to come down*, the rest lifted by that share of its
  layer's lift (`lift`, the share of the foot that is in; the rest's depth and the bridge alike). At its landing's end
  the share is 1: as it stands, the same picture.

## Tests

| Test | What |
|---|---|
| `thermometer ui: standing in a beaker, clicked ... (Stage 985 ...)` | the stem's sections are the same at the press, held down a third of a second, and at the release (fails on main) |
| `chem_tool smooth thermometer` (runner, run 51369268128) | SM1 holds (six rows on main) |

No digest moves (the screen's picture only); no record names these rows (`bench/smooth/thermometer.json` is empty:
the rows were main's).

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The cause by probes on the runners (the stem's state each frame at the rows) | done |
| 2 | The fix, the click test, the walk | done |
