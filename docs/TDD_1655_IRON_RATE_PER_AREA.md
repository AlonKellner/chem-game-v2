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
