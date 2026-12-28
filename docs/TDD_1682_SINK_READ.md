# TDD 1682: a tap's sink and drain, read by species

GAME_SPEC §13 water tap (Stage 1373's sink). Puzzle's note 17 ("Too much salt": dissolve what goes, empty into the sink,
refill) needs a goal that counts salt that went down the drain dissolved and refuses salt left in the sink.

## The term

`ItemView::sink_contents` and `drain_contents` (the cells' species as a vessel's rows: mol, g, phase, a dissolved one's `a`).
The measures `sink_g` and `drain_g` of a species quantity (`{"what": "sodium_ion", "measure": "drain_g"}`), read by
`lab::grams_in(view, part, species)`; a water tap's alone (a vessel reads nothing, so never meets a `below`). Used by a bench
goal on the tap (`lab.cpp`: a goal's `item` may be a water tap; the goal's terms read it as a vessel's), a tutorial's check and
`wait_until`. No `in` key on a condition: the first cut had one (the review found a puzzle's goal never builds a condition).

## Found on the way

- Dissolved salt is its ions: `sodium_chloride` reads only the solid. A goal counts `sodium_ion` or `chloride_ion` (the
  retired-unit mapping of Stage 63 does not cover it).
- A beaker running over carries its liquid and what is dissolved in it (a tap run into a beaker with no layers lands in its one cell and mixes there: the brine goes down thinned, 63 % of a dissolved 1.968 g of sodium, stirred or not, 1 - 1/e; water poured gently on brine lies on it as a layer and would run over nearly fresh, GAME_SPEC §6) and never a solid: the solid stays in it. Nothing tips a dry solid into the sink today (a pour
  needs a vessel as its target; note 18 changes that).

- The sodium balances. With a 5 g lump of solid sodium chloride (no `particles` in the bench: one lump, hardly dissolved in
  the minutes it runs), the 1.967 g of sodium is, after the run-over, 1.9586 g in the beaker, 0.0001 g in the sink and
  0.0083 g in the drain, 1.9670 g in all: only what had become ions could go over (the first cut of this document called the
  rest lost: that was a count of the solid alone). The test therefore starts from the salt already dissolved (its ions), so a
  goal's threshold for note 17 is set from that: stirred, 1.233 of its 1.968 g (63 %, a mixed vessel's 1 - 1/e with its own volume run through it) go down, 0.727 g stay, 0.008 g stand in the sink.

## Tests

| test | what it holds |
|---|---|
| test_tap_sink "the salt dissolved in what ran over…" | from salt dissolved (1.968 g of sodium), stirred: a bench goal on the tap is not met at the start and met after; the drain holds half to three quarters of it (63 %, a mixed vessel's 1 - 1/e; measured 1.233 g), the beaker, sink and drain together the sodium put in (1e-4); the tap's own main reads none |
| test_tap_sink "the same dissolved brine, not stirred…" | the same share unstirred (measured 1.241 g, 63 %) |
| test_tap_sink "a solid left in a beaker that runs over…" | no solid sodium chloride in the sink or drain; it lies in the beaker |
| test_tap_sink "a goal reads a sink or drain only of a water tap…" | a goal on a tap is met, one on a vessel reads nothing and is not |
| test_tutorial "a condition on a water tap reads…" | the measures read for sink and drain, solid and ions apart; a vessel reads nothing; the goal strip's words " in its sink" and " down its drain" |

## Records

No digest moves; no schema key changes.
