# TDD 637: the lab's smell rows, and the one procedure that adds a compound's (Stage 637)

T-SMELL-5, its first part (`docs/roadmap/SMELL.md` §8, the second plan; R-SMELL-1, partly). Everything is in
`tools/smell/`, outside every gate; the game reads nothing of it and no digest, record or session moves.

The user (2026-12-20), approving the track's second plan: "I want a solution which will run efficiently and quickly
on a consumer computer (potentially web with wasm) ... The goal here is to make sure smells for the vast majority of
resonable lab cases is visualized"; a list of smells the game "should at least support"; and "There should be a
standard procedure of adding new compounds with smells into this table. If a compound is added to the game and it
does not have a smell row in the table, the process of adding it should be streamlined to be very obvious, even if
it might require research and finding smell info resources which might not exist."

So the game ships **a table of smells, not a model**: a compound's smell is a row, settled by a person from what
sources say, and looked up. This stage makes the first rows and the procedure.

## 1. What changed

| Part | Where | What |
|---|---|---|
| The rows | `tools/smell/lab_smells.json` | 53 compounds, each settled: the user's list (both mirror images of carvone and of limonene), every species of the game that can be in the air, a lab's classics (§3) |
| The procedure | `smell/lab.py`, `make smell-row`, `make smell-table`, `tools/smell/README.md` "A compound's smell" | What every source says of a compound, a draft, three ways to settle it, and a check that refuses what is not settled (§2) |
| A species without a row | `lab.airborne`, `lab.uncovered`, `tests/test_lab.py` | Every gas and vapour of `data/species.json` has a settled row, or `make smell-check` fails with the command to run |
| A threshold's reading | `smell/pubchem.py` (`amounts_ppm`, `READ_637`) | Thousands written with commas, microlitres a litre, and the concentration that irritates read apart from the odour threshold (§4) |
| The record | `bench/smell/rows.json` | The rows' counts, each row's words of experience and nearest rows, the mirror images' distance, how far the sources reach beside them |

## 2. The procedure

Four steps, each a function of `smell/lab.py` (in full, for the one who adds a compound: `tools/smell/README.md`):

1. **A missing row is said.** `uncovered`: the game's species that can be in the air (`data/species.json`, phase
   g) and have no settled row. The test says, a species a line: `<species>: the game's species can be in the air
   and has no settled row: make smell-row ID=<species>`.
2. **`make smell-row ID=`** (`found`, `told`, `draft`, `row_for`): what every source in the cache says, each
   statement with its reference and address; the odour thresholds in air with the amounts read from each;
   Abraham's measured threshold; Keller's measured pleasantness with how strongly the raters smelled it and which
   compound they smelled; the fragrance labels for reference only. Where the cache is silent, where else to look,
   in order (`ELSEWHERE`). The row is written as a **draft**.
3. **The author settles it** as one of three (`DECISIONS`): **described** (words, the statements they rest on, a
   threshold with its source and kind, pleasantness with its basis, whether it irritates, a note for the panel);
   **odourless** (the statement that says so, or what was searched); **relatives** (no public description: what was
   searched, and the rows it is like; its smell is made from theirs when the table is made).
4. **`make smell-table`** (`faults`, `table`): refused, every reason a line, while a row is a draft, lacks a part or
   a species has none. `faults` has a test for each of the 14 ways a described row can be unsettled.

**A row is keyed by the compound, not by its constitution**: mirror images are two rows, each with its stereo marks,
and two described rows of one constitution with the same words are a fault.

How a draft's numbers are made (the author keeps them unless a source says otherwise, and then says which):

| Number | From | Kind |
|---|---|---|
| Threshold | Abraham et al. 2012 where it has the compound | measured |
| | else the mean (in the logarithm) of the amounts in air PubChem's statements give, moved down by the median difference between the two sources where both have a compound: 0.80 in the logarithm over 155 compounds | calibrated |
| | else Stage 593's student, reading the structure, by the fit that never saw the molecule (off by a factor of ten) | estimated |
| Pleasantness | Keller and Vosshall 2016, where the raters plainly smelled it and the compound they smelled is this one, stretched by 1.4 | measured |
| | else the description's own word (pleasant 0.7, foul −0.7) and an estimate from the words' vector, in equal parts; the estimate alone where no word says | estimated |
| Irritant | a word of irritation in a statement | read |
| Irritation threshold | "irritating concentration" in PubChem's threshold statements (Ruth 1986's rows) | measured |

## 3. The rows

53 rows: **43 described, 9 odourless, 1 by its relatives.** 17 of the game's species are covered (all that can be
in the air). By group: the game's 15, the user's foul 9, sharp 6 and sweet 10, a lab's classics 13.

- **The room's own air is odourless by a person's decision**: nitrogen, oxygen, steam and carbon dioxide. Carbon
  dioxide's statements say both "Odorless" and "Faintly pungent odor": left to a rule, a room would smell. The
  second plan's neutral room (N1) rests on these four rows.
- **Thresholds**: 31 measured (Abraham's, or Nagata 2003's where a person read it: chlorine, ozone, nitrogen
  dioxide, trimethylamine, propane, butane, ethyl butyrate, both limonenes; benzaldehyde's from OECD's), 8 calibrated,
  4 estimated (cadaverine, methyl salicylate and both carvones: no threshold in air was found for them).
- **Pleasantness**: 8 measured, 30 by the procedure's estimate, 5 the author's with the reason said (pure methanol
  is not the crude product's "repulsive"; ethanethiol as methanethiol; propane's "foul" is the odorant added to
  fuel gas; hydrogen cyanide as benzaldehyde, which it smells like; (R)-limonene, which Keller's raters hardly
  smelled).
- **12 rows carry an irritation threshold**; 16 a note (the nose tires of hydrogen sulfide; a fifth of people
  cannot smell hydrogen cyanide; butyric acid with ethanol makes ethyl butyrate; each mirror image names the other).
- **Dodecane is by its relatives** (butane, cyclohexane): it has a measured threshold and no public description.
  The first real case for the plan's "a relative's smell, altered".
- **Hydrogen peroxide is settled odourless** for want of a threshold ("Odorless, or having an odor resembling that
  of ozone", Remington's), and says so: to be settled again if one is found.

What the rows are like as smells (`make smell-table`; each described row's words as a sentence vector):

- The user's three groups: 0.76 of their 25 rows have a nearest row of their own group. The others are true to
  the words: acetone's nearest are solvents, formaldehyde's the irritant gases.
- Mirror images: the limonenes are 0.36 apart and the carvones 0.27 (cosine
  distance). They are told apart, and each carvone's nearest rows include the other.
- **The irritant gases share their words**: chlorine, formaldehyde, sulfur dioxide, hydrogen chloride, nitrogen
  dioxide and iodine are each other's nearest rows ("pungent, suffocating, irritating"). The hazard literature
  describes them so. By the user's answer alike smells may look alike; whether these six are told apart is the
  next stage's measure (D2), and a row's words are corrected at the review page.

## 4. What the stage found

- **Measured pleasantness cannot be taken as it is.** Keller's raters hardly smelled many compounds at their two
  dilutions, and their mean then sits at the scale's middle whatever the compound: acetic acid −0.08 at an
  intensity of 11 of 100; limonene −0.38 at 31. Stage 603's marks took these. A measurement now counts from an
  intensity of 40 (`SMELLED`), at the dilution smelled more strongly. An estimate fitted on those 336 molecules
  alone tells a held-out molecule's pleasantness at r 0.63 (0.56 fitted on all 459 by the mean of the two dilutions).
- **A measurement of mirror images is one image's.** Keller's carvone is PubChem's 439570, the spearmint one, and
  its limonene 440917, the orange one; the pipeline joined both on the constitution. A row with stereo marks takes a
  measurement only when the compound rated is its own.
- **The calibration holds on compounds it did not see.** Six thresholds were both calibrated from PubChem's
  statements and read from Nagata's table by hand (none is in Abraham's): propane 1,680 against 1,500 ppm,
  trimethylamine 0.000052 against 0.000032, chlorine 0.036 against 0.049, ozone 0.0024 against 0.0032, nitrogen
  dioxide 0.070 against 0.12: within a factor of 1.7. The sixth, butane, 1.7 against 1,200: PubChem's statements
  hold Ruth 1986's 1.2 to 6.2 ppm, three orders under Nagata and under Amoore and Hautala. A calibrated threshold is
  a draft for a person to read, and here one did.
- **The threshold parser read three things wrongly** (Stage 593's `amounts_ppm`): "2,500 mg/cu m" as 2.5 and
  "36,000" as 36 (14 statements); "16,000 uL/L" not at all; and "Irritating concn = 72 mg/cu m" as an odour
  threshold. Read rightly, 55 of the 452 compounds with a threshold in PubChem move. The kept reading of Stages 593
  to 619 stays as it was (every kept fit was made with it: `threshold_rows()`); the lab rows use the corrected one
  (`READ_637`).
- **How far the sources reach without a person** (`lab.wide`: the other 2,184 compounds PubChem describes, drafted
  and settled by rule; `build/smell/smells_wide.json`, not committed): 677 odourless; 824 described (115 thresholds
  measured, 170 calibrated, 539 estimated); 618 have a statement and no word of experience ("characteristic odor",
  "disagreeable odor", or only a thing: "chloroform-like"); 65 no statement. So a third of what PubChem describes
  would be a row by its relatives, and two thirds of the described rows' thresholds are a structure's reading: what
  a person reads first is the lab's list, which is what this stage did.

## 5. What follows

- **Nagata's table as a source in the cache.** It was read by hand for nine rows (223 compounds, detection
  thresholds by one method, a public document of Japan's Ministry of the Environment); as a fetched source
  `make smell-row` would print it for every compound, and the calibration would be against it.
- **PubChem's "Physical Description"** as a third heading in the cache: the statements that settled hydrogen,
  propane, butane, cadaverine and the carvones' JECFA wording are under it, and were read by hand.
- The next stage (the plan's step 2): the mapping made to tell smells apart, on these rows; how relatives' smells
  differ (dodecane's row waits for it); the icons and the motion.
- `docs/DATA_SOURCES.md` takes each row's sources when the table enters `data/` (the plan's step 4); until then
  `lab_smells.json` holds each statement with its reference.

## 6. Verification

- `make smell-check`: 308 pass. New (`tests/test_lab.py`, `test_pubchem.py`): a settled row has no fault; each of
  14 ways a described row is unsettled is said, and an odourless row's and a relatives row's; a species without a
  row says the command; mirror images with the same words are a fault; pleasantness is measured only where plainly
  smelled; the committed file is settled and covers every airborne species; it holds the user's list by its groups,
  the room's air odourless, the carvones apart; what is found for hydrogen sulfide and what a silent compound's
  draft is; a species asked for by its id; the table's mirror images and groups; thousands, microlitres a litre and
  the concentration that irritates.
- `make smell-table RECORD=1`: the record.
- `SKIP_GODOT=1 make gate`: the game untouched.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The row's form, its faults, the lookup and the draft | done |
| 2 | The 53 rows settled; the gaps researched by hand | done |
| 3 | The table, the reach of the sources, the record | done |
| 4 | Documents (the roadmap rewritten to the second plan), gate, sign-off | signed off by the inbox, on the user's behalf (2026-12-20; inbox request 60) |
