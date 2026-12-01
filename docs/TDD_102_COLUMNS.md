# TDD 102: Columns of mercury (Stage 102)

GAME_SPEC §13 ("Columns of mercury"), §12.3 (mercury drawn in a tube and within a liquid). Of the plan the user
approved on 2026-11-28 ("Stage 102: columns of mercury"), narrowed by the user on 2026-12-01: a Torricelli
barometer and U-tube manometers (open, and closed as the bell jar's vacuum gauge); the renderer's two gaps for
mercury fixed in this stage; no inertia (columns settle without swinging). Not built: the eudiometer and trough,
the McLeod gauge.

## Design

### No instrument of their own

The core already stands a column of liquid in a tube closed at its top over a dish (Stage 95: water's 10 m;
mercury's 760 mm under Torricelli's void, its vapour in it; Stage 101: 525 mm at 70 kPa) and a U of liquid between
two pressures (Stage 95: `rho g dh`), the ends' pulls (Stage 100) included. So the instruments are glass tubing
(Stage 97) laid holding a liquid with an end closed, and the experiments' benches lay them:

- `tubing {..., fill: [{species, from_cm, to_cm}], closed: ["a", "b"]}`: each fill a stretch along the path (cm
  from its first point) holding that liquid at the room's temperature, supplied as the tubing's air is; the rest the
  room's air. A closed end is joined to nothing (a thermometer's stem's top is one); it stays so as the bench
  changes (ends follow the bench: a closed one is not looked at again). Saved and loaded.
- **Ends in nested vessels**: an end within a vessel that stands in another (a dish in a bell jar) is in the
  deepest vessel whose hollow holds it; an end within a bell jar's own hollow is in the jar's air. A tubing passes a
  jar's neck as it passes a stopper (bored for it).
- **`head_mm`**, a tubing's: its liquid's surface toward end b over its surface toward end a, where one column of
  liquid has a surface toward each end.
- A barometer's bench is taller than the lab's (more rows; a square stays 3.4 cm and is drawn smaller).

### The picture (after Stage 109 lands)

Stage 100 found mercury undrawn in a tube (a slug's medium has a liquid's bands; a metal's index is a body's alone,
and a tube's body has none) and as a vessel standing in another vessel's liquid (drawn the outer liquid's colour).
To be designed from the renderer's map (phase 102.3), keeping O4, O9, O15, O16, O32.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 102.0 | screenshot.gd finds an item the cabinet holds out of sight (`lab::scroll_to` wheels the cabinet; `cg_ui_reveal`; `ChemLab.reveal`), promised to the renderer session | Done |
| 102.1 | Tubing laid holding a liquid, closed ends, ends in nested vessels and in a jar, `head_mm`; save and load | |
| 102.2 | The barometer (the room, the mountain, under the bell jar), the open and the closed manometer; experiments | |
| 102.3 | The picture: mercury among a tube's slugs, a vessel of mercury within a liquid (after Stage 109) | |
| 102.4 | Documents, the commit gate and the pre-land, the user's sign-off | |

## Measured

## Found

## Open
