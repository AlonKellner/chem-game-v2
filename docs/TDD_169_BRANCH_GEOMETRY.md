# TDD 169: A later branch kept as geometry (Stage 169)

GAME_SPEC §12.2, §12.3. The roadmap's T-REN-3, its Phase 1 (`docs/TDD_167_RECOLOUR.md`: the study and the plan);
R-GPU-5. The user, 2026-12-04: "proceed to the next phases".

## 1. What was there

A ray's walk (`ray_met`) has up to three legs (Stage 109, 133): its own; the first clear surface's mirror (leg 1); and a
later branch (leg 2: a beam's the strongest of each body's, a correction's drawn by its share), walked from inside the
body whose surface turned it. Each leg's light was worked out where it was walked (`ray_shade` of the leg, times the
wall where it landed) and added, by its share, to `mlit` of the slot of the body that turned it: light, at the ray's
wavelength. A beam kept that light at its four nodes (`mlit0`, `mlit1`), so a beam kept across a change of colour showed
its reflections as they were; and so a bending body's colour tag was in its shape tag (`optics_scene.cpp`, Stage 133):
a clear vessel whose liquid changed colour traced all its beams again.

## 2. What the legs meet (measured: `LAB_RECOLOUR_LEGS=1`, the study of Stage 167, every eighth pixel)

| Bench | Mirror legs a ray meeting no body (their share of the light) | meeting a body | Later branches a ray meeting a body (their share) | Later branches meeting first the body that turned them, of all | meeting that body again past it |
|---|---|---|---|---|---|
| the stir at 12 s | 0.915 (5.7 %) | 0 | 0.902 (13.3 %) | 40,969 of 41,271 | 0 |
| the flask at rest | 0.912 (6.1 %) | 0 | 0.878 (15.6 %) | 35,392 of 36,457 | 0 |
| Le Chatelier's tubes | 0.916 (6.2 %) | 0 | 0.907 (12.1 %) | 20,787 of 21,746 | 157 |
| the titration | 0.881 (5.1 %) | 0 | 0.870 (10.3 %) | 22,597 of 22,611 | 0 |

- **The mirror (leg 1) meets nothing**: it shows the room, which no colour of the lab's changes. It stays light.
- **A later branch (leg 2) meets the body that turned it**, first, in all but a few: its light is that body's doing on
  what comes from beyond it (the wall where it lands; the few bodies after: none in 99 % of the branches, one to three in 14 % where
  tubes stand in a bath).

## 3. Design

- **`RayMet` keeps its later branch as geometry** (`bgeo`, `bat`, `bown`, `bslot`, `bstale`): its share (what it stands
  for: the strongest's for a beam's ray, all the later shares over the drawn one's for a correction's), the pass and
  chord of the body that turned it where the branch first met it again, where and how it met it, what its glass took in,
  and what it brings from beyond that body (light: the wall where it lands and what it met after, which no colour of
  that body changes). Where the branch met another body first, all of it is from beyond (`bown` 0).
- **`ray_shade` colours it** at the slot of the body that turned it (`branch_light`: by its share, that body's doing on
  what comes from beyond, `slot_does`, the one place a slot's light is worked out for `ray_shade` and a branch). For a
  ray traced and read at once (a correction) this is the light it was: the same composition, reordered.
- **A beam keeps it at its nodes, for each of its two records** (`bshare`, `bown`, `bpass`, `bchord` squared, `bbeyond`
  at each node; `bat` once): twelve vec4s more (`KEPT_BEAM` 29 to 41, `KEPT_VECS` 30 to 42, `CG_OPTICS_KEPT_VECS`), read
  between the nodes as the beam's other numbers are, and coloured where it is read (`beam_shade`).
- **A bending body's colours are out of its shape tag** (`optics_scene.cpp`): a change of colour alone traces none of
  its beams. What other bodies' reflections meet of it stays in their signatures of what stands behind them.
- **A guard** for a branch that met its body again past its first meeting (0.7 % of the branches where tubes stand
  in a bath; none elsewhere): its beam keeps that body's colour signature (`IDS` y) where it was traced (the route's vec4 w, the
  body in the span's w), and is traced again when it differs.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 169.1 | What a reflection's legs meet (`OPTICS_BRANCH_HOOK`, the CPU's alone; the study's `LAB_RECOLOUR_LEGS`) | done (§2) |
| 169.2 | `RayMet`'s later branch as geometry; `slot_does`, `branch_light`, `ray_shade_from` | done |
| 169.3 | The kept beam's branches as geometry at its nodes; the guard | done |
| 169.4 | A bending body's colours out of its shape tag | done |
| 169.5 | The pass on the GPU: the frames' cost, O4 | done (below) |

## Verified

- `test_kept.cpp` (Stage 169): the largest vessel's liquid eight times as dark and nothing else: no beam traced again,
  O12 within it, and every pixel's colour within it that of the pass with nothing kept (0 apart; on main 2.8e-4, and O12
  fires: the kept branches showed the liquid as it was).
- The reflection, kept, optics, single, walks, cost and recolour entries pass (64).

- **O4 on the GPU** (`make screenshots`): visible pixels per picture 1_set_up 0, 2_decomposing 0, 3_pour_panel 8,
  6_monitor_editor 3, 4_boiling 4, 4_infrared 1, 5_crystals 3, 10_notices 3, 13_debug 3, 14_held 5, 7_chosen 1, the
  rest 0, the worst 14: none more than Stage 136 recorded (5_crystals, 10_notices and 13_debug 4 there, 14_held 6), in
  O4's open range as before.
- **The frames' cost** (`make pass-cost`, windowed, main at fbdcf219 and this stage back to back twice, a machine
  loaded 40 to 53 by other sessions' gates; a frame's mean, ms):

  | Mark | main | Stage 169 |
  |---|---|---|
  | settled | 8.33 | 8.34 |
  | carry | 8.32 | 8.33 |
  | pour | 10.60 | 10.76 |
  | rest | 10.65 | 10.89 |
  | stir | 24.68 | 26.11 |
  | fast | 12.48 | 13.04 |
  | infrared | 9.10 | 9.22 |
  | restart | 11.33 | 12.29 |

  This phase costs what a larger record and ray cost (a kept beam's record 40 % larger, read at each re-read; 1.4 ms
  on the stir, whose vortex grows through the mark: its geometry moves at every frame, so nothing is saved there). What
  it gives is the reflections' colours and the ground the next phases stand on (T-REN-3, Phase 2: the corrections).
- The commit gate (core, the fast tier, the Godot suite, goldens unchanged); the optics' entries of the long tier
  (175, `LAB_SPARSE=3`).

## Open

- What a mirror or a later branch meets of *other* bodies is light, as it was: their colours are in the reflecting
  body's signature of what stands behind it, which traces its beams again (Stage 133), as before.
