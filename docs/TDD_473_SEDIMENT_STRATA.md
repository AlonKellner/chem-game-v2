# TDD 473: a sediment as strata

T-LIQ-20 (`docs/roadmap/ROADMAP.md`). The user, 2026-12-14, at Stage 316's sign-off: "What differentiates a cone from a
flat solids layer? How can we generalize that concept? It might be a new layer"; then "stirring could cause a cone to
form as well, right?" (Einstein's tea leaves); at Stage 457's sign-off, "proceed".

## Phases

| Phase | What | State |
|---|---|---|
| 0 | What a sediment is today, what makes a cone or a level, the scope (the user's choice) | in progress |

## Phase 0: what a sediment is today

- **The lab** (Stage 316): a vessel's sinking solids are one pool in its cell; Kynch's zones say how much lies
  (`Item::lying_m3`), how much is held up in the cloud (`cloud_m3`) and the bed's packing (`bed_share`). Which solid
  lies where is not kept: the cell's solids are one mixture.
- **The shape** (`contents::lying`): a flat section up to `solid_level` and one cone on it, its base the whole cut,
  centred on the vessel's axis, its slope `REPOSE` (0.7, 35°) or, a sludge of flocs, none (Stage 316's sixth look).
- **The picture**: the sediment one medium, its colour the solids' rows mixed by mass (`SOLID_ROW`; Stage 457 its
  wet colour under a liquid), its bulk the solids over their packing.

## What makes a cone or a level

Not the solid, but two things:

1. **Where its grains arrived** (the footprint): a point (a spatula's tip, a stream off a lip, a crystal dropped),
   or everywhere at once (rain out of a suspension over the whole floor), or swept to the middle (a swirl spinning
   down: the floor's boundary layer, slowed by friction, runs inward and carries what lies there with it, Einstein
   1926, the tea leaves).
2. **The steepest slope the deposit holds**: a dry powder's angle of repose (some 30–40°, a few degrees less under a
   liquid); a sludge's yield stress against its buoyant weight, tan θ ≈ τ_y / (Δρ g h): a fresh floc sludge's near
   none, so it flows level; a draining cake's growing.

So a sediment is a stack of deposits, each a stratum as a liquid's layers are bands (Stage 47): its solids (its
colour), its packing, its slope's limit, and its shape (the footprint relaxed to that limit, the walls clipping it).
A point a cone; rain a level; a stream landing off the axis a cone where it lands; rain over a cone draped over it
and, with no slope, filling around it; a swirl's mound at the middle (a powder's at its repose, a sludge still level).

## The scope (to be chosen)

Three layers each stage could take:

- **Shapes**: each deposit's footprint and slope (saved: where it arrived, how steep it holds), the stack's surface
  from them; the tea leaves' sweep while the liquid turns. One colour for all, as today.
- **Colours**: each stratum drawn in its own solids' colour (a row a stratum, as the bands: sand under a blue sludge,
  copper oxide's black over copper hydroxide's blue in the copper cycle). The shader's cost (a new loop per pixel).
- **Amounts**: each stratum's solids kept in the lab, so what dissolves or reacts takes from the top stratum first
  (today the cell's solids are one pool; the kernel's amounts stay one, the lab apportioning them).

## Open

- Coordination: Stage 468 (the centrifuge, another session) reads 316's `settle` and `zones_of`; a stratum's settling
  goes through them.
