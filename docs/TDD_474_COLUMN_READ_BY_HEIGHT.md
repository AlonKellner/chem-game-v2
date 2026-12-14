# TDD 474: a column read by height (Stage 474)

T-SEP-4 (`docs/roadmap/SEPARATION.md`; R-SEP-5, R-SEP-6). The user's choices (2026-12-14):
- **The core four**: a sample drawn at a chosen depth, an Abbe refractometer, a density meter, and the year-1
  experiment `settle_or_spin` with its golden record. The fractionator, the pycnometer, turbidity at the
  spectrophotometer and a level read against the graduations are a later stage's.
- **A sample takes the local profile**: from a graded layer (Stage 444's Mason–Weaver profile), each species is
  drawn at its concentration where the sample comes from, not at its layer's mean.
- **The depth is where the tip is**: a pipette lowered into a vessel draws where its tip stands; the screen shows
  the tip's height in mm, and the commands and the journal take it in mm.
- **The instruments**: an Abbe refractometer (an ATAGO NAR-1T: nD 1.3000–1.7000, read to 1e-4, ±2e-4, its prisms at
  20 °C) and a portable oscillating U-tube density meter (an Anton Paar DMA 35: 0–3 g/cm³, 1e-4, ±1e-3, 2 mL, at
  the sample's own temperature).

Built on Stage 468 (the bench centrifuge, unlanded when this began: branched from `stage-468`).

**Bit for every old record**: `at_mm` is new, and no bench holds either instrument. A pipette dropped by a person's
hand now draws at its tip's height (474.4): the experiments played at a person's pace are judged by their records.

## Phases

| Phase | What | Status |
|---|---|---|
| 474.1 | Spec (GAME_SPEC §13 instruments and `fill`, §18 DR1), `data/instruments.json`, its sources | In progress |
| 474.2 | A draw by height: one law for every sample (`fill`'s `at_mm`): the layers by height, each species at its profile, the suspension's solids by its zones | |
| 474.3 | The instruments: `refractometer` and `density_meter`, each a cell of its own; `sample`, `empty`; readings `nd`, `g_cm3`, `celsius`; measured gates | |
| 474.4 | The screen: their bodies and readouts; a pipette's tip height shown and drawn at; a person-paced play | |
| 474.5 | `settle_or_spin` (year 1): its bench, tutorial, golden record | |
| 474.6 | Records, docs, the user's look | |

## 1. A draw by height

A sample is drawn from a slab of the vessel's contents centred on the tip, as long as the sample is (in the
vessel's own volume, so a cone's narrow foot gives a taller slab), held within the contents: at the surface it is
drawn from the top down, at the floor from the floor up.

- **Its liquid**, layer by layer: of each layer the slab crosses, the share of its liquid the slab holds there. Of
  each species, that share of the layer's amount times the profile's mean over the slab's part of the layer
  (`Simulation::profile`, by sixteen equal volumes of it, so it is weighted by the vessel's section). Over a whole
  layer the profile's mean is 1: a draw of everything is everything.
- **Its solids**, by the suspension's zones (Stage 316): in the cloud its share, in the bed the bed's; each sinking
  solid by its share of their volume. A lump (`chem::lump`) is not drawn.
- **Its size**: the slab's length is found (secant, eight rounds at most) so that what is drawn stands at the volume
  asked at the vessel's temperature (its volume of mixing included, Stage 427).
- **Its quanta**: each species rounded, never more than a cell holds; moved from each cell it comes from along a
  handled edge, with the enthalpy it carries at that cell's temperature.
- **The profile after**: a draw does not mix its layer. What is left keeps its profile's shape over its new
  thickness (the liquid over the slab comes down into it); declared in §20.
- **Invariant DR1** (§18): a draw's amounts are each cell's own, at most what it held, and their sum is what reached
  the vessel drawn into; a draw over the whole contents is all of them.

## 2. The instruments

| | Abbe refractometer | Density meter |
|---|---|---|
| Model | ATAGO NAR-1T (LIQUID, Cat. No. 1211) | Anton Paar DMA 35 |
| Reads | nD, 1.3000–1.7000 | g/cm³, 0–3 |
| Step | 1e-4 (the scale is 1e-3; read between its lines) | 1e-4 |
| Accuracy | ±2e-4 | ±1e-3 (and its temperature ±0.2 °C, to 0.1 °C) |
| Sample | 3 drops (2 or 3, the manual's), 0.05 mL a drop (design) | 2 mL |
| Temperature | its prisms at 20 °C (a bath not drawn) | the sample's own; its cell at the room's |
| Reads relative to | the room's air (its index by Ciddor) | — |

## 3. `settle_or_spin`

(Written at 474.5.)

## 4. What was built

(Written as the phases close.)

## 5. Results

(Written as the phases close.)

## Open

- The fractionator, the pycnometer, turbidity at the spectrophotometer's beam, a level read against the graduations
  (T-SEP-4's rest).
- A gas syringe's nozzle stood in a vessel at a height (its port's): drawn by the closure's flow by layer, not by the
  profile.
