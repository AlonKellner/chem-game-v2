# TDD 633: a spill told once, and dumas's bath under its brim (Stage 633)

GAME_SPEC §13.4 (notices: "A vessel running over its brim"), §11 "Over the brim". The inbox's, on the user's behalf
(2026-12-20): dumas's boiling bath ran over its brim 600 times and more; find whether its fill, its boiling level or the
warning, and take dumas's SM1 row 12 (out of the bath) with it.

## 1. Why

Played through, dumas's bath said "bath ran over its brim" 482 times and the tray "0.06 g spilled onto the floor" 427
times, a pair every 1.2 to 1.7 s from 470 s to 986 s of the lab's clock.

## 2. Found

- **Not its boiling.** The bath first boils at 967 s; it ran over from 470 s, at 60 °C.
- **Its fill.** A 1000 mL beaker (ISO 3819: 105 mm by 145 mm) holds 1157 mL to its brim. 800 mL of water and the 250 mL
  conical flask standing in it came to some 12 mL (1.5 mm) under it at 20 °C. Water from 20 °C to 96 °C takes 3.9 %
  more room: what came over is what it expanded by (60 to 96 °C: 2.2 % of 800 mL, 18 mL; the bath lost 18.3 g by 916 s).
- **The warning, a drop at a time.** Slower than a stream, what comes over a brim gathers and leaves as drops, each a
  bead down the wall (Stage 264). The warning was told "for as long as some is on its wall": each bead ran off before the
  next drop left, so each drop was a spill begun again, and the tray's warning (silent while a wall is wet) took each
  bead as it landed.

## 3. What changed

- **A spill is one while what comes over follows what was on its wall within `SPILL_APART_S`** (60 s, a design number:
  past `RIM_DROP_S`, the longest a drop is on a rim, and a bead's run down a wall). Each vessel keeps the clock as
  something was last on its wall (`coat_wet_last`, saved, not digested: the notices alone read it); its warning is told
  where it has been dry so long, and the tray says nothing while any vessel's spill goes on. dumas at 800 mL: one warning,
  none from the tray.
- **dumas's bath 750 mL.** 31 mL (4 mm) under its brim at 100 °C with the flask in it; the flask's body under its water as
  before. Nothing runs over.

Tried: 700 mL. It does not run over either, but the flask, cooling out of the bath, then shows a speck of condensate
coming and going every 6 to 10 s (ten "appeared" and "used up" notices each for its water and acetone; the notices'
1 mg and 0.1 mg already apart): the wall's dew at its edge, a cycle of its own. At 750 mL and 800 mL the flask's cooling
does not cross it. Told to the inbox: on Haze's list after Stage 591, which makes the wall's dew again.

## 4. Measured

| | 800 mL (before) | 750 mL |
|---|---|---|
| "bath ran over its brim" | 482 | 0 |
| "spilled onto the floor" | 427 | 0 |
| the bath's water at step 9's end | 778.55 g | 749.03 g |
| the unknown's molar mass (the report) | 45.54206 g/mol | 45.54202 g/mol |
| the vapour's temperature (step 11) | 98.0003 °C | 98.0000 °C |
| steps (pace) | 4225 | 3982 |
| slowest minute (steps) | 586 | 305 |

dumas's record made again: its readings beyond their resolution are the bath's water (5000 resolutions: 50 g less) and
the spill warnings gone, listed for the user (`make approvals`). No other experiment's record moves (the field is not
digested).

## 5. SM1 row 12 (out of the bath)

Not the spill. The walk's pictures (runner run 50664260199): as the flask is dragged out of the bath it leaves it in one
frame, its stopper a moment where it was; the bath's row (10.3 by eye, 4 tiles) is its water as the flask leaves it at
once, the lab holding the flask in the bath until the drop. On the 750 mL bath the flask's row is 31 tiles where 15 (61.6
by eye where 94: less water about it as it goes), and six rows of the record are gone (steps 2, 3 twice, 7, 11, 14). The
user's choice (inbox question 63, 2026-12-20): the record made so (`make smooth-record ID=dumas APPROVED=1`), row 12
standing.

## Open

- **Lifting a vessel out of another** (dumas's SM1 row 12): the level falling as it rises, the vessel carried, not gone
  at once. The carry family's (Stages 547, 578), Artifact's, after Stages 621 and 612 (the user, inbox question 63).
- **The wall's dew at its edge** (700 mL above): Haze's, after Stage 591.

## 6. Phases

| Phase | What | State |
|---|---|---|
| A | The cause: the fill, the warning a drop at a time | done |
| B | One spill told once (a lab test), dumas's bath 750 mL | done |
| C | Row 12 (standing: the carry family's); records (verify, pace, times, shares, smooth) | done |
| D | The inbox's sign-off | done (request 69) |
