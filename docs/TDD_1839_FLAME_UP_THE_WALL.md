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

## Open (2027-01-02)
- `magnesium_oxide`: the crucible holds 633 to 657 C where main's went on to 725, and the magnesium no longer flares (it oxidises
  slowly: 10584 s for 2757). Ignition in air is reported from 507 C (ribbon) to 650 C (commercial metal), by a search's summary
  of a 1952 AIME paper (onemine.org, "Ignition Temperatures of Magnesium and Magnesium Alloys"): NOT READ yet. If so, the lab's
  magnesium lights too late, and main's hotter crucible hid it. No measured temperature of a crucible over a Bunsen was found.
- The crucible's temperature is set by what it radiates, and porcelain's emittance is its 20 C one, 0.92, "held at a burner's
  temperatures" (DATA_SOURCES, "Porcelain": no measurement). A white ceramic's is usually less hot, which would leave it hotter.
  Lead, not read: total emissivities of kiln materials, 200 to 1200 C (SPIE, Moldenhauer). Unchanged until a measured one is read.
- Settings that no longer fitted before the cover was in (run 53216011801): puzzles 80, 62b, 59, 20; the quota lesson's crop;
  `layers_boil_user`. Read again with it in.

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
- No source was read for how long an empty beaker lasts on a Bunsen.
- The share into the water is a little further from the Open University's than it was (0.407 of 0.557; 0.425 before).

## One limit is not met: a case of Stage 714's is changed
The limit above says TDD 714's own cases pass unedited. One does not: "a dry beaker heated on a full flame is warned of, then
cracks". It cracked at 48 s because all the flame went into its floor, no measured time. Now it is warned of at 7 s and is
whole at 180 s. The inbox ruled (2274, 2027-01-01, on the user's "too eager to break when I use a flame on it"): empty
glass on a flame is warned of, and cracks when something cold meets it. The case holds that now; every other case of
`test_shock.cpp` is as it was. What may be claimed: glass no longer cracks for the wrong reason; not that it is proven whole.
