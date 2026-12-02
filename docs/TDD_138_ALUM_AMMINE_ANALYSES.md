# TDD 138: Alum's water and the ammine's copper (Stage 138)

## The request

Stage 130's two analyses, left Open at its sign-off ("Later stage", the user, 2026-12-02), and the curriculum's
experiment 51 ("Alum; a copper–ammonia complex; its analysis"): the user asked to proceed to the next stages
(2026-12-02). Each analysis is the student's own product, so each continues its experiment:
- **`alum`**: about 1 g of the alum collected, heated in a porcelain crucible over a burner until burnt alum is left,
  weighed: the water it gave off, and x in KAl(SO₄)₂·xH₂O.
- **`ammine`**: about 0.3 g of the salt collected, made up to 100 mL in 1 M ammonia and read at 600 nm on the
  spectrophotometer against four tetrammine standards in the same ammonia: the copper's concentration, and the salt's
  copper by mass.

## The design

- **Alum's water** (§9): the NBS species make the dehydration two steps, KAl(SO₄)₂·12H₂O → KAl(SO₄)₂·3H₂O + 9 H₂O(g)
  and KAl(SO₄)₂·3H₂O → KAl(SO₄)₂ + 3 H₂O(g), each first order in its solid as the copper sulfate hydrates' are (§9,
  Stage 23), held back by steam over them through the affinity as theirs are. The 3-hydrate and burnt alum are NBS's
  (Table 100); the 3-hydrate's Cp and density a water's share between its neighbours (design).
- **Their rates**: Dai, Ling and Wang 2012's Kissinger steps (an abstract): the last as published (159.6 kJ/mol,
  1.92e13 per minute) for the three waters; the first's activation energy (95.9 kJ/mol) with its prefactor calibrated
  to Sun et al. 2019's thermogravimetry (read in full: nine waters between 93.5 and 200 C at 10 C/min, the last three
  past 250 C). Calibrated, it is Dai's number read per second.
- **The ammine's copper**: no new chemistry: copper sulfate in 1 M ammonia is the tetrammine (Stage 81's ammines), read
  by Bjerrum's measured absorptivity (51.6 L/(mol cm) at 600 nm). The salt dissolves in the ammonia; the standards
  are made in it, so the line holds whatever share of the lower ammines the ammonia leaves.
- **The reports**: each truth from what the vessels hold at the end (as `magnesium_oxide`'s): the water given off
  9 per 3-hydrate and 12 per burnt alum in the crucible, x their ratio to the formula units; the flask's copper from
  its dissolved copper (`copper_sulfate_aq`, as the ions make it). The yields' truths add back the portion tipped out.
- **Not modelled** (Open): the 12-hydrate's melting in its own water (85.84 C) and its froth; burnt alum's sulfur
  trioxide from some 600 C; burnt alum taken up by water again.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 138.1 | Data: the dehydration's kinetics and NBS's species; sources and their gates | done |
| 138.2 | `alum`: its water by heating (a porcelain crucible, the burner), the report | done |
| 138.3 | `ammine`: its copper by absorbance (1 M ammonia, a volumetric flask, the standards), the report | done |
| 138.4 | Docs, the commit gate and the pre-land, the user's sign-off | done (2026-12-02) |

## Measured

- Sun's ramp, the shipped laws integrated at 10 C/min: 0.25 waters lost at 93.5 C, 9.00 at 200 C, 9.01 at 250 C, all
  twelve at 400 C (Sun: nine at 93.5 to 200 C, the last three past 250 C, 11.6 by 400 C). The engine at 100 C runs the
  law to eight figures (0.6436 of the 12-hydrate left after ten minutes).
- NBS's Gibbs energies of formation from the shipped ΔfH° and S°: burnt alum −2240.01 (NBS −2240.0), the 3-hydrate
  −2974.89 (−2974.5; its S° printed to 314), the 12-hydrate −5141.02 (−5141.0).
- `alum`, strict: 8.25 g collected (93.9 %); 1.057 g of it heated (the hand's tenth on 1 g), 0.5751 g of burnt alum
  left, 0.4815 g of water: x = 12.000. Person-paced and free: complete, every element, mass and energy kept.
- `ammine`, strict: 2.440 g collected (99.2 %); about 0.3 g made up to 100 mL; the standards' line 52.06 L/(mol cm)
  (Bjerrum 51.6), r² 0.99995; the sample 0.01331 M: 25.96 % copper (25.86). Person-paced and free: complete.
- **A damp powder is tipped by mass** (found by the strict play): a drained cake keeps a trace of its wash, and the
  screen took any liquid for a pour by mL, so "tip 1 g" took the whole cake; now mL only where the liquid is no less
  than the solids in volume.
- The standards hold 3.407 g of water each with their 1 M ammonia: at 3.5 g they were some 2.5 % under their labels
  (ammonia's own volume), and the copper read 26.7 %.
- A pour of "20 mL" by hand moves a tenth either way: `ammine`'s check after it waits for the beaker's water under
  12 g of its 20 (it waited for 10, which a pour of 18 mL never reaches).

## Open

- **Alum's melting** in its own water at 85.84 C (the 3-hydrate and its saturated solution), and the froth it makes:
  the crystals lose their water as a solid's here.
- **Burnt alum's decomposition** (sulfur trioxide from some 600 C, Nofal et al.; 1e-4 bar at equilibrium near 505 C
  by NBS's data): a crucible held red hot for long would lose it; not modelled.
- **Burnt alum and the 3-hydrate in water**: no rate read for their taking water back; they stay as they are.
