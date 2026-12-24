# TDD 1087: every landing drawn (Stage 1087)

GAME_SPEC §13.4 (What it brings, where it lands), §11 (Drops), §18 SM1. A design, put to the user before anything is
built. The user, relayed: "the plume is about the visual effect of a drop reaching the liquid. The animation could cross
multiple layers, I don't care ... it should always be visible. Then the simulation decides what happens with the actual
liquid ... Also, I can't see the drops as they are falling and reaching the surface." Streams: "a plume equivalent for
streams ... a precalculated stable state or loop or something, like flames." Falling drops: "a mask over the existing
geometry ... an extra absorption animated texture over the vessel itself and the air between the drop position and the
liquid surface, and maybe even a refraction texture. Then when it reaches the bottom, we can add a little splash up
texture."

So: **what is drawn is chosen by the landing alone, never gates on what the kernel then does with the liquid, and the
kernel is unchanged.** Everything is precomputed, as the plumes and flames are.

## 1. The five cases and what chooses among them

| case | chosen by | drawn |
|---|---|---|
| (a) dense, miscible | drop's liquid denser than the one it enters | today's plume (TDD 716) |
| (b) light, miscible | less dense | in by momentum, the ring turning up |
| (c) immiscible | the two liquids do not mix | a bead crossing the layers, stirring them; where it stays is the kernel's |
| (d) fall and splash | every drop from a tip or a lip | a mask from tip to surface, then crater and jet |
| (e) stream | what leaves is a stream (§11, Drops) | a precomputed loop with eddies |

## 2. The numbers

How each source was read: **full** (the page or paper's text), **abstract**, **excerpt** (a search's summary or a
citing paper only: to be checked before a number is built on it). "Derived" is this document's own arithmetic.

The lab's: a burette drop V = 0.05 mL, D = 4.57 mm; water rho 1000 kg/m3, nu 1e-6 m2/s, sigma 0.072 N/m.
We = rho U2 D / sigma, Fr = U2 / (g D), Re = U D / nu, U = sqrt(2 g h).

### 2.1 (d) A drop's fall and landing

| fall h | time | U m/s | We | Fr | Re | crater radius (derived) | what it does |
|---|---|---|---|---|---|---|---|
| 1 cm | 45 ms (3 frames at 60 Hz) | 0.44 | 12 | 4.4 | 2000 | 4.9 mm (shallow) | coalesces, a ring |
| 2 cm | 64 ms | 0.63 | 25 | 8.8 | 2900 | 5.6 mm | ring, a small crater |
| 5 cm | 101 ms | 0.99 | 62 | 22 | 4500 | 7.0 mm | at the ring regime's end; crater, a jet |
| 10 cm | 143 ms | 1.40 | 125 | 44 | 6400 | 8.4 mm | crater, jet; a bubble possible |

- **Ring** below U sqrt(rho D / sigma) of about 8 (We about 64): Hsiao, Lichter and Quintero 1988, Phys. Fluids 31:3560,
  doi:10.1063/1.866872 (**abstract**, TDD 716 §5.1). Peck and Sigurdson 1995 (doi:10.1007/BF00211391, **abstract**, same
  place): the ring runs at about a sixth of the landing speed (today's `ring_of_landing` 0.17).
- **A bubble trapped** (the crater closing over it, with a thin fast jet) between We = 41.3 Fr^0.179 and
  48.3 Fr^0.247: Oguz and Prosperetti 1990, J. Fluid Mech. 219:143, as quoted by Salerno et al. 2015
  (https://iris.unimo.it/retrieve/e31e124b-5ff4-987f-e053-3705fe0a095a/2015_IOP_Salernoetal_drops.pdf, **excerpt**).
  At 5 cm that band is We 72 to 103, at 10 cm 81 to 123: a burette drop passes through it near 7 cm. Pumphrey and
  Elmore 1990 (https://www.cambridge.org/core/journals/journal-of-fluid-mechanics/article/entrainment-of-bubbles-by-drop-impacts/5F9ABA43C5004DBBE558B4DB41C17D56,
  **abstract**). Leng 2001, J. Fluid Mech. 427:73, doi:10.1017/S0022112000002500 (**excerpt**): regimes of coalescence,
  fast jet and bubble.
- **Crater depth.** Derived: the drop's kinetic and surface energy into a hemisphere's potential and new surface,
  `rho U2 pi D3 / 12 + sigma pi D2 = rho g pi R4 / 4 + sigma pi R2` (the table's radius). Without surface tension it is
  R = D (Fr / 3)^(1/4). The Fr^(1/4) law is attributed to Fedorchenko and Wang 2004, Phys. Fluids 16:1349 (**excerpt**;
  the paper not read). Engel 1966, 1967 modelled the crater as a hemisphere (cited in Lherm et al.'s introduction,
  **excerpt**). The derived radius is an upper bound (nothing lost to viscosity or waves).
- **Worthington jet:** its onset We or Fr, its height and its timing: **not found**. Crater opening and collapse times:
  **not found** (the pictures' 20 to 45 ms are estimates).
- **The drop's size:** the tip's rule as built (§11 Drops, Stage 174: Harkins and Brown's correction); a lip's drop 0.07
  mL. The fall's time: the lab's own (`lab/stream.hpp`). The splash starts at the step the liquid takes the drop.

**Why the drops are not seen today.** Stage 174 draws a falling drop as a ball of its own liquid: a clear 4.6 mm ball
that is on screen for 3 to 9 frames. A mask that smears it over each frame's exposure and darkens it (declared, not
physical) is what would be seen; a clear liquid's needs the refraction part more than the absorption part.

### 2.2 (a), (b) The miscible drop under the surface

Its numbers, as today's: the buoyant Reynolds number sqrt(g' a) a / nu (a the radius, g' = g |drho| / rho), the ring's
start over sqrt(g' a), the floor's depth in radii. drho/rho of 0.1 to 10 % gives g' 0.01 to 1 m/s2, and the number 11 to
110 (built: 8, 25, 60).

- **(a)** unchanged. TDD 716 §5.1: Landeau, Deguen and Olson 2014 (doi:10.1017/jfm.2014.202, **full**).
- **(b)** the same equations with g' under nought. Depth by dimensions: the drop's impulse I = V U_ring against its
  buoyancy V g' gives a depth of order (I2 / (V g'))^(1/4), about 1 cm at 1 % and a 0.17 m/s ring; its constant is
  **not found**, and the solver supplies it. A steady light jet's counterpart is a fountain, of height 2.46 Fr r0
  (Fr = U / sqrt(g' r0)): Turner 1966, J. Fluid Mech. 26:779, as cited by https://arxiv.org/abs/2301.09618
  (**excerpt**). It is for a jet, not a drop: it bounds nothing here but the sign and order.

### 2.3 (c) An immiscible bead

A bead falls from the same tip; its size is the tip's rule by its own tension and density (an organic's about 3.4 mm).
Eo = drho g D2 / sigma (interfacial), Re = U D / nu of the liquid it crosses.

Dichloromethane or chloroform into water (drho 330 to 480 kg/m3, sigma about 0.03 N/m; typical values, not yet in
`data/`): U about 0.17 to 0.21 m/s (derived with C_D 0.5), Re 600 to 700, Eo 1.3 to 1.8, We 3.6 to 4.8. So: nearly
round, a little flattened, crossing 4 cm in a quarter second, its wake unsteady.

- A sphere's wake: separation near Re 20, steady and symmetric to about 210, steady and lopsided to about 270, shedding
  above: Johnson and Patel 1999, J. Fluid Mech. 378:19
  (https://www.cambridge.org/core/services/aop-cambridge-core/content/view/47906D7124155BF7F14833133FB854F8/S0022112098003206a.pdf,
  **excerpt**; a solid sphere).
- Drop shapes over Eo, Re and Morton's number: Clift, Grace and Weber, "Bubbles, Drops, and Particles", 1978: **not
  read**.
- What a crossing bead drags of an interface between two layers: **not found**.
- A bead lighter than the liquid it lands on, or water into a lighter organic: it floats or sinks only through what is
  lighter than it; the drawing crosses the layers it falls through and stops where the kernel puts it.

### 2.4 (e) A stream

Streams from a burette or a poured beaker: d 1 to 5 mm, U 0.1 to 1 m/s, so Re = U d / nu 100 to 5000.
F = U / sqrt(g' d); the Morton length L_M = M^(3/4) / B^(1/2) = (pi/4)^(1/4) d F (derived, a round source).

| stream | Re | F at 1 % | L_M at 0.1 / 1 / 10 % | in vessels 2 to 15 cm deep |
|---|---|---|---|---|
| burette thread, 1 mm, 0.3 m/s | 300 | 30 | 9 / 2.9 / 0.9 cm | laminar; jet-like near the top |
| pour, 3 mm, 0.3 m/s | 900 | 18 | 16 / 4.9 / 1.6 cm | transitional; both |
| fast pour, 5 mm, 1 m/s | 5000 | 45 | 67 / 21 / 6.7 cm | turbulent; jet-like |
| slow dense dribble, 5 mm, 0.1 m/s, 10 % | 500 | 1.4 | 0.7 cm at 10 % | plume, then a current on the floor |

- **Laminar or turbulent.** Ungate, Harleman and Jirka 1975 (MIT report, https://dspace.mit.edu/handle/1721.1/27517,
  **excerpt**): a submerged jet's dilution no longer depends on Re above about 1500 (about 1200 for a buoyant one),
  over a study of Re 100 to 20 000. The often-quoted bands (laminar under 300, fully turbulent over 3000; McNaughton and
  Sinclair 1966): **not found**. So: a laminar thread under Re 300 and turbulent over 1500, the two blended between, is
  this document's choice.
- **Jet or plume:** jet-like where the depth is well under L_M, plume-like well over it (by dimensions). Papanicolaou and
  List 1988 (https://authors.library.caltech.edu/66258, **abstract**) measured the passage; the thresholds in z / L_M:
  **not found** in what was read.
- **Entrainment** (top-hat): 0.065 to 0.080 in jets, 0.10 to 0.16 in plumes, a pure plume's about 5/3 a jet's: van
  Reeuwijk and Craske 2015
  (https://www.cambridge.org/core/journals/journal-of-fluid-mechanics/article/energyconsistent-entrainment-relations-for-jets-and-plumes/801E85FC39221592D35D2C2A95BD5C0A,
  **full**, the first part). The hypothesis: Morton, Taylor and Turner 1956 (**not read**). Carazzo, Kaminski and Tait
  2006, J. Fluid Mech. 547:137 (**excerpt**).
- **Half-width** about 0.094 x in a turbulent round jet: an NPTEL lecture's fragment (**excerpt**); Hussein, Capp and
  George 1994 (**abstract**, which gives no value). The picture's solve is held to this.
- **On the floor**, a dense current: front U / sqrt(g' h) = sqrt 2 in an ideal deep ambient (Benjamin 1968,
  doi:10.1017/S0022112068000133), 1.19 measured (Huppert and Simpson 1980, J. Fluid Mech. 99:785), both **excerpt**
  through citing papers. h 3 mm and g' 0.1: about 2 cm/s.
- **A light stream** turns up at about the fountain height of §2.2 (3 mm, 0.3 m/s, 1 %: 6.5 cm) and lies under the
  surface as a layer. That layer's thickness: **not found** as a law (Anwar 1972 and MacLatchy describe it, excerpt).

## 3. The lab's typical cases

| case | regime |
|---|---|
| burette titration, 2 cm over an acid, base 0.1 % to 1 % denser | (d) ring and small crater, then (a) |
| burette 8 cm up into a beaker of water | (d) crater, jet, maybe a bubble; then (a) or (b) |
| ethanol dropped into water | (d), then (b) |
| chloroform into water | (d), then (c) sinking |
| hexane onto water | (d), then (c) stopping at the surface |
| burette open (over 0.44 mL/s: a stream) | (e) laminar thread |
| beaker poured into a beaker | (e) turbulent jet |
| syrupy or salt solution poured gently | (e) dense plume and floor current |
| ethanol poured onto water | (e) light stream spreading at the surface |

## 4. Cost

Estimates from the source; nothing was timed. Today's plume: a head row, 16 values of the grid and four more mixes' sets
per pixel under it; `step_pixel` written out 1.2 % longer (TDD 716 §5.3). A flame's field: 16 places a pixel for each
channel, each 4 reads of its image and, moving, 24 more (3 harmonics x 2 x 4): some hundreds of reads.

| case | pass | generator |
|---|---|---|
| (a) | none added | none |
| (b) | none added (same grid, same read) | the table's runs again with g' under nought: about +18 runs, some 3 MB packed per 18 |
| (d) fall | a capsule's distance and its tint: a fraction of a plume's read; needs a layer covering tip to surface | none |
| (d) splash | a plume-sized read (depth, film thickness, slope) of an (r, z, age) table, and a shift of what lies behind: about a plume | a new table: axisymmetric shapes over We and Fr; a two-phase solve, or shapes fitted to measured ones |
| (c) | about a plume, plus a displaced read of the layers behind (the one new mechanism: a warp) | a warp table over age and depth, one or two |
| (e) | a plume's read, the loop's two frames; under a flame's | a new source in the solver and its runs over Re, F and depth |

## 5. Pictures

`~/Library/Caches/chem-game-v2/evidence/stage-1087/`, not committed. (a), (b) `chem_plumegen --one --cells 19 --box 6.5
--radius 0.0023 --depth 0.0368 --ring 0.078 --gravity +-0.296`; (e) a throwaway copy of the solver with a held source
(`proto/`); (c), (d) mock-ups composited by hand, not solved (`proto/mock.py`).

What they showed (one run each):

- **The solver takes g' under nought** unchanged and keeps the drop's liquid: the 3 % lighter drop goes down about 2 cm
  in half a second on its ring's 8 cm/s, turns, and lies under the surface by 1.8 s. That is some 3.5 of §2.2's
  (I2 / (V g'))^(1/4) (6 mm here). 83 s on two threads; the dense drop 132 s.
- **A held source works as a jet**, but its picture is not yet fit: the forced perturbation shows as a string of beads,
  and the closed box fills with flat bands. An axisymmetric solve has no sideways eddies. It needs a longer run, a
  weaker irregular forcing, an outflow or a deeper box, a mean or a joined loop, and a check of its half-width against
  §2.4. The whole prototype run was 8 minutes here, so the next is the runners'.

## 6. Order of building (recommended)

1. **(d) the fall**: the user's plain complaint, no generator, small.
2. **(b)**: the built solver takes it; runs and a sign.
3. **(d) the splash**: the first hand-shaped or newly solved table.
4. **(e)**: a source in the solver; the loop's join.
5. **(c)**: the warp of the layers behind is new in the pass.

## 7. Open for the user

- (Answered, q980: measured shapes, declared, cheap.) The splash's shapes: fitted and hand-shaped or a two-phase solve.
- (Answered, q980: 3 times, a knob, judged at the look.) The falling drop darkened past what its liquid absorbs.
- (Answered, q980: refraction only, and only for clear liquids.) A clear liquid's drop, splash and stream.

## 8. Built: (d) the fall

**Timing.** No new timing and no kernel change. Since Stage 174 the lab keeps what has left a tip or a lip in the air
(`ItemView::aloft`, each drop with `began_s` and `falls_s`) and adds it to the liquid at the step its fall is over. The
screen places each drop by that account at the frame's clock (Stage 208), its foot no lower than the surface. So the
drop is gone from the air, and from the screen, in the step the liquid takes it.

**What is drawn.** In place of the pass's ball (a body moving through the air), a mask in the draw list over the pass
(`Ui::Impl::paint_falls`, placed by `compose()`): a capsule from where the drop was a frame's lab time before (at most
1/30 s) to where it is, its radius the drop's (at least 1.5 px of the room). A lip's is as long as what stood out over
the lip and rounds off as before. A coloured liquid's (what was in the drop, `made`) lets through, per sRGB channel,
what `fall_absorbance_times` = 3 (`data/drops.json`) times its absorbance over the drop's width does, laid as two
polygons so that its head is darker than its tail, and at most 0.8 opaque, so that it stays a filter over what is
behind it. A clear liquid's (darkening under 4 %) is a lens: a dark rim and a
bright middle. A liquid metal's is a dark silver. What hangs at a tip, what stands out over a lip and a raised foot's
drops are bodies of the pass as before.

**Refraction.** Not a true offset of what is behind: that would be a new read in the pass. The lens is the cheap
equivalent (declared, §20 `falling_drop`).

**Cost.** The pass, its shader and its budgets: unchanged (no line of the shader). One body of the pass fewer for each
drop in the air. The draw list gains two polygons of 18 points a drop, at most 6 drops a vessel.

**Limits.** The mask lies over whatever is in front of the drop (a vessel in hand passing before it). The walk of SM1
reads the pass's scene, so it does not see the mask; the mask's own smoothness is held by the fall's test (its foot
never back up).

**Evidence.** Frame strips of one fall, the truth's picture with the mask laid over it, into water from a burette of
water and of 0.5 M copper sulfate: `~/Library/Caches/chem-game-v2/evidence/stage-1087/fall/`. The tests failed on main
first (run 51510564852: the ball is there, no mask).

**Tests** (`native/tests/game/test_falling_drop.cpp`; the Stage 174 and 208 tests that read the ball now read the mask,
`Ui::falling_drops`).

| phase | what | state |
|---|---|---|
| 1 | (d) the fall | built |
| 2 | (b) light drops | next |
| 3 | (d) the splash | built (TDD 1186) |
| 4 | (e) streams | next |
| 5 | (c) the bead | next |
