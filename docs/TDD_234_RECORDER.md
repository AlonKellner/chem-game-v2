# TDD 234: The tutorial recorder (Stage 234)

The roadmap's T-ED-4, its next part (`docs/roadmap/EDITOR.md` §2.2 "A tutorial is authored by recording it"; R-ED-2);
GAME_SPEC §13.11 The tutorial recorder, §18 D18. After Stage 220 (the author mode), 227 (the inspector) and 230 (its
unknowns); the text panels and "test" are the last part.

**Bit:** no lab behaviour moves; every digest, session record and golden record stays as it was. Added: the screen's
inverse of `locate` (`Ui::name_at`), the recorder (`lab/recorder.hpp`), its bar and its checks' panel in the author
mode, and a kept bench's tutorial.

## 1. What was there (the survey, 2026-12-06)

- **A tutorial** (`chem-tutorial/1`, 72 in `data/tutorials/`, 817 steps) is steps of a title, a text, a why, checks
  (`when`: a condition of `conditions.hpp`'s `Cond`, 47 keys in use) and `play`: the gestures a strict run plays,
  each `click` a name, `drag` two names, or `type` text (1,333 clicks, 502 drags, 207 typings).
- **Names**: `Ui::locate(name)` gives where a name is on the screen (`ui.cpp`, about 580 lines, 47 of its branches a
  rectangle's centre; the rest a point: a slider's value, a square, a point within an item). Nothing gives the name
  of a place.
- **Gestures as played** (`play.cpp`): a click on `item:` is the right button (choosing); a drag from `item:` is a
  left click on it (picked up), then a click where it goes (the right button onto a vessel: the pour panel, Stage 27);
  any other drag a press carried from one place to the other (a plunger's over a second). Typing is text keys alone.
- **The author mode** (220) holds the clock; a kept bench is `name/bench.json` and a catalogue entry in
  `experiments.json` (`user://authored/`), played freely. A catalogue entry may name a `tutorial`.
- **Verifying** (`verify.hpp`, Stage 203/204): `follow_through` plays a strict screen's tutorial step by step, each
  step's gestures then its checks waited on, and says the first gesture missed or check not holding.

## 2. The user's choices (2026-12-06)

| Question | Chosen |
|---|---|
| How a recording is made | "record a tutorial" on the author's bar opens the bench to play, the clock running; every gesture recorded by its name; "end step" closes a step; "stop" keeps the tutorial with the bench, played from the list |
| A step's checks | Proposed from what changed since the step began; the author ticks those to keep (the first ticked) |
| A step's text | Drafted from its gestures; written over in the text panels (the next part) |
| Verified | On "stop" played back strictly from the bench; where a gesture misses or a check never holds, not kept and the step said |

## 3. Design

### 3.1 The inverse of `locate` (`Ui::name_at`)

- `Ui::Impl::locate` gains the area a name covers (`locate_area(what, Rect&)`): each branch's rectangle where it
  centres one; a point's branch a small square around it, or the area its family covers (a square's 40 px, a
  slider's track).
- `Ui::name_at(x, y)` (screen pixels; a room's name through the view's inverse): the names now on the screen,
  enumerated by family from what the screen holds (each item's names, its controls', the drawer's parts, the panels',
  the notebook's, the menus', the author's and the inspector's), each family's areas tried, the smallest holding the
  point; a valued family's value read back from the point (a slider's value from where on its track, a square from
  its column and row, a point within an item as its share of the item's box), rounded to what a person can place.
- **The property** (D18's first): playing every tutorial of the game strictly, at each gesture, `name_at` at where
  each of its names is located gives a name that locates to the same place (the same name but for a value's last
  figure). A name family added to `locate` and not to `name_at` fails it where a tutorial uses it.

### 3.2 The recorder (`lab/recorder.hpp`)

- `Recorder`: engine-free, fed the screen's input already named: `press(name, right)`, `release(name, moved)`,
  `typed(key, codepoint)`, and told when an item is in hand (picked up). It writes `TutorialGesture`s:
  - a press and release on one name, not moved: a click (an item's by the right button: chosen);
  - a left click on an item that picks it up, then the click that puts it down: a drag from the item to that name;
  - a press carried from one name to another: a drag;
  - text keys in a row: one typing; Enter, Backspace and Escape as `\n`, `\b`, `\x1b` in it (`perform` plays them as
    those keys, as a play's `type` does since Stage 220).
- **The property** (D18's second): every tutorial of the game, its play performed on a screen whose recorder runs,
  records its own gestures (the same names, a value's last figure aside).

### 3.3 Proposed checks and drafted text

- `propose(before, after)`: from the lab's view and the screen's (`TutorialScreen`) as the step began and as it
  ends, conditions in this order: an item's `place`, `under`, `on`, `stands_in`; per vessel and species whose grams
  moved past the reading's resolution, `above_g`/`below_g` at nine tenths of the change (four figures); a temperature
  moved more than 2 K, `above_c`/`below_c` likewise; `valve_at_least`/`valve_at_most`; `stirred`, `capped`, `lit`;
  `recorded` with its count; `noted`; `speed_at_least`. Each is kept only where it does not hold before and holds
  after (D18's third), as `holds` reads it.
- `draft(gestures, view)`: a title and a text from the gestures by their family, items by their label ("Pick up the
  flask and put it on the bench.", "Pour from the acid into a1.", "Open the burner's valve to 65 %."); a name of no
  template "Press <name>.".

### 3.4 The screen

- **The bar** while recording (in the author's bar's place): "end step", "stop", "discard". The file opened as played
  (`bench_as`), the clock running; the recorder fed from `Ui::pointer` and `Ui::key` before the screen handles them,
  the bar's own presses and a wheel not recorded.
- **End step**: the clock held; the readout shows the proposed checks, each with a tick (the first ticked), the drafted
  title, and "next step" (the step closed with the ticked checks, the clock running again). A step with no gesture is
  not closed.
- **Stop**: the step open closed as by "end step" with its proposals' first ticked; the recording played back on a
  screen of its own on a thread (`follow_through`, strict), polled each frame, "checking ..." said. Passed: the
  author mode again, the tutorial the file's (`Author::tutorial`); failed: the author mode again, nothing kept, why
  said (the step's title and what missed).
- **Kept**: "keep" writes `name/tutorial.json` (its `bench` `bench.json`) beside `name/bench.json`, and the
  catalogue's entry names it; an authored entry opened again in the author mode reads its tutorial back.

## 4. Tests (`native/tests/game/test_recorder.cpp`, `lab_tests.recorder`)

- `name_at` over every tutorial, as above (D18 i).
- Every tutorial recorded as it is played (D18 ii).
- `propose` at each step's end of every tutorial: each proposal false before, true after; the tutorial's own checks'
  families found among them where they changed (D18 iii).
- The screen: a recording of a short tutorial on a bench of the catalogue, its steps ended, checks ticked, stopped,
  verified, kept; a recording whose step's check never holds on playback refused, the step said, nothing kept.
- At a person's pace: `data/plays/recorder.json`.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 234.0 | The spec (GAME_SPEC §13.11, D18), this TDD | Done |
| 234.1 | `locate_area`, `Ui::name_at`; D18 i | |
| 234.2 | `Recorder`; `perform`'s keys; D18 ii | |
| 234.3 | `propose`, `draft`; D18 iii | |
| 234.4 | The screen: the bar, end step's panel, stop's playback, kept with the bench | |
| 234.5 | The person-paced play; docs; the gate, the pre-land, the user's sign-off | |

## Open
