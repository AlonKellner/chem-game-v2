# TDD 1746: the first moments of a liquid that comes in at once

Main's walk of yield, step 14: the funnel changed by 6.2 over 4 tiles in one frame (SM1; reported:1798558353). Made smooth, not
recorded. GAME_SPEC §12.3 (Stage 666's paragraph), §12.8, §18 SM1.

The lab lays a command's pour whole, and the screen draws it coming in over 0.3 s (Stage 666). Four things were wrong in its first
moments. The third is the row; the first two were found on the way to it, and a player meets them in the same pour; the fourth is
another row, given to this stage.

1. **It rose by its volume.** A funnel is a point at its floor, and a cone's height goes as its volume's cube root, so a volume eased from
   nothing has a height that leaves the floor at no finite speed: 0.129 of the way up a separating funnel in one frame of a sixtieth, where
   a smoothstep's most is 0.083. Now the share is the surface's height (`stands_at`, by the vessel's own `level` and `volume_below`): for a
   first liquid, more of what is there, what is lost off the top, a layer, and a vessel emptied at once.
2. **It held all its grains from the first.** What a liquid holds up was all in the part drawn: 0.002 g of copper oxide read 16,000 a
   centimetre in the first of 60 mL, 0.026 once it was in. Now a first liquid part of its way in has as much of them
   (`ItemView::brought`), as thick as the lab's.
3. **The dew's edge was the lab's.** The dew inside a vessel is drawn from its liquid's edge up. The scene puts the drawn liquid's edge there
   where one is drawn; where none is, what the screen gave stood, and that was reckoned from the lab's liquid, already whole. So at the
   first moment, none drawn yet, the dew under 13.1 cm was gone for one frame, and back in the next. Now it is reckoned from the liquid
   drawn. Older than Stage 1738: until then the solutes stood in the vessel from the first moment (0.085 mL here), so a
   liquid was always drawn, and hid it. 1738 took them away, rightly, and the row came.
4. **Two changes at once were taken back oldest first** (alarm 1975: main's walk of copper_cycle, step 17, 41.2; on this branch the same jump at
   steps 14 and 16, 41.0 and 40.6). A wash is laid on the funnel's paper whole and, in the same frame of the screen, the lab's clock runs on
   and some of it goes through: 10.07 mL in, 1.54 out. What has yet to be drawn come was taken from what was left, 9.81 mL, so the funnel
   with 1.27 mL in it was drawn dry for a frame. Now the newest is taken back first: at its first moment that is what was drawn before it.
   Which steps show it depends on where a frame falls among the lab's steps, so the row wandered (14, 15, 17 on main; 14, 16 here).

| Phase | What | Test (each fails without its mend) |
|---|---|---|
| 1 | in and out by the height | `a liquid that comes in at once rises by its height ...` (`test_level_eased_1746.cpp`): the funnel fails on main; the flask and the beaker pass there too, and guard |
| 2 | its grains come with it | `a first liquid that comes in at once is at no moment thicker with what it holds up than when it has come` |
| 3 | the dew's edge | `yield: the slurry poured on the funnel's paper at once: the dew on its glass stays ...` (`test_sm1_rows.cpp`), the row itself |
| 4 | the newest first | `a pour in and one out before it is drawn ...` (`test_level_eased_1746.cpp`: 2.28 cm at once before); `copper_cycle: a wash poured on the funnel's paper ...` (`test_sm1_rows.cpp`), the row itself: 41.0 before |

**How it went.** 1 was first taken for the row's cause by its look, and 2 after it: both mended, the row stood to the last digit. It was found by
putting the scene before into the scene after, a part at a time, until the change was gone: only the prints' images carried it.

**The first test's law** is a smoothstep's own greatest speed (1.5 times its mean) and a tenth, set first and not changed. What it reads was
mended twice: a frame is a sixtieth (what goes is eased by the lab's 60 steps, so at 120 frames a second every other stood still), and
a height under a puddle's is read as the puddle's (a liquid spreads over a floor 1.7 mm thick, by the game's own `surface::puddle`).

**Left.** yield step 15's 73.3 is another row and older (reported:1798456632). Two liquids poured in at once within 0.3 s of each other: the
first's grains are drawn whole when its own time is up, the second still coming. A powder that lay in the vessel is held up at once, as the lab
has it, not as its liquid rises. Neither has been seen in a walk.
