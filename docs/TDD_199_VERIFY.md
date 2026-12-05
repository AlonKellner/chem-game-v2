# TDD 199: An experiment verified by playing it (Stage 199)

The roadmap's T-ED-2, its second part, first of three stages (`docs/roadmap/EDITOR.md` §2.4, §3 step 3; R-ED-5):
`chem_tool verify`. **Bit:** every digest, record, printed schema and refusal as it was; no format changes. One fix in
the game, found by verify (§5).

## 1. What was there

- **The pupil was the tests'** (`native/tests/support/pupil.hpp`, Stage 41). It played a tutorial through the screen
  by its own gestures, strict, at a person's pace and free, and each failure was a doctest assertion. Only the
  built-in experiments, through about 160 hand-written test cases, could be played.
- `chem_tool pace` had a copy of its loop of its own, without assertions (Stage 132).
- An author's experiment had no check beyond its formats (`chem_tool schema --check`) and the screen's opening.

## 2. The user's choices (2026-12-05)

| Question | Choice |
|---|---|
| How T-ED-2's verify is staged | **Three stages:** 199, the pupil in the game, `chem_tool verify` and its three modes, a C API call; 203, the report's reference answer, the unknowns' sweep and the lints; 204, the golden record |
| How verify itself is held | **The tests rewired:** the experiments' tests keep their own physics checks and play through verify's pupil; verify has a short ctest of its own and a self-test, no new long runs |

## 3. Design

- **`lab/verify.hpp`** (`src/verify.cpp`), the game layer's:
  - `Pupil`: the screen and its gestures. Each gesture is false, with why, where its thing is not on the screen.
  - `follow_through` and `play_as_person`, the whole runs. Each is false, with why, at the first gesture missed or
    refused, the first wait too long or clock standing, or a failed lab or tutorial.
  - `verify(catalogue, read, ids, options)`:
    - opens the catalogue as `Ui::experiments` does;
    - opens each experiment's bench;
    - plays its tutorial in each mode asked for;
    - checks its end: the tutorial complete, the totals conserved, each report truth worked out (`evaluate`).

    Files are inlined or read by path, as the screen takes them.
  - `verified_json`.
- **The tests' pupil is its doctest face** (`pupil.hpp`): the same names, each failure an assertion. A refused gesture
  now stops the run where it was a check before; every test that passed still passes.
- **`chem_tool verify [ID...] [--catalogue FILE] [--modes strict,person,free | --static] [--wait S] [--json]`**: a line
  an experiment, the result as JSON on asking. It exits 0 where all pass, 1 where one failed, and 2 where the
  catalogue or the arguments are refused.
- **`cg_verify(catalogue, read, user, id, modes)`**: what was found as JSON, borrowed. It plays to the end, so a
  host runs it on a thread of its own.

## 4. Tests

- `lab_tests.verify`:
  - every experiment of the catalogue checked and opened;
  - no such experiment refused;
  - dilution played in its three modes;
  - the self-test, each failing a strict run: a gesture at a thing not on the screen, a step that never passes, a
    report's truth not worked out at the end.
- ctest `chem_tool_verify`: `--static` over the catalogue (79 experiments in under a second), dilution in three modes.
- The C API's smoke test: `cg_verify` on an inlined catalogue, and no such experiment refused.
- The experiments' tests (349 entries in 24 files) play through the moved pupil.

## 5. What the whole catalogue's run found

Every experiment played in its three modes (`chem_tool verify`, under `tools/qos.sh utility`): 77 of 79 passed at
first. The two that did not:

- **alum** (strict and at a person's pace): step 20, "Back to the room's temperature", waited past 7,200 s of the lab's
  time with the crucible at 19.4 C. alum's own tests wait 20,000 s a step; verify's default wait is now 21,600 s (six
  hours), above every test's.
- **combustion** (every mode): the report's `30 - lamp.ethanol.g` had no value at the end. A spirit burner is a burner
  in the view, and `measure` read nothing of a burner (a gas burner holds no matter, Stage 13), so the report's four
  numbers could never be checked on the screen. Its test checked only that "not quite" and "yours is off by" were not
  drawn, and the screen drew "its truth cannot be worked out". A spirit burner is now measured by what its bottle and
  its wick hold (`conditions.cpp`). No digest moves: only combustion's tutorial reads the lamp, and through the burner's
  own view. The 13 test files that check a report this way now also check "cannot be worked out" is not drawn.

After the fixes: every experiment passes in its three modes.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 199.1 | `lab/verify.hpp`: the pupil, the runs, `verify`; `pupil.hpp` its doctest face | Done |
| 199.2 | `chem_tool verify`, `cg_verify`; the tests; the docs; the gate; the pre-land; the user's sign-off | Gate and pre-land done; sign-off asked |

## Open

- **`chem_tool pace` keeps its own loop.** It is woven with the pace's samples and costs, and the CPU floors are
  measured through it. Moving it onto `follow_through` wants hooks for each gesture and frame. That can be done
  once the floors can be compared before and after.
- **Stage 203:** the report's reference answer (an expression over instruments' readings and notebook entries), the
  unknowns' sweep (each `one_of` entry, each range at its ends and middle) and the lints of EDITOR §2.4, step 2.
  These cover a gesture target that resolves, a label on every vessel read by instruments, a tolerance against
  instrument resolution, and a check that reads a hidden quantity.
- **Stage 204:** the golden record (each step's digest and readings), compared again after a game update.
- **The editor's button** (T-ED-4) runs `verify` on one experiment, on a thread beside the screen.
