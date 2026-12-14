# TDD 473: a sediment as strata

T-LIQ-20 (`docs/roadmap/ROADMAP.md`). The user, 2026-12-14, at Stage 316's sign-off: "What differentiates a cone from a
flat solids layer? How can we generalize that concept? It might be a new layer"; then "stirring could cause a cone to
form as well, right?" (Einstein's tea leaves); at Stage 457's sign-off, "proceed".

## Phases

| Phase | What | State |
|---|---|---|
| 0 | What a sediment is today, what makes a cone or a level, the scope (the user's choice: shapes first) | done |
| 1 | The shape (`contents`): a pile its own size at its slope where it arrived (its apex off the axis, its base no wider than its height over its slope, clipped by the walls), on a level; held to its volume | done |
| 2 | The lab: a sediment's strata (`Item::strata`, saved): each deposit's bulk, footprint (a point across the floor, or rain) and slope; arrivals (a spatula's tip, a stream's landing, a cloud's rain); like neighbours merged | done |
| 3 | The stack's surface: a level and one pile over it (rain drapes a pile with a slope and buries one without); the picture reads it (the lab's pour does not: §20) | done |
| 4 | Tea leaves: as a swirl slows, what lies with a slope is swept to the middle, a mound at its repose; a sludge stays level | done |
| 5 | The picture: a level under the upright heap in the per-pixel source and the truth (`MORE` w, one value a body); the apex on the axis (every point lands there) | done |
| 6 | Records (none: the strata are not digested and no step reads them), the look | signed off by the user (2026-12-14) |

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

As built (phase 2): `Item::strata` (each its solids' m³, `u`, `slope`, `rain`) and `Item::point_m3`/`point_u` (what a
tip brought that has not yet lain, and where it landed), saved (`strata`, `point`, since 473) but not digested: no
step and no reading reads them (phase 3 decides whether the lab's levels do). `cmd_tip` adds to the point (u 0: a hand
over the middle). After each step's settle (`lab_pouring.cpp`, the vessels' loop) `follow_strata` makes the strata
hold what lies (`lying_m3`, or all its sinking solids where all lie): a gain is first what was tipped, as a point
where the vessel is dry or its grains coarse (fine share ≤ ½); then, dry or set out, a point at the middle; in a
liquid holding nothing up, growth in place on the top stratum; else rain (level where its grains floc, at repose
where not). A loss leaves from the top down and turns what is owed to a point into rain (lifted). Like neighbours
merge (two points at their volumes' mean place); past eight, the lowest two become one level rain. A powder
poured from a tilted vessel (`Item::Aloft`) rains for now (Open). Tests: `test_strata_lab.cpp`.

**The stack's surface**: a level and one pile above it. Rain onto a pile with a slope drapes it (the level rises
under it, the pile's height the same); rain with none buries it (the level rises, the pile above it shorter). Points
at two places merge into one pile at their volumes' mean place (§20). The lab's levels (what a pour leaves, what is
under the lip) read the same surface.

As built (phase 3, the picture): `contents::stack_of` makes a vessel's strata (upright) a level and one pile on it, by
the rules above (a burial's level found where the floor round a free cone holds the rain and the level under it,
the pile less by what of it is under the new level); `contents::lying` takes `level_cm3`, the solids lying level
under the pile (`settled` finds the level's height, then the heap over it from there: its peaks' table keyed by its
floor). The scene (`sediment_lie`: what is level as a share of what lies, and the apex, each to a 1024th; a sludge
level as before) and where a stream lands read it. **The lab does not**: its pour reads its solids as a heap at the
middle, as it did (GAME_SPEC §20; the pour under a lip sees the bulk, not its shape), so the strata stay out of the
digest and no record moves. The upright picture's heap (`FORM`, `MORE`: a cone on the axis, a sludge level) is phase
5's: a level under it and its apex off the axis.

As built (phase 5, upright): the upright picture's heap (`layer_at`: a profile from the axis) stands on what lies level
under it: a vessel body's `MORE` w (free on a vessel) is that level's height over the floor (pixels, to a 1024th),
and the heap is `more.w + (form.w − more.w) · max(1 − |x| / more.z, 0)`: with no level, today's to the bit. The scene
reads the strata (`sediment_lie`: what is level, the heap's bulk over it at its repose, a cone until it meets the
wall there); a stack all level is drawn flat, as a sludge. A level that moved counts as a heap that moved (Stage 431's
held heap; Stage 174's rows from its foot). The apex stays on the axis upright: every point lands at the middle
today (a tip, a heap set out, tea leaves), so the one float the body has is the level's; a point off the middle (a
stream's foot, Open) would want one more.

**Tea leaves** (Einstein 1926): while the liquid turns and slows, the floor's boundary layer runs inward, carrying
what lies loose to the middle; what lies with a slope gathers there into a mound at its repose, at a rate the
swirl's decay sets; a sludge of no slope is carried level.

As built (phase 4): in `follow_strata`, while its liquid turns with no stirrer on it (`swirl` > 0, `stirred` off: the
user's "as it slows"), the deposits with a slope on the stack's top (down to the first sludge: one over them holds
them) are gathered a share 1 / `TEA_TURNS` (1, a design value: a cup's leaves gather within a turn or two) of
themselves a turn of the liquid, its speed a solid body's (ω = √(4 E / (m R²)), its swirl's energy over its mass and
its floor's radius): a point moves toward the middle by that share of its place, rain gives that share of itself to a
point at the middle on top; like neighbours then merge. A first try (a share dt / `SWIRL_SECONDS` × √(swirl /
swirl_most) a step) gathered 14 % of stirred sand: the sand lands 3 to 5 s after the stirrer stops, when that rate had
died with the spin-down's 1.5 s; by the turning, the liquid still turns about once a second then. By the turning, 28 % of
2 g of stirred sand (copper oxide, 700,000 grains, in 100 g of water) gathers into the mound: the rest is held up while
the liquid turns (its cloud's top at its level) and lands as the game's spin-down (`SWIRL_SECONDS` 1.5, a design
value: a real beaker turns some ten seconds) ends, as a level bed under it. Test: sand stirred up and left to spin
down lies as a mound at the middle (over 15 % of it).

## O37's colour (CI, phase 1)

Phase 1's gate failed `lab_tests.apart.1` (O37): through the cost play, at pixel (780, 692), the frames read with their
kept beams' parts apart and in place had their history to 1.7e-13 and their proximity the same, but their colour 8e-9
apart (0.67206532107897188 against 0.67206531561340221). The colour shown is history, proximity and the bubbles at the
display's phase (`bubbles_shown`): the flask's fizz (malachite in acid) is drawn on a lattice whose bubbles' edges turn a
tap's rounding into more, and the smaller pile moved this pixel onto one at one frame. O37 holds the state to 1e-12 as
before and the colour shown to a millionth (far under a screen's step), its message saying what differs.

## Phase 6: the look (2026-12-14)

No record moved: the strata are saved but not digested, and the lab's pour reads its solids as before (§20). CI's
gate held every digest, record and golden; `apart.1` (O37) moved to the colour's millionth above. The user looked
(a small dose a small cone, tea leaves as it slows, a heap under a precipitate's level) and signed it off.

## Open

- A point off the vessel's middle upright: the body has no float left for the apex (MORE w holds the level); the tilted
  picture (`lie`) has it. Wanted once a gesture lands off the middle (a stream's foot).

- A powder poured from a tilted vessel's mouth (`Item::Aloft`, solid) lands at its stream's foot: it rains over the
  floor for now; a point at the foot's place is a later refinement (phase 3 or 4).

- Coordination: Stage 468 (the centrifuge, another session) reads 316's `settle` and `zones_of`; a stratum's settling
  goes through them.
