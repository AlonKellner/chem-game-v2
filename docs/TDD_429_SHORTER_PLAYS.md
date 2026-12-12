# TDD 429: the GPU's timing plays shortened (Stage 429)

The roadmap's T-DEV track. The user asked on 2026-12-12 for shorter GPU test runs and faster shader compiles ("Perhaps
we don't need to render as many frames as we currently do?"). This stage changes only `tools/pass_times.py` and the
Makefile's `pass-times`. Every digest, record and session is as it was, and so is every gate, train and land.

## 1. What was found

Over the three days to 12-12 the GPU's queue (`tools/slots.py gpu`, its history) ran 22.5 hours. 18.6 of them were
`pass-times`, and 15.2 of those were one session's (FPS, `stage-242`): 233 runs.

- **A run is its frames.** A census play (`data/plays/census.json` with an experiment's row, Stage 311) is 14,560
  frames: 150 opening and a person's 120 s of the screen at 120 frames a second. The last twelve runs (12-12 14:01 to
  14:39) took 113 to 127 s each. Their frames came to 66 to 192 s by the kept logs, so the window's opening (the
  snapshot, the import, the passes compiled warm) is about ten seconds of a run.
- **The census itself is done** (Stage 401's, all 77 experiments). What runs now are turn-about A/Bs:
  `make pass-times GOVERNED=1 PLAY=build/census/plays/census_<id>.json`, two versions, 2 or 3 turns each, on the
  whole census play. FPS reads each mark's median and mean (acting and waiting apart), its share over 8.33 ms, the
  CPU's parts and the rays' budget. The waiting mark is steady; 30 s of it is enough for an A/B (FPS).

## 2. Design

**`make pass-times SECONDS=S`** (`pass_times.py --seconds S`): the play shortened, so that no step is over S
seconds of the screen.

- A person's step plays at most S seconds (its `person`). A step's frames are at most S × 120, the play's frame clock.
- A step whose frames are what its gesture moves by is left as it was, because cutting it would leave the view or the
  focus somewhere else: a zoom's or a pan's frames, and the pace of a key held until something (`until`,
  `arrows_to`).
- Every version and turn plays the same shortened play, so an A/B compares versions as the whole play does, with no
  bias between them, on fewer frames. A census A/B at `SECONDS=30` plays 3,750 frames of its 14,560.
- The shortened play is written beside the logs (`build/profile/pass_times/<play>_<S>s.json`). The logs and the table
  take its name, so a shortened run never writes over a whole run's.

**Rejected for now: painting in windows.** The lab would step every frame and the pass paint, say, one second in four,
with the statistics taken from the painted frames. A full census would then take about a third of its time. But the
census is done, and after a gap the pass sees several steps' change at once, so its first painted frames read high
(retraces, restarts, corrections), and the governor starts each window cold (FPS). It would have to be measured mark by
mark against whole runs before anyone acted on it. It is in §5, Open, for the next census campaign.

## 3. Results

`census_molar_volume`, governed, on the M3 Pro (12-12). The whole play's row comes from FPS's kept log and the last
twelve census runs' lengths in the GPU queue's history. The shortened rows are two runs of `make pass-times GOVERNED=1
SECONDS=30`:

| Run | Frames | Opening, acting, waiting (median ms) | The run's seconds |
|---|---|---|---|
| The whole play | 14,560 | (FPS's log) | 113–127 |
| `SECONDS=30`, the source cold | 3,751 | 8.34, 8.34, 10.91 | 440 |
| `SECONDS=30`, warm | 3,751 | 8.35, 8.34, 11.15 | 37.8 |

- **A run is 3.2 times shorter**, so an A/B of two versions and three turns takes about 4 minutes instead of 12.
  The two shortened runs agree mark by mark, to within the machine's spread.
- **The first run of a source the device has not seen is its compile.** 400 of the 440 s compiled main's source
  cold (`LAB_COMPILE_WAIT`). That cost belongs to every GPU tool's first run after a shader change, and Stage 352
  cuts it (424 → 167 s against main).

## 4. Phases

| Phase | What | State |
|---|---|---|
| 429.1 | `--seconds` / `SECONDS=`, `shortened()`, its self-test (ctest `pass_times_self_test`) | built |
| 429.2 | One census play timed whole and at `SECONDS=30` on the GPU | done |
| 429.3 | The user's sign-off (2026-12-12: "Approved, land and proceed") | done |

## 5. Open

- **Painting in windows** for a whole census (§2): a host switch (the pass skipped on the frames between windows, the
  lab stepped), with each window's first half second left out, measured against whole runs mark by mark before it is
  used. It is FPS's to ask for when a census campaign comes again.
