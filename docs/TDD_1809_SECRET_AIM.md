# Stage 1809: a secret bench's aim bars write no mL of what it keeps (secretaim; Stage 1776 left it out)

## Rule (GAME_SPEC §13.10 secret)
`paint_bar` writes no mL (its "N mL left / after / over the brim" words, boundary numbers, beds, surfaces) for a bar whose own vessel the bench keeps the volume of, whichever caller asked (card, faint pair, pour, fill). The pour's target bar is also hidden where its source keeps its volume: what it gets is what the source gave. The words keep their other part ("after", "left", "over the brim"); the spoken targets (`pour_said`, `into_said`) say "hidden". The glass's own marks and "max" stay. A bench keeping no volume: as before.

## Tests
`test_secret_card.cpp` "secret aim": both vessels keep volume; only the source keeps it (the target's bar tells by difference); a bench keeping contents only still writes "N mL left / after" (control).

## Fail-first
fails on base: the first two checks (the aim wrote "19 mL left", "10 mL after"). The control passes on base.

## Not covered
Hand play of heavier_for_size, same_room, same_weight: their walk-throughs are run by ctest.
