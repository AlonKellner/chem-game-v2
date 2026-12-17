# TDD 560: drops that part: an emulsion shaken and cleared

T-SEP-13, part 1 (`docs/roadmap/SEPARATION.md`; R-SEP-3, R-SEP-6). The user's choices (2026-12-17):

- **Shake and part** first: oil and water, shaken or stirred, turn cloudy with drops and clear over time; one year 1 experiment
  times the clearing. The separating funnel is a stage of its own after it.
- **By hand, moving it:** a stoppered vessel is picked up and moved quickly; how hard and how long sets the drops' size. A
  key does the same for who uses no pointer.
- **Soap** in a later stage, sourced: what makes an emulsion stand until it is spun.

## Phases

| Phase | What | Status |
|---|---|---|
| 560.1 | Sources: interfacial tensions, drops' sizes by the power put in, a batch's parting measured | Done: `docs/DATA_SOURCES.md` "Drops of one liquid in another" |
| 560.2 | Spec: the dispersed liquid as a column's state, its drop law, its invariant, the knob `mixing.parting` | Done: GAME_SPEC §6 "Drops" |
| 560.3 | The kernel and the lab: drops carried, risen, merged; a stirrer's and a shake's power | Done (§2) |
| 560.4 | The gesture, its key, the cloud drawn by its drops | Done (§3, §4) |
| 560.5 | `emulsion` (year 1), strict, by hand, free, by keys | Done (§5) |
| 560.6 | Records (the immiscible ones move: the user's approval), docs, the user's look | Done: no other experiment's reading moved, on main's Stages 553, 554 and 561 too; `emulsion`'s three changes at once that stand (the oil poured from the panel, the stopper put in, the cloud's first strip) approved by the user and kept in `bench/smooth/emulsion.json`; signed off 2026-12-17 |

## 1. What a shake does

100 mL cylinder, 50 g of water with copper sulfate, 25 mL of cyclohexane, stoppered; shaken at 1.6 m/s, four times a second
(10.2 W/kg) unless it says otherwise.

| Shaken | Drops | Clear again after |
|---|---|---|
| 5 s | 1.2 mm | 52 s |
| 5 s, gently | larger | 48 s |
| 5 s, hard | smaller | 53 s |
| half a second, hard | larger | 42 s |
| by the pointer, 40 px each way, 4 a second | 2.5 mm (2.9 W/kg) | |

The boundary on the cylinder's scale climbs at 7.1 mL/s for five seconds, as the drops rise. Then it creeps from 36 to 50 mL over
forty more, as the crowd under the oil merges. Merging is the slow part: shaken harder, the drops are smaller and yet it
clears hardly later.

**Held to its source.** Henschke's batch runs: the model's times 108, 140, 170, 210, 272 and 348 s against the measured 100, 140,
185, 245, 275 and 305, 10 % off at the root of the mean square. One constant, the asymmetry of two drops' film, is fitted to them.

**It spreads.** As first built the whole cylinder was cloud one frame after the first stroke, which SM1's walk found (Stage 526: nothing on the
bench changes at once). The cloud now begins at the boundary and spreads through both liquids, at its fastest the whole of them
in five turns of an eddy as wide as they, and slower while it is under a fifth of them (from a tenth as fast): its own eddies draw the clear
liquid in. A hard shake clouds the cylinder in 0.4 s, a gentle one in 0.9 s. These are design numbers, not measured ones. The times to clear
are unchanged: 52 s; 47.5 s shaken gently, 53 s hard.

**What it stands with goes with it.** A stopper, and a tube standing in a beaker, were drawn where their vessel stood on the bench, so a closed
cylinder carried by hand left its stopper in the air behind it, and a press brought its glass over the stopper (SM1's walk found that). Both
are now drawn where their vessel is drawn: in hand, shaken, let go and on its way.

## 2. A film with no temperature (the kernel)

The first oil to clear in a stoppered cylinder is a film 4 µm thick, 1.7 µL. With it T3 failed: the layer had no temperature. Its state
was right to the last figure, at the pressure where the search for it starts. But the search first tries four times that pressure, and
there a film has not the energy its vessel's gas would take squeezed so. It gave up. `pressure_root` now takes a shorter
step, the factor's square root, where there is no state so far off. Where it found a root before it finds the same one, bit for bit.

The experiment played through without a word of this: a session with its invariants checked (`chem_tool run`) is what showed it.

**Two more, after the sign-off.** Shaken for 32 lengths of time (0.25 to 8 s), the cylinder stopped the lab in six of them; the played
experiment, at one length, met neither. Found by a picture of Stage 569's funnel, shaken for two seconds.

- **T3 again, three times:** a film of 0.8 µL. Its state was there, a part in 1e9 from where it was sized. The search had gone to twice the
  pressure, had found a state there at 670 K, and met none on its way back. `pressure_root` now looks beside its start
  (`pressure_root_near`) where the first search finds nothing; what that one finds it finds as before, to the bit.
- **P1, three times:** the emptied oil beaker, open, as its last film dries. 477 quanta of cyclohexane hold 0.045 of a quantum of water at
  their balance, and whole numbers make that none. Pure, the film's vapour is off its balance by that share (0.23 J/mol), more than all
  that is left of the film makes up: it should be gone. A mixed liquid the solve leaves under a micromole is now finished by the step's
  own settling, a reaction at a time to its last quantum (`Simulation::project`). The check is as it was.

Each has its kernel test, seen to fail without its fix. No digest moved.

## 3. By hand, by key

- The gesture reads the pointer over 0.6 s, so a vessel carried to and fro is not shaken.
- S shakes what is in hand or, with nothing in hand, the one vessel chosen. A tutorial's "click" chooses and takes nothing up, and who plays by
  the keyboard has no hand to move.
- **A prediction's field kept the keys** after the prediction was made: S, and the clock's `[` and `]`, did nothing in any experiment that
  opens with one. Fixed.

## 4. The picture

The cloud is a haze by height from its drops' own scattering, with the drops drawn one by one on it (Stage 316's flocs, let rise).

On the screen: milky pale blue while shaken; a second after, clear blue at the foot; then three bands, clear water, cloud, clear oil, the cloud
thinning from both ends. A frame takes 1.5 ms still, 2.5 to 4 ms shaken, at the whole bench's view.

## 5. The experiment

`emulsion`, year 1: predict how much larger the oil's surface is in 1 mm drops (320 times); pour, stopper, log the boundary, shake, let it
stand; report how fast the clear water climbs and how long it takes to clear. 57 s of the lab's time.

## Open

- **Three liquids** shaken together part at once. One cloudy layer a vessel.
- **A cloud poured out** parts where it lands.
- **What is dissolved** is left out of the drops' index: a strong solution's drops would show a little less, or more.
- **With a solid held up** among the drops the haze takes the solid's colour.
- **The splash** in the space over a shaken liquid is not drawn.
- Next: a separating funnel; soap.
