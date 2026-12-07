# TDD 273: Accessibility, colour named, every slider by the arrows, readings said (Stage 273)

GAME_SPEC §13.18 (its second part), §18 D29; the roadmap's T-COM-A11Y, its second part; R-TEACH-5
(`docs/roadmap/TEACHING.md` §6: colour never the only sign). After Stage 262 (`docs/TDD_262_ACCESSIBILITY.md`): the
element tree, the keyboard, speech.

## 1. What was there (2026-12-07)

- **Colour** is shown only as colour: the optical pass's pixels. Nothing names it; a reader of the tree hears a
  flask's id and kind, never that its liquid turned blue.
- **The probe** (`lab/spectrometer.hpp`, Stage 42, O19) reads what reaches the eye from a disc of the screen at each
  nanometre, through the pass's own per-pixel source (`optics_point`) on a scene the readout composes for it
  (`Impl::read_probes`, `reading`, at most every `READING_EVERY_MS`; `PROBE_BUDGET_MS` a frame). Its full settling
  (4096 rays a nanometre, 401 nanometres) is far more than a name needs.
- **Colour maths**: `chem::optics::colour(Spectrum)` (a factor of the room's light to XYZ, 1931 2°, D65),
  `lab::to_lab`, `difference` (CIEDE2000), `eye_difference` and `EYE_VISIBLE` (§12.2, the user's blind marks).
- **Values in the tree**: only the clock's speed ("10x") and the bench's cursor. Sliders are named
  `family:id@value` (`valve:`, `cap:`, `nm:`, `panel:slider@`); a click at a value sets it; the arrows stepped only
  the clock (Stage 262's Open).
- **Speech**: said at the focus's move and the clock's step; a reading changing is not said.

## 2. The user's choices (2026-12-07)

| Question | Choice |
|---|---|
| The stage's scope | Colour named + the keys' gaps: every slider by the arrows, a reading said as it changes. The drags' remaining twins (wiring, the plunger) and larger ports: a later part |
| Where a colour's name shows | The readout of what is under the pointer (or chosen, or carried), always, for everyone; and the tree and speech |
| Which colour | As drawn: what the pass shows at the thing's centre under the room's light (its depth, its glass) |
| A reading said | Once it has held what it shows about a second, at most every two seconds |
| (Stage 262) The name's form | A name from a fixed list of about thirty, and its lightness 0-100 |

## 3. Design

### 3.1 The names (`lab/colour_names.hpp`, `data/colour_names.json`)

- The list: (§3.1.1, from the research) each name with its reference colour as CIE L*a*b* (D65), embedded at build
  as the other tables are; every number in `data/sources.json`, its rows in `docs/DATA_SOURCES.md`.
- `lab::colour_name(const CieLab &) -> Named { std::string name; int lightness; }`: the nearest reference by
  CIEDE2000; its lightness `L*` rounded. Neutral colours (chroma under the list's own neutral limit) by lightness
  alone: white, light grey, grey, dark grey, black.

### 3.2 The colour reader (`src/ui_colour.cpp`)

- One `Spectrometer` aimed at the shown thing's point: a vessel's contents' centre (the middle of its fill, between
  its floor and its surface, across its middle), else its body's centre; radius `PROBE_RADIUS_PX`.
- Each frame, while a thing is shown, it reads a share of the probes' budget on the readout's composed scene (`reading`,
  made when a probe or the reader needs it). After each sweep (every nanometre once), the curve (`curve()`) gives XYZ,
  L*a*b*, a name and a lightness; it is *settled* when the last three sweeps gave the same name and lightness. Until
  then the readout says "colour: reading".
- It starts again where its aim or what it looks through changes (the probe's own content key), as the probe does.

### 3.3 Values, sliders, speech (`src/ui_a11y.cpp`)

- A slider's value from the view (`slider_value(name)`: a valve's or a cap's share, a wavelength, the pour panel's
  amount); its stop (a share's 1/20, 5 nm); Left/Down and Right/Up press at the value a stop on (`family:id@v`),
  clamped to its range; the value said.
- An item's value: its readout's headline reading and its colour ("23.4 °C; colour: blue, lightness 48").
- Speech of a reading: the focused element's value watched each frame; said once it has held one second, and not
  within two seconds of the last time it was said.

## 4. Tests (`native/tests/game/test_a11y_colour.cpp`, `lab_tests.a11y_colour`)

- **The source's own conditions**: every reference colour named by its own name, with its lightness.
- **D29, as drawn**: a bench of coloured solutions and solids (copper sulfate, permanganate, an indicator, malachite,
  water) under the room's light: each reader settled; its L*a*b* within `EYE_VISIBLE` of the disc's truth
  (`probe_truth` at every nanometre through the observer); its name the truth's, or a neighbour's where the truth is
  that near another name's border. Self-tests: aimed beside the thing; two names swapped; each found.
- **Sliders**: each slider family stepped by the arrows equals a click at the value one stop on, digest for digest.
  Self-test: a step sent to the wrong value, found.
- **Speech**: a focused reading said once it has settled, not while it moves, not twice within two seconds.
- **At a person's pace, by keys alone** (`data/plays/keyboard_colour.json`): the fizz experiment's flask turns blue;
  its colour said by keys alone.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 273.0 | The spec (GAME_SPEC §13.18's second part, D29), this TDD | In progress |
| 273.1 | The names: the list, its data and sources, `colour_name`; the source's own conditions | |
| 273.2 | The colour reader; the readout's colour line; the item's value; D29's colour half | |
| 273.3 | Every slider by the arrows; D29's slider half | |
| 273.4 | Readings said as they settle | |
| 273.5 | A person's pace by keys: the colour said | |
| 273.6 | Docs, the gate, the pre-land, the user's sign-off | |

## Open
