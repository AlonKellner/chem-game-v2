# TDD 1682: a tap's sink and drain, read by species

GAME_SPEC §13 water tap (Stage 1373's sink). Puzzle's note 17 ("Too much salt": dissolve what goes, empty into the sink,
refill) needs a goal that counts salt that went down the drain dissolved and refuses salt left in the sink.

## The term

`ItemView::sink_contents` and `drain_contents` (the cells' species as a vessel's rows: mol, g, phase, a dissolved one's
`a`). A condition on a water tap: `{"item": "tap", "in": "sink" | "drain", "species": "sodium_ion", "above_g" | "below_g": x}`;
`lab::grams_in(view, part, species)`. `in` wants a species with `above_g` or `below_g`; `purity_above` and `walls` are
refused with it, and any other value of `in`. Without `in`, the tap's own main as before. The key is a condition's
(a puzzle's goal, a tutorial's check), not `wait_until`'s.

## Found on the way

- Dissolved salt is its ions: `sodium_chloride` reads only the solid. A goal counts `sodium_ion` or `chloride_ion` (the
  retired-unit mapping of Stage 63 does not cover it).
- A beaker running over carries its liquid and what is dissolved in it (stirred, its brine thinned; unstirred the fresh
  water laid on its top) and never a solid: the solid stays in it. Nothing tips a dry solid into the sink today (a pour
  needs a vessel as its target; note 18 changes that).
- The salt of a run-over was short by 0.25 g of 5 in the beaker, sink and drain counted: not chased; the lab's own
  conservation checks hold.

## Tests

| test | what it holds |
|---|---|
| test_tap_sink "the salt dissolved in what ran over…" | the drain holds the brine's sodium ion and chloride ion, none in the tap's own main |
| test_tap_sink "a solid left in a beaker that runs over…" | no solid sodium chloride in the sink or drain; it lies in the beaker |
| test_tutorial "a condition on a water tap reads…" | the term parsed and read for sink and drain; refused with a floor, no species, purity |

## Records

No digest moves; the condition's schema gains a key (`make schema`).
