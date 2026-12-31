# Stage 1776: a secret bench's hover card tells what the bench keeps (fix of Stage 1402's rule on the card)

Judge played `rust_tells`, `heavier_water`, `same_room` and `full_or_not` by hand on main 66c13e0c2: the vessel's hover card gave away the species (rust_tells), the mass and the volume (heavier_water, same_room, full_or_not) that the bench keeps until it is solved. `told_of` (`ui_readout.cpp`) already keeps by `lab_view.secret && limits.hides(id, what)`; the card's level rows in `paint_item_card` (`ui_booknotes.cpp`) asked only `view.instruments`.

## Rule (GAME_SPEC §13.10 secret)
On a secret bench, for a vessel whose bench keeps:
- contents: the layer's species and the solids, gas, gram and mass rows are left out; `told_of`'s own lines (its weight, its colour) are told at every level; the liquid's mL stays unless volume is kept;
- mass: no gram in any level row, and no "mass" row;
- volume: no mL in any level row (a layer's temperature stays), and the bar writes no mL of what is in the vessel, neither its target's nor its beds' and layers' (the glass's own marks and its "max" stay).
After the bench is solved, all as before.

## Left out (answered 'left'): only the pour's and the fill's aim bars remain
The pour's and the fill's bars (`paint_bar`'s other callers: "N mL left", "N mL after", each bed's mL) still write mL for a vessel whose bench keeps volume, as on main: they are the player's own pour's reading, not the vessel's card. Whether a secret bench's pour bar is to hide them is for the inbox (it can make a pour blind); a stage of its own if so.

## Tests
`test_secret_card.cpp`: over every puzzle bench with "secret", each vessel whose bench keeps something, the pointer resting at five heights on it: no species `(aq|l|s|g)`, no level row, no gram beyond `told_of`'s "g in it", no mL beyond its marks' reading, outside the bench's own label of the vessel; the bar's words are read too. A bench keeping contents and volume with a bed under the liquid: no mL in the bar, and "g in it" told. And a bench that keeps nothing still tells its species.
Case 3 (a bed under the liquid; the bar writes no mL, "g in it" told) and case 4 (once the bench is solved: the rows and the bar's mL come back) are the other two. The faint bar (a vessel carried over another, before any press) hides its mL by its own item too (the review's major, mended).
`secret*` and `booknotes*` pass (the walk-throughs relied on none of the rows).

Case 5 (carried over another vessel) is listed under Fail-first and fails on base.

## Fail-first
fails on base: secret card: over every secret bench, a vessel's card tells nothing of what its bench keeps of it (e.g. who_goes_first black: solids, gas and mass rows with mL and g).
fails on base: the bed case (3) and the solved case (4): both fail on main, each by a row or mL the bench keeps.
passes on base: secret card: the same vessel on a bench that keeps nothing tells its rows (Stage 1776): it is the control, pinning that a bench keeping nothing still tells its species, so the fix does not blank every card

## Not covered
The hand plays of `rust_tells`, `heavier_water`, `same_room`, `full_or_not` (`play.py --hand`, `screen`, `here`) told no species and no kept mL on the card.
The aim's bars also write each surface's and bed's mL (once the target line is 3 mL or more from it) and "N mL in it", beside "left" and "after": left, with the rest of the aim.
Case 5 (`carried over another vessel`) holds the faint bar: no whole `N mL` entry; it failed once with the faint mend taken out by hand (the CHECK on the faint words), then the mend was put back. The aim (button held on the pair) is checked only for species: its "N mL left" and "N mL after" are the player's setting, but they give the volumes by themselves (the left of a pour of all, the target's total); told to the Judge, not built round.
