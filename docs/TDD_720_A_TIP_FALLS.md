# TDD 720: a tip falls over time (Stage 720)

GAME_SPEC §12.3 (the screen's flows, Stages 265 and 666) and §18 SM1. The inbox's question 213 (B, 2026-12-22, on the
user's behalf): the screen alone; the heap shrinks and grows over some 0.4 s, and a short stream of grains in the heap's
colour falls between; a tip at a rate (C) is never built here (Screen's, q210).

## 1. The rows

`tip` (Stage 50) moves a solid from one vessel to another in one lab step: the heap left its vessel and was in the other
in one frame, with nothing in the air between. Stage 666 eased what a vessel gains or loses at once of its liquids only
(it skips phase `s`). The SM1 rows this stage owns: (filled from the walks, §4)

## 2. The law

`note_flows` keeps each vessel's solids (phase `s`, not its wall) as its steps change them (`Flowing::solid`,
`Flowing::solids`). What its solids' volume changed by, as far as all it holds changed with them (so not what
dissolved, settled out, froze or melted where it was), and seen (a level change of `SEEN_FLOW_PX` at the screen's scale),
is a heap that came or went at once: `Flowing::Heaped`, the screen's clock it came at and each species' change (a species
gone whole, the negative of what it had). `drawn_item` draws each species less what it has yet to bring (more, what it
has yet to lose) over `TIP_S` = 0.4 s of the screen's clock, a smoothstep; its grains as many fewer (their size kept),
what it holds up (`held_sizes`), its strata, its slabs and what floats as much less. A heap from or to nothing stands as
high as its volume's cube root: its volume eased by the cube, so its height falls or rises as the ease does and its last
grains do not go in a frame.

**The grains between.** While a vessel loses a heap, and another gains one at the same moment, the giver as drawn is
given a solid `Aloft` (Stage 475's powder stream): what it lost, at `TIP_TURN` over its lip with `TIP_HEAD_CM`, falling
over the gaining vessel's mouth for the time a fall from the one to the other takes (`sqrt(2h/g)`), all of it left by the
time the last can land. Its colour is its own solids'. The lab has nothing aloft: only the drawing has.

## 3. Tests

- `smooth: a heap tipped out whole leaves its jar and lands in the flask over the 0.4 s of a tip, not in a frame, its
  grains seen falling (Stage 720)` (`test_smooth_screen.cpp`): fizz's 2 g of malachite tipped from its jar into the acid.
  The jar's pile (lie 23) falls to nothing, the flask's rises, neither by more than a fifth of its change in a frame, each
  moving over at least 12 frames; the grains' stream (`jar~stream`) seen in at least 10 frames and in none past the tip.
  On main's drawing it fails: the jar's whole pile (0.79 cm) goes in one frame.

## 4. The walk

(to fill)

## Phases

| Phase | What | State |
|---|---|---|
| 720.1 | the heap eased (`Flowing::Heaped`, `drawn_item`), its test | done |
| 720.2 | a pile from or to nothing by its height; grains, held up and strata scaled | done |
| 720.3 | the grains falling (`tipped_out`) | done |
| 720.4 | the tip family walked, the rows it mends; one full walk on the final commit | |
| 720.5 | sign-off | |

## Open

