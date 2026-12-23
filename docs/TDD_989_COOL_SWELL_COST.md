# TDD 989: a cool vessel's boil-over warning walked once, not every step (Stage 989)

A fix forward of Stage 768's cost (Dev's bisect, Stage 986: `beer` and `kc` at 100x, `work_all` 830.9 / 496.4 M
instructions just before 768's merge, 1051.5 / 626.2 M with it; main 1002 / 600 M, 1.22 and 1.24 of their records of
820.6 / 483.8 M, which held Stage 827's train). Stage 768's `swell_liquids` warns of a boil-over before it boils: a cool
vessel that takes any heat (a flask of beer warming in the room, microwatts) walked its swell (`swell_walk`, 64 slices of
its inside) at that heat every step, to find it does not run over.

| Phase | What | Status |
|---|---|---|
| 989.1 | Where the cost is: `swell_liquids` cut at each of its reads (`sim->temperature`, `heat_in`, the cell's water, `fill`, `warn_boil_over`): `beer` 1002 M with all, 841 M without `warn_boil_over`'s walk, 838 M without `swell_liquids` | Done |
| 989.2 | `warn_boil_over` keeps a liquid and a heat under which the vessel was found not to run over (`Item::boil_safe_cm3`, `boil_safe_w`, not saved): a hundredth more liquid under twice the heat, or a watt, one walk more; none while both hold | Done |
| 989.3 | `beer` and `kc` paces; the digests of beer, kc, boiling, vapour, mountain, heating_curve; `test_boilover.cpp`; the pressure session | Done |

## What it does now

What runs over grows with the heat (a slice's vapour share, j / (C0 j + v), rises with j) and with the liquid (more to
place, as far up as the bubbles reach): so a vessel found not to run over at 1.01 of its liquid under max(2 W_in, 1 W)
does not at any less of either, and its warning is the one it was. `beer` at 100x `work_all` 878 M (1.07 of its record),
`kc` 525 M (1.08). A first try kept the most heat by halving (some 27 walks) and cost more than it saved: a pace's samples
begin again from their saves, each walking it again (`beer` 1601 M).

## Records

No behaviour changes and no record moves: `verify_golden.beer`, `.kc`, `.boiling`, `.vapour`, `.mountain`,
`.heating_curve` and `pressure_session` as they were; `test_boilover.cpp` 4 of 4.
