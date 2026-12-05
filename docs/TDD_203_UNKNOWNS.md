# TDD 203: A report's answer from the notebook, the unknowns' sweep and the lints (Stage 203)

The roadmap's T-ED-2, its third part, second of three stages (`docs/roadmap/EDITOR.md` §2.4 steps 2 and 4; R-ED-5).
**Bit:** every digest and record as it was. The tutorial format gains an optional key (`answer`); its printed schema
moves with it (the user's choice of the answer's form).

## 1. What was there

- `chem_tool verify` (Stage 199) played each experiment strict, at a person's pace and free, at the seed its bench
  gives. An experiment whose bench draws an unknown (a range `[lo, hi]` of a content's amount, Stage 54; a `one_of`
  list, Stage 85) was played at one draw only.
- A report's `truth` is an expression over the lab's quantities as they are (the truth, not what instruments read).
  Nothing checked that a student who followed the tutorial *could* reach it from what the notebook holds. The tests
  did it by hand for a few experiments (combustion's from the notebook, qualitative's twelve salts).
- EDITOR §2.4's lints were not written.

## 2. The user's choices (2026-12-05)

| Question | Choice |
|---|---|
| The reference answer's form | **An `answer` over the notebook:** an optional expression per numeric report item, over what was recorded (`first(scale.reads_g) - last(scale.reads_g)`); verify requires the truth within tolerance of it |
| Which experiments get one now | **Those with unknowns:** the 14 whose benches draw a range or a `one_of`; the rest later |
| The sweep's points | **One unknown at a time:** each range at its low end, middle and high end, each `one_of` entry, the others at their middle or first entry |
| The hidden-quantity lint | **Deferred, with a definition:** "hidden" wants a model of what neither an instrument nor the optical view shows (TDD's Open) |

## 3. Design

- **The notebook in an expression** (`lab/notebook.hpp`'s `evaluate`). A function of a quantity `item.what[.measure]`
  reads the notebook's entries of it (by instruments, what the instrument read), oldest first:
  - `first(q)`, `last(q)`, `entry(q, k)` (the k-th, from 1), `least(q)`, `most(q)`, `count(q)`;
  - a curve, as the notebook's plot pairs it (Stage 55): each `y` entry with the `x` recorded at its moment, or else
    the last `x` before it (the reference student reads the curve the screen draws), in `x`'s order:
    - `endpoint(x, y)`: the middle of the two neighbouring points with the steepest change of `y` over `x` (a
      titration's end point); `endpoint(x, y, lo, hi)`: only points with `x` in `[lo, hi]` (a first end point);
    - `x_at_least(x, y)`, `x_at_most(x, y)`: where the curve is lowest or highest (a conductometric end point);
    - `at(y, x, x0)`: the curve read at `x0`, straight between its neighbouring points (a half-equivalence pH).
  - A truth may read the notebook too.

  "None recorded" is not an error of the expression at a tutorial's opening, as a quantity with no value yet is not.
- **`answer`** (the tutorial's report item, beside `truth`): what a student works out from the notebook. Opened as
  `truth` is: its names must be on the bench.
- **Verify, at the end of a strict run** (the person's and the free runs record as the strict does):
  - each numeric item with an `answer`: the truth within tolerance of the answer, or the run fails, naming both;
  - each `single` choice item: exactly one choice holds (a student can answer it).
- **The lints** (`Verified::warnings`; an error fails the experiment):
  - *error:* a vessel that holds something on a bench read by instruments has a `label` (the readout shows the label,
    not what it holds);
  - *error:* every item a gesture names (`item:ID`, `light:ID`...) is on the bench or made by a step before it;
  - *warning:* a tolerance tighter than the readings support. Each entry the answer reads is nudged by half its
    instrument's resolution (`stated`), the answer's change summed; a tolerance under that sum is warned.
- **The sweep** (`VerifyOptions::unknowns`, `chem_tool verify --unknowns`). An experiment's unknowns are found in its
  bench: each content's amount given as `[lo, hi]` (in an item's `contents`, `layers` or `sides`), each item's
  `one_of`. For each point the bench is written with every unknown pinned (a range to one number, a `one_of` to its
  `contents`) and played strict, its end checked as above. A run is named by its point
  (`acid.sulfuric_acid_aq at its low end`).
- **The answers written** for 12 of the 14 experiments with unknowns: those whose tutorial records what the answer
  needs (flames records nothing, its numbers the table's lines; qualitative asks only choices).

## 4. Tests

- `lab_tests.notebook_answer`: each function on a made-up notebook; a curve's end point; `at` between points; names
  refused at opening; none recorded.
- `lab_tests.verify`: the self-test grows: an answer off the truth fails; a `single` choice with two holding fails;
  an unlabelled vessel by instruments fails; a gesture at an item not on the bench fails statically; a tolerance
  tighter than the readings warns. A sweep of one experiment (its points listed, each played).
- ctest `chem_tool_verify`: unchanged (the sweep is long: run by hand, its result in §5).

## 5. What the sweep found

The sweep over the catalogue (`chem_tool verify --unknowns`, under `tools/qos.sh utility`) found 14 experiments with
unknowns, 64 points. At first, besides the answers still being written:

- **The titrations' answers** were 1.5 to 4.8 mL off: the burette is filled past its zero line, so its readings start
  away from zero. The answers subtract its first reading, as the tests do.
- **qualitative, "its anion", for 11 of its 12 salts:** two choices held. Its carbonate's truth was carbonate and
  hydrogen carbonate above zero, and the room's carbon dioxide puts a trace of hydrogen carbonate in any water: a
  player who picked chloride for sodium chloride alone was told "not quite". The tests played only the seed's salt,
  sodium carbonate. Each choice now holds above a tenth of the salt's 3 mmol (`- 0.0003`). The screen's check changes
  (rightly) for 11 salts; no digest moves.
- **carbonate_curve's first end point**, read as the curve's steepest single interval within a window of the second
  end point, was 0.4 to 1.0 mL early at the middle and the high end (its step is gentle; the test reads it with a
  0.6 mL slope window within pH 6.5 to 10, at the seed's draw only). Its answer is half the second end point, the
  report's own reasoning; whether a student can read the first step within 0.4 mL at every draw is Open.
- **The tolerance warning:** carbonate_curve's first end point, 0.4 mL, against its readings' 0.47 to 1.39 mL, while
  it was read from the curve; none since.

- **standardise, free:** the answer was 2 % low (its tolerance 1 %). The clock was left at 60x from dissolving the KHP;
  a strict screen holds the clock as a step passes, a free one does not, and a third of a second's frame at 60x ran
  0.4 mL past the end point, as it would for a player. Step 12 ("Then drop by drop") now has the player click 10x.
- **specific_heat** also draws an unknown (a metal, `one_of`): its two numbers have answers too (the cup's constant
  from the first part, then the lump's heat).

After the fixes, every point of every experiment passes, and the 12 answered experiments pass in their three modes.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 203.0 | This TDD, GAME_SPEC §13.7 | Done |
| 203.1 | The notebook's functions in `evaluate`; `answer` in the tutorial and its schema | Done |
| 203.2 | Verify: answers and choices checked at the end; the lints | Done |
| 203.3 | The sweep: unknowns found, benches pinned, played strict; `--unknowns` | Done |
| 203.4 | The 12 experiments' answers; the sweep run, what it found fixed or brought to the user | Done (§5) |
| 203.5 | Docs, gate, pre-land, sign-off | Gate and pre-land done; sign-off asked |

## Open

- **The hidden-quantity lint** (EDITOR §2.4): 81 checks in 22 experiments read by instruments wait on a species'
  amount, mostly what the screen shows (crystals in a dish). "Hidden" wants a model of what neither an instrument nor
  the optical view shows; a stage of its own.
- **Answers for the other reports** (the user's choice: those with unknowns first).
- **carbonate_curve's first step read from the curve:** an `endpoint` over a pH window with a slope window (as its
  test reads it) would show whether 0.4 mL is fair to a student at every draw.
- **Stage 204:** the golden record.
