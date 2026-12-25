# TDD 946: a flame's heat over the rings it reaches (Stage 946)

A fix forward of Stage 924 (`docs/TDD_924_ROUND_FLOORS.md`), urgent on Watch's ledger: after 924 a test tube of water
boiled on a burner still held its floor's glass at some 600 °C and was warned of as its flame went off, because the
whole of its flame's heat went into its floor ring (`heats`, the burner to `rings.front()`), a bowl of 0.7 cm².

| Phase | What | Status |
|---|---|---|
| 946.1 | `flame::taken_by`: a flame's heat shared over a vessel's floor, wet wall and dry wall by its reach (Stage 538's law, `soot_laid`'s) | Done |
| 946.2 | Two more burner edges (`heats_wet`, `heats_dry`), kept and cut with `heats` (`heat_walls`); saved (`since(946)`) | Done |
| 946.3 | Stage 924's test tube row turned on; the old tests that moved decided (inbox request 620) | Done |
| 946.3b | A vessel's outside where the flame stands loses nothing to the room's air by convection (`flame::covered_by`; inbox request 654: A) | Done |
| 946.4 | Records made again; the moved listed | Done |

## The change

- `flame::taken_by(f, g, tops, wall_k)` (`flame.hpp`): the shares of what a flame gives a vessel, its base and side up to
  the floor ring's top, then each band to the next top (the wet wall to its split, the dry wall to its brim), by the
  reach and stagnation law that lays its soot (Stage 538's `soot_laid`); they sum to one.
- `set_burner` (`lab_burner.cpp`) sets `heats` to the floor ring at its share and `heats_wet`, `heats_dry` from the
  flame's cell to the wet and dry rings at theirs (`heat_walls`); cut wherever `heats` is (unheat, a lift, the step's
  own check). A vessel's boiling stays on its floor ring (`bubbles::floor_through`); its walls take the flame's heat into
  their profile and pass it to what they hold by their own convection (Stage 591).

- (946.3b; inbox request 654, the inbox on the user's behalf: A, "the general fix") the flame on a crucible's side left
  magnesium_oxide's crucible at 588 °C, never over its step 8's 600 °C: a whole crucible near one temperature, its sides'
  outsides losing to the room's air by convection where the flame's gases stand over them. `flame::covered_by(f, g,
  tops)` gives each band's share of its outside the flame stands over (its reach's area over the band's own, Stage 538's
  law); the burner keeps it (`Item::covers`, derived) and `outside_of(..., covered)` takes the room's convection only
  over the rest, its radiation over all. Since Stage 53 a floor over a burner lost to the room's air under it as if no
  flame stood there; it no longer does. A lidless crucible of 0.25 g of magnesium on a full flame: 611 °C after 20 min
  (588 °C before it; 680 °C with Stage 924 alone, its sides not heated); `magnesium_oxide` strict completes.
- A crucible's temperature over a burner, sought before any limit (a search, 2026-12-23): measured only for platinum
  (USBM Bulletin 22, 1913: a Tirrill burner, 760–890 °C inside a covered crucible) and silica (ISO 501:2003, a shielded
  Teclu or Meker, 800 °C at its base); none for porcelain on a clay triangle, whose emittance (about 0.9 to platinum's
  0.1–0.2) radiates far more. No crucible's limit was set: none measured for what the lab holds.
- (946.4; inbox question 898, the user's A, 22:05) the crucible over a full Bunsen, its lid on, its limit written before
  its run (923d2fb6ea): red heat, its floor 650 °C or more in four minutes, under the 935 °C Meker's heating curves give
  a Bunsen (W. B. Jensen, J. Chem. Educ. 86 (2009) 1362, citing Meker, Bull. Soc. Chim. 33 (1905) 210; Meker's paper is
  wanted, not read). What leveled it at 617 °C, measured: 131 W in (Sibulkin's stagnation law, 1.5 times, over the
  reach, of 950 W released) against radiation off its 44.6 cm² (924's true areas: main's 41.5 left its corner's slope
  out, and its 794 °C came partly from that). The flame stands on the crucible, not round it (its burnt gas 2.92 cm
  across, the base 3.0 cm), so a cylinder in cross-flow (Churchill and Bernstein) does not apply; a crucible nearer the
  mouth is the same in this model (its gas does not cool with height). Two sourced additions, both general:
  - **A flame's glow** (`flame::glow_w_m2_k`, `flame::meets_w_m2_k`, `Flame::absorbs`, `flame::absorbs_per_m`): its burnt
    gas's carbon dioxide and water radiate to what they meet, optically thin across the gas's breadth (4V/A of its
    column), their Planck-mean absorption coefficients the TNF workshop's fits to RADCAL (Grosshandler, NIST TN 1402,
    1993; tnfworkshop.org/radiation), each at its share of the burnt gas; `taken_share` and `taken_by` take it with the
    stagnation point's. At 2135 K its emissivity 0.018: 22 kW/m² on a 500 K wall beside the stagnation point's 106.
    Every vessel over a gas burner. The crucible 667 °C; Laguillo's pot 69.8 % (71.5 measured, within its 12 %).
  - **Porcelain's emittance at a burner's heat, a named proxy** (inbox): no source gave porcelain's; Lienhard v6 Table
    10.1 p. 546 gives Pyrex 0.94 → 0.74 over 260–540 °C and no porcelain row, and a glaze is a silicate glass, so glazed
    porcelain takes Pyrex's fall: 0.92 to 260 °C, 0.72 at 540 °C and beyond (simplification
    `porcelain_emittance_proxy`; Touloukian's TPRC Vol. 8 wanted to replace it). The crucible 719 °C.
- The floor ring's corner (Wall, the inbox): a corner at the floor's one temperature over-reads its loss, but by at most
  0.9 W of the crucible's 131 W (its 2.5 cm² beyond the base disc, its rings at 885 and 831 K against the floor's 890);
  its profile from the disc's edge (591's fin) is owed to its own stage after 924 and 946.

- **The flame's shares at the step's middle** (`Lab::Impl::set_burner`, Watch and Chem): what of the flame the vessel
  takes (`taken_share`, `taken_by`, a barrel's mouth) falls as its wall warms, and was taken at the wall's temperature as
  the step began, so a long step gave a warming wall too much: 946 made converge.4 (an empty flask a minute over the
  burner, guided against 1/120 s) fail on its train at 1.24 resolutions, 0.124 K. The error went with the step's length,
  not the steps' count (the last step's lag was ruled out: two seconds of 1/120 s steps before the reading left it), and
  not with a rate (the flask is empty; rate constants at the step's middle moved nothing). Now the shares are taken
  at the wall's temperature halfway through the step, foretold from the step's own start: its net heat over every link
  as it stands (the flame's at its start's shares) over its capacity, for half the step, between the lower of its start
  and the air and the flame's. Nothing is kept between steps (a saved lab goes on alike); a steady wall is taken as it
  stands (new test: ten minutes over the flame, 407.26 °C, then half a minute guided 407.270 °C, at 1/120 s 407.305).

  | demo's flask a minute over the burner, against 1/120 s | 0.1 s | 0.25 s | guided |
  |---|---|---|---|
  | 924 (main's) | | | 0.71 resolutions |
  | 946 before | 0.37 (0.037 K) | 0.86 | 1.24 (0.124 K, 503 steps) |
  | 946 after | 0.23 (0.023 K) | 0.45 | 0.77 (0.077 K) |

  Stage 497's crucible (its limits 8 and 15 resolutions): heated 2.85 → 2.33, flared 7.84 → 7.75; crucible_lab's two
  0.96 → 0.85 and 1.90 → 1.75. What is left of the guided run's 0.077 K, 0.071 of it 924's and main's own, is Stage
  1178's (claimed).

## What it does now

Water boiled a minute on each valve, then its flame off ten seconds (`test_round_floors.cpp`): the floor's glass at most,
none cracked, none warned.

| glassware | valve 0.15 | 0.5 | 1.0 |
|---|---|---|---|
| round flask, 150 g in 250 mL | 118 °C | 122 °C | 126 °C |
| beaker, 150 g in 250 mL | 138 °C | 148 °C | 158 °C |
| conical flask, 150 g in 250 mL | 127 °C | 135 °C | 142 °C |
| test tube, 12 g in 18 mL | 195 °C, 0.35 | 198 °C, 0.48 | |

## Decided (inbox request 620, the user, 2026-12-23: "Recommendations approved for all four, empty beaker shouldn't crack")

1. **Stage 53's brim** (`test_walls.cpp`): two minutes of a full flame on a beaker of 150 g of water: its floor 146 °C
   (223 before), its water 76 °C, its brim 213 °C (62 before): the flame climbing its side heats its dry wall. Stage 53
   said the brim stands under the water. Its claim is changed only by a measured source for dry glass above a water line
   over a Bunsen: none was found (a search: Andreatta 2006 measured a metal pot's side over a gas flame, some 25–32 % of
   its heat through its side, not a dry glass wall). Held apart as known wrong, its numbers printed.
2. **Stage 538's crucible soot** (`test_soot.cpp`): ten minutes of a blue flame burn 59 % of its soot (57 % before 946)
   but its floor keeps 11 % of its own (none before; 31 % before 946.3b): its side takes part of the flame, its floor
   cooler. Known wrong, its limits unchanged; the burn rate a row of its own.
3. **Stage 714's copper lump** (`test_shock.cpp`): after its 30 s its floor stands at 159 °C (some 265 °C before); the
   water poured beside the hot lump takes its heat in its one cell, so what touches the floor is some 53 °C, and its
   strain stops at 0.93, uncracked. Known wrong at its 30 s, its numbers printed; the one mixed cell a row of its own.
4. **Stage 714's empty beaker**: a dry borosilicate beaker on a full flame does not crack (the user's word): its test
   now says so (three minutes: its floor some 583 °C, its wall 566 °C, uncracked, conserved).

## Known wrong after it

- (the user, inbox question 1020, A) `floors: a test tube's water boiled a minute ...` (`test_round_floors.cpp`) held known
  wrong, its limits unchanged, owed to T-MISHAP-7: since the flame's glow its floor's glass reaches some 214 °C at valve
  0.5 and its strain 0.58, warned past 0.5 (199 °C and 0.475 before the glow; main's tube boils dry at 1130 °C and cracks).
- (the user, inbox question 1031, A) Stage 733's `sound: a heated beaker is heard ...` (`test_sound.cpp`) heats until its
  floor first gives steam bubbles, at most 120 s, its claim unchanged: the flame shared up the beaker's sides, its floor
  glass is 135 °C at 60 s (205 °C before), and its bubbles first leave at some 70 s, its water at 56 °C.
- Stage 714's copper lump (`test_shock.cpp`) is no longer held known wrong: with the glow its floor stands at 173 °C and
  the cold water poured beside the lump cracks it; T-MISHAP-5's one mixed cell stays.
- Rows (`docs/roadmap/ROADMAP.md`): T-MISHAP-4 (the brim's source), T-MISHAP-5 (the one mixed cell under a quench),
  T-MISHAP-6 (soot's burn rate on a cooler floor), T-MISHAP-7 (the flame's power into a narrow vessel: a test tube
  boils some 6 mL of its 12 in a minute on a low flame, some 225 W, high by Watch's reading).
- (the user, 2026-12-23 22:01, inbox request 931) Stage 111's crucible test split in two, its checks unchanged: never lifted (it
  passes, its floor over 700 °C), and `crucible: lifted, its ribbon flares ... (Stage 111)` (`test_crucible_lab.cpp`) held
  known wrong, the flare alone, owed to Chem's Stage 1069 (a metal's ignition): its floor at 719 °C, its ribbon burns at its solid's
  oxidation rate alone and flares 3.4 mg in ten seconds, not 30 (a ribbon that hot lights and burns as vapour); the
  magnesium left after its lid's lift 0.0041 mol, not under 0.0005. Its limits unchanged. magnesium_oxide's three plays
  and controller.4 pass on the merged tip (run 51446847745). Stage 1075 (a controller's identification, Mishap's) mends
  the knife-edge controller.4 sat on with Stage 924 alone.
- T-MISHAP-8 (a crucible over a full flame): some 611 °C, lidless, against about 800 °C for platinum and silica crucibles
  over a Bunsen (no porcelain measurement found); magnesium_oxide's 52 min on the screen accepted until that crucible
  stage (the user, 2026-12-23, inbox request 676).

## Records

(2026-12-24, on main f52a465f5, then main 90f5422d7 merged: Stage 1045's digests only) every record made again on
GitHub's runners (`make verify-record`, run 51540512634). Against main's own records (Watch's comparison), 946's moves
beyond their resolution are its flame's on the walls, listed for the user since its sign-off (request 676; below):
vacuum (the flask's water at step 15, 95.64 to 97.41 g, 176 of its resolution), vapour (97.89 to 99.21 g, 132), quota
(the beaker at step 10, 41.0 to 49.4 C, 84) and alum (the bath's ice at step 19, 22.7 to 9.9 g, 1284); titration 1.16
(its end point's pH 8.669 to 8.681). What its records showed against its own earlier ones besides (titration's 7.04 to
8.68, extraction's and triiodide's) are main's stages since (Stage 1066's clock), within their resolution against main.
The sessions made again on this Mac after Stage 944. The pace records the merges of main had dropped put back
(antacid, magnesium_oxide, quota, yield; Stage 1144 mends the merge).

`make records` (2026-12-23, digests on GitHub's runners, on Stage 924's tip; times and sessions here). Every experiment
completes; no report's answer moved beyond its resolution. Golden records made again with readings beyond their
resolution, listed for the user (`make approvals`): alum, boiling, boiling_point, carbonate, copper_cycle, demo, dumas,
heating_curve, hydrate, magnesium_oxide, mixtures, mountain, precipitate, quota, solubility, vacuum. The sessions demo and
pressure made again (the demo's strain warning, Stage 714's: 51 % at 1765.8 s).

- **magnesium_oxide's time**: its crucible red hot at some 611 °C on a lidless probe, just over its step 8's 600 °C, so
  it comes to it slowly: about 52 min on the screen (15 min with Stage 924 alone).
- **Its cost** (inbox request 675): against Stage 924's records alum's drying (part 3) work_most 1.69, its parts 1–2
  work_all 1.26–1.27; solubility's part 1 work_all 1.36; manometer at 100x all_steps 107 (94), most_steps 43 (39),
  work_all 1.25; vapour at 100x most_steps 47 (38), work_most 1.69: the flame on the walls it reaches and its faces
  covered, a heated vessel takes its heat faster, the guide's steps shorter. The cost stage after this one.

hydrate's and boiling_point's pace (the user, inbox request 696, A), recorded at 946's: hydrate 3434 steps, the most 612
in one sample (main 3058 and 255; the dish's dehydration at 583 °C, its rated reaction's heat held by the guide's hidden
heat, which Stage 178 left unforetold), its work 5.4 G instructions; boiling_point at 100x 191 steps (main 166; the
solution's nitrogen a boil sweeps out, Stage 998's case). Both owed to Mishap's cost stage (`work_why`).

Made again on main with Stages 827 and 998 (2026-12-24): the sessions (pressure: 23 lines beyond their resolution, listed
for the user; demo), alum's pace parts, and solubility's points and parts. Solubility's recorded points (of 12-23 14:51)
were not stood at on this build, so each part played on to the experiment's end and `make pace-parts` called it "dearer"
(part 0 3.33 of its record: the whole); `make records` put the points back (Stage 816's guard: Watch mends it), so they
were made by `make verify-record LOCAL=only ID=solubility`; its parts now 23.6, 20.7 and 23.8 G, as recorded. For whoever
next touches `tools/check_pace.py`: a part that does not reach its point could say so, not "dearer" (Watch).

## The wall cell's cost (the inbox, request 1196)

Speed measured what this stage's extra wall cell costs them: **yield +33 %, quota +22 %**. I am not paying it back here,
and I say so rather than leave it to be found. The cost is one more cell on every vessel, so paying it back means making
a cell's step cheaper for every cell in the lab, which is a kernel change and Speed's own lane, not something to
improvise inside a stage about a floor's geometry. Nothing in these two stages wastes work that I can see: the ring is
stepped like any other, and a run of the catalogue found no other mover. Speed profiles it on main once these land, as
the inbox put it; both stages' pace parts are recorded at this cost, with the figures above beside them.

## What this stage owes, in figures (the inbox, requests 1336 and 1352)

Three costs, all the one cause -- the guided steps shorten where the gradient across a wall is steep, which is what the
stage is for -- and each accepted by the inbox under its pace authority with the fix owed to Speed by name:

| what | this stage | the cap kept until now | where |
| --- | --- | --- | --- |
| `solubility` part 2, work_all | 1.263 of its row (1.312 at 100x) | its own row | step 9 on, the sugar dissolving (q1336) |
| `manometer` at 100x, all_steps | 111 | 81 | step 2, "Gently" (q1352) |
| `manometer` at 100x, most_steps | 45 | 33 | the same |
| `mountain` at 100x, most_steps | 16 | 14 | step 3, "It boils" (q1352) |

The old caps are written beside the new ones in `data/pace.json` (`steps_why`, `work_why`) so that what is owed back
stays readable from the record itself. **Owed to Speed**: the guided steps at 100x in the pressure experiments. The
user expects 100x in every experiment, which is why the inbox took `manometer`'s 1.37 as a debt and not merely a cost.

A note for whoever pays it back, because it cost me an hour: the three step figures had to be written into the row by
hand, as Stage 693 wrote `specific_heat`'s (9110ef6db). No command writes a whole experiment's step caps --
`write_work` updates the work keys only -- and the `owed` mechanism is tested solely inside the work branch, so a step
overage can be neither recorded nor marked known however the inbox answers. Watch has the gap and agrees the cap should
be kept with the accepted figure beside it as a debt; it changes how a limit is applied, so it goes to the inbox before
it is built.

## oxygen_chlorate's crucible, 45 K hotter (the inbox, from the approvals list)

Asked because the approvals list has it and this document did not: `oxygen_chlorate`'s `crucible celsius` reads
**555.3 -> 579.1 C** at step 9 ("Gently, 8 minutes") and **635.6 -> 680.9 C** at steps 10 and 13 ("Strongly, 12
minutes", "Heated again"). 454 resolutions at the larger.

It is right, and it is the stage itself. A flame does not meet a crucible at its floor alone: it wraps the outside of
the walls, and `heat_walls` now joins the burner to the wet and the dry ring (`lab_burner.cpp`) instead of leaving the
flame's heat to reach the body through the floor. A crucible of solid with no liquid in it has its dry ring in the
flame over most of its height, so more of the flame's heat arrives than before and the crucible settles hotter.

The figures say the same: **+24 K gently and +45 K strongly**. The rise scales with the flame, which is what a wall
path predicts and what a changed floor alone would not. 680.9 C under a strong Bunsen is where a crucible belongs (a
blue flame reaches well past 1000 C and a crucible in one glows), so the old 635.6 C was the low reading and this is
the correction, not a drift.

## The step caps (the inbox, after q1352)

Five more experiments are over their step caps, found by Watch counting every short experiment on this tip with Stage
1344's tool. They divide into a fault and a cost.

**A fault, owed to Stage 1348 (Speed)**: `hydrate` and `quota` step at a bound that binds through a whole sample.

| | all / most | at 100x all / most | the caps kept until now |
| --- | --- | --- | --- |
| `hydrate` | 3480 / 664 | 1545 / 664 | 2992 / 250, at 100x 1088 / 247 |
| `quota` | 2925 / 289 | 1672 / 289 | 2223 / 214, at 100x 1133 / 200 |

The fingerprint is that `most_steps` **does not move between 1x and 100x** (664 and 664; 289 and 289) while
`all_steps` nearly halves. A sample whose step count ignores the speed target is one where a constraint binds for its
whole length, not one that is merely dearer. `hydrate`'s is step 7, "Until it is white", the water leaving the
crystals over a flame; `quota`'s behaves alike. Naming the cell that holds the step needs the guide's `changed_`
(`sim.cpp:6016`) visible, which no tool can read today, so Speed owns it as **Stage 1348** and measures on this tip.
Nothing of this stage touches `native/core`: the guide and the pinned rule of Stage 471 are main's exactly.

**The wall ring's general cost**, the same debt as the rest: `magnesium_oxide` all_steps 8473 (cap 6336),
`mixtures` at 100x all_steps 315 (283), `specific_heat` at 100x most_steps 27 (22, which Stage 693 raises to 93 for
its own reason, so whichever lands second keeps the larger and that line can go).

**`quota`'s work as well**: `work_all` **20.11 G** instructions, 1.43 of the 13.90 G it was held to, the worst at step
13 ("The crystals onto the paper"); `work_most` *falls* in the same measurement, 1.846 G to 1.807 G. The ceiling is
written by `make pace-work`, which keeps the row's earlier reason beside the new one -- this is the second rise in the
same stage, the first being the trihydrate re-hydrating on the paper (+22 %, q973), and the second going with the step
fault above rather than standing apart from it. Both are owed to Stage 1348 (Speed) and should fall when it lands.

All of these figures are written into `data/pace.json` by hand with the old caps beside them in `steps_why`, as Stage
693 wrote `specific_heat`'s (9110ef6db), because no command writes a whole experiment's step caps and the `owed`
mechanism is tested only inside the work branch. Stage 1344 (Watch) closes that gap and moves these into `owed` with
the old caps restored; whichever of 1344 and this stage lands second does the moving.

## The rekey ceiling, 9.11 per cent (Screen's, outstanding at the ask)

`test_rekey.cpp:367`, the Le Chatelier case (`data/benches/lab.json` whole, driven by `data/plays/tubes.json` to its
"close" mark), holds that at a change no more than 8 per cent of the pixels read are traced again. This stage reaches
**9.11** (164400 traced of 144432 read). Its own comment records where the number came from: Stage 221's main traced
some 17 per cent, the mechanism brought it to some 4, and 8 was set as the ceiling above that.

It is a true cost of the stage, not an artifact:
- `CHECK(beside == 0)` passes in the same run, so every pixel traced again does pass rows that genuinely changed.
  Nothing is traced spuriously; there are simply more changed rows.
- the one number this stage adds to a ring's view is already quantised (`gridded(covers[k], WALL_GRID_SHARE)`), and
  `outside_read` is declared derived (`state_tables.cpp:664`), so it enters no digest and no key as a raw float.
- the cause is the stage's subject. That tube stands in a bath over a burner, and the flame now reaches its walls: the
  rings' temperatures move where before they followed the bath, and a round bottom's floor ring reaches up to the
  bowl's top (`walls::foot`), so the wall is divided differently. Rows that used to sit still now change.

**The 8 is not moved here.** Limits are written before the numbers are seen, and widening one after seeing 9.11 is
loosening it, whoever does the widening. Screen owns the mechanism and agrees: a wall ring well below a glow changes
nothing that can be seen, so the rekey should mark rows changed only when the temperature changes what is seen, one
key below the visible-emission threshold. Screen has claimed that mend as a stage of its own and asked either to hold
this land until it is in, or to land with the figures named and the mend owned. I have offered a third way -- that the
mend stack on `stage-946`, since it needs these walls to be measurable at all, so one train carries both and main
never sees the red -- and the choice is the inbox's, not mine.
