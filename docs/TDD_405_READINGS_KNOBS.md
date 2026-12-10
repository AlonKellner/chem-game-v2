# TDD 405: the readings' own knobs (Stage 405)

The roadmap's T-KNOB-2, part 5 (R-KNOB-1; `docs/roadmap/FEATURE_KNOBS.md` I1, `docs/roadmap/research/R5_knobs.md`).
The design's I1 is one knob, "readings", with parts a-g. The user's choices (2026-12-10):

- six knobs, one per part a-f (g, repeatability, waits for an instrument with a noise of its own, T-TOOL-1);
- a seventh tab in the knobs' panels, "readings";
- a new preset, "perfect instruments", and "textbook ideal" holds them too.

**Bit:** a lab with none of them set is as it was. Every digest, golden record and session is unchanged. The textbook
preset gains six knobs, so each experiment's shares are measured again.

| Phase | What | Status |
|---|---|---|
| 405.1 | The catalogue: six knobs (I1a-f), kind "observation", group "readings"; the presets | Done |
| 405.2 | The lab: each reading's draw and resolution by its item's knob; a thermometer's lag; a mark's true volume; a hand's miss; the spectrophotometer's wavelength; the stated uncertainty | Done |
| 405.3 | The screen: the seventh tab (both panels' tabs narrower); the readout's places | Done |
| 405.4 | Shares measured again on the runners; the user's look | |

## 1. The six knobs

Each is resolved on the item whose instrument reads, as any knob is: its own, its area's, the bench's, on.

| Id | Code | Off | On which item |
|---|---|---|---|
| `reading.error` | I1a | each instrument's offset nought: thermometer, pH, conductivity, pressure gauge, a balance's linearity, a multimeter's volts and amps, a supply's output at its setting and its read-back | the vessel; the balance, meter, supply |
| `reading.resolution` | I1b | no rounding: a display's last digit, a scale's tenth of a division, a beaker's marks, a syringe's half division, absorbance's 0.001 | the vessel; the balance, meter, supply, spectrophotometer |
| `reading.lag` | I1c | a vessel's thermometer at its contents' temperature each step | the vessel |
| `reading.tolerance` | I1d | a mark's true volume its nominal; a scale's and the marks' error nought (their print with them) | the vessel |
| `reading.wavelength` | I1e | the light measured at the wavelength set | the spectrophotometer |
| `reading.hand` | I1f | an "about" pour or tip exactly what was aimed at | the vessel poured or tipped from |

Two helpers carry them (`lab_impl.hpp`): `drawn(item, knob, key)`, a reading's share of the seed or nought, and
`digits(item, resolution)`, its resolution or nought. `instruments::rounded` already took a resolution of nought as
"every digit"; the readings that round inside (`conductivity_reading`, `volts_reading`, `amps_reading`, `display_g`,
`spectro::reading`) take a flag or a model with a resolution of nought.

- **A hand's count kept.** With I1f off the hand's count still goes on, so the next miss (another vessel's) is drawn
  as it would have been: one knob set does not reshuffle the rest of the bench.
- **The world's and the screen's.** I1a and I1b change what the instruments read, nothing else. I1c sets the saved
  `read_kelvin` to the truth each step (with the bench's rule "instruments"; under "truth" nothing follows a lag).
  I1d (what a pipette holds at its mark), I1e (the light measured) and I1f (what is poured) are the world's under
  either rule, as their errors were.
- **The rule stays.** "readings: truth" shows the truth itself; the knobs make what the instruments read it. The
  user chose this (2026-12-10): the rule is the screen's, the knobs the instruments'.

## 2. What is stated

`notebook.cpp` `stated` gives an instrument's error and resolution (GUM type B, §13.7). Now its error is nought where
the item's offsets are (I1a; a glass's scale or marks by I1d) and its resolution where it reads every digit (I1b). A
colorimeter's and a mercury thermometer's are an eye's, as they were.

## 3. The screen

- The group "readings" is the sixth (`KNOB_GROUPS` 6), so the settings and the inspector have seven tabs with the
  presets'. The settings' tabs are 82 px from x+392 (the scope's three buttons narrower before them), font 14; the
  inspector's 68 px, 72 apart.
- Where a reading is every digit, the readout shows two places more (a thermometer 0.001 C, a pH meter 0.0001, a
  syringe, a burette, a cylinder, a beaker's marks, a balance, a multimeter, a supply, absorbance). Glass that is
  true says "(true)" where it said "(class A, +-...)". The seven-segment displays (a balance's, a meter's) keep their
  digits: they are pictures of the display.

## Tests

`native/tests/game/test_knobs_i1.cpp`: the catalogue and the presets; perfect instruments read the truth whatever the
seed (two seeds the same; on, apart); each of I1a, I1b, I1c alone; I1d on a pipette (its mark 25 mL, filled to it) and
a cylinder; I1f on a jar (the tip exact, the next pour's miss as it was); the stated uncertainty, saved and loaded;
the plating bench's multimeter to every digit; the spectrophotometer the same under two seeds; the readout's places.
`test_knobs.cpp`: a code I is an observation, of the readings' group. `test_settings.cpp`: seven tabs inside the
panel.

## Open

- I1g, repeatability, with T-TOOL-1; V2, the rest of T-KNOB-2.
