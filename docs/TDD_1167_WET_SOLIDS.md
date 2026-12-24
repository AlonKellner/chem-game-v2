# TDD 1167: a wet solid keeps its liquid when poured off

T-PUZ-6 (the puzzles' track): puzzle 9, sand rinsed of its salt. The inbox's choice on the user's behalf (question 1091,
2026-12-24): A, one capillary law for every bed, pouring off first; the filter paper and the crucible's fixed half in a
second stage, asked again before it changes the experiments that filter.

## 1. The law

What lies on a vessel's floor keeps the liquid of its pores when the rest runs off (`flocs::drained_share`): full to
`0.275 σ cos θ / (ρ g √K)`, and over that a film `(K ρ g / σ cos θ)^−0.264 / 86.3` of the pores, joined by the bed's height
(Brownell and Katz, in Gala and Chiang's review). `K` is Kozeny and Carman's of the lab's heap (half solid), at its
grains' size by surface.

`Lab::Impl::bed_keeps_m3` asks it of a vessel; a script's pour and a hand's both leave that much. A lump has no pores,
what is held up none, a frozen block its own rule, and a liquid that wets nothing leaves nothing.

## 2. Held to

Nothing was fitted. Six sands' film (Haugen and others) and two sands' height (Hernandez-Perez and others):
`docs/DATA_SOURCES.md` "A wet solid (Stage 1167)", with where they disagree.

## 3. Tests

- `measured: a drained bed keeps the film ... (Stage 1167)` (`test_flocs.cpp`).
- `wet solid: fine sand poured off keeps its pores full ... (Stage 1167)`, `wet solid: sand is rinsed of its salt by many
  small waters ... (Stage 1167)` (`test_wet_solid.cpp`).

The first test expected 3 mm gravel to drop most of its water, by guess. The law keeps 6.3 of 7.5 mL, for that bed is 1.2 cm deep and water stands
1.3 cm between such grains; the test now asks 10 mm pebbles, and the law is as it was. A vessel tipped steeply stands its bed higher than that, which
the law does not read (GAME_SPEC §20 `wet_bed_keeps`).

**Found by the records' first check (2026-12-24)**: with the bed keeping its liquid, a solid still tipped bone dry left that liquid behind in an empty beaker (`alum`:
3.75 mL). A solid tipped now takes its share of what its bed keeps (`wet_with`), except off a filter's paper or frit, whose cakes are the second stage's.

**Found by the commit gate (2026-12-24, told by Watch)**: the demo stopped for good at "Pour off the liquor", which waited for an empty flask: 4.1 mL stays
in the crystals. The lab's goal asks them 99.9 % pure, so pouring alone cannot do it. The inbox, on the user's behalf (question 1103): A, the demo filters
them, the goal as it was. A filter funnel (the last of the lab's supplies) stands on the waste beaker, takes the liquor and the crystals, drains, and gives
the crystals back; the paper still drains its cake dry, so the demo's end changes again with the second stage. The search of every lesson's checks found no
other that waits for an emptied vessel over a solid. Played through (strict, a person's pace, free): the crystals are 65 % of
what the flask holds once the liquor is poured off, and all of it, 9.441 g, once filtered; `copper_cycle`, `separate`, `quota` and `yield` pass too. The same gate found a pour with no bed leaving 7.7e-9 mL: the bed's limit now bounds only a pour that
has a bed.

**Found by the second full records check**: `ammine`'s step 14 took a minute longer. Its crystals dissolve while the beaker is tipped, so their bed keeps a
trace less at each step and the pour never ended before its limit (a minute past its time). A pour over a bed is now done at the last drop
(`lip_drop_m3`: its own liquid's, off a wet lip). `heating_curve`'s empty ice jar warms sooner (5.57 °C for 4.21): the last 0.2 mg of its melt goes out with
the ice.

## 4. Records

Against main at `a023798f0`: 81 readings of five experiments beyond their resolution, each a lesson that pours a liquid off a solid; 12 more of a beaker
that was dry and now keeps a drop. What a player notices: a beaker poured onto a filter keeps a little liquid with its solid, until the solid is
tipped after it.

| experiment | the most moved | from | to |
|---|---|---|---|
| alum | water melted in the bath, step 19 | 437.42 g | 437.81 g; its last two warnings 11 s later |
| separate | water in the funnel, step 5 | 37.75 g | 37.55 g |
| copper_cycle | water in the funnel, step 10 | 39.67 g | 39.49 g; 0.054 g stays in the beaker |
| gravimetric | water in the crucible, step 12 | 20.69 g | 20.62 g; 0.070 g stays in the beaker |
| ammine | water melted in the bath, step 27 | 163.16 g | 163.19 g |

`sulfate` moves within its resolution (0.04 of it); `iodine_clock`, `quota` and `yield` not at all. (`iodine_clock` had moved 0.7 °C while a pour with no
bed left a speck behind: section 3's fault, mended.)

**demo**: 42 commands for 38, its last seven new, so its record is another play's and is not compared reading for reading; up to step 35 it is as it was.
