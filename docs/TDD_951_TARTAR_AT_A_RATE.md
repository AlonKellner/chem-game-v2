# TDD 951: cream of tartar crystallises at a rate

Asked by Year1's cream of tartar bench (Stage 927; inbox question 618): a filtrate cooled 0.2 °C dropped 0.4 to 0.7 % of its salt at
once, with no crystal in it. A real one stays clear.

| Phase | What | State |
|---|---|---|
| 1 | Sources read, the law fitted to Gerbaud's own table | done |
| 2 | The row, its entries, the simplifications named | done |
| 3 | Tests | done |
| 4 | Records | done |

## 1. What it is

- `data/reactions.json`: `potassium_hydrogen_tartrate_crystallization`, by the surface law: a first crystal past a barrier (as ice's),
  growth on the crystals there, dissolving at transport's pace. Listed, it takes the place of the precipitation Stage 539 made. No
  code changes. The numbers and their sources: `docs/DATA_SOURCES.md`, "Cream of tartar crystallising (Stage 951)".
- Its row in `data/species.json` loses its 10 µm grain (Stage 827): a solid with a grain is a mush whose crystals stay that size (as
  ice's), so ten crystals put in were 134 million a day later. As every other salt with a rate, it has none.
- Named: `salts_come_out_at_once`, for the 25 other salts entered by their solubility product (roadmap T-Y1-6e).

## 2. What was fitted, and to what

- The first crystal's rate and barrier: Gerbaud 1996's eight induction times and nothing else. **Nothing is fitted to Stage 927**, and
  its results were not used to choose between sources.
- The growth's step is copper sulfate's, assumed (inbox question 619): no rate of cream of tartar's own could be read.

## 3. Known wrong

- **Bajul and Gerbaud 2017's crystals come 40 to 160 times sooner** than this law gives (11 to 18 times with the pair of K⁺ and
  hydrogen tartrate counted in their supersaturation, as they count it). The limit was a factor of 3, set before it was computed; it is
  printed by the test and not held. Why is not known. What differed: the stirring (a magnet at 500 rpm against a propeller at 1200),
  the vessel (100 against 150 mL), and the cooling (the later study cooled its solution to each temperature from 25 °C).
- Water with 12 % alcohol stands for water, and 11.5 °C for every temperature.
- Just past saturation, S under 1.01, both studies' laws give no crystal at all, so a clear filtrate does not turn on which is right.

## 4. Tests and records

`native/tests/test_tartar.cpp`:

- the law at Gerbaud's eight times (within 21 %, held to 25 %); Bajul's printed (44 to 157 times);
- a clear solution at S 1.0075 stays clear a day, and gives its excess to a thousand crystals put in, none added;
- in the running lab, a first crystal at S 1.92 after 66 min (Gerbaud: 68);
- ten crystals of 1.5 mm grow to 2.8 mm in a day (Gerbaud: 2 to 3, by eye), held to a factor of 3.

Stage 827's solubility checks hold with their limits as they were; the test finds where the ions are at the constant, since the fast
balances alone no longer crystallise it.

**Records**: every digest moves, by the table's layout (a reaction made by the reader goes, a listed one comes). No reading of the 101
experiments moves beyond its instrument's resolution, and no experiment holds cream of tartar. 195 values in `boyle`, `henry`, `siphon` and
`syringes` moved within it (the most by 3 % of it): not this stage's. `boyle` played on main alone and on Stage 827 alone gives
these same values; main's kept readings of it were old, and main has made them again since.
