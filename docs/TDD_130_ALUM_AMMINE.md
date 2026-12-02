# TDD 130: Alum, the copper-ammonia salt, and salts in water-ethanol (Stage 130)

## The request

Curriculum experiment 51 (`docs/CURRICULUM.md`: "Alum; a copper–ammonia complex; its analysis"), the last of step E,
deferred until ethanol (Stage 108) and a metal dissolving (Stage 92) existed. The user's choices (2026-12-01):
- **Scope:** both syntheses: alum from aluminium foil, and tetraamminecopper(II) sulfate brought out by ethanol, each
  with its yield.
- **Salts in water-ethanol:** Born's transfer energy from the mixture's measured dielectric constant, a general
  mechanism, gated against measured solubilities.
- **The Born fit:** "Born + per-salt residual": Born as the general law, each measured salt's ions' radii fitted to it;
  a salt without data (alum, the ammine) Born alone, the model's prediction.
- **Drying crystals:** "suction draws air": a drained cake on its suction flask dried by the room's air the pump draws
  through it (a wet vessel's surface-rated evaporation stays Stage 111's deferred item).
- **Goldens:** the demo's and the pressure session's records re-recorded (their printed reports unchanged).

## The design

- **Molality by true mass** (Stage 108's Open): per kilogram of the liquids that dissolve, each liquid's moles weighted
  by its molar mass over water's (`SpeciesDef::solvent_weight`; water exactly 1, so a water-only cell is unchanged to
  the bit: every session reproduced its digests).
- **The mixture's dielectric constant** at 20 C: Mohsen-Nia and Amiri's ethanol-water table read straight between its
  rows; any other mixture its liquids' mole-fraction mean.
- **Born:** each ion's ln γ gains `z² e² N_A / (8π ε0 R T0 r) (1/ε − 1/ε_w)`; each liquid takes its share
  (`−Σ_j n_j z_j² B/r_j (∂ε/∂n_k)/ε²`) by the table's exact slope, so ions and liquids are one Gibbs energy's
  derivatives. Debye-Hückel's A and Pitzer's β stay water's: A scaled by ε^-3/2 over-corrected every salt measured.
- **Radii:** Marcus 1991's, with the measured salts' ions fitted (Na⁺ 0.78 Å, K⁺ 0.70, Cu²⁺ 1.30, SO₄²⁻ 2.30).
- **Alum:** NBS's thermodynamics; an Al³⁺–SO₄²⁻ Pitzer pair calibrated on Seidell's solubility curve (none read);
  growth Temmel et al.'s; nucleation the pentahydrate's (design).
- **The ammine salt:** ΔfH° between NBS's anhydrous salt and its 1.5-hydrate, S° calibrated to Brauer's one solubility,
  Cp a Neumann-Kopp sum; its growth and nucleation the pentahydrate's (design).
- **Aluminium in base:** the surface law, first order in hydroxide, at Porciúncula et al.'s foil rate and Ea.
- **Acid on aluminate** its own equilibrium, Al(OH)₄⁻ + H⁺ → Al(OH)₃ + H₂O (no new number: the species' own balance). At
  1x, acid poured into the hot aluminate (with the Al³⁺–SO₄²⁻ pair) left the hydroxide's precipitation and dissolution,
  aluminium's hydrolysis and water's ionisation trading traces for over 1,024 rounds a step, and P1 stopped the lab.
- **A dry crystal stays one:** the surface law gives no dissolution where no dissolving liquid is present; and (§9,
  the activity model's range) a rated reaction, as a fast one since Stage 85, takes no solution past ionic strength 20
  nor strengthens one past it. Before, the dried ammine salt dissolved into the last milligram of its ethanol wash,
  its own water of crystallisation keeping the film alive at tens of mol/kg (water's activity over 1: ice at 19.5 C),
  and lost 1.4 g of its 2.44 to the air on the balance in minutes.
- **Suction drying:** `Lab::Impl::suction_air`: Darcy through the frit at the pump's 0.85 bar, water's 3 mL/min/cm²/bar
  scaled by water's viscosity over air's, added to the drained crucible's mouth exchange (its gas leaves at the cake's
  saturation).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 130.1 | Spec and data: the dielectric table, Born's radii, sources and gates | done |
| 130.2 | The core: molality by mass, ε of the mixture, Born and its liquid shares | done |
| 130.3 | Alum, the ammine salt, aluminium in base; their gates | done |
| 130.4 | The lab: suction drying; a dry crystal stays one | done |
| 130.5 | The experiments `alum` and `ammine` (strict, free, at a person's pace) | done |
| 130.6 | Docs, the commit gate and the pre-land, the user's sign-off | done (2026-12-02) |

## Measured

- NaCl and KCl in water-ethanol to 90 % ethanol (Galleguillos et al.): every point within 0.25 in the saturation index
  but NaCl's last (+0.38, a doubtful point: the same paper's 40 C series reads less at 90 %). Copper sulfate's
  pentahydrate to 20 % (Urrejola et al.) within 0.06.
- The mixture's dielectric constant read back from a trace ion's Born term: Mohsen-Nia and Amiri's at every row.
- Gibbs-Duhem with ions and two liquids: Σ n d ln a within 1e-6 of its terms.
- Alum's solubility, 0 to 90 C: within 0.09 in the index. Its growth at 1, 2 and 5 % over saturation: Temmel et al.'s
  within 7 %. The ammine salt at 21.5 C: Brauer's. Aluminium foil in 2 M KOH: Porciúncula et al.'s rate and Ea.
- A cake wet with ethanol on its suction flask dries in minutes (1 g of ethanol gone in 20); off it, 0.95 g is left.
- `alum`: the foil gone in 13 minutes in 1.5 M KOH (it warms), 8.03 g of alum collected, 91 % of 8.79 g (the excess
  potassium sulfate holds the alum back in the ice-cold liquor); dry on the suction in some two hours of the clock.
- `ammine`: 2.440 g of the salt, 99 % of 2.46 g: at 44 % ethanol its saturation index is 1.8 (Born's prediction); a
  class's 70 to 90 % is losses by hand. Dry on the suction in some 25 minutes of the clock.
- The demo and the pressure session print what they printed, byte for byte; their records' digests re-recorded.

## Open

- **A wet vessel's surface-rated evaporation** (Stage 111's): an oven still dries a wet cake by its mouth's diffusion
  alone (alum's would take some 50 hours at 45 C), so the experiments dry on the suction.
- **The ammine salt and alum in ethanol** are Born's prediction alone (no measurement found); the complex's Born radius
  the default 3 Å.
- **A filter cake's dewatering:** a drained cake keeps its pores full; suction drawing liquid down to a residual
  saturation is not modelled (washing does the work instead).
- **A step from far off equilibrium in a low-ammonia water-ethanol solution** can leave ammonium's equilibrium a few
  thousand quanta short on its first step (P1), settled on the next; a class preparation's excess ammonia never meets it.
- **Alum's water of crystallisation by heating** (the plan's analysis): no measured dehydration kinetics read; the
  ammine's copper by absorbance likewise: both a later stage (the user's choice at sign-off, 2026-12-02).
