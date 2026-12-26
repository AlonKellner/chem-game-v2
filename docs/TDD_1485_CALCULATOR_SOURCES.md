# TDD 1485: the calculators' inputs' sources: typed, readings taken, shown words; the ±; CA2

GAME_SPEC §13.34 ("Sources", "Uncertainty"), §18 CA2. Stage B of the calculators the player builds
(`docs/roadmap/CALCULATORS.md`, row B; the user's q1479, points 4 and 5, approved 2026-12-25), on stage A
(`docs/TDD_1432_CALCULATORS_FORM.md`, `lab/calculators.hpp`). Engine-free and pure, as A is: the screen (stage C, with
Screen) fills what the screen has shown (`Seen`) from the lab's view and keeps the picks with its work. The invariant is
named CA2 (CL1, CL2, CL3 are Stage 1444's; CA1 is stage A's).

State on 2026-12-26: built. Phases 1 to 5 run green (`calculator sources*`, 10 test cases); phase 6 is built as far as the lab
is engine-free: CA2 refuses a `contents_g` entry finer than its line (0.01 g), and the Limits guard is tested on a
bench that hides volume and mass (`heavier_for_size`; puzzle 53's own bench is stage E's, not yet data). Left to
stage C (Screen): the notebook's "+" on a details line recording `contents_g` (ui), `Seen` filled from a `LabView`.

| Phase | What | Test |
|---|---|---|
| 1 | `written`: a number as written, the place of its last digit, the unit after it; `typed` | `test_calculator_sources.cpp` (lab_tests) |
| 2 | `Pick`, `Filled`, their JSON (`read_filled`, `write_filled`); `taken`: a pick as its input's value, units converted | `test_calculator_sources.cpp` |
| 3 | `Seen`, `offers`, `secret_word`: the notebook's entries, the given labels', the met pages' and the texts' numbers; a secret vessel's kept quantities never | `test_calculator_sources.cpp` |
| 4 | `evaluate_uncertain`, `with_error`: the ± | `test_calculator_sources.cpp` |
| 5 | CA2 and its self-test | `test_calculator_sources.cpp` |
| 6 | (if the screen's stage needs it here) `Seen` from a `LabView`; a details line taken into the notebook (below) | lab_tests |

## The design decisions

**One road for what changes: the notebook.** Point 4(b) says a reading is kept until the player picks a new one, and
point 4(c) lets a secret vessel give what its details show (its weight "N g in it", its temperature). Both change with
time. A pick of a live line could only be checked at the moment it was made; a notebook entry can be checked whenever,
since the notebook keeps what it recorded and when. So every number that changes with time comes in through the
notebook: a reading is picked from the notebook's entries, and a details line is first taken into the notebook (its "+",
as the notebook's "+ pH" is, `ui_notebook.cpp`), then picked. The shown sources are then only words that do not change:
a given label, a met substance's page, the puzzle's text. Every pick can then be held to what was shown at any moment,
without a history (CA2 needs no history either).

- The weight line "N g in it" (`ui_readout.cpp`, Stage 1402/1424) is no notebook quantity today. Phase 6, if the screen's
  stage wants it here: a vessel quantity `contents_g` (its contents' weight, solids and liquids, as the line tells it,
  to 0.01 g), whose `Stated` is "its details" with resolution 0.01 g and no error, recorded only where the line is told
  (a secret vessel not keeping `mass`, or any vessel off a secret bench). Its secret word is `mass`. A temperature is
  already a quantity (`celsius`, `reading_c`).

**Any kind fills any input.** Stage A's `source` (`typed`, `reading`, `shown`) is the picker a row opens with, not a
fence: a typed number is always the player's own (they read it somewhere, and its ± is its last digit), and a puzzle that
wants the reading itself can ask for it later (`"source": "reading only"`, left out: a question below).

**A pick keeps what it took.** A pick holds the value, its unit and its error as taken. A newer notebook entry, a page
read again, a label re-written: none moves it until the player picks again. A notebook calculator is never live (point 8
is stage F's).

**A shown label is a given one.** Of the label types (`lab/label_types.hpp`) only `given` labels are offered: they are
the author's statements ("0.10 M HCl"). A mystery label is a guess to check, never a fact; a marker is a letter; the
player's own label is their own typing (type it). A goal's label is not declared.

**A page's fact is a met substance's, sourced.** `Seen.pages` holds the pages of the substances the player has met
(the compendium's met set), each with its sourced facts alone (`page::substance_page` leaves off any whose source is
not had; PG1). A fact left off is never offered. The fact's value is read from its words as the page shows them
("100.086 g/mol", "1.1 × 10^−10"), so its digits are the page's.

**The puzzle's text is what has been shown.** `Seen.texts` holds each piece of the puzzle's words the screen has shown,
with where it stands: its summary, its tutorial's pages read, its hints taken ("hint 1"). A hint not yet taken is not
there.

## The data form

A calculator's picks are the player's work on a bench: saved with the screen's work (chem-screen/1), not digested,
since nothing the simulation runs reads them (stage C stores them). One JSON form:

```json
{"calculator": "Chalk in vinegar", "picks": [
  {"input": "chalk dissolved per 1 mL of vinegar", "typed": "0.0124", "unit": "g/mL"},
  {"input": "vinegar volume", "reading": {"label": "vinegar volume", "ticks": 2000}, "value": 24.8, "unit": "mL", "error": 0.25},
  {"input": "acid concentration", "label": {"item": "jug_acid", "type": "given", "nth": 0}, "value": 0.10, "unit": "M", "error": 0.005},
  {"input": "molar mass", "page": {"species": "calcium_carbonate", "fact": "molar_mass"}, "value": 100.086, "unit": "g/mol", "error": 0.0005},
  {"input": "chalk", "text": {"where": "summary", "nth": 1}, "value": 2.5, "unit": "g", "error": 0.05}
]}
```

Exactly one kind key a pick (`typed`, `reading`, `label`, `page`, `text`). `value`, `unit`, `error` are what was taken,
in the unit it was shown in (a typed pick's come from its text and its chosen unit, and are not written). Read strictly,
as stage A's form: an unknown key, a missing one, two kinds, naming where (`picks[0]: "colour" is not a key of a pick`).

**A reading is named by its label and its moment** (`ticks`): the notebook's entries have no ids, and a label with a
moment is what the player sees ("vinegar volume, 0:33"). Two entries of one label at one moment are one reading.

## Written numbers

`written(text, nth)`: the `nth` number in the words (digits with an optional point, an optional sign, `×10^n` or
`× 10^n` after it, the minus as `-` or U+2212), its value, the place of its last digit (`14.20`: 0.01; `25`: 1;
`1.1 × 10^−10`: 1e-11), and the unit after it: the longest run of up to four words after the number that `parse_unit`
reads ("0.10 M HCl": `M`; "4.18 J/(g °C) at 25 °C": `J/(g °C)`; "3 cups": none, a plain number). A word that is a
number's own (`Three`) is no number: digits only.

## The ± (point 5)

Each input's error, its stated error as a half-width (the band its value lies in):

- **a reading**: its instrument's stated error and half its resolution, `a + r/2` (`notebook.hpp`'s `Stated`: "a
  reading lies within a + r / 2 of what its instrument follows"; the band I1 holds a reading to). An entry no instrument
  reads (a truth, on a bench that does not read by instruments) states none: ± 0.
- **a written number** (typed, a label's, a page's, a text's): half its last digit (`25.0`: 0.05). The same rule as a
  resolution: a number written to r lies within r/2.
- the constants (R, F, N_A: exact by the SI's definition) and `M(formula)`: 0 (the atomic weights' own spread is left
  out: below).

A result's error, first order, inputs independent unless they picked the same source:

```
δR = sqrt( Σ_s ( Σ_{i ∈ s} ∂R/∂x_i · δx_s )² )
```

where s runs over the distinct sources (a typed pick is its own; two inputs naming one notebook entry, one label's one
number, one page fact or one text's number are one source, moved together). The partials are taken numerically through
the same evaluation as the value (each source's inputs moved by ±h, h = δx · 1e-3, central difference; one-sided where
a side leaves the formula's domain), so a result over a result above it carries its ± through, and units, °C points and
conversions are the evaluation's own: a temperature's error is a difference (no 273.15 in it). A refused result has no ±.

**Sensible figures** (`with_error`): the ± to one significant figure, two where its first figure is 1 (0.0148 → 0.015);
the value rounded to the ±'s last place; "2.47 ± 0.03 g". Where 1e-3 ≤ |value| < 1e4 it is written plain, else with
the value's own power of ten: "(1.23 ± 0.05) × 10^−4 mol/L". A minus is U+2212, as `page::figures` writes it. A result
with no ± (every input exact) shows three significant figures, as `page::figures`. Rounding is half away from zero on
the decimal digits as printed (the tests avoid ties).

## CA2: no input reads what the screen has not shown

`check_CA2(calc, filled, seen)`, "" where it holds, else a message starting "CA2" naming the input, the pick and why:

- every pick names an input of the calculator (each at most once);
- **typed**: its value and error are its own text's (`written`), in its unit;
- **reading**: an entry of `seen.notebook` with its label and moment, whose value and unit the pick holds as recorded
  (relative 1e-12: never the truth behind it) and whose stated error it holds (`a + r/2`, not narrower); or, where the
  notebook is full (`notebook_most`) and the pick is older than its oldest entry, one it has since let go, kept as
  taken. Its quantity is none its vessel keeps: `secret_word(entry)` on the vessel it read (`of` where set, else its
  item) is not kept by `seen.limits.hides(...)`, unless the bench is solved;
- **label**: the vessel wears a declared label of that type, of an offered type (given), and its words' `nth` number
  is the pick's value and unit, its error half its last digit;
- **page**: the species is a met one (`seen.pages`), its page has the fact (sourced: left-off facts are not there), and
  the fact's words' number is the pick's;
- **text**: a text shown at that place holds an `nth` number, the pick's.

`secret_word`: a species' own quantity (`what` a species id: any word not a vessel's), `absorbance` and `lightness` (its
spectrum) → `contents`; `reads_g` (and phase 6's `contents_g`) → `mass`; `liquid_ml`,
`condensed_ml`, `cloud_ml`, `boundary_ml`, `scale_ml`, `rests_ml` → `volume`; `ph`; `kpa` → `pressure`; `us_cm` →
`conductivity`; a temperature (`celsius`, `reading_c`) and a part's own or a setting (`tap`, `valve`, `volts`, `amps`, `nm`, `scan_mm`, ...) → none.

The self-test (`CA2 holds every input ... fires on one corrupted`) fires it on: a reading's truth in place of its
reading; an error narrower than its instrument states; an entry the notebook never had; a typed value not its text's; a
secret vessel's contents (an entry the notebook should never have taken, held anyway); a label the vessel does not
wear, a mystery label's guess, a number its words do not hold, a value not the label's number; a substance not met, a
fact its page left off; a hint not yet shown; a pick for an input the calculator has not. It holds on a full notebook's
let-go entry, a secret vessel's weight, and a solved bench's contents.

`offers` never offers what CA2 would refuse (each offer of the test bench is held by CA2: phase 5 checks every offer).

## Tests (lab_tests, `test_calculator_sources.cpp`; written first, failing against the stubs in `calculator_sources.cpp`)

- `calculator sources: a number as written, the place of its last digit and the unit after it (Stage 1485)`
- `calculator sources: a typed number's error is half its last digit, its unit any that converts (Stage 1485)`
- `calculator sources: a reading is the notebook's entry as recorded, its error its instrument's, kept until picked again (Stage 1485)`
- `calculator sources: shown words offer their numbers: a given label's, a met page's sourced fact, the puzzle's text (Stage 1485)`
- `calculator sources: a secret vessel offers what its details tell, never what it keeps (Stage 1485)`
- `calculator sources: a result carries the ± of its inputs' errors, first order, the same source moved together (Stage 1485)`
- `calculator sources: a value and its ± in sensible figures (Stage 1485)`
- `calculator sources: a calculator's picks are kept in one JSON form, strictly (Stage 1485)`
- `calculator sources: CA2 holds every input to what the screen has shown, and fires on one corrupted (Stage 1485)`

- `calculator sources: no pick offers what the bench's limits hide, and a details line's weight is no more than its line (Stage 1485)`

## Records

None expected: nothing a bench, a play, a session or a picture runs reads `lab::calcs` (the screen does not use it
until stage C), and the picks are not digested. Phase 6's `contents_g`, if built here, is a new notebook quantity no
existing bench, play or session records; a check that a session's notebook moves nothing goes with it.

## Left out

- `M(formula)`'s and the page facts' own spread (the atomic weights' intervals): a written page fact carries its last
  digit; `M(...)` is exact.
- Correlations other than one source picked twice (two readings by the same balance share its linearity offset; first
  year treats them as independent).
- The screen: the pickers, a row's "from" tip, where the picks are saved (stage C, Screen's mock-up first).
- `"source": "reading only"` (a puzzle that tests the reading itself): below.

## Questions (for the inbox: the user's or Screen's)

1. A typed value's error: half its last digit (recommended: the same rule as a resolution, "25.0" ± 0.05), or one
   unit of it ("25.0" ± 0.1, the school rule of thumb)?
2. On a bench that does not read by instruments the notebook's entries are truths. A pick of one carries no ± (it is
   what the screen showed). Keep (recommended), or have every calculator input on such a bench read by its instrument?
3. May any kind fill any input (recommended: a typed number is always the player's own), or should a given
   calculator's `"source"` fence its input (a puzzle testing the reading)?
4. (Screen) A details line taken into the notebook by its "+" before it is picked (phase 6), or a details line offered
   in the picker directly (a pick that must then be checked at its moment)?

## Screen's answer on question 4 (2026-12-25)

Screen chose (a), the notebook road. A secret vessel's details line is taken into the notebook with "+" first: one road, with the reading kept as it was taken, as a person's notebook does. The picker then lists only notebook quantities, so its tree and its keyboard path are one list.

Phase 6 adds the notebook quantity `contents_g`. "+" on a secret vessel's line takes only what that line shows (Limits): the weight as the line rounds and words it, never more than the screen told. That rule gets a test, and a case in CA2's self-test (a `contents_g` more precise than its line).

## Puzzle's answers on questions 1–3 (2026-12-25)

All three stand inside q1479 and go in the ask's LOOK; none goes to the Inbox first.

1. A typed number is ± half its last digit, the usual convention.
2. On a bench that doesn't read by instruments, a pick takes the true value with no ±. **The guard, with a test:** a pick never offers a value the bench's Limits hide (`Limits::hides`), so on a secret puzzle bench the notebook's truth leaks no hidden volume, contents or pH through a picker. The test runs on puzzle 53's bench, where the volume is hidden, and the picker must not hand it over. CA2's self-test gains the same case.
3. A given calculator's `source` stays a default picker and does not restrict the input. No puzzle needs that today. **Not built:** a restricting source, which waits for a puzzle that tests reading one instrument.
