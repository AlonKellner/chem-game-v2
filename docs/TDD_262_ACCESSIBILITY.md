# TDD 262: Accessibility, the element tree and the keyboard (Stage 262)

The roadmap's T-COM-A11Y, first part (`docs/roadmap/COMMUNITY.md` §6, `TEACHING.md` §6; R-TEACH-5); GAME_SPEC §13.18,
§18 D28. Later parts: colour named with its lightness (the user's choice: a name from a list of about thirty and
CIELAB lightness), the drags' remaining twins (wiring, the syringe's plunger, pan and zoom by keys) and targets of at
least 24 px.

**Bit:** no lab behaviour moves; every digest, session record and golden record stays as it was. Added: the element
tree, keyboard focus and its keys, speech, the host's accessibility nodes.

## 1. What was there (the survey, 2026-12-06)

- **Names** (Stage 234, D18): `Ui::locate(name)` finds every element by a name (`locate_area`, a chain by family);
  `Impl::names_now()` lists the bench's candidates (not the list's, the panels' or the library's), and `name_at` is
  its inverse. No function lists what is on the screen with its rectangle.
- **Keys**: `Ui::Key` is text, Backspace, Enter, Escape, Undo, View; the host sends no Tab and no arrows. Focus is a
  field's alone (`focus`, `search_focus`, `note_focus`, `calc_focus`, `plan_focus`), set by a click.
- **Twins already there**: an item picked up by a click and put down by another; the pour panel's typed amount; glass
  tubing laid by clicks; a slider set by one click; the speed by `[ ] - =`. **Drags with no twin** (later parts):
  a wire or sensing line between parts, the syringe's plunger, pan and zoom.
- **Godot 4.7**: `DisplayServer.accessibility_*` (AccessKit): elements under a window's root, their role, name, value,
  bounds and actions; updated within `NOTIFICATION_ACCESSIBILITY_UPDATE`. `DisplayServer.tts_speak` speaks.

## 2. The user's choices (2026-12-06)

| Question | Chosen |
|---|---|
| The first part | The element tree and the keyboard (colour readouts and click twins later) |
| How a screen-reader user hears the game | Both: the tree through AccessKit, and a "speak" setting where the game speaks through the platform's text-to-speech |
| How the keyboard moves on the bench | Areas and a grid: Tab between groups and controls; arrows square by square on the bench; Enter picks up and puts down; Shift+Enter an item's menu |
| Colour's name (a later part) | A name from a fixed list and its lightness |

## 3. Design

### 3.1 The tree (`lab/a11y.hpp`, `src/a11y.cpp`, `src/ui_a11y.cpp`)

- `struct Element { std::string name, label, value, group; Role role; uint32_t state; std::vector<std::string> actions; Rect rect; }`.
- `Ui::elements()`: the screen's names now (`names_now`, extended with `menu:*`, `experiment:*`, `packs:*`,
  `settings:*`, `library:*`, `compare:*`, the panels'), each kept where `locate_area` finds it with an area, in reading
  order by group. Its role from its family (a table, one place); its label from the frame's draw list (the text drawn
  within its rectangle; an item's title from the view); its state from the paint (a button drawn on: on).
- One frame's tree is made once (when asked), from the frame's draw list.

### 3.2 The keyboard (`Ui::Key`: Tab, BackTab, Up, Down, Left, Right, Menu; Enter and Space)

- `kb_focus` (an element's name) and `kb_group`; Tab moves among the stops (a control, or a grid group as one stop),
  the arrows within a grid group by the elements' places (on the bench, `square:c,r` one square on).
- Enter presses at the focused element's centre through the same path a pointer's press and release take; Shift+Enter
  (`KeyMenu`) as the right button. The clock's speed slider: Left and Right its own keys, `-` and `=` (a stop slower,
  a stop faster, recorded as typed), its value the speed ("10x"). Every other slider is pressed at its centre by Enter
  in this part; its steps by the arrows are Open.
- A field focused by Tab is the field focused by a click; Tab and Escape leave it.
- The ring painted after everything (an overlay). An element gone: Tab begins again at the first stop.
- What the hand carries (an item taken up) is in the tree, held (`Held`), in its own group "hand", and no stop of
  Tab's or the arrows': it goes where the focus goes. A grid group's kept place is taken only while its element is
  still in that group (not taken up, nor moved).
- Layers: the closing question over side by side (Stage 250: its transport alone, group "side by side") over the
  replay bar over the list over the lab.

### 3.3 Speech and the settings

- `Ui::take_spoken()`: a line when the focus moves (label, role, value, state; a square: its place and what stands on
  it), and when the speed slider is moved by the arrows ("speed, 10x").
- chem-settings/1's `speak` (bool, default off), its toggle in the settings panel; `Ui::speak()` the host reads.

### 3.4 The C API and the host

- `cg_ui_elements(ui)`: the tree as JSON (borrowed until the next call); `cg_ui_press_element(ui, name, menu)`; the
  new keys (`CG_KEY_TAB` ...); `cg_ui_take_spoken`.
- `ChemLab`: Tab, Shift+Tab, the arrows, Space and the menu key forwarded; with "speak" on, `tts_speak` of what is
  taken; the tree published as AccessKit sub-elements of the node (role mapped, label, value, bounds, a press action
  calling back), rebuilt when the tree changes.

## 4. Tests (`native/tests/game/test_a11y.cpp`, `lab_tests.a11y`)

- **D28, the tree**: on the free lab, a bench holding every kind, the experiments list, its settings, packs and
  library: every element is located at its rectangle, labelled; every name the screen shows (`name_at` over a grid
  of the screen) is in the tree. Self-test: a rectangle moved, a name dropped: found.
- **D28, the keys**: Tab and the arrows reach every element; Enter on an element and a click at its centre, each from
  a copy of the same screen, give the same digest and the same next screen. Self-test: a press sent elsewhere found.
- **Speech**: the focus moved says its label; a reading changing says it again; "speak" kept in the settings.
- **At a person's pace, by keys alone** (`data/plays/keyboard.json`): the fizz experiment, strict, played to its end
  with Tab, the arrows, Enter and Shift+Enter only. chem-play/1's steps gain `key` (a key pressed), `until` (the key
  pressed, a press every `frames` frames, until the focus is on a name, in a group, or on a square the name stands
  on) and `arrows_to` (the arrow towards a name, the farther direction first), each bounded (`Play::KEYS_MOST`), a
  step of keys refused with a pointer's `to`, `button` or `type`.
- **The host** (GUT): Tab moves the focus; the tree published (its count of nodes) where the platform has one.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 262.0 | The spec (GAME_SPEC §13.18, D28), this TDD | Done |
| 262.1 | The tree: `Ui::elements`, names extended, labels and states from the paint; D28's tree half | Done |
| 262.2 | The keyboard: keys, focus, groups, the arrows, Enter and Shift+Enter, sliders, the ring; D28's keys half | Done |
| 262.3 | Speech and "speak"; the C API; the host's keys, speech and AccessKit nodes | Done |
| 262.4 | A tutorial by keys alone at a person's pace; the play format's `key`, `until`, `arrows_to` | Done |
| 262.5 | Docs, the gate, the pre-land, the user's sign-off | In progress |

## What playing by keys found (262.4)

- **The carried item was a stop of Tab's.** Taken up, it follows the pointer, and the pointer follows the focus: Tab
  from the clock's last button came to the balloon (now among them), from which Tab began again at the first stop,
  and the bench was never reached. Fixed: a held item is in group "hand", no stop.
- **A grid's kept place was stale.** The cabinet kept `item:balloon` as where its focus was; once the balloon was
  taken up, Tab into the cabinet went to the balloon in hand. Fixed: the kept place is taken only while it is still
  in the group.
- Main's Stage 250 (side by side) merged in: its transport is its own layer of the tree, with `compare:side` listed.

## Open

- **Sliders but the speed** (valves, a burner's flame, a lamp's wavelength, the replay's speed): Enter presses at
  their centre; Left and Right stepping their value, said as it moves, are the next part's.
- **The AccessKit nodes are unverified on a screen reader.** Headless Godot has no accessibility element (the GUT
  check is skipped there); a windowed run with VoiceOver is the user's look at sign-off.
- **A reading that changes is not said** (a thermometer's while focused): only the focus's move and the speed.
- **The later parts** of T-COM-A11Y (the user's order): colour named by a fixed list and its lightness; the drags'
  remaining twins (a plunger's, a tube's end) and larger targets.
