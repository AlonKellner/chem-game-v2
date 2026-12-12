# Stage 404: a wait ends where what it waits for is met

GAME_SPEC §13.2 (the tutorial's waits), §3 (the step). Stage 257's Open: "the lab's sensitivity to its last bits".
Alum's and ammine's outcomes moved by percents at any change of a last bit, so each kernel stage met them as
knife edges. Stage 387 re-made alum's golden record with the user's approval, and 257 had done the same for both.

## 1. Where the chaos was

**Probe.** Eight benches per experiment, each with the room's temperature nudged by k·1e-9 K (k = 1…8). Each was
played strict on the runners and checked against the golden record.

**Before the change:**

| | within resolution | beyond | the most |
|---|---|---|---|
| alum | 0 of 8 | 8 of 8 | 354 resolutions: the dish at step 26, 495.0 °C against 529–530 °C |
| ammine | 6 of 8 | 2 of 8 | 2.06 resolutions: the bath's ice at step 22 |

**The cause, traced run by run** (`Lab::run`, each call's ticks and the dish's state):

- The tutorial is checked once per lab-second. The screen runs a tutorial's lab a second at a time and checks its
  step between seconds (`ui.cpp`, the guided batch).
- Alum's step 26 waits for "burnt alum left": its trihydrate under 0.0005 g. At that second's end the trihydrate stood
  at 0.000498978 g, a hair under. Meanwhile the dish heats at about 30 °C a second.
- A run nudged to a hair over waits one more second, and reads 528–530 °C at the step's end instead of 495 °C.
- Every wait has the same grain. The ice bath melts steadily, so each wait that ends up to a second later moves the
  bath's water at every step after it.

## 2. The change

A run watches what the step waits for, and ends where it is met:

- **`Lab::RunOptions::until`**: a list of `Watch` (`lab/quantity.hpp`). Each is a quantity of an item compared with a
  value.
  - The run reads its watches after every step, as alarms read their quantities (`watch_reading`: the quantity itself,
    never an instrument's).
  - It ends at the step after which they all hold, having not all held before it.
- **Cut steps.** Each step is cut where the rate of the step before says the last unmet watch will be met, plus a
  tick. This is Stage 117's rule for the `wait_until` command, with the same floor: the guide's least, 1/240 s.
  `guided_step` stretches a step that would leave a sliver before its limit, so the run lands on the crossing.
- **The memory is saved.** The rate needs the last step: its watches, what they read before it, and its length
  (`Lab::Impl::LastWatch`). It is saved in the bench record as `watched`, and digested, as the guide is.
  - So a run in pieces, from a save (Stage 299's mid-wait points), or replayed, steps as the run straight through.
  - A journal's run records its watches (`until`). Runs held open together have the same watches.
- **The tutorial's watches** (`Tutorial::watches`). A step watches each check it waits on, provided each is:
  - a species' mass (`above_g`, `below_g`);
  - a temperature (`above_c`, `below_c`);
  - a quantity compared with one value (above, below, at least, at most);
  - or `all` of such.

  Checks made by gestures (a place, a valve) hold while the lab runs and are left out. A step with a wait of any
  other kind watches nothing and is followed a second at a time, as before.
- **The screen** gives a tutorial's step's watches to both of its run paths: the stepping thread's batch, and the
  frame's own.

## 3. What moved

**With the change**, the same probe compared with its own un-nudged run (`data/chaos_play.sh`, kept out of the tree):

| | within resolution | the most |
|---|---|---|
| alum | 7 of 8 | 1.54 resolutions, the bath's water; the dish's 354 gone |
| ammine | 4 of 8 | 1.40 resolutions, the bath's water |

The reports are the same in every run, to 0.000 of a resolution.

**What is left.** The ice bath's water offset (about 0.015 g in 450 g, 1.5 resolutions of 0.01 g) begins inside the
crystals' wait. At about 827.7 s, alum's beaker, at 50 °C in the bath, parts from the un-nudged run in its air
(nitrogen and oxygen 3e-8 g) and in its temperature (1e-5 K). That is the exchange of air at its mouth, a knife edge
of its own: see Open.

**The golden records.** The runners' full run (every ctest entry) failed only golden records. There were 36 entries
in 32 experiments: alum is checked in four parts. Each moved because a wait now ends where its condition is met, up to
a second earlier than before:

- a reading taken at a wait's end moves by its own rate over that second;
- what is held over a wait (an ice bath, a dish) moves with it.

Every report stayed within resolution; the most was bell_jar's water's temperature, 0.32 of a resolution (29.46 →
29.78 °C). The sessions are as they were, digest for digest. Two records also changed shape:

- **magnesium_oxide**: one more line. Step 12's wait ("until it is all oxide") used to pass in the same second as step
  11 ended; now the run stops at step 11's crossing, and step 12 passes on its own.
- **dumas**: 682 warnings where 684 were. They are the same warnings at nearly the same times; the last two no longer
  come before the wait ends.

The user approved making the records again (2026-12-10). They were made here, on the Mac (`make verify-record
APPROVED=1`). The most each experiment moved:

| experiment | readings moved | the most (resolutions) | where | reading: recorded → now |
|---|---|---|---|---|
| dumas | 228 | 1.59e+03 | step 13 | warning 684 s: 1591.26 → 0 |
| hydrate | 44 | 1.17e+03 | step 7 | dish celsius: 511.358 → 394.58 |
| carbonate | 28 | 430 | step 5 | dish celsius: 501.422 → 458.426 |
| alum | 2700 | 353 | step 28 | bath water l g: 451.584 → 455.117 |
| ksp | 2151 | 116 | step 5 | filtrate_b water l g: 31.0683 → 29.9112 |
| heating_curve | 273 | 114 | step 10 | ice water l g: 6.15064 → 5.00707 |
| gravimetric | 1705 | 107 | step 18 | crucible uS/cm: 104.412 → 224.344 |
| titration | 389 | 78.2 | step 10 | flask pH: 7.97789 → 7.19611 |
| freezing_ideal | 168 | 73 | step 4 | bath water l g: 33.0784 → 32.3488 |
| freezing_point | 395 | 73 | step 5 | bath water l g: 33.0784 → 32.3488 |
| sulfate | 1826 | 71.5 | step 19 | crucible uS/cm: 192.324 → 299.333 |
| ammine | 8847 | 64.1 | step 22 | bath water l g: 120.903 → 121.544 |
| redox_titration | 2008 | 47 | step 19 | burette2 water l g: 34.7276 → 35.1976 |
| demo | 926 | 27.6 | step 8 | flask celsius: 421.236 → 418.478 |
| bell_jar | 46 | 25.5 | step 2 | jar kPa: 17.4345 → 19.9887 |
| vacuum | 173 | 24.3 | step 11 | flask uS/cm: 0.120469 → 0.137122 |
| copper_cycle | 1042 | 21 | step 14 | funnel celsius: 67.0382 → 69.1378 |
| vapour | 77 | 16.2 | step 8 | flask uS/cm: 0.165606 → 0.18016 |
| precipitate | 107 | 15.3 | step 7 | beaker water l g: 90.0718 → 90.2252 |
| separate | 351 | 8.39 | step 7 | flask water l g: 40.6674 → 40.5835 |
| carbonate_curve | 690 | 7.99 | step 10 | flask pH: 3.39906 → 3.47901 |
| specific_heat | 306 | 6.7 | step 16 | bath water l g: 146.482 → 146.549 |
| syringes | 46 | 5.65 | step 4 | s air celsius: 11.9817 → 11.4163 |
| quota | 531 | 4.85 | step 14 | flask water l g: 6.05716 → 6.00863 |
| vinegar | 743 | 4.46 | step 6 | m pipette water l g: 24.8561 → 24.8115 |
| antacid | 652 | 3.53 | step 10 | flask water l g: 23.1183 → 23.1537 |
| buffer | 472 | 3.51 | step 6 | t water water l g: 375.448 → 375.413 |
| rates | 1844 | 2.57 | step 28 | a45 celsius: 39.1648 → 39.4213 |
| hardness | 705 | 1.71 | step 2 | flask water l g: 24.9347 → 24.9176 |
| mixtures | 86 | 1.55 | step 11 | bath water l g: 143 → 143.016 |
| titration_curve | 313 | 1.16 | step 4 | flask water l g: 24.9267 → 24.9152 |

## 4. Tests

`native/tests/game/test_watch.cpp`:

- A watched run ends within a guide's least of its crossing: a flask heated past 25 °C.
- Its end moves smoothly with its threshold: 1e-6 K moves it by less than 1/240 s.
- A run in seconds, saved and loaded on the way, and replayed from its journal, comes to the straight run's digest.
- A tutorial's watches: a temperature, a species' mass, a quantity, all of them, and a gesture's check left out; none
  for a `not` wait, a step with no wait, or `between`.

## 5. Phases

| Phase | What | State |
|---|---|---|
| P1 | The probe: nudged benches on the runners; the cause traced | done |
| P2 | `Watch`, `until`, cut steps, the saved memory, the journal, the tutorial, the screen | done |
| P3 | Tests; the probe again | done |
| P4 | Golden records on the runners; the user's approval of what moved beyond resolution; records made again | done |
| P5 | GAME_SPEC, CHANGELOG, ARCHITECTURE | done |
| P6 | The user's look; signed off 2026-12-10 ("Approved, land and proceed") | done |

## Open

- **The beaker's exchange of air at its mouth** (§3): 1e-9 K in the room becomes 1e-5 K in the beaker at the moment
  it parts, and 0.015 g of the ice bath's water after it.

## The train's failure (2026-12-10)

The first train failed on `shares_drift` and, on the runners, on pace. Both came from the re-made records, and both were
fixed on the branch with no behaviour changed:

- **Shares.** Twelve experiments' shares were measured again on the runners (`make shares-record`): bell_jar,
  carbonate_curve, combustion_ideal, freezing_point, gravimetric, iodine_clock, seed, sulfate, titration,
  titration_curve, vapour, vinegar.
- **Pace.** Alum's four parts were recorded again from its new points (`make pace-parts`). Each wait now ends at its
  crossing, so the sample that holds a crossing takes more steps:

| Experiment | Most steps in one sample | All steps |
|---|---|---|
| precipitate | 135 → 183 | 3298 → 3339 |
| quota | 261 → 306 | 2586 → 2627 |
| standardise | 92 → 101 | 1415 → 1424 |

  Every experiment's total steps stayed within 4 %.
