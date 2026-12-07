# TDD 278: Accessibility, every drag a twin, every control a key, targets of 24 pixels (Stage 278)

GAME_SPEC §13.18 (its third part), §18 D30; the roadmap's T-COM-A11Y, its third part; R-TEACH-5
(`docs/roadmap/TEACHING.md` §6: every drag a single-pointer twin, WCAG 2.5.7; targets of at least 24 × 24 px, 2.5.8).
After Stage 262 (the tree, the keyboard) and Stage 273 (colour named, sliders by the arrows, readings said).

## 1. What was there (2026-12-07)

- **Handles are drags only.** A part's signal port (`port:`), a monitor's sensing port (`sense:`) and a condenser's
  outlet (`outlet:`) draw their line by a drag (`Impl::begin_signal_drag`, `drop_wiring`, `drop_sensing`,
  `drop_draining`). Since Stage 134 a handle pressed and let go where it was is a click on the item under it: on a
  part drawn 14 px across, its handles' areas (12 px, widened by 4) hold its middle, and the nearest handle's centre
  took the press.
- **The plunger is a drag only** (Stage 79): its handle held, the hand pulls it toward the pointer at the hand's pace
  (`plunging`, `plunge`, the lab's `plunger` command with `ml`, then `free`). `plunger:<id>@<mL>` names a volume.
- **The frame, the probe, a drawer's part** already have click twins (pressed and let go: in hand; the next press puts
  it down).
- **The bench is one grid of squares for the keys** (Stage 262): the arrows move square by square, Tab passes the
  bench as one stop. An item's own controls are in the tree (`valve:`, `cap:`, `nm:`, `plunger:`, `stir:`, `lock:`,
  `port:`, ...) but no key reaches them: Stage 273's arrows on a slider work only once a screen reader's focus action
  (or a test's `Ui::focus`) puts the focus there.
- **Targets**: a part's ports 12 px, an outlet 14 px, a plunger's handle a thin bar, small items as drawn (the screen
  is 1920 × 1080; a bench square 20 px).

## 2. The user's choices (2026-12-07)

| Question | Choice |
|---|---|
| A handle's line without a drag | A click on a handle starts the line; it follows the pointer until the next click (reverses Stage 134's click on the item; I had recommended the item's menu) |
| The plunger's twin | The arrows by its scale's graduations, said, and a typed volume |
| Targets under 24 px | Press areas grown to 24 × 24 screen px, drawing unchanged, overlaps to the nearest centre; D30 measures every target on every bench |
| Keys into a square's controls (asked after Stage 273's gap was found) | The grid pattern: Tab through a square's item's controls, then on; Shift+Tab back; Escape to the square |

## 3. Design

### 3.1 A handle's line by clicks (`src/ui.cpp`, `src/ui_input.cpp`)

- A handle pressed and let go within 4 px: the line is *in hand* (`line_in_hand`), drawn from the handle to the
  pointer as a drag's is; the next press ends it at the press's point through the same `drop_*` a drag's let-go
  calls; Escape cancels (`Impl::key`'s Escape, before the selection's). A press and move draws as before.
- Under a tutorial: the press is asked of `asks_drag_from` as before; the end of `guided_signal_drop`.
- The recorder and the journal: the press, the let-go, the moves and the next press are recorded as they are; a
  replay plays them; the tutorial recorder (`TutorialRecorder::line_`) names a click's line as the drag it is.

### 3.2 What a press takes (`src/ui_input.cpp`)

- The candidates at a press: the handles (sense, outlet, port) whose areas hold it (`Impl::handle_at`), and the item
  under it by its body (`item_at`); the one whose centre is nearest takes it. A part's middle picks the part up. Under a
  tutorial that asks for that handle's line, the handle's.
- Items: where an item's drawn area (and its margin) holds the press, it is the item as before, unless an item smaller
  than 24 px whose grown area holds it has the nearer centre (a stopper in a flask's mouth); where none is drawn there,
  the nearest centre of those whose grown area holds it (`item_at`'s `grown`).

### 3.3 The plunger (`src/ui_a11y.cpp`, `src/ui_readout.cpp`)

- `plunger:<id>@<mL>` a slider (`slider_at`): its track the handle's travel, its share the volume over its scale's
  most, its stop a graduation (the glassware's scale). A step: the hand holds the handle at the new volume (the
  `plunger` command with `ml`); held while the focus stays; let go (`free`) when it leaves. Said "plunger, 12 mL".
- The arrows' step is pointer events alone (`Impl::plunger_step`): the handle pressed where it is, the pointer moved, held,
  to where the handle stands at the new volume (`locate("plunger:<id>@<mL>")`); the focus's next move lets the pointer go
  (`kb_move_to`), the plunger free. So a screen replay, which plays the pointer's events, plays it as it was.
- A chosen syringe's readout: a row under its lock, "type mL, then hold" (digits typed while it is chosen, as a supply's
  volts are: `type_supply`), `hold:<id>` ("hold at 60 mL": the `plunger` command at the volume, held) and, while held,
  `free:<id>` ("let go").

### 3.4 Into a square by Tab (`src/ui_a11y.cpp`)

- A square's controls: the tree's bench elements other than squares and items whose name's id (after its family's
  colon, before `@`) is the id of the item standing on the square, in reading order.
- Tab on a square with controls: its first control; Tab on a control: the next, after the last the stop after the
  bench; Shift+Tab: the previous, before the first the square. Escape on a control: the square (taken before the
  screen's own Escape). The arrows on a control that is not a slider: the square, then a square on.

### 3.5 Targets of 24 px (`src/ui_geometry.cpp`, `src/ui_editor.cpp`)

- A press area: what is drawn, grown about its centre to 24 screen px each way where it is smaller (at the view's
  zoom: `sx`, `sy`), for items (`item_at`) and handles (`sense_rect`, `outlet_rect`, `port_rect`, the plunger's
  handle). Overlaps: the nearest centre (3.2).

## 4. Tests (`native/tests/game/test_a11y_twins.cpp`, `lab_tests.a11y_twins`)

- **D30, targets**: on every bench, every item's and handle's centre: a press anywhere in the 24-px square about it
  takes it, or something whose centre is nearer. Self-test: one area left at 12 px, found.
- **D30, keys**: on every bench, from each square with an item, Tab reaches every control of that item (the tree's).
  Self-test: a control left out, found.
- **D30, twins**: a wire, a sensing line and a tube from an outlet drawn by two clicks, and by a drag: the same digest;
  the plunger moved by the arrows to a volume, and by a drag to it: the same digest after the same frames. Self-test:
  the click's line ended a square off, found.
- **At a person's pace, by keys alone**: `data/plays/keyboard_twins.json` (the fizz bench: a monitor out of the
  cabinet's parts tab, Tab from its square to its sensing port, Enter, the arrows to the flask, Enter; a vessel's
  temperature chosen in its editor, 30 typed, set; an alarm out and down; Tab from the monitor's square to its port,
  Enter, the arrows to the alarm, Enter: wired, and it rings) and `data/plays/keyboard_plunger.json` (Boyle's syringe:
  its plunger five graduations in by the left arrow, held at 95 mL, let go by Escape; chosen by the menu key, 60
  typed, held there).
- **A play sends the pointer nothing until one of its steps uses it** (`Play::pointing_`): a play of keys alone sent
  its own pointer each frame, which let go of a handle the keys held.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 278.0 | The spec (GAME_SPEC §13.18's third part, D30), this TDD | Done (01609832) |
| 278.1 | What a press takes, targets of 24 px; D30's targets | Done (5980cbe1) |
| 278.2 | A handle's line by clicks; D30's lines | Done (dd963181) |
| 278.3 | Into a square by Tab; D30's keys | Done (bcb34745) |
| 278.4 | The plunger by keys and by typing; D30's plunger | Done (6702df53) |
| 278.5 | A person's pace by keys: a circuit wired, a plunger drawn | Done (278d1f13) |
| 278.6 | Docs, the gate, the pre-land, the user's sign-off | In progress |

Every digest, record and session as it was: what changed is which press takes what, where none took it before or a
handle took a part's middle; and new gestures. The whole lab area on the runners after 278.1 and 278.5.

## Open

- **Stage 134's click on a part**: a handle pressed and let go was a click on its item; now it starts the handle's line.
  A part is picked up by its middle (its body's centre is nearer there). A person who clicks a part's port to pick it
  up now holds a line: Escape, or a press on nothing, lets it go.
- **A plunger's step is a graduation** (1 mL on the 100 mL gas syringe): 40 mL is forty presses; the typed hold is
  the way for large moves. Page keys or a held key's repeat are not taught.
- **A mouse moved while the keys hold a plunger** moves the hand: the pointer is the hand's, the keys' hold its press.
- **Targets**: D30 holds items and handles on every bench as set out; a frame's and a probe's grabs are grown too but
  not listed (their shapes are a handle and a disc, held by their own tests); controls in the readout (buttons 30 px
  tall) and the cabinet's boxes are already larger.
- **The parts' editor by keys** needs a kind, a quantity and a value chosen before "set" (the play does so); its own
  order is the editor's, not this stage's.
