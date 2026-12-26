# Stage 1364: sal ammoniac leaves when it is heated

Playtest found it: a gram of sal ammoniac on a burner reaches 546 °C and stays 1.0000 g of NH4Cl(s). It should part into ammonia and hydrogen chloride and be
gone by some 340 °C. The game has no hydrogen chloride gas.

## 1. The law (written before it is built)

NH4Cl(s) = NH3(g) + HCl(g), one equilibrium from the heats, entropies and heat capacities of the three, no pressure of its own in `data/` and no special path.
Hydrogen chloride comes with its whole set, by the laws ammonia has: it dissolves, spreads, smells and harms. The white solid that comes back on cool surfaces would be
the same law run backwards; it is not built here (GAME_SPEC §20, `sal_ammoniac_no_white_crust`): a stage of its own. Fuming hydrochloric acid: not included before the Inbox is told which records it moves.

## 2. What it is held to (limits written 2026-12-25, before the sourced sum is made)

**The pressure.** Smith and Calvert 1914 (J. Am. Chem. Soc. 36, 1363, Table VI, static, points from 248 to 346 °C; read): 49.5 mmHg at 250 °C, 97.5 at 270, 252.5
at 300, 458.1 at 320, 610.6 at 330, 760 at 337.8, 1063 at 350. Smith and Menzies's own second method gives 587 at 330 °C, 4 % under. **The limit: 4 %**, what the
same laboratory's two methods differ by. Older authors lie from 518 to 675 at 330 °C and are not used. The heat of sublimation: 176.6 ± 0.4 kJ/mol (Wagner and
Neumann 1961, by the NIST WebBook; second-hand).

**Seen before this was written**: a rough sum with the gas's row from memory, 316 mmHg at 300 °C and 577 at 320, some 25 % over. So a miss is expected. Two causes
to look at, neither a number to turn: the salt changes its crystal at 184 °C (a heat of its own, which the game's one row does not have), and heat capacities are
constant. If it misses, it is listed as known wrong with its figures; the limit stays.

**How far the vapour is parted** is disputed: some 65 % (Smith and Lombard 1915, vapour density), 85 % (de Kruif 1982, abstract), nearly whole (1969, mass spectrometer, abstract;
Stephenson 1944, abstract). The law takes it as whole.

**The rate.** No vaporization coefficient was found as a number. Chaiken and others 1962 (abstract) have the rate's activation energy at a third of the heat of
sublimation and its frequency factor some 10^4 low, so the surface step may be slow. Kuzmin and others 2024 (read) fitted 20 mg under a closed lid: a rate of that
pan. Which is used is decided before it is run, and written here.

## 3. The sum on sourced rows: it misses, and why (2026-12-25)

With the game's own rows for the salt and ammonia and NIST-JANAF's for hydrogen chloride (Chase 1998, Cl-026: −92.312 kJ/mol, 186.901 and 29.136 J/(mol K)), the pressure is over
Smith and Calvert's by 15 % at 250 °C, 21 at 270, 25 at 300, 26 at 330 and 25 at 350. The limit is 4 %: **missed**. JANAF's row for ammonia in place of the game's changes it by under
1 %. The heat of the reaction at 25 °C is 176.0 kJ/mol, measured 176.6.

The cause is the salt's own heat. JANAF's whole table for it (Cl-029) has the change of crystal at 457.7 K, 3.93 kJ/mol, and a heat capacity that grows from 86 to 110 J/(mol K) below
it. With the three whole tables the pressure at 500 and 600 K is 19.9 and 550 mmHg, where Smith and Calvert's law gives 21.6 (carried below their points) and 561: 2 % at 600 K. So the
law is right, and the salt's one row, its heat capacity constant and its two crystals one, is what misses.

Two ways, to choose between before anything is built:

- **A**: the row as it is, the pressure listed as known wrong, 15 to 26 % over.
- **B**: the salt's two crystals as two solids, their change at 184.5 °C a reaction of its own, each with its own sourced row: the general law, no special path, one more substance.
  What the constant heat capacities still miss after that is worked out before it is chosen.

**Chosen: A (2026-12-25).** In temperature the miss is small: the game reaches a measured pressure 3.5 K early at 250 °C, 6.9 at 300 and 8.1 at 350, and one atmosphere at 329.6 °C where the
measured law has 337.6. B, summed the same way, reads 2 to 8 % under (0.956 of the measured at 250 °C, 0.977 at 300, 0.951 at 330, 0.921 at 350), so it misses the limit as well at 250, 330 and
350 °C, for one more substance and one more reaction. The simpler model is taken. The 4 % stays the limit, the test says the miss by its figures, and `data/simplifications.json` gets its
line: one row for the salt's two crystals, its heat capacity constant. What would mend it for every substance is a heat capacity that grows with temperature, a matter for the kernel, not
for this salt. The change of crystal at 184 °C, and the heat it takes, is not in the game.

## 4. The rate, chosen before it is built or run (2026-12-25)

**The law is the one iodine sublimes by** (Stage 382, GAME_SPEC §7 Surface law): the crystals' surface step and the vapour's spreading through the gas round the grains, in series. It is
written for a solid with one gas. With two, today's code falls through to the branch for a substance that melts, and in a dry cell the surface step alone sets the pace.

**Widened, one sum for any number of gases.** At a rate J (mol/(m² s) of the reaction) each gas i stands at the surface at c_i + ν_i J d / (2 D_i), d the grain's diameter and D_i the gas's own
diffusion. The spreading's rate is the J at which those concentrations are at the equilibrium: Σ ν_i ln(1 + ν_i J d / (2 D_i c_i)) = A / RT, one root, the left side rising with J. With one gas it is
today's formula, 2 D (c_eq − c) / (ν d), so iodine's numbers must not move. Tests before the code: one gas reads as it did; two gases of one D from none of either give sqrt(K); the slower gas, hydrogen
chloride, holds the faster back; ammonia already in the air holds the salt back.

**The surface step: a sticking coefficient of one**, as iodine's, declared an estimate. The evidence is against it: Chaiken's abstract has the frequency factor some 10⁴ low. No coefficient was found
as a number, and none is made up from an abstract. So the game's salt leaves at the fastest the air lets it, and a real one may be slower. It goes in `data/simplifications.json`.
Kuzmin's pan is not used to set it: that would be fitting to one case.

**Left to a stage of its own:** a wall takes a deposit from one gas only (`Kinetics::walls`, "one solid to one gas, each once"). The white solid on cool glass needs a wall that takes two
gases together, in the salt's proportion. Until it is built, no text may say the white solid comes back on cool surfaces.

**Built (the sum alone).** `spreading_rate`, `test_spreading.cpp`: one gas against its closed form, two against their quadratic, to 1e-10. Iodine keeps its closed form in the code, so its numbers
cannot move; no other reaction in `data/` reaches the widened branch (the magnesium ones have a gas driver and return before it). Not yet run in a cell: that waits for hydrogen chloride's rows.

## 5. The first run (2026-12-25)

| Held to | Limit, written before the run | Read |
|---|---|---|
| Hydrogen chloride over acid of 3.240 mol/kg, 25 °C (Bates and Kirschman 1919: 0.00780 mmHg) | 7 % | 0.00781, +0.1 % |
| The salt's first loss at 450 K, the two gases' spreading worked by hand | 3 % | 1.0265 mg/s for 1.0271 |
| The same at 520 K | 3 % | 26.157 mg/s for 26.184 |
| Smith and Calvert's pressures, 250 to 350 °C | 4 % | **missed**, 15 to 26 % over (section 3) |

Told, not held (no limit was set for it): the stronger acids. 5.041 mol/kg reads 0.0557 mmHg, as measured; 7.148 reads 14 % over and 9.990 40 % over. The activity law was fitted to weaker solutions. Nothing in
`data/` was turned to any of these.

**Dissolving reaches past the salt**: every solution with hydrogen and chloride ions now has some of the gas over it. Which records and speeds that moves is measured next, before the Inbox is asked.

## 6. What it costs: one sample of `sulfate` (2026-12-25)

That experiment's barium chloride stands in 0.1 M hydrochloric acid. Its dried crucible is left with some four to eleven quanta of water (1e-12 mol each) and one or two of chloride and hydrogen chloride. The joint
solve (GAME_SPEC §8) of that cell takes 89 rounds, then a second one takes its 64 and gives up. On this Mac, the dearest sample's work, the experiment's whole work, and its slowest speed (10x needs 27.8):

| Build | Dearest sample | Whole | Slowest |
|---|---|---|---|
| Without the gas (Stage 1167's) | 1.39 G | 71.1 G | 55x |
| With it | 3.05 G | 78.1 G | 42x |
| With it, and the trial below | 2.98 G | 75.6 G | 45x |

**Tried and taken out**: the solver's cure for a swing (Stage 297, a secant step) made to work after cut steps too. It ends that cell's endless swing (12 solves given up in the experiment's recorded cells, then 6). It does
not lessen the rounds in all (2149, then 2214), and it is a change to every cell's solver for one part in forty of this sample. What is owed is a joint solve that is quick on a cell of a few quanta.

The Inbox accepted it (question 1427, A, 2026-12-25): recorded as owed beside the old ceiling, and paid by Speed's Stage 1393, a joint solve that is quick on a cell of a few quanta, with no trace trimmed and no threshold.
The owed figure is the largest measured: 3.25 G for that sample on GitHub's x86 runner.

## 7. Playtest's case (2026-12-25)

1 g of sal ammoniac with 3 g of table salt in a 50 mL beaker over a burner at 0.85: `test_sal_ammoniac_heated.cpp`. Before, 1.0000 g left at 546 °C. Now under a milligram is left at 110 s, and none at three minutes; the
table salt is whole. The limits (1 mg left, the salt whole to 1 mg) were written before the run.

## 8. What moves (2026-12-25)

Every experiment of the catalogue against its record, on GitHub's runners, before main's Stage 1179 (with 721) was merged; the four below were made again after it. Four move a reading beyond its instrument's resolution; 21 move within it, the most by 0.06 of it; the other 78 are the same.

| Experiment | Reading | Was | Now | Resolutions | Why |
|---|---|---|---|---|---|
| `copper_cycle` | the funnel, step 14, drained | 60.28 °C | 60.99 | 7.1 | its hydrochloric acid gives off a trace of its gas; the emptied vessels' last films, and with them the air's exchange at their mouths, end at other moments. 31 readings of this kind, of steps 8 to 16: the funnel's water 0.004 g, now 0.036; the beaker, dish and flask by 0.1 to 0.5 °C; the flask's water by 0.04 g |
| `sulfate` | the crucible, step 21, drying | 88.78 °C | 88.42 | 3.6 | the same, in the crucible it dries in |
| `antacid` | the flask at its end point | pH 9.073 | 9.104 | 3.1 | the end point: some 5e-8 mol of acid gone moves it; the conductivity moves by 0.005 % |
| `lechatelier` | the warmed tube, step 8 | 55.29 °C | 55.10 | 1.9 | 1.9 mg of hydrogen chloride leaves its strong acid, and takes its heat |

The table is against main at 61cd18ad0 (2026-12-25, 22:32), where `copper_cycle`'s beaker already keeps 0.054 g after its pour of all: that is main's (the pour's last step, Stage 1468's), not this stage's.

The causes of the first two are read from the readings beside them, not traced step by step. The acid of `lechatelier` is where the law gives too much gas (§20, `strong_acid_vapour_high`).

## 9. Two more ceilings, at 100x (2026-12-25)

The gate held two that question 1427 did not name; the Inbox accepted both (question 1444, A), beside their old ceilings:

- `sulfate`, step 22, the same crucible out to cool: 1.15 G, then 1.59 on the runner (1.51 on this Mac). Paid by the larger memory below: 1.22 G on this Mac, inside its limit of 1.44, so its owed figure at 100x is taken out. Its sample at 10x stays owed (3.04 G).
- `qualitative`: a sample of 14 steps where 12 were recorded, 92 for 84 in all, its slowest speed 468x for 475x. What holds the steps is the dissolved carbon dioxide of the open acid bottle; that its acid's gas is the reason is a
  reading of that, not traced. Owed by Chem, to be traced in the stage that pays.

## 10. The settlings' corpus (2026-12-25)

The gate of 15:59 found 71 of the 1,534 kept settlings (`native/tests/data/corpus/settled.jsonl`, Stage 149) leaving another state: every one of a play with hydrochloric acid or a chloride, whose acid now has a gas to be in balance with. Each
line's outcome is made again from the same cell, as Stages 539's, 850's and 1135's were; no cell is changed. 42 move by under a thousand quanta (1e-9 mol). The most are two of `lechatelier`'s, which now hold 8.9 µmol of hydrogen chloride as gas,
and two all but dry crucibles of `sulfate`'s (3.5 µmol of water). With them the solve agrees with the settling to two quanta in 905 open cells, its floor of 901 as it was.

## 11. Two tests of other stages (2026-12-25; question 1452, approved by the user)

- Puzzle 40 (`test_puzzles_1301.cpp`): the 1 M acid boiled alone leaves nothing, as real hydrochloric acid does; the syrup of 2 g was there only because the acid had no gas to leave as. The puzzle and its text stand.
- `test_author.cpp` (Stage 220): `lab.json`'s limewater alone is no longer held to the copy taken from the shelf, but to the same bench opened from its own source, still at two quanta: opened beside the concentrated acid it draws in air with
  107 quanta of its vapour, which a copy made by itself does not. All 35 benches with something taken are held to their source as well, each at 0 quanta. No limit is widened.

## 12. A trace of acid in distilled salt water (2026-12-25)

A train of seven stages failed on `chemsim_folder` (Stage 809: "the receiver holds the water, and none of the salt"): 75.9 g of distilled water held 8.0e-8 g of chloride (2.2e-9 mol) and no sodium. No salt was carried over: boiling
salt water gives off a trace of hydrogen chloride, and since this stage the game has that gas. This stage's own gate did not run the entry.

The law, apart from the engine: from the textbook heats, entropies and heat capacities of HCl(g) and its ions, a(H)a(Cl)/P is 2.0e6 at 25 °C and 2.9e3 at 100. With water's own acidity at 100 °C, and the salt going from 1 to 4.7 mol/kg as
the flask boils down, that is 1.5e-9 to 2.2e-9 mol; 1.1e-8 (3.8e-7 g) at the very most, at pH 5.6 throughout and 105 °C.

Held to a measurement: `measured: hydrogen chloride leaves hot water as Simonson and Palmer measured it` (150 and 200 °C; -0.94 against -0.8 and -0.18 against 0.0 in the log, limit 0.2: the second passes narrowly, the game's is the lower).

The user approved it (2026-12-25, "Recommendations approved"; question 1494, A, by the inbox): `chemsim_folder` lets the receiver hold at most 4e-7 g of chloride, and still no sodium; this run holds 8.0e-8.

`measured: hydrogen chloride over boiling salt water is the law's ...` holds the balance itself at 100 °C, within 20 %: 0.91 of the law in 1 mol/kg of salt and 0.94 in 4.7. The acid's mean activity coefficient is 0.691 at 1 (Mesmer and
Holmes 1991, measured) and 1.236 at 4.7 (`pitzer.dat`; 0.678 at 1). Its first limits, a guessed coefficient of 0.5 to 1.1 and 4e-7 g for all 76 g distilled at 105 °C from 4.7 mol/kg at 1e-6 of acid, failed at 4.7 (1.37 of the law with
coefficients of 1, 1.21 allowed; 4.9e-7 g): the guess left out that an acid in strong brine is more active than the salt. So "3.8e-7 g at the very most" above is not the most: that corner gives 4.9e-7. The user's limit stands
as approved, five times this run's reading.

What the 20 % rests on: judgement, chosen after the readings, not the sources' own uncertainty. The two sets differ at 1 mol/kg by 1.9 % in the coefficient, 3.9 % in the pressure; the game is 9 % under there, outside that. The heats' and the
activity model's own errors at 100 °C are not worked out. So the band waits for the user (the inbox's question on it, 2026-12-25).

The user approved the 20 % band (2026-12-25, "Recommendations approved"; question 1502, A, by the inbox): written as judgement; the game's 9 % in weak brine and 6 % in strong are a known miss, C-18 in the review ledger, for Critic to trace.

`qualitative` at 100x: request 1521 accepted a third figure over its ceiling, its dearest frame at 1.251 of its record's instructions, 1.25 allowed. It is paid here instead, and no row was kept for it: the kernel's memory of a solution's excess
(Stage 383, `excess_of_kept`) held 16 mixtures, each in one place, and a bench of several flasks put its own out; it holds 128. The same inputs give the same bits, so no digest moves by it. The two step counts of question 1444 stay owed.
