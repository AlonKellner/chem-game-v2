# TDD 1839: a flame heats the wall it washes, not the floor alone

Working note, written before any number of the mend (limits first).

## What was wrong
An 18 mL tube with water cracks the moment its flame goes off (ledger 1798009349): `tube_hot cracked at 41.5 s (the heat
through its glass)`, sealed or open, from 60 to 101 C, 25, 35 and 45 g. `set_burner` works out what the flame gives by all the
outside it washes (`flame::reached_m2`: floor and wall, falling along the wall as (1 + s / D)^-fall), and then puts the whole of
it through the floor's edge (`heats`). A tube's floor is a few cm2 under a flame as wide as itself: its flux is many times what
the same flame gives a beaker's.

## The law
Each ring takes the share of `reached_m2` its own outside is worth, by the same sum (one law, every vessel, no case for tubes).
The crack law is not touched.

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

- Times to 60 and 90 C: a tube about half what it was; a 50 mL beaker 18 to 23 % more, a 250 mL one 15 to 19 %, a flask 24 to 33 %.
- A fault of this stage's own on the way: the floor's ring has its glass's edge too (walls::rings_of, 0 to the floor's
  thickness), and the first cut gave that edge's flame to the ring over it, 1 mm tall in a dry vessel: 2.9e5 W/m2 where 1.1e5
  is, and every dry one cracked at 0.1 s.
- NOT shown by these: a ring is read at its mean flux. A wet wall is one ring (about 7 cm of a tube), its foot takes about three
  times its mean (1.1e5 W/m2 against 3.4e4), and read there, with water inside taking it (q t / 2k), a 1.8 mm wall would stand
  over the limit (about 85 K of 52). The model has three wall cells, so what the glass and a film spread at the foot is not in it.
  Dry, the worst is the 25 g tube, at 97 % of what cracks it.

## One limit is not met: a case of Stage 714's is changed
The limit above says TDD 714's own cases pass unedited. One does not: "a dry beaker heated on a full flame is warned of, then
cracks". It cracked at 48 s because all the flame went into its floor, no measured time. Now it is warned of at 0.5 s (50 %) and is
whole after ten minutes. The inbox ruled (2274, 2027-01-01, on the user's "too eager to break when I use a flame on it"): empty
glass on a flame is warned of, and cracks when something cold meets it. The case holds that now; every other case of
`test_shock.cpp` is as it was. What may be claimed: glass no longer cracks for the wrong reason; not that it is proven whole. No
source was read for how long an empty beaker lasts on a Bunsen.
