# Stage 557: instruments and the panel's pour change gradually (SM1 fixes part 2, R-SMOOTH-1)

Stage 547 §5 left three things that change at once in what is drawn: an instrument's step sideways, a vessel put back
tilted, and the pour from the panel. The user, 2026-12-17: "proceed with your recommendations".

## 1. What jumped, and why

| What | Why |
|---|---|
| A spectrophotometer steps ten pixels sideways as a cuvette is put in it (`beer`) | It is drawn with its middle under what stands on it, and on its own squares otherwise |
| The panel's pour: the vessel over the other's mouth, turned by 109 degrees, in one frame, and back in one | The command turns it fully for its first step and upright after its last |
| A vessel put back while it pours is upright at once | The same |

Not so, though Stage 547 said it: that the panel's pour itself is instant. Since Stage 527 it runs beside the frames and
its level is seen to rise. The walk (Stage 526) has no thread, so for it the whole pour is one frame: those rows stay.

## 2. What was made

- **An instrument goes to its place** over 0.15 s as what it holds changes, by Stage 547's way from the hand to the bench.
- **The panel's pour**: the vessel goes from the hand to its pouring place, upright, over 0.15 s; then the command is given
  to the stepping thread, and the vessel turns as it begins; ended, it goes from where it is drawn to its own place, and
  turns back on the way. The command is one command still, its steps its own, so a journal, a replay and a record are as
  they were. Anything that asks for the lab meanwhile has the command given at once (a save, a close).
- **A turn on its way needs nothing of the lab**: the scene lays a vessel's liquid for the turn its body is drawn at.

Whoever draws to no display (a script, a test, the walk) has the pour done in its press, as before.

## 3. Measured

| | Way | Largest step in a frame |
|---|---|---|
| A spectrophotometer under a cuvette, at 60 frames a second | 10 px | 1.7 px |
| The acid from the hand to the flask and home, at 120 | 493 px | 39 px |

## 4. Open

1. The walk sees a panel's pour as one frame (§1).
2. The pour runs as fast as the machine runs it, some tenths of a second for seconds of the lab's clock: not slower on a
   slower scale.
3. A solid tipped from the panel is in the other vessel at once.
4. A flame takes a sample's colour at once.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1 | Instruments, the panel's pour, a vessel put back turned; their tests | done |
| 2 | Every lab entry and every experiment's walk | |
| 3 | The user's look | |
| 4 | Signed off | |
