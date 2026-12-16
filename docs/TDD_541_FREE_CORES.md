# TDD 541: a build starts on the cores that are free (Stage 541)

Proposed with the KPI measured again on 2026-12-16 (Stage 506's follow-up) and approved by the user. T-DEV.
**In short:** no behaviour of the lab changes, and no record does. A build starts on three free slots of this machine
where it waited for six, and a build soon done has places of its own.

## 1. What was found

- **The KPI, 2026-12-16 14:23:** 2.672 h wasted a landed stage over 72 h (86 landed), where 2.409 the day before. The
  delay to land fell (1.31 h a stage to 1.17); the waits for this machine's slots doubled, 24.9 h to 53.5 h. Over the
  last 24 h they were 21.4 h beside 23.4 h of delay, the GPU's own 2.1 h of them.
- **Runs of six went one at a time.** Ten slots, and most builds ask six (half the cores): a second never fitted, and
  four slots stood idle, the queue behind it. Runs of six were 12.5 h of the 19.4 h waited for slots in 24 h. The
  slots were about half used in the busiest hours (48 to 52 %).
- **The short waited for the long.** Builds of under ten seconds waited 6.0 h in 24 h for 0.8 h of work. A short run
  may pass those ahead only where it ends before any of them could start (Stage 283), and its estimate is long where
  the compiler cache answers.

## 2. The design (`tools/slots.py`)

- **Narrow:** a build or a picture (`NARROW_KINDS`) at the head of the queue takes what is free, `LEAST` (3) slots or
  more, up to what it asked; its `-j` or `--jobs` is cut to what it got (`with_jobs`). A command that names neither
  cannot be held to fewer, and waits for its width.
- **Not narrow:** a gate (it chooses what it runs by its cores: narrower, it would check less), a test, a record.
- **Places beside the slots** (`QUICK`, 2) for a build or picture expected to take `QUICK_S` (15 s) or less, where no
  slot would take it now. They are the two cores kept for the screen and the GPU's driver, so they are closed while
  the GPU is held and while a game's window is open (`quick_open`), and to a build of a tree another builds
  (`tree_free`).
- The history keeps what a run asked and whether it had a place (`asked`, `quick`); `slots.py status` and `report`
  (`make local-waits`) say both. A place's holder is written with no slots, as the copies of this tool in trees that
  have not merged main add them up.

## 3. What was checked

- **Replayed:** the 72 h of runs to 2026-12-16 14:23 (some 6,200 but for the GPU's), each asked when it was. Today's
  rule replayed waits 33.6 h where 35.7 h was waited (the refused aside). A run is lengthened by what is busy beside
  it, as measured on the history: 2.4 % a busy slot (±1.5; 153 runs of 21 keys). Hours waited, and waited and run:

  | Rule | Waited | With the running | 99th percentile | Over 5 min |
  |---|---|---|---|---|
  | as it was | 37.9 | 90.8 | 5.2 min | 67 |
  | places alone | 29.1 | 83.1 | 5.0 min | 54 |
  | narrow alone | 18.1 | 73.8 | 3.3 min | 17 |
  | every kind narrow, and places | 8.8 | 69.2 | 2.4 min | 4 |
  | builds narrow, and places always open | 11.5 | 67.3 | 2.8 min | 10 |
  | **builds narrow, places closed beside the GPU or a game** | **13.6** | **69.3** | 2.9 min | 13 |

  With 5.4 % a busy slot (two errors up): 40.3 h as it was, 15.8 h so. From two slots, not three: less waiting, more
  running, worse together. The waiting alone is not the measure: narrow runs are longer, and the sum counts it.
- `tools/slots.py --self-test` (`free_cores_self_test`): whole runs of it with slots held: six free, six jobs; four
  free, four jobs; a test refused there; two free, a short build in the places with two jobs, a longer one not; the
  places closed by the GPU's holder and by a window, open again once the holder is gone.
- **Beside a fuller machine** (2026-12-16 15:33, every slot held, 6 and then 10 cores kept busy, three turns each,
  `data/plays/cost.json` with its steps cut to a second):
  - a player's frame, the governor on, is 2 to 7 % longer on the mean (pouring 6.35 to 6.79 ms, carrying 6.38 to
    6.50, settled 2.67 to 2.77), every mark's mean under 8.33 ms; the worst frame of a pour 41 to 45 ms;
  - the passes' own milliseconds are the same (within 1 %) settled, pouring, stirring, fast, in the infrared and
    starting again; a vessel carried reads 5.99 to 6.84 and the rest after a pour 4.05 to 4.75. The ten always came
    after the six, so a drift of the machine's is in these too.
- The first real build through it (a cold `make chem-tool`, asked 15:02 with the machine full): on four slots, 12 s;
  it had waited 6.6 minutes behind the queue of older copies (541.2).
- The scripts: `~/Library/Caches/chem-game-v2/wip/slots-width/`.

## Open

- **541.1** After some days: the local waits a stage (0.62 h over 72 h, 0.89 over 24 h), and the builds' own minutes.
- **541.2** A branch's copy of this tool is its own until it merges main: an older one at the head of the queue still
  waits for six.
- **541.3** A study of two versions on the GPU reads up to some 15 % more of a carried vessel where ten cores are busy
  beside it and not six, which is now more often: its turns are taken about, so both versions meet it. If studies come
  out wider, the narrow starts can be held back too while the GPU is held.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Found: what waits, and why | done |
| 2 | The rules replayed on 72 h of runs | done |
| 3 | `tools/slots.py`, its self-test | done |
| 4 | The GPU's timings and a player's frame beside a fuller machine | done |
| 5 | Docs: WORKFLOW, this TDD, CHANGELOG, ARCHITECTURE | done |
| 6 | After the land: 541.1 | open |
