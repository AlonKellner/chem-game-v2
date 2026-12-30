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
| 9 | the three baths tell no process but their ice's melting for 20 s | fails with the baths at 0 °C (`sign_truth.23`) |
| 8 | puzzle 24 as a player may: the bath stirred, the cup out for a minute and back: 7.4 g of saltpetre | fails |

| 13 | at a person's pace, puzzle 24's cup dragged over its bath, stood in it, and dragged out by a press on it there: held clear, no frame of its way a leap | see `make fail-first` |
| 12 | puzzles 28 and 41 as a player may (`test_puzzles_1353.cpp`, `test_puzzles_1528.cpp`): the bath stirred, a cup out for a minute and back: 14.3 g of saltpetre and no salt; crystals (0.35 g) from the saltpetre water alone | not run |
| 11 | puzzle 41: the chalk beside the stand and each pan in the bath are what a press on them takes; the stand takes none | no stand to ask of |
| 10 | `test_sm1_rows.cpp`: `mixtures` 6 and 7, `freezing_ideal` 8 and 9, `freezing_point` 11 to 14 walked for what changes at once | the walks' rows below |

Phases 1 to 8 were run with the rule switched off by hand: `make fail-first` cannot build these cases on main, which has no `held_cm`.

passes on base: bath: on the screen, a tube carried over a beaker stands in it by the menu's "stand it in", drawn in it (Stage 71): its title alone changed, "drawn on its floor" being no longer so.

passes on base: mixtures: the third tube let down into the bath passes behind no clamp of the two that stand in it, nor before one, at once (Stage 1752): on main a tube in a bath has no clamp; it failed on this stage's 93e49591d (by 77.2).

## What changed at once (SM1)

The first walk with the tubes held (run 52616832566) found these. A tube held clear of its bath is seen, so what was hidden behind the ice on main
shows. All are gone; main's own rows at the same steps went with them.

| Where | Main | With the tubes held | Cause and mend |
|---|---|---|---|
| `mixtures` 7, a clamp | none | 77.2 | A tube on its way in was drawn before the clamps, one that stands behind them. A bath's stands are given before the vessels, so they are behind both; and the depth of a tube the bath will hold comes to the bench's by when its foot is at the mouth, not by a clock of its own (a syringe keeps its clock: its nozzle met the beaker a frame early, `smooth_screen.22`) |
| `freezing_ideal` 8, the bath | not found | 16.6 | The first speck of ice that floated took the place of the heap standing out of the liquid: the shader kept one cone of the two (`optics_trace.cpp`, the truth, keeps both). It keeps both |
| `freezing_ideal` 9, `freezing_point` 12 and 13: the tubes freeze | 10.3 to 11.6 | 14.4 to 18.3 | 1.3 mL of ice in one of the lab's steps at 60 times. Drawn coming over 0.3 s, as what is poured in is, the water it was going as it comes |
| `freezing_point` 14, both tubes | 11.2 | 13.9 | Ice that reaches the floor was drawn lower at once, and lower again as a block. It stands on the floor as high as it is, and what freezes on fills its pores, down to the block's height |
| `freezing_point` 11, the bath; 14, 8.0 | 11.7 | 11.7 | The lab packs what floats anew in a step (stirring takes it up, its last grains come to rest). Its span is drawn going over 0.3 s |

Only what is drawn is eased; the lab, its steps and its readings are as they were. Ice on its floor comes to be a block with what stands over its liquid
going evenly to none, so its top moves by 0.0186 cm in a second at most (`freezing_lab.5` allows 0.02; a first form, its packing going evenly, had 0.0213).

**Two older faults, each run with its mend alone taken out:**

| Fault | Since | With it back |
|---|---|---|
| An ease of a vessel's solids read their amounts as it changed them, so what lay of a solid got another share than its contents | Stage 764 | `freezing_ideal` 8 and 9 fails, by 22.0 (21 samples) |
| A tube's ice taking more room than its water, as the bath's ice melted, was taken for a tip of ice from one to the other | Stage 720 | `freezing_ideal` 8 and 9 fails, by 17.9 (21 samples); `freezing_point` 11 to 14 fails, by 14.4 (27 samples) |

A bed raised by more of the same solid was tried as a smaller case of the first: it passes either way, so it is not kept.

## Records

Five experiments stand a vessel in a bath and moved (`alum`'s move was found by the train, not by this stage: its request did not say it); made again on the runners, listed for the user (`make approvals`, after the land). A vessel held
off the floor touches less of the bath, so it cools, freezes or warms more slowly. What each experiment is asked keeps its answer:

| Experiment | Its last step ends at the lab's step | Its answer |
|---|---|---|
| `freezing_point` | 2397, now 2608 | the solution's freezing point -1.946, now -1.939 C (resolution 0.4) |
| `freezing_ideal` | 773, now 813 | the ideal water freezes at 0 C as before; the real one reaches -9.64, now -9.77 C before it freezes (0.6) |
| `mixtures` | 2238, now 2297 | boiling points 78.09, 81.37, 86.38, now 78.07, 81.35, 86.35 C (1.0) |
| `lechatelier` | 315, now 356 | every shift the same way as before |
| `alum` | 66255, now 66355 | the yield 75.020, now 75.015 % |

Beyond their resolution are the baths' and vessels' own amounts on the way (ice left, water melted, salt dissolved): 17, 43, 15 and 17 readings; `alum`'s list is the train's, 23 lines.

`alum`'s pace: its samples are cut again on the play that moved, and its old slow stretch (step 26, the water boiled off; owed to Stage 1376) counts
1718 steps in a sample over the 1691 owed, as main's own does on that cut. At 100x its last part takes 4045 steps over the 3994 owed: 19 are the cut's
(main's own 4013), 32 (0.8 %) this stage's. The three ceilings are written so, allowed by the inbox (2026-12-30).
