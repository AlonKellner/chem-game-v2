# TDD 288: Accessibility, a colour beyond its name, every tutorial by keys (Stage 288)

GAME_SPEC §13.18 (its fourth part), §13.7 (verified by playing: a fourth way), §18 D31; the roadmap's T-COM-A11Y,
its fourth part; R-TEACH-5 (`docs/roadmap/TEACHING.md` §6: "absorbance at a chosen wavelength, or a mini-spectrum, in
the readout"; "a colour quantity a logger can record, so an endpoint is a jump on a plot"; "a person-paced
accessibility variant plays each tutorial with keyboard or single-click gestures only"). After Stage 262 (the tree,
the keyboard), Stage 273 (colour named as drawn) and Stage 278 (every drag a twin, Tab into a square).

## 1. What was there (2026-12-07)

- **A colour is named as drawn** (Stage 273): the readout's "colour: bluish green, lightness 62" is read by the
  probe from the screen's pass (`Ui::Impl::colour_reader`), so it is the screen's, never the lab's, and a test reads
  it only after `Ui::optics()` composes.
- **Absorbance is the spectrophotometer's** (Stage 55): `Lab::Impl::spectro_sample` builds a `spectro::Sample` (each
  absorbing species' molar concentration, the path, the held-up grains' turbidity) for the cuvette in its holder,
  at its beam's height; `spectro::absorbance` sums Beer and Lambert at 1 nm. No other vessel is read so.
- **A monitor senses a vessel's** temperature, volumes, mass, pressure, pH, conductivity, bubbles, marks and
  readings (`quantities_of`, `conditions.cpp`); nothing of its colour.
- **Verify plays each tutorial three ways** (Stage 199: strict, a person's pace, free) by the pointer. Keys alone are
  played only by the plays written for them (`data/plays/keyboard*.json`): fizz, a colour, a circuit, a plunger.
- A tutorial's gestures: 1,333 clicks, 502 drags (378 item to item, 85 item to a square, 9 a drawer's part to a
  square, 8 a sensing port, 7 a plunger, 4 a probe, 4 to a slot, 3 a port, 2 to the cabinet, 1 an outlet, 1 a probe
  to a flame) and 207 typed values, over 72 tutorials.

## 2. The user's choices (2026-12-07)

| Question | Choice |
|---|---|
| What the readout shows besides the name | A small absorbance curve (380–780 nm, an overlay) and its peak said: "absorbs most at 510 nm, absorbance 0.42"; in the tree and speech too |
| The quantity a monitor senses | Both: lightness (L* of daylight through the liquid) and absorbance at a wavelength the editor sets; from the lab, not the screen |
| Keys-only tutorials | Every tutorial: a fourth verify way, "keys", at a person's pace (long tier); the stage fixes what it finds |
| Sound by hue, a colour-vision preview, patterns | None now (Open) |

## 3. Design

- **A liquid's sample** (`Lab::Impl::liquid_sample(const Item &)`, beside `spectro_sample`, sharing its sum): the
  height at the middle of what the vessel holds; its path, twice the glass's inside radius there; the cell (or layer)
  at that height; a liquid there gives its absorbing species' molar concentrations and its held-up grains'
  turbidity. A vessel with no liquid at that height gives none. `spectro_sample` becomes the same walk at the beam's
  height.
- **What the lab gives** (`ItemView::spectrum`, a view's derived field, not saved and not digested): the absorbance
  at each nanometre from 380 to 780 for a vessel with a liquid; its peak (the first wavelength of the most); its
  lightness through it (`chem::optics::colour` of 10^-A under D65, CIE L*).
- **The quantities**: `lightness` and `absorbance_at` (its `measure` the wavelength, "510"), of a vessel while it
  holds a liquid (`quantities_of`), in the vessel group after `bubbles_cm`. Labels "lightness through it" and
  "absorbance at 510 nm"; units none. `reading` reads them as a colorimeter does (`instrument` true): lightness to a
  whole, absorbance to 0.001 (the spectrophotometer's resolution, Stage 55); `stated` gives that resolution and no
  error beyond it. The editor's value field for `absorbance_at` is its wavelength, set first to the peak.
- **The readout** (`ui_readout.cpp`): under 273's colour line, the curve (a 160 × 40 px polyline, the axis
  380–780 nm, absorbance 0 to the larger of 1 and the peak) and the peak's line. The tree's value and the speech end
  with the peak's words.
- **The keys way** (`lab/verify.hpp`: `Pupil::keys(const TutorialGesture &, std::string &why)`, a `VerifyOptions`
  way "keys"; `play_by_keys`): a gesture's twin as §13.18 says, the focus moved by `Ui::key` alone:
  - toward a thing's group, Tab (or Shift+Tab, whichever is nearer in the screen's stops);
  - within a grid, the arrows along the farther direction (Play's `arrows_to`);
  - to a square's control, the arrows to its item's square, then Tab;
  - at most as many presses as the screen has stops, then the run fails naming the thing.

  A second and a half before each gesture, as the person way; a key every fifth of a second, the clock running.
  `chem_tool verify --keys`; ctest `verify_keys.<experiment>` in the long tier.

## 4. Tests (`native/tests/game/test_a11y_spectra.cpp`, `lab_tests.a11y_spectra`)

- **D31's curve**: every bench's vessels with a liquid: the view's curve equals `spectro::absorbance` of a sample
  built by hand from the cell's amounts across the glass's width at its middle; the peak its curve's largest; the
  lightness `L*` of the transmittance. Self-test: a path a centimetre off and a peak a nanometre off are each found.
- **The quantities**: a monitor on a flask's lightness rings an alarm as a colour comes (crystal violet fading, the
  iodine clock); a notebook records `absorbance_at` and its plot jumps at the endpoint.
- **The readout**: the curve and the peak's line drawn for a coloured liquid, "absorbs little" for water; the tree's
  value and the speech end with them.
- **The keys way**: every tutorial played by keys to its end (`verify_keys.*`); its self-test: a twin that presses
  the pointer fails ("a pointer in the keys way").

## Phases

| Phase | What | Status |
|---|---|---|
| 288.0 | The spec (GAME_SPEC §13.18's fourth part, §13.7's fourth way, D31), this TDD | In progress |
| 288.1 | A liquid's sample, its curve, peak and lightness in the view; D31's curve | |
| 288.2 | Lightness and absorbance at a wavelength as quantities: monitor, editor, notebook, plot | |
| 288.3 | The readout's curve and peak; the tree's value and speech | |
| 288.4 | The keys way: verify, `chem_tool verify --keys`, `verify_keys.*`; what it finds fixed | |
| 288.5 | Docs, the gate, the pre-land (with ASan on the new lab tests), the user's sign-off | |

## Open

- **Sound by hue, a colour-vision preview, patterns** (`TEACHING.md` §6, items 4–6): a later part.
