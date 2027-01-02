# Stage 1914: the last sections say one thing each

**Why.** "Gases that hurt, and the hood" held seven puzzles, five of them with no gas that hurts. The split was approved in round 3 (q1481, from the user's note on 74) and
waited for the renumbering; since Stage 1648 the screen numbers a puzzle by its place, so there is none to do.

**What changes** (`data/puzzles.json` alone):

| Section | Puzzles (walk-through's numbers) |
|---|---|
| Bases bring metals out, acids take them back | as before, closed by 75, "Not that one": a base eats a metal too |
| Gases that hurt, and the hood | 71, 72 (70 comes with the hood's puzzle) |
| Too much, then take the rest away (new) | 73, 74 |
| Every form of a metal (new) | 76, 77 |

"Not that one" comes before the gases now, so it and the four it passes have new numbers on the screen. No other puzzle moves, no bench, goal or hint changes, and a
solved puzzle stays solved: progress goes by the id. What a section says once all its puzzles are solved is parted the same way, with two new texts.

In the walk-throughs, 74's paragraph of Stage 1823 had slipped under the next heading; it is back with 74.

## Tests

`test_sections_split_1914.cpp`: every section is one stretch of the list, in the sections' order, with its texts (a guard: main keeps it too); the five puzzles stand as above
(fails on main).

passes on base: puzzle sections: each stands in one stretch of the list, in the sections' own order, none without a puzzle (Stage 1914): a guard: main's list keeps the rule, and nothing checked it
