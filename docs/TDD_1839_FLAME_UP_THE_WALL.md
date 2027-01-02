# TDD 1839: a flame heats the wall it washes, not the floor alone

Working note, written before any number of the mend (limits first).

## What was wrong
An 18 mL tube with water cracks the moment its flame goes off (ledger 1798009349): `tube_hot cracked at 41.5 s (the heat
through its glass)`, sealed or open, from 60 to 101 C, 25, 35 and 45 g. `set_burner` works out what the flame gives by all the
outside it washes (`flame::reached_m2`: floor and wall, falling along the wall as (1 + s / D)^-fall), and then puts the whole of
it through the floor's edge (`heats`). A tube's floor is a few cm2 under a flame as wide as itself: its flux is many times what
the same flame gives a beaker's.

## The law
Each ring takes its part of what the flame gives, by `taken_share`'s own law along the way the gas goes: it has cooled by what it
gave below, so a length takes `e^-n(to its foot) - e^-n(to its top)`, `n = h m2 / C`. One law for every vessel, gas and spirit
burners alike, no case for tubes.

The crack law is touched in one place, which this note said at first it would not be: the strain of a heat *through* the glass
was read as if its profile had settled at once. It comes in over the slab's own time now (`t2 / pi2 a`, 1.7 s for 3.2 mm),
the time the law already let a sudden contact fade by.

A wall the flame's gas covers does not touch the room's air: it loses no heat to it by convection there, and radiates as it did
(`outside_of`'s `covered`: what the gas has left of its heat along the ring, so it goes to nothing as a flame dies or has given
all). Before, a washed wall paid its whole loss to a 20 C room through gas at some 1800 C.

Stage 946 (`stage-946`, never landed) had the same two: the heat shared over the rings, and no convective loss where the flame stands. It stood on Stage 924's
round floors, which are not in this one: a round floor's own loss from its underside is to be read again after the land.

## Porcelain hot (the inbox, 2290: A, a declared stand-in)
This search began because a lesson was lost: with the heat up the whole wall, `magnesium_oxide`'s crucible held 633 to 657 C, its
magnesium no longer flared, and the lesson took 10584 s. As much heat went in as on main (some 125 W at a wall of 950 K); the
floor was cooler and the brim hotter. What was wrong was how it cools: porcelain radiated at 0.92 at every temperature, a number
measured at 20 C only. A silicate glaze is black in the far infrared and less so in the near, so its total emittance falls as it
grows hot. Nothing was found that measures it for porcelain, so its glaze takes the game's glass's fall (Lienhard's Pyrex: 0.74 at
540 C and above). The bare 30 mL crucible over the lesson's burner, full on, settled:

| | its floor | its brim | the lesson |
|---|---|---|---|
| main | 800 C | 443 C | 2757 s, 6336 steps |
| this stage, 0.92 | 678 C | 594 C | 10584 s |
| **0.74 at 540 C, as the glass (taken)** | 718 C | 634 C | 2857 s, 6484 steps |
| 0.60 at 600 C, tried to see the effect | 758 C | 674 C | 2664 s |
| 0.50 at 600 C, the same | 793 C | 709 C | 2650 s |

(The taken row's two temperatures were read with the fall ending at 600 C, not 540.) No measured temperature of a porcelain crucible
over a burner was found: Kolthoff and Sandell say only that it is "considerably lower" than platinum's 1000 C.

## One link from a ring to its flame
A wall's ring had two edges to the gas under it once the flame washed it: this stage's, and the one soot lies on. A lab saved and
loaded took them in another order and went on to another digest. A ring has one now, heat and soot both, and a vessel taken off
its flame keeps none.

## What was set to the floor's real heat
A limit moved nowhere here; a time, a valve or a place did. The floor is cooler than it was and the wall hotter.

| | was | now | why |
|---|---|---|---|
| lesson `oxygen_chlorate`, its gentle flame | a quarter | a tenth | the bed is hotter for the same valve: part of the chlorate went to perchlorate, which keeps its oxygen. At a tenth 38.89 % found, main 38.90, truth 39.17 |
| lesson `quota`, its boil watched | at 600x | at 60x, its cooling at 600x | the free player looks each 200 s at 600x: the slower boil went from 13 g to dry between two looks, and a beaker boiled dry cracks, on main too |
| puzzle 80 `copper_round`, its dust burned | 15 min | 30 min, its words too | 1.28 g of oxide at 15 min, 1.48 at 30; main 1.50 at 15. The quarter of an hour more is 15 s of waiting at 60x |
| `test_puzzles_1760` (62b), dry burning | 900 s | 1800 s | its floor some 590 C, not 660 |
| `test_puzzles_1762` (59), the boiled rinse | tipped | poured, then tipped | it boils slower; grains in liquid are poured |
| `test_soot`, its rings read | minute 10 | minute 3 | the flame heats its side: the rim burns clean too, in time |
| `test_crucible_lab`, the lid off | 10 s | a minute, the most burned in any 10 s | its floor some 740 C, not 790: the ribbon smoulders before it flares (134 mg; the limit 30); its nitride is read from a run with ten seconds, as before. Ten seconds open now leave 31 % of the magnesium (main under 5 %), a minute 0.03 %: the lid must stay off longer, as the lesson has it |

## The bubbles' end drawn at the surface
The user's save, boiled under this flame, rises faster in its first two seconds, and the picture's bubbles ended 0.07 mm under the surface (the limit,
Stage 1357: 0.02 mm). The drawn end was held until its change would be seen (Stage 553). Bubbles that reach the surface are held to it now within
0.015 mm. The case is as it was, from its first frame: 3600 frames, none short.

## Limits, set before the numbers
- no crack at flame-off, at any valve, for every tube and beaker of the palette with water in it;
- dry and hot, then cold water, ordinary glass still cracks (TDD 714's own cases pass unedited);
- the heat the vessel takes in all is what it was (the shares sum to 1): heating times of a beaker, a flask and a tube reported,
  each moved reading listed;
- every puzzle and experiment on the runners before the ask.

## Numbers (18 mL tube, 50 and 250 mL beakers, 250 mL flask; valves 0.2, 0.65, 1; flame off at 60 and 90 C)

| | before | after |
|---|---|---|
| 18 rows, a tube with water | all crack (6 of them 4 to 9 s into the flame) | all whole |
| 24 rows, beakers and a flask with water | all whole | all whole |
| 7 rows, dry, 2 min in the flame | 3 tubes, the 250 mL beaker and the flask crack in it (2.8 to 48.5 s) | all whole in it |
| the same 7, cold water then poured in | crack | all crack ("a sudden cold on its hot glass") |
| a spirit lamp under 100 g of water: its heat's share into the water (the Open University's 0.557; the case's floor 0.336) | 0.425 | 0.407 |

- Times to 60 and 90 C, against before: a 250 mL beaker 4 to 11 % more, a 50 mL one 10 to 17 %, a flask 9 to 23 %, a tube about half.
- Warned in the flame: the tubes at 1.7 to 2.4 s, the 250 mL beaker and the flask at 11 to 12 s. The two dry 50 mL beakers never
  pass half of what cracks them, so nothing is said of them until the pour.

## Two wrong cuts on the way
- The floor's ring has its glass's edge too (`walls::rings_of`, 0 to the floor's thickness). The first cut gave that edge's flame to
  the ring over it, 1 mm tall in a dry vessel, and every dry one cracked at 0.1 s.
- The parts were first cut by area alone, as if the gas came to the top of the wall as hot as to the floor. The dry glass over the
  water took too much: the spirit lamp's share fell to 0.335, under its measured case's floor, and Stage 714's copper lump no
  longer cracked. Cut by the gas's own cooling both pass, unedited.

## Not shown by these
- A ring is read at its mean flux. A wet wall is one ring (about 7 cm of a tube); its foot takes more than its mean, and the model's
  three wall cells do not hold what the glass and a film spread there. For finer wall cells, later.
- Water boiled almost away cracks its glass, as on main: a 250 mL beaker at some 4 to 11 mL left (main 5 to 8), a tube at 1.6 mL
  (main 1.2), a 50 mL beaker never (on main at the full valve, at 1.1 mL). The dry glass over the water is hot and the wet is not.
- No source was read for how long an empty beaker lasts on a Bunsen.
- The share into the water is a little further from the Open University's than it was (0.407 of 0.557; 0.425 before).

## One limit is not met: a case of Stage 714's is changed
The limit above says TDD 714's own cases pass unedited. One does not: "a dry beaker heated on a full flame is warned of, then
cracks". It cracked at 48 s because all the flame went into its floor, no measured time. Now it is warned of at 7 s and is
whole at 180 s. The inbox ruled (2274, 2027-01-01, on the user's "too eager to break when I use a flame on it"): empty
glass on a flame is warned of, and cracks when something cold meets it. The case holds that now; every other case of
`test_shock.cpp` is as it was. What may be claimed: glass no longer cracks for the wrong reason; not that it is proven whole.
