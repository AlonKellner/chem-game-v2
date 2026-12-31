# Stage 1779: a wait worth waiting at place 7, slack at place 9

**Why.** The user, 2026-12-31T11:24:44Z, playing: "In "7 Wait before you pour" the required wait is really short, maybe unnoticable even, and stirring is
not even required. Perhaps we should have more salt to make the dissolving slower and the stirring required? [...] Ideally the wait will be more than a
minute, making a speedup attractive"; ""9 The Swap" is too tight, it should be slightly more forgiving, perhaps 5% more salt and chalk".

**What changes.** Data only: two benches (`wait_pour`, `swap`), the hints of the first, the title of place 10, the written texts and the design row. No code.

| Puzzle (place on the screen) | Before | Now |
|---|---|---|
| `wait_pour` (7) salt | 3 g in a million grains | 9 g in 3000 grains (3 mg each: coarse salt; its label says so) |
| `wait_pour` water | 40 g | 45 g |
| `wait_pour` sodium that may stay | 2 mmol: 0.12 g of salt, 4 % of it, 1.56 mL of its brine | 5 mmol: 0.29 g of salt, 3 % of it, 1.45 mL of its (stronger) brine |
| `wait_pour` solid salt that may stay | 0.02 g | 0.005 g, so that both together are under 0.3 g |
| `wait_pour` goal | "1 g chalk, no salt" | "1 g chalk, under 0.3 g salt" (the Judge, request 2118: the goal says what it lets stay) |
| `swap` (9) salt, chalk | 3 g, 1 g | 3.15 g, 1.05 g; the goals as they were |

## Measured by hand play (`chem_tool play --hand`), in the lab's time

| `wait_pour`: the salt all gone after | Before (by script) | Now (by hand) |
|---|---|---|
| stirred | under 5 s | about 100 s of stirring |
| unstirred | under 25 s | about 28 min |

So unstirred it does finish, in half an hour: a salt under plenty of water always does. The chalk then sinks in 10 to 20 s (its grains are as they were).
Poured off by hand, the button let go after 2.4 to 3.0 s wins (before: 2.4 to 3.2); "pour gently" and "pour it all" from the menu win; stirred 60 s
alone, no way wins. A line aimed on the bar at 1 or 3 mL left took the chalk over in this play, before and now.

**Why not more salt in more water** (12 g in 60 mL): the pour menu gives 50 mL first, so "pour gently" left 12 mL behind and the puzzle was lost by it.

`swap`, each cup poured onto its paper by hand, the paper's solid tipped over by the menu:

| The hand's pours, s | Before: chalk, salt | Now |
|---|---|---|
| 5, 3 | 99 %, 95 % | met, met |
| 4, 3 | 96 %, 87 % | met, met |
| 3, 3, 3 | 99 %, 98 % | met, met |
| 4, 4, 2 | 98 %, 98 % | met, met |
| 5, 3, 3 | met, met (2.925 g of salt on the paper; 2.922 needed) | met, met (3.080 g) |
| one of 8 | 96 %, 77 % | met, 94 % |

One pour alone still leaves too much in the cup: emptying a vessel with a solid in it is the user's own next note, a stage of its own.

## Place 10's title

"Clean sand, from a small jug" is now **"Rinse, and rinse again"** (`small_jug`; its id and number stand). The user, 2026-12-31T12:37:56Z: it "should be named
more to hint at the solution, maybe mention "rinsing" or something". It names the rinsing and that once is not enough; that the rinses must be small is
left to be found. The other two offered: "One rinse is not enough", "What a rinse leaves behind". Its tap and sink come in a later stage.

## Tests (`native/tests/game/test_puzzles.cpp`)

- 6: stirred a minute, over 0.1 g of the salt still lies there, and after two and a half none; ten minutes unstirred, over 1 g; the cup holds under 50 mL.
- 6: the goal's name and label say the salt its terms let stay, dissolved and solid together: over 0.29 g and under the 0.3 g told.
- 8: two three-second pours a cup, with some of each solid left behind, meet both goals. On the old amounts they miss.
- The walk-throughs' own ways and tempting ways (Stage 1253) stand unchanged.

## Records

No record of an experiment holds a puzzle's bench. `docs/roadmap/puzzles_written.json` keeps a mark of each puzzle's text and bench: 6, 8 and 9 are
stamped again.
