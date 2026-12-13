# TDD 444: the solution's gradient (Stage 444)

The roadmap's T-SEP-8 (`docs/roadmap/SEPARATION.md` §3, §5; R-SEP-2, R-SEP-7). What is dissolved, and each liquid of a
mixture, moves down its own total potential, μᵢ + Mᵢψ: its activity and its weight in the column's field against the
head's buoyancy. A true solution in a field then orders itself into a continuous gradient whose rest state is the
sedimentation equilibrium. The user's decisions (2026-12-13):

- **The kernel now.** The bench centrifuge (T-SEP-3) waits on Stage 316, so the game's only field is 1 g, where a
  salt's gradient is about 1e-5 over 10 cm. The law is gated against its closed forms at 1 g to 100,000 g in the
  core's tests. `spin_a_solution` and `ethanol_rises` come with T-SEP-3 and T-SEP-4.
- **With activity.** The drift is by the total potential, ln γ included, so the rest state in a strong field is the
  true thermodynamic one. Ordinary diffusion between layers of unlike strength moves with it, so records may move
  beyond resolution: brought to the user before they are made again.

**Δ:** every column with two layers that hold a solution moves, by the activity's part of the drive (a few per cent
of a concentrated layer's diffusion) and by the field's (about 1e-5). The records' readings are held in §6.

| Phase | What | Status |
|---|---|---|
| 444.1 | The drift between layers: Scharfetter and Gummel's flux on each species' total potential (buoyant mass, Δ ln γ); ions at no current, the field solved by its root; half-way to the rest state | Done (`drift_down`, `diffusion_moves`, `liquids_cross`; sides and tubes by activity, `activity_drift`) |
| 444.2 | A layer the field orders splits; the column's resolution in a field | Done (`field_contrast`, `ordered_as_one`, `grow_columns`) |
| 444.3 | A layer's profile by height (Mason and Weaver's closed form), its age since it was last mixed (saved) | Done (`mason_weaver`, `Simulation::profile`, `CellMeta::mixed_ticks`) |
| 444.4 | The sedimentation potential, a column's top to its foot | Done (`Simulation::sedimentation_potential`) |
| 444.5 | Knob M9 `mixing.sedimentation`; invariants SD1 and SD2 with their self-tests | Done (SD2 in `check_all`; SD1 a convergence check) |
| 444.6 | Gates: Boltzmann's rest state, Mason and Weaver's transient, Svedberg's and Lamm's boundary; at 1 g, 4,000 g and 100,000 g | Done but Lamm's rising field (T-SEP-10): `native/tests/test_sedimentation.cpp`, 12 cases |
| 444.7 | Records | Done: eight made again within resolution (§6) |
| 444.8 | The user's review | Signed off by the user (2026-12-13) on the headless report |

## 1. The law

A species i between two layers of a column, the upper u and the lower l, their middles dz apart, in the column's field
a at the depth between them (`field_at`, Stage 420). Its total potential per mole:

  μ̃ᵢ = μᵢ° + RT ln(cᵢγᵢ) + v̄ᵢ(P − P°) + Mᵢψ + zᵢFφ

with γᵢ its activity coefficient on the concentration's scale (aᵢ / cᵢ: what the table's activity reads, its molality
and Pitzer's γ, over its molar concentration), v̄ᵢ its partial molar volume (Stage 427), P the head (dP = ρ a dz) and
ψ the field's potential (dψ = −a dz). Down the gap:

  Φᵢ = (Mᵢ − v̄ᵢρ) a dz / RT − (ln γᵢˡ − ln γᵢᵘ),   ρ the liquid's density over the gap

Φᵢ > 0 pulls i down. The flux down, Scharfetter and Gummel's (exact for the exponential profile between the two
middles, so the discrete rest state is the thermodynamic one at any dz and any step):

  Jᵢ = Dᵢ A / dz · [B(−Φᵢ + zᵢΔ) cᵢᵘ − B(Φᵢ − zᵢΔ) cᵢˡ],   B(x) = x / (eˣ − 1)

- Δ = F(φˡ − φᵘ)/RT, the field that carries no current: the root of Σ zᵢ Jᵢ = 0 over the ions (a sum that falls as
  Δ rises, so one root). Today's Nernst–Planck at no current is this to first order.
- B(0) = 1 exactly, and B is a series near 0 (from the core's own `exp`, the same bits everywhere).
- The rest state is cᵢˡ / cᵢᵘ = exp(Φᵢ − zᵢΔ): μ̃ᵢ the same in both.
- **Half-way to rest.** A species moves no further than half the way to the rest split of what the two layers
  hold, N = cᵘVᵘ + cˡVˡ at cˡ = cᵘ e^(Φ−zΔ). Today's half-way to equal is its Φ = 0.
- **Liquids** (`liquids_cross`, Stage 99) keep their activity drive, (aᵘ − aˡ) / γ, with the field's B:
  B(−Φ) aᵘ − B(Φ) aˡ, Φ = (M − v̄ρ) a dz / RT. Ethanol's v̄ρ is more than its M: it rises.
- **The ledger.** What moves changes the column's weight; Stage 426's bracket books the weight's work as heat on
  gravity's edge (Z1), so the flux down the total potential is the second law's (T2). With M9 off, what is dissolved
  weighs nothing in the ledger either: the change of the column's potential energy that its diffusion and the merging
  of alike layers make is set aside (`Weighed::unweighed`, read by Z1). Without it T2 fired: a salt diffusing up a
  field with no pull back was booked as cooling its layers.
- **A 1:1 salt** at rest: each ion carries half its weight. Electroneutral layers need c₊ˡ/c₊ᵘ = c₋ˡ/c₋ᵘ, so
  Δ = (Φ₊ − Φ₋)/2 and the salt's ratio is e^((Φ₊ + Φ₋)/2).
- **Newton's root.** Δ from the linear first order (Σ z c σ / Σ z² c), then Newton's on Σ zᵢ Jᵢ, 12 rounds at most.
- **What V5 does not take.** The buoyancy is the column's weight, which the ledger books whatever V5's chemistry
  reads: the drift keeps (M − v̄ρ) with V5 off. M9 off takes the field's part away (Φ its activity's alone).

| Case | Φ over 1 cm | Rest contrast over 10 cm |
|---|---|---|
| NaCl, 1 g | 1.7e-6 | 1.7e-5 of its concentration |
| NaCl, 4,000 g | 6.6e-3 | 1.7 % over 5 cm |
| Ethanol in water, 1 g | −3.6e-7 | rises |

## 2. A layer the field orders

A uniform solution is one layer, and a drift between layers alone never acts on it. A layer whose rest state over its
own height differs from top to foot by more than `SPLIT_ABOVE` (the contrast's unit, a thousandth of its mass in what
is dissolved, or a kelvin) splits in halves, one split a step, as a steep step between two layers does. The rest
contrast is Σ wᵢ |σᵢ| h, w the mass share and σ the rest exponent a metre (the ions' at the linear held field,
`rest_exponents`). At 1 g no layer splits (NaCl at 1 M over 10 cm: some 4e-4 of the unit). 1 M at 4,000 g over 4.6 cm
is 0.8 of it, and stays one layer, its gradient its profile's; 3 M splits. In a centrifuge's field the column resolves
the gradient to the unit, 32 layers at most; `grow_columns` grows four spare layers for a field-ordered layer as for a
steep step.

Merging by likeness alone undid the split: two halves at rest are alike to MERGE_BELOW. So two alike layers merge only
where, as one, their field would not order them past the unit (`ordered_as_one`).

## 3. A layer's profile

Each layer keeps its amounts and its chemistry on its mean, as today, and carries a derived profile by height for each
species: Mason and Weaver's closed form for a closed layer of height h, uniform when its column was last mixed (σ its
rest exponent a metre at the layer's middle, b = σ/2, kₙ = nπ/h, z up from its floor):

  c(z, t) / c̄ = σh e^(−σz) / (1 − e^(−σh)) + e^(−bz) Σₙ Aₙ e^(−λₙt) (kₙ cos kₙz − b sin kₙz)

  Aₙ = 4bkₙ((−1)ⁿ e^(bh) − 1) / (h (b² + kₙ²)²),   λₙ = D (kₙ² + b²)

- At rest the profiles of a column's layers meet: the cells' rest split is the profiles' own exponential.
- **Its age:** `CellMeta::mixed_ticks` on the column's top, the world's tick its column was last mixed: stamped where
  the step stirred it or a pour landed on it (in `stratify()`'s loop, its process held off or not) and where its layers
  overturned. One a column, not a layer: a layer's own mixing is its column's. Saved (`mixed`), not digested: what
  the step does reads none of it. SD2 holds it (never in the future; as the step ends where the step mixed it).
- D is Stokes and Einstein's for a liquid in its mixture; the closed form's series runs to 4096 modes, stopped where
  they have faded past e^−745; |σh| past 600 or M9 or M1 off, uniform.
- The profile integrates to the layer's amount: its mean is 1 at every age (a gate, below), so no invariant reads it.
- **Declared (§20):** a layer's profile is a closed layer's, its neighbours' exchange not in it; its shape ideal (no
  thermodynamic factor). Within a layer the rest contrast is under the unit, so either is under a thousandth of its
  mass fraction.

## 4. The sedimentation potential

The no-current field Δ of each gap, summed from a column's top to its foot, RT/F a unit: what electrodes at the two
ends would read of the liquid. A salt's ions sediment as one; the field holds the lighter to the heavier. At rest for a
binary salt Δ = (Φ₊ − Φ₋)/(z₊ − z₋). The ions' volumes are on the conventional scale (Stage 427, H⁺ nought), so the
value is the convention's; the fluxes are not (a shift of z k in each ion's Φ is the field's). For NaCl the proton's
absolute volume, some −5 cm³/mol, moves the two ions' buoyant difference by more than itself: the sign too is the
convention's (§20 `conventional_ion_volumes`). 1 M NaCl at rest at 100,000 g in a 15 mL tube reads 1.641 mV against
(RT/F)(σ_Na − σ_Cl)/2 over its span's 1.652.

## 5. Gates

`native/tests/test_sedimentation.cpp`: a 15 mL tube (its air, eight layer cells), poured and spun; every step under
`check_all` (T2, Z1, SD2 among them).

| Gate | Condition | Result |
|---|---|---|
| Boltzmann's rest (SD1) | 3 M NaCl, 4,000 g, 4.6 cm, 200 steps of 1e4 s | splits, rests within 2 % |
| Resolution | 1 M NaCl, 100,000 g, 2,000 steps of 1,000 s | ≥ 16 layers, rests within 2 % |
| One layer at 1 g | 1 M NaCl, 200 steps of 1e4 s | one layer |
| M9 off | 1 M at 100,000 g | one layer; two strengths come to one (RT d ln a under 5 % of the weight), T2 holding |
| Ethanol rises | 10 % ethanol, 100,000 g, 400 steps of 5,000 s | layers, rests within 2 %, lighter below |
| SD1's self-test | two strengths unsettled, then settled | fires, then holds |
| Mason and Weaver | σ of 0.66, −0.3, 30 a metre, against a Crank–Nicolson solve | the profile at each age; its mean 1 |
| A layer's profile | 1 M at 4,000 g over 4.6 cm, then stirred | the closed form at its age; uniform once stirred |
| SD2's self-test | a trace with its mixing in the future, one left behind a stir | fires on each |
| Sedimentation potential | 1 M, 100,000 g | 1.641 mV, closed form 1.652 (within a tenth) |
| Svedberg to rest | 0.5 M in eight layers, 100,000 g, at 0.01, 0.05, 0.2 h²/D | mean height fell 134, 550, 1,229 µm; the closed form's 139, 544, 1,179 (within 5 %) |

- **Lamm's rising field** (s ω² r) needs a rotor's w₂: with the ultracentrifuge, T-SEP-10.
- **Measured:** a measured salt gradient (CsCl, Ifft, Voet and Vinograd 1961) needs caesium: it moves to T-SEP-10.
- **Deviation from the plan.** SEPARATION.md's second invariant, "a profile integrates to its layer's amounts", is the
  closed form's own (its mean 1, a gate): SD2 holds the profile's age instead, which the trace can corrupt.
  `mixing.brownian` (off: everything settles) has nothing to act on until grains drift by this law: T-SEP-11.

## 6. Records

`make verify-check` (on the runners, Linux) and `make sessions-check`: 70 experiments and both sessions the same, digest
for digest. Eight digests moved, every reading within its instrument's resolution, so their records are made again as
they are (`make records`):

| Experiment | Readings moved | The most, of its resolution |
|---|---|---|
| syringes | 58 | 0.0196 |
| battery | 141 | 6.95e-6 |
| galvanic_cell | 40 | 9.59e-5 |
| electroplating | 33 | 3.16e-5 |
| siphon | 14 | 5.9e-6 |
| iodide_electrolysis | 17 | 3.26e-6 |
| oil_and_water | 0 | 0 |
| capillary | 0 | 0 |

What moves them is the activity's part of the drift between layers and sides (Δ ln γ: a strong solution beside a weak
one), not the field's (1 g orders no layer). The experiments with one uniform solution a vessel are untouched.

## 7. Open

- **The explicit column is cap-bound.** Each gap's flux is explicit and capped half the way to its rest. With thin
  layers and steps far past dz²/D (a centrifuge's), the cap, not D, sets how fast a column comes to rest: the same rest,
  reached slower (the ethanol gate needed a shorter column and a uniform start). An implicit solve of a column's
  species (tridiagonal, Scharfetter and Gummel's) before T-SEP-3's long steps.
- **The cells' fluxes read the layers' means,** not their profiles' ends: a layer's end exchanges as its mean would.
  Under a step's worth, as a layer that would differ more splits.
- The experiments (`spin_a_solution`, `ethanol_rises`) come with T-SEP-3 and T-SEP-4.
