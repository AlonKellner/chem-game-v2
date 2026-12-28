# TDD 830: water holds the air's oxygen

Oxygen dissolves in water by Henry's law, as carbon dioxide does (Stage 64). The first half of rusting: iron oxidised by it is the
next stage's.

| Phase | What | State |
|---|---|---|
| 1 | O2(aq): its row, its exchange, its diffusion, their sources | done |
| 2 | The gate: Benson and Krause, 0 to 40 °C | done |
| 3 | Reach and cost | done; `alum`'s 3.2 % accepted by the user (question 519), no ceiling raised |

## 1. What it is

- `data/species.json` `oxygen_aq`; `data/reactions.json` `oxygen_dissolution` O2(g) -> O2(aq), a fast equilibrium with no constant of
  its own; `data/solutions.json` its diffusion coefficient. Sources: `docs/DATA_SOURCES.md`, "Dissolved oxygen (Stage 830)".
- The rows are OBIGT's as they stand. They give Benson and Krause's dissolved oxygen within 0.5 % from 0 to 40 °C; nothing was fitted.
- Water that a bench sets out has stood in air: it begins with the oxygen the room's air gives it at its temperature, by the same two
  rows (inbox question 545). An item that says `boiled_out` begins with none; `salts_ph`, whose note says freshly boiled water, says so.
- Left out (`dissolved_oxygen`, GAME_SPEC §20): salt's lowering of it, nitrogen, the hours still water takes to fill.

## 2. Reach

Every vessel with water under air now holds some 8 to 9 mg/L of it, so the state's digest moves wherever there is both.

- The demo session, before against after: 1,576 readings shared, none moved beyond its instrument's resolution; the new ones are the
  dissolved oxygen's own, at most 2.2 mg. Its waits end a little later (13,900 to 13,907 s simulated in all).
- Cost, one timing each on a busy machine: 575 to 598 µs a step.
- The step's length: a dissolved gas may change by 1 % a step, a limit set by carbon dioxide's ions in a conductivity (Stage 256). On
  oxygen, which nothing else reads, it cost short plays 13 to 30 % more steps. A dissolved gas that no other reaction names is now held by its gas
  where that is beside it, and by the usual share elsewhere (until 2026-12-23 the code still held it there to carbon dioxide's 1 %, which
  took `capillary` to 503 steps against its record's 369, and 403 against 258 at 100x: the gate refused it; now 375 and 260); `standard`, `boiling_point`, `separate` and `yield` take their old steps again. Once
  a reaction takes dissolved oxygen (rusting), the limit is back by itself.
- `alum`, whole, in instructions against Stage 827: all its work 3.2 % more, its dearest reading 2.6 % (3.2 % and 2.8 % at 100x), its steps
  19,925 and 19,924. It was 7.4 % for a while: a rule of this stage's, which finishes a trace dissolved in a trace of liquid to its quantum by the
  slow settling, compared the rounding with the least liquid there, so a trace of ethanol in much water set it off (365,000 of 1.2 million asked).
  It now compares with all the liquid that dissolves; no experiment's reading moved beyond its resolution by that.
- The experiments (records made on GitHub's runners, against Stage 992's, the wall's sliver mended in both): 101, 113,418 readings shared, 91 experiments
  with none beyond its instrument's resolution. The other ten, each by its furthest reading (`siphon` and `triiodide` stood here too, by 14
  and 3.7 times: the step's limit at fault, above; mended, both read as before). `henry` was traced: the oxygen its CO2
  syringe's water brings (0.21 mg) leaves for the gas, 0.26 % more of it, which is its 145.8 to 146.2 kPa; its 790 kPa is the first
  instant, before the plunger has moved, and it stands at 101.685 kPa both ways after. The others were not traced:

| Experiment | Beyond | Furthest at | Before → after | Times its resolution |
|---|---|---|---|---|
| `henry` | 16 | step 1: Your guess, co2 kPa | 790.565 → 740.863 | 497.0 |
| `alum` | 2 | step 19: Dry on the suction, bath water l g | 437.42 → 437.446 | 2.6 |
| `magnesium_oxide` | 2 | step 11: The lid back, crucible celsius | 1200.04 → 1200.24 | 2.0 |
| `syringes` | 2 | step 5: Push one, water_b water l g | 56.4999 → 56.514 | 1.4 |
| `ksp` | 2 | step 26: Shut it, and read it, flask_b pH | 5.16111 → 5.14849 | 1.3 |
| `copper_cycle` | 3 | step 14: The copper into the dish, funnel celsius | 59.8051 → 59.6813 | 1.2 |
| `isopycnic` | 2 | step 3: The gradient makes itself, tube_b kPa | 101.721 → 101.842 | 1.2 |
| `freezing_point` | 4 | step 13: The solution freezes lower, bath water l g | 70.9033 → 70.914 | 1.1 |
| `ethanol_rises` | 4 | step 3: Ten days, tube_b kPa | 101.447 → 101.341 | 1.1 |
| `antacid` | 2 | step 15: Shut it, and read it, flask pH | 9.07224 → 9.08252 | 1.0 |

- Against main with Stages 909, 998 and 914 (2026-12-24) an eleventh stands beyond: `triiodide`, 2 readings, step 23 (Shut it), beaker_b water l g, 48.594 → 48.557, 3.7 times its
  resolution. Stage 909 had moved the same reading from 48.558 to 48.594 (its document, 3.65 times); with this stage on top it is back where it stood. What tips it between
  the two, 0.037 g apart, was not traced. `extraction`, `vacuum`, `vapour` and `quota` were made again on that main, and none has a reading beyond.
- `syringes`: the plunger of the water let go is back to between 49.89 and 49.90 mL, the oxygen pressed into the water coming out a step later, and
  its step 2, "It hardly moved", asked for 49.9: it waited once where it passed at once, 384 steps against the record's 317 (the same play 318). The user
  (2026-12-23, inbox request 657): it asks for 49.85, its words, "back at 50 mL", as they were; no pace record moves. The number was changed after the count
  was seen.
- `charles`: its worst sample takes 82 steps (the limit was 81.4, the record 74), and 45 at 100x (44, 40): on Stage 992 without the
  oxygen 78 and 37. Its totals stay inside their old records' limits. The user (2026-12-23, inbox q694) accepts the two: `data/pace.json`,
  `steps_why`. The same sample's instructions at 100x, 1.32 of their record on main with Stage 989 (the limit 1.25), were
  found after and not in that question: accepted by the inbox on the user's behalf (request 728), `work_why`. Both, and the boiling
  bottle's steps below, are a debt with a row of its own: T-CORE-19.
  Main then lowered its record at 100x from 180 steps in all to 143 (Stage 1110's merge, 2026-12-24), and this stage's 159 stood 2 over the
  new limit: accepted by the inbox on the user's behalf (question 1059), the same debt. A merge of main had dropped the approved figures
  from `data/pace.json` (Stage 1095's fault); put back as they were.
- The pressure session, made again on Stage 992: two readings beyond, both of the bottle that has just burst (1,288.5 s, 402 kPa,
  in both runs), read as its gas still leaves: 104.46 to 104.22 C (2.4 times its resolution), nitrogen 0.2104 to 0.1993 g (1.1).
  The last wait takes 3,100 steps where it took 3,099 (main without the oxygen: 1,472, to the same burst at 1,288.7 s, 403 kPa).
- Steps, every experiment: 1,928,848 to 1,928,922 in all, over 1 % in two (`freezing_point` 2,484 to 2,513, `syringes` 393 to 398).
- **`charles` is a little over its pace record** (found 2026-12-23, every `verify_golden` entry run on the runners: the commit gate had left it out): 539
  steps, 82 in its dearest minute, the record 523 and 74 (531 and 78 without oxygen); at 100x 159 and 45, the record 180 and 40. The last 5 quanta of
  dew in its syringe leave one at a time, and the guide holds a cell to its temperature's limit where its matter changed at all. Tried and taken out:
  counting only a change past `GUIDE_QUANTA`. It gave the record's 523 and 74, but a syringe let go (`knobs W1`) then stood at 99.967 mL and not 100:
  those quanta keep its steps short enough to be right.
- **The session `pressure` takes twice the steps**: 1,472 to 3,099, in its last wait alone (868 to 2,496). (This line said 3,261 to 3,085: two of this
  stage's own versions, not before and after.) Its bottle bursts at 130 °C, and the 197 g of water that lies there holds a bubble of its boil. Of steam alone
  the bubble went at once; with some 50 µmol of oxygen in it it shrinks as the water cools from 100 to 89 °C, its steam changing by more than its share a step,
  so some nine seconds go at the guide's shortest step, 4.2 ms. No reading shows it. Left as it is: a looser rule for a bubble's steam moves every record.

- **Known wrong, printed and not held** (question 559, the user, 2026-12-23): in a spun tube at rest, dissolved oxygen misses SD1's 2 %. It is some 65,000
  quanta a layer, 25 or fewer apart from one layer to the next, so a quantum is 5 % of the gap; at least 8 gaps miss, the worst seen by 1.26 times what a
  quantum in each of its two layers gives. The counts do stand evenly (65,209, 65,235, 65,260 ... 65,814 down 32 layers). The other sedimentation tests
  now spin under nitrogen, SD1 as it was; no test holds oxygen in a spun tube.

- **A bubble under water is not at rest in air** (`capillary: a tube of air lying under water`, found 2026-12-23: the commit gate had left it out). In 300
  steps one quantum of the bubble's oxygen dissolves and water enters at both mouths for the 2.4e-5 uL it leaves: 18 crossings, the limit 6. Under nitrogen
  alone 4. The test is held under nitrogen, its limits as they were (the user, the same request); in air all but that count is held, and the count is printed.

## 3. Next

Iron oxidised at the lesser of oxygen's transport to it and the surface rate NISTIR 90-4266 measured in still aerated NaCl
solution at 23 °C (7.6 to 10 µA/cm², Fig. 15; inbox request 430). The report says that in solution the rate is not under oxygen's
diffusion control. It finds no speeding by salt from 0.0035 to 3.5 % NaCl.
- **`divider` costs 1.27 of its record** (2026-12-23): 5.13 G instructions under this stage, 5.54 G with it, the same 349 steps, 8 % dearer each; accepted as owed
  (inbox question 879), Speed's to mend. `vapour` at 100x reads 92.8 M, over its 90.5 M until Stage 998 lands: this stage lands after it.
  On the train of Stages 909 and 998 (87b195dad): `divider` 1.07 of its new record, `vapour` 1.09, neither owed any more.

## A drying film and the gas dissolved in it (2026-12-24, on main with Stage 944)

Its land's gate found it (`residue_dries.3`): a gram of alum and 15 mg of its acid liquor, heated dry, kept 11 ug of liquid at 270 C with 334 solves given up; main dries it in half a minute.

- **The cause**: a film at the edge of the activity model's range is crystallized by a solve of the crystallizations alone, with no gas in it (Stages 256 and 562). That solve may take the liquid to nothing only where all that is dissolved can leave by a reaction it has. Some 20 quanta (2e-11 mol) of dissolved oxygen could not, so it was never tried.
- **The mend** (`sim.cpp`, `dry_gases_`): a dissolved gas that no crystallization names goes back to its gas before that solve, both taken as one move, and the liquid left dissolves its own of it in the solve that follows. Tried first and left: the exchange given to that solve itself, where 258 of 959 solves came to no rest.
- **Held by** `invariant: a film dries out whether or not the air over it holds a gas that dissolves in it, as soon and with no more solves given up (Stage 830)`: in air and in oxygen against the same film in nitrogen, with 0.7, 1 and 1.3 times the liquor: no more solves given up, and dry at most 5 % later.
- **The boil-over test reads a second later (the user's choice, 2026-12-24, question 1235).** Its limit of 12 mL is unchanged. At the moment the overflow is said the level falls 1 mL each half second: 11.994 mL on Stage 1252's build, without this stage, 11.937 here, 12.030 with 890. A second later: 10.62, 10.61, 10.63.
- **The gas leaves the film only for a gain (found on a train, 2026-12-24).** Driving the oxygen out before the crystals' solve was taken whatever it cost. Lithium chloride boiled down has a film at the range's edge and no salt to crystallize: 167 times its oxygen was driven out for less entropy, by 8e-8 J/K where T1 caught it (`lab_tests.analysis.4`, step 950). It is now taken only with what crystallizes after it, and where the two together gain entropy by T1's own bound (Stage 1187's measure); if not, the film crystallizes with its gas in it, as before this stage. With it, on Stage 1187's rule: dry at 360 to 367 s against 348 to 358 in nitrogen (at most 4.0 % later), 29 to 99 solves given up against 144 to 154. (On this branch without Stage 1187 the nitrogen film still dries by the shortcut that stage took away, in 21 to 35 s, and the comparison fails: the two land together, by 890's merge of main.)
- **Solved once (2026-12-25).** Where driving the gas out loses entropy, what crystallized is taken with the gas put back, if that
  gains entropy and liquid is left to hold it; only otherwise is the film solved again with its gas in it. Solved twice, alum's dish over
  the burner, where the gas stayed at every one of 61,511 passes, cost 166 G instructions in its last part (its dearest sample 1.39 of
  main's); now 137, main's 134. The crystals first, the gas driven out only when nothing more moved, cost 134 but left the films wet
  (two of `test_residue_dries.cpp`'s four tests failed), so it was not kept.
- **The test changed (the user's choice, 2026-12-24, the inbox's question 1215).** It asked first for a film dry in 120 s with no solve given up. Since Stage 1187 on main the film holds on for some 350 s with or without this stage, and 144 to 154 solves of it are given up in nitrogen too (Stage 1256's). Measured with both: 356, 344 and 360 s in air and 360 s in oxygen against 358, 348 and 353 s in nitrogen, at most 3.4 % later; 93 to 107 and 44 to 47 solves given up against 144 to 154. Without Stage 1187: 19 to 35 s, none given up, at most 3.8 % (a second in 26) later. The 5 % was set after the first of these numbers.

**The corpus with Stage 1135 (2026-12-24)**: this stage's harvest (1,608 settlings) made again on main with 1135's three liquids: 61 leave another state,
59 of `ammine`'s and 2 of `alum`'s, as 1135 found of its own fifty; the most of any species is 0.14 mmol of dissolved ammonia (0.7 % of its cell's). The
other 1,547 are the same to the quantum.

## A loaded lab went on otherwise (found on two trains, 2026-12-24 and 25)

`lab_tests.lab.14.5` (D2: a saved lab, loaded, goes on as the one that was not) failed from the demo's save 21 with this stage and Stage 890 aboard. Two of 57,666 saved values differed, both the
flask's `swirl_holds`; everything else, matter and heat with it, agreed to the bit.

- **The cause** is older than this stage (Stage 32): what a swirl could hold is worked out for the vessel's contents and kept, and the save tells of it only where the vessel turns or holds solids
  up. A swirl that had died left it in the running lab and not in the save. Once crystals were held up again the save told of it once more: the old value in the one, none in the loaded. These
  stages move when the cooling flask's crystals are held up, so the demo met it first.
- **The mend** (`lab_pouring.cpp`, `set_stirring`): a vessel that neither turns nor holds anything up forgets it. A rule for every vessel. Stirred again, it is worked out again.
- **Held by** `lab: a swirl that has died is forgotten, so a lab saved after it goes on as the one that was not saved (Stage 830)`, which fails without the mend.
- **What it cost**: on 2026-12-24 it was put down as a record to make again and not followed up; a digest that departs after loading is never one.
