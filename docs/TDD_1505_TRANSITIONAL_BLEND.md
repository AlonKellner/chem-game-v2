# Stage 1505: a weak stir blends by the transitional law (GAME_SPEC §6 Blending)

Status: design, written 2026-12-25 before any code; checked with Chem (lead, Simulation). Builds after Stage 1464.

## 1. Before

`chem::blend_seconds` (strata.cpp) is Grenville and Nienow's turbulent law, n θ95 Po^(1/3) (D/T)² = 5.20 (Stage 697),
written in the power P that goes into the liquid: θ = 5.2 T² (ρ / (P D))^(1/3). It holds above an impeller Reynolds
number of about ten thousand (Fořt and Jirout 2011, p. 315). The lab's weak stirs are below it: Stage 1464's stir at the
floor in puzzle 4's cup A (some 1,400), and many landings (a stream's own power, `landing_blend_s`). There they blend too
fast: cup A at the floor in some 6 s, where the transitional law gives some 24 s (their ratio 6440 over the group, some
1,500, both with the liquid as deep as the cup is wide).

## 2. The source

Yu, H.M.H., *Process and Product Development for a Novel Automotive Coating*, PhD thesis, Loughborough University, 2023,
§3.1.4.3, pp. 118-122 (read in full: repository.lboro.ac.uk, figshare file 43203567). It sets out Grenville's regression
(Grenville 1992, PhD thesis, Cranfield, *Blending of viscous Newtonian and pseudo-plastic fluids*; not reached). Grenville
co-wrote the paper from Yu's work (Chem. Eng. Res. Des. 205, 2024, 830-839, doi:10.1016/j.cherd.2024.04.047; seen only in
snippets, whose "Po^(1/3) Re Fo = 183" has lost the root the thesis prints).

- Fo = μ θ / (ρ T²) (3-13); Re = ρ N D² / μ.
- Turbulent: Po^(1/3) Re = 5.2 / Fo (3-14).
- Transitional: Po^(1/3) Re = 183 / sqrt(Fo) (3-16), ±17.4 %; for H = T, θ95 = 183² T² ν / (Po^(2/3) N² D⁴) (3-18).
- The two meet at Po^(1/3) Re = 6440, 1/Fo = 1239 (3-24, 3-25: found by equating them, not a limit measured apart).
- Grenville's data: 45° four-blade pitched turbines, four-blade flat blades and Lightnin A310 hydrofoils in tanks 0.305,
  0.609 and 1.830 m across, H = T, 95 % homogeneity by conductivity probes; baffled (the thesis speaks of compartments
  behind the baffles). No lower Re is stated.

A second reading agrees: Bågmark, MSc thesis, Lund 2024, §2.4.2 eq. 18, N θ95 = 183² / (Np^(2/3) Re) (T/D)².

## 3. The law in power: no power number

The game gives the power P that goes into the liquid (a stirrer's dissipation, a landing's), never a speed: a motor's
rating would not do. With P = Po ρ N³ D⁵:

- turbulent: θ = 5.2 T² / (N D² Po^(1/3)) = 5.2 T² (ρ / (P D))^(1/3) (the code as it stands);
- transitional: θ = 183² T² ν / (Po^(2/3) N² D⁴) = 183² T² ν (ρ / (P D))^(2/3), since N² D⁴ Po^(2/3) = (P D / ρ)^(2/3);
- the switch: Po^(1/3) Re = (P D / ρ)^(1/3) / ν. Setting the two θ equal gives (P D / ρ)^(1/3) / ν = 183² / 5.2 = 6440.2,
  the source's own switch.

One depth for both laws: `blend_seconds` takes the width T alone, the liquid as deep as it is wide (Stage 697's
convention, kept: the turbulent law may not move above the switch), so the two meet at the switch in every cup whatever
its depth. Yu's thesis gives both with the depth, T^1.5 H^0.5 (3-17), and so does Bågmark's turbulent form: taking the
depth into both is its own stage, with every record it moves.

So Po leaves both laws and the switch, and the two meet without a jump at the source's constants as printed, nothing
fitted: θ = max(turbulent, transitional). Below the switch the transitional law is the larger. A power number is needed
only to quote a speed or a Reynolds number (Stage 1506's, if the stir comes to be set by speed).

## 4. Carried below its data (declared, §20)

No floor: the transitional law is carried down. Its data are baffled tanks with H = T; a beaker has no baffles and its
liquid is seldom as deep as it is wide (the turbulent law's H = T convention, kept from Stage 697). To be written with the
numbers, read before any code is changed:

- how far down: cup A at the floor stands near 1,500 by the group (P D / ρ)^(1/3) / ν, a factor of 5 under the switch;
  where the weakest landing and a glycerol stir come out (to be read); the laminar edge taken, with its source (to be
  found: the transitional regime's lower end for a paddle, Re ~ 10 to 100, e.g. Nagata or the Handbook's ch. 9).
- toward no power the time goes to infinity, as P^(-2/3) rather than P^(-1/3): what mixes then is diffusion, which the
  kernel has already. A test holds that the two together leave a still beaker as it is today, and that no step divides
  by nothing (θ infinite at P = 0, as now; blend_share 0).
- a mixture's ν at the cell's own temperature and composition: `cell_liquid_viscosity` (thermo.hpp) over its density,
  never water's. The kernel's column averages it over its liquid cells as it does the density (by volume).

### Its range and a row, as found (2026-12-25)

- **Lower edge: Re 200.** Grenville's thesis abstract (Cranfield handle 1826/4362, read through CORE's record): blend
  times and power "measured for Newtonian and pseudo-plastic fluids in agitated, baffled vessels with diameters of 0.30,
  0.61 and 1.83 m ... a range of Reynolds numbers between 200 and 10^5". Başbuğ, Papadakis and Vassilicos (2018 preprint,
  Imperial, p. 5, read) give his turbines as "200 < Re < 5 × 10^4". So the transitional law's data run from Re 200 to
  Po^(1/3) Re 6440; below 200 it is carried (Yu, p. 117: the laminar regime under Re 10, where N θ is constant or goes as
  1/Re, Edwards et al. 1992; p. 148: θ as 1/Re in NEWNANO's data down to Re > 20). Carried, not floored: no law for 10 to
  200 that differs was read. Declared in §20 with the cups and landings that fall under 200 (to be read).
- **A measured row: none printed.** Yu's own conductivity runs (thesis Table A1, p. 257) are all turbulent; the
  transitional times are in figures only (thesis Fig. 3-25, A11; CHERD 205 Fig. 7A). The nearest printed point (CHERD
  Fig. 4: a PBT at 50 rpm in water, Re 4083, P 0.0017 W, T 0.13 m, D 0.070 m) gives no time. Test 3 (§6) is therefore
  dropped unless a table is reached (Hoogendoorn and den Hartog 1967; the Handbook's ch. 9): a figure read by eye is no
  measured row.

## 5. What changes

- `chem::blend_seconds(watts, stirrer_m, width_m, density, viscosity)`: the larger of the two times; `FlowLaw` gains
  `blend_transitional` (183, data/flow.json with its source row; datagen's group count).
- strata.cpp's column: its liquid's viscosity by volume beside its density; `Blended` carries it; BL1 checks with it.
- lab_pouring.cpp `blend_times`: the cell's viscosity at its temperature, for `blend_s` and `landing_blend_s`.

## 6. Tests, limits set before the numbers

1. The two laws equal at the switch, to rounding (1e-12), and θ continuous across it, in a tall cup and a shallow one alike
   (through the kernel's column, at depths unlike their widths).
2. Each at its source's constants: the turbulent at Fořt and Jirout's conditions as now (Stage 697's case); the
   transitional's N θ95 Po^(2/3) Re (D/T)² = 183² at a point under the switch (1e-9).
3. A measured row of Yu's or Grenville's, if one can be read, within the stated 17.4 %.
4. Puzzle 4's cup A at the floor: blend_s between 20 and 50 s (the law's ~24 s at its ν).
5. A still beaker: nothing blended by the stir, the same as before (diffusion's own record unchanged).
6. BL1 fires on a corrupted trace whose θ is the turbulent one under the switch (its self-test).

## 7. What moves (to be listed before any record)

Every column stirred below the switch, and every landing's blend: their records' readings of mixing (layers, a
titration's endpoint time, a pour's streak fading). Listed to Chem before any record is made.
