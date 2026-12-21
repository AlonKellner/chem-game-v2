# TDD 669: a wall's deposit at its face's temperature (Stage 669)

The user, at a look at Stage 661 (through the inbox, 2026-12-21): "When freezing_point starts, there's a strange
transparent band going through the ice pile." The inbox approved the fix (2026-12-21): each face's deposit reads its own
surface temperature (the drop across the glass), one law for every face, and no smoothing in the drawing.
Coordinated with Haze's Stage 670 (each face gives back what lies on its own side), which changes another line of the
same function (`gives`); the two compose, either rebased on the other.

## 1. The cause

The band is not the ice pile. The pile stands still in the lab's state through its first ten minutes: one stratum,
120 cm³ at slope 0.7, nothing off its floor, nothing afloat. The band is the frost and dew on the bath's outside glass.

- The bath (crushed ice and its meltwater at 0 °C) holds its glass within thousandths of a degree of 0 °C: its profile
  read −0.001 to +0.005 °C at the first step.
- A vapour deposits as the pair whose saturation is the lower at the wall's temperature (Stage 441): frost under 0 °C,
  dew over it, at each of a wall's 32 knots by its own temperature (Stage 591). At 0 °C that is a knife edge.
- At the first step knots 0 to 20 and the dry wall's took frost, white; knots 21 and 22 (6.3 to 6.9 cm, just under the
  split at 7.03 cm) took almost none (1.3e-10 mol against 5e-8), dew alone, clear. That clear stripe across frosted
  glass is the band, at the picture's height to a row of pixels. The frost sublimed by some 8 s; then the dew grew all
  up the wall, drawn as its drops (vertical streaks, 20 s to a few minutes), smooth once they merged (10 minutes).
- Beside it, the knot across the split (knot 23) took half its neighbours' deposit: its stretch was cut at the split,
  half of it in no face, though a knot is wholly one ring's (by its middle).

The physics left out: a wall's glass is one temperature through its thickness, and its face met the vapour at its
middle's. A real beaker of iced water in a 20 °C room has its outside face warmer than its inside by the drop across
the glass, Biot h (t/2) / k ≈ 10 × 0.001 / 1 ≈ 0.01 of the 20 K: about 0.2 °C. It sweats from the first second and
frosts only with salt.

## 2. The law

A face's temperature, as a vapour meets it: its glass's there (its cell's, or its knot's) moved toward its gas's by
s = h (t/2) / (k + h (t/2)), half the glass (t/2 over its conductivity) and the gas's film (1/h) in series, as the heat
through the face already crosses them (`across` in `set_walls`). One law for every face, inside and outside: the room's
faces, a vessel's own gas over its contents, what it faces standing in another.

- **Kernel**: `Edge::surface` (s; 0 as before), set with the face's `deposit` (`World::set_deposit(edge, deposit,
  surface)`, refused outside [0, 1)). `deposit_on_walls` reads each entry's wall at its face. What a face gives back still
  carries its cell's own temperature (the cell is of one). WD1 holds the face to its saturation at the temperature it
  reported, now its face's.
- **Lab**: `surface_of(h A, A, half)`: h a face's h A over its area (a contact's dry stretches, a facing's gas, a ring's
  outside), half its glass's `half_glass` (none with H3 off: its glass of no resistance, s = 0).
- **A knot across the split** is taken whole by the face whose ring owns it (`set_knots`' `read`): where a face's stretch
  ends at its ring's split the knot's own edge stands for it.

## 3. Tests

| Test | What it holds |
|---|---|
| `freezing: a beaker of crushed ice and its meltwater sweats on its outside, evenly up its wall, and never frosts ... (Stage 669)` | freezing_point's bath, 20 half-seconds: no frost on its outside; the dew at each knot (but the floor's corner) within 1.1 of every other (1.083: knot 1) |
| `freezing: with salt the bath's outside frosts ... (Stage 669)` | the salted bath at −26 °C frosts on its outside (1.7 mmol) |

Before the change the first fails: frost on 21 knots and none on two.

## 4. Records

To be written from the golden check.

## 5. Pictures

freezing_point at 16x on the bath (`build/play_band2.json`, the strict mode off so the clock runs): at 6 s the band
is gone (before: a clear stripe 6.5 to 7.0 cm); from 6 s to some 3 minutes the dew's drops stand all up the wall as
fine vertical streaks, merging by 10 minutes. The streaks are the user's to judge by eye (the inbox).
