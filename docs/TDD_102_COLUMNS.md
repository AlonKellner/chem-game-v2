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

### The scale follows the bench (the user, 2026-12-01)

Glass was drawn at one fixed scale (11.75 px a centimetre, the user's Stage 71 rule) while a bench of more rows drew
its squares smaller: on Torricelli's bench of 40 rows the jar was drawn 2.7 times its footprint, and a person's
click on it was put down off its own place (a tutorial's "not now"). Asked, the user chose **"Scale follows
bench"**: a bench is drawn at its square's share of 40 px (`Ui::Impl::px_scale`, exactly 1 on the lab's 15 rows),
its glass at `glass_px_per_cm` (11.75 times it), the other things' own sizes (`size_of`), a vessel's lift over a
burner or a balance, an inverted vessel's gap, the tubing's and the optics' centimetre (`OpticsRoom::px_per_cm`). The
smaller fixed sizes drawn on a thing (a cap, a stopcock's handle, a lamp) are not yet scaled: Stage 134's.

Then: "The scale of the bench should be larger, at least 100 cm in height, preferably more"; asked which benches,
**"Every bench"**; "Perhaps some experiments are allowed different scales, I'll allow it"; "Specific benches are
allowed to be smaller, but it's never the default". That is **Stage 134** (GAME_SPEC §13: a taller bench), its own
stage: every bench file, the reference pictures, the person-paced plays.

### The experiments (phase 102.2)

- `torricelli` ("Torricelli's tube", 40 rows): a bell jar, a dish of mercury standing in it, the barometer laid down
  through its neck with its foot in the dish, and the jar's closed gauge beside it (its open end in the jar): the
  column falls to 760.7 mm, the jar shut and pumped takes it under 10 cm, the air let back in brings it back.
- `manometer` ("A manometer", 15 rows): a stoppered flask over the burner (the burner under it first: a burner
  brought under a vessel lifts it, and a tubing's end laid in it before is left under its floor), an open U of
  mercury from it, 14 cm in each leg; a fifth of the flame warms the flask's air, and the open leg stands 40 mm
  over the other, its pressure over the room's (133.3 Pa a millimetre).
- The benches' paths are worked out from the glassware's sizes by the bench script (the fillets' lengths, the jar's
  floor, a vessel standing in another at 0.28 of its width).

### The picture (after Stage 109 lands)

Stage 100 found mercury undrawn in a tube (a slug's medium has a liquid's bands; a metal's index is a body's alone,
and a tube's body has none) and as a vessel standing in another vessel's liquid (drawn the outer liquid's colour).
To be designed from the renderer's map (phase 102.3), keeping O4, O9, O15, O16, O32. The map (2026-12-01, by
reading; line numbers drift):

- A metal is a property of a spectra set (its index and k rows, `LIQUID_INDEX_ROW`, `LIQUID_K_ROW`), a body's own
  set its liquids' mean by volume; a metal under another liquid is left out of the mean (`metal_under_liquid`) and
  is a stratum's set (Stage 127: `lie[STRATA_LIE..]`, `lie[STRATA_SETS..]`). `mirror(b)` reads the body's set's k.
  The pass reads a medium's n and k by `liquid_media` (strata head, else the body's core); the truth's
  `trace::Slug` carries n and k each (`optics_trace.hpp`), `k_of` slug first.
- **In a tube**, a metal slug is lost at four places: `ui_compose.cpp`'s tube item takes the largest liquid slug's
  contents alone (one n, k for the body); `optics_scene.cpp` keeps a section's slugs as `(to, liquid)` and merges
  neighbouring liquid slugs (water then mercury: one slug, no surface); a slug's band set has no n or k; the
  shader's `tube_medium` gives 2 or 3 only and `liquid_media` falls back to the body's core (a tube has no strata
  head); the truth gives every liquid slug the body's n and k. Seams: slugs merged by liquid, not by "liquid"; a
  set per slug with its n and k rows (the slug's vec4 has two free slots); a per-slug `liquid_media` beside
  `tube_medium`; the truth's slug from that set.
- **A vessel of mercury within another's liquid**: grouped (`within`, one complex by level), and both tracers carry
  the inner member's k into its core (`member_k`, `k_of`); no line was found where it is lost. To be probed with a
  ray through `test_next_body.cpp`'s `bath()` with a test tube of mercury (candidates: the inner's level `lie`
  for a displaced or brim-full liquid, `core_at` with the root's row, the route taken).
- No test has mercury in a tube, nor a mercury vessel standing in another.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 102.0 | screenshot.gd finds an item the cabinet holds out of sight (`lab::scroll_to` wheels the cabinet; `cg_ui_reveal`; `ChemLab.reveal`), promised to the renderer session | Done |
| 102.1 | Tubing laid holding a liquid, closed ends, ends in nested vessels and in a jar, `head_mm`; save and load | Done |
| 102.2 | The barometer (the room, the mountain, under the bell jar), the open and the closed manometer; experiments; the scale follows the bench | Done |
| 102.3 | The picture: mercury among a tube's slugs, a vessel of mercury within a liquid (after Stage 109): probed, drawn (a tube of two liquids left open) | Done |
| 102.4 | Documents, the commit gate and the pre-land, the user's sign-off ("Approved, land and proceed", 2026-12-01) | Done |

## Measured

- Phase 102.1 (`native/tests/game/test_columns_lab.cpp`, a room at 20 C, a 5 mm bore): the barometer stands 760.740
  mm over its dish (its closed form by the model's density and wetting, 760.746); at 70 kPa 524.928 (524.935); under
  the bell jar pumped to 2.746 kPa, 18.646 mm (18.653), and 760.836 with the air let back in (760.740 before); the
  open manometer on the jar at 84.67 kPa, a head of -125.342 mm (-125.342); the closed gauge at 2.989 kPa, 22.492
  mm (22.499). Saved and loaded, the same digest.

## Found

- **A vessel of mercury within another's liquid is a mirror now.** Probed (`test_next_body.cpp`'s `bath()`, a test
  tube of 10 mL of mercury in a beaker of 150 mL of water, 550 nm, on its axis 2.5 cm up): both tracers carry its
  set's k (4.66) and turn the ray back out of the scene alike (its pass 0.699 from water, 0.652 standing alone, as a
  metal's reflectance from the denser medium is less); the truth's pixel there is 0.215 (alone 0.214), the water's
  beside it 0.683. Stage 100's finding (its bulb, and such a tube, the water's own colour) does not hold since Stages
  127 and 109; what is left of the picture's gap is mercury in a tube.
- **A tube whose liquid is mercury is drawn as the metal.** Probed on the screen's own scene, by the truth's rays and
  colours across each section: the manometer's U (15 rows), 0.27 to 0.51 in its mercury against 0.69 in its air; the
  barometer on Torricelli's 40 rows, 0.50 down its column (two pixels wide) against the glass's 0.70 beside it; the
  thermometer's stem in the hot beaker, 0.47 to 0.60 at its thread (0.3 mm, under a pixel) against its glass's 0.67 to
  0.70, and 0.48 and 0.61 within the water against the water's 0.70 (Stage 100 found the water's own colour there). A
  tube's body takes its largest liquid's contents, and these hold one liquid. So phase 102.3 changed nothing.
- **A vessel's footprint is no measure of it**: a 50 mL beaker stands on 2 x 6 squares, a bell jar stood on 3 x 7
  (Stage 101's default for anything over 100 mL); the jar's is 5 x 8 now, its 15 x 25 cm.

## Open

- **A tube holding mercury and another liquid** (water over mercury in a U) is drawn by its largest liquid's medium
  alone: the scene merges neighbouring liquid slugs and gives a section one index and k (the renderer's map, above,
  names the seams: a set per slug, a per-slug `liquid_media`, the truth's slug from it). No instrument of this stage
  holds two liquids.
- **The smaller fixed sizes drawn on a thing** (a cap, a stopcock's handle, a pump's lamp, a burner's flame) are not
  yet at the bench's scale: on Torricelli's 40 rows they are drawn at the lab's. Stage 134's, with every bench.
- **A column of mercury let fall from rest over the air under it stalls the closure.** A U of tubing (5 mm, or 3
  or 4 mm) whose mercury starts all in one upright leg, over the air in its bend and its other leg, both ends open:
  the first step does not end (the core alone: `test_tube.cpp`'s helpers, a path (0, 0.20) (0, 0.40) (0.15, 0.40)
  (0.15, 0.02) (0.21, 0.02) (0.21, 0.40) m with 1 cm bends, mercury from 0.80 to 1.10 m along it). Started
  straddling the bend (from 0.77 m) it settles, after three halved spans and two misses in its first step; from
  0.75 m at once. A sample: `close_group` halved to its eighth, each half's `close_pressures` in `close_nested`
  (three nodes, gas, mercury, gas: each node's root-finding inside the one before, two hundred a level), each
  evaluation an interface's rate root-found again (`interface_rate`, `stretch_drive`, `curved_friction`). Not
  found: why that solve does not close. A budget of evaluations a solve (50 000, three times any test's) only made
  the step minutes long (each evaluation slow, each half a solve of its own): taken back. The instruments start in
  balance (the barometer has no air under its mercury; a U's mercury in its bend), and the bell jar's gauge is the
  closed one: an open manometer on a jar pumped far down would draw its mercury over its top into this state.
