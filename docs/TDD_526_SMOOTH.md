# Stage 526: nothing on the bench changes at once (SM1, R-SMOOTH-1)

The user, 2026-12-15: "Everything is visually smooth in a slow enough time scale." A sudden change of the picture is a
fault, to be given a ramp or its process made to unfold in time. No row of GAME_SPEC §18 held this: every optical check
compares a picture with the truth, never with the frame before.

This stage is the first of two. It writes the invariant (GAME_SPEC §12.8, §18 `SM1`, UX8), builds the engine that checks
a play against it, with self-tests and a tool (`chem_tool smooth`), and measures it on the start of one experiment. It
holds no experiment to the invariant yet: the walk costs too much for a gate as it stands (§6), and that is the next
stage's first work. No behaviour of the game changes.

## 1. The user's decisions

- **Scope**: the scene and the hand. Everything drawn through the optical pass, and how it answers a gesture. Panels,
  digits and notices are out.
- **Method**: play with large frames; where a frame brings a large visual difference, play it again from before it
  twice as slowly, and so on, until the difference is gone or the slowest scale is reached. Reaching it is a violation.
- **The slowest scale**: asked what it would be in a reasonable lab. Answered in GAME_SPEC §12.8's table: a crack in
  glass is the fastest material front (a microsecond a frame makes it gradual), only light is faster, and the floor is
  one tick of the lab's clock a frame (about 17 ns), the clock's own slowest setting.
- **Rollout**: a ratchet. Standing violations are recorded, and a run fails on a new one or a worse one (next stage).
- **Exceptions**: "like a light switch turning on, but they should be rare and explicitly excluded". `data/smooth.json`.

## 2. Inside other tests, or apart

The coarse pass (the play's own frames) can ride any run a person paces: `chem_tool verify`'s person run plays all 79
experiments already. The halvings cannot be shared: they are frames no test plays. So the engine stands alone, and its
coarse pass is meant to ride the person runs. Whether it does is decided by cost, and the cost measured here (§6) says
not yet.

## 3. What was built

| Part | Where |
|---|---|
| The measure, the walk, the check | `lab/smooth.hpp`, `src/smooth.cpp` |
| A playing screen as a timeline | `lab/smooth_screen.hpp`, `src/smooth_screen.cpp` |
| The tool | `chem_tool smooth` (`hosts/headless/smooth.cpp`) |
| The declared exceptions | `data/smooth.json` (chem-smooth/1) |
| Self-tests | `tests/game/test_smooth.cpp`, `test_smooth_screen.cpp` |

**The measure.** The screen in tiles of 32 pixels; 64 samples a tile on a lattice a line of pixels meets twice. A
sample moved where it differs by more than 4 on the eye metric and lies as far outside what the other picture shows at
that pixel and the eight about it, both ways. A frame moved the picture by much where more than 4 samples of a tile
moved.

**The walk.** The user's method, the half that moved the picture most first. Three ends: smooth, a change at once (a
frame of a tick that still moves the picture, by the truth's reading), or unresolved (4,096 frames spent on one frame).

**What is read.** Only tiles under what differs between two scenes; a body is compared by what it is drawn from,
whatever place its spectra and shape have in the tables. A half is read only where its whole frame moved a sample.

**A hand's frames.** A screen made new is placed at the last frame with no hand at work and given every input and
frame since, from the playing screen's journal. Inside a halved frame the pointer is moved along its way.
`test_smooth_screen.cpp` holds that a whole frame played again this way ends at the same lab, digest for digest, with
every body where the first screen has it.

## 4. Decisions made here, for the user to overrule

1. **The mean scene.** Bubbles, a flame's flicker, flocs and shimmer are read as their mean. Their own smoothness is
   R-LIQ-8's. Without this, every frame of a boiling beaker is a large difference.
2. **A half that only moves is not halved again** (`scaling`, 0.8). This departs from the method as given: a thing
   carried across the screen moves the picture by much at any frame length short of a tick, so the method as given
   calls all motion a violation. Blind spot: a jump under faster motion in the same tile and frame. 0 turns it off.
3. **The estimate finds, the truth judges.** The truth costs 1.13 ms a sample, a pixel's first frame 0.16 ms.
4. **A shift is not a change**, by the neighbourhood rule above. Its cost: a small speck is seen only if its colour
   is new to its neighbourhood.
5. **A second declared exception: an instrument's display.** Its digits are symbols. Its pixels are not judged, and
   each walk counts how many differed there.
6. **One violation a frame of the play.** Once one is found, the frame's other pieces are left (counted).
7. **Not judged at all**: the view's zoom and pan, a knob at its ideal limit, a command given as JSON.

## 5. What it found

`precipitate`, played as a person plays it, its first 130 frames (to 2.17 s: the pointer reaches the base's bottle,
presses it and carries it off). 19 changes at once, each confirmed by the truth:

- **The press** (1.850 s). 21 tiles change in a frame of 32 ns, by up to 10 on the eye metric. The truth's pictures
  show the bottle drawn a few pixels aside the moment it is picked up. In the scene the bottle's bodies change their
  order and one of its spectra changes with them; which of these the eye sees was not taken apart.
- **The carry** (18 frames, each one). The carried bottle's place moves by 3.09 pixels in a frame of 32 ns, and
  nothing else differs. That is a millimetre on this screen: a vessel in hand moves in hops of a millimetre.

Both are real: the scene's own numbers jump, one screen drew both pictures, and the truth read twice on one scene
differs in no sample. Both are small to the eye (a hop of three pixels), and whether a hop that small is a change at
once or within what the measure should let pass is the user's to say (§4.4: the reach is one pixel today; at four it
should pass the carry, which was not run; at two it does not). Neither is mended here.

The tool's first pictures of these were wrong (the truth's four bytes a pixel written as three) and were made again;
the findings above are read from the right ones.

An earlier build, which did not halve a hand's frames, walked the whole experiment and found two changes at once as
the burner is turned off (step 6). They were not walked again with the engine as it now stands.

Two things found on the way that are not SM1's:

- **A screen placed at a resume point keeps its hand and its open menu.** A screen that carried a vessel when it was
  placed went on carrying one of the lab placed. The walk makes its screen new each time; `Ui`'s own placing is left
  as it is (Open).
- **A screen put back with another past shows the same place a little otherwise** (it draws as it drew until a thing
  has moved visibly, O43). Two pictures are held to each other only where one screen drew both, one after the other.

## 6. Cost

On this machine under other sessions' load (the numbers are for comparing with each other):

| | |
|---|---|
| The play alone, the whole experiment (2,068 frames, 80.7 s of the screen's) | 4.2 s |
| A frame with nothing changed | nothing read (110 of the first 118) |
| A finding | about 50 frames walked, half a million samples, 10 s |
| The first 130 frames (19 findings) | 1,079 frames walked, 10.2 million samples, 209 s |

A carry is a finding a frame, so an experiment with a minute of carrying costs an hour. The cost is the findings',
not the method's: a play with none reads little. Until the carry is mended or its cost is cut, the walk rides no gate.

## 7. Open

1. **Cost** (§6). Ways, none tried: a finding like the frame before's (the same body, the same move) taken as the
   same finding and not walked down again; the truth asked first at a coarse depth; the carry mended.
2. **The whole of an experiment was not walked** with the final engine: the precipitate's own birth, boiling's onset,
   a burner lit, steam under a tilt are not yet seen by it.
3. **The estimate does not see the wall**: a pixel's first frame shows nothing where no body lies. What is drawn on
   the wall is judged by the truth at a tick, but nothing leads the walk down to it.
4. **A press, a release and a key stay at their frame's start.** What answers them is held as it is, which is right;
   but a gesture that should itself take time (a put-down) is judged only by what the screen does after it.
5. **Blind spots of the two savings**: a jump under faster motion (4.2); a flash inside one frame of the play that
   leaves no trace at its end.
6. **Pictures are not the same to the bit on Linux and on the Mac** (the renderer is the lab's one part on libm). The
   record of standing violations will need a tolerance, not a digest.
7. **The reach is a pixel of the screen.** Zoomed in, a pixel of the scene is several.
8. **`Ui` placed at a resume point keeps its hand and menu** (§5).

## 8. Phases

| Phase | What | State |
|---|---|---|
| A1 | The spec: §12.8, §18 SM1, UX8, R-SMOOTH-1 | done |
| A2 | The engine and its self-tests | done: 4 cases, `make check LTC="smooth*"` |
| A3 | `chem_tool smooth`, pictures of each finding | done |
| A4 | Measured on `precipitate`, `boiling_point`, `titration`, `ksp` | the start of `precipitate` only (§6) |
| A5 | Calibrated on the known jumps | the press and the carry fire; the rest not reached |
| B1 | The cost cut; the coarse pass on the person runs, or entries of its own | next stage |
| B2 | Plays for what no tutorial reaches | next stage |
| B3 | The record of standing violations and its gate; the first survey | next stage |
| After | The fixes, a family a stage: the hand (pick-up, carry, put-down), fast equilibria, boiling, flames, steam, layers | |
