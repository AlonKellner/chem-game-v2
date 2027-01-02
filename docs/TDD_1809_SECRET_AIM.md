# Stage 1809: a secret bench's aim bars write no mL of what it keeps (secretaim; Stage 1776 left it out)

## Rule (GAME_SPEC §13.10 secret)
`paint_bar` writes no mL (its "N mL left / after / over the brim" words, boundary numbers, beds, surfaces) for a bar whose own vessel the bench keeps the volume of, whichever caller asked (card, faint pair, pour, fill). The pour's target bar is also hidden where its source keeps its volume: what it gets is what the source gave. The words keep their other part ("after", "left", "over the brim"); the spoken targets (`pour_said`, `into_said`) say "hidden". The glass's own marks and "max" stay. A bench keeping no volume: as before.

## Tests
`test_secret_card.cpp` "secret aim": both vessels keep volume; only the source keeps it (the target's bar tells by difference); a bench keeping contents only still writes "N mL left / after" (control).

## Fail-first
fails on base: the first two checks (the aim wrote "19 mL left", "10 mL after"). The control passes on base.

## Not covered
Hand play of heavier_for_size, same_room, same_weight: their walk-throughs are run by ctest. (Stage 1945, F14) `"secret": true` also keeps the volume (`limits.cpp`), so the aim lost its mL words in every puzzle that says so: full_or_not, hold_salt, one_dye_a_little_base, pinch_of_each, rust_tells, sharp_or_deep, two_dyes, who_goes_first (and acid_or_water, acid_water_base, four_clear_cups, which read by instruments). Their hints name no mL of a kept vessel, only its marks, its weight and its colour (read for this stage; the pour slider's and the fill slider's own words were the gap, mended in Stage 1945: TDD_1945).
