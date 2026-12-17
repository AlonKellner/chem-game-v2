# TDD 523: A Bunsen's gas and air apart (Stage 523; T-BURN-4)

## 1. The request

`docs/roadmap/BURNERS.md` T-BURN-4 (R-BURN-3; the track approved 2026-12-14, this stage taken 2026-12-15: "then start
T-BURN-4"). One slider opened a Bunsen's gas and its air together, so its flame was one of a line: small and yellow to
large and blue. A real burner's tap and collar give the other two corners: a large yellow flame and a small blue one.
No record moves: what names no collar is the burner it was.

## 2. What was read (2026-12-15)

| What | Source | Read as |
|---|---|---|
| The air a burner's jet draws in as its gas is turned | Berry, Brumbaugh, Moulton and Shawn, NBS Technologic Paper 193 (1921), pp. 25 to 28 | the law and its three worked examples, from NIST's scan |
| The air by an air shutter's open area | the same, Table 12 | read, not used: one burner's |

**What it says.** The gas stream's momentum over the mixture's is one number for a burner at a shutter's setting. So a
jet throttled before its orifice keeps its air a volume of gas (3.00 at 4 and at 2 inches of water), and the collar
alone sets the mixture. An orifice narrowed at full pressure (a needle valve) draws in more as it closes (3.72): not
modelled, the game's tap being the bench's.

## 3. The design

- **The valve is the gas, the collar the air**: the primary air is 0.85 of what the gas needs times the collar's
  opening. `Item::collar` under 0 is a collar not turned: its air goes with its valve. It is saved only when set, so an
  old save, its digest and every journal are the bytes they were.
- **Heat by both.** The gas sets what is burned. The air sets the light it sends out (0.12 of it shut, 0.045 open) and the
  speed its mixture leaves at; what stands over it takes its share of the rest by the same law (§7).
- **The drawn flame's fields.** The plan was a grid of gas and air. The ladder already solved is that grid's diagonal, so
  two sides are added instead: the same airs with the least gas, and with the gas wide open, each under the line's four
  floors (14 columns, 70 rungs). A point is read between the line and a side. On the diagonal nothing changes, to the
  bit, and none of its 44 rungs is solved again (Stage 481's keys: the sides' own code lies outside the solver's source).
- **The screen**: a second slider under the first, "air", and a button, "with gas". Both by the arrows, typed and read
  out.

## 4. Phases

| Phase | What | Done |
|---|---|---|
| 0 | The source, the sides, the solver's keys | yes |
| 1 | The lab: command, view, state, schema, conditions, recorder | yes |
| 2 | The screen | yes |
| 3 | The fields solved on the runners | yes |
| 4 | Tests (`test_collar.cpp`, the slider's in `test_a11y_colour.cpp`, the generator's self-test) | yes |

## 5. What was found

- **Heat.** A cold 250 mL beaker over the gas wide open (951 W): 404 W into it and 43 W of light with the air open, 336
  and 114 W with it shut. A sixth less, not a half: a yellow flame's fault is its soot (T-BURN-7), not its heat.
- **The flame.** Its gas sets its height at every air, the air its soot and its inner cone. Wide open in both its hot gas
  ends 220 mm up, with a cone and no soot; its air shut, its soot ends 390 mm up, with no cone. At the least gas 54 mm,
  and 107 mm of soot.
- **A flame was cut off flat.** The solver's box ended at 48 bore radii (312 mm): enough for every flame of the line,
  too low for four of the wide-open side's, its air under a half. Seen in the pictures, not by a test of the fields: no
  number was wrong. That side's box is 96 radii (`most_high`), in its own rungs' keys alone.
- **Two sides are enough.** Ten points half-way between the line and a side were solved (free) and held to what is read
  there. Where the mixture burns, the height is within 3 % at eight of them and 9 % at the other two. The soot's light is
  within 27 %, its tip up to a fifth low: half-way open with the air shut, 258 mm read where 285 is solved.
- **Dark specks by a flame's corners** under a flask (the user's, 2026-12-16; since Stage 320). A flame under a floor is
  mixed from two solved gaps, as `a + t (b - a)` in floats. Where one is bright and the next all but dark, `b` is lost in
  the difference: the cell's mean came out 0 and its puff's harmonics (some 1e-11) did not. The pass draws a puff as its
  column over its mean, so those pixels were some -1e6 of red and 1e6 of blue, shown black or cyan, in and out with the
  puff. 164 of 1,560 valves and gaps tried had such a cell; with a valve at 0.3 and the flask at 0.30 to 0.45 of the free
  flame, 12 to 52 pixels showed it. Each is mixed by its own share now, in doubles: nothing is lost, and Stage 498's bound (a
  harmonic within twice its mean) holds of every mix as of every rung. No shader changed. Held by
  `test_flame_flicker.cpp`. Looked at and not it: the shimmer (it moves the wall's lines, no more), a pixel's
  corrections, single precision, a valve or a flask moved in mid-puff. (Bright blue light is drawn deeper than the pale wall
  where the room is dim, by Stage 82's choice: hue kept, scaled to the display.)
- **Cost.** 70 rungs more, some 6 MB of the program (a rung is 86 kB).

## 6. Open

- **A sooty flame's tip** is read up to a fifth low between the line and the gas wide open. T-BURN-6 (soot modelled)
  solves these again; a side half-way would be 35 rungs, 3 MB.
- **No limits** (T-BURN-5): little gas with its air wide open would strike back down a real burner's barrel, and a full
  one may lift off. Here each burns on.
- **The collar is turned by hand**: no controller or signal is rigged to it.
- **Its percent is of the air it lets in**, not of its holes' area.
- **A weaker burner's flame is drawn full size** (T-BURN-8).
