# TDD 114: The pass's cost after Stage 83 (Stage 114)

## The request

Stage 83's ten-tube measurement, owed to chem-game-v2-8d (its requirement 5), found the pass on Le Chatelier's bench
(15 vessels, 7 tubes filled, 3 stood in the 80 C bath) at 52.8 ms a frame settled against 28.8 before Stage 83 (+83 %).
The user (2026-11-29): the renderer's cost first, as a stage of its own, then adaptive steps, then Stage 109. On the
way the user proposed a simplification of a ray's walk, and chose its details:

- a vessel in a vessel makes both one **vessel complex**; one whose rectangle overlaps it too (the user's choice:
  "Stand-in or overlap");
- a ray that bounces within a complex reaches only the complex itself;
- leaving a complex toward the player, a ray reaches only the layers in front; away from the player, only those behind;
- nothing reaches another thing of its own layer;
- a ray reaches each layer once, each complex once, a single complex in each layer;
- two layers hold things: the placed one and the hand's;
- the room's faces are the fallback;
- a mirror shows only the layers in front of it (the user's choice: "Drop it", Stage 78's neighbours beside a mirror);
- a ray may go through a thing on every layer (a limit of two things a ray, proposed, then withdrawn: "that would mean
  transparency is kind of ruined").

For tubing (Stage 96 and after, relayed to 8d): each tubing complex on a layer of its own in front of the placed one;
its first section, into a vessel, joins that vessel's complex; a complex does not cross itself; complexes may overlap,
each on its own layer; tubing passes in front of placed things.

## The design (GAME_SPEC §12.3, "A ray's next body")

- **A complex** (`optics_compose`): glassware (a vessel made to a standard, not a balloon) of one layer, joined by
  standing in or overlapping (each by its turned box), union-found, at most four by how deep each stands, laid
  together in the scene. The head's lie[38] a body's depth; lie[39] a member's `1 + first + 1024 level`, a complex's
  first's `-(n + 8 mirror)`, a body alone 0. A body made to no standard (a stream's piece, a plain cylinder) is an
  endless cylinder bounded by its rows: alone, found by its rows as before Stage 83.
- **The walk** (`ray_met`, the truth's `exact_ray`, one walk in both): from the eye in, each layer once; in each, the
  complex its line meets first and the flat things where its line crosses their planes; heading away, the layers
  behind; turned back (u.z <= 0.05), the layers in front alone, the nearest of each, while it comes toward the eye.
  A body traced in one place of the walk.
- **The signature** (O12): a body's pixels follow the other layers' bodies that share its rows, and its own complex.
- **Two builds**: the tracing passes compiled with `OPTICS_GROUPS` and without; without it, the group's tracer and its
  record are no code, `group_count` is 1, and a complex of one is traced by main's own loop (`trace_one`). The host
  runs the group build over the rectangles whose rays may reach a complex of more than one body (its box grown by
  half its width; `cg_optics.rectangle_groups`, those rectangles first), the plain build over the rest.
- **The plain build on the CPU** (`src/optics_plain.cpp`, `optics_ray_plain`): the reference's preamble without
  `OPTICS_GROUPS`, held ray by ray to the reference's walk (`test_walks.cpp`).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 114.1 | Measured: the ten-tube scene against main before Stage 83, the parts taken apart on the CPU and the GPU | done |
| 114.2 | The history keys: a body's signature by its complex and the other layers (a steaming bath had kept its row's pixels from settling) | done |
| 114.3 | Two builds of the tracing passes; the plain walk as before Stage 83 | done |
| 114.4 | The user's rules: complexes (stand in or overlap, glassware), the walk by layers, front and behind, both tracers; O9, O12, O15, O16, O29 | done |
| 114.5 | The build chosen per rectangle (`rectangle_groups`) | done |
| 114.6 | Spec (§12.3, §20), this TDD, CHANGELOG, `make gates` (passed, 2026-11-29: core, 1,173 ctest entries, ASan+UBSan, the Godot suite 13 of 13, goldens unchanged, the step's cost -0.3 % against main's), the user's sign-off (2026-11-29: "114 approved, merge and proceed") | done |

## Measured (the M3 Pro, `tools/play.gd`, back to back, several runs each, under other sessions' load)

| play (settled) | before 83 | main (83) | 114 |
|---|---|---|---|
| Le Chatelier's bench, its vessels plain | 8.9 ms | about 39 | 9.9 |
| three tubes stood in the bath | 27.2 ms | 52.8 | 46 to 47 |
| the cost play (carried, poured, at rest) | 22.8 ms | | 27.0 settled; carried, poured, stirred faster than before 83 |

- The first launch after a renderer change compiles for about 3 minutes (main's 1.5): the tracing passes twice.
- On the CPU (`chem_tool study speed`, headless) the two builds do the same work as before Stage 83.

## What was found on the way

- **The history keys were most of it.** Since Stage 83 a vessel's pixels followed every neighbour of their layer and
  what lay in it: a steaming bath's every step began again the history of every pixel in its rows, which never
  settled. Marking a ray that reached a farther neighbour (`ray_chained`, retraced at every read) kept the pictures
  right but not cheap; under the user's rules no ray reaches its own layer, and the signature is what it was before 83
  with a complex added.
- **The walk in phases cost about 8 ms on the GPU.** Threads of one group run apart in different phases, and each runs
  every phase's code each turn: a bench of many vessels mixes the phases most (a closer view cost nothing extra). The
  walk is one loop over the layers again, a body traced at one place in it.
- **The chain's search cost about 6 ms** on Le Chatelier's bench: after every body a ray left heading on, every body of
  its layer was tried. Under the user's rules there is no chain on a layer.
- **A complex is glassware.** A pour's stream's segments are endless cylinders; in a complex their surfaces were met
  past their rows (`kept.2`, `layers.4` against the truth).
- **A ray turned back needs no mark**: the layers in front are in its pixels' signature already.
- **The per-rectangle choice did not move the stood-tubes scene** (46 to 47 ms either way): its rectangles that trace
  are the bath's and the tubes', all in the complex's reach. What remains above before 83's 27 ms there is the group
  tracer's own work over those pixels (four members' media, each surface in its own frame), which a complex of one
  never pays.

## Open

- The stood-tubes scene costs 46 to 47 ms a frame settled against 27 before Stage 83 (a complex's pixels: the group
  tracer's registers and its work). To measure again on a quiet machine; then the group tracer's state made leaner.
- The compile is about 3 minutes, twice main's before 83.
- A mirror no longer shows the things beside it on its own layer (the user's choice).
