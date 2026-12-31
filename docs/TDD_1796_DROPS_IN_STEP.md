# TDD 1796: each drop heard as it lands

The user, 2026-12-31: "dripping is special, it should be synced to actual drops which fall, drops are simulated and should
not have two different unsynced representations."

**Before.** The screen gave the mixer a rate (`drips_ml_s` over `drop_ml`), and the mixer ticked drops of its own at it, six in
ten of them heard. The lab has each drop: when it left, how long it falls, how much it is.

**Now, one representation.**
- `Lab::Impl::aired`, the one place that lands drops, keeps each it landed in the last second (`Air::fell`; derived, not saved).
  `ItemView::drop_falls` is those and the ones still aloft: when each left and lands on the clock, its volume, its speed (its
  fall's, with its lip's), its vessel.
- `Impl::sound_scene` keeps the clock it has heard drops up to, and gives the mixer each that lands between there and what the
  picture draws, with that frame (several of one frame as far apart as they landed). An undo starts it again from now. A pause leaves it.
- The mixer rings one bubble a drop: half the drop's radius, a swing of 0.03 of it at 1.4 m/s and as the speed (the energy as
  the fall's). 0.03 is the root mean square of the random swing every bubble had. The rate, its random share and
  `Source::drops_per_s` are gone.
- Bare glass, or a film thinner than that bubble: a soft blow on the floor by the drop's momentum.
- A stream is heard by the lengths of it that land now, no longer by what leaves the tip.
- At 10x and past it nothing is heard, and nothing that befell then (drops, knocks, pops) is heard after.

**Not heard**: a drop onto the bench or its puddle (no vessel to sound), and a stream running off a vessel's foot.

| Test | Where |
|---|---|
| at a person's pace each drop heard once within a frame of its landing: pipette, burette, lip | `test_drops_lab.cpp` |
| the sound lands as many drops as the lab, frame by frame: the same three, at 1x and 2x | `test_sound.cpp` |
| one ring a drop, not before it lands, energy as its speed squared; none saved up from 10x | `test_sound.cpp` |
| changed: Stage 725's and 1182's cases gave the mixer a rate of drops; they give it drops | `test_sound.cpp` |
