# TDD 1319: a floor puddle after a command's transfers

Found by Flow while building puzzle 68 (Stage 1316): all of the soda into the water, filtered by hand, the used funnel taken off and set down,
then 24 mL of acid poured at once. Both asserts of `Lab::Impl::puddle_at` fire on that pour: "the topology changes at a step boundary only", then
"no such cell". A 30 s wait between makes them go.

Why, the same as Stage 1279's: a command's transfers are already the next step's, so the step after it is under way from its start and the world
makes no cell in it. The funnel's wet outside has a new place on the floor to run to; no puddle is free, and a new one is refused. A release build
went on with a puddle that has no cell.

The rule (GAME_SPEC §4.3): where a new puddle would be needed in a step already under way, there is none yet (`puddle_at` gives no cell), and
what would land there waits for the next step's boundary:

| Who asks | What waits |
|---|---|
| a coat run down a vessel's outside (`set_brims`) | its run, on its wall; asked before anything of the run is moved |
| what is aloft from a tip taken away (`air_lands`) | it stays aloft |
| a vessel that bursts (`shatter`), after another in the same step | its contents go by the tray, whose liquid comes to the floor at the next step |
| the tray's own liquid (`follow_puddles`), a crack's slit, a ring's spill | tried again at the next step |

A puddle that is there, or a free one, is used as before, and so is every step begun at a boundary.

| Check | Where |
|---|---|
| A dish still running over is moved, powder is tipped elsewhere, 60 s: nothing reported, a second puddle at its new place, the water all there | `test_puddle_boundary.cpp`; without the mend two reports and one puddle |
| Puddles, over the brim, 1279's air cell as they were | `test_puddles.cpp`, `test_over_brim.cpp`, `test_aloft_boundary.cpp` |

Not tested by a play of its own: the bursting vessel, the crack and the drops aloft.
