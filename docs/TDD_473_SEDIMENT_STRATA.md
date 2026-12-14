# TDD 473: a sediment as strata

T-LIQ-20 (`docs/roadmap/ROADMAP.md`). The user, 2026-12-14, at Stage 316's sign-off: "What differentiates a cone from a
flat solids layer? How can we generalize that concept? It might be a new layer"; then "stirring could cause a cone to
form as well, right?" (Einstein's tea leaves); at Stage 457's sign-off, "proceed".

## Phases

| Phase | What | State |
|---|---|---|
| 0 | What a sediment is today, what makes a cone or a level, the scope (the user's choice: shapes first) | done |
| 1 | The shape (`contents`): a pile its own size at its slope where it arrived (its apex off the axis, its base no wider than its height over its slope, clipped by the walls), on a level; held to its volume | done (contents tests on the runners) |
| 2 | The lab: a sediment's strata (`Item::strata`, saved): each deposit's bulk, footprint (a point across the floor, or rain) and slope; arrivals (a spatula's tip, a stream's landing, a cloud's rain); like neighbours merged | |
| 3 | The stack's surface: a level and one pile over it (rain drapes a pile with a slope and buries one without); the lab's levels and pours read it | |
| 4 | Tea leaves: as a swirl slows, what lies with a slope is swept to the middle, a mound at its repose; a sludge stays level | |
| 5 | The picture: the pile's apex off the axis in the per-pixel source and the truth (one value a body); the flat view | |
| 6 | Records (a behaviour change: levels over a sediment move), `pass-ab`, the look | |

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

## The user's choices (2026-12-14)

- **Shapes first**: each deposit's footprint and slope, saved; one colour for the whole sediment, as today. Colours by
  stratum and each stratum's own amounts are later stages.
- **The tea leaves gather as the swirl slows**, from the liquid's turning the lab keeps (Stage 32's swirl and its
  decay), not only once it is still.

## The design

**A pile its own size.** Today the pile's base is the whole cut: a spatula's few grains are drawn as a wide, low cone
over the floor, at whatever slope their volume gives, steepest only when there is enough to reach the walls. A pile at
its slope s (tan θ) holds V = π h³ / (3 s²) standing free: h = (3 V s² / π)^(1/3), its base h / s across. So a small
dose is a small steep cone where it landed; as it grows its base meets the walls and is clipped by them, and past that
it is today's flat section and pile. Its apex is where its grains arrived, across the floor (u, −1 to 1 of the
floor's half width), held in from the walls by what its base needs.

As built (phase 1): `contents::lying`'s pile has a base of min(the cut's, its height over its slope) and an `apex`
(−1 to 1 of the room its base leaves between the walls, along the level's line). The upright picture already drew a
heap its own size (`optics_scene.cpp`: r = ∛(3V / (π s)), a cone until it reaches the wall); the lab's levels and the
traced pass (`lie[23..27]`, the pile's middle among them) read `lying`, whose pile was the floor's: they now agree.
Stage 30's test of "a low cone across the floor" now holds the cone at repose.

**Where arrivals come from in the lab** (read for phase 2). Since Stage 316 what a vessel gains in a liquid is born
held up and settles out of its cloud (Kynch's zones, `settle`), a precipitate's and a tipped powder's alike; what a
bench lays out lies at once (`lying_m3` −1). So a footprint is kept with what is held up until it lies: a gesture's
landing (a spatula's tip, a stream of a powder) a point where its grains are coarse (they fall as a clump, faster than
they spread), rain where they are fine and cohesive (they cloud, as a precipitate born through the liquid does).

**Strata** (`Item::strata`): each deposit its solids' bulk (m³), its footprint (a point at u, or rain over the floor)
and its slope (its solids' repose, a powder's; a sludge's none). An arrival adds to the top stratum where its
footprint and slope are the top's, else stacks a new one; a stack of more than a few merges its lowest into a level
base. What leaves (dissolved, reacted, scooped) leaves from the top down. The sediment's total is the cell's, as
today: the strata apportion it.

**The stack's surface**: a level and one pile above it. Rain onto a pile with a slope drapes it (the level rises
under it, the pile's height the same); rain with none buries it (the level rises, the pile above it shorter). Points
at two places merge into one pile at their volumes' mean place (§20). The lab's levels (what a pour leaves, what is
under the lip) read the same surface.

**Tea leaves** (Einstein 1926): while the liquid turns and slows, the floor's boundary layer runs inward, carrying
what lies loose to the middle; what lies with a slope gathers there into a mound at its repose, at a rate the
swirl's decay sets; a sludge of no slope is carried level.

## Open

- Coordination: Stage 468 (the centrifuge, another session) reads 316's `settle` and `zones_of`; a stratum's settling
  goes through them.
