# Stage 553: a level that moves (T-REN-ZOOM-13)

Stage 550 left alone what is at rest in a close view. What changes at each of the lab's steps was left: a vessel that fizzes,
boils or dries, seen six times closer, took 10 to 26 ms a frame ungoverned. All times are on the M3 Pro, the views of `make census CLOSE=1`
(a tutorial played by a person, then its busiest vessel seen 2.4 and 6 times closer).

| Phase | What | Status |
|---|---|---|
| 553.1 | What changes at a step, and what each change costs | Done (§1) |
| 553.2 | A level that moves colours again only the pixels whose rays cross its rows | Built (§2) |
| 553.3 | A glow, the steam's end, a column's runs and what lies off a floor drawn as they were until they move visibly | Built (§2) |
| 553.4 | `pass_times` refuses what it cannot compare | Built (§4) |
| 553.5 | Timed, and the pictures compared | Done (§3) |
| 553.6 | The user's look | Signed off 2026-12-17 |

## 1. What changes at a step

The scene's tables were compared frame by frame while each view was held at 6x:

| View | What moves at a step | What it did |
|---|---|---|
| fizz, mixtures, boiling_point | the liquid's level, by a 16th of a pixel or more | every pixel through the vessel coloured again |
| mountain | its level; its flask's wall, at 589 K, by a hundredth of a kelvin; how far up its bubbles last, by 0.01 mm | the same, three times over |
| charles | a layer off its floor, by a 64th of a pixel every twelfth frame | every pixel coloured again at each |
| divider | how far each colour band runs into the next, by a thousandth | the same at 11 to 27 of 95 frames |

A vessel's signature holds its colours and where its liquid lies, as one number. Stage 496 holds a surface until it has moved a 16th of
a pixel; seen close, a level moves by more than that at every step. Yet only a ray that crosses the rows it moved over can
show anything else, and each pixel's kept record knows which rows its rays pass.

A wall at 589 K gives off a hundred-millionth of the room's light. From 500 K a temperature is in the key of every pixel that
sees the body, so any change of it coloured them all.

## 2. The rules (GAME_SPEC §12.3 "A level that moves", "Drawn as it was until it moves visibly")

- **The scene says what a body's signature was** where only what lies in it moved since the scene before (`LAY_BASE`), and what its
  surroundings' was. Not where its liquid is coloured by height, nor through a bed seen through: there a level moves every row's
  colour.
- **A pixel goes on** whose key with those is the one it had, whose record stands, whose guards' lights are as they were and whose
  rays pass none of the rows that changed (`lay_stood`).
- **The rows that changed are fewer.** A layer whose two edges both stand, one of them moved, changes the rows it moved over, not
  all it fills. (An edge that differed in its last bit had counted as moved: 543 rows for a 64th of a pixel.)
- **Held until seen**, each against what is drawn (O43): a body's temperatures, by what a black body gives off there; the end of its steam's haze,
  by the light through it at each height; a column's runs, by each band's colour against its neighbour's, the index's by how far it turns a ray; a
  layer off the floor with its liquid's surface.

## 3. Measured

**On the CPU, the pixels of every 24th looked at in a frame**, held at 6x: fizz 254 to 73, boiling_point 209 to 116, divider 244 to 191.
The rays traced for the picture do not grow; corrections do, a little, since pixels that go on keep what they asked.

**A frame as it runs**, the governor off, the mean frame in milliseconds, the lower of two turns, this tree against main at fb6aa298f,
each in its own worktree:

| | held at the fit | held at 2.4x | held at 6x |
|---|---|---|---|
| fizz | 6.7 → 5.9 | 17.2 → 10.6 | 24.9 → 18.1 |
| charles | 3.5 → 2.9 | 9.1 → 5.1 | 21.4 → 9.9 |
| mountain | 4.0 → 2.6 | 13.8 → 7.2 | 23.5 → 18.9 |
| divider | 4.4 → 3.7 | 10.5 → 9.0 | 24.9 → 19.5 |
| boiling_point | 4.3 → 4.2 | 4.6 → 4.5 | 11.5 → 10.7 |
| mixtures | 2.3 → 2.4 | 9.6 → 9.2 | 26.3 → 25.7 |

A person at work gains nothing to speak of (1.6 to 2.4 ms either way). The worst frames stay: charles 34 ms at 6x, the frame in which
something does move visibly and all of it is coloured again.

**As a player has them, the governor on**, held at 6x, the same two turns (both trees on main at 4d06e0805, Stages 547 to 552 and 514 in both):

| | fizz | charles | mountain | mixtures | divider | boiling_point |
|---|---|---|---|---|---|---|
| before | 12.9 ms | 9.7 | 8.0 | 11.0 | 12.9 | 5.8 |
| after | 9.9 | 5.1 | 5.3 | 8.0 | 12.2 | 5.6 |

At 2.4x fizz 8.8 to 7.9 and charles 5.7 to 5.3, the others within their turns' spread, but the mixtures: 5.4 and 7.4 ms before, 9.6 and 6.6
after. Its turns lie too far apart to say whether it is slower (Stage 550 found the same of the same mark); the governor off, it is not.

**The pictures** of the six at 2.4x and 6x, this tree against main and main against itself. Over bands of 80 rows the mean of divider and charles at 6x is within
0.3 of 255 of what it was. Pixels do differ, 1,478 by more than 4 of 255 in the divider at 6x where two runs of main have 29, and they
are the edges of what is printed on the glass: a pixel half covered by a mark is softened by its corrections, and a history that starts again
at every step never has them. Main's marks in charles are jagged where this tree's are smooth. The one figure as high in both is the boiling point at 6x (6,233 and 6,042).

**The screenshots against the truth** (`make screenshots`, O4): 26 pixels visibly off over the 15 shots, 38 recorded; 4_boiling has 8 where 2
are, over its record on main before this stage too (TDD 550 §4). The script waited for an oxide that did not dissolve, on main as here, since Stage 514 made the burner's flame
weaker: it heats the flask to 95 °C and shuts the valve now, as the demo does.

## 4. A comparison that was none

The first timings of this stage had it twice as slow as main at the fit and at 6x. `tools/pass_times.py --project` was given main's
worktree, and timed main's extension under this tree's per-pixel source: the source read the squares' signatures where main's host puts nothing,
took every tile to be at rest, and main looked twice as fast as it is. `--base main` would have done the same here: it
swaps the source and keeps the host. Both are refused now: another tree's project, and a base whose source has the scene's tables
elsewhere than this tree's. Two trees are timed each by its own `pass_times.py`.

## 5. Tests

`native/tests/game/test_lay.cpp`:

- **O48** through fizz, mountain and mixtures, opened, played and seen close: every pixel that went on shows what it would read again, to
  1e-5 of the room's white (how far up the steam lasts was in no pixel's key before this stage, and leaves a millionth); half or fewer of those
  read before are read. The check fires on frames that do not ask the rows.
- **O43** over 300 to 400 steps of a wall warming, a steam's end sinking and a column's colour spreading, each drawn anew
  less often than it changes and never past the limit; and it fires on each drawn past it.

`tools/pass_times.py --self-test`: a base whose tables lie elsewhere is told apart.

## 6. What stays open

- **mixtures** at 6x gains 0.6 ms of 26 with the governor off, though the pixels read fall from 316 to 108 of 3,600 on the CPU: where the
  rest of its time goes is not found yet.
- What is coloured by height (the divider's column) and a bed seen through are coloured whole at each visible step.
- The frame in which a held thing moves visibly does all the work at once.
