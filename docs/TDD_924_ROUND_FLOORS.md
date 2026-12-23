# TDD 924: a round bottom's floor over its boiling water (Stage 924)

A fix forward of Stage 591's wall (GAME_SPEC §6 "The wall"). Stage 839's merge with Stage 714 found it: on main, a test
tube or a round flask of water boiling on a burner holds its floor's glass at 700–1180 °C, while its water stays at
100 °C. It cracks when its flame is turned off, at every valve. A beaker's and a conical flask's floors stand at
170–314 °C, and turning a full flame off under them is warned of. It is on Watch's ledger as 924.

**The test tube is not mended by this stage.** Its flame's heat all goes into its bowl, and the bowl's 0.7 cm² cannot pass
it through its own glass: on a low flame its floor's glass stands at some 600 °C, and its flame turned off strains it to a
warning. The flame's heat on the walls it reaches is the next stage's (Stage 946), urgent: its row in the new test is
held as known wrong (should_fail), its numbers printed.

| Phase | What | Status |
|---|---|---|
| 924.1 | The cause confirmed by print: the floor ring's inside area | Done |
| 924.2 | A floor ring up to where its inside stops facing up (a round bottom's bowl), its faces along their slope | Done |
| 924.3 | A glass face's heat read over its mean face (Stage 714's strain); a boil-over warned until its bubbles reach its surface | Done |
| 924.4 | A test for every heated glassware: water boiled a minute at each valve, the flame off: no crack, no warning, its floor under its strain point | Done (the test tube held known wrong) |
| 924.5 | Records made again; the moved listed | |

## The cause

`walls.cpp`'s `rings_made` made the floor ring the glass from the base to `v.floor`, the inside's lowest point, with
an inside of `π rᵢ²` at that height. A round bottom's radius there is nought: a test tube's floor ring had 5.8e-5 cm² of
inside, a round flask's 3.8e-4 cm² (a beaker's 17.4, a conical flask's 24.9). The burner's heat goes all into the floor
ring (`lab_commands`' `heats` to `rings.front()`), and the floor ring alone boils (`bubbles::floor_through`, its
conductance at most its area over half its glass's resistance): a few µW/K. Its glass passed its flame's heat up the wall
instead, at hundreds of degrees.

## The change

- `walls::foot(v)`: the floor's top, where the inside's slope dr/dy falls under 1 going up from its lowest point (from
  the shape alone, kept for the shapes `glass::find` keeps). A test tube's 0.36 cm (its lowest 0.18), a round flask's
  1.31 (0.09), a beaker's 0.56 (0.26: its corner's round), a conical flask's 0.60 (0.21).
- The floor ring's glass is the glass under it; its inside the disc at the inside's lowest point and the bowl's face
  along its slope (`sloped`, a frustum's side a slice); its outside the base and the side along theirs; its radius the
  rim's. The wall's rings, its knots, its splits, its table and its profile start from it (`rings_made`, `cumulative`,
  `rings_at`, `split_of`, `knot_from`; `Lab::Impl::profile_wall`, the wet wall's least split).
- The floor ring's inside after: a test tube's 0.70 cm², a round flask's 32.0, a beaker's 31.4, a conical flask's 46.6.
- Stage 714's strain reads each face's heat over the glass's mean face: a bowl's outside is larger than its inside, and
  read over each face's own area a steady heat through it read as a glass cooling (a test tube on a full flame cracked
  heating).
- Stage 768's boil-over is warned before its bubbles reach its surface (it was warned only before any bubble): a floor
  that boils under a cooler bulk boils from the start now.

## What it does now

Water boiled a minute on a flame, the flame turned off (the floor's hottest glass, the most strain after):

| glassware | valve 0.15 | 0.5 | 1.0 |
|---|---|---|---|
| round flask, 150 g in 250 mL | 130 °C, 0.05 | 142 °C, 0.07 | 157 °C, 0.10 |
| beaker, 150 g in 250 mL | 165 °C, 0.17 | 195 °C, 0.25 | 229 °C, 0.34 |
| conical flask, 150 g in 250 mL | 141 °C, 0.10 | 161 °C, 0.15 | 183 °C, 0.21 |
| test tube, 12 g in 18 mL (not mended) | 616 °C, 0.75 (warned) | | |

## Known wrong after it

- The test tube (above), Stage 946.
- Stage 714's empty beaker on a full flame no longer warns or cracks in 180 s (main warned at 29 s and cracked at 49 s,
  0.31 cm up: the step from its hot floor to its wall, now inside its floor ring; its floor stands at 770 °C, its wall
  725 °C). The user's A on inbox request 611: its test held known wrong (should_fail), turned on again by Stage 946 or
  brought to the user.

## Records

(made again on GitHub's runners: listed when the run is in)
