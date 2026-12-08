# TDD 299: a land's gate without its long tail (Stage 299)

The user asked for this on 2026-12-08, after Stage 298: "What else can we do to make a land faster from end to end?",
then "Yes, claim a stage for 1 and 2", and chose: "Both, A now, if any are still long after that - apply B and move
them from the land gate to the main checks".

- **A.** A long sequential run is split at points recorded from the golden record's own run. Its parts run side by
  side, each held to the record.
- **B.** What is still long after A leaves the land's gate for main's full gate, which runs after the land.

**Bit:** tooling and tests only. Every digest, golden record, session and pinned value stays as it was. Alum's golden
record was made again with its points: "the same, digest for digest".

## 1. What was found

A land's full gate (the pre-land, the train) is a build, then 8 shards of 3 ctest jobs on 4-vCPU Linux runners. Its
wall time is the build plus its slowest shard. In the 296 train (run 48032236471), the shards took 7.8 to 13.6 min,
but shard 6 took 18.4 min. Its entries add up to 1,545 s by the cost file, or about 515 s on 3 jobs. It ran 1,082 s,
because three entries ran side by side for most of it:

| entry | the cost file | that run |
|---|---|---|
| pace_alum | 305 s | 969 s |
| lab_tests.alum_lab.3 (alum, strict) | 175 s | 868 s |
| lab_tests.recorder.1.3 (its alum leg) | 253 s | 709 s |
| lab_tests.alum_lab.5 (alum, free) | 170 s | 683 s |
| lab_tests.cabinet_tabs.13 | 430 s | 453 s |
| lab_tests.ghost.1 | 187 s | 435 s |
| lab_tests.bent.15 | 495 s | 417 s |
| lab_tests.knobs_rates.9 | 265 s | 310 s |

- **Alum's entries are the four longest, and each is one sequential play** of the same experiment: its strict run
  (verify, pace, the recorder's leg, alum_lab.3), its person run and its free run.
- **One step of alum's strict run takes 86 % of its CPU.** Step 19, "Dry on the suction", is a wait of some 11,000 lab
  seconds. Points between steps alone gave two parts at CPU shares 0.02 and 0.88: no split at all.
- **The cost file's figures are not what a shard sees.** Alum's entries ran 3 to 5 times their figure when they shared a
  runner. The plan's balancing (LPT on those figures) cannot see that.

## 2. The design

### A: points

- **A point** (`chem-verify-point/1`) is where a strict run stands. It holds the screen's resume point (the lab's save,
  the screen's work, the tutorial's state), the frames' debt, the screen's seconds, the lab's digest, and whether it
  stands in a step's wait (`mid`). `Pupil::point`, `Pupil::from_point`.
- **A point in a wait** is taken at the top of `Pupil::watch`'s loop, before the frame. A run resumed there skips that
  step's gestures (made already) and goes on waiting. A part ends at a point in a wait when it first stands there
  (`VerifyOptions::end_at`), or after a step (`last_step`).
- **Recording, two runs.** `chem_tool verify ID --record DIR`, for an experiment `bench/verify/parts.json` parts in N:
  - the record's run notes every place it stands, each wait's frame and each step's passing, with its thread's CPU so
    far;
  - the N-1 places nearest the CPU's shares 1/N, 2/N, ... are chosen;
  - a second strict run, the same digest for digest, takes the points there: `bench/verify/ID.points.jsonl`, a line a
    point with its place, the record's lines before it, the digest of the record's line it follows ("after": what keeps
    a point from going on after its record is made again), and its CPU share.
- **A part is checked against the record** (`chem_tool verify ID --check DIR --part K`):
  - its point must be the record's (its "after" the record's line), else `MOVED ... make verify-record`;
  - its lines are compared with the record's own from the point's line (`golden_compare` on a slice);
  - it must end at the next point with that point's digest ("part K ends at its point, digest for digest"). This also
    holds a part that begins and ends inside one step, which has no line of its own.
- **ctest:** an experiment in `parts.json` gets `verify_golden.ID.K` for each part and `verify_golden.ID.person` (its
  person run, `--times-check`) in place of `verify_golden.ID`.
- **pace's parts.** pace's play is verify's strict run. `chem_tool pace ID --part K` plays part K from the same points;
  its steps are held to the record's part (`tools/check_pace.py TOOL ID --part K`), and its CPU to the whole's floor.
  The parts' record is made from the parts' own runs (`check_pace.py --record-parts RUN...`), with the points' digests:
  a part run against other points fails ("ended": `--record-parts` again).
- **The recorder's legs** (`tests/support/legs.hpp`): each tutorial is split at its record's points between steps.
  Where a step has points in its wait, a leg goes on from the last of them once the step's gestures are made. Each step
  still has its "before" view (before its gestures) and its "after" view (its end), and its every gesture is located
  and recorded. The wait in between is the record's, which verify's parts check.
- **alum_lab.3** (alum followed strict, its report held) starts from the record's last point.

### B: main_only

- **`tools/ci/main_only.txt`**, one regex a line with its reason, like `mac_only.txt`. A land's gate (`land/**`, the
  full level) leaves those entries, and every entry that needs a fixture one of them sets up, out of its share
  (`remote.py share ... --leave`).
- **Main's full gate runs them** (`main.yml`, "main (full)"). It starts from the land's gate state, so it runs what the
  land did not pass. A failure there is main's verification failing: `!! main's verification failed`, fixed on a
  branch.
- **Not touched:** the stage's own pushes (the commit level, 10 s limit as before), `make remote-check`, the sanitizer
  runs, `LAND_CI=0` (the local fast tier).

## 3. Tests

- `lab_tests.verify`:
  - dilution and kc in three parts between steps: every part golden "the same", the joined lines the whole's;
  - rates in three parts at points in waits a third and two thirds of the way through, taken by a second run: each
    part the same, each ending at the next point's digest, the joined lines the whole's.
- `lab_tests.recorder` (8 parts): every tutorial's legs, alum's step 19 from its last point.
- `lab_tests.alum_lab.3`: from the record's last point, the report held.
- `check_pace_self_test`: a part's record, its points' guard.
- `remote_self_test`: a land's share leaves the entries named and what needs their fixtures.

## 4. Measured

(on this Mac; CI below)

| run | the whole | its parts |
|---|---|---|
| `chem_tool verify alum --check --part K` | about 5 min | 93-98 s each, side by side |
| `chem_tool pace alum --part K` | 5.4 min | about 1.5 min each |

- Alum's points: three, all in step 19's wait, at CPU shares 0.25, 0.50 and 0.75. The file is 2.3 MB (780 KB a point:
  the lab's save); git stores it compressed, about 31 KB a point.
- pace's parts: 12,762 + 8,592 + 8,096 + 12,635 lab steps, against the whole's 42,539 (a sample at each boundary).

**On CI's runners** (`make remote-check`, run 48054139502: alum's 26 entries on 2 shards of 3 jobs, every one passed;
the points were recorded on this Mac and hold on Linux bit for bit):

| entry | the 296 train | Stage 299 |
|---|---|---|
| pace_alum | 969 s | 4 parts, 166-215 s |
| lab_tests.alum_lab.3 | 868 s | 158 s (from the last point) |
| the recorder's alum leg (recorder.1.3) | 709 s | the longest part 245 s |
| verify_golden.alum | (cached) | 4 parts, 158-222 s; its person run 242 s |
| lab_tests.alum_lab.5 (free) | 683 s | 645 s: to main |

**B's list** (`tools/ci/main_only.txt`): what was still over 300 s on CI after A. alum_lab.5 (alum free: its own play),
cabinet_tabs.13 (453 s), ghost.1 (435 s), bent.15 (417 s), knobs_rates.9 (310 s); and chem_tests.column.2 (447 s),
found by this stage's pre-land. A land's share is 2,191 of 2,197 entries.

**This stage's pre-land** (run 48058548794, main merged; 2,172 of 2,192 entries run, the 5 left out): 20.4 min of
wall time, against the 296 train's 26.9. Build 4.0 min, shards 8.1-13.5 min (starting 4.0-6.8 min in: runners'
queue), the slowest entries chem_tests.column.2 447 s (added to main_only.txt: the 296 train had not run it),
verify_golden.solubility 191 s, pace_alum.0 191 s.

## Open

- **This stage's own pre-land and the next trains** are the measure: a land's slowest shard, against the 296 train's
  18.4 min (build 8.4 min first).
- **A lab_tests entry in main_only.txt is a case's number.** A case inserted before it moves it: the case then at that
  number is left instead, until the list follows. A label (the case's hash) would hold; not done.
- **alum's person run is played twice** (`verify_golden.alum.person`, 242 s, and `lab_tests.alum_lab.4`, 202 s).
  Either could go.
- **The cost file's figures understate entries that share a runner** (alum's: 3 to 5 times). The plan's balance rests
  on them.
