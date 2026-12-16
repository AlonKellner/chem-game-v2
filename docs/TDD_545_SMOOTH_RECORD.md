# Stage 545: what changes at once, held to a record (SM1 part 3, R-SMOOTH-1)

Stage 526 wrote the invariant and its walk, Stage 529 made the walk cheap enough to run over every experiment. This
stage holds the experiments to it. The user, 2026-12-15: a ratchet (what stands is recorded, a run fails on a new fault
or a worse one); 2026-12-16: "run the walk in main's verification". The game is as it was.

## 1. Where it runs

`.github/workflows/smooth.yml`, once a day where main moved.

- **Not every six hours**, as main's sanitizers are: a walk of every experiment is some seven runner-hours.
- **A workflow of its own**, not a job of `verify-main.yml`. The banner reads a workflow's newest run, and a run six
  hours on with no walk in it would clear a red walk. A day with main unmoved repeats the last verdict.
- **Eight shards, four at once**: the runners are the land trains' first.
- Red is the banner's `!! main's verification failed`, as main's other verdicts (`tools/verify_main.py`).

What this costs: a new jump is met up to a day after its land, not before it. `make smooth-check ID=...` walks one on a
branch.

## 2. The record

`bench/smooth/ID.json`, made and judged by `tools/smooth_record.py`. A row is a tutorial's step and the thing that
changed. A body that is no item of the bench is "the screen's own": its number means nothing from one build to the next.

| | The run |
|---|---|
| A row not in the record | fails |
| Moved by over a quarter more, and 2 more, on the eye metric | fails |
| Over half as many tiles again, and 4 more | fails |
| More frames left unresolved, an experiment not played to its end, no record | fails |
| Found in more or fewer frames | told (a flicker is counted by the frames looked at) |
| A row no longer found | told; the next `make smooth-record` takes it out |

The margins are chosen, not measured: one code gives the same rows each time, so they are there for a change elsewhere
that moves a picture a little. What they cannot see: a second fault of the same thing in the same step.

The record is written from the runners' walks, not the Mac's: it is the runners that check it.

## 3. What stands

The first survey, 2026-12-16, on main as of Stage 543 with Stage 529: all 80 experiments with a tutorial, 4.8
runner-hours, the longest shard 44 minutes. **761 rows stand, in 76
experiments**; `beer`, `boyle`, `kc` and `spectra` have none. `combustion`, walked again after the merge, gave its rows
again, number for number.

**Looked at in pictures** (`boiling_point`'s, from Stage 529's run):

- **A stand is there or gone at once.** At "Two low flames" the tripod under a beaker goes in one frame, and the beaker
  is left over its burner on nothing.
- **A thing taken from the cabinet is full size at once.**

Both are a grey metal against the wall, by 78.1 on the eye metric. 110 rows in 41 experiments are by that same 78.1 and
"the screen's own" (lighting and turning off a burner, a burette over a flask, a pipette put away). They are likely
these two faults; their pictures were not looked at.

**Told by their numbers alone**, the most frames first:

| Where | What | Frames | By |
|---|---|---|---|
| `crystal_violet`, "The violet fades" | the two cuvettes blink | 538 | 45 |
| `iodine_clock`, "The clocks again" | the two cuvettes | 441 | 21 |
| `lechatelier`, "Three tubes of the red" | the red's bottle | 87 | 152 |
| `buffer`, "The same acid into each" | the acid's bottle | 68 | 40 |
| `activity_series`, "Acid in four tubes" | the acid's bottle | 59 | 32 |

By area: `charles` "It expands" (361 tiles, but by 5 alone), `dumas` "Cooled" (318 tiles by 17), `specific_heat` "The
lump into the cup" (317 by 78).

### 3.1 A blind walk

The survey first called `combustion_ideal`, `freezing_ideal` and `thermometer_ideal` clean. They had read no pixel: a
pair shown side by side (GAME_SPEC §13.20) leaves the screen's own scene empty, its halves have theirs. Each half is
walked now (`SmoothScreen::set_half`), a row saying which, and a walk none of whose frames showed a thing fails `SM1`
and is refused by the record (`SmoothReport::shown`). Walked so, the three have 22 rows, the same in both halves but for
a frame and a few tenths.

## 4. Open

1. **The fixes**, a stage a family: the stands and what is taken from the cabinet first (the user, 2026-12-16), then the
   cuvettes and the carry.
2. **No short plays in the fast tier** (proposed with Stage 529): a jump is met a day after its land.
3. Stage 526 §7's items 3 to 8 and Stage 529 §5's 4 stand. Its 11 (the tripod) is seen to be so; why is not known.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1 | The record, its judge and self-test; `make smooth-check`, `smooth-record` | done |
| 2 | `smooth.yml`, read by the banner | written; its first run is on main, after the land |
| 3 | The first survey, the record written | done: 80 experiments |
| 4 | Signed off | by the user, 2026-12-16 ("land it, then fix the stands and cabinet items"): the 761 rows are where the ratchet starts |
