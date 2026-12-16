# Stage 529: the smoothness walk made cheap (SM1 part 2, R-SMOOTH-1)

Stage 526 (`docs/TDD_526_SMOOTH.md`) wrote the invariant and the walk that checks it, and left the walk too dear for
a gate: ten seconds a finding, 21 minutes for `boiling_point` on a runner, 40 minutes for two seconds of `precipitate`.
The user, 2026-12-16: "land it as it is, then cut the cost". This stage is the cut. No behaviour of the game changes
but one fault mended (§4).

## 1. The numbers

On this machine, 4 threads, under other sessions' load:

| | Stage 526 | Stage 529 |
|---|---|---|
| `precipitate`, its first 130 frames | 310 s, 10.2 million samples | 19.5 s, 0.81 million |
| `precipitate` whole (2,068 frames) | not finished (40 min: 122 frames, on a runner) | 91 s, 21.7 million samples |
| `boiling_point` whole (2,514 frames) | 21 min on a runner, at a reach of four | 28 s |

The 130 frames hold changes at once in the same 19 frames of the play, 111 to 129, with every frame walked (`--every`,
49 s, with the final build). As it runs by default 6 are walked and 13 counted with them. The change named in a frame is
not always the same one: a carried bottle hops several times in a frame, the walk tells one violation a frame, and which
it meets first depends on the tiles it follows (14 of the 19 are told at another moment of their frame).

Where `precipitate`'s 91 s go: 47 s the estimate's samples, 12 s the truth's, the rest playing 11,712 frames again to
stand where a hand was at work.

## 2. What was cut, each with what it can miss

| Cut | What it can miss |
|---|---|
| **Two tiles are followed down**, not every one that moved: one change at once in one tile settles a frame. The others are read only where those come out smooth | nothing |
| **The pixels about a sample are read where the answer needs them**: of a frame, for its tiles that differ most, eight at a time until one moved by much; for three halvings; and where a halving ends. The four beside a sample first, its corners where those do not settle it | nothing |
| **The truth reads one tile at a time** until one confirms, eight at most | nothing |
| **A frame like one found** is counted with it, the 2nd, 4th, 8th, ... walked; an act of the hand begins afresh | another change at once of the same kind in the same body, in a frame between. `--every` walks them all |
| **The play's frames are looked at up to eight in one**, halved among the pictures kept of them where the picture moved by much; one at a time where much moves. Never past an act of the hand, a body that comes or goes, or the room's light | any other change that comes and goes within the eight. `--stride 1` looks at each |
| **A tile that only shows a body that differs** (through a glass, in its side) is asked by four samples | a change seen only through another vessel, in a patch none of the four meets |
| **What differs is told precisely**: a body's tags name its neighbours, and were read as its own, so a move of one read twenty that had not moved | nothing |
| **A piece is played in up to eight slices** at once and halved among their pictures, not placed again for each halving | nothing |

Three faults of cost, not of the method:

- **Threads started inside threads.** The renderer splits a pixel's frames among threads, and was called from the
  walk's own. A piece within a piece now runs on its thread (`in_a_piece`, `optics_frames.hpp`). It changes no colour.
- **The tool's clock stood still within a frame**, so the screen's colour reader, which stops by the clock, sent its
  most rays at every frame composed. It now moves a quarter of a millisecond each time it is asked.
- **A sample set up the renderer afresh.** `OpticsFrames::move` begins again at another pixel and keeps the corners
  traced: the same colours to the bit (`test_smooth.cpp`).

Tried and left: **recognising a like frame before it is read**. It would save part of the 6 million first looks, and
would take a frame for a like one without knowing that it moved the picture at all.

## 3. What the whole walks found

`boiling_point`: 6 findings and 23 frames like them. `precipitate`: 30 and 57 like them.

- **A thing taken from the cabinet is there whole** (62 of a tile's 64 samples), and for 9 to 14 frames after.
- **At "Two low flames", "Full flame" and "Flame off"** 17 to 22 tiles change at once, by 78 on the eye metric. Stage 526
  saw the first of these as the tripod gone from under its beaker (its Open 11); the others were not looked at.
- **A vessel picked up, carried and put down** moves in hops, as Stage 526 found.

None is mended here. A list by experiment is the survey's, with the record.

## 4. A fault of the game, mended

**A game kept while its readings are logged could not be opened again.** A report's answer is worked out as its
tutorial opens, to refuse one that names what is not on the bench. With the notebook half full it has no value yet
("never holds still within 0.005", "has fewer than two points against"), and that refused the tutorial, and with it
the whole screen. Found by the walk (Stage 526 §5.1). Only an answer that can never be worked out is refused now
(`may_be_worked_out`, `tutorial.cpp`, by the reason's id); `test_tutorial.cpp` opens four answers on a notebook of 0
to 3 entries, and still refuses three that name nothing.

## 5. Open

1. **Where the walk rides**: in the person runs of `verify`, or in entries of its own. Decided by the survey's times.
2. **The record of standing violations and its gate**, plays for what no tutorial reaches, the survey of every
   experiment (Stage 526 §8, B2 and B3).
3. Stage 526 §7's items 3 to 8, 10 and 11 stand. Its 1, 9 and 12 are this stage's.

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1 | The cuts, each held to the same findings | done |
| 2 | The self-test: few tiles find what every tile finds; like frames counted; a hand's act begins afresh | done |
| 3 | The fault of §4 and its test | done |
| 4 | Costs on the runners | |
| 5 | Signed off | |
