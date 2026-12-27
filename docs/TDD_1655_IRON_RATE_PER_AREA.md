# Stage 1655: iron rusts at the rate its text says (fix forward of Stage 890)

Watch's review of Stage 890 after its land (2026-12-27), ordered by the inbox before anything else: a text that says what
the model does not do is an honesty fault.

## The fault

NISTIR 90-4266 (Escalante, Oka and Bertocci 1990, Fig. 15, p. 29) measured 7.6 to 10 uA/cm2 for steel in still aerated
salt water at 23 C: the whole rate, oxygen's way to the metal included. Stage 890 took its middle, 8.8, for the
surface's step alone (`iron_rusts`'s prefactor), and the surface law (`rate_surface.cpp`) puts oxygen's way in series
with it again: transport counted twice. Its test ("measured: iron rusts at NISTIR 90-4266's rate") multiplied the
constant back out, and the day-long case asked only for more than 0.1 umol: nothing held the rate the game gives.

## Measured (main 438f6775d)

The new test, `measured: a lump of iron in still aerated water at 23 C loses iron per area at NISTIR 90-4266's rate`:
the 2.8 g lump (0.05 mol, one piece) of `test_rusting.cpp` in 100 g of water under air, a day at 20 s steps; its loss over
the area of its sphere, 2 F a mol of iron: 3.58 umol a day from 2.42 cm2, **3.30 uA/cm2, 0.038 mm a year**. It fails on
main (7.6 to 10).

## Why no mend here

In still water the kernel brings oxygen to a grain by diffusion alone (Sherwood 2: a sphere at rest, Stage 57), which on
this lump allows some 5 uA/cm2 by itself (Watch's figure, not measured here), already under the measured 7.6: a larger
surface constant cannot reach the band. The measured plate's water was "still", yet it convects; no sourced law for
the convection in still water of a corroding piece is at hand (the oxygen it takes barely changes the water's density).
So the texts say what the model gives:

- `data/reactions.json` (`iron_rusts`' explain): some 0.04 mm a year here, about 0.1 measured.
- `data/simplifications.json` (`iron_rusting`'s error): the whole rate taken for the surface's step, transport counted
  twice; 3.3 uA/cm2 and 0.038 mm a year on the lump, under half the measured.
- `CHANGELOG.md`, Stage 890's entry: 0.04 mm a year, the measured 0.1.
- `data/sources.json`: the constant's entry names the new test.

The user's word (2026-12-27, through the inbox): "Iron rust known-wrong: recommendation approved". The test's lower bound
is warned, not held (`iron_rust_still_water_diffusion`, owner Pack), until a sourced law of transport in still water
(natural convection at a corroding surface) or a source for the surface step apart from transport.

## Also

- `docs/TDD_890_IRON_RUSTS.md`: `test_over_brim.cpp`'s pour 0.86 to 0.8 said (Stage 830's, a timing of the test).
- Puzzles 27 and 41's text (the dish to cool before the next drops) is Puzzle's; Watch told them.
- No behaviour changes: no record moves.

## The pace Stage 890 left owed (the inbox's word, requests 1801/1802 and q1812, 2026-12-27)

Stage 890's dissolved oxygen is a new species that every solve in these experiments carries. Its cost is owed here, each
row naming 890 apart from the older debt it sits beside. Measured on this branch with `make pace-work` (the Mac):

| experiment | read | record | measured | ratio | the inbox's limit |
|---|---|---|---|---|---|
| ammine | work_most | 10 238 M | 13 286 M | 1.30 | 1.33 |
| ammine | x100 work_most | 9 586 M | 12 683 M | 1.32 | 1.33 |
| rates | x100 work_most | 357.1 M | 442.0 M | 1.24 | 1.27 |
| rates | x100 work_all | 5 746 M | 7 265 M | 1.26 | 1.27 |
| specific_heat | x100 work_most | 623.2 M (owed) | 656 M, set | 1.05 | 656 M, under 1049's debt |

The ammine row goes into its open debt (Stage 1345's, which already raised its steps). The rates row is a new debt,
"since Stage 890; Pack owes the fix". specific_heat's is the figure the inbox set: main read 653.3, 653.9 and 654.5 M
over its last three holds, so 654.5 M would keep ringing.

## The boiling layers, known wrong since Stage 890 (the user, 2026-12-27 17:27 UTC, via the Judge)

`lab_tests.layers_boil.1` and `lab_tests.layers_boil_user.3` have failed on main since Stage 890. They are marked
`doctest::may_fail`, each with its row in `native/tests/known_wrongs.json` (owner Pack), until a sourced law for what a
bubble stream stirs across a density step. Their limits are untouched. Traced on main just before 890, with only 890's
data added:

- The cause is any dissolved air gas. Adding `oxygen_aq` alone fails the test, and so does a dummy dissolved N2; a dummy
  solid passes. The air's gas reaches the lower layer through the upper one: 2.0 to 3.2 umol between 87 and 99.5 C,
  before any gas crosses the interface.
- With it, the lower layer reaches its bubble point some 1.5 K under its boiling point. Its O2 bubbles carry about 20
  times their volume of steam, and the gas crossing the interface rises from 1e-8 to 1.6e-5 mol per 300 frames.
- Stage 1192 spends 0.2 of the bubbles' work (Linden's stirrer share) at the interface. Across a step of about
  10 kg/m3 that exchanges some 35 times the gas volume: about 17 mL per 200 frames. That cools the lower layer by about
  2 K per 200 frames and brings the upper layer's O2 down faster than the bubbles strip it. The lower layer stalls near
  99.5 C and the two overturn at frame 7920, before it boils.
- With only that bubble exchange held off, the test passes: the lower layer boils at frame 6887, as before 890 (6889).
  Before 890 the same mixing began at true boiling, and the test ended five seconds later.
- Stage 1666 (branch `stage-1666`, not landed) tried two paths: Darwin's drift (half the gas volume crosses with the
  bubbles), and the rest of the work stirring by Deardorff, Willis and Stockton's step law. The stirring path still
  exchanged about 35 times the drift at Ri* of about 6, and the layers merged at frame 7740.
- What would mend it: a measured share of a sparse bubble stream's work that reaches the step, rather than dying in the
  bubbles' wakes. Chen and Cardoso 2000 (Chem. Eng. Sci. 55, 2585), not yet read, is the closest source.
