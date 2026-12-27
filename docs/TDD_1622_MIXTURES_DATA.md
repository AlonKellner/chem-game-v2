# TDD 1622: the named mixtures' data (stage C of the four views)

`docs/roadmap/COMPENDIUM_VIEWS.md` section 3 and stage C (T-COMPEND-C), the design `docs/TDD_1562_COMPENDIUM_VIEWS.md`, on stage A's
conventions (`docs/TDD_1563_COMPENDIUM_SUBSTANCES.md`). A data stage: GAME_SPEC §13.27, §18 CV2. Session Year1; Critic may check the brine reading later (the air and limewater sources' read is stage D's own science review's, below): the design's condition (3), "Critic reads the mixtures' sources at stage C" (`docs/TDD_1562_COMPENDIUM_VIEWS.md`), was not met by a read: Critic was not reachable (not among the live sessions) when the stage was asked, and the Inbox's rejection of request 1755 (2026-12-27) states the word for the brine reading: "state the brine reading as the stated choice it is (Critic may check it later)". That word covers the brine reading; the owed read of the air and limewater sources is decided by the Inbox (Stage 1633, request 1775 follow-up, 2026-12-27): it is made by stage D's own science review (Fable), on two conditions: (1) stage D's review is asked to check the two sources by name, CIPM-2007 for air and NIST SRM 2193b for limewater, each held to its row in data/mixtures.json, together with the 2.4 % limewater shortfall and the brine reading; (2) stage D's TDD says the owed read was made there, with the review's SHA. If that review finds a fault in either source, it is mended in stage D before any name shows. Nothing on the screen and nothing in `Memory`: the view is stage D.

## What is built

- **`data/mixtures.json`** (`chem-mixtures/1`, embedded at build as `names.json` is: `native/game/mixtures_data.hpp.in`, `native/CMakeLists.txt`;
  its schema in `schema_tables.cpp`, printed to `data/schema/chem-mixtures-1.json`). A row: `id`, `everyday`, `scientific`, `kind`
  (`solution`, `gas`), `components` (`species`, `part`), `proportions`, `source` (the works of `data/references.json`), `rule`.
- **The loader** (`lab::mixtures::read`, `lab/mixtures.hpp`): a row with no source, fewer than two components, a component the table lacks, a
  species' id or a repeated id (CV2), a kind with no recognizer, or proportions its kind cannot read, is refused with its reason; nothing is
  filled in. `all()` is the file against the lab's table (it throws if the build's own is refused).
- **One recognizer for each kind**, never one for a mixture: `recognizes_solution` (the vessel's liquids are the solvent; what is dissolved is the
  row's solutes alone, within the row's `foreign` share or a trace; the named solute's mass fraction or molality in the row's range, either end open) and
  `recognizes_gas` (the gas held, less the row's `ignore`, has each component's mole fraction within that component's own relative `tolerance` of its share of the components'
  total, and the rest at most `foreign`). A trace under 0.05 mg (`TRACE_G`, §13.27) is not held; what a wall holds is not in the vessel. A dissolved
  amount is read as the lab reads it (`mol_of`: a retired formula unit as many as its ions make). `links(row)` gives the components' species ids for the page.
- **CV2** (`check_CV2`, GAME_SPEC §18) with its self-test.

## The rows, with their sources

| Row | Source | Taken |
|---|---|---|
| `air` (gas) | A. Picard, R. S. Davis, M. Gläser, K. Fujii, "Revised formula for the density of moist air (CIPM-2007)", Metrologia 45, 149-155 (2008), doi 10.1088/0026-1394/45/2/004, read from NIST's copy (https://www.nist.gov/sites/default/files/documents/calibrations/CIPM-2007.pdf), Table 1 (p. 3) and p. 2's text | N₂ 0.780 848, O₂ 0.209 390, CO₂ 0.000 40; left out (`omitted`): Ar 0.009 332, Ne 18.2e-6, He 5.2e-6, CH₄ 1.5e-6, Kr 1.1e-6, H₂ 0.5e-6, N₂O 0.3e-6, CO 0.2e-6, Xe 0.1e-6; total 1 − 2.9e-6 (text) |
| `brine` (solution) | USGS, National Brackish Groundwater Assessment, "Sources of Dissolved Solids in Brackish Groundwater" (https://www.usgs.gov/mission-areas/water-resources/science/national-brackish-groundwater-assessment-sources-dissolved, Wayback capture 2025-02-02); USGS Water Science School, "Saline Water and Salinity" (https://www.usgs.gov/water-science-school/science/saline-water-and-salinity, capture 2025-08-01) | brine: "total dissolved-solids concentration greater than 35,000 milligrams per liter"; the second page's ppm are by weight (10,000 ppm is one percent), the ocean about 35,000 ppm: 0.035 by mass, read as sodium chloride |
| `limewater` (solution; "calcium hydroxide solution, near saturation at 25 C") | NIST, Certificate of Analysis, SRM 2193b "Calcium Carbonate (used as saturated calcium hydroxide solution)", 23 December 2024 (https://tsapps.nist.gov/srmext/certificates/2193b.pdf), p. 2 | "approximately 1 week is required to obtain a truly saturated solution (0.0203 mol kg-1)" at 25 C; the row's lower end 0.9 of it, 0.01827 (a choice) |

Choices, not sources: the gas shares' relative tolerances (nitrogen 1 %, oxygen 3 %, carbon dioxide 50 %) and the `foreign` share, 1 %; limewater's nine tenths; brine and limewater have no upper end (a solution may be stronger where it is colder
or hotter than 25 C, and the USGS states none); the dry basis (steam not counted: the source's air is dry). **The brine reading is a stated choice:**
the USGS states brine in mg/L on one page and in ppm by weight on the other: 35,000 mg/L of a sodium chloride solution is about 0.034 by mass (the mg/L page gives about 0.0342), the by-weight page's 35,000 ppm is 0.035,
2 % apart, the sources' own two statements. The row takes 0.035 (the second USGS page, by weight), and reads "dissolved salts" as sodium chloride, which the Water Science School names as the common one. Critic may check the reading later (the Inbox's word, request 1755, 2026-12-27).
Limewater: the row is named "near saturation", not "saturated": it counts from nine tenths of NIST's 0.0203 mol/kg (0.01827) up, so a solution short of saturation is not called saturated. The model's own saturation, 0.01981 mol/kg, is (0.0203 - 0.01981) / 0.0203 = 2.4 % under the certificate's (every place says 2.4 %).
CO₂'s 0.000 40 is the paper's assumed background for laboratory air, not a measurement of the atmosphere.

## Left off

- **Seawater**: the table has its ions (sodium, chloride, magnesium, sulfate, calcium, potassium), but no source's composition was read
  (Millero et al. 2008's reference composition is the one wanted; not to be had). Waiting, not invented.
- **Alloys** (steel, brass, bronze): no material in the kernel (Chem's "K" stage); not faked.
- **Normal saline, dilute acids, vinegar**: every source found gives a percent by volume or by weight over volume; a row needs the recognizer to
  read that (a volume basis), which it does not: waiting for a stage that adds one basis for all.
- **Argon and the trace gases** in air: left out of the components, said in the row's `rule`, and kept in `omitted` so the source's own total is checked. Argon because the table lacks it; helium, hydrogen and methane, which the table has, because each is a part in a million or less of air, which a vessel is not asked to hold.

## Findings

From the runners' output (Stage 1622's own test, `test_mixtures.cpp`, the lines the doctest run printed, quoted so that they can be checked from the tree; the logs
are in the runner cache, not the commit). GitHub Actions run 52054691349 (the check on `ee967bd08`), the same two lines again in run 52055094379, 52058131206 and 52058558784:

```
test_mixtures.cpp:146: MESSAGE: brine at 0.035 by mass (0.6205970633134188 mol/kg): saturation index -2.3402908356908663; at IUPAC-NIST SDS 47's saturation, 6.157 mol/kg: 0.007345225681776054
test_mixtures.cpp:154: MESSAGE: limewater in the model: 0.019809966920999907 mol/kg of calcium, NIST SRM 2193b's certificate 0.0203, the row's lower end 0.01827
```

- **Brine**: at the row's lower end the saturation index is **−2.3402908356908663** (under-saturated: the model keeps it a solution); at IUPAC-NIST SDS 47's saturation,
  6.157 mol/kg, it is **+0.007345225681776054** (the gate asks within 0.05).
- **Limewater**: calcium hydroxide lying in water at 25 C settles to **0.019809966920999907 mol/kg** of calcium, 2.4 % under NIST SRM 2193b's 0.0203 (the test asks within 5 %;
  the row's lower end 0.01827 is below it). Nothing was fitted. (Stage 76's recorded 0.0198 is the same figure; its pH gate against the certified pH within 0.05 is Stage 76's
  record, not run again here.)
- **Air**: the sums are the test's own arithmetic (the fractions and the omitted sum to 0.9999971, the source's 1 − 2.9e-6, within 1e-6), run in the same runs.
- **The lab's own air is not the row's, and it is air.** The two-gas 79/21 air (nitrogen and oxygen alone) does not match `air`: with no carbon dioxide the row, as the source states it, is
  not it, and a row that accepted 25 times the source's carbon dioxide (the first version's absolute tolerance, which the review found) would not be CIPM-2007's. The lab's own air
  as `lab.cpp` makes it with the room's default 420 ppm of carbon dioxide (`ROOM_CO2_PPM`; 0.79 and 0.21 of what the carbon dioxide leaves) matches, and the test now **reads it from an opened lab**
  (`room_air`: `LabView::air_mol` of a lab opened with the default room), so a change to the tolerances, to lab.cpp's shares or to the default room's carbon dioxide is caught here; a room with `co2_ppm` 0 or 4200
  is not air there. Rooms with `co2_ppm` 0 (`ksp.json`, `salts_ph.json`) hold no carbon dioxide, so no `air`: what the player is shown there is stage D's to decide.
  Owed to stage D, written in its test list (`docs/roadmap/COMPENDIUM_VIEWS.md`), not mended here: a lab-opening case passing a real poured vessel (and the room's air) to `recognizes`;
  the mostly-steam gas (is a gas that is mostly water vapour air? the dry basis ignores steam, so a vessel of steam and a trace of air would read as air); two salts sharing an ion
  (sodium chloride and potassium chloride) before any multi-solute row.

## Tests

`native/tests/game/test_mixtures.cpp` (lab_tests; names end "(Stage 1622)"): the rows read, one id space over species and mixtures; dry air's
fractions and the omitted sum to the paper's total within 1e-6; the model makes the brine and limewater; every number a `sources.json` entry says a test holds is pinned
(brine's 0.035, limewater's 0.01827 and its nine tenths of 0.0203, the tolerances and `foreign`); the loader refuses each fault (no source, one component, a component the
table lacks, a species' or repeated id, an unknown kind, a solute not among the components or with no dissolved form, a lower end above the upper, a gas giving one fraction twice
and another none, an ignored gas the table lacks, a source not in `data/references.json`, no tolerance, no `foreign`, a gas row with no `total` or one its fractions and omitted do not add to (within 1e-6), an omitted constituent twice or with no share, a solution naming one substance twice or a `gas` part); the recognizers on contents (salt water is brine, limewater
limewater, the three-gas air at 420 ppm air and the opened lab's own room air (read, not typed); no carbon dioxide, 1 % of it or twice it, the lab's 79/21 air, a blend, a wall, an empty vessel: nothing; a trace: the row's own three-gas air under 0.05 mg in all, and a salt under 0.05 mg in a droplet above 3.5 % by mass, are nothing while 100 times the first and a 60 microgram droplet are air and brine); CV2 holds and fires on
each corruption. `test_schema.cpp` holds the file to its schema.

## What failed on the way

The first version's gas tolerance was absolute (0.01), so any carbon dioxide from none to 1 % passed (the review, MAJOR1); `total` was stored as 0.999997 against 1 − 2.9e-6
(the first runner check). The review's last round added the cases that `foreign` alone decides (helium at 1.3 % and 0.5 % of the gas; a second salt at 2 % and 0.5 % of the dissolved mass), and a share tolerance of 1 or more is refused (it lets an absent component pass). They were run against a variant with the foreign check always true: see "Proof the tests can fail" below.

## Unproven

The gate passed on the runners; nothing was built or run on this machine (a syntax check of each changed file). The recognizers have met hand-made contents and the room's air read from an opened lab (`room_air`); no real poured vessel (ions with dissolved carbon dioxide, steam, wall rows, a bench's `sodium_chloride_aq`) has met them.
That is owed by decision, not forgotten: the Inbox's rejection of request 1755 (2026-12-27) says "Owed to stage D, written in its test list, not mended here: a lab-opening case passing a real poured vessel and the room's air to recognizes; the mostly-steam gas question; and two salts sharing an ion before any multi-solute row", and `docs/roadmap/COMPENDIUM_VIEWS.md`'s stage D list holds all of it. No shipped row is wrong by either of the last two (a flask of steam with over 0.05 mg of residual air would read as `air`; two salts sharing an ion would be counted twice), but both must be settled before stage D shows a name. `data/schema/chem-mixtures-1.json` is written by hand to match what `chem_tool schema` prints (the
gate passed with it; the tool itself was not run). The 1 % `foreign` share and the tolerances are choices.

## Proof the tests can fail

A worktree snapshot of the last round's tests with `mixtures.cpp` changed so that the foreign check is always true (the solution's `dissolved - solutes` test dropped, the gas's
remainder test returning true) and a share's tolerance of 1 or more accepted, run on the runners as `make remote-check LTC='*(Stage 1622)*'` (GitHub Actions run 52061238660,
`run/stage-1622/b814b7ba4`): 2 of 7 cases failed, 5 assertions: helium at 1.3 % of the gas still read as air; a second salt at 2 % of the dissolved mass (and the older 46 % case)
still read as brine; a share tolerance of 1 not refused. The good file passed the same cases (and the schema test) in run 52061739326 (`run/stage-1622/e944b8e16`). The cases that `foreign` alone decides
cannot pass with the check removed.

### What fails with the trace check removed (Stage 1622, the Inbox's honesty mend)

The review found the old trace case empty with or without `TRACE_G` (it had no carbon dioxide), and the solution's `named_g < TRACE_G` decided no case. The two cases added
(the three-gas air at 1.5 micromol, 43 microgram in all; 40 microgram of salt in a milligram of water, 3.8 %) were run on a worktree snapshot with both checks removed (the gas's
total-mass gate, the solution's `named_g < TRACE_G`): GitHub Actions run 52077800950 (`run/stage-1622/454df2c73`): of 7 cases, 6 passed and 1 failed, 2 assertions: exactly `names(droplet(1.0e-3, 4.0e-5)).empty()` (the sub-trace salt in a droplet at 3.8 %, read as brine) and
`names(three(1.5e-6)).empty()` (the three-gas air under 0.05 mg in all, read as air); the opened lab's air, the loader's new refusals and every other case passed there. (The first try, run 52076832717, never ran a test: the variant left `total_g` set but unused, which the
build refuses; it is the variant's fault, not the tree's.)
