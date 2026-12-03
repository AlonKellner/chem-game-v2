> **Research notes, Stage 141 (2026-12-02).** Gathered by a research agent for the roadmap set (`../README.md`) and kept
> as written: not reviewed line by line. Claims marked [unverified] or (verify) were not confirmed at their source;
> nothing here enters `data/` until its row is verified (`docs/DATA_SOURCES.md`). File:line references are to main at
> e4a9352 (GAME_SPEC 0.137.1).

# R3: Analytical, physical and inorganic labs: physics, measured data, instruments

Research track R3 for the roadmap. Repo read (read-only): `.claude/worktrees/stage-139` at main e4a9352 (GAME_SPEC 0.137.1).

## How to read the markers

The project's rule is that a value is used only once its row is verified, and that a gate test runs the model at the
source's own conditions. Each number below carries one marker:

- **[V]**: read in this session from the cited page. It still needs its DATA_SOURCES row, but the reading is first-hand.
- **[R]**: from the cited standard reference, recalled and **not** re-read here. Read it before use.
- **[C]**: computed here from cited inputs. The arithmetic is shown.

The session's shared web-search budget ran out partway through. The items under "Open lookups" at the end were not
searched, so their values are [R] only.

---

## 0. What the engine has today (repo facts relevant to R3)

| Area | Where | What it gives R3 |
|---|---|---|
| Osmotic coefficient φ | `native/core/src/thermo.cpp` ~l.1301; GAME_SPEC §4.6 l.286, §10 | The solvent's activity `ln a_w = −φ ν m M_w` already exists, so the osmotic pressure `Π = −RT ln a_w / V̄_w` follows at no cost. GAME_SPEC §10 l.1651 lists "osmotic pressure" in the *full design* only. |
| Porous divider | GAME_SPEC §6 l.1113–1121; `data/walls.json` (3 mm, porosity 0.40, F 3.4, Bolève 2007) | Passes **solutes** at D/F, **blocks liquid**, keeps the surfaces **level**. A semipermeable membrane is the opposite on all three points (below). |
| Side-by-side cells | Stage 112, GAME_SPEC l.1069–1112 | Two columns per vessel with an analytic gradient profile across (`Edge::age`, erf profile). This is the natural host for a membrane or an electrode boundary layer. |
| Gas transport | GAME_SPEC §6 l.383; Stage 50 exchange l.1130–1160; `data/species.json` `air_diffusion` (NIST TN 2279 form); Stage 89 finite conductance | Fickian gas–air diffusion per species, bulk flow by conductance (Poiseuille / Churchill, l.606). No **molecular (Knudsen) flow**, and no HCl(g) species (only `hydrochloric_acid_aq`). |
| Liquids | §10 l.1653–1700; `data/liquids.json` | Water, ethanol, acetone, cyclohexane, dodecane and mercury: each one's density, compressibility, viscosity and surface tension (Mulero 2012). NRTL with the measured azeotropes (`docs/DATA_SOURCES.md` l.2129–2152: ethanol–water, Kamihama 2012, azeotrope at x 0.887). The LLE flash is Michelsen's. Mixture viscosity is ideal Grunberg–Nissan, mixture surface tension a volume mean (stated limits), and volume mixing ideal: the Redlich–Kister excess volume is in the §10 *full design* l.1645 only. |
| Volumes of solutes | §20 l.5015 | One constant apparent molar volume per solute (low confidence). It has no √c term, so partial molar volumes are flat. |
| Conductivity | §10 l.1766–1779; `instruments::conductivity_meter` | Nernst–Einstein λ° from D, and Onsager. It is ready for Werner-type ion counting once the complex ions have a D. |
| Optics | §12.4 (8–14 µm LWIR, 301 points); visible 380–780 nm at 1 nm (`spectrometer.hpp` `SPECTRUM_NM = 401`); `data/instruments.json` spectrophotometer: 380–780 nm, **4 nm band**, stray light 0.001, ±2 nm, A to 3.0, **no noise** | AAS lines below 380 nm, quinine's 350 nm excitation, HCl/DCl at 3.5–4.8 µm and I₂'s 0.1 nm structure are all out of reach as things stand. |
| Lines | NIST ASD lines for lamps and flames (Stage 82, 85; `docs/DATA_SOURCES.md` l.1734: Hα 656.279, Hβ 486.135, …; R_H within 2e-4 of 1.09678e7) | The Balmer/Rydberg lab already exists (`spectra`, experiment 54). Flame atoms come from a Boltzmann sum with calibrated shares, which is the core of an AES/AAS model. |
| Experiments present | `data/experiments.json` (75) | `mixtures` (ethanol–water boiling, no T-x-y sampling), `capillary` (Jurin's rise in 2, 1 and 0.5 mm tubes), `combustion` (a spirit burner, not a bomb; its tutorial cites the bomb value), `spectra`, `flames`, `complexes` (colours **calibrated**, not measured spectra: §20), `divider`, `conductivity`, `beer`, `kc`. |
| Electrochemistry | Stage 110 planned (memory: E = A/nF, Butler–Volmer, IR drop, current carried by transport numbers; now taken up with 139/140) | This is the base for potentiometry, CV and coulometry. |
| Statistics | `native/game/include/lab/notebook.hpp`; `instruments.hpp` | See §8. In short: an unweighted line fit with R² only, and readings that carry a fixed seeded **bias** but **no repeatability noise**, so replicates are identical. |

---

## 1. Osmosis, reverse osmosis, dialysis

### Governing laws

- **Equilibrium osmotic pressure.** The exact form is `Π = −(RT / V̄_w) ln a_w`. With an osmotic coefficient it
  becomes `ln a_w = −φ Σν m M_w`. The van 't Hoff limit is `Π = cRT`. References: Robinson & Stokes, *Electrolyte
  Solutions*, 2nd ed. (1959), ch. 2 [R]; Atkins, *Physical Chemistry*.
- **Flux across a membrane: Kedem–Katchalsky.**
  - Water: `J_v = L_p (ΔP − σ ΔΠ)`.
  - Solute: `J_s = ω ΔΠ + (1 − σ) c̄ J_v`.
  - σ is the reflection coefficient (1 means ideally semipermeable) and ω the solute permeability.
  - Source: Kedem & Katchalsky, *J. Gen. Physiol.* (1961), "A physical interpretation of the phenomenological
    coefficients of membrane permeability", https://pmc.ncbi.nlm.nih.gov/articles/PMC2195155 [V: citation and scope].
- **Reverse osmosis: the solution–diffusion form.** Water flux is `J_w = A (ΔP − ΔΠ_m)` and salt flux
  `J_s = B (c_m − c_p)`. Rejection is `R = 1 − c_p / c_f`. Concentration polarisation follows the film model
  `c_m / c_b = exp(J_w / k)`. Review: Okamoto & Lienhard, *J. Membr. Sci.* (2019), "How RO membrane permeability and
  other performance factors affect process cost and energy use: a review",
  https://dspace.mit.edu/bitstream/1721.1/122632/2/OKAMOTO%20Manuscript%20final.pdf [V: definitions, A in
  m³ m⁻² s⁻¹ Pa⁻¹, B in m s⁻¹; it reports conventional permeabilities around 3 LMH/bar for seawater RO and 8 LMH/bar
  for brackish RO as the thresholds above which further gains help little].
- **Thermodynamic form for this engine.** Drive the water by the difference in its chemical potential,
  `Δμ_w = V̄_w ΔP + RT Δln a_w`, and set `J_w = (L_p / V̄_w) Δμ_w`. This is Kedem–Katchalsky with σ = 1, written as an
  affinity. Entropy production `J_w Δμ_w / T ≥ 0` then holds by construction. It fits the project's habit of driving
  every flux by an affinity (Stage 110's E = A/nF).

### Measured data to gate against

| Quantity | Source | Value |
|---|---|---|
| Polyamide BW30-400 element (FilmTec/DuPont PDS Form 45-D01505) | https://cdn.shopify.com/s/files/1/0529/9529/3345/files/RO-FilmTec-BW30-400-PDS-45-D01505-en.pdf | [V] 10,500 gpd (40 m³/d) over 400 ft². Salt rejection 99.5 % stabilised, 99.0 % minimum. Measured at 2,000 ppm NaCl, 225 psi (15.5 bar), 25 °C, pH 8, 15 % recovery. |
| A and B for that element | Derived from the line above | [C] Flux: 10,500 gal/d = 1,656 L/h over 37.16 m², so J_w = 44.6 LMH. Feed: 2,000 mg/L NaCl = 0.0342 mol/L, so Π_f ≈ 2·0.0342·0.94·0.08314·298.15 ≈ 1.6 bar. Mean along the element with concentration polarisation: about 2 bar. A ≈ 44.6 / (15.5 − 2) ≈ **3.3 LMH/bar ≈ 9×10⁻¹² m s⁻¹ Pa⁻¹**. B ≈ J_w(1−R)/R ≈ **0.22 LMH ≈ 6×10⁻⁸ m/s**. Consistent with Okamoto & Lienhard's range. |
| Coupon-level A and B for SW30HR, BW30, XLE, NF90 | HKU paper with a Table 1 of commercial membranes, https://hub.hku.hk/bitstream/10722/284806/1/Content.pdf | Returned 403 here; not read. |
| Visking / regenerated cellulose: L_p, σ and ω for urea, glucose, sucrose | Ginzburg & Katchalsky, *J. Gen. Physiol.* 47:403 (1963), "The frictional coefficients of the flows of non-electrolytes through artificial membranes", https://rupress.org/jgp/article-pdf/47/2/403/1243105/403.pdf (abstract at https://pmc.ncbi.nlm.nih.gov/articles/PMC2195340) | [V] Two cellulose membranes of known thickness and water content, with tagged water, urea, glucose and sucrose. **The table values were not readable here.** This is the primary dataset for dialysis tubing. |
| Haemodialysis films and hollow fibres, diffusive and hydraulic | Klein, Holland et al., *J. Membr. Sci.* (1977) | [R] Not read. Dialyser ultrafiltration coefficients are quoted in mL h⁻¹ mmHg⁻¹ m⁻², and [C] 1 mL h⁻¹ mmHg⁻¹ m⁻² = 2.08×10⁻¹² m s⁻¹ Pa⁻¹. |
| Osmotic coefficients, electrolytes | Robinson & Stokes (1959) App. 8; Hamer & Wu, *J. Phys. Chem. Ref. Data* 1:1047 (1972) | [R] NaCl at 0.1 mol/kg: φ = 0.9324. The engine's Pitzer φ is already gated for its salts (e.g. H₂SO₄ within 2 %: §20 l.5003). |
| Osmotic coefficients, sucrose (the demo's solute) | Robinson & Stokes (1959) App. 8.6; Starzak & Mathlouthi, *Food Chem.* 96:346 (2006) | [R] φ ≈ 1.09 at 1 mol/kg. Not re-read (search budget). |
| Thistle-funnel / dialysis-bag osmometer demo | UW–Madison demo, after Shakhashiri, *Chemical Demonstrations* vol. 3 p. 286, https://www2.chem.wisc.edu/deptfiles/genchem/demonstrations/Gen_Chem_Pages/11solutionspage/osmotic_pressure_of_a_suga.htm | [V] Concentrated sucrose in a dialysis bag on a long vertical glass tube, immersed in water; the level rises slowly. |

### What the numbers imply for the demo

**NaCl at 0.1 mol/kg** [C]:

- `ln a_w = −0.9324·2·0.1·0.018015 = −0.00336`.
- `Π = 8.314·298.15·0.00336 / 1.807×10⁻⁵ = 4.6 bar`.
- The equilibrium head is `Π/ρg ≈ 47 m`.

**Sucrose at 1 mol/kg**: Π ≈ 27 bar, and the head about 275 m [C].

So **a thistle funnel never reaches equilibrium**. What students see is the *rate*:

- The rise is `dh/dt = L_p A_membrane (σΔΠ − ρ g h) / a_tube`.
- As the rise draws water in, it dilutes the funnel.
- Unstirred layers next to the membrane slow it further. These are the "concentration polarisation" that Ginzburg &
  Katchalsky discuss.

This makes a good gated simulation: L_p is measured, Π is the engine's own, and the rate falls out.

### Instruments

- **Thistle funnel osmometer**: a dialysis membrane tied over a funnel, with a graduated stem.
- **Dialysis bag**: Visking tubing. Its MWCO of 12–14 kDa is the vendors' figure [R]:
  https://www.avantorsciences.com/export/en/product/12120585/dialysis-tubing-visking.
- **Teaching RO cell**: a syringe or piston pressing feed onto a membrane coupon, with a conductivity meter on the
  permeate. The meter exists (Stage 65).
- **Van 't Hoff osmometer reading**: the height in the stem. Tubes, menisci and capillary already exist (Stage 96–100).

### How near the engine is: Medium

**What exists:**
- φ and `a_w` for every electrolyte.
- Side-by-side cells with a partition (Stage 112).
- Liquid heads, tubes and their menisci (Stages 96–102).
- Pistons and syringes (Stage 79) to apply ΔP for RO.
- Conductivity, to read the salt that passes.

**What is missing:**
1. A **membrane partition** kind (`CellMeta::Membrane`). It passes the solvent by `L_p Δμ_w / V̄_w`, passes each
   solute by its own ω (or B, which can be 0), and **lets the levels differ**. The porous divider holds them level, so
   the membrane must not. The hydrostatic difference enters ΔP through the existing heads.
2. **Neutral solutes** with a non-ideal activity, starting with sucrose. All 209 species in `data/species.json` are
   electrolytes, gases, liquids, indicators or dyes; there is no sugar. A Pitzer neutral self-interaction (λ_nn, μ_nnn)
   fitted to sucrose's φ is enough.
3. A **membrane that stretches** (the bag) is optional. Stating "rigid membrane" in §20 is the simple choice.

### Recommended approach

- **Equilibrium.** Add the membrane as a partition mode beside the porous divider. One edge carries the water by
  Kedem–Katchalsky with σ = 1, as a chemical-potential difference. Solutes are ω per species: 0 for sucrose on a
  polyamide RO membrane, and Ginzburg–Katchalsky's ω for urea or glucose through Visking.
- **Gates:**
  1. A sealed column stops at `ρgh = Π` (pure thermodynamics, no data needed beyond φ).
  2. A BW30 coupon at 15.5 bar and 2,000 ppm reproduces 44.6 LMH and 99.5 % with the derived A and B.
  3. Visking's L_p and σ reproduce Ginzburg & Katchalsky at their conditions.
- **Dialysis** is then the same edge with σ < 1 and large ω for small ions. A bag of NaCl plus starch (or a dye) in
  water loses its salt and keeps its starch: conductivity outside rises, while the colour stays inside.

---

## 2. Graham's law: effusion, and diffusion along a tube

### Laws

- **Effusion through a pinhole** (Knudsen regime: the orifice much smaller than the mean free path). The molar flux is
  `Φ = ¼ n v̄ A`, with `v̄ = √(8RT/πM)`, so the rate goes as `1/√M`. References: Graham, *Phil. Trans. R. Soc.*
  136:573 (1846) [R]; Knudsen, *Ann. Phys.* 28:75 (1909) [R]. The transitional regime needs a conductance that blends
  the molecular and viscous limits (Knudsen's formula).
- **The NH₃/HCl tube (the white ring) is interdiffusion in air, not effusion.**
  - Each gas obeys Fick's law with its own D in air.
  - With quasi-steady sources at concentrations c_A and c_B at the two ends and an instant reaction at the front,
    `x_A / x_B = D_A c_A / (D_B c_B)` [C, from steady Fick in series].
  - The ring's position therefore depends on the **vapour concentrations** above the two stock solutions as well as on
    the D ratio, and the D ratio (Chapman–Enskog) is not √(M_B/M_A).
  - This is exactly why real rings miss Graham's prediction, and the engine's Fick model would show it.
- **Graham's porous-plug "diffusiometer" and the porous-pot hydrogen demo** run in the Knudsen-diffusion regime,
  `D_K = (d_pore/3) v̄`. That regime gives Graham's √M ratio exactly and a transient overpressure. The dusty-gas model
  covers it (Mason & Malinauskas, *Gas Transport in Porous Media*, 1983 [R]).

### Data

| Source | Use |
|---|---|
| NIST TN 2279 (Burgess 2024), binary gas diffusion at 298.15 K and 1 atm, https://nvlpubs.nist.gov/nistpubs/TechnicalNotes/NIST.TN.2279.pdf [V: exists and is already the engine's form] | D(NH₃–air): the engine has 0.2346 cm²/s. D(HCl–air) must be added. |
| Marrero & Mason, *J. Phys. Chem. Ref. Data* 1:3 (1972), "Gaseous diffusion coefficients", https://srd.nist.gov/jpcrdreprint/1.3253094.pdf [V] | 74 recommended systems with correlations. |
| Waterloo *Chem 13 News*, quantitative NH₃/HCl demo, https://uwaterloo.ca/chem13-news-magazine/node/210 | [V via search snippet] A predicted ratio of 1.463, a tube about 130 cm long and 1.7 cm across, and a deposit mostly on the tube's floor (gravity). The article text itself did not load. |
| Purdue demo 4.19, https://chemed.chem.purdue.edu/genchem/demosheets/4.19.html; Colorado G420, https://www.colorado.edu/lab/lecture-demo-manual/g420-grahams-law-diffusion-nh3-and-hcl-diffusion; UW ammonium chloride ring, https://www2.chem.wisc.edu/deptfiles/genchem/demonstrations/Gen_Chem_Pages/05gasespage/rate_of_diffusion_the_amm.htm | [V] Procedure: the ring forms in 5–20 min. |
| Effusion timing: Graham's own 1846 tables [R] | A historical gate. A modern teaching gate would be a syringe emptying through a laser-drilled pinhole into vacuum. |

### Instrument

- **Diffusion version**: a long glass tube with cotton plugs and a metre rule. The deposit could be read by the
  engine's haze rendering.
- **Effusion version**: a pinhole between a gas syringe and the vacuum pump, with a stopwatch on the pressure gauge.
  The pump and gauge exist (Stage 54, 102).
- **Porous-pot demo**: an unglazed pot over a water manometer.

### How near: Near for the diffusion tube, Medium for effusion

**Diffusion tube**
- The Stage 50 exchange is per-species Fick along an edge.
- What a 1 m tube needs is **cells along the tube's axis**, or the Stage 112 analytic profile along it. Stage 97/98
  tubes are paths of slugs: gas slugs along a path, exchanging by D, is the general mechanism.
- It also needs **HCl(g)**, the vapour over concentrated hydrochloric acid (a Henry or VLE row for HCl–water; the
  measured data is in Fritz & Fuget, *Ind. Eng. Chem. Chem. Eng. Data Ser.* 1:10 (1956) [R]).
- Finally, a **gas-phase precipitation**: NH₃ + HCl → NH₄Cl(s). The species exists. The reaction is fast and
  diffusion-limited.

**Effusion**
- A **molecular-flow conductance**, `C = A v̄/4`, beside the Stage 89 viscous orifice law, with the Knudsen number
  choosing between them.

### Recommendation

- Add a Knudsen-regime conductance and a pore-diffusion edge. The latter is the porous divider's gas analogue: D_K in
  series with molecular diffusion, by Bosanquet's formula.
- **Gates:**
  1. The effusion-time ratio for He/N₂/CO₂ equals √M (a theory gate).
  2. The NH₃/HCl ring position against the Waterloo or Purdue measured ratio, reproduced at the stock solutions'
     measured vapour pressures. This gate shows *why* it departs from 1.46.

---

## 3. Chromatography

### Laws and references

**Plate theory** (Martin & Synge, *Biochem. J.* 35:1358 (1941) [V: citation via Wikipedia, "Partition
chromatography", https://en.wikipedia.org/wiki/Partition_chromatography])
- Retention: `t_R = t_M (1 + k)`, with `k = K V_s / V_m`.
- Plate count: `N = 16 (t_R / w)² = 5.54 (t_R / w_½)²`.
- Plate height: `H = L / N`.
- Resolution (Purnell): `R_s = (√N/4)·((α−1)/α)·(k/(1+k))`.
- For TLC and paper, the ideal retardation factor is `R_f = 1/(1+k)`.
- Craig's countercurrent distribution is the discrete plate model.

**Rate theory**
- *Packed columns*: van Deemter, Zuiderweg & Klinkenberg, *Chem. Eng. Sci.* 5:271 (1956), `H = A + B/u + C u` [R].
- *Open tubular*: Golay (1958),
  `H = 2D_m/u + [(1+6k+11k²)/(96(1+k)²)] d_c² u / D_m + [2k/(3(1+k)²)] d_f² u / D_s` [R].
- *HPLC reduced form*: Knox, `h = A ν^{1/3} + B/ν + C ν` [R].
- *Textbook*: Giddings, *Dynamics of Chromatography* (1965) [R].
- *Teaching treatments*: [V] https://chem.libretexts.org/Under_Construction/Purgatory/Chromedia/01Gas_Chromotography_(GC)/Gas_Chromotography%3A_Basic_Theory/13The_Van_Deemter_equation
- *Lab handout* (fit A, B and C from H against flow): [V]
  https://web.mnstate.edu/marasing/CHEM480/labls/LABS/VanDeemter/Determination%20of%20the%20optimum%20flow%20rate%20Agilent.pdf

**GC retention from thermodynamics**
- The partition coefficient is `K = ρ_s RT / (γ∞ p° M_s)`, where γ∞ is the solute's activity coefficient at infinite
  dilution in the stationary liquid (Conder & Young, *Physicochemical Measurement by Gas Chromatography*, 1979 [R]).
- The engine already has p°(T) and NRTL γ for its liquids. A GC of ethanol, acetone and cyclohexane on a stationary
  liquid needs only those solutes' γ∞ in that liquid.
- Kováts indices: Kováts, *Helv. Chim. Acta* 41:1915 (1958) [R].

**HPLC (reversed phase)**: the linear solvent-strength model, `log k = log k_w − S φ_organic` (Snyder, Dolan & Gant,
*J. Chromatogr.* 165:3 (1979) [R]).

**Paper and TLC solvent front**: Washburn, *Phys. Rev.* 17:273 (1921), `z² = (γ r cos θ / 2η) t` [R]. The engine
already has γ, the contact angle in Jurin's law (Stage 100) and η per liquid.

### A minimal model that reproduces a teaching chromatogram

The **equilibrium–dispersive model**:

```
∂c/∂t + F ∂q/∂t + u ∂c/∂z = D_a ∂²c/∂z²,   q = K c  (or Langmuir q = q_s b c/(1+bc) for tailing/overload),   D_a = H u / 2
```

(Guiochon, Felinger, Shirazi & Katti, *Fundamentals of Preparative and Nonlinear Chromatography*, 2nd ed. 2006 [R].)

**Discretised as a chain of mixing cells**, which is the plate model:

- Each cell holds a mobile and a stationary sub-phase in instant partition equilibrium.
- The number of cells is `N = L / H(u)`, with H from van Deemter terms. Those terms come from quantities the engine
  already knows: D_m (gas: `air_diffusion`; liquid: Stokes–Einstein), D_s, particle size and film thickness.
- Advection moves the mobile sub-phase one cell per `V_m/N` of eluent.
- A Gaussian of variance `L·H` and the right `t_R` emerge.
- Langmuir saturation gives tailing and overload.

**Every step is a `transfer`**, so conservation is exact. Two engine pieces line up with this:

- Stage 47 layers and Stage 97/98 tube paths are already chains of cells and slugs along a path.
- "Columns split where neighbours differ steeply" (the user's adaptive-columns idea, memory `electrochemistry-stage-110`)
  is exactly how to keep N cheap: cells are needed only where the band is.

**For TLC and paper**, the same chain runs vertically:

- The front advances by Washburn's law.
- The stationary phase holds each solute by an adsorption constant (silica) or a partition into bound water (paper).
- The spot's R_f is the front-to-spot ratio.
- The spot is drawn by the optical pass as a coloured stain, a spectral texture.

### Data to gate against

| Source | What |
|---|---|
| NIST Chemistry WebBook gas-chromatography retention indices (per compound, Mask=2000), https://webbook.nist.gov/chemistry/ [R] | Kováts I for ethanol, acetone and cyclohexane on standard non-polar and polar phases. |
| Agilent and Restek carrier-gas van Deemter curves, e.g. https://www.agilent.com/cs/library/eseminars/Public/carrier%20gas.pdf [V: exists] | The H against u minimum for N₂, He and H₂. Helium's optimum velocity is about 2.5× nitrogen's (secondary: https://casrai.org/guides/van-deemter-equation-gas-chromatography [V]). |
| RSC TLC of analgesics (aspirin, caffeine on silica), https://edu.rsc.org/resources/thin-layer-chromatography-and-analgesics-16-18-years/4017357.article [V: exists]; UMass TLC, https://people.chem.umass.edu/mcdaniel/CHEM-267/Experiments/TLC/TLC.pdf [V] | R_f by condition. R_f is condition-specific, so any value must be gated against one stated plate and eluent. |
| Spinach pigments by TLC and column: LibreTexts / Triton, https://chem.libretexts.org/Courses/Triton_College/Organic_Chemistry_I_Lab_Manual_(CHM_234)/5%3A_Thin-Layer_Chromatography_(TLC) [V] | A visually rich teaching chromatogram, but it needs pigment spectra and solvents the engine lacks. |
| γ∞ data: DECHEMA *Activity Coefficients at Infinite Dilution* (Gmehling, Tiegs, Medina, Soares, Bastos, Alessi, Kikic) [R] | GC partition coefficients from γ∞. |

### Instruments

- **Paper and TLC**: a chamber (a beaker with a lid, which exists), a plate item and a rule.
- **Column**: a burette-like glass column (the burette exists, Stage 52) with fraction collection into test tubes.
  Fractions can be read by the spectrophotometer.
- **GC**: an oven, a column path, a TCD or FID detector reading the exit cell's molar flux over time, and the logger
  (Stage 54).
- **HPLC**: a pump plus a UV detector. That detector is the existing Beer–Lambert flow cell.

### How near: Medium for column and TLC, Far for GC and HPLC

- The cells-along-a-path machinery, partition equilibria, D values and logger all exist.
- **Missing pieces:**
  - a stationary phase as a species host, with adsorption or partition equilibria;
  - Washburn wicking in a porous strip;
  - coloured or UV-absorbing analytes;
  - for GC, a hot carrier-gas path with its injector and detector.

### Recommendation

Start with **column chromatography of two dyes**, then TLC:

- *Column*: two dyes with measured visible spectra, e.g. methyl orange and methylene blue, or the engine's indicators,
  on alumina or silica.
- *TLC*: the same chain, stood vertically, with Washburn's law.
- *GC*: later, built on the same chain with gas mobile phase and γ∞.
- *Gate*: the plate count and t_R of a stated column against a published teaching chromatogram. The model needs only K
  and H, so the gate is the van Deemter fit (A, B, C) of a cited curve reproduced from its D_m and particle size.

---

## 4. Electroanalysis (built on Stage 110)

### Potentiometry and ion-selective electrodes

**Laws**
- Nernst.
- Nikolsky–Eisenman: `E = E° + (RT/z_iF) ln(a_i + Σ_j K_ij^pot a_j^{z_i/z_j})`.
- IUPAC recommendations on determining K_ij (separate-solution and fixed-interference methods): Buck & Lindner,
  *Pure Appl. Chem.* 66:2527 (1994) [R].

**Data**

| Report | Scope | Link |
|---|---|---|
| IUPAC Part I (Umezawa, Bühlmann, Umezawa, Tohda, Amemiya), *Pure Appl. Chem.* 72:1851–2082 (2000) | Inorganic cations, with conditions, slopes and linear ranges | https://www.iupac.org/publications/pac/pdf/2000/pdf/7210x1851.pdf [V] |
| Part II | Inorganic anions, 74:923 (2002) | https://publications.iupac.org/publications/pac/2002/pdf/7406x0923.pdf [V] |
| Part III | Organic ions, 74:995 (2002) | https://publications.iupac.org/publications/pac/2002/pdf/7406x0995.pdf [V] |
| Fluoride electrode | Frant & Ross, *Science* 154:1553 (1966): LaF₃ crystal; hydroxide interferes, K_F,OH of order 0.1 | [R] |

**Gran plots**: Gran, *Analyst* 77:661 (1952) [R]. Before the endpoint, `(V₀+V)·10^{±E/S}` is linear in V. This needs
only the electrode's E and the burette, so it is a pure notebook function (a derived column, which exists in S1).

**Engine**
- Stage 110's electrode is a half-reaction whose affinity sets E. A glass or LaF₃ ISE is an ion-exchange membrane
  potential, `(RT/zF) ln(a_i,out / a_i,in)`, plus the Nikolsky term. Single-ion activities need a convention:
  Bates–Guggenheim, as for pH (the NBS/IUPAC 2002 pH recommendations, Buck et al., *Pure Appl. Chem.* 74:2169 [R]).
- The Henderson liquid-junction potential would replace Stage 110's "no junction potential" if accuracy at the mV
  level matters [R: Henderson 1907].
- **How near**: Near, once Stage 110 lands. The pH meter is already an instrument (Stage 50).

### Cyclic voltammetry

**Laws** (Bard & Faulkner, *Electrochemical Methods*, 2nd ed. 2001, eq. 6.2.19 [R])
- Randles–Ševčík: `i_p = 0.4463 nFAC (nFvD/RT)^{1/2}`, which at 25 °C is `2.69×10⁵ n^{3/2} A D^{1/2} C v^{1/2}`
  (A cm², D cm² s⁻¹, C mol cm⁻³, v V s⁻¹). Originals: Randles, *Trans. Faraday Soc.* 44:327 (1948); Ševčík,
  *Collect. Czech. Chem. Commun.* 13:349 (1948) [R].
- A reversible couple's peak separation is about 57/n mV. For quasi-reversible kinetics, ΔE_p(k°) follows Nicholson,
  *Anal. Chem.* 37:1351 (1965) [R].
- Teaching guide: Elgrishi et al., *J. Chem. Educ.* 95:197 (2018), doi:10.1021/acs.jchemed.7b00361 [R].
- The 25 °C form, with a lab handout: [V] https://www.uv.es/qflab/2022_23/descargas/cuadernillos/qf2/ingles/REV%20P2_Ingles-NEW.pdf

**Data**

| Couple | Source | Status |
|---|---|---|
| Ferri/ferrocyanide in KCl | Konopka & McDuffie, *Anal. Chem.* 42:1741 (1970) | [R] D_ox ≈ 7.2×10⁻⁶, D_red ≈ 6.7×10⁻⁶ cm² s⁻¹ in 0.1 M KCl. Konopka's thesis on the method: https://orb.binghamton.edu/dissertation_and_theses/165 [V: the method, not the values]. |
| Ferri/ferrocyanide | Roffel & Graaf, *J. Chem. Eng. Data* 22:300 (1977), doi:10.1021/je60074a004 | [V: exists; PDF not readable here]. |
| Ferrocene in acetonitrile, 0.1 M TBAPF₆ | Wang, Rogers & Compton, *J. Electroanal. Chem.* 648:15 (2010) | [V: activation energies of 7.1 kJ/mol (Fc) and 7.4 (Fc⁺), with D(Fc)/D(Fc⁺) ≈ 1]. D(Fc) ≈ 2.4×10⁻⁵ cm² s⁻¹ [R]. |

Ferrocene needs acetonitrile and an electrolyte the engine lacks. **Ferricyanide in KCl** is the right first couple: it
is aqueous, and K⁺ and Cl⁻ exist. k° is electrode-surface dependent (about 0.01–0.1 cm/s [R]), so state it as
calibrated.

**Engine**
- CV is a 1-D diffusion-layer problem with µm-scale profiles near the electrode, far finer than a cell.
- Following the user's "profile, not cells" preference (memory `gradients-as-profiles`), use the **convolution
  (semi-integral) form**, which is exact for planar semi-infinite diffusion and needs no grid:
  `c_O(0,t) = c_O* − I(t)/(nFA√D_O) ⊛ (πt)^{-1/2}`. The Riemann–Liouville semi-integral is computed by the G1 algorithm
  (Oldham & Spanier; Bard & Faulkner §6.7 [R]).
- With Butler–Volmer at the surface, each step solves one scalar equation for I.
- The charge passed moves amounts between the electrode film and the bulk cell by `transfer`, so the matter ledger
  closes.
- **Instrument**: a potentiostat with WE/RE/CE and a sweep generator, plus a plotted I–E curve (a notebook plot).
- **How near**: Medium. It needs Stage 110, a potentiostat item, and the semi-integral layer.

### Coulometry and Karl Fischer

**Faraday's law**: `Q = nF·Δn`, with F = 96 485.332 12 C/mol (CODATA 2018 [R]:
https://physics.nist.gov/cgi-bin/cuu/Value?f).

**Constant-current coulometric titrations**: e.g. electrogenerated I₂ for ascorbic acid or As(III), or
electrogenerated OH⁻ for acids. These are Stage 110 electrolysis with an endpoint detector.

**Karl Fischer**
- The overall reaction in methanol is `H₂O + I₂ + SO₂ + CH₃OH + 3 RN → [RNH]SO₄CH₃ + 2 [RNH]I`, 1:1 I₂:H₂O. Fischer,
  *Angew. Chem.* 48:394 (1935) [R]. The stoichiometry is ideal in methanol and drifts toward 1:2 in aprotic media:
  [V] https://en.wikipedia.org/wiki/Karl_Fischer_titration, and Mettler Toledo's principle page
  https://www.mt.com/ph/en/home/library/guides/lab-analytical-instruments/karl-fischer-titration-guide-principle.html [V].
- Coulometric KF takes 2 e⁻ per H₂O, so [C] 2·96485.33/18.015 = **10.71 C per mg of water**.
- The standard is sodium tartrate dihydrate, [C] 2·18.015/230.08 = **15.66 % water**.
- Methods: ISO 760; USP <921>; Ph. Eur. 2.5.12/2.5.32 [R].
- The end point is **bipotentiometric** ("dead stop"): a small constant current between two Pt pins, whose voltage
  collapses once free I₂ persists.
- **Engine**: it lacks methanol, SO₂, the base and the pins. A first version can model only the 1:1 stoichiometry
  against I₂ and the dead-stop signal, as a function of [I₂] and [I⁻] at two polarised Pt pins. That is Stage 110
  kinetics again (a reversible I₂/I⁻ couple). Iodine and iodide species already exist.
- **How near**: Medium to Far, because of the solvent chemistry.

---

## 5. Atomic absorption and emission, fluorescence, standard addition

### AAS, AES and ICP basics

**Laws**
- Population: Boltzmann, `N_j/N_0 = (g_j/g_0) e^{−ΔE/kT}`.
- Ionisation, the ICP and the flame's ionisation interference: Saha [R].
- Absorption cross-section: `σ(ν) = (e²/4ε₀m_ec) f φ(ν)`, with a Voigt profile (Doppler plus pressure broadening).
- A hollow-cathode line much narrower than the absorption line gives `A = 0.434 σ_peak N l`.
- Linearity fails from self-absorption and from stray light. The engine models stray light, 0.001 [V repo].
- References: Walsh, *Spectrochim. Acta* 7:108 (1955) [R]; Welz & Sperling, *Atomic Absorption Spectrometry*, 3rd ed.
  (1999) [R].

**Line data**: the NIST ASD, https://physics.nist.gov/PhysRefData/ASD/lines_form.html (g, A_ki, f). The engine already
uses it [V repo: DATA_SOURCES l.1734].

**Gate data**

| Source | What | Status |
|---|---|---|
| Agilent *Flame AAS Analytical Methods*, copper page (copy at https://diverdi.colostate.edu/C442/references/other/copper%20in%20rolling%20papers/aas%20methods%20-%20copper-%20agilent.pdf) | Lines and working ranges: 324.7, 327.4, 217.9 and 249.2 nm, each with its working range, at 4 mA, air–acetylene, oxidising flame, 0.5 nm slit | [V]. The search's reading of the units, µg/L, is probably µg/mL and must be checked. |
| PerkinElmer *Analytical Methods for AAS* (copy at https://www.sdu.dk/-/media/files/om_sdu/institutter/fkf/apparatlab/aaperkin+elmer+guide+to+all.pdf) | Characteristic concentrations, the concentration giving A = 0.0044, per element | [V: exists; values not read] |
| ICP robustness | Mermet's Mg II 280.27 / Mg I 285.21 nm ratio, about 8–10 in a robust plasma (Mermet, *Anal. Chim. Acta* 250:85 (1991)) | [R] |

**The spectral range is the key engine finding.** Most AAS resonance lines lie **below 380 nm**:

| Below 380 nm | Within 380–780 nm |
|---|---|
| Cu 324.7, Zn 213.9, Fe 248.3, Mg 285.2, Pb 283.3 / 217.0, Ni 232.0, Cd 228.8 | Na 589.0, K 766.5, Li 670.8, Ca 422.7, Sr 460.7, Ba 553.5 |

The engine's range is 380–780 nm (`spectrometer.hpp`). Flame photometry and AAS of alkali and alkaline-earth metals
fit today. Transition-metal AAS and the ICP need a **UV extension** (190–380 nm). That can be **instrument-only**: the
AAS beam's absorbance is computed from line data and N without rendering UV through the scene, much as the
spectrophotometer already samples absorbance. This parallels the IR case in §6.

**Engine**
- The Stage 82 flame already has "atoms' lines ... by a Boltzmann sum and calibrated shares" (§20 l.5040). The atoms'
  share is the atomisation efficiency β. That makes it **one calibrated number per element per flame, gated to a
  cookbook characteristic concentration**.
- An AAS is a hollow-cathode lamp (Stage 85 lamps are NIST lines) through the flame into a monochromator and detector.
- Flame AES is today's flame and viewer plus a photometer.
- **How near**: Near for flame photometry of Na, K, Li and Ca. Medium for AAS in the visible. Far for UV elements and
  the ICP.

### Flame photometry with an internal standard

- Na and K are read with Li added as the **internal standard**, a classic lab, with K's ionisation suppression as the
  matrix effect.
- The degree of ionisation by Saha at a stated flame temperature is an [R] row to fetch, e.g. Na about 1–5 % in
  air–propane [R].
- This is the cheapest analytical-course addition. It uses the existing `flames` bench, lines and viewer.

### Fluorescence and Stern–Volmer

**Laws**
- Stern–Volmer: `F₀/F = 1 + K_SV[Q] = 1 + k_q τ₀ [Q]` (Stern & Volmer, *Phys. Z.* 20:183 (1919) [R]).
- Inner-filter correction: Lakowicz, *Principles of Fluorescence Spectroscopy*, 3rd ed. (2006), ch. 2 and ch. 8 [R].

**Data**
- *Quinine with chloride*, the canonical teaching pair:
  - K_SV depends markedly on the acid concentration and on ionic strength [V: search abstracts; details at
    https://acnpsearch.tweb-dev.unibo.it/singlejournalindex/22305355 and /73358905].
  - Teaching sources: *J. Chem. Educ.* 82:302 (2005) and 67:1065 (1990), PDFs at
    https://diverdi.colostate.edu/C431/experiments/time%20domain%20fluorescence/chemical%20references/j_chem_ed_2005_v82_p302.pdf
    and
    https://diverdi.colostate.edu/C372/experiments/time-domain%20fluorescence%20of%20quinine%20and%20quenching%20by%20chloride/references/j_chem_ed_1990_v67_p1065.pdf
    [V: exist; PDFs not machine-readable here].
  - Colorado State's lab road map uses about 50 µM quinine in 50 mM H₂SO₄:
    https://diverdi.colostate.edu/C372/experiments/steady%20state%20fluorescence%20of%20quinine%20and%20quenching%20by%20chloride/road_map_steady_state_fluorescence.pdf [V].
  - Quinine's quantum yield is 0.546 in 0.5 M H₂SO₄ (Melhuish, *J. Phys. Chem.* 65:229 (1961); IUPAC: Brouwer,
    *Pure Appl. Chem.* 83:2213 (2011)) [R].
- *Fluorescein*: quantum yield about 0.93 in 0.1 M NaOH (Magde, Wong & Seybold, *Photochem. Photobiol.* 75:327 (2002))
  [R]. Excitation at 490 nm and emission at 515 nm are both inside the engine's visible range. Iodide quenches it.

**Engine**
- GAME_SPEC §12 already designs a `fluoresce` effect: an excitation and emission distribution with a quantum yield
  (l.1940, l.2020).
- Quinine needs 350 nm excitation, which is UV. **Fluorescein, quenched by iodide, works entirely in the visible.**
- The instrument is a fluorimeter: a 90° geometry, excitation and emission monochromators, and a PMT.
- **How near**: Medium. The effect is designed in §12 but not implemented for a solute.

### Standard addition and internal standards

- These are **statistics and notebook features**, not physics (§8).
- Standard addition fits a line and extrapolates to the x-intercept, with its error s_xE (Miller & Miller, *Statistics
  and Chemometrics for Analytical Chemistry*, 6th ed. 2010, §5.8 [R]). It corrects multiplicative matrix effects,
  which needs the engine to *have* matrix effects: ionisation suppression in the flame, inner filter in fluorescence,
  and the ionic strength's effect on ISE activity (already there through Pitzer). Reference: Harris, *Quantitative
  Chemical Analysis*, ch. 5 [R].
- An internal standard is a ratio of two signals in one sample.

---

## 6. Physical chemistry labs

### 6.1 Partial molar volumes

**Laws**: `V̄_i = (∂V/∂n_i)_{T,P,n_j}`, found by the method of intercepts. For electrolytes, Masson's rule
`φ_V = φ_V° + S_v √c`, with the Debye–Hückel limiting slope. Pitzer's volumetric extension comes from
`V^ex = ∂G^ex/∂P`: Rogers & Pitzer, *J. Phys. Chem. Ref. Data* 11:15 (1982), volumetric NaCl(aq) [R].

**Data**
- NaCl(aq): Archer, *J. Phys. Chem. Ref. Data* 21:793 (1992) [R]; Millero, *Chem. Rev.* 71:147 (1971) [R].
- Ethanol–water densities: OIML R 22, *International Alcoholometric Tables* (1975),
  https://www.oiml.org/en/files/pdf_r/r022-e75.pdf [R]; Bettin & Spieweck, *PTB-Mitt.* 100:457 (1990) [R].

**Engine**
- §20 l.5015 has one constant apparent molar volume per solute.
- Stage 108 mixes liquids with ideal volumes. The Redlich–Kister excess volume (water–ethanol contraction, about 3.5 %
  at the maximum [R]) is only in §10's full design.
- The density instruments exist (balance, ISO glassware), and a pycnometer is a fixed-volume flask. A vibrating-tube
  density meter is a later instrument.

**Recommendation**
- Add V^E for liquid pairs by Redlich–Kister, fitted to OIML R22 for ethanol–water.
- Add a pressure derivative of the Pitzer parameters, or simply φ_V(√m), for NaCl.
- Both enter the engine's Gibbs function as `∂G/∂P`, so the thermodynamics stays one function. The engine's potential
  already has the `V p` term (§10, "Liquids that give").
- **Gate**: a pycnometer at 25 °C reproduces OIML's density at several mass fractions.
- **How near**: Near (data and a term).

### 6.2 Binary liquid–vapour diagram and azeotrope

**What exists**
- NRTL for ethanol–water, fitted to Kamihama et al. 2012 (*J. Chem. Eng. Data* 57:339; 21 points at 101.3 kPa).
- Further pairs with azeotropes (DATA_SOURCES l.2136–2152), the heteroazeotrope of water and cyclohexane, and the
  experiment `mixtures`, which boils mixtures and notes a vapour richer in ethanol.

**What a T-x-y lab needs**
- A **reflux still that samples condensate and residue** at steady state (an Othmer still: a condenser with a
  take-off).
- A **composition analysis**:
  - By refractometer. An Abbe refractometer reads n_D. The engine's index is a volume mean (§20), so measured n_D(x)
    is needed. Ethanol–water n_D has a maximum near 80 wt % [R], which makes it a poor analytic pair.
  - By density (the pycnometer, 6.1), which suits ethanol–water.
- A cleaner **maximum-boiling pair**, acetone–chloroform, needs chloroform.

**Data**: the DDB free VLE samples, https://www.ddbst.com/en/EED/VLE/VLE%20Ethanol%3BWater.php [R]; NIST
ThermoML, https://trc.nist.gov/ThermoML/ [V: archive exists].

**How near**: Near (instruments only).

### 6.3 Three-component (ternary) phase diagram

**Classic system**: water–acetic acid–chloroform. Data:
- Senol, *Fluid Phase Equilib.* (2006) at 293.15 K, https://trc.nist.gov/ThermoML/10.1016/j.fluid.2006.02.017.html [V];
- Kartzmark & Campbell (1962) at 25 °C, VLE, densities and a large two-liquid region [V: search];
- Sørensen & Arlt, DECHEMA *LLE Data Collection* [R].

**The engine already has a candidate ternary**: water–ethanol–cyclohexane. All three liquids exist; water–cyclohexane
splits, ethanol joins both. Data: Plackov & Stern, *Fluid Phase Equilib.* 71:189 (1992) [R].

**Engine**
- Michelsen's flash on NRTL handles three liquids (§10, Stage 99).
- **The gap is the cloud point.** §20 says "a stirred beaker of oil and water shows two clear layers, never a cloudy
  emulsion". Titrating to turbidity needs **droplet haze when a stirred cell holds two liquids**. The haze model
  exists for particles (single scattering, §20).
- **Gate**: the binodal and tie lines. NRTL from binaries alone may miss ternary tie lines, so fit to the ternary data
  or state the error.

**How near**: Medium.

### 6.4 Adsorption isotherms (acetic acid on charcoal)

**Laws**: Langmuir, *J. Am. Chem. Soc.* 40:1361 (1918), `q = q_m K c/(1+Kc)`; Freundlich (1906),
`q = k c^{1/n}` [R].

**Lab sources**
- Scranton handout, https://www.scranton.edu/faculty/baumann/courses/labs/363-12.pdf [V];
- Garland, Nibler & Shoemaker, *Experiments in Physical Chemistry*, 8th ed. (2009) [R];
- the solvent effect on the acetic acid dimer's adsorption on charcoal, doi:10.1039/FT9959103949 [V: exists].

Isotherm constants depend on the charcoal lot (surface area of hundreds to about 1500 m²/g [R]). They are
**calibrated** values in `sources.json`'s terms, gated to one cited dataset.

**Engine**
- Langmuir is exactly a site-binding equilibrium, `S + A ⇌ SA`, with `μ_SA = μ° + RT ln(θ/(1−θ))`. It fits the fast
  equilibria the engine uses for precipitates and complexes (Stage 76/85). The charcoal is a solid species carrying
  sites.
- The analysis is an NaOH titration of the filtrate, which exists (`titration`, `standardise`, filtering).

**How near**: Near.

### 6.5 Viscosity (Ostwald viscometer)

**Laws**
- Hagen–Poiseuille: `Q = πr⁴ΔP/(8ηL)`.
- In kinematic form with the kinetic-energy (Hagenbach) correction: `ν = C t − B/t`.
- Viscometer specifications: ISO 3105:1994, ASTM D446 [R].
- Mixture interaction (Grunberg & Nissan, *Nature* 164:799 (1949)): `ln η = Σx_i ln η_i + x₁x₂G₁₂` [R].

**Data**
- Water: η(20 °C) = 1.0016 mPa·s, IAPWS R12-08 (Huber et al., *J. Phys. Chem. Ref. Data* 38:101 (2009)),
  https://www.iapws.org/relguide/viscosity.html [R].
- Ethanol–water viscosity peaks at about 40–50 wt % [R; e.g. Khattab et al., *J. Chem. Eng. Data* 57 (2012)].

**Engine**
- Stage 98 tubes have Poiseuille plus Churchill's friction with entrance losses (§6 l.606). The Ostwald viscometer is
  "a glass tube path between two bulbs" timed between marks. It is very near.
- **Gaps:**
  - Mixtures use the ideal Grunberg–Nissan form, so ethanol–water has no viscosity maximum. Add G₁₂ per pair.
  - Stokes settling uses water's viscosity at 20 °C for every liquid (§20). A falling-ball viscometer needs the
    liquid's own η(T).

**How near**: Near.

### 6.6 Surface tension

**What exists**: `capillary` (Jurin), with per-liquid σ(T) from Mulero 2012 and mixtures as a volume mean. The stated
limit is that a little ethanol lowers water's tension far more than its share.

**Physical-chemistry lab**: σ against concentration of ethanol or a surfactant, then the Gibbs adsorption
`Γ = −(1/RT) dσ/d ln a`, or the Szyszkowski equation.

**Model**: Butler's equation, *Proc. R. Soc. A* 135:348 (1932) [R]. It uses the *activity model* (NRTL), so it is
consistent with the engine.

**Data**: Vázquez, Alvarez & Navaza, *J. Chem. Eng. Data* 40:611 (1995), aqueous alcohols at 20–50 °C [R]. Water:
IAPWS R1-76(2014), https://www.iapws.org/relguide/Surf-H2O.html [R].

**Other instruments**
- du Noüy ring, with the Harkins–Jordan correction (*J. Am. Chem. Soc.* 52:1751 (1930)) [R];
- drop weight or stalagmometer (Harkins & Brown, *J. Am. Chem. Soc.* 41:499 (1919)) [R];
- maximum bubble pressure (Sugden 1922) [R]. This one fits the engine's gas-through-tube bubbles.

**How near**: Near (a mixture law).

### 6.7 Bomb calorimetry

**Laws**: `q_V = ΔU`; `ΔH = ΔU + Δn_g RT`. Washburn corrections to standard states (Washburn, *J. Res. NBS* 10:525
(1933) [R]). Heat-leak corrections by Regnault–Pfaundler or Dickinson extrapolation.

**Data**
- Benzoic acid, NIST SRM 39j, certificate https://tsapps.nist.gov/srmext/certificates/39J.pdf [V: certificate exists,
  2007, 30 g units]. The specific energy, about 26.434 kJ/g, is [R]: the PDF did not render here.
- Naphthalene ΔcH° ≈ −5156 kJ/mol and sucrose ≈ −5645 kJ/mol: NIST WebBook [R].

**Engine**
- The existing `combustion` is a spirit burner; its tutorial cites the bomb value [V repo].
- **Gaps:**
  1. A rigid steel vessel **charged to about 30 atm O₂**. §20 says "a vessel is sealed only at the room's pressure
     (Stage 28)", and glass bursts at a calibrated pressure. This needs a gas cylinder with a regulator and a steel
     vessel kind.
  2. Ignition by fuse wire, an electrical energy input (Stage 110 circuits).
  3. Complete combustion as a fast reaction: the Stage 111 burning machinery.
  4. A jacketed water bucket. The calorimeter, thermometer and stirrer exist (Stage 52).
  5. Real-gas O₂ is about 1–2 % non-ideal at 30 atm [R]. The engine's gas is ideal: state it, or add a virial term
     (§10 full design).
- **Gate**: benzoic acid's certified energy reproduced by the energy ledger, within the Washburn terms.

**How near**: Medium.

### 6.8 Heat-capacity ratio (Clément–Desormes)

**Law**: `γ = ln(p₁/p₀) / ln(p₁/p₂)`; to first order, `γ ≈ h₁/(h₁−h₂)` in manometer heights. Derivations: LibreTexts
(Tatum), https://phys.libretexts.org/Bookshelves/Thermodynamics_and_Statistical_Mechanics/Heat_and_Thermodynamics_(Tatum)/08%3A_Heat_Capacity_and_the_Expansion_of_Gases/8.05%3A_The_Clement-Desormes_Experiment
[V]; YSU lab, https://mail.mjcrescimanno.people.ysu.edu/thermolab/3705_CdeS/CdeS_experiment.pdf [V].

**Data**: air γ = 1.400 at 300 K (Lemmon et al., *J. Phys. Chem. Ref. Data* 29:331 (2000)) [R]. Ar 1.667, CO₂ about
1.29: NIST WebBook fluid properties, https://webbook.nist.gov/chemistry/fluid/ [R]. Typical student results of 1.33–1.34
from heat loss and leaks [V: search].

**Engine**
- Flow work is booked explicitly ("heating by compression", §6). A stopcock is a finite-conductance edge (Stage 89),
  manometers exist (Stage 102), and wall rings exchange heat (Stage 53).
- The physics, including the realistic shortfall from heat exchange with the wall, falls out.
- Rüchardt's oscillating ball needs **inertia**: "columns settle without swinging" (§20). That is a gap.

**Gate**: an adiabatic expansion of ideal air reproduces `γ = Cp/Cv` from the species table, a theory gate.
Optionally, a cited student apparatus reproduces its reported shortfall.

**How near**: Near.

### 6.9 Fast kinetics: stopped flow and temperature jump

**Stopped flow**
- Fe³⁺ + SCN⁻: Clark, *J. Chem. Educ.* 74:1214 (1997) [V: citation]. Szeged handout:
  https://www.staff.u-szeged.hu/~aszucs/10Stoppedflow.pdf [V].
- Rate constants: Below, Connick & Coppel, *J. Am. Chem. Soc.* 80:2961 (1958). k_f for Fe³⁺ + SCN⁻ is about
  1×10² M⁻¹ s⁻¹, with a faster FeOH²⁺ path, so the apparent k depends on [H⁺] [R].
- **Engine**: FeSCN²⁺ is a fast equilibrium (Stage 85, `kc`). It needs kinetic constants instead. The rest is near:
  - Syringes exist (Stage 79), and two driven together into a cuvette make the mixer.
  - The spectrophotometer exists (Stage 55).
  - The logger needs ms sampling.
  - Adaptive steps (Stages 115–117) need to resolve a dead time of about 1 ms.
- **How near**: Medium.

**Temperature jump** (Eigen & de Maeyer, 1963 [R])
- Joule heating by a kV capacitor discharge through under 1 mL of a conducting solution, with µs relaxation:
  https://en.wikipedia.org/wiki/Temperature_jump [V].
- The reaction needs ΔH ≠ 0, and `1/τ = k_f([A]+[B]) + k_b`.
- Teaching use is rare; no *J. Chem. Educ.* experiment was found [V: search].
- **Recommendation**: low priority. If wanted, it is a Stage 110 capacitor discharge into a conductivity cell.

### 6.10 Quantum and spectroscopy labs

#### Particle in a box (conjugated dyes)

- `λ = 8 m_e c L² / (h (N+1))`, with N π-electrons and L the chain plus one bond at each end (Kuhn,
  *J. Chem. Phys.* 17:1198 (1949)) [R].
- Lab handouts: Gustavus, https://gustavus.edu/chemistry/pchem/Absorption_Dyes.htm (cites Kuhn; ε about
  2×10⁵ M⁻¹ cm⁻¹) [V]; Truman, https://chemlab.truman.edu/physical-chemistry/conjugated-dyes/ [V].
- λ_max in methanol [R]: 1,1′-diethyl-2,2′-cyanine about 523 nm, carbocyanine about 604 nm, dicarbocyanine about
  707 nm. All are inside 380–780 nm.
- Measured spectra: PhotochemCAD (Taniguchi & Lindsey, *Photochem. Photobiol.* 94:290 (2018)),
  https://www.photochemcad.com [R].
- **Engine**: the spectrophotometer covers this. It needs the dyes as species with **measured ε(λ)**, unlike §20's
  "every optical spectrum calibrated to the substance's known colour". `data/optics/permanganate.csv` is the precedent
  for a measured spectrum.
- **How near**: Near (data).

#### HCl/DCl rovibrational IR

Constants for H³⁵Cl X¹Σ⁺ from the NIST WebBook (Huber–Herzberg compilation),
https://webbook.nist.gov/cgi/cbook.cgi?ID=C7647010&Mask=1000 [V]:

| ω_e | ω_e x_e | B_e | α_e | D_e | r_e |
|---|---|---|---|---|---|
| 2990.9463 cm⁻¹ | 52.8186 cm⁻¹ | 10.593416 cm⁻¹ | 0.307181 cm⁻¹ | 5.3194×10⁻⁴ cm⁻¹ | 1.274552 Å |

Other constants: the NIST CCCBDB experimental diatomics table, https://cccbdb.nist.gov/expdiatomics.asp [V: exists].

[C] Band positions:
- HCl: the band origin ν₀ ≈ ω_e − 2ω_e x_e = 2885 cm⁻¹, which is **3.47 µm**.
- DCl: with the isotope factor ρ = √(μ_H/μ_D) ≈ 0.717, ν₀ ≈ 2091 cm⁻¹, which is **4.78 µm**.
- Line spacing is about 2B ≈ 21 cm⁻¹ for HCl and about 11 cm⁻¹ for DCl. The ³⁵Cl/³⁷Cl isotope splitting is about
  2 cm⁻¹, so an FTIR at ≤0.5–1 cm⁻¹ is needed.

Line lists: HITRAN, https://hitran.org (Gordon et al., *JQSRT* 277:107949 (2022)) [R]. This is the gate: line positions
and intensities at 296 K.

**Answer to "is 2–5 µm needed?" Yes.** The engine's 8–14 µm LWIR range (§12.4) cannot show HCl or DCl, nor the
organic course's C–H, O–H and C=O stretches (2.5–6 µm).

**Recommendation**: do not extend the *scene's* optical pass. Make the **FTIR an instrument** that computes
transmittance `exp(−Σ S_i φ_i(ν) N l)` from line lists (HITRAN) or measured cross-sections (organic gas/liquid IR from
the NIST WebBook / Coblentz spectra [R]) over 400–4000 cm⁻¹, as the spectrophotometer does for the visible. Also add
an **HCl(g)/DCl(g) species**; HCl(g) is shared with §2.

#### I₂ vibronic (B ← X) absorption

Constants from the NIST WebBook, https://webbook.nist.gov/cgi/cbook.cgi?ID=C7553562&Mask=1000 [V]:

| State | T_e | ω_e | ω_e x_e | B_e | r_e |
|---|---|---|---|---|---|
| X¹Σg⁺ (Barrow & Yee 1973) | 0 | 214.502 | 0.6147 | 0.037372 | 2.6663 Å |
| B³Π₀u⁺ | 15769.01 | 125.697 | 0.7642 | 0.029039 | 3.0247 Å |

Steinfeld et al.'s revised B-state analysis (ω_e′ = 125.273, 719 lines):
https://kb.osu.edu/items/87b52d9e-5c70-534d-8972-012dcad44083 [V].

- Students do a Birge–Sponer extrapolation to the B state's D₀.
- Cross-sections: Saiz-Lopez et al., *Atmos. Chem. Phys.* 4:1443 (2004) [R]; the MPI-Mainz UV/VIS Spectral Atlas,
  https://uv-vis-spectral-atlas-mainz.org [R].
- The lab is a heated cell of iodine vapour. Solid I₂'s vapour pressure is about 40 Pa at 25 °C (Gillespie & Fraser,
  *J. Am. Chem. Soc.* 58:2260 (1936)) [R]. The engine has `iodine_aq` but no solid or vapour I₂.
- **Engine**: 500–650 nm is in range, but the spectrophotometer's **4 nm band** (`data/instruments.json`) blurs the
  vibronic progression, which is about 1–2 nm apart near 540 nm. It needs a **high-resolution mode (≤0.2 nm)** over a
  narrow window, again instrument-only.
- **How near**: Medium.

#### Balmer series and the Rydberg constant

- This exists: the `spectra` experiment, with NIST ASD lines and R_H within 2×10⁻⁴ of 1.09678×10⁷ m⁻¹ [V repo].
- CODATA 2018: R∞ = 10 973 731.568 160(21) m⁻¹, https://physics.nist.gov/cgi-bin/cuu/Value?ryd [R].
- An extension is the **H/D isotope shift**: Hα 656.28 against Dα 656.10 nm, a 0.18 nm difference, which gives the
  reduced mass. It needs a 0.05 nm spectrometer mode and a deuterium lamp's NIST lines.

---

## 7. Inorganic

### 7.1 Crystal-field splitting from spectra

**Theory**: Tanabe & Sugano, *J. Phys. Soc. Jpn.* 9:753 (1954); Lever, *Inorganic Electronic Spectroscopy*, 2nd ed.
(1984); Figgis & Hitchman, *Ligand Field Theory and Its Applications* (2000) [R].

**Values** [R, to fetch from Lever's tables]:

| Ion | Bands (cm⁻¹) | Note |
|---|---|---|
| [Ti(H₂O)₆]³⁺ | 20 300 (≈493 nm) | One band; Δo directly |
| [Cr(H₂O)₆]³⁺ | 17 400 and 24 600 | |
| [Cr(NH₃)₆]³⁺ | 21 550 | |
| [Ni(H₂O)₆]²⁺ | 8 500, 13 800, 25 300 | Δo = 8 500 |
| [Ni(NH₃)₆]²⁺ | ≈10 750 | |
| [Ni(en)₃]²⁺ | ≈11 500 | |
| [Co(NH₃)₆]³⁺ | ≈21 000 and 29 500 | |

Racah B comes from the Tanabe–Sugano fit for d³ and d⁸.

**Engine**
- `complexes` shows colours that are **calibrated, not measured** (§20).
- Nickel ion, the copper ammines and the cobalt chloro complexes exist.
- **The Ni(II) series (water → NH₃ → en) is the best first lab.** Ni²⁺ exists. It needs NH₃-ligated Ni species with
  fast equilibria (β_n from Smith & Martell, NIST SRD 46 [R]), ethylenediamine, and measured ε(λ) per complex.
- Ni(H₂O)₆²⁺'s 8 500 cm⁻¹ band is at 1.18 µm (NIR). The visible pair is enough for Δo from Tanabe–Sugano, or extend
  the instrument to 1100 nm.
- **How near**: Near for the instrument, Medium for the data.

### 7.2 Magnetic susceptibility (Gouy and Evans balance; Evans NMR)

**Gouy force**: `F = (χ_v − χ_v,air) A B²/(2μ₀)`. Effective moment `μ_eff = 2.828 √(χ_M T)` (cgs). Spin-only moment
`√(n(n+2))` μ_B.

**References**
- Diamagnetic corrections: Bain & Berry, *J. Chem. Educ.* 85:532 (2008), doi:10.1021/ed085p532, "Diamagnetic
  Corrections and Pascal's Constants" [V: citation and contents via https://en.wikipedia.org/wiki/Pascal%27s_constants].
- Evans NMR method: Evans, *J. Chem. Soc.* 2003 (1959) [R; cited in TAMU notes,
  https://www.chem.tamu.edu/rgroup/hughbanks/courses/634/lecturenotes/magnetism_1.pdf [V]].
- Calibrant: HgCo(SCN)₄, χ_g = 16.44×10⁻⁶ cm³ g⁻¹ at 20 °C (Figgis & Nyholm, *J. Chem. Soc.* 4190 (1958)) [R; the
  search to confirm hit the budget].
- Measured χ for salts: CRC Handbook, "Magnetic susceptibility of the elements and inorganic compounds" [R].
  CuSO₄·5H₂O μ_eff ≈ 1.9 μ_B, MnSO₄ ≈ 5.9, FeSO₄·7H₂O ≈ 5.2, K₄[Fe(CN)₆] diamagnetic, K₃[Fe(CN)₆] ≈ 2.3 [R].

**Engine**
- There is no magnetism. It needs a per-species χ_M row: Curie `C/T` from μ_eff for paramagnets, and Pascal's sum for
  diamagnets.
- A magnet item, and a balance reading whose force term adds `F/g`. The balance exists (Stage 50).
- An Evans balance (Sherwood MSB) is the same physics in a fixed-magnet geometry with a direct read-out.

**How near**: Near (data plus one force term).

### 7.3 Inert-atmosphere (Schlenk) technique

**Equipment**: a dual manifold (vacuum and N₂/Ar) with an oil bubbler, evacuate–refill cycles, cannula transfer and
septa.

**Engine**
- Vacuum pump, sealed vessels, finite-conductance gas and liquid flow between sealed cells (Stage 89) and tubing
  (Stages 94–100) all exist. A cannula transfer is a pressure-driven liquid flow through a tube, which exists in
  essence.
- **Gaps:**
  1. A compressed-gas cylinder with a regulator, also needed by the bomb in 6.7.
  2. Argon, which is not in air (§20: air is 79 % N₂ and 21 % O₂). Nitrogen works.
  3. A bubbler: gas through a liquid in a tube. Stage 98 has bubbles in tubes.
  4. Above all, **O₂-sensitive chemistry** to make the technique matter.

**Candidates**
- Chromium(II) acetate, Cr₂(OAc)₄(H₂O)₂, red, made by Zn/HCl reduction of Cr(III) under N₂ (Ocone & Block,
  *Inorg. Synth.* 8:125 (1966)) [R].
- Fe(OH)₂, white → green → rust, by air oxidation. The rate law is `−d[Fe(II)]/dt = k[Fe(II)][OH⁻]² p_O₂` (Stumm & Lee,
  *Ind. Eng. Chem.* 53:143 (1961); Millero, Sotolongo & Izaguirre, *Geochim. Cosmochim. Acta* 51:793 (1987)) [R].
  `iron_ii_hydroxide` and O₂ already exist. **This is the cheapest demonstration of why air must be excluded.**

**How near**: Medium.

### 7.4 [Co(NH₃)₅Cl]Cl₂ and isomers

**Synthesis**: CoCl₂·6H₂O + NH₄Cl + NH₃ → (H₂O₂) → [Co(NH₃)₅(H₂O)]³⁺ → (conc. HCl, heat) → [Co(NH₃)₅Cl]Cl₂, purple
(Schlessinger, *Inorg. Synth.* 9:160 (1967) [R]). Teaching procedures:
- Gustavus, https://homepages.gac.edu/~bobrien/Inorganic_Lab/Co.ammin/CoAmm-procedures.pdf [V: exists];
- TAMU spectrochemical series for Co(III),
  https://www.chem.tamu.edu/class/majors/chem101h-lab/chem/Spectrochemical%20Series%20for%20Cobalt%20(III).pdf [V: exists].

**Isomers**
- Linkage isomers: nitrito [Co(NH₃)₅ONO]²⁺ (red), which isomerises to nitro [Co(NH₃)₅NO₂]²⁺ (yellow), followed by IR
  or visible spectra (Basolo & Hammaker, *Inorg. Chem.* 1:1 (1962); Penland, Lane & Quagliano, *J. Am. Chem. Soc.*
  78:887 (1956)) [R].
- Nitrito/nitro d–d bands with ε (e.g. nitrito about 20 500 cm⁻¹, ε 63 M⁻¹ cm⁻¹): the Weller & Young OUP answers,
  https://learninglink.oup.com/access/content/weller-young-student-resources/weller-young-chapter-5-answers-to-self-test-questions [V].
- Geometric isomers: cis (violet) and trans (green) [Co(en)₂Cl₂]Cl (Bailar, *Inorg. Synth.* 2:222 (1946)) [R].

**Analyses**
- Visible spectra. [Co(NH₃)₅Cl]²⁺'s bands near 530 nm and 365 nm (ε about 50) are [R]; the search to confirm failed.
- Aquation kinetics of [Co(NH₃)₅Cl]²⁺: k of order 10⁻⁶ s⁻¹ at 25 °C [R], a slow first-order process followed by
  absorbance or conductivity.
- **Werner's ion count by molar conductivity**. Λ_m at about 1 mM is roughly 120, 250 and 400 S cm² mol⁻¹ for 1:1, 2:1
  and 3:1 [R]. The engine's Onsager conductivity is ready, given each complex ion's D (Robinson & Stokes App. 6.2:
  λ° for [Co(NH₃)₆]³⁺ [R]).

**Engine**: it needs Co(III) ammine species, H₂O₂ oxidation kinetics of Co(II) ammines, measured spectra, and
solubilities for the yield. The crystallisation and yield machinery exists (Stages 57–66, 130).

**How near**: Medium. A chemistry-data stage like Stage 130 (alum, ammine).

---

## 8. Statistics and uncertainty tooling

### What exists

`notebook.hpp` (Stage 54/65):
- `reading()`: an instrument's reading or the truth;
- `fit_line()`: **unweighted** least squares, returning slope, intercept, R² and n;
- axis transforms (plain, ln, 1/T);
- an expression evaluator (+ − × ÷, log10, ln, sqrt, quantities).

`instruments.hpp` (Stage 50/52/65):
- each instrument states its resolution and accuracy (`data/instruments.json`);
- a reading is **truth × (1 + accuracy × share) or truth + offset**, where `share` is a seeded uniform draw keyed by
  bench seed and item (`share(seed, key)`, FNV-1a and SplitMix64), then rounded to the resolution;
- the hand misses by ±10 %;
- glassware has ISO tolerance classes;
- check I1 holds every reading within error plus half a resolution of its truth.

§20 states that the balance has "no drift, no noise", the spectrophotometer "no noise and no drift: a reading is the
same each time", and that the plot's fit is unweighted.

**Consequence.** Every reading's error is a fixed, per-bench **systematic** offset. Replicate readings of one quantity
are **identical**. A mean, SD, confidence interval, Q test or t-test on replicates is degenerate. Only replicate
*preparations* differ, through the hand's ±10 %.

### What an analytical course needs

1. **Repeatability noise (Type A).** Each reading adds a random term with the instrument's stated repeatability SD,
   drawn deterministically from (seed, item, reading counter). Normal by Box–Muller on SplitMix64, so goldens stay
   reproducible.
   - Keep the per-bench offset as the **bias** (Type B). Tolerance and accuracy belong to the item; repeatability
     belongs to each use.
   - Data to source:
     - analytical balance repeatability, e.g. 0.1 mg on a 0.1 mg balance (manufacturers' datasheets) [R];
     - glassware repeatability, ISO 4787 [R];
     - pH meter about ±0.002–0.01;
     - spectrophotometer photometric noise at A = 0, about 0.0002–0.0005 [R];
     - thermometer and conductivity meter repeatability.
   - I1 then holds for bias plus k·σ, or is restated per reading.
2. **Descriptive statistics** over a notebook column: mean, SD (n−1), RSD, standard error, and pooled SD.
3. **Distributions without libm drift.**
   - Student-t and F quantiles come from the regularized incomplete beta function, implemented in the repo's own math
     for determinism. `chem/math.hpp` is the core's; `core_no_libm` binds only the core, but goldens need
     cross-machine equality, so reuse it.
   - Gate against the NIST/SEMATECH e-Handbook t table, https://www.itl.nist.gov/div898/handbook/eda/section3/eda3672.htm [R].
4. **Confidence intervals**: `x̄ ± t_{n−1} s/√n`.
5. **Outlier tests**
   - **Dixon Q**: Rorabacher, *Anal. Chem.* 63:139 (1991). Critical values at α = 0.05 are 0.970 (n = 3), 0.829 (4),
     0.710 (5) and 0.625 (6) [V via https://chem.libretexts.org/Ancillary_Materials/Reference/Reference_Tables/Analytic_References/Appendix_06%3A_Critical_Values_for_Dixons_Q-Test].
   - **Grubbs**: `G = max|Y_i − Ȳ|/s`. Two-sided critical value `((N−1)/√N)·√(t²/(N−2+t²))`, with t at α/(2N) and
     N−2 degrees of freedom. NIST e-Handbook worked example: N = 8, G = 2.4687 against a one-sided critical value of
     2.032 [V: https://www.itl.nist.gov/div898/handbook/eda/section3/eda35h1.htm]. ASTM E178 [R].
6. **Hypothesis tests**: one-sample t; two-sample t (pooled, after an F test, or Welch); paired t; F test of variances.
7. **Regression for calibration**
   - Add `s_y/x`, `s_b`, `s_a`, and confidence bands.
   - **Inverse prediction**: `s_x0 = (s_y/x / b) √(1/m + 1/n + (y₀−ȳ)²/(b² Σ(x_i−x̄)²))`.
   - **Standard-addition extrapolation** error `s_xE`.
   - **Weighted regression** with `w_i ∝ 1/s_i²`.
   - Reference for all four: Miller & Miller (2010), §§5.5–5.10 [R]; ISO 8466-1 [R].
   - The fit today is unweighted, with R² only.
8. **LOD and LOQ**
   - IUPAC (Currie, *Pure Appl. Chem.* 67:1699 (1995); scan at https://dmrocke.ucdavis.edu/Class/BIM283.2025.Winter/IUPAC2.pdf) [V: citation and sections];
   - harmonised with ISO 11843-1/-2 [V: via Currie 1999, https://link.springer.com/article/10.1023/A:1006733415186].
   - The common forms are LOD = 3 s_blank/b (ICH Q2: 3.3 σ/S) and LOQ = 10 s/b [R].
   - These need **blank noise**, i.e. item 1.
9. **Propagation of uncertainty**: GUM (JCGM 100:2008), https://www.bipm.org/en/doi/10.59161/JCGM100-2008E [R], and the
   Eurachem/CITAC *Quantifying Uncertainty in Analytical Measurement*, 3rd ed. (2012) [R]. It extends the report
   expression evaluator to carry `u` by first-order partial derivatives (symbolic, or by finite differences on the
   evaluator).
10. **Gates for the statistics.** NIST StRD certified datasets, https://www.nist.gov/itl/sed/statistical-reference-datasets-strd [V]:
    - linear regression, **Norris**: certified slope 1.00211681802045, residual SD 0.884796396144373, R²
      0.999993745883712 [V: https://itl.nist.gov/div898/strd/lls/data/Norris.shtml];
    - **Pontius** (quadratic) [V];
    - the univariate summary datasets (mean, SD; e.g. NumAcc1–4, Michelso) [R: names];
    - certified to 15 digits [V: FAQ].

    These are exactly the project's kind of gate: the model run at the source's conditions, checked against the
    source.

---

## 9. Cross-cutting conclusions and suggested order

1. **Statistics first (§8).** It is cheap, engine-free and data-light (NIST StRD gates), and unlocks the whole
   analytical course. The one physics change is **per-reading repeatability noise**, which also changes the goldens
   (a behaviour change, so the user's approval is needed).
2. **Membrane partition (§1).** It reuses Stage 112 and φ. It gives osmosis, RO, dialysis and the osmometer, with
   strong gates: `ρgh = Π`, the BW30 datasheet, Ginzburg–Katchalsky.
3. **Instrument-only spectral extensions**, which keep the scene's pass unchanged:
   - UV 190–380 nm for AAS and quinine;
   - a high-resolution visible mode at ≤0.2 nm for I₂ and the H/D isotope shift;
   - an FTIR over 400–4000 cm⁻¹ (2.5–25 µm) from HITRAN and measured cross-sections, for HCl/DCl and the organic
     course.

   §12.4's 8–14 µm stays the thermal camera's.
4. **Plate-chain chromatography (§3).** A chain of partition cells with N = L/H(u). Column and TLC of dyes first, GC
   later.
5. **Physical-chemistry data-and-term stages:**
   - Redlich–Kister V^E and φ_V(√m);
   - Grunberg–Nissan G₁₂;
   - Butler surface tension;
   - Langmuir site equilibria;
   - measured dye and complex spectra.

   Each is small, with its own gate.
6. **On Stage 110:**
   - ISE and Nikolsky (IUPAC selectivity tables);
   - CV by the semi-integral (ferricyanide data);
   - coulometry and a simplified KF.
7. **Pressure-vessel stage**, shared by the bomb calorimeter and the Schlenk line: a gas cylinder with a regulator, and
   a steel vessel rated well above the room's pressure.
8. **Missing species** that recur across items:
   - HCl(g) and DCl(g);
   - I₂(s) and I₂(g);
   - sucrose (neutral, with a Pitzer λ);
   - a Ni–NH₃/en series;
   - Co(III) ammines;
   - quinine or fluorescein;
   - methanol and chloroform as solvents.

---

## Open lookups (the search budget ran out; values marked [R] above)

- Ginzburg & Katchalsky (1963) table values of L_p, σ and ω for the two cellulose membranes. The PDF is at rupress; it
  did not render here.
- Sucrose's osmotic coefficients (Robinson & Stokes App. 8.6 / Starzak & Mathlouthi 2006).
- The HKU table of A and B for SW30HR, BW30, XLE and NF90 coupons (403 here).
- Konopka & McDuffie (1970) and Roffel & Graaf (1977) ferricyanide D values. The PDF was saved but is not
  machine-readable without poppler.
- The NIST SRM 39j certified energy (PDF not rendered); the widely quoted value is 26.434 kJ/g.
- Figgis & Nyholm's HgCo(SCN)₄ χ_g; [Co(NH₃)₅Cl]²⁺ band positions and ε; its aquation k.
- A quinine–chloride K_SV at 0.05 M H₂SO₄ (*J. Chem. Educ.* 2005 / 1990 PDFs exist; not machine-readable here).
- Cyanine λ_max and ε from PhotochemCAD; Lever's tables for the Ni, Cr and Ti spectra.
- The PerkinElmer and Agilent flame AAS characteristic concentrations (Na, K, Ca, Li, Cu).
- The NIST WebBook Kováts indices for ethanol, acetone and cyclohexane.
