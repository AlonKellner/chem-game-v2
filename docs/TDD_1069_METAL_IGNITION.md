# TDD 1069: a metal ignites and burns in its vapour (magnesium first)

Asked by the Inbox, 2026-12-23. After Mishap's Stages 924 and 946 the crucible reaches about 720 C and its magnesium flares 3.4 mg of
oxide where a real one gives more than 30: the solid's oxidation (Stage 111) is all the lab has. **A design, for the Inbox's answer; nothing is built.**

## The proposal: no ignition temperature entered

An ignition temperature depends on the piece, its heating and the air round it, so it is a check here and never a constant. What is entered
is the metal's own data:

1. Magnesium melts and boils: a liquid and a vapour species, their heats and vapour pressure from tables.
2. Hot magnesium gives off vapour by its vapour pressure, across the gas layer the oxygen already crosses.
3. The vapour burns where it meets oxygen, as fast as they meet, to the oxide as smoke. That takes the vapour away near the metal, so more leaves.
4. The flame's heat goes partly back to the metal. **Ignition is where that heat outruns the losses**: it comes out, for each piece and place.

The solid's oxidation stays as it is. Any metal with a vapour pressure in the table burns by the same law; one that boils above its oxide's
limit (iron) does not, by its own numbers.

## The limits, written before any of the checks is read (2026-12-23)

| Check | Held to |
|---|---|
| Ignition of bulk magnesium in air, at the source's own piece and heating | within 40 K |
| Coffin 1954 (NACA TN 3332): magnesium ribbons' burning times in oxygen with argon, nitrogen and helium | each within a factor of 1.5, and the gases in his order |

A point past its limit is written as known wrong; neither the limit nor a constant is moved for it.

**What I knew already**, so these are not wholly blind: `docs/DATA_SOURCES.md` quotes some 0.9 cm/s for Coffin's ribbon in still air, 82 % of it leaving
as smoke; a search result quoted 507 C for a ribbon (Brown, second-hand); and I recall bulk values near 620 to 650 C.

**The crucible is not a source.** `crucible_lab.1`'s flare (more than 30 mg) and the `magnesium_oxide` tutorial are run after, and nothing is set from them.

## To be settled before the ask

- A trial outside the engine: one piece, its heat balance, the checks above. If it fails, the design comes to the Inbox with that.
- The share of the flame's heat that goes back to the metal: from a source or from the two diffusions, never chosen.
- Magnesium vapour's diffusion in air: a source.
- What it costs a step, and what a bench without a hot metal pays (it should be nothing).
