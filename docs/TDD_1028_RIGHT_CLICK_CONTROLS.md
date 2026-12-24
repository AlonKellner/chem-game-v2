# Stage 1028: the right button brings up the chosen item's controls

## 1. Why

Playtest (2026-12-23, on main 33f545248) found three tutorial steps where three of three players stopped for good:
standard_addition step 2 and job step 2 ("Right-click the spectrophotometer and drag its wavelength to 460 nm"), and
henry step 3 ("Right-click the CO2 syringe, then click lock plunger in the column on the right"). The right button chose
the item, as it has since Stage 27, but its controls are in the details panel, shut since Stage 679 (the booknotes), and
nothing pointed at them. The tutorials' own plays passed (a play's locate opens a shut panel by its booknote), so no
gate saw it. In the same round: a chosen report answer read in the element tree the same as one not chosen ("Nothing on
the screen changed": clicked again, and undone; two players stopped there), and a vessel clicked onto a gas burner, or
set on its square, was refused with no word of how a vessel is heated (one player never heated anything).

## 2. What changes

| | Before | Now |
|---|---|---|
| The right button on an item on the bench | chooses it; its controls in the shut details | chooses it and pins the details open (as a press on its booknote does): its controls on the screen |
| A report's chosen answer | filled a blue no toggle uses; read without `On` in the element tree | filled as every toggle on (`BUTTON_ON`); read `On` |
| A vessel clicked onto a gas burner | `"burner" takes nothing` | the same, and "To heat a vessel, pick up the burner and click it onto the vessel: it goes under it, on a stand." |
| A vessel set on a burner's square | `"burner" stands there` | the same, and the sentence above |
| A burner in hand refused by a strict step (`Not now`) | the step's text | the step's text, and the sentence above |

## 3. Tests (`native/tests/game/test_right_controls.cpp`)

- standard_addition, opened from the menu with its tutorial strict, step 1 by its own gestures; step 2 as a person does
  it: the pointer glides to the spectrophotometer, right-clicks, and finds its wavelength's slider only where the screen
  shows it (never brought into sight by a helper); pressed, dragged along to 460 nm over 45 frames, let go: the
  wavelength moves toward 460 every frame, ends at 460, and the step passes. On main it fails: no slider on the screen
  after the right-click.
- henry, strict, step 1 by its own gestures, step 2 waited on (its plunger at rest); step 3 as a person does it: the CO2
  syringe right-clicked, its "lock plunger" found where the screen shows it, clicked: the step passes.
- oil_and_water's report: an answer clicked reads `On`, its neighbour not; clicked again, off.
- manometer, free: its empty flask taken off its burner, then carried by clicks onto it: refused with how to heat it.

All four fail on main (run 51424349108): no slider and no lock on the screen after the right-click; the chosen answer
not `On`; "\"burner\" takes nothing" and no more.

## 3a. After the sign-off: what the train found (2026-12-24)

| Found | What it was | What changes |
|---|---|---|
| `verify_golden.spectra` strict, step 6 "Not now" | the viewer's details, opened by the right button at step 5, lay over the mercury lamp; the strict player's pointer jumped onto the lamp inside them and pressed the panel | the strict player (`lab::tap`): a hand comes to an item first, and where it finds itself in a panel it leaves the panels and comes back (as its valves already did); no gesture added |
| with Stage 1054, `a11y_gaps.3` (galvanic_cell) | the details the right button opens drew rows the element tree did not tell (the multimeter's leads and ranges, the world's totals) | the tree tells every row the details read: one region, `readout:rows`, its value the rows in order, located at the details' region; the gaps it mends in the other tutorials' lists taken out (they only fall) |
| `booknotes.7` (Stage 679's test: "the debug view keeps the details open") | it said: after `tap item:burner` and the pointer moved away, the burner's valve is not on the screen. 1028's design holds the right button's details open until the pointer has been in them or a press falls elsewhere, so the pointer moved away leaves them open | it says now: after the tap and the pointer away, the valve is on the screen (held); a press elsewhere shuts them; then the debug view keeps them open, as before. What the test is about (the debug view) is unchanged |

## 4. Left for the next stage

The "screen tells the truth" stage (Playtest rounds 3 and 4): a taken square in a strict place step answers "Not now"
not "X stands there"; wrong names in the element tree; a flame's colour named in text; the demo's burner below the
view; and a word when a vessel stands too far above a flame to be heated.
