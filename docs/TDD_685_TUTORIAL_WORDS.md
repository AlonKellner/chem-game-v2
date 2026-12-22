# TDD 685: a tutorial followed without seeing its card (Stage 685)

**In short:** the text of a tutorial's step was nowhere in the screen's element tree, so a player with a screen reader could
not follow a tutorial. The step, its reason, its checks and what the clock does are now in the tree, and "read aloud" says each step once
as it comes.

**Bit:** no lab behaviour moves; every digest, session record and golden record stays as it was; no picture changes.
Requirement: R-TEACH-5. Found on 2026-12-21 while designing the agents-play track (inbox question 133), whose first level reads
this same tree.

## 1. What was there

On `fizz` and `titration` the tree held one element of the card, its button `tutorial:strict`. Forty presses of Tab never
said the step's text. `data/plays/keyboard.json` plays a tutorial to its end by keys, but it knows the steps beforehand.

## 2. What was made

| Element | Label | Value |
|---|---|---|
| `tutorial:card` | "Step 1 of 3: Malachite into the acid" | the step's text, alone |
| `tutorial:why` | "why" | the step's reason |
| `tutorial:clock` | "the clock" | the card's own line ("The clock waits for you.") |
| `tutorial:check:N` | the check's text | "done", or "to do, now 3.214 g"; its state on where done |

- Agreed with the session that owns the screen and the tutorials (Smooth, 2026-12-21): the prefix `tutorial:`; the elements
  exist, and a step is said, whether the card is painted or not, as the new screen (Stage 679) hides it until it is
  asked for; the step's text is a value of its own, so a goal line can show it.
- The words are made in one place (`tutor_heading`, `tutor_text`, `tutor_clock`), which the painted card's clock line uses
  too.
- `say_step` runs once a frame. It says the heading and the text when they change, after what the focus has just said.
  A new experiment, a reset from a later step and the tutorial's end are changes too.
- None of the parts is a press, so none is a stop of Tab's but the card, which says all of it again.

## 3. Tests (`native/tests/game/test_a11y.cpp`)

- Two tutorials (`fizz`, `titration`) played to their ends by the pointer: at every step the tree holds the step's text and
  every check's state, and each step's text is said once.
- The card as Tab's stop; its names found by `Ui::locate`; none of them under the list; and a self-test: a card's word
  changed, a check's state turned and the card left out are each found.

## Phases

| Phase | Status |
|---|---|
| The tree, the speech, the tests | done |
| The gate | ok, 2026-12-21: 1,487 entries run, 861 unchanged, 721 left to the full gates; some of those left out play tutorials by keys, which a new Tab stop could move, so five (demo, fizz, titration, iodine_clock, magnesium_oxide) were played to their end by keys alone: all ok |
