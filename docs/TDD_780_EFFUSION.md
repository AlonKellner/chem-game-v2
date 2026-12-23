# TDD 780: each gas flows at its own viscosity; effusion through a pinhole

GAME_SPEC §6 ("Flow between vessels") and §13 ("A gas syringe"). For the first year's experiment 31 (Graham's law by
effusion, `docs/CURRICULUM.md`): a gas's time through a pinhole, against air's.

## Why

The conduit law (Stage 89) took every gas at air's viscosity. Through a pinhole the flow is neither Poiseuille's nor
an ideal orifice's: at the Reynolds numbers of a 0.07 mm hole under a tenth of an atmosphere (hydrogen some 75–300,
carbon dioxide 250–900) the drop is part viscous, part inertial. So a gas's time depends on its viscosity as well as its
density, and hydrogen's (half air's) is what Bunsen's method of densities stumbled on. Buckingham and Edwards measured
it (NBS Sci. Paper 359, 1920): their t'/t for hydrogen runs from 0.31 to 0.34 as the head falls, where Graham's root of
the densities gives 0.29 for their gas (0.26 for pure hydrogen), and Bunsen took the ratio as constant.

## Part 1: each gas its own viscosity

| Phase | What | Test |
|---|---|---|
| 1 | `data/species.json`: a gas's `viscosity` (kelvin, µPa s), the NIST WebBook's fluid data (the reference correlations) for hydrogen, nitrogen, oxygen, carbon dioxide, methane, ammonia, steam, propane, butane, methanol, cyclohexane, dodecane and helium (new, with NIST-JANAF's thermo) | `measured: each gas's viscosity is the NIST WebBook's (Stage 780)`; `measured: helium is NIST-JANAF's (Stage 780)` |
| 2 | `chem::species_gas_viscosity` (log–log between rows, the end slopes beyond, air's where none is read), `wilke_viscosity`, `gas_viscosity_of` | Wilke's rule against Brokaw 1968's tabulated mixtures |
| 3 | `closure.cpp`: a part's gas flows at its own mixture's viscosity | the conduit and closure tests unchanged; no golden moved (run 51174512803) |

**Wilke's rule over hydrogen.** Held to Trautz and Baumann's hydrogen–nitrogen (Brokaw 1968, Table I), Wilke's rule is
over by 1.5 % at 20 % hydrogen, 4.0 % at 51 %, 6.6 % at 67 % and 7.9 % at 81 %. The alternative is Herning and
Zipperer's (1936), µ = Σ x_i µ_i √M_i / Σ x_i √M_i, simpler and closer for hydrogen-rich mixtures of light and heavy
gases (within some 2–3 % there), but further off for mixtures of like molecules. Kept to Wilke's here: the effusion
gate's gases are near pure, and its sample hydrogen's 1.6 % oxygen moves its viscosity by under 1 % by either rule.

## Part 2: effusion through a pinhole

| Phase | What | Test |
|---|---|---|
| 4 | The kernel gate: Buckingham and Edwards' falling-head discharge through orifice No. 28, integrated over their intervals | `measured: Buckingham and Edwards' effusion times through orifice No. 28, ... within 3 % (Stage 780)` (`test_effusion.cpp`) |
| 5 | `data/glassware.json` `pinholes` (`pinhole_28`, `pinhole_31`: their orifices No. 28 and 31); a gas syringe's `pinhole` (a piece after its nozzle in every conduit its gas leaves by: to the room, into a vessel's neck, into a liquid) and `weight_g` (a weight on its plunger: a steady force inward while no hand or lock holds it); a vessel's `fill` (a gas in place of the room's air) | `effusion lab: ...` (`test_effusion_lab.cpp`) |
| 6 | The palette's `gas_syringe_pinhole` (100 mL, `pinhole_28`, 1000 g) | (the palette's own tests) |
| 7 | (Year1's finding, on experiment 31's bench) `World::connect` with a conduit and its feet: the edge made with them, never a plain gas path for a step. Uncapping a weighted pinhole syringe made a plain edge and then refused its pinhole (the syringe over the room's pressure: WouldSeal), and taking one from the supplies copied its mouth without its conduit: either emptied 90 mL in some 10 s. Now `open_mouth` (the pinhole, a nozzle in a liquid, a bell jar's stopcock), a syringe on a vessel's neck and `take` (every edge with its conduit and ports, as the template's) make the edge whole | `effusion lab: a weighted pinhole syringe uncapped, or taken from the supplies, ...` (`test_effusion_lab.cpp`) |

**The gate** (phase 4). Their apparatus: the gas in a bell over mercury, pushed out through the orifice into the room's
air as the mercury rose; contact points at heads of 266.9, 223.1, 184.2, 143.6, 103.1, 69.9, 42.2, 19.8 and 1.5 mmHg
over the room's (apparatus No. II, Table 4); t the seconds a cubic centimetre took between two points. The test
integrates the conduit law's volume rate (at the bell's pressure, 20 °C) over the interval each of their four heads
lies in, the mean of 1/Q over the head, and takes t'/t against air's (79 % nitrogen, 21 % oxygen); and, as Buckingham
and Edwards compared their own steady-flow theory with these points (their section 6: each interval's mean plotted at
the geometric mean of its pressure ratios, the flow steady at every instant), the law's steady rate at each point's
head. Both within 3 %, but the integral over the lowest interval (19.8 to 1.5 mmHg), which is weighted by its low end
where the flow is all but viscous: there the integral is 4.2 % over for hydrogen (2.6 % under for carbon dioxide), and
it is printed, not gated. Which interval their 12 mmHg point is the mean of is not certain (apparatus No. II's last
interval's geometric mean is 10.6 mmHg; their apparatus No. III's, of sulphuric acid, 14.9 to 0.81 mmHg, 3.5).

**The sample gas.** Their hydrogen was a commercial electrolytic gas: specific gravity 0.08587 (1917), pure hydrogen's
0.06951; about 1.6 % oxygen by volume (their section 5). The gate's hydrogen is hydrogen with 1.6 % oxygen from the
table (s.g. 0.0864, its viscosity Wilke's); pure hydrogen would be 8 % faster at the high heads. Their own relative
viscosities (hydrogen 0.519, carbon dioxide 0.815) and the table's: 0.535 (Wilke's over the sample gas: 3 % over
theirs; Herning and Zipperer's would give 0.524) and 0.809. Specific gravities: 0.0865 (theirs 0.08587) and 1.525
(1.528).

| Head, mmHg (interval) | Hydrogen measured | The law at the head | Over the interval | Carbon dioxide measured | The law at the head | Over the interval |
|---|---|---|---|---|---|---|
| 248 (266.9–223.1) | 0.310 | 0.3102 (+0.1 %) | 0.3104 (+0.1 %) | 1.214 | 1.2170 (+0.2 %) | 1.2167 (+0.2 %) |
| 127 (143.6–103.1) | 0.314 | 0.3184 (+1.4 %) | 0.3188 (+1.5 %) | 1.202 | 1.1987 (−0.3 %) | 1.1974 (−0.4 %) |
| 58 (69.9–42.2) | 0.318 | 0.3256 (+2.4 %) | 0.3261 (+2.5 %) | 1.193 | 1.1724 (−1.7 %) | 1.1711 (−1.8 %) |
| 12 (19.8–1.5) | 0.337 | 0.3399 (+0.8 %) | 0.3512 (+4.2 %, not gated) | 1.154 | 1.1375 (−1.4 %) | 1.1235 (−2.6 %, not gated) |

Graham's root of the densities, for comparison: 0.294 for their hydrogen and 1.236 for carbon dioxide at every head.

**On the bench** (phase 5). The lab's syringe with `pinhole_28` and 1000 g on its plunger, filled to 90 mL
(`fill`), held at 112.72 kPa (85.5 mmHg over the room's: the weight's 9.8 N over the plunger's 8.3 cm², less its
friction). 50 mL out (80 to 30 mL on its scale): their hydrogen in 44.2 s, air in 138.6 s, carbon dioxide in 164.3 s;
t'/t 0.3188 and 1.1855, against their points read in a straight line between 58 and 127 mmHg at 85.5 mmHg (0.3164 and
1.1966): +0.8 % and −0.9 % (the test holds them within the gate's 3 %).

**Timing.** The lab's clock and the syringe's scale: a person reads the scale's marks against the clock (the screen's
own); the test reads the plunger every half second of the lab's clock and finds when it passes 80 and 30 mL. No
stopwatch part was added: the bench's clock already counts, and a `timer` part counts down.

## Open question: a thin plate into a vacuum (Graham's plate E)

Graham (1846) let gases out through a thin plate (his plate E) into a sustained vacuum: choked flow. The conduit law
caps a gas's rate at the choked rate through the narrowest section with the gas's own γ, `A P₁ √(γ M / (R T)) (2 /
(γ + 1))^((γ + 1) / (2 (γ − 1)))`. Against Graham's times that puts carbon dioxide 4.4 % and methane 5.8 % off, where
√M alone is close (hydrogen, with his gas's water vapour, agrees). A thin plate's jet may not reach the ideal nozzle's
γ dependence (its contraction and discharge coefficient vary with γ and the pressure ratio). Not gated; a later stage
could read a thin orifice's choked discharge coefficients (e.g. Perry's or ISO 5167's) before it gates plate E.

## Sources

- Buckingham, E. and Edwards, J. D. (1920), *Efflux of gases through small orifices*, Scientific Papers of the Bureau
  of Standards 15, No. 359 (public domain): the orifices (Table 5), the apparatus's heads (Table 4), the gases
  (section 5, Table 6), plate 3's t'/t. `docs/DATA_SOURCES.md`, "Effusion through a pinhole (Stage 780)".
- The NIST Chemistry WebBook's fluid data; NIST-JANAF (Chase 1998); Wilke 1950; Brokaw 1968 (NASA TN D-4496);
  Herning and Zipperer 1936. `docs/DATA_SOURCES.md`, "Gases' own viscosities (Stage 780)".
- Graham, T. (1846), *On the motion of gases*, Phil. Trans. R. Soc. 136, 573.

## Records

No golden moved in part 1 (run 51174512803). Part 2 adds keys to a bench and a save only where they are used (`since
780`). The records check (`verify_golden`, `verify_keys`) before phase 7: all 197 entries pass (run 51193664312).

After phase 7, `torricelli` moves (run 51203326210; every other entry the same): step 3, "Let the air back in", 44
readings beyond their resolution, the most the jar's temperature (61.48 C where it was 56.43, 50 of its resolution),
the column over the dish 760.46 mm where it was 760.75. The bell jar's stopcock had the same fault as the syringe's
pinhole: opened on a jar pumped down to 13 kPa, its plain edge came first, its conduit was refused (WouldSeal) and so
was taking the edge away again, so the air came back through a plain hole and the lab lost its mouth. Now it comes back
through the stopcock's conduit, at the stopcock's rate. A behaviour change, the record to be made again (Stage 597:
land first, approve after).

**Times on the bench (phase 7).** Hydrogen, 80 to 30 mL under 1000 g: brought open 39.73 s, taken from the supplies
39.73 s (to the step), uncapped after standing two minutes capped 40.78 s. The 2.6 % is the weight's squeeze: one
brought open passes 80 mL with its gas at 24.6 C, cooling as it goes; one uncapped after standing is at 20.0 C.
Capped under the weight a syringe holds at 112.73 kPa, its plunger still (80.84 mL, 0.002 mL in its last 30 s).

**Pace (torricelli).** Coming back through the stopcock's conduit costs more than coming back through a plain hole.
- Steps: 629 where they were 568 (+10.7 %), and 579 at 100x where they were 517.
- Work: 4.92e9 instructions where it was 3.63e9 (+36 %), and 4.46e9 at 100x where it was 3.07e9 (+45 %).
- The dearest step costs 2 % less.

The extra is the transient's real cost: more steps while the air rushes back, and the conduit's flow solved in each of
them. The user accepted it at that cost, 2026-12-23 (inbox q544 and request 597): "780: Accepted, let a future stage try
to make it cheaper." `data/pace.json` holds torricelli's record at that cost, with the acceptance in its `work_why`. The
future stage is on the roadmap, T-CORE-PACE-780: make the returning air cheaper, aiming at the old pace.
