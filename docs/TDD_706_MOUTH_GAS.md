# TDD 706: what an open mouth sends, seen (Stage 706; plumes P1)

GAME_SPEC §12.5 (A mouth's gas), §18 SM1. The plumes track's first stage, after Stage 648 (T-BURN).

The user, 2026-12-21: "Plumes: Gasses don't really plume above open vessels. I want an animation similar to spilling,
where there should be some shape above the top of the vessel for gas, and then some animation as the gas moves from the
mouth of the vessel, up if it's ligther then air, down if it's heavier. This should look realistic, similar to how flames
are simulated and rendered."

The inbox, on the user's behalf:
- **q187** (2026-12-22): P1 (a plume on today's well-mixed headspace), then P2 (a heavy gas poured from a tilted vessel),
  then P3 (gas layers, T-SEP-14). Seen by A, the light it bends, always. B, a tint, is a named aid setting: its default
  is the user's, from pictures of both. Nothing precomputed: closed forms, a solver check a test, not data.
- **q208** (2026-12-22): B2, a faint tint in the same geometry as A, by the gas's share, in an aid colour named in the
  data. A stays truthful: invisible at the lab's real rates is the honest answer. The exchange-rate finding (§5) is P3's.

## 1. Phases

| Phase | What | Where |
|---|---|---|
| 1 | Each gas's molar refractivity, sourced; the room's air from them is Edlen's within 1 % | data/shimmer.json `gases`, `shimmer::molar_refractivity` |
| 2 | What a mouth sends: fluxes of index and weight, its own gas's index and density | `shimmer::mouth_of` (cloud::Source, as the screen shows it) |
| 3 | One plume of the mouth's gas and the vessel's heat; a heavy gas's layer down the sides; the draughts' fade (SM1) | `shimmer::of_wall(w, room, mouth)` |
| 4 | The screen: a vessel's shimmer with its mouth | ui_compose.cpp (`vessel_mouths`: the mouth's source at the step, rounded as a cloud's) |
| 5 | B: the aid, a setting (`gas_aid`, off), its colour a gas, S_TINT, the shader's tint | ui_settings.cpp, optics_scene, optics_pixel.glsl `shimmer_tinted` |
| 6 | Pictures A and B, frame cost; the user's choice of B's default | the ask |

## 2. The law

A dilute gas's index goes as its density (Gladstone and Dale's), so its molar refractivity r = (n - 1) V_m is one
number at any temperature and pressure: from its index measured at 0 C and one atmosphere (nitrogen, oxygen, hydrogen,
methane: PDG / Kaye and Laby; carbon dioxide: Bideau-Mehu; ammonia: Cuthbertson), else from its molecule's static
polarizability, 2 pi N_A alpha (NIST CCCBDB). What a mouth sends a second carries:

- an index flux I = sum mol_s (r_i - r_air) (as many moles of the room's air displaced),
- a weight flux m = -light_kg_s (heavier than as many moles of air: positive),

and the vessel's heat H (its outside's convection and its mouth's sensible heat) adds -H / (cp T) to the weight and
-(n_air - 1) H / (rho cp T) to the index. One plume rises or falls by the weight (Heskestad's law, heat-equivalent
-m cp T, as the cloud's `rise_of` counts lightness), and bends light by I rho / m a unit of its column of delta: negative
for a gas lighter than the air yet more refractive (methane, ammonia).

- **Light**: from the vessel's top as wide as it, as a warm vessel's plume.
- **Heavy**: over the rim and down the sides as their layer (Squire's thickness of its weight, Eckert's speed): at the
  wall its index is what the mouth sends over what the layer carries at the foot, at most its own gas's; then sinking
  from the floor, into the bench (the spread on the bench is not drawn: §6).
- **Where it begins** it bends light by no more than its own gas and its heat's plume alone would (Heskestad's law makes a
  weak source's start too strong).
- **The draughts** (5 cm/s, design): with speed u where it begins, it is drawn ease((u / 0.05)^3) as strong (as its
  weight, smoothly through none), raised to its gas's share of what it bends light by: a wall's heat alone is drawn as
  before (bit for bit: no mouth, the Stage 380 path), and a gas exactly as heavy as the room's air, none.

## 3. The aid (B)

A setting (`chem-settings/1` `gas_aid`, the settings panel's "gases tinted"), off until the user chooses. Where it is
on, each source with a tinted gas carries S_TINT (a sixth vector a source; the header 52 to 60 vectors): its colour (the
gases' aid colours, their moles' mean) and its opacity 1 - exp(-18 x) for x metres of the pure gas along the line of
sight (2 cm of it some 30 %). The shader tints what the pixel shows (`shown`, after `shown_bare`) by each source's
column, the same column A bends by, so the two never disagree. Steam (its cloud) and iodine (its own colour) have none.

## 4. Tests

`test_shimmer_gas.cpp`:
- measured: each gas's index at its source's conditions; every gas the lab has bends light by one; Edlen's air from
  its gases within 1 %; Eckert's layer carries up the heat its wall gives (within 1 %).
- carbon dioxide falls (its layer seen, more refractive), hydrogen rises (less), ammonia and methane rise though more
  refractive; nothing sent, the wall's own bit for bit.
- SM1: a warm beaker sending carbon dioxide from none through its weight's zero: no step over 2 % of the most drawn,
  past what no zoom shows (the Stage 380 cut, at 1e-5 rad).
`test_shimmer_walls.cpp`: the beaker over a flame's plume now with its mouth's steam (0.7888 to 0.7896 where it begins).

- The landing train's gate found the thread's first frame showing another flask's mouth than the frame without the
  thread (`threaded.6`): the shimmer read the cloud's settled source, which reads how often the screen was made (the
  thread makes one more over the first view). It reads the mouth's source at the step, rounded as a cloud's, as the
  wall's heat is. The same gate found the aid's colours unentered by name (`colours/**`), the C smoke's vectors (a
  source's six) and the shader's budget (+24 lines, +2 functions: the tint) not raised.

## 5. Findings

- **A is mostly invisible at the lab's rates.** A beaker of carbon dioxide, stably heavy, sends some 0.25 mL/s; a gas
  over a liquid leaves by diffusion (below): some 1.6e-6 rad of bend, under the least any zoom draws. A dry beaker of
  hydrogen sends 42 mL/s for a second or two, and that is seen. This is the honest answer (q208).
- **A wet vessel's mouth has no buoyant exchange** (the kernel's `dry`: none while a liquid lies under its gas), so a
  gas over a liquid leaves by diffusion alone: 36 % hydrogen over a gram of water sends 1 mL/s, dry 42 mL/s (Epstein's
  exchange, empty in about two seconds, its plume seen). Written in SEPARATION.md's T-SEP-14, for P3.

- The aid's first build took its gas's refractivity per metre of half width times that half width in pixels: about
  1700 times too opaque, a solid patch. Unseen until a gas visibly flowed (the reference picture, `optics_picture`,
  draws no shimmer and no aid: they are the display's; pictures of them are the display's frames, `OpticsFrames`). The
  test "the aid tints a mouth's gas faintly" holds it: a dry beaker of hydrogen 0.9 s in changes the picture by 12 %,
  at most a fifth of the way to its colour.
- A vessel's plume is handed in from its sides' layer over a half width over its top (Stage 380). A mouth's gas with no
  layer (a light one's) was so drawn from a half width over the mouth, a band apart from it; it is now whole a tenth of
  a half width over its box. With the aid on, the plume is drawn as far up as its tint is seen (`Shape::tint_reach`),
  past where its bend is under what any zoom shows; with it off, as before.

## 6. Given up, or left

- The spread of a heavy gas on the bench (Britter's gravity current, r = 0.84 (g' Q)^(1/4) t^(3/4), not yet read in
  full): its sinking plume ends in the bench. Unseen at the lab's rates; P2's pour makes it matter.
- Mercury's, dodecane's and iodine's vapours bend light as air does (no index found).
- The tint is drawn over what is in front of the plume too (it is applied to the pixel, not at the plume's depth).

## 7. Records

A picture stage: no lab digest moves. The scene's header grows (52 to 60 vectors); pictures move only where a mouth sends
gas that bends light past 1e-5 rad (a boiling vessel's steam, a flame's plume through a mouth).
