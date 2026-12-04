# TDD 165: A liquid's surface as a shape (Stage 165)

## The request

The user, 2026-12-03, planning a track of liquid, bubble and flame visuals (`docs/roadmap/ROADMAP.md`, T-LIQ; this
is T-LIQ-1, meeting R-LIQ-1 and its part of R-LIQ-8):

> when small liquid quantities are in a large vessel, they should pool to the center, not appearing as an extremely
> thin line, but a flat blob, just like real surface tension pooling behavior. In fact, general surface shape
> calculation is required in this stage, for all cases with liquid, the surface is never truely flat. Don't over do
> it, but find good enough approximations which will look good.

and of every animation of the track: "smooth changes ... should result with smooth visual changes". GAME_SPEC §11
had listed the shape as planned since 2026-11-20.

## Phases

| Phase | Work | State |
|-------|------|-------|
| 165.0 | The track in the roadmap: `R-LIQ-1` to `R-LIQ-8`, `T-LIQ-1` to `T-LIQ-7` | done |
| 165.1 | The law (`lab/surface.hpp`): the edge's height by Laplace's first integral, held to the equation integrated step by step; its arc; what it adds under a surface; a pool. Water's angle on dry glass (`data/surface.json`, Aouad et al. 2016) | done |
| 165.2 | What lies in a vessel (`contents::lying`): the edge at each end of the level's line, a pool on a level floor, its going over to the level surface; H1 with the shape, H3's sweeps | done |
| 165.3 | The picture: the shapes' head grown to 15 vec4s (`SURFACE_LIE`); the truth's tracer and the pass's meet the edge (a core's surfaces 7 and 8); `ItemView` carries the liquid's length and angles | done |
| 165.4 | Tests in the picture: the scene carries a meniscus; O9 through it (the pass's rays are the truth's); the rows it stands in change | done |
| 165.5 | The GPU: its picture against the truth (O4), the pass in single precision (O15, O16), its cost (`make pass-cost`, against the commit before the pass changed, turn about) | done |
| 165.6 | Docs, the commit gate and the pre-land; the user's look at it | done (2026-12-03: "Approved, land 165 and proceed") |

## What it does

- **One law** gives the meniscus at a wall, a puddle's thickness and a pool's edge: `z² / 2l² = 1 − cos(β − θ)`
  (GAME_SPEC §11). Water climbs clean upright glass by 3.86 mm; mercury stands 1.4 mm lower at it; a puddle of water
  on dry glass is 1.7 mm thick and one of mercury 3.5 mm; ethanol has no puddle.
- **In the picture** a vessel's liquid has that edge all round its surface, and a little liquid in an upright
  vessel with a level floor is a pool on the floor's middle. A pool grows to the floor's end and goes over to the
  level surface with its edge turning up the wall, with no step (H3).
- **The liquid's own properties, as they are**: a warmed liquid's shorter length, a mixture's angles. Ethanol stirred
  into water lowers its pool smoothly (a test's sweep).
- **Nothing of the simulation changes**: no digest, no record moves. `contents::lying` without a liquid's surface
  (the pour's own call) is what it was, to the bit.

## What was measured

- The law against Laplace's equation stepped by Runge and Kutta's fourth order, seven cases of slope and angle: to
  2e-6 of the height.
- A cell of water at 20 C: `2 l²` = 14.86 mm² against Richards and Carver's 14.877 (0.1 %).
- O9 through a beaker's meniscus: 140 rays from under the level to over the edge's top, the pass's landing within
  1e-3 px of the truth's and its chord within 1e-4 cm, every one.
- **O4 on the GPU** (`make screenshots`): each picture's visible pixels as TDD 136 left them or fewer (3_pour_panel 8,
  6_monitor_editor 3, 4_boiling 4, 4_infrared 1, 5_crystals, 10_notices and 13_debug 3 where 4, 14_held 5 where 6,
  7_chosen 1, the rest 0; the worst 14, the infrared flame's foot).
- **O15** (the pass's rays in single precision): a body with a shaped surface has some 0.3 to 0.7 % of its rays go
  another way in single precision, where one with a level surface has 0.04 % at most (`LAB_O15_PRINT=1`): a ray in a
  meniscus's wedge is turned back between the glass and the curved surface many times, and such a ray is thrown wide
  by its first meeting's last digit in any arithmetic (O15's own note). The play's three frames hold (0.2 % of all
  their rays against O15's 0.5 %). Two things were found by it and mended: where the surface is level the edge's
  search and the level's own both met it and a rounding chose which (the edge's search now leaves the level part to
  the level, surface 0); and an edge thinner at the glass than single precision's tolerances (`EDGE_LEAST`).
- **The GPU's cost** (`make pass-cost` on an Apple M3 Pro, the commit before the pass changed and this one turn
  about, twice, a machine busy with other sessions; ms a frame, before and after):

  | Mark | Before | After |
  |---|---|---|
  | settled | 6.9, 6.7 | 6.9, 8.0 (one frame of 20 ms in it) |
  | poured | 10.2, 10.2 | 10.1, 10.2 |
  | stirred | 20.2, 20.6 | 23.6, 24.1 |
  | fast (600x) | 10.7, 11.1 | 11.9, 12.0 |
  | restart | 10.6, 10.6 | 10.4, 10.5 |

  Stirring costs 3.4 ms more (17 %), the fast mark 1.0. By the same build with its surfaces level (a switch, not
  kept): 1.5 ms of stirring's is paid by every vessel under the longer source, the rest by the stirred flask's
  meniscus. What was tried: the liquid's flag says whether its surface has a shape, so a level one reads nothing more
  of the head (this brought pouring and the restart back to where they were); the new surfaces' places are asked of
  the surface itself and not of `inside_medium` on either side; a ray away from the surface's heights is turned away
  before anything is computed; `inside_medium` without its new branch costs 1.3 ms less (measured, not kept: it is
  the branch). Reading the head's vec4s only as they are asked for in `inside_medium` stopped the pass starting in a
  window (no error printed, no frame in ten minutes) and was taken back.
- **A word GLSL reserves.** `half` as a variable passed every engine-free gate (the source compiles as C++ there)
  and stopped the pass compiling in a window: found by `make screenshots`. The ctest `shader_words` now fails on any
  such name (with a self-test).

## Open

- **Stirring's cost**: 3.4 ms a frame more (above), on the mark that was already the pass's worst (TDD 136: 21 ms,
  accepted for now). Put to the user at the stage's test (take it, or hold the stage for it), who landed the stage
  with it, 2026-12-03. What is left to try:
  the edge's place found in closed form or by a few steps of false position where it is halved 26 times; the
  meniscus's wedge given fewer meetings; the tracer asking what a ray is in once a crossing, not twice a candidate
  (which would cheapen every vessel). Stage 167 (T-REN-3, another session's) changes what a stirred frame traces.
- **The simulation reads the level surface.** A pool wets less floor and shows less surface than the film the
  simulation heats and evaporates. Following the pool there (the wetted floor of `lab_vessels.cpp`, the surface a
  liquid evaporates from) is a change of behaviour for a few millilitres in a wide vessel: the records would judge
  it. Put to the user at the stage's test as a stage of its own; not answered there, so it stays open.
- **The tray is not drawn.** The user's "liquid on the tray will pool at the tray center" asks for a tray that is
  seen; where it stands and how a vessel stands in it is T-LIQ-4's question (the spill's way down a wall), put to
  the user there.
- **Turned vessels**: a pool only upright; the level surface at once when the vessel turns; a wedge's tip on a floor
  is sharp where a real one is blunt (it stands at its angle); no drop left behind. The lip's hold is T-LIQ-2's.
  (Closed by Stage 172, its phase 172.10: a little liquid gathers as a pool on any glass, GAME_SPEC §11.)
- **A round floor** (a flask's, a test tube's) has no pool (it has since Stage 172, the same way): a real drop there is a lens thicker than the level one
  where the glass slopes less than the liquid's angle.
- **The arc** is shorter than the true profile and never overhangs; **around a turned surface** the edge is between
  its two ends' by a cosine, and its footprint the cut's ellipse.
- **One advancing angle** (water's 36.1° on washed borosilicate glass) and no hysteresis: a pool does not stay
  where it was put, a film does not hang on a wall the liquid has left.
- **A layered vessel's** top surface takes the whole column's liquid's properties, not its top layer's; a boundary
  between two liquids stays level.
- **A vessel standing in a bath**: its outer wall has no edge from the bath's liquid (the bath's surface meets its
  own wall alone).
- The truth's picture is grainy where rays graze the edge at the wall (seen at 6x): the wedge's many meetings, above;
  the pass's settled picture is to be looked at there.
- **A core's new surfaces are not asked of `inside_medium`** in the pass (the truth asks, as of every surface): a
  depressed edge (mercury's) inside a vortex's reach, or a pool's end under sediment, would be met where nothing
  changes; the ray goes on as it was, one meeting spent.
