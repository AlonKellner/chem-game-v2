# TDD 261: a vessel's layers painted flat between their own levels

The user's play (2026-12-06): while the GPU's passes compiled, the screen drawn flat (Stage 244's OFF path) showed a
vessel's two layers "unbound", stretching without end above and below the vessel, and Godot printed
`Invalid polygon data, triangulation failed` (`canvas_item_add_polygon`) every frame.

## 1. What was found

- `ui_flat.cpp` (`paint_flat`) paints a layered vessel's liquids from the scene's band table (`BANDS_ROW`: a count,
  then each band's set, bottom and top). The table is the tracer's (`band_in`, `optics_pixel.glsl`): it looks a
  place's band up by its level, so the lowest band's bottom is written as −1e9 and the top band's top as 1e9: no end
  (`optics_scene.cpp`, `bands_of`). The flat painter took them as heights: polygons a billion centimetres tall (on
  the screen up to 5.9e9 px), the sixteen steps along each collapsing to one point in single precision, which Godot
  cannot cut into triangles. Its surface line was drawn at the top band's top, a billion centimetres up.
- A vessel need not be layered to have a band table: one band (no end either way) is written wherever the scene
  bands a vessel, so eight benches showed it when painted flat (ammine, battery, complexes, divider, layers, rates,
  seed, sides).
- The flat painter also added the floor's height to the bands' levels, which the tracer reads over the vessel's base
  (as `glass::Vessel::level` gives them): its layers' boundaries sat a floor's thickness high.

## 2. The change

- Each band painted between its levels over the base, clamped to the sediment's top and the liquid's
  (`g->level`): the ends that are none become the vessel's own.
- The surface line at the liquid's top, layered or not.
- A part thinner than a quarter pixel on the screen is not painted (no area to cut into triangles).

## 3. What was measured

| Check | Result |
|---|---|
| `test_flat.cpp`: oil poured onto the blue solution, painted flat | layers from y 662.8 to 681.5 (main: to 5.9e9), stacked with no gap or overlap; every polygon on the screen, each with an area |
| `test_flat.cpp`: every bench painted flat (79, in four parts) | every polygon drawable; main's code fails eight benches |
| Digests, records, sessions | as they were (the picture drawn flat alone) |

## Open

- A turned vessel's layers are painted across its axis, not level in the room (the flat drawing's approximation since
  Stage 244, as its single liquid is).

## What was done

| Phase | Work | State |
|-------|------|-------|
| 261.1 | The cause; the bands clamped, the surface at the liquid's top, thin parts left out; the tests | done |
| 261.2 | Docs; the commit gate; play-ready; the pre-land; the user's look | done (signed off 2026-12-06) |
