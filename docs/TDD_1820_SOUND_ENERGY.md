# Stage 1820: every sound is paid for

The user, 2026-12-31: "I want an invariant of energy conservation to sounds. If sounds are produced without enough energy spent to make
them, the invariant should fail." GAME_SPEC §13.22 and §18 (AU2).

## The account

Each sound names its cause and the body that pays for it. A body's account of a cause is credited with the energy it lost (`ui_sound_spent.cpp`)
and charged with the sound heard of it (`Mixer::audit`): the mixer's own pressure at the listener's distance, over a whole sphere, before the
volume, the room and the limiter. The filters are linear, so each cause runs through its own copy of them and the parts add up to the
sound. What was lost and not heard falls away by e each 0.5 s. An account below nought is a fault.

**What pays is not what the sound was told.** An empty pipette's stream (Stage 1794) had a rate and a speed, so by its own figures it was paid for.
Its vessel gained nothing. So what falls is paid by the mass its vessel gained.

**By body, not by event.** A beaker set into another has energy enough for both their sounds. The still one's knock (Stage 1810) is the sound of its
own stop, and it did not move: it pays for its own knock and has nothing. Its ring is paid by the one set in.

| Cause | Paid by |
|---|---|
| landing | the mass its vessel gained, by its fall |
| motion | half m v² of what was set down |
| push | half m v² of the stopper or the cap |
| steam, gas | each bubble's surface and its rise; one that collapses, the pressure over its volume |
| flame, flow | the heat released; the gas let down from its tap's pressure |
| release | the gas's pressure over the room's, by its volume |
| break | the strain a crack lets go, pi sigma² a² t / E; burst, its gas's push as well |

The clock's cue (Stage 1359) is no event of the lab's, and no body pays for it. The audit is a test's; the game does not run it.

## The faults it finds

Put back into the code and played: the still beaker's knock (1810) is "big is heard by its motion with 4.92e-06 J it had not lost"; the empty
pipette's stream (1794) "cup_2 is heard by its landing with 6.57e-07 J it had not lost, first at 6.19 s". Both are in the self-test too, through the mixer.

Found on main, mended here:

1. **Glass cracking**: 5.7 mJ heard, where its crack lets go 1.0 mJ. Its blow was a share of a burst's, by ear. It is now the momentum that
   energy gives the glass it runs through. Its peak falls from the limiter's ceiling (0.89 of full scale) to 0.10.
   Its loudness is now the strain it lets go: by the law a small crack is softer than a large one, and one in thin glass than in thick (the lab's
   cracks are all 2 cm). No warning of danger hangs on its loudness: its picture and its message are as they were.
2. **A screw cap put on** was a rubber stopper's blow, by a cap that weighs next to nothing. It is its own momentum's now, 5 g at 0.2 m/s: peak 0.44 to 0.011.

## Heard, as a share of what was lost

| | share |
|---|---|
| set down on the bench | 0.03 to 0.3 % |
| a 50 mL beaker set into a 1000 mL one | 13 % |
| a pour, at 1x, 2x and slower | 0.16 to 0.18 % |
| a burette, a pipette's drops | 0.01 % |
| grains, on glass and into water | 0.00003 to 0.01 % |
| a fizz | 0.2 % |
| a boil | 4e-6 % |
| a flame; its gas's hiss | 1e-8 %; 6e-7 % |
| a stopper pushed home; pulled; popped | 4 %; 0.08 %; 0.02 % |
| glass cracking | 0.4 % |
| a bottle bursting | 35 % |

The highest in the older tests of set-downs was 43 %.

**Not mended: the burst.** It passes, but 47 J of sound out of 136 J is far more than any burst should give, and the limiter hides it. No
published share was read, so none is set as a limit. The Judge (question 2219): a stage of its own, by 2027-01-12, once a
published share of a vessel's burst going into sound is read; until then a known, unsourced figure, in the error ledger.

Stand-ins, no source read: a cap's 5 g, a tap's 20 mbar, a match's 10 J. Griffith's formula is the textbook's; the paper was not read.

## Everything else sounds as it did

15 s each by the screen, hashed on main's build and this one: a pour, a burette's stream, its drips, grains on glass, a fizz, a burner under a boil
and a stopper pushed in are the same, sample for sample. The audited mixer writes the same samples as the plain one.

## Tests

`native/tests/game/test_sound_energy.cpp`: the self-test; the samples unchanged; the played scenes of the table. No test of main's is changed.
