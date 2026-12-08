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
  `chem_tool verify --modes keys`; ctest `verify_keys.<experiment>` in the long tier.

## 4. Tests (`native/tests/game/test_a11y_spectra.cpp`, `lab_tests.a11y_spectra`)

- **D31's curve**: every bench's vessels with a liquid: the view's curve equals `spectro::absorbance` of a sample
  built by hand from the cell's amounts across the glass's width at its middle; the peak its curve's largest; the
  lightness `L*` of the transmittance. Self-test: a path a centimetre off and a peak a nanometre off are each found.
- **The quantities**: a monitor on a flask's lightness rings an alarm as a colour comes (crystal violet fading, the
  iodine clock); a notebook records `absorbance_at` and its plot jumps at the endpoint.
- **The readout**: the curve and the peak's line drawn for a coloured liquid, "absorbs little" for water; the tree's
  value and the speech end with them.
- **The keys way**: every tutorial played by keys to its end (`verify_keys.*`); its self-test: a twin that presses
  the pointer fails ("a pointer pressed in the keys way"). The fizz experiment by keys in the fast tier.
- **The screen's part** (what the keys found, §5): on the benches it was found on, Left from the acid in the cabinet
  is the jar, Down scrolls the cabinet; a flask in hand passes the search field by Tab and is still in hand; the
  burette's square stands for it and Enter takes it up; glass tubing's fine point moves a quarter of a square a press,
  said in cm. The D29 slider test (`a11y_colour`) holds the new stops (1 nm, a tap's hundredth).

## 5. What the keys found (2026-12-07)

The first run of every tutorial by keys (74, on the runners): 6 to their end. Each failure was the keys way's own or
the screen's, the screen's fixed for a person at the keyboard (GAME_SPEC §13.18, "What the keys found"):

| Found | Where | Whose | Fixed |
|---|---|---|---|
| the clock's speed named "speed:60" by a click, one element "speed:1" its value the speed | 25 tutorials | the keys way | its arrows to the stop |
| a slider's element keeps the name it was built with; its setting is the item's | valves, taps, wavelengths | the keys way | read from the item |
| Left from a supply went to the cabinet's region round it (its middle nearer) | the demo, every cabinet | the screen | the region no neighbour of what it holds |
| no key scrolled the cabinet: a supply or a part's box out of sight unreachable | the demo, 20 more | the screen | Down past its last row scrolls it |
| Tab onto the cabinet's search field clicked it: the part in hand put down there | the demo | the screen | no click while a hand is full |
| Tab onto a field under a tutorial: a click its step did not ask, refused ("Not now") | electroplating | the screen | passed over |
| Enter on a field committed the editor before its value was typed | the demo | the keys way | a field's click is its focus |
| a step passed between presses: the next press refused | the demo | the keys way | a step passed stops the presses |
| a plunger held after its arrows: its step asks the hand off it | boyle, charles | the keys way | Escape after |
| the bench's Tab came back to a plunger, its arrows moving it | boyle | the screen | the bench's Tab comes back to a square |
| a burette 3 px wide at its square's edge: no square stood for it | 9 titrations | the screen | its footprint's squares do |
| a square's Enter at its middle took a supply's port, not the supply | electroplating, crystal_violet | the screen | the item's own point, put back there |
| a lid on a crucible: only the frontmost item a square's | magnesium_oxide | the screen | every item over a square a stop of its |
| glass tubing's points: no key laid one; a square's middle 3.4 cm coarse | siphon | the screen | the fine point |
| a probe to a point on a lamp | spectra | the keys way | the square of the point |
| 616 nm by 5 nm stops; a burette's tap at 0.03 by twentieths; "8 mL more" by twentieths | salts_ph, hardness, neutralisation, precipitate | the screen | 1 nm, a hundredth, a millilitre |
| Enter on the cabinet pressed its area's middle (a supply) for its own point | hydrate, carbonate | the screen | the element's own point |

After: all 74 to their end by keys (locally; `verify_keys.*` on the runners at the pre-land).

**After the sign-off, main merged (2026-12-08: Stage 290's view, an experiment opened fitted, the bench past the view
out of the tree).** The train carrying 288 was lost (Stage 296 the fix), and main had moved; on the runners 40 of 74
then ran to their end by keys. Each was the keys way's or the screen's own meeting with the view, fixed as before:

| Found | Where | Whose | Fixed |
|---|---|---|---|
| a square's point and its item looked up in the layout's coordinates, the keys' rectangles the screen's now | every square | the screen | the square's point on the screen (`item_shown_at`) |
| the arrows' way from the focus to a square past the view: `locate` false there | the demo, most of the 34 | the keys way | where each lies as at 1x (`Ui::place_of`, Stage 290's) |
| a bench thing past the view not in the tree, so looked for in the cabinet | vacuum | the keys way | the arrows to its square, the view following |
| a zinc strip in its beaker: every square over it the beaker's, its point on a squares' line | galvanic_cell | the screen | an item drawn over a square followed by its controls among the square's stops |
| a thing past the view: its own point at its footprint's edge, the square there not its | solution_heat | the keys way | the first square on the way that stands for it |
| Enter on the cabinet: its own point mapped by the view's (the cabinet a room's name since 290), so its area's middle pressed, the new tubing's box there now | hydrate, carbonate | the screen | the point mapped as `Ui::locate` maps it: a panel's as it is |
| no time limit on a `verify_keys.*` entry: a runner held two hours | the runners | the gate | 900 s each |
| a square at the view's edge, its item behind the cabinet's panel: Enter on the square pressed nothing | kc, beer | the screen | a square's focus brings what it stands for into the view; Enter where the screen names it |
| the readout's graduated reading, `text_of("reads %.*f mL", places, ...)`: text_of's values are doubles, so `%.*` read its precision from what a register held (on x86-64 Linux at times in the millions: one frame of minutes, the hang above; on the Mac 0, "reads 12 mL") | peroxide (on Linux, one run in four) | the screen | its places in its format ("reads 12.3 mL"); ctest `text_of_doubles` refuses a `text_of` format with `%d`, `%s` or `*`, with a self-test |

After: all 74 to their end by keys again (on the runners).

## Phases

| Phase | What | Status |
|---|---|---|
| 288.0 | The spec (GAME_SPEC §13.18's fourth part, §13.7's fourth way, D31), this TDD | Done (7524105f) |
| 288.1 | A liquid's sample, its curve, peak and lightness in the view; D31's curve | Done (1975e0f6) |
| 288.2 | Lightness and absorbance at a wavelength as quantities: monitor, editor, notebook, plot | Done (790e431f) |
| 288.3 | The readout's curve and peak; the tree's value and speech | Done (cafef1f5) |
| 288.4 | The keys way: verify, `chem_tool verify --modes keys`, `verify_keys.*`; what it finds fixed (§5) | Done (2fbe8815, 5fba1418, and after) |
| 288.5 | Docs, the gate, the pre-land (with ASan on the new lab tests), the user's sign-off | In progress |

## Open

- **Sound by hue, a colour-vision preview, patterns** (`TEACHING.md` §6, items 4–6): a later part.
- **Absorbance at a wavelength in the report's picker**: lightness is offered there (`quantity_pick.cpp`), absorbance
  at a wavelength not yet (it needs the wavelength picked in a step of its own).
- **The editor's wavelengths are buttons**: the peak and every 50 nm from 450 to 650; any other whole nanometre by a
  command or a level only. A typed wavelength is a later part.
- **A slider's typed value**: the stops are fine enough for every tutorial (1 nm, a tap's hundredth, a millilitre),
  but a long way by arrows (a 250 mL pour, all of it: some 125 presses); Page Up and Down, or a typed value, later.
- **Its `CHEM_KEYS_TRACE`**: the keys way says each key and why on stderr; a recorder of a keys run as a play is not
  made.
