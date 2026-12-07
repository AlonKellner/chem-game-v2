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
| The names' source (2026-12-07) | Kelly 1958's ISCC–NBS centroids (NBS: public domain), converted by the game's own tool through the 1943 Munsell renotation; not Centore's sRGB centroids (share-alike terms on a repo with no licence) |

## 3. Design

### 3.1 The names (`lab/colour_names.hpp`, `src/colour_names.cpp`, `data/colour_names.json`)

- **The system**: ISCC–NBS (Kelly and Judd, NBS SP 440, 1976). Level 2 has 29 names (13 of Level 1 and 16 between
  them): pink, red, yellowish pink, reddish orange, reddish brown, orange, brown, orange yellow, yellowish brown,
  yellow, olive brown, greenish yellow, olive, yellow green, olive green, yellowish green, green, bluish green,
  greenish blue, blue, purplish blue, violet, purple, reddish purple, purplish pink, purplish red, white, grey, black.
  Level 3 has 267 blocks, each in one Level 2 name (block 33, brownish pink, under yellowish pink: SP 440's rule).
- **The data**: Kelly (1958, J. Res. NBS 61, 427, RP2911): each Level 3 block's centroid in Munsell notation, read from
  the scan's page images (`data/colour/kelly_1958.csv`, with each block's Level 2 name; Centore's transcriptions only a
  cross-check). The 1943 Munsell renotation (Newhall, Nickerson and Judd, JOSA 33, 385), RIT's `real.dat` and `all.dat`
  as downloaded (`data/colour/munsell_real.csv`, `munsell_all.csv`; the conversion reads `all`: five centroids lie
  past the real colours' values). Rows in `docs/DATA_SOURCES.md` ("ISCC-NBS colour names") and `data/sources.json`.
- **The conversion** (`tools/colour_names.py`, run ahead: `--write`; its output checked in, `data/colour_names.json`,
  `chem-colour-names/1`, embedded at build): a centroid's Munsell hue, value and chroma to xyY under Illuminant C by
  the renotation (linear in chroma, in hue between 2.5-step neighbours, in value between the grid's values about it;
  Y by ASTM D1535's polynomial); to XYZ, Bradford-adapted from C to D65. The file holds XYZ; the game takes L*a*b*
  with its own white (`to_lab`). ctest `colour_names_source` makes the file again from the two tables and holds it
  to them (the renotation's points come back to themselves, D1535 against the table); `colour_names_source_self_test`.
- `lab::colour_name(const CieLab &) -> ColourName { name, lightness, block }`: the Level 2 name of the nearest Level 3
  centroid by CIEDE2000; its lightness `L*` rounded. `colour_words`: "blue, lightness 86".

### 3.2 The colour reader (`src/ui_readout.cpp`, `Impl::read_colour`)

- The item the readout shows (carried, else chosen, else under the pointer), a visible vessel: one `Spectrometer`
  aimed at the middle of what it holds (across its middle; between its floor and its fill's level by its glassware's
  shape; an empty one at its body's middle); radius `PROBE_RADIUS_PX`.
- It reads in `read_probes`, on the scene the readout composes for the probes (`reading`), now composed also when only
  the reader needs it: every nanometre once a frame, then more rays within 1 ms (at most 4096 a nanometre). After
  each read the curve (`curve()`) gives XYZ under the room's light, L*a*b*, a name and a lightness; it is *settled*
  once three reads in a row gave the same name and lightness with at least 16 rays at every nanometre, and stays so
  until it starts again (a new item, or the probe's own restart: its aim or what it looks through changed). Until
  then the readout says "colour: reading".
- The scene is composed where the host asks for it (`Ui::optics()`, each frame) or the screen is drawn flat; so is
  the reader's read. `Ui::colour_read()` gives the reading, its point and its scene (for D29's truth).

### 3.3 Values, sliders, speech (`src/ui_a11y.cpp`)

- A slider's value from the view (`slider_at`: a burner's valve, a cap's or tap's share, a wavelength, the pour
  panel's share; `slider_said`: "15% open", "540 nm", "power 40%", "50% of its liquid"); its stop (a share's 1/20,
  5 nm); Left/Down and Right/Up press at the value a stop on, clamped, as a click there does; the value said. The clock
  steps by Up and Down too.
- An item's value: its readout's headline (the first line under its title, as drawn) and, once settled, its colour
  ("20.00 C, 101.3 kPa, pH 0.01, 362 mS/cm; colour: blue, lightness 86"). A bench square's words carry what stands on
  it: its label and its value.
- Speech of a reading: the focused element's value watched each frame by the screen's own clock; said once it has
  held one second, and not within two seconds of the last time it was said; never what was said with the move.

## 4. Tests (`native/tests/game/test_a11y_colour.cpp`, `lab_tests.a11y_colour`)

- **The source's own conditions** (`measured: every ISCC-NBS block's centroid ...`): each of the 267 centroids named
  by its own Level 2 name, with its L* as its lightness; each of the 29 names held by a block.
- **D29, as drawn**: every vessel on three benches (fizz: water and malachite; beer: copper sulfate's dilutions and an
  unknown; redox titration: permanganate, iodine, thiosulfate, iron, water), hovered: its reader settled; its L*a*b*
  within `EYE_VISIBLE` of its disc's truth (`probe_truth` every 5 nm, interpolated, through the observer); named as
  the truth is, or as a neighbour where the truth lies that near another name's centroid; the name in the tree's value.
  Self-test (a case of its own): the truth taken beside the thing, and two names swapped; each found.
- **Sliders**: a burner's valve, a burette's tap and a spectrophotometer's wavelength (both ways) stepped by the arrows
  equal a click at the value a stop on, digest for digest; the value said. Self-test: a step sent to the wrong value,
  found.
- **Speech**: the clock's speed said once it settled at 60x, never the 10x it passed, about a second after it last
  moved; said once; an item's value its readout's headline.
- **At a person's pace, by keys alone** (`data/plays/keyboard_colour.json`): the fizz experiment's malachite tipped
  in by keys, the jar let go by Escape, the clock hurried, the focus back on the flask: its colour, blue, said with
  its square, as the reader and the tree name it.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 273.0 | The spec (GAME_SPEC §13.18's second part, D29), this TDD | Done (1dc74695) |
| 273.1 | The names: the list, its data and sources, `colour_name`; the source's own conditions | Done (a692ac22) |
| 273.2 | The colour reader; the readout's colour line; the item's value; D29's colour half | Done (b9da9792) |
| 273.3 | Every slider by the arrows; D29's slider half | Done (912e8617) |
| 273.4 | Readings said as they settle | Done (de821f35) |
| 273.5 | A person's pace by keys: the colour said | Done (02804f41) |
| 273.6 | Docs, the gate, the pre-land, the user's sign-off | In progress |

Every digest, record and session as it was: the reader reads the scene, never the lab; the readout gains a line.

## Open

- **Names by the nearest centroid**, not by SP 440's block borders (drawn in Munsell space): near a border a colour may
  take its neighbour's name. D29 allows the neighbour there. The borders would need the Munsell inverse of every
  reading.
- **A colourless solution is named as the pass draws it**: the thiosulfate's jar, "blue, lightness 86", within the
  eye's difference of its disc's truth (D29); permanganate and iodine at their middles, "red, lightness 25". Why the
  pass draws them so (the glass, the room's light, the depth) is the renderer's, not the names'.
- **Only vessels are read**: a lamp's flame, a wire or a strip of paper is not named. A later part, with the drags'
  remaining twins (wiring, the plunger) and larger ports.
- **The pour panel's slider** steps by the arrows by the same code as the others; no test presses it.
- **A reader that is settled stays so** while its scene holds still; a colour changing slowly under it (a titration's
  end) gives its new name at the next read, said once it holds.
