# TDD 1839: a flame heats the wall it washes, not the floor alone

Working note, written before any number of the mend (limits first).

## What was wrong
A 25 mL tube with water cracks the moment its flame goes off (ledger 1798009349): `tube_hot cracked at 41.5 s (the heat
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

## First numbers (18 mL tube, 50 and 250 mL beakers, 250 mL flask; valves 0.2, 0.65, 1; flame off at 60 and 90 C)
- before: all 18 tube rows crack (six of them 4 to 9 s into the flame, water in them); all 24 beaker and flask rows whole.
- after: all 42 whole. To 60/90 C a tube takes about half the time, a beaker 11 to 20 % more, a flask 23 to 32 % more.
- dry, then cold water: still cracks, all 7. NOT ACCEPTED: dry tubes, the 250 mL beaker and the flask crack 0.1 s after the
  flame meets them (2.8, 4.8, 48.5, 48.0 s before). Glass 1.5 mm thick does not carry a gradient across it in 0.1 s
  (shock::relax_s): `through` takes the slab as steady at once. To settle before anything else.
- why: a dry vessel's lower ring is the 2 to 3 mm over its foot (walls::split), which takes the flame's peak flux; a wet one's
  is its whole wet wall, the same flux averaged. `shock::slab` gives the inside face q t / 6k with the inside insulated (dry), q t
  / 2k with water taking it (wet), so the wet foot, read at its peak, would be worse, not better. The stress must not depend on
  where the ring is cut: read it at the flux where it is highest on the ring, for both, or spread as the glass and a gauze
  spread it. So "all 42 whole" above is NOT yet an answer either.
