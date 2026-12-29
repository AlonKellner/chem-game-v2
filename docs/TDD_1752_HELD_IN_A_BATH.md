# Stage 1752: a vessel put in a bath is held in it

The user, 2026-12-29: "In "21 Cooling for a change", the small beaker placed inside the large beaker drops to the bottom, where it's below the
water line of the ice bath. The rule of placing an element in a bath is as follows: - The rim of the placed vessel is out of the bath surface with
some margin - The bottom of the placed vessel doesn't touch the bottom of the bath with some margin. Both should hold, and the restrictive one makes
the decision of placement."

## The rule (GAME_SPEC §6 "held in a bath")

| | |
|---|---|
| foot over the bath's floor | 5 mm at least |
| rim over the bath's surface, as the vessel itself raises it | 10 mm at least (a low dish: a quarter of its height) |
| height | the lowest where both hold: `Lab::Impl::bath_lift`, the one place it is reckoned |
| no liquid, or no deeper than 5 mm | no bath: it stands on the floor |
| a bath filled nearly to its brim | the vessel is held higher, its rim over the bath's own brim if need be; it never ends rim under |
| a pour into the bath, a second vessel | what is held is raised once its rim is under 7 mm over the surface, at 2 cm/s at most of the lab's clock |
| the bath goes down | it stays where it is: nothing lets it down but a hand |
| `at_mm` | means what it says, and is kept |
| not under the rule | a burner, a tied vessel, a syringe, a thermometer, an electrode, anything under a bell jar |

The margins were set by eye. The screen draws the vessel at the height the lab holds it (before, every inner vessel was drawn on the floor, Stage 900's
osmometer too), on a retort stand whose clamp passes over the bath's brim and reaches down to the rim.

## Three puzzles' ice baths

Their baths held too little water to fill the gaps in the ice, so the ice stood as a heap over the water and hid a rim that was clear of the water. By the
Judge's answer (question 1988) three hold as much water as ice now. The cup's temperature ten minutes after it is put in, the rule on in both:

| Puzzle | ice + water before | after | C before | C after | ice left after 30 min |
|---|---|---|---|---|---|
| 24 `cold_back` | 300 + 100 g | 200 + 200 g | 2.38 | 2.39 | 148 g |
| 28 `both_alone` | 300 + 100 g | 200 + 200 g | 2.67 | 2.68 | 138 g |
| 41 `four_clear_cups` | 600 + 200 g | 500 + 500 g | 0.26 | 0.29 | 435 g |

**They start at 0.01 °C, not 0.** Started at 0 °C such a bath freezes a little and passes through nought into melting, and beside so small a process the
steam that condenses on it (0.017 to 0.026 W) was told as a sign of its own for nine seconds, which Stage 1542 had ruled out (`sign_truth.23`, puzzle 41).
A bath in a 20 °C room melts, and these come to 0.006 and 0.009 °C by themselves within 20 s; started at 0.005, 0.01, 0.02 or 0.05 °C none tells
its steam in 40 readings over 20 s. The rule of the signs is as it was: any bath that starts at 0 °C with much water in it can still do so.

**What is seen:** as much water as ice, the pieces fill the water from floor to surface, so the bath is drawn as an even, cloudy pale blue. No single
piece can be made out, where the heap before was plainly ice.

**Left as they are, a heap over the rim at the start** (listed by `test_bath_held.cpp`; whether their solutions stand the vessel there was not looked at):
`first_crystal` (Puzzle rebuilds it by 2027-01-01, as much water as ice), `no_cold_bath`'s bowl, `copper_from_blue`, `clean_chalk`, `blue_out`,
`base_leaves` (100 g of ice in 15 g of water, 250 mL) and `salt_fire` (300 in 100 g).

**A heap the player makes.** Ice added to a bath until it stands over its water hides the rim again: the rule reads the water's surface. Reckoning from the
heap's top is a small change, but it holds the vessel out of the cold: `first_crystal`'s cup would be held about 3 cm up and be at 7.9 °C after ten
minutes, not 2.7. So it waits for that puzzle's new bath, then is decided. Owner Watch, by 2027-01-08.

## Tests (`native/tests/game/test_bath_held.cpp`)

| Phase | Test | Without the rule |
|---|---|---|
| 1 | puzzle 24's cup: foot and rim clear | fails |
| 2 | baths of 60 to 900 mL: both hold, and one of them exactly | fails |
| 3 | dry, a film, `at_mm`: on the floor, or where it is said | passes (a control) |
| 4 | a second vessel and a pour raise it, never in a jump; saved and loaded alike; on the bench again when taken out | fails |
| 5 | every puzzle bench with a bath | fails |
| 6 | drawn at the height it is held | passes with the rule off (held at 0, drawn at 0); fails where the screen does not lift it |
| 7 | puzzles 24, 28, 41: the rim over the ice too, for 30 minutes | fails, and fails with the rule and the old amounts of ice and water |
| 8 | puzzle 24 as a player may: the bath stirred, the cup out for a minute and back: 7.4 g of saltpetre | fails |

Each was run with the rule switched off by hand: `make fail-first` cannot build these cases on main, which has no `held_cm`.

passes on base: bath: on the screen, a tube carried over a beaker stands in it by the menu's "stand it in", drawn in it (Stage 71): its title alone changed, "drawn on its floor" being no longer so.

## Records

Four experiments stand a vessel in a bath and moved; made again on the runners, listed for the user (`make approvals`, after the land). A vessel held
off the floor touches less of the bath, so it cools, freezes or warms more slowly. What each experiment is asked keeps its answer:

| Experiment | Its last step ends at the lab's step | Its answer |
|---|---|---|
| `freezing_point` | 2397, now 2608 | the solution's freezing point -1.946, now -1.939 C (resolution 0.4) |
| `freezing_ideal` | 773, now 813 | the ideal water freezes at 0 C as before; the real one reaches -9.64, now -9.77 C before it freezes (0.6) |
| `mixtures` | 2238, now 2297 | boiling points 78.09, 81.37, 86.38, now 78.07, 81.35, 86.35 C (1.0) |
| `lechatelier` | 315, now 356 | every shift the same way as before |

Beyond their resolution are the baths' and vessels' own amounts on the way (ice left, water melted, salt dissolved): 17, 43, 15 and 17 readings.
