# TDD 399: each experiment's strict play played once, for its golden record and its pace (Stage 399)

The roadmap's T-DEV track; the dev-cycle KPI (Stage 361, `make kpi`): CI's minutes beyond the floor. This stage
changes only which ctest entries play what. Every digest, record and session is as it was.

## 1. What was found

- **Two entries played the same play.** For each experiment with a pace record (`data/pace.json`, Stage 132), ctest
  held two entries:
  - `verify_golden.ID` (Stage 204) played its tutorial strictly (`lab::verify`'s `follow_through`: the Pupil's
    gestures, then the step's waits in frames of 1/3 s), then as a person plays it (Stage 229's time);
  - `pace_ID` (`tools/check_pace.py`, which runs `chem_tool pace ID`) played the same tutorial strictly again, taking
    samples on copies of the lab as it went.
- **The same play, digest for digest.** With `CHEM_PACE_DIGESTS=1`, pace's digests after each step equal
  `bench/verify/ID.jsonl`'s for rates, battery, ksp and iodine_clock.
- **What the repeat cost:** on CI's costs (the k384 history), the pace entries came to 3,660 s and the
  `verify_golden` entries' strict plays to 3,483 s. Folding the two saves about one strict play per experiment: some
  20% of what the script entries cost.

## 2. The design

- **The strict play tells who waits** (`lab::VerifyOptions::on_wait`, `Pupil::after_frame`). After a step's gestures,
  `follow_through` calls `on_wait(lab, step, title, Start)` (or `Resumed` where the step was already made), then once
  after each frame of the step's wait (`Frame`). Without the callback, nothing changes.
- **Pace's samples from those calls** (`native/hosts/headless/pace.cpp`: `pace_samples`, `pace_on_wait`, `pace_json`).
  These are the same rules as `chem_tool pace`:
  - a sample at each `Start`;
  - one after each frame once the lab's clock passes the next minute (60 lab-seconds), labelled
    `step N (title) +S s`;
  - each sample is 10 lab-seconds on a copy, at the 10x and 100x caps.

  The summary function is the same one `chem_tool pace` writes.
- **`chem_tool verify ID --pace-out FILE`** (one id) writes the strict run's samples as pace's JSON, with `ended`
  (`complete`, or the strict run's reason). For a part (`--part K`) it also writes `part`, `parts_of` and `points`:
  the part's points' digests, as `chem_tool pace --part` writes them.
- **`tools/check_pace.py ... --from FILE`** reads the first run from the file. Where only the CPU falls short of its
  floor, the second run is `chem_tool pace`'s, as before.
- **ctest (`native/CMakeLists.txt`).** An experiment is played once when:
  - it has a pace record;
  - the tree is not a sanitizer's (Stage 157: no pace there);
  - its parts are the golden record's.

  For such an experiment, `verify_golden.ID` (and `.K` for each part) runs `verify ... --pace-out`, then
  `check_pace.py --from` on what it wrote: one entry, one strict play. A verify exit of 3 (a reading within its
  resolution, a time within a tenth: a pass, as every `verify_golden` entry takes it) goes on to pace. The entry gains the label `reads:tools/check_pace.py`, and the `pace_ID`
  entry is no longer made.
- **Untouched:**
  - `chem_tool pace` and `tools/pace_survey.py`, which the records' re-make on a land runs (`tools/land.py`);
  - `make pace-parts` and `make times-check`;
  - `pace_self_test` and `pace_converge`;
  - an experiment without a pace record, or with parts unlike its golden record's, keeps its own `pace_ID` entry.
    Today none does.

## 3. Tests

- **The same samples:** `chem_tool pace ID` against `chem_tool verify ID --pace-out` for rates, battery, ksp and
  iodine_clock. The `samples`, `all_steps` and `most_steps` are identical at both caps. Only the worst sample's
  `at`/`steps` differ, which is the CPU's noise.
- **`check_pace.py --self-test`:**
  - a file's samples pass;
  - a file with steps over the record fails;
  - a file short only of the CPU floor runs once more;
  - a missing file fails.
- **ctest:** `verify_golden.(rates|ksp|battery|iodine_clock|dilution)` pass locally (74 s wall). Every
  `verify_golden.*` entry, alum's parts among them, passes on the runners (`make remote-check
  RE='^verify_golden\.'`).
- **The entries:** 81 `verify_golden` entries; no `pace_<experiment>` entry is left beside `pace_self_test` and
  `pace_converge`.

## 4. Open

- `lab_tests.experiments` (Stages 41–52) plays the older experiments strictly with their own gestures, as a person
  and free, with checks of its own on what each shows. Its strict play is the third play of the same tutorial. Folding
  it into the golden record's entry means moving those checks into the record, which is a stage of its own.
- `make gate`'s fast tier lost the small experiments' `pace_ID` entries (some under 10 s). Their checks now run in
  `verify_golden.ID`, in the long tier: the land train's full gate and main's verification.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 399.1 | `on_wait` in the strict play; pace's samples from it; `verify --pace-out` | done |
| 399.2 | `check_pace.py --from`; ctest's entries folded | done |
| 399.3 | after the land: the train's and main's runner-minutes for the script entries against §1's | after the land |
