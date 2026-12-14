# TDD 487: what is held up coloured by its own solids

T-LIQ-20's follow-on (GAME_SPEC §11 A sediment's strata coloured; TDD 476's Open: "what is held up is the vessel's
mix"). Stage 476 coloured each stratum of a sediment by its own solids; the haze and the flocs over it stayed the
colour of all the vessel's solids mixed. Copper hydroxide's blue cloud settling over copper oxide's black heap was drawn
greyish blue, the heap's black in it. The user's choice (2026-12-14): this stage next, picture only.

## Phases

| Phase | What | State |
|---|---|---|
| 0 | What the haze's colour is today; what is held up of each solid | done |
| 1 | The scene: what is held up its own set (its strata's table's cloud key); the per-pixel source and the truth | done |
| 2 | Records (none move: a cloud of the whole's mix is keyed 0, traced as it was), the look | done: signed off by the user, 2026-12-14 |

## Phase 0: the haze's colour today

- **One solids' row a vessel** (`SOLID_ROW`, Stage 457's remix under its liquid), read by `shade_layer`, `slot_does` and
  the truth for a layer's haze (`haze_colour`, `diffused(haze, scatter)`) and for what lies alike. Stage 476 gave a ray
  that ended in the sediment its stratum's set (`sediment_set`, how = 3 + its key); every other layer kept the
  vessel's own.
- **What is held up of each solid** is the lab's own reckoning since Stage 476 (`follow_strata`): each solid's amount
  less what the strata hold of it (what newly lies arrives of that). Stage 316's `suspended` is one share of all of
  them; the strata's total is what lies, so the two agree in sum.
- A layer that is solid and haze at once does not mix them: `shade_layer` sends the haze's light by (1 − solid), the
  solid's by solid. So the cloud's colour is wanted only where a layer is none of it its sediment.

## Phase 1: as built

- **The scene** (`optics_scene.cpp`): where a vessel keeps strata and holds some up, its cloud's mix is each solid's
  volume less its strata's; coloured as a stratum is (`add_powder`, `wet_powders`: by mass, a 1024th a share), keyed
  as one (0 alike its own set to a millionth; else a set of its own, a copy with its solids' rows theirs, shared with a
  stratum of the same colour). Its key at `SEDIMENT_CLOUD` (19) of the strata's table, which is written where any key
  is not 0 (its parts' count 0 where its sediment is not drawn by strata).
- **The per-pixel source**: `cloud_set(body)` reads it. `sediment_set(body, how)` gives a layer with how under 2.5
  (met, none of it in the sediment) the cloud's set; `layer_at` gives one with haze and no solid the cloud's set (a
  layer straight on); `slot_does` asks by its `bent` (traced: its slot's how; straight: 3 where any of it is solid).
- **The truth** (`optics_reference.cpp`) asks `sediment_set` the same way: traced, 3 + its stratum where it ended in
  the sediment, else 1; straight, 3 where its layer is solid, else 1.
- **A cloud of the whole's mix** (strata built of what rained, the common case) is keyed 0: its rows, its table and its
  signature are what they were.
- **Copper hydroxide made over copper oxide lying** (`test_strata_lab.cpp`), a second after: 61 % of the solids held up,
  all of it hydroxide (the oxide one stratum, a point). Its solids' row 450 nm over 650 nm 3.81 against 3.35 for the
  whole; the truth in the cloud over the heap (0.073, 0.516, 0.715) linear RGB, against (0.068, 0.287, 0.384) coloured
  by the mix.
- **Against 476** (`make pass-ab BASE=40c580054 WHOLE=1`, 228 marks of 13 plays, double and single): the same bits but
  the bench's infrared mark in single precision (9 pixels, none visible, the worst 1.26), the mark TDD 476 found
  varying run to run. The work 1.003 of 476's (tubes 1.008: `layer_at`'s read of the cloud's key where it has haze).

## Open

- The haze's strength is still its share of all the solids' cross-section (`held_up × Σ particles`), not the cloud's own
  grains': a cloud whose grains differ from what lies shades by the mix's grains.
- A sample half on the sediment's edge (0 < solid < 1, straight on) takes the vessel's own set for its haze.
- The flat tier (`ui_flat.cpp`) draws it in the vessel's one colour (TDD 476's Open).
