# TDD 945: a black card (Stage 945)

Decided: the user approved the black card (2026-12-23); the inbox chose the design (question 609, A): a `black_card`
in the supplies with its own places, an optical body of a sourced black matte at a depth behind its tubes. GAME_SPEC
§13, "black card".

**Bit:** no bench changes (alkaline_earths stays as it is: the card is in the supplies for the player), so no digest,
record or session moves.

## Design

- A kind that holds, as the rack (Stage 423): `Kind::BlackCard`, six places, the rack's `view`, `report`, `load` and
  `unload`. 6 by 5 squares (20.4 by 17 cm). `conserved` and the world are untouched: no cell, no edge.
- **A body, not paint** (GAME_SPEC: everything that takes space is a body of the optical pass): a slab of surface
  `black_card`, its depth the rack's hole's half and a wire farther from the eye than the tubes' axes.
- **Order.** A layer's flat things are met in the order the scene is given, not by depth, so `ui_compose.cpp` gives the
  card's bodies before every other item's, wherever the card stands among the bench's items (one taken from the
  supplies comes last), and while it is carried too.

## Its reflectance

Marshall et al., "Characterization of the Reflectivity of Various Black Materials" (arXiv 1407.8265), Fig. 4: a flat
black enamel paint's total reflectance, 4.5 to 5 % from 400 to 700 nm, read from the figure; taken 0.047 flat
(`docs/DATA_SOURCES.md` "A black card (Stage 945)"). Black construction paper was not taken: it climbs to 60 % in the
deep red.

## Phases

| # | Phase | State |
|---|---|---|
| 1 | The reflectance sourced; surface, emissivity | done |
| 2 | The kind, its body, the supplies, schema and texts | done |
| 3 | Tests (`native/tests/game/test_black_card.cpp`) | done: on GitHub's runners |
| 4 | Pictures of the alkaline-earth tubes before and after | done |
| 5 | Sign-off | |

## What the tests read

The mean lightness of the lower liquid of a tube of calcium chloride, before and after 1 mL of soda is poured in:
before the card 0.098 then 0.145 (47 % up); in a rack, against the wall, 0.728 then 0.741 (1.8 % up).

## Open

- The card is in the supplies' palette (`data/palette.json`): the free lab and the author mode. An experiment's
  cabinet holds its bench's own supplies only, so no experiment offers it, alkaline_earths included (no bench is
  changed). The pictures were taken with the supply added to that bench for the run alone.
- No SM1 walk: `chem_tool smooth` walks experiments, and none holds a card.
- A ray sees the card where its line, as it arrives, crosses the card's plane: the card is not refracted through the
  tube in front of it (as every flat thing of a layer). A uniform black card looks the same either way, but for its
  edges seen through a tube.
