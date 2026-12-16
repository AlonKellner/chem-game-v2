# TDD 539: Salts on demand (T-GEN-3)

GAME_SPEC §8; `docs/roadmap/GENERAL_LAWS.md` §3.2 "Solids on demand", §3.4 "Anchors"; R-GEN-1. On Stage 532.

## 1. Why

Silver nitrate and potassium iodide are both on the game's benches. Mixed, they stay clear: no silver iodide is in the table,
so nothing happens. The same holds for barium with chromate, strontium with sulfate, and nickel, zinc, iron or manganese with
carbonate. A student expects each of them to turn cloudy at once.

## 2. What there is

- 58 solids, and 148 dissolved species. Each salt that precipitates has its solid and its reaction written by hand.
- Stage 519's estimators give a salt's enthalpy, entropy, heat capacity and density from its ions.
- **Their solubility is off by four powers of ten.** An estimate alone cannot say what precipitates; a measured constant
  can.
- `minteq.v4.dat` (PHREEQC's, already a source of the table's) has a measured constant for some thirty salts whose ions are
  in the table and whose solid is not.

## 3. The scope (proposed)

**This stage:**
- **A salt is a short row:** its formula and its measured solubility (log K at 25 °C, its heat of solution where one is
  measured). The table's reader makes the rest: what ions it is made of, its enthalpy and entropy so that the constant is
  met exactly (an anchor), its heat capacity and its density where none is measured.
- **Its reaction is made with it,** where none is listed: the ions going to the solid and back, at equilibrium, as the
  listed precipitations are. A listed one overrides it.
- **An anchor moves estimated rows alone.** A salt with a measured row and a constant that disagree is refused, and so are
  two anchors that cannot both hold.
- **The salts:** those of `minteq.v4.dat` that precipitate in a student's laboratory.

| Anion | Salts |
|---|---|
| iodide | AgI |
| chromate | Ag₂CrO₄, BaCrO₄, SrCrO₄, CuCrO₄ |
| sulfate | SrSO₄, Ag₂SO₄ |
| carbonate | Ag₂CO₃, SrCO₃, MgCO₃·3H₂O, ZnCO₃·H₂O, NiCO₃, CoCO₃, FeCO₃, MnCO₃ |
| phosphate | Ag₃PO₄, CaHPO₄·2H₂O, MgHPO₄·3H₂O, SrHPO₄, BaHPO₄, Cu₃(PO₄)₂·3H₂O, Zn₃(PO₄)₂·4H₂O, Ni₃(PO₄)₂, Co₃(PO₄)₂, Fe₃(PO₄)₂·8H₂O, FePO₄·2H₂O |
| hydroxide | Ni(OH)₂, Mn(OH)₂ |

- **Their look:** a colour from a measured spectrum where one is openly licensed, else from its ions'. Silver iodide and the
  chromates are yellow and brick red through the solid's own absorption, so their ions cannot give it.

**Not this stage:**
- A pair with no measured constant: T-GEN-4, with a margin for the estimate's error.
- Soluble salts crystallising as a solution dries (potassium nitrate): their growth needs T-GEN-5's default kinetics.

**Δ.** Every experiment in which two of these ions meet can move. Each reading beyond its resolution is brought to the user
before a record is made again.

### The constants against each other

`minteq.v4.dat` against `wateq4f.dat`, `phreeqc.dat` and `llnl.dat` (the last three read as dissociations to the same ions,
with HPO₄²⁻'s log K of −12.35 and HCO₃⁻'s of −10.33). The databases share some sources, so agreeing is not a second
measurement. Disagreeing says that the constant must be read at its origin before it is used.

| Salt | minteq.v4 | The others | So |
|---|---|---|---|
| Fe₃(PO₄)₂·8H₂O | −36.0 | −36.0 (wateq4f), −29.4 (llnl) | to be read at its origin |
| FePO₄·2H₂O | −26.4 | −26.4 (wateq4f), −23.7 (llnl) | to be read at its origin |
| Zn₃(PO₄)₂·4H₂O | −35.42 | −32.04 (wateq4f), −35.4 (llnl) | two of three agree |
| MgCO₃·3H₂O | −4.67 | −5.62 (wateq4f), −5.3 (llnl) | to be read at its origin |
| Ni(OH)₂ (with 2 H⁺) | 12.79 | 10.8 (wateq4f), 12.75 (llnl) | two of three agree |
| SrCrO₄ | −4.65 | −3.88 (llnl) | to be read at its origin |
| SrHPO₄ | −19.30 | −18.6 (llnl) | to be read at its origin |
| SrSO₄ | −6.62 | −6.63 (two), −5.68 (llnl) | three of four agree |
| MnCO₃ | −10.58 | −10.39 fresh, −11.13 aged (wateq4f), −10.5 (llnl) | the fresh one |
| FeCO₃ | −10.24 | −10.45 fresh, −10.89 aged (wateq4f), −10.5 (llnl) | the fresh one |

The rest that a second database holds agree within 0.3. Ag₂CrO₄ is in `minteq.v4.dat` alone.

**The five to be read at their origin** (2026-12-16; abstracts and one manuscript read, not yet the papers):

| Salt | What was found | So |
|---|---|---|
| Vivianite | Al-Borno and Tomson 1994, 5 to 90 °C: −35.77 ± 0.08 at 25 °C | −36 stands; llnl's −29.4 is out. Their value is the one to take, with its heat |
| Nesquehonite | Harrison et al. 2019 (UCL's manuscript): −5.03, −5.27 ± 0.15, −5.34 at 5, 25, 35 °C | −5.27, not minteq's −4.67 |
| SrCrO₄ | textbooks' 3.6e-5, −4.44 (no origin given) | minteq's −4.65 is nearer than llnl's −3.88; its origin still to be found |
| SrHPO₄ | Frere 1962, estimated from a solubility diagram: 4.2e-7, −18.7 with HPO₄²⁻'s constant; its temperature not stated | between the two; left out unless a measurement is found |
| Strengite | nothing that settles it; Iuliano et al. 2007's constant is tied to their own species | left out unless settled: what precipitates fresh is amorphous, not strengite |

## 4. To settle

- Which constants are for the fresh precipitate and which for an aged mineral: `minteq.v4.dat` has both for some, and a
  student sees the fresh one.
- Constants with no heat of solution (written `-0 kJ`: not measured, never zero).
- The cost: some thirty more candidate solids. A cell should pay only for those whose ions it holds (Stage 525).

## 5. Phases

| Phase | What | State |
|---|---|---|
| 539.1 | Each constant read at its source and set against a second one | |
| 539.2 | The short row, the anchor, the reaction made with it; their tests | |
| 539.3 | The salts, their densities and their look | |
| 539.4 | The readings that move; the records; pace on alum and the bell jar | |
| 539.5 | The user's look and sign-off | |
