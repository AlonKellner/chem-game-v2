# TDD 230: The inspector's unknowns: ranges, alternatives, the seed, as a student (Stage 230)

The roadmap's T-ED-4, its next part (`docs/roadmap/EDITOR.md` §2.2: "ranges `[lo, hi]`, `one_of`, ... `readings` and
the seed. A 'roll another seed' button shows what a student would get"; R-ED-1, R-ED-7); GAME_SPEC §13.11 "The
unknowns"; D14 extended. After Stage 227 (`docs/TDD_227_INSPECTOR.md`).

**Bit:** no lab behaviour moves; every digest, session record and golden record as it was. The rolls move into named
functions the lab and the screen share, the same arithmetic.

## 1. What was there (the survey, 2026-12-06)

- **A range** is `[lo, hi]` on a species' `g` or `mol`; `Lab::open` rolls it as `lo + (hi - lo) * (1 + share(seed,
  "<item>:<species>")) / 2` (`amount_of`, `lab_impl.hpp:517`).
- **Alternatives** are an item's `one_of`, a list of contents; the one held is `min(n - 1, floor(n * (1 + share(seed,
  "<item>:one_of")) / 2))` (`lab.cpp:553`). `contents` and `one_of` together are refused.
- **The seed** is the bench's `seed` (an unsigned integer); a file's `limits.seed` of `per_student` or `per_group`
  (Stages 214, 229) replaces it with the student's or the group's when one is set (`bench_as`).
- **Readings** are the bench's `readings` ("truth" or "instruments"); the file's `limits` (§13.10) hold `readings`,
  `sensing`, `report_truth` ("after_check" or "never"), `speed_most`, `debug`, `card_values`, `instruments`,
  `supplies`, `seed`, `course`, `assignment`, `student`, `group`.
- **Stage 227's inspector** shows a range as "lo to hi" and an item of `one_of` as not edited; with nothing chosen
  the readout is play's.

## 2. The user's choices (2026-12-06)

| Question | Choice |
|---|---|
| Ranges | A "range" toggle on a species row: low (the amount) and high (1.5 times it), each typed or nudged; back: the middle |
| Alternatives | Tabs A, B, C: "alternatives" makes the contents A, "+ alternative" copies the shown, each tab its "x", one left is contents |
| The seed's roll | "Roll" and the rolled values beside the unknowns, and an "as a student" view: the file's limits applied, without leaving |
| The bench's values | Shown with nothing chosen: the seed (typed or rolled), readings, the limits as toggles |

## 3. Design

### 3.1 The rolls, named (`lab/unknowns.hpp`)

- `rolled(value, seed, key)`: a value or a `[lo, hi]` as `Lab::open` rolls it (`amount_of` becomes it).
- `rolled_pick(n, seed, item)`: which of `n` alternatives an item holds (`lab.cpp`'s pick becomes it).
- `next_seed(seed)`: "roll another seed": the next of a fixed sequence (a SplitMix64 step, to 31 bits), so a play
  and a test roll the same seeds.

### 3.2 The item's unknowns (`ui_inspector.cpp`)

- **A species row** gains a "range" button (`inspect:range:S`). A range's row shows two fields with their nudges
  (`inspect:amount:S:lo`, `inspect:amount:S:hi`, `inspect:nudge:S:lo:K`, `inspect:nudge:S:hi:K`), its unit (both
  turned), its "x", and under them "rolled: V" (the lab's seed's). A low above its high is refused ("its low is above
  its high"), as an amount of 0 is.
- **Alternatives:** "alternatives" (`inspect:alternatives`, an item whose matter is `contents`) makes `one_of: [its
  contents]`. Then tabs (`inspect:alt:K`, K from 0) choose the one the rows edit (`Inspect::alt`); each tab's "x"
  (`inspect:alt:remove:K`); "+ alternative" (`inspect:alt:add`) copies the shown one as the next. One left, it is the
  contents again. The rolled one's tab reads "(rolled)". Every row, range and add works on the shown alternative.
- `layers` and `sides` stay shown and not edited.
- "roll another seed" (`inspect:roll`) is in the item's inspector too: the bench's seed rolled, the item's rolled
  values shown again.

### 3.3 The bench's own values (nothing chosen)

- Shown in the readout while authoring with nothing chosen (`inspect:bench:*`):
  - `seed`: a field (an unsigned integer; none: 0) and "roll another seed" (`inspect:bench:roll`);
  - `readings`: "truth" / "instruments" (the bench's own key);
  - the file's limits: `seed` (shared, per student, per group: a press turns to the next), `course` and
    `assignment` (typed names), `report_truth` (after its check / never), `speed_most` (typed; none: no limit),
    `sensing` (truth / instruments), `debug` (on / off). A limit at its default is left out of the file; `limits`
    with none left is removed.
- Lists (`supplies`, `instruments`) are not edited here (Open).

### 3.4 As a student

- The author's bar gains "as a student" (`author:student`): the file opened with its limits applied, as
  `bench_as` gives a student (the student's or group's seed where one is set). The inspector and the bench's values
  are set aside; the readout is play's. Gestures still arrange the file (the fold strips nothing but the palette, and
  the file's limits are put back as ever). Pressed again, the limits are taken off.

## 4. Tests (`native/tests/game/test_unknowns.cpp`)

- `rolled`, `rolled_pick`: equal to what `Lab::open` holds for every range and alternative of every bench of the game
  (the rolls named, not moved); `next_seed` a fixed sequence.
- The screen: a salt's amount made a range, its low and high typed and nudged, its rolled value the opened lab's
  amount, back to its middle; a low above its high refused; alternatives made, added, chosen, edited, removed back to
  contents, the rolled one marked and the lab holding it; roll another seed; the bench's values (seed typed and
  rolled, readings, every limit toggled into and out of the file); as a student (instruments' readout, the inspector
  away, back). After each edit the file is the lab on the screen (D14).
- At a person's pace: `data/plays/unknowns.json`.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 230.0 | The spec (GAME_SPEC §13.11, D14), this TDD | Done |
| 230.1 | `lab/unknowns.hpp`: `rolled`, `rolled_pick`, `next_seed`; the lab's rolls through them; their tests | |
| 230.2 | Ranges in the inspector | |
| 230.3 | Alternatives in the inspector; roll | |
| 230.4 | The bench's own values; as a student | |
| 230.5 | The person-paced play; docs; the gate, the pre-land, the user's sign-off | |

## Open
