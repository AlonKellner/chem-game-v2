# TDD 237: The tutorial's texts and "test" (Stage 237)

The roadmap's T-ED-4, its last part for the tutorial (`docs/roadmap/EDITOR.md` §2.2 "Text panels", §2.4 "Every
authored experiment is verified by playing it"; R-ED-2); GAME_SPEC §13.11 The tutorial's texts and "test", §18 D19.
After Stage 234 (the recorder). The report's questions and the bench's goals are the next stage (the user, 2026-12-06).

**Bit:** no lab behaviour moves; every digest, session record and golden record stays as it was. Added: the author
mode's tutorial panel in the readout, its "test", and `VerifyOptions`' stop and progress.

## 1. What was there (the survey, 2026-12-06)

- **A tutorial** (`chem-tutorial/1`) is a title and steps, each a `part` (a heading the card shows), `title`,
  `text`, `why` (shown under "why?"), `checks` (each a `text` and a `when`), and `play` (the strict run's gestures).
  Its strict format is Stage 143's (`schema_tables.cpp`), checked by `Tutorial::open` against its bench.
- **The recorder** (234) writes a tutorial whose texts are drafted from the gestures ("Put the burner under the
  flask") and whose checks' texts are `described(when)`; `Author::tutorial` holds it, "keep" writes it beside the
  bench. Nothing edits it after: "record again" is the only change.
- **The inspector** (227, 230) is laid out once as widgets (`inspector_layout`: text, fields and buttons; painted,
  pressed, typed and located from it) in the readout; a field is typed over (`Author::Inspect`: the field's name, its
  text, `fresh`), Enter commits it through `file_edit`, which opens the file again and refuses what does not open.
- **`lab::verify`** (199, 203, 204) verifies a catalogue's experiments: static checks and lints, then the strict,
  person and free runs, and the unknowns' sweep (`VerifyOptions::unknowns`). It has no progress and no stop of its
  own; `Pupil::stop` (an atomic a watch reads) is set by the analytics' reader alone.

## 2. The user's choices (2026-12-06)

| Question | Chosen |
|---|---|
| What 237 covers | The tutorial's texts (its title; each step's part, title, text and why; each check's text), steps reordered or taken out, and "test". The report's questions and the bench's goals in the following stage |
| Where the panels are | The readout, as the inspector: a "tutorial" button on the author's bar lists the steps, one chosen, its fields typed in place, the bench beside it |
| A report question's truth (the next stage) | Picked from lists (item, species, quantity), then editable as text; its value at a test's end shown |
| What "test" plays | As `chem_tool verify`: strict, at a person's pace and free, on a thread with progress; every range's ends and each alternative strict; a failure says its step and why |

## 3. Design

### 3.1 The panel

- **"tutorial"** on the author's bar (`author:tutorial`, right of "record a tutorial"): toggles `Author::tutoring`.
  While on, the readout shows the tutorial in the inspector's place (an item chosen is not inspected); off, the
  inspector as before. With no tutorial it says "record a tutorial first".
- **Laid out once** (`tutor_layout()`, the inspector's `InspectWidget`s), painted, pressed, typed and located from
  it:
  - `tutor:title`: the tutorial's title, a field.
  - The steps as rows (`tutor:step:K`, "K. title"), a window of ten about the chosen one, `tutor:page:up` and
    `tutor:page:down` beyond; each row's `tutor:up:K`, `tutor:down:K` and `tutor:out:K` (moved, taken out).
  - The chosen step's fields: `tutor:part`, `tutor:step_title`, `tutor:text`, `tutor:why` (a long text shown wrapped
    across lines as the card wraps it; typed at its end, Backspace from its end), and each check's `tutor:check:J`
    with `tutor:check_out:J`.
- **An edit** (`tutorial_edit(change)`): the tutorial changed and opened again against the file (`Tutorial::open`,
  strict); refused, it stays as it was and why is said; done, `Author::changed`. A step with no checks left completes
  at once, as a recorded one does. The last step taken out leaves no tutorial (null).
- **Typing** is the inspector's: a field pressed is typed over (its text replaced by the first key) and Enter commits;
  a long text (`text`, `why`) is typed onto its end, not over it (`fresh` false), so a draft is edited, not lost.

### 3.2 "Test"

- **"test"** on the author's bar (`author:test`): the bench and its tutorial as a one-entry catalogue
  (`{"id": "authored", "bench": "bench.json", "tutorial": "tutorial.json"}`, read from the author's file and
  `Author::tutorial`) given to `lab::verify` on a thread (`std::async`), its options the three modes and the
  unknowns' sweep. Without a tutorial it runs the static checks and says there is nothing to play.
- **`VerifyOptions`** gains `stop` (an atomic each run's `Pupil::stop` is set to: a run stops at its next frame) and
  `progress` (told each run's start and each step it passes: "person: step 4 of 9"), held under a mutex for the bar.
- **The verdict** in a readout panel of its own (`test:close` closes it; "tutorial" shows the texts instead), a run a line (its mode and point, passed or its why), the static problems and the
  warnings after; `author:test` again runs it again. An edit of the file or the tutorial, "record", or leaving stops a
  run going and drops its verdict ("stopped: the file changed").

### 3.3 Kept

- Unchanged from 234: "keep" writes the tutorial edited (`name/tutorial.json`). Its `title` defaults to the bench's
  name where it was the recorder's default.

## 4. Tests (`native/tests/game/test_text_panels.cpp`, `lab_tests.text_panels`)

- **D19 over every tutorial of the game**: each authored as one of the author's own (its bench and tutorial read
  back as "Yours"), then through the screen: the title typed, a step's part, title, text and why typed, a check's text
  typed, a step moved down and back up, the last step taken out; after each, every step's `play` and every check's
  `when` as they were (but for the order and the step taken out).
- **The screen**: a recorded tutorial's step text written over by typing, at a person's pace, kept, and played from
  the list: its card shows the text typed.
- **Test**: a recorded tutorial passes in the three modes; one with the step that puts the burner under the flask
  taken out fails, its step said; an edit while it runs stops it.
- **At a person's pace**: `data/plays/text_panels.json`.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 237.0 | The spec (GAME_SPEC §13.11, D19), this TDD | Done |
| 237.1 | The panel: `tutor_layout`, its fields typed and committed, steps moved and taken out; D19 | Done (`ui_tutor_panel.cpp`): D19 over every tutorial of the game (72), 2,199 checks |
| 237.2 | `VerifyOptions::stop` and `progress`; "test" on a thread, its verdict in the readout | Done: `play_as_person` stops and tells each step passed too; the verdict a panel of its own ("close") |
| 237.3 | The screen's tests, the person-paced play | Done: a text written over shown on the card when played from the list; "test" passed, failed (the burner sent away), stopped by an edit; `data/plays/text_panels.json` |
| 237.4 | Docs; the gate, the pre-land, the user's sign-off | |

## Open

- **The person run's time**: "test" plays the person run as `chem_tool verify` does, the clock's waits included at
  a person's pace; a long experiment's (alum's hours of cooling) takes minutes of the thread's time. The author goes
  on meanwhile; an edit stops it.
- **The verdict is not kept**: a test's verdict is the screen's until the next test or the author mode left; a kept
  level is tested again by `chem_tool verify` (T-ED-5's packs).
- **A bench edit that breaks its tutorial** (an item its gestures name sent away) is not refused as it is made: "test"
  says it. Holding every bench edit to the tutorial would refuse an author moving things about mid-way.
- **No self-test of D19**: the property compares the tutorial's gestures and conditions before and after each edit;
  the panel has no path that writes either (every edit goes through `tutor_commit` and `tutor_button`).
