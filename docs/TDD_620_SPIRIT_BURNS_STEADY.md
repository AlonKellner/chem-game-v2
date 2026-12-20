# Stage 620: a spirit burner burns steadily (fix forward of Stage 587)

T-BURN; R-SMOOTH-1 (§18 SM1). GAME_SPEC §3, the step guide. The inbox, on the user's behalf: question 21 (A: a stage
right after 616, an SM1 test that fails on today's main, methanol measured too, no smoothing of the drawing alone) and
question 25 (A: in the kernel; ASan, a self-test, the SM1 test failing on main, moved records landing first; "prefer
the kernel's own criterion to a lab-named list where you can").

| Phase | What | State |
|---|---|---|
| 620.1 | The cause, measured | done |
| 620.2 | An SM1 test of each fuel's lamp, alone and under a flask, that fails on main | done |
| 620.3 | The kernel's criterion: the guide reads no spent rate's driver | done |
| 620.4 | The self-test, ASan, the gate, the records, the docs, the sign-off | in progress |

## 1. What jumped, and why

Found in Stage 616's look: with its wick up, a propan-2-ol lamp's flame jumped in size from frame to frame. It was
not the drawing. The lamp's `burning` (what its zone released over the last step, over its nominal) swung between
0.6 and 5.5 in frames taken as the screen takes them (`Lab::run`, steps whole, at most 1/60 s). Methanol does the
same. Ethanol does too after a disturbance, and settles.

A spirit lamp's zone is a cell its wick's vapour passes through. Its gas law takes in a step all but a few e-folds of
the vapour the zone held as the step began: e^-9 in a step of 1/60 s, e^-2.3 in one of 1/240 s. So what the zone
holds as a step ends is what that step's wick brought, which grows with the step's length. The guide measured that
holdup as the burning's driver (Stage 175: a rated reaction's driver, as the step began against as it ends, within
2 % of itself). After any disturbance (a wait's end) the driver's change was 3 to 15 times its limit. The guide
shortened the next step, which brought less, then let it grow again, which brought more. The steps fell into a cycle
of 1/240 s and 1/60 s, one to three a frame, and what each burnt (what the step before brought) swung with them.

Measured, and ruled out: steps of any constant length (1/240 s to 2/60 s) all settle at 1.35, and so do fixed
advances and guided runs never disturbed. The tables, the threads, the journal, the invariants' checking and
`follow` change nothing. An experiment in the lab (not kept) that skipped the guide where its change was a lit lamp's
zone gave 1.35 from the first frame, one step a frame. That confirmed the cause; the inbox ruled out keeping it as the
fix ("a guide blind to the bench's next-biggest change is a hidden hazard").

## 2. The kernel's criterion

`Simulation::guide_after`, where each rated reaction's driver is measured: a reaction that took, in its step,
`GUIDE_SPENT` (1 - e^-2) or more of what its cell held of its own species as the step began has spent it
(`chem::guide_spent`). Its driver as the step ends is then what was brought in the step, not what the rate left, and
the guide does not measure it. What brings it is measured where it is: the wick's boiling, its heat, the zone's
temperature, the room's air. It is the inbox's "a cell whose holdup is fed and consumed within a step is judged by its
throughput", in the kernel's own terms. No lab-named set was needed.

Two e-folds: a step of 1/240 s, the shortest the guide took for the lamp, spends e^-2.3 of it, so the lamp is spent
at every step the guide chooses for it. A rate that takes less (a slow burning, a decay across its step) is followed
by its driver as before.

## 3. Tested

- `test_spirit_wick.cpp`, "spirit burner: of each fuel, ... it burns steadily frame to frame in the steps the guide
  chooses ... (SM1) (Stage 620)". Each of the three fuels, alone and under a flask of water: lit, its valve open, a
  wait of 120 s, 90 frames, then 120 frames judged. Each frame's burning must be within 2 % of the mean of the one
  before. No judged frame's last step may be led by the lamp's vapour (`Lab::guide_reason`).
  - On main: methanol 1.75 and 2.09 of its mean frame to frame (alone, under a flask); propan-2-ol 1.80 and 1.70.
    Ethanol holds.
  - Now: every one within 6e-6.
- `test_guide_spent.cpp`, "guide: a rate that took two e-folds ... (Stage 620)": the criterion on both sides of its
  threshold. The self-test: a rate that took 1 - e^-1.9 of its species, half of it, or none is followed, and so is a
  cell that held none as its step began.

- `test_guided.cpp` (Stage 515), the room's ethanol burning in a hot crucible as its mouth brings it: the same pattern
  as the lamp, now spent each step and read by what crossed the mouth alone (Stage 515's measure). Its bound stays
  0.2 K (the inbox: a fix keeps its convergence test's bound). Before main's Stage 589 was merged it ended 0.21 K
  off; on main with 589 it holds:

  | its guide | steps in its minute | the crucible | from the reference |
  |---|---|---|---|
  | as on main | 366 | 358.508 C | 0.120 K |
  | Stage 620 | 261 | 358.447 C | 0.181 K |
  | the reference (a tenth of the limits, steps of 1/120 s at most) | 7200 | 358.628 C | |
  | a twentieth, 1/240 s | 14400 | 358.631 C | 0.003 K |
  | a fiftieth, 1/600 s | 36000 | 358.633 C | 0.005 K |

  The reference converges to within 0.005 K and is the same with the rule or without it, so 0.2 K is a fair bound.
  Skipping the spent ethanol's driver costs 0.06 K here for 105 fewer steps; it stays 0.019 K inside the bound.

## 4. Found, not fixed here: a cut step's wake

A wait (a JSON command, SM1's exemption) is a run cut to end on its second. Its last step is short (1/600 s here, the
clock off the 1/60 s grid since the lamp was lit). The lamp's next step then burns only what that short step brought,
a sixth of its rate. Its zone cools by some 370 K and takes about a second to come back. On the way, its wick's top
passes a change (658 K to 768 K in a step) that rings for some twenty frames. Steps of one length, as the screen's
frames are, bring none of it; the test judges after it (its 90 frames).

The cause is the step's order, not the guide: what the zone burns in a step is what it held as the step began, so a
burning follows its feed a step behind. A step of another length shows that lag as a jump of their ratio. Burning
the step's own feed (the zone's rate after the wick's boiling) would end it, but it is a change in the order of every
step's processes, so it is left for a stage of its own if the inbox wants it. The screen's frames take whole steps,
and the player has no wait, so a player meets it only where a bench's file waits.

## 5. Records

Made again on the Mac (`make sessions`, `make records`, after main was merged: Stages 589, 607, 616). The sessions
held. Seven verify records moved, one of them beyond its resolution:

| record | lines | moved |
|---|---|---|
| separate | 5 | **beyond its resolution** (201 readings, the most by 3.67 of it): the funnel's last 0.0367 g of water (and its 0.69 mg of sulfate) now drains into the flask by step 7 (flask water 40.6570 → 40.6937 g); the funnel 19.535 → 19.543 °C, the dish 19.606 → 19.613 °C. Listed for the user (`make approvals`) |
| alum | 3 | within resolution |
| ammine | 30 | within resolution |
| combustion | 6 | within resolution |
| combustion_ideal | 3 | within resolution |
| heating_curve | 6 | within resolution |
| magnesium_oxide | 10 | within resolution |

`separate` failed 620's branch gate before main was merged (run 50632335857), so the move is this stage's: a rate the
guide followed to its last quanta is now taken as spent, and the funnel drains in the steps it chooses. Pace: alum's
fourth part takes 1432 steps at x100, 1545 before (`data/pace.json`). No golden record moved past its shares.

## 6. Open

- **A wait's cut last step disturbs the lamp about a second** (§4; the inbox, request 48): the zone some 370 K cooler,
  its wick ringing some twenty frames. SM1-exempt (a JSON wait), met by no player. To close it: burn the step's own
  feed (the zone's rate after the wick's boiling), a change in every step's order of processes; its own stage, asked
  of the inbox with its records' cost.
