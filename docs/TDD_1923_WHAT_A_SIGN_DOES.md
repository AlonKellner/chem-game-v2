# TDD 1923: what a reaction sign does to its vessel

Screen's rows of the reactions (due 2027-01-08) show how each reaction moves its vessel's bars. The sign already held its
changes by species (mol/s) and its watts; this stage makes the numbers from them. Nothing is solved again, and nothing a
save or a digest holds is changed.

## What was decided

- One set a sign, of the vessel whole, not by layer (Screen, 2027-01-02).
- Nought is "no change", empty is "no meaning". The least rate is Stage 1766's rule: what ten minutes of would show on the
  finest balance that carries the vessel, or on the thermometer. No instrument reads a vessel's volume so finely; a
  millilitre is taken as a gram.
- The heat is reckoned at the vessel's own temperature, as Stage 1766 does; `watts`, which the panel shows, is the table's
  at 25 C. The two differ by the heat capacities' part.
- The grams used up are of every species the sign changes. Its written equation leaves out terms under a fiftieth of its
  largest, so they can be a little more than the terms shown add up to.
- On a secret bench the numbers are in the view like the rest of the sign; the screen hides them.

## What it does not say

- The gas given off is counted as gone at once. In a beaker it first fills the space over the liquid and drives air out.
- Volumes add: what mixing itself does to a volume is not in it.
- The pH, which needs the liquid's buffering: a stage of its own.

## Four words of Stage 1867 (the Judge, 2027-01-02)

`copper_oxidation` is of the kind "Electrons change hands" and no burning; `iodine_into_oil` has a kind of its own, "Something changes
liquid", and is no gas; "Chlorate to perchlorate" and back; permanganate's text no longer spells the equation that stands above it.

## Tests

`test_sign_effects_1923.cpp`: 2 g of chalk in 100 g of 1 mol/kg acid, half a second in: -0.228 g/s (its CO2 by 44.009
g/mol), +0.256 K/s (its watts over 420 J/K by hand, within a tenth), -0.194 mL/s, 0.603 g/s used up and made; five minutes
on, rates no instrument reads are nought and not empty; RS4 fires on a sign that makes a thousandth more.
