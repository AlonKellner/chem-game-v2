# TDD 827: lead chloride, silver iodate and cream of tartar

Three sparingly soluble salts for the first-year solubility-product benches (the chemistry data track, T-Y1-6's kin), each from
its source at the source's own conditions. Data, and one rule of the reader's. No bench uses them.

| Phase | What | State |
|---|---|---|
| 1 | Sources read; the rows, the pairs, their entries | done |
| 2 | The reader: a salt of a complexing metal dissolves as its bare ions | done |
| 3 | Gates at the sources' conditions | done |
| 4 | Records (0 readings moved), docs | done |
| Next | A live warning in the lab past a tested limit | its own stage, following |

## 1. What it is

- `data/species.json`, after `quartz`: `lead_ion`, `lead_chloro`, `lead_dichloro`, `lead_trichloro`, `lead_tetrachloro`,
  `lead_hydroxo_ion`, `lead_ii_chloride`; `iodate_ion`, `silver_iodate`; `tartrate_ion`, `hydrogen_tartrate_ion`,
  `tartaric_acid_aq`, `potassium_hydrogen_tartrate`. `data/reactions.json`: lead's four chloride steps and tartaric acid's two,
  each a fast equilibrium with no constant of its own. Every number and its source: `docs/DATA_SOURCES.md`, "Lead chloride,
  silver iodate and cream of tartar (Stage 827)".
- Asked for with them and there already: SrSO4 and SrCO3 (Stage 539), CaSO4 as gypsum (Stage 76).
- **The reader** (`native/tables/src/salts.cpp`, `pairs_ions`): a solid's ions were the fewest that make its formula, which for
  PbCl2 is PbCl+ and Cl-. A complex of a cation with an anion is no longer a candidate, so it is Pb2+ and 2 Cl-. No salt
  already in the table changes.
- **No second way** (`native/tables/src/phases.cpp`): Stage 563's rule for a substance that stands in water whole, such as iodine,
  took the neutral complex PbCl2(aq) for a molecule of the salt and made `lead_ii_chloride_crystallization` beside its
  precipitation. A salt given by its solubility is now left out of that rule. The gate's `phase family` count found it.

## 2. What was tried and dropped

- MINTEQ v4's lead complexes with no interaction parameters: up to 17 % too much in water, and without limit in strong acid.
  Replaced whole by Hagemann's set (constants, solid and pairs fitted together by its author, not by us).
- A shift of H+'s pairs with PbCl3- and PbCl4 2- against von Ende's solubilities. Von Ende is a check, so nothing may be fitted
  to it; the shift was never in the tables and its script is deleted (inbox request 425: "no fit").

## 3. How good it is

- PbCl2 in water: within 5 % of Lichty from 15 to 65 °C; 12 % low at 0 °C, 7 % at 80 °C, 16 % at 95 °C. In HCl to 0.2 N within 13 %
  of von Ende, 28 % high at 0.5 N.
- **Wrong in strong hydrochloric acid**: 2.5 times too much at 2 N, over 12 times at 5 N. Said on the trust page
  (`lead_and_tartrate_species`); the test prints these points and holds none of them.
- AgIO3: within 5 % of the IUPAC series' recommended values, 10 to 45 °C.
- Cream of tartar: its constant is set by the 25 °C point, so that point is no check. Its other temperatures are within 15 % of
  three series that scatter by a third (100 °C too), but 22 % under the single point at 80 °C.
- **Known wrong**: each point past the limit first asked of it (15 % in water and for cream of tartar, 30 % in acid) is printed by the
  test, named on the trust page and not held: PbCl2 at 95 °C and in 1.03, 2.05, 3.09 and 5 N acid; cream of tartar at 80 °C. The limits
  had been widened to take the first and the last in once the numbers were seen; they are back as first written (inbox request 462).

## 4. Left

- Lead's other salts (PbI2, PbSO4, PbCO3, Pb(OH)2): lead ions meeting those stay clear.
- H+ with PbCl3- and PbCl4 2-, measured (roadmap T-Y1-6b). A warning in the lab past a tested limit (T-Y1-6c).
- Iodate's diffusion coefficient.

## 5. Records

0 readings moved. The digests of `bench/sessions/pressure.jsonl` and `bench/sessions/demo.jsonl` (`make sessions`) and of the demo's
verify record (`bench/verify/demo.jsonl`) moved by the reaction list's layout alone, as Stage 800's did: the six listed reactions
stand before the generated precipitations, so the save's lists kept by a reaction's place shift.

## 6. Pace

Its species and reactions cost the vapour, beer and kc experiments some 2 to 3 % more instructions (measured on main before and after
the merge of Stage 989). `vapour`'s worst minute at 100x, already owed since Stage 591 (its ceiling 89.8 M), reads 90.3 to 90.4 M in three
readings on the game train of 2026-12-23. The inbox accepted 90.5 M on the user's behalf (request 729), owed to Stage 998, which
takes it to about 49 M. `data/pace.json` holds 86.19 M, since the check adds 5 % to what is owed; the record itself stays.
