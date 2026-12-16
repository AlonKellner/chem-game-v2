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

## 3. The scope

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

## 4. What was built

**A salt's row** is `{"formula", "density", "dissolves": {"log_k", "kj", "cp"}}`, the constant in the formula's own ions and
waters; `kj` and `cp` where measured. `native/tables/src/salts.cpp` makes the rest as the table is read, at build and in play:

| | Heat of solution measured | Not measured |
|---|---|---|
| Entropy | what gives the constant | Glasser and Jenkins's, by the volume |
| Enthalpy | its ions' less the heat | what gives the constant |
| Heat capacity | `cp`, else Kopp's | `cp`, else Kopp's |

So the constant is met exactly either way (to 1e-9 in log K). The reaction `<id>_precipitation` is made after the listed ones,
unless one is listed for it. A row is refused that also lists a thermochemistry, whose formula is not the table's ions, or
whose constant and heat leave it no entropy.

**23 salts,** against §3's list:

| | |
|---|---|
| As listed | all but those below |
| Zinc carbonate | smithsonite, ZnCO₃: its hydrate has no unit cell to take a density from |
| Vivianite, nesquehonite | their papers' constants, not `minteq.v4.dat`'s |
| Left out: no origin for the constant | SrCrO₄, SrHPO₄, FePO₄·2H₂O |
| Left out: the database has no unit cell of it, or one with no count of its formula units | Cu₃(PO₄)₂·3H₂O, CuCrO₄ |

**The density is measured for every salt,** so §3's "its density where none is measured" was not needed. Each is its crystal's
unit cell's, held to the cell by a test.

**The look is a design, not a measurement:** no openly licensed spectrum was read. Each colour is the one textbooks name.
A yellow salt's is a white powder's light less a band in the violet and blue, where such a solid absorbs. First placed as a rise
in the red, silver iodide looked peach and barium chromate orange.

**What it does not do:** a salt comes out at equilibrium, at once. Supersaturation that lasts, and crystals that grow, are
T-GEN-5's.

## 5. Found

- **Nickel and zinc with washing soda give two solids.** 5 mmol of nickel with 5 of carbonate: 1.72 mmol of the carbonate, 1.68
  of the hydroxide, the rest dissolved. The carbonate's own water is alkaline enough for the hydroxide. In a laboratory it is a
  basic carbonate, one solid of both; the table has no constant for one.
- **An estimate of strontium sulfate's density** (Stage 519, from its ions) is 3.65 g/cm³ against its crystal's 3.98: 8 %, the
  method's own error.

- **No experiment's finding moved.** Of 91, 78 moved in their digest alone, as whenever a species is added; no reading passed its
  resolution, the most 0.29 of it (the heating curve).
- **One kept settling forms silver carbonate** (`corpus`, line 1131: the qualitative analysis, silver nitrate into a sample with
  carbonate, before its acid has mixed in). The cell holds 12 mM of silver at some 2,000 times the carbonate's solubility product.
  Its entropy is higher with the solid (13.33152 against 13.33092 J/K), both solvers find it to a quantum, and it stays. The line's
  outcome is made again from the same cell; the experiment's readings stand.
- **No experiment runs slower in steps:** alum's are 20,822 as before. `table_cost` holds (Stage 525).

## 6. Tests

| What | Where |
|---|---|
| Each constant and heat given back | `test_salts_on_demand.cpp` "salts: the table gives back ..." |
| Each density its unit cell's | "salts: each is as dense as its crystal's unit cell" |
| Two clear solutions mixed; a metal's salt with washing soda | the same file |
| Silver takes iodide before chloride before chromate | the same file |
| A pack's salt; a listed reaction in the family's place; seven refusals | `game/test_salt_family.cpp` |

## 7. To settle, and how it was

- Which constants are for the fresh precipitate and which for an aged mineral: `minteq.v4.dat` has both for some, and a
  student sees the fresh one. **Settled:** the fresh one, for manganese's and iron(II)'s carbonates.
- Constants with no heat of solution (written `-0 kJ`: not measured, never zero). **Settled:** §4's second column.
- The cost: some thirty more candidate solids. A cell should pay only for those whose ions it holds (Stage 525). **Settled:** it does (§5).

## 8. Phases

| Phase | What | State |
|---|---|---|
| 539.1 | Each constant read at its source and set against a second one | done |
| 539.2 | The short row, the anchor, the reaction made with it; their tests | done |
| 539.3 | The salts, their densities and their look | done |
| 539.4 | The readings that move; the records; pace on alum and the bell jar | done: none past its resolution |
| 539.5 | The user's look and sign-off | signed off 2026-12-16 |
