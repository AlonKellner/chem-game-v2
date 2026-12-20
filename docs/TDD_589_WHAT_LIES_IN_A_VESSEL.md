# TDD 589: what lies in a vessel takes its walls' heat (Stage 589)

T-GEN-2 part 3 (`docs/roadmap/GENERAL_LAWS.md` §3.2); R-GEN-1. GAME_SPEC §6 "A powder bed", "What lies in a vessel"; §12.4.
On Stage 582.

## 1. Why

Stage 582 made aluminium melt at 660 °C. Shot of it in the magnesium experiment's porcelain crucible, over the lab's
burner fully open, came to 473 °C and stayed there. The crucible's floor was at 802 °C and the ring of wall beside the
bed at 644 °C (`docs/TDD_582_MOLTEN.md` "Open"). A probe of the crucible's heat (the walls' conductance to its one cell,
ring by ring) found three reasons, none of them the one Stage 582 named:

| What | Before | Its share |
|---|---|---|
| A metal's grains | No metal had a thermal conductivity in `data/species.json` (6 of 127 solids had one, none of them a metal): an aluminium bed conducted as its gas, 0.006 W/K from the floor | The most of it |
| A bed's side | Only a liquid took a side ring's heat: the bed against the 917 K ring beside it took it by the gas's convection alone, 0.003 W/K | Much |
| Radiation | None between a vessel's walls and what lies in it, and none out of its mouth | Little for a metal (aluminium's emittance some 0.03); more for an oxide's bed or a liquid |

The user chose all three (2026-12-19).

## 2. Scope

**In:**

1. **The grains' conduction, measured** (`data/species.json`): the seven metals (Lienhard's Table A.1), magnesium oxide
   and graphite (Table A.2).
2. **A grain with none measured** (`Lab::Impl::inside`): its class's middle, the measured metals' or the rest's,
   from the table's own rows. A metal is what the optics count one (`chem::optics::Media::metal`, new: a solid that
   reflects by its measured n + ik, a liquid whose index has an extinction, a solid frozen of one).
3. **A bed's side** (`lab_vessels.cpp`, `set_walls`): a ring beside a bed takes its heat as the floor does, over half
   the wall's radius in place of half the bed's height, where no liquid fills the bed.
4. **Radiation inside** (`set_walls`): the contents' top a disc (a dry bed's bulk top, else the surface), each ring
   over it exchanging with it by the view between coaxial discs (`walls::disc_view`), grey to grey.
5. **Radiation out of the mouth** (`set_walls`): the top to the room's surfaces (the room's reservoir) where the mouth
   opens to the room's air, along an edge of its own (`Item::sky`, made as it first radiates, found again on a load), a
   bored lid's bore its share of it.
6. **One emittance a species** (`Lab::Impl::inside`): the thermal camera's (Stage 46): its tabled long-wave
   emissivity, else its hemispherical emittance from its long-wave n + ik (`walls::hemispherical_emittance`), else its
   class's.

**Out:**

| What | Why |
|---|---|
| The inside's rings radiating to each other | Their conduction along the glass carries most of it; a later stage if a flask's top is seen too cold |
| A lid of its own temperature | The lid is no vessel: no rings; its underside is taken to give back all it gets |
| A dulled or oxidized metal's emittance | The camera's metals are clean faces (their n + ik); one emittance a species, the camera's |
| Radiation through a liquid's depth, or a gas that absorbs (water vapour, CO2) | The top is opaque, the gas clear |
| A new knob | Radiation inside goes with the film (H4: off, the wall at its contents' temperature) and out of the mouth with the room's loss (H1) |

## 3. Data (`docs/DATA_SOURCES.md` "What lies in a vessel (Stage 589)", `data/sources.json`)

| Value | Source | Class |
|---|---|---|
| Aluminium 237, copper 398, iron 80, lead 35, magnesium 156, silver 427, zinc 121 W/(m K) | Lienhard and Lienhard 2024, Table A.1, 20 °C | measured |
| Magnesium oxide 48, graphite 165.3 W/(m K) | Table A.2, 27 °C (graphite: AGOT's two axes, (2 × 138 + 220) / 3) | measured |
| A grain with none: metals 156, the rest 2.92 W/(m K) | the medians of the measured rows; held out, a typical factor of 2.5 and 2.7 | estimated |
| Emittance | the camera's (Stage 46); water 0.96 checked against Table 10.1 | as before |

## 4. Tests

| Test | File |
|---|---|
| measured: a metal's grains, magnesium oxide's and graphite's conduct at Lienhard's Tables A.1 and A.2 | `native/tests/game/test_walls.cpp` |
| walls: what a vessel's surface sees of a band of its wall is the view between coaxial discs | `test_walls.cpp` |
| measured: water radiates by its long-wave index as Lienhard's Table 10.1 gives it, 0.96 | `test_walls.cpp` |
| walls: a solid with no conductivity measured is its class's middle; each class's hold-out | `test_walls.cpp` |
| molten: lead, zinc and aluminium shot in a crucible over a burner melt at their points (aluminium new) | `native/tests/game/test_molten_lab.cpp` |
| molten: a crucible's lid keeps in what its contents radiate out of its mouth | `test_molten_lab.cpp` |

## 5. Found

- The probe (aluminium 5 g, porcelain crucible, burner fully open, 1200 s): before, the bed at 473.5 °C, the floor ring at
  802 °C. After, with the lid on, it is all molten by some 600 s and at 695 °C; with the lid off it holds at 660.35 °C
  while it melts and is at 671 °C at 1200 s. The floor ring falls to some 720 to 740 °C: its heat now goes in.
- Aluminium was no metal to the media at first (a solid metal has no extinction index tabled, only a reflectance): its
  emittance came out as a non-metal's 0.9. Each species now carries `metal` (an "nk" reflector, a liquid with an
  extinction index, a molten metal and its frozen solid); aluminium's is 0.03. With it, aluminium melts by some 420 s
  with the lid on and 500 s with it off, at some 708 °C both: its own radiation is little, so the lid's test is a bed of
  magnesium oxide (ε 0.9): 574 °C with the lid off, 622 °C with it on, at 20 minutes.
- The first radiation out of the mouth went on the mouth's own edge, to the room's air. The air is a node of the heat's
  networks, not a reservoir, so every open vessel's mouth made one network of the whole bench, past the 64 cells the
  direct solve takes, and it was taken edge by edge: a tube stood in an 80 °C bath stayed at 20.0 °C for six minutes. Six
  experiments failed their waits on the runners (lechatelier's warm tube, alum's and the ammine's ice, gravimetric's and
  sulfate's crucible out to cool, the copper cycle's black oxide). It now goes to the room's surfaces, a reservoir, along
  an edge of its own: the tube is at 71 °C at three minutes, as before the stage.
- Stage 582's train failed on activity_series's pace (1823 steps, its record 1521). Zinc's freezing family, melting
  into no molten zinc, cut its step to nothing at its balance, and the cut marked the cell held short, so the guide judged
  zinc's displacing iron, stirred, by the iron's amount. A reaction whose product is absent and whose balance lies
  inside its first quantum no longer holds a cell short (`sim.cpp`, Stage 582's branch, merged here): 1521 again.

- magnesium_oxide's pace rose past its 10 % margin: 9196 steps where it took 6985, and its slowest minute, the flare's
  first, 2400 steps where it took 661 (12 lab seconds a CPU second where it was 87). The crucible's contents now take
  magnesium's measured conductivity (156 W/(m K)) and sit near magnesium's boiling point (1214 °C, where they read
  2808 °C); a cell held at a phase change is stepped short by the latent heat it holds. Not the radiation: with each of
  the three paths off it takes 9261 (the mouth), 9075 (the walls' radiation), 9200 (the bed) steps. The user (2026-12-20,
  inbox request 9): re-record it now, and fix a cell held at a phase change in a later pace stage.
- Four tests' bounds followed the heat that now goes in: guided's alum dehydration (the minute now covers all of it:
  384 °C at 1338 steps where 138 °C at 494), knobs_heat's massless walls (the contents' loss to the room through them),
  cold_deposits' frost (0.85 of what it held), the crucible's magnesium (lifted and shut).

## Open

- A cell held at a phase change (magnesium near its boiling point) is stepped short by its latent heat: a pace stage.

## 6. Phases

| Phase | What | State |
|---|---|---|
| A | The probe, the scope (the user's choice: all three) | done |
| B | Data, the laws, the tests | done |
| C | Records: the readings that move, shown for the user's approval | done: 32 experiments beyond resolution landed first (`make approvals`); magnesium_oxide's pace re-recorded; signed off by the user through the inbox (request 9) |
| D | Docs, play-ready, the user's look | |
