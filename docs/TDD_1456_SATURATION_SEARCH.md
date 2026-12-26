# Stage 1456: a crystal's saturation searched inside a bracket

Found by Critic (2026-12-25, the review ledger's C-11) while tracing another lead: a hydrate dissolving from a dilute solution could go all at once.

## 1. What was seen

60 g of magnesium sulfate heptahydrate (2000 grains) under 50 g of water in a room at 55 °C, left alone: it dissolved at 0.06 g/s for 7 s, stood for 2 s, then 59 g were gone inside one half second and the liquid fell from 54.81 to 38.86 °C in it.
Frame by frame (a sixtieth of a second each) the worst frame took 29.06 g and 7.84 K. At 45 and 30 °C, and for copper sulfate pentahydrate and sodium chloride at 55 °C, the same bench was smooth. Every conservation total stayed exact: the fault was
a rate, not a balance.

## 2. Why

The surface law's film carries `Sh D / d (C_eq − C)` (GAME_SPEC §7), `C_eq` the concentration at which the crystal's affinity is nought with all else held. `surface_steps` found it by Newton's steps in `ln n`, eight at most, with nothing to hold
a step that went wrong.

A hydrate's affinity to come out, against its ions' amount with the water held, is not monotonic: each mole dissolved takes `n` moles of water, so `ln Q = ν ln(m γ) + n ln a_w` rises, turns at the hydrate's own composition (`m = 55.5 / n`: 7.93 mol/kg
for a heptahydrate, 5.55 for a decahydrate) and falls. A first step from a dilute solution is long (the slope there is the dilute one, the root far) and lands by the turn, where the slope is near nought or reversed; the next step is thrown anywhere.
Traced on the bench above, the cell at 0.08 mol/kg: step 1 to 7.8 mol/kg (affinity +3924 J/mol, slope −331 J/mol), step 2 +11.86 in `ln n` to 5.7e16 quanta (57,000 mol), then six steps of −1/3 through numbers of 1e19 J/mol; the search ended at
`C_eq = e^14.4 C`, and the step's one transform took 0.169 mol.

The kernel test of §4 shows how wide it was on the unmended search, the film's rate against the law's from a solution at each share of saturation (a kilogram of water):

| the crystal | at | out (of 7 shares from 1e-4 to 0.2) | the worst |
|---|---|---|---|
| MgSO4·7H2O | 55 °C | 6 | 15.6 against 1.31; 0.0004 against 1.33 |
| MgSO4·7H2O | 25 °C | 0 | |
| FeSO4·7H2O | 50 °C | 2 | 1.4e19 against 1.07 |
| ZnSO4·7H2O | 30 °C | 6 | |
| CaCl2·6H2O | 20 °C | 7 | |
| Na2SO4·10H2O | 15, 30 °C | 0 | |
| KNO3, KI | 25 °C | 0 | |

So it was not one bench: most dilute solutions of these four hydrates dissolved them at a wrong rate, by a tenth to many decades either way.

## 3. The mend

`rate_surface.cpp`, `surface_steps`: the search keeps a bracket, in `ln n` taken the way `C_eq` lies (over `C` where the crystal gives the species up, under it where it is used up):

- `near`: the furthest point met this side of `C_eq` (the affinity's sign the start's) whose slope led on;
- `far`: the nearest point past `C_eq`, or this side of it with its slope turned back (past the turn);
- a step that would leave `(near, far)`, or that points back this side of `C_eq`, is replaced by the bracket's middle; after a refusal the search goes on by its own rule (a step under 0.02 ends it) to 40 rounds, not 8;
- no root under the turn (the hydrate melts in its own water: sodium sulfate decahydrate over 32.4 °C): the halving comes to the turn itself, and `C_eq` is the hydrate's own composition at its face;
- a search none of whose steps is refused takes the same steps as before, to the bit (the step is the same expression; the bracket only reads it); a start whose own slope is turned back (a solution past the hydrate's composition) is searched as
  before.

One rule for every surface reaction with a dissolved species; no salt is named. No data moves, no tolerance is changed.

## 4. Tests

Limits written with the tests, before the mend was run:

- `test_solubility.cpp`, "the film's gap is to the salt's own saturation from any solution under it": for nine crystals and temperatures (the table's, with potassium nitrate and iodide), `J(m) / J(m*/4) = (m* − m) / (m* − m*/4)` at seven
  shares of saturation, `m*` by the file's own climb (`holds`), to 5 % (the search's own 2 % in `C_eq`). 21 of 63 failed before; none after.
- the same file, "a hydrate past its own melting": sodium sulfate decahydrate at 45 °C has no saturation under its turn; the film's gap is to the turn, to 5 %.
- `test_hydrate_dissolving.cpp` (lab, a person's pace, SM1): the bench of §1 for 20 s, a frame at a time: no frame takes 0.05 g of the solid (ten times the film's own 0.005 g a frame by hand: Sh 2, D 1e-9 m²/s, 3 mol/L over 0.06 m²) nor 0.05 K.
  Before: 29.06 g and 7.84 K in a frame. After: 0.00106 g and 0.00021 K; 1.24 g dissolved in the 20 s.

- `test_solubility.cpp`, "a crystal dissolving into a solution that uses up its ion" (Watch's case): blue vitriol beside 0.1, 1 and 2 mol/kg of caustic soda, its own ion from one quantum up to a fifth of
  what the solution holds (`holds`, the soda in the water): the same ratio, to the same 5 %.

## 5. The calculator's tube (finding C-17)

The branch's gate failed Stage 1404's test of the calculator's screen: blue vitriol with caustic soda no longer drew
"They react". Traced (`chem_tool predict copper_sulfate_pentahydrate sodium_hydroxide_aq`):

| | verdict | crystal dissolved in the tube's 10 min | steps | work |
|---|---|---|---|---|
| main | reacts | 19 % (0.0193 of 0.1 mol) | 12 937 | 6.6 s |
| the search mended, the tube as it was | slow | 0.28 % | 22 346 (three tubes) | 15 s |
| the search mended, the solid in grains | reacts | all of it; 0.050 mol of copper hydroxide from 0.100 mol of soda | 460 | 0.18 s |

- **The search is right beside the base.** From one quantum of copper ion it comes to the crystal's own saturation
  (ln of the ratio 27.9, as into water). On main its first step landed at 41 with no slope to trust, and the lump went
  at fifteen times its film's rate: the old verdict was the fault's.
- **The tube was wrong**: `tube_bench` set a solid as so many moles and no grains, one lump, where Storage hands out
  5 g in 2 500 000 grains (`data/palette.json`, `jar_amount`). A lump of 25 g dissolves by its film (Sh 2) in hours.
- **The mend** (`predict.cpp`, `amount_of`; agreed with Year1, whose calculator it is): a solid's grains are the jar's,
  by weight. CP1's bench side (`test_predict.cpp`, `on_a_bench`) takes the same, as a player's beaker has them.
- **Verdicts that move** (main → now): iron + copper sulfate, zinc + copper sulfate, aluminium + caustic soda, copper
  oxide + sulfuric acid: slow → reacts. Iodine + thiosulfate: back → reacts. Unmoved of the fifteen tried: magnesium
  and calcium carbonate in hydrochloric acid, Epsom salt and zinc sulfate in caustic soda, copper in silver nitrate,
  slaked lime in hydrochloric acid (react); zinc and iron in hydrochloric acid (slow); calcium carbonate in acetic
  acid (unknown).
- **Two tests' "slow" pair** (Year1's word): zinc in iron(II) sulfate was the calculator's example of "it would go,
  but slowly" (`test_predict.cpp` (b), `test_calculator_screen.cpp`'s "why not, in words"). It was slow as one lump; in
  grains its own law turns 49 % of the zinc in the ten minutes, and the page says "They react". Both tests now ask iron
  in hydrochloric acid, slow in grains too (0.15 % in the ten minutes; 0.9 % in an hour at 25 °C and 89 % at 80 °C,
  Diki et al.'s corrosion current and 92 kJ/mol, Stage 92); each test's checks are as they were.
- **The screen's test** (Stage 1404, "a long prediction shows working"; Year1's design and word): it hung on this pair
  taking seconds. `predict::Job` takes a test's hold (an atomic it waits on before it begins; none in play) and
  `Ui::hold_predictions(bool)` sets the screen's: the test holds, asks, steps a second and a half of frames ("working"
  fades in, no answer, the bench goes on), releases, and the answer eases in with no frame's jump, "They react".
  Nothing of the job's answer or the frame's path changes.

## 6. Records

Made again on GitHub's runners on the merged tip 65cf08ab9c (run 51861619878), each held to the one kept before.
Every other record stood (the all-records check before the merge).

| record | readings moved | the largest move | |
|---|---|---|---|
| `ammine` | 7316 | the beaker's conductivity at step 4 (ammonia in): 2502.78 to 2461.87 uS/cm, 3.27 of its resolution; at step 5 1970.31 to 1949.91, 2.07; every other under 0.15 | **beyond its resolution: made, and listed for the user** (`make approvals`) |
| `buffer` | 496 | the buffer's conductivity at step 5: 22720.28 to 22747.82 uS/cm (0.12 %) | within its resolution: made again |
| `sulfate` | 195 | the barium beaker's conductivity at step 26: 49476.4632 to 49476.4639 uS/cm | within its resolution: made again |
| `capillary` | 1 | the report's water kept in the 0.5 mm tube, in its sixteenth figure | within its resolution: made again |

Why `ammine` moves: its step 4 pours 6 M ammonia over 2.50 g of copper sulfate pentahydrate crystals, a hydrate
dissolving from a dilute solution, the fault's own case (§2). How much of it has dissolved by the end of steps 4 and 5
differs (the conductivity 1.6 % and 1.0 % lower); from step 6 on, with all of it dissolved, no reading is past 0.15 of
its resolution. The other three were not traced reading by reading: each holds a crystal with a dissolved species
(the buffer's salts, barium sulfate, the capillary's none: its one reading moves in its sixteenth figure, a sum's
order), and a search one of whose steps was refused before goes on now (§3).

### Made again on main's merge of 2026-12-26 (after the sign-off; records alone, no code)

The train put the stage out twice: first because `ammine`'s person run could not be played on main (not this stage's;
mended on main by Stage 1533), then because both sides had made `ammine`'s record, the merge took main's whole and a
check of it failed before the train made it again. So main (8a2e1cf397) was merged here, without a conflict, and the
four records made again on the runners on f18e44e151 (run of 02:50 UTC), each read against main's record of today and
against the one signed (25f4049cb9):

| record | against main's of today | against the one signed |
|---|---|---|
| `ammine` | 7690 readings moved; beyond a resolution: the beaker's conductivity at steps 4 and 5 (3.27 and 2.07, as above) and, **new**, the ice bath's water and ice from step 23 on (169.596173 to 169.567671 g, 2.85; 290.473721 to 290.502215 g, 2.85; 30 lines); the next 0.121 | 4433 moved; the bath's water and ice from step 23 on by 2.71 (169.594744 to 169.567671 g); every other 0.079 or less |
| `sulfate` | 282 moved, none past 0.001 of a resolution | 1125 moved, the crucible's temperature at step 21 by 3.59 (88.7845 to 88.4256 C): Stage 1364's move, landed since and listed by it, not this stage's |
| `buffer` | 538 moved, the most 0.62 (the buffer's temperature at step 5, 21.1178 to 21.1801 C; its conductivity 0.24, the 0.12 % above) | the same to the last figure but 95 in their sixteenth |
| `capillary` | 1, in its sixteenth figure | the same |

**The bath's 27 mg, what moves it.** Not this stage alone (signed: 0.143 of a resolution there) and not main alone
(`ammine` on Stage 1478's merge with main 37ab1e2e05, without this stage: the same as main's record, digest for digest;
run by Critic): the two together. Read step by step, the merged record is the signed one to the last figure through
step 21 and within 0.003 of a resolution at step 22 (single quanta of trace ions in the drying cake differ: the copper
hydroxide ion 7 quanta signed, 8 merged and on main). Step 23 is a wait that ends when the crucible passes 19.5 C: it
ends at 19.500129 C signed and at 19.500068 C merged, and the strict play is 3575 s signed (and on main) and 3574 s
merged. So the wait ends one check earlier, a second of the bench's time at its 60 times, and the ice bath beside it,
which melts 23.06 g in that wait, has melted 27 mg less: a shift of some 1e-4 K in the crucible, a thousandth of its own
resolution, is 2.7 resolutions of the bath read after a wait that ends on a crossing. The figures that account rests
on (asked by Chem), from the two records: the bath melts 109.679 g over the play's 3575 s, 30.7 mg a second, and as
evenly by the step (4.12 mg a step through step 22's wait, 4.21 through step 23's); at that rate step 23's wait is about
750 s and 27.07 mg is 0.88 s, one frame of the 60 times clock. The digest record counts the wait's steps: 5481 signed
(17797 to 23278), 5478 merged (to 23275), three steps fewer; three steps for a frame is twice the wait's mean step, which
fits a stepper that takes longer steps on a bench gone quiet, and is not shown. The gap is 27.07 mg at step 23 and stays
27.07 mg to step 38: one missed frame, nothing that grows. Inferred from the readings, the step counts and the two play
times, not from a traced run; which of the 46 stages landed since the signed base supplies the quantum was not
sought (six builds). Nothing of the physics is known to be righter either way: the record is made again and its 30 new
lines are **listed for the user** with the two declared before (`make approvals`).
