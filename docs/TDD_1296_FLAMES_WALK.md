# Stage 1296: the flames walk after 1195

Main's full run on 5fe189cf4 (run 51700853492, job 159824498363) failed `lab_tests.flames.1`: the walk through the
flames experiment (`native/tests/game/test_flames.cpp`) read sodium 589, lithium 671, potassium 766, calcium "peak 766;
lines 423, 766", strontium 682, barium 514, and stopped at "Cu's band in the notebook": the viewer listed no lines. Stage
1195 (`docs/TDD_1195_FLAME_COLOURS.md`) had drawn the molecules' bands as their measured spectra and taken each resonance
line back by its own atoms. Its physics is kept; the lesson and the walk are mended.

## 1. The figures (each flame's glow at the burner's 2200 K, a loop's drop of 0.1 M, 2 umol; GitHub's runners)

| Flame | The viewer's peak (its glow there) | Lines listed (of the peak) |
|---|---|---|
| Na | 589 (196.7) | 589 |
| K | 770 (615.9) | 766 (0.74) |
| Ca, its chloride | 625 (5.10) | 423 (0.84) |
| Sr, its chloride | 682 (46.6) | 461 (0.14) |
| Ba, its chloride | 514 (34.4) | 554 (0.72), 611, 650, 706, 728, 745, 767 (the six brightest listed) |
| Cu (sulfate) | 546 (1.83) | none |
| Ca with K left at 0.005 umol | 766 (6.34) | 423, 766 |
| Ca with K left at 0.002 umol | 625 (5.10) | 423, 766 (0.50) |
| Ca with K left at 0.0005 umol | 625 (5.10) | 423, 766 (0.12) |

## 2. Copper: bands alone, right by the cited spectra

Copper's flame is its CuOH's (and a sulfate's drop carries no chloride). Its resonance lines (324.7, 327.4 nm) are under the
viewer's 380 nm. Its visible lines by Boltzmann's sum at 2200 K (the lines' data, `data/flame.json`): the 510.6 nm line,
its brightest there (its upper level 30 784 cm^-1), is 2.9e-6 of sodium's thin light a mole; all its visible atoms 4.4e-6.
At a drop that is some 0.002 in the glow against the bands' 0.79 at 510 nm: far under the viewer's rule for a line (three
times the light 3 nm to either side). Before 1195 the bands were 4 nm spikes at their peaks, so the viewer listed band
peaks as lines; read as the measured spectra they are, none stands out so. No line is right: Meyerriecks and Kosanke's
copper flame is CuOH's bands, its atoms "barely excited" as the lesson says. The walk now holds copper's peak at 546 and
that the viewer lists no lines.

## 3. Calcium's 766: potassium left from the last step, the lesson's clean flame too lax for the viewer

Calcium's own spectrum peaks at 625 (CaOH's band, CaCl's 621 beside it). The 766 is potassium: the step before calcium
waits until the flame holds under 0.005 umol (a four-hundredth of a drop; ln 400 of the 3 s fade, some 18 s), what the eye
calls clean. Potassium's lines, thin at that amount (none of their light taken back), put 6.34 in the 766 nanometre, over
calcium's 5.10 at 625. 1195 moved this: calcium's light, a 4 nm spike before, is now spread over its measured bands.

The lab is not wrong. The flame holds a drop's metal as long as its loop's salt lasts (`fade_s`, a 1/e of 3 s), each
element alike; a loop held in the flame after a potassium salt does go on giving potassium's lines to an instrument long
after the eye sees nothing (potassium's resonance doublet is among the strongest light a flame gives a mole, calcium's
monohydroxide's bands spread a weaker light over some 100 nm). In the game potassium's 766 nanometre gives 1268 a
micromole against calcium's band peak's 2.6, some 500 to 1. What was wrong is the lesson's clean flame: clean to the eye,
while the next step reads the viewer.

The mend, one rule for every "The flame clears": the flame is cleared to the viewer, under 0.0005 umol (a four-thousandth
of a drop, some 25 s). The number from the worst pair the lesson can meet: potassium's residue (the brightest light a mole
a drop leaves, its thin 766) under copper's peak (the faintest of the seven, 1.83): potassium at 0.0005 umol gives 0.63,
a third of copper's peak, an eighth of calcium's. Calcium's step already says a faint 766 may linger: it does, listed at
0.12 of the peak, as its text says. The unknowns, after the sodium and potassium mixture, are covered by the same rule.

## 4. The lesson (`data/tutorials/flames.json`)

- Every "The flame clears": its check under 0.0005 umol (was 0.005), its text "Wait until the flame is clean again, to the
  viewer as well as to your eye"; the first says why (a flame clean to the eye is not yet clean to the instrument; some
  twenty-five seconds), its check named "the flame clean, to the viewer too".
- Barium (1195 took its 553.5 nm line back to 0.08 of its thin light): the notebook step asked for the viewer's peak as
  "barium's own atomic line"; the peak is its green bands' (BaCl's 514 on BaOH's 513). The step now asks for that, says the
  554 among its lines is barium's own line, sharp but fainter (its atoms take its light back), and its play writes 514
  (was 554). Barium's why names barium chloride's bands at 514 and 524 beside its hydroxide's.
- Copper: its step says the viewer lists no sharp lines at all; its why, that its atoms' lines (325 and 327 nm in the
  ultraviolet, 510 to 522 nm in the green) are too faint to show.

Unchanged and still true: sodium's, lithium's and potassium's lines (the report's 589, 671, 766), calcium's 625 (its play's
figure), strontium's 682 and its report question (bands at 606 and 682), copper's 546 and its report question (the green
flame brightest at 546). Not 1195's, left as it was: the mixture's and the unknowns' texts name potassium's "766 and 770";
the viewer lists 766 alone (770's nanometre is not three times 767's, where half of 766's light lies), as before 1195.

## Tests

| Test (`native/tests/game/test_flames.cpp`) | Holds |
|---|---|
| experiment flames: followed with its own gestures, strict, ... (Stage 90) | now also: each band's peak the step's figure to the viewer's nanometre (625, 682, 514, 546); copper's flame lists no lines |

The walk's helpers read the viewer's readout once (`readout`), its lines where it lists any (`lines_in`) and its peak
(`peak_seen`).

## Records

`flames` (`bench/verify/flames.jsonl`, `bench/verify/flames.readings.jsonl`), made again on GitHub's runners (`make
verify-record ID=flames`, run 51705633486): its digests move from step 6, the first "The flame clears", on; the walk's
end from step 9843 to 13571 (each of the nine clears some 414 steps, 6.9 s, longer: ln 10 of the 3 s fade). 3396
readings moved, 23 beyond their resolution, listed for the user (`make approvals`): the open beakers' pH, some 0.035 lower
at the unknowns (5.566 to 5.531, 3.5 of its resolution), and their conductivity (3.3 of its), from the room's carbon
dioxide taken up and the water lost over the minute more the lesson now takes; every other reading within its resolution
(the most, a beaker's temperature, 0.08 of it).

Pace (`LOCAL=only REASON='records' make pace-hold ONLY=flames`): held, 1.016 of its record (the pace's run is the bench's
own, not the lesson's waits).

Time (`LOCAL=only REASON='records' make times-record ID=flames`): the person's run from about 16 to about 19 minutes
(325 to 383 s on the screen, the nine clears' waits; 660 to 754 s reading, the new words).
