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
| 474.1 | Spec (GAME_SPEC §13 instruments and `fill`, §18 DR1), `data/instruments.json`, its sources | Done |
| 474.2 | A draw by height: one law for every sample (`fill`'s `at_mm`): the layers by height, each species at its profile, the suspension's solids by its zones; the profile keeps its field (the user's choice) | Done |
| 474.3 | The instruments: `refractometer` and `density_meter`, each a cell of its own; `sample`, `empty`; readings `nd`, `g_cm3`, `celsius`; measured gates | Done |
| 474.4 | The screen: their bodies and readouts; a pipette's tip height shown and drawn at; a person-paced play | Done |
| 474.5 | `settle_or_spin` (year 1): its bench, tutorial, golden record | Done |
| 474.6 | Records, docs, the user's look | Done (signed off 2026-12-14) |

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
- **The profile after**: a draw does not mix its layer (no stamp of its mixing): what is left keeps its profile's
  shape over its new thickness (the liquid over the slab comes down into it); declared in §20
  (`draw_does_not_mix`).
- **Invariant DR1** (§18, `lab::draw::check_DR1`, checked on every draw where the lab checks): each take is of a
  cell the draw crosses, at most what it held, never a wall; a draw over the whole contents takes every quantum.
- **No `at_mm`**: the draw from the top cell, as before, bit for bit.

### A profile keeps its field

Stage 444's profile was aged from the column's last mixing in the field it is in now: a tube spun for a day and
stopped read uniform the moment its rotor came to rest, so a pipette at its foot drew what one at its top did. The
user's choice (2026-12-14): **the profile keeps its field**. A column's top keeps when its field last moved
(`field_since`) and the field its profiles formed in before (`held_field`, `held_gradient`, `held_age`, `held_ticks`):

- a move of the field's surface by a hundredth (or of its rise over 10 cm by as much) begins an epoch; of the one
  left and the one held, the stronger stays held (field at 5 cm down times its age to 1e6 s; the held one faded by
  e^(−t/1e6 s)), so a rotor's run-down through every speed keeps the run, not its last second;
- the profile read is this epoch's Mason–Weaver profile from its start (or the mixing, whichever is later), plus
  the held one's departure from uniform fading at the slowest mode's rate in this field, D (π²/h² + σ²/4), never
  below nought; a stir, a pour landing or an overturn clears it (held before the last mixing: none);
- invariant SD3 (§18) holds the history to the past; saved, not digested (the step reads no profile).

The user's rule from the same day, for every stage after: a gradient is held as a profile in one layer (or two
layers with a gradient between), never as many layers. Stage 444's field split (`SPLIT_ABOVE`, a thousandth of
mass share across a layer) still splits a strong one; 1 M NaCl at a bench centrifuge's 2,700 g stays one layer.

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

`data/benches/settle_or_spin.json`, `data/tutorials/settle_or_spin.json` (year 1). Two 15 mL centrifuge tubes of
copper sulfate solution (0.002 mol in 10 g of water); a small beaker of sodium hydroxide for each (0.0045 mol in 4.5 g:
a tenth more than the copper takes); a tube of 14.6 g of water to balance; the centrifuge, the density meter, the
refractometer; 20 °C. The base poured into each tube; tube B spun for a minute at 3000 rpm against the water; tube A
left standing; each tube carried onto the density meter (its top 2 mL), then onto the refractometer (three drops,
the prism wiped between).

What the lab reads (`lab_tests` "settle or spin", by commands and by hand):

| | Over tube B (spun) | Over tube A (standing) |
|---|---|---|
| Held up after the spin (truth) | 0 | 0.97 |
| Density meter, g/cm³ | 1.0225 (by hand 1.0232) | 1.0264 (by hand 1.0270) |
| Refractometer, nD | 1.3362 | 1.3362 |

The difference, some 0.004 g/cm³, is four times the meter's accuracy: the copper hydroxide held up in tube A's
sample. The index is the same: the refractometer reads the solution. Left standing, tube A's cloud comes down in
some 50 minutes, into a gel bed that fills 99.5 % of the tube (Stage 316's bed packing for copper hydroxide's loose
flocs): gravity alone never gives clear liquid over it; spinning packs it at the tip.

Two things the experiment needed of Stage 468's centrifuge:
- **A hand balances the load**: `load` with no place named puts a tube in the free place that leaves the load best
  balanced (the first of those alike), so the water goes opposite tube B; before, the second tube went next to the
  first, 26 g out of balance, and the drive tripped.
- **`spinning` from its start**: the view's `turning` is the lab's (a run under way until its rest, as the lid's
  lock reads it), not a speed over nought; a strict tutorial's clock stands until its step's check holds, and at its
  first instant a run's speed is nought.

## 4. What was built

- The draw: `src/lab_draw.cpp`, `lab/draw.hpp` (`check_DR1`, `solution_m3`: the one volume law a sample is drawn
  to and read by, `fill`'s to a mark); `fill`'s `at_mm`; the screen's tip height (`tip_mm`, `paint_tip_mark`).
- The instruments: `lab/refraction.hpp`, `lab/instruments.hpp` (`Refractometer`, `DensityMeter`, `air_index`),
  `src/lab_samplers.cpp` (`sample`, `empty`), their kinds, bodies, readouts and `wipe:`.
- The kept field: `CellMeta`'s field history, `World::set_field`'s epochs, `Simulation::profile`'s held term, SD3,
  saved (`field`, `field_since`, `held`, `held_ticks`; not digested).
- `settle_or_spin`, its golden record and time; a kind's own readings named in a tutorial's checks
  (`conditions.cpp`, `valid`).

## 5. Results

- Every session digest for digest; every golden record within its readings (474.6).
- Records made again within resolution (`make records`): the plays whose pipette's tip stood at or below the
  vessel's floor now draw at `at_mm` 0, the column's foot, by its profile's volume share, where they drew the whole
  column's mean before. ksp (366 readings moved), titration (112), titration_curve (157), standard (149),
  redox_titration (1115) and freezing_ideal (1, a report's truth): the most, standard's `diluted water l g`
  24.9203 → 24.9217 g, 0.14 of its resolution; every other under a thousandth. alum's points re-chosen (its record
  unchanged). `settle_or_spin`'s golden record, pace and time new (about 6 min: 119 s on the screen, 248 s reading).
- Tests: DR1's self-test; four draws (layers, mixed, a suspension's zones, a spun salt: foot +0.09 %, top −0.12 %
  after a day at 4000 rpm, its profile kept past the rotor's stop); the instruments at their sources' conditions
  (water and the CRC's NaCl, refractometer within 5e-4, density meter within 1e-3); the samplers in and out, nothing
  made or lost; SD3's self-test and a kept profile fading over days; `settle_or_spin` by commands and by hand.

## Open

- The fractionator, the pycnometer, turbidity at the spectrophotometer's beam, a level read against the graduations
  (T-SEP-4's rest).
- A gas syringe's nozzle stood in a vessel at a height (its port's): drawn by the closure's flow by layer, not by the
  profile.
