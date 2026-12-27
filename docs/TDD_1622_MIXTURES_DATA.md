# TDD 1622: the named mixtures' data (stage C of the four views)

`docs/roadmap/COMPENDIUM_VIEWS.md` section 3 and stage C (T-COMPEND-C), the design `docs/TDD_1562_COMPENDIUM_VIEWS.md`, on stage A's
conventions (`docs/TDD_1563_COMPENDIUM_SUBSTANCES.md`). A data stage: GAME_SPEC §13.27, §18 CV2. Session Year1; Critic reads the sources before the
ask. Nothing on the screen and nothing in `Memory`: the view is stage D.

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
| `limewater` (solution) | NIST, Certificate of Analysis, SRM 2193b "Calcium Carbonate (used as saturated calcium hydroxide solution)", 23 December 2024 (https://tsapps.nist.gov/srmext/certificates/2193b.pdf), p. 2 | "approximately 1 week is required to obtain a truly saturated solution (0.0203 mol kg-1)" at 25 C; the row's lower end 0.9 of it, 0.01827 (a choice) |

Choices, not sources: the gas shares' relative tolerances (nitrogen 1 %, oxygen 3 %, carbon dioxide 50 %) and the `foreign` share, 1 %; limewater's nine tenths; brine and limewater have no upper end (a solution may be stronger where it is colder
or hotter than 25 C, and the USGS states none); the dry basis (steam not counted: the source's air is dry). **Reading to be confirmed by Critic:**
the USGS states brine in mg/L on one page and in ppm by weight on the other: 35,000 mg/L of a sodium chloride solution is about 0.034 by mass, the by-weight page's 35,000 ppm is 0.035,
2 % apart, the sources' own two statements; the row takes 0.035, and reads "dissolved salts" as sodium chloride, which the Water Science School names as the common one.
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
- **The lab's own air is not the row's.** The two-gas 79/21 air (nitrogen and oxygen alone) does not match `air`: with no carbon dioxide the row, as the source states it, is
  not it, and a row that accepted 25 times the source's carbon dioxide (the first version's absolute tolerance, which the review found) would not be CIPM-2007's. The lab's own air
  as `lab.cpp` makes it with a room's 420 ppm of carbon dioxide (0.79 and 0.21 of what the carbon dioxide leaves) matches, and the test holds it, so a change to the tolerances is caught (the
  numbers are typed into the test, not read from an opened lab: a change to the room itself is not caught here; `test_compendium_substances.cpp` (Stage 1563, lines ~395-413) already opens a lab and holds its air at 79/21 and the 420 ppm it sets, so a change to lab.cpp's shares is caught there; what nothing holds yet is the default ROOM_CO2_PPM (that test sets 420 itself) and that an opened room's air matches the `air` row: stage D's test list in COMPENDIUM_VIEWS.md now names it). Rooms with `co2_ppm` 0 (`ksp.json`, `salts_ph.json`) hold no carbon dioxide, so no `air`: what the player is shown there is stage D's to decide.

## Tests

`native/tests/game/test_mixtures.cpp` (lab_tests; names end "(Stage 1622)"): the rows read, one id space over species and mixtures; dry air's
fractions and the omitted sum to the paper's total within 1e-6; the model makes the brine and limewater; every number a `sources.json` entry says a test holds is pinned
(brine's 0.035, limewater's 0.01827 and its nine tenths of 0.0203, the tolerances and `foreign`); the loader refuses each fault (no source, one component, a component the
table lacks, a species' or repeated id, an unknown kind, a solute not among the components or with no dissolved form, a lower end above the upper, a gas giving one fraction twice
and another none, an ignored gas the table lacks, a source not in `data/references.json`, no tolerance, no `foreign`); the recognizers on contents (salt water is brine, limewater
limewater, the three-gas air at 420 ppm air; no carbon dioxide, 1 % of it or twice it, the lab's 79/21 air, a blend, a wall, a trace, an empty vessel: nothing); CV2 holds and fires on
each corruption. `test_schema.cpp` holds the file to its schema.

## What failed on the way

The first version's gas tolerance was absolute (0.01), so any carbon dioxide from none to 1 % passed (the review, MAJOR1); `total` was stored as 0.999997 against 1 − 2.9e-6
(the first runner check). The review's last round added the cases that `foreign` alone decides (helium at 1.3 % and 0.5 % of the gas; a second salt at 2 % and 0.5 % of the dissolved mass), and a share tolerance of 1 or more is refused (it lets an absent component pass). They were run against a variant with the foreign check always true: see "Proof the tests can fail" below.

## Unproven

The gate passed on the runners; nothing was built or run on this machine (a syntax check of each changed file). The recognizers have met only hand-made contents: the lab's real vessels
(a poured beaker of salt water, the room's air) are stage D's person-paced tests. `data/schema/chem-mixtures-1.json` is written by hand to match what `chem_tool schema` prints (the
gate passed with it; the tool itself was not run). The 1 % `foreign` share and the tolerances are choices.

## Proof the tests can fail

A worktree snapshot of the last round's tests with `mixtures.cpp` changed so that the foreign check is always true (the solution's `dissolved - solutes` test dropped, the gas's
remainder test returning true) and a share's tolerance of 1 or more accepted, run on the runners as `make remote-check LTC='*(Stage 1622)*'` (GitHub Actions run 52061238660,
`run/stage-1622/b814b7ba4`): 2 of 7 cases failed, 5 assertions: helium at 1.3 % of the gas still read as air; a second salt at 2 % of the dissolved mass (and the older 46 % case)
still read as brine; a share tolerance of 1 not refused. The good file passed the same cases (and the schema test) in run 52061739326 (`run/stage-1622/e944b8e16`). The cases that `foreign` alone decides
cannot pass with the check removed.
