# TDD 1738: a liquid drawn as it comes in keeps the index of what it is made of

Main's smooth walk of `ammine` crashed (run 52436608510, 2026-12-29). Behind it is a fault of the game's picture, which a player meets:
pour a mixture of ethanol and water into an empty vessel, and for a few hundredths of a second the liquid drawn bends light as nothing does.

**What happened.** A liquid new in a vessel is drawn growing from nothing over 0.3 s (Stage 666): its volume and all it holds are
scaled together. What a mixture takes beyond its parts' own volumes (Stage 558: ethanol and water take 3.6 % less) was not. Early in
the fill the shrinkage is as large as the liquid drawn, the volume they are counted in comes to nothing, and the index by
Lorentz and Lorenz goes to 234 and then to the root of a number under nought. In ammine it is the filter crucible of step 13:
0.78 mL drawn, -0.76 mL of shrinkage.

**Why the walk crashed, and on an x86 alone.** A ray through such a liquid lands at a place that is no number. The pass's own code
on the processor (`wall_at`) made that place a table's index: far outside it on an x86, 0 on an ARM.

**Since when.** Since Stages 558 and 666. The merge of Stage 1699 walks ammine past step 13 (its walk was cut by its limit in
step 27) and that of Stage 1710 crashes. The fault is in both; that 1710 changed only which moments the walk looks at (the index is
no number for some four milliseconds) is likely, and was not shown.

| Phase | What | Test |
|---|---|---|
| 1 | What a mixture takes is scaled with its contents as a first liquid comes in, and goes a share of the way with them where a liquid turns another at once (Stage 764's tint; its layers too) | `a liquid drawn as it is poured keeps, at every moment, an index between those of what it is made of (Stage 1738)`: six pours, each looked at every millisecond; all six fail on main |
| 2 | A walk refuses a scene that holds no number (`scene_no_number`: its table, its bodies' shapes, its spectra), names the first, and does not read it | `smooth: a play whose scene holds no number for two frames is refused by SM1 ... (Stage 1738)`; `smooth_record.py --self-test`: such a walk is never the record's |
| 3 | A first liquid comes in with the room of all it has dissolved, and a vessel's liquid all gone at once goes with it (`solution_of`, as a layer's `solution_ml`): the level was moved by the liquid's volume alone | `a liquid that comes in at once rises from the floor with all it has dissolved, and one that goes at once goes from where it stood (Stage 1738)`: water, strong brine, ammonia; fails both ways without it |

**Phase 3** was found by the walk with phase 1's mend: a new change at once in ammine's step 28, 1 M ammonia poured on dry blue crystals.
From its first moment the ammonia stood a millilitre deep, what it has dissolved, and the crystals' pile was a flat dark band at once.
The base has the same change (read by the truth at the same moments: 130 samples by 0.65, 116 by 0.28 with phase 1), and its walk did
not find it. In the test's beaker the 0.2 mol of ammonia stood 2.2 mm deep at once (5 pixels), and left 1.7 mm of a fall as it was
emptied; now 0.2 and 0.15 mm, half a pixel at most, as plain water. The test's limit, a pixel, was set after two that measured
something else: a thousandth of the depth (plain water, with nothing dissolved, does not keep it: its meniscus and the first of the
pour), then a twentieth of a pixel from water's own (brine's meniscus is another).

**Step 28, seen.** Drawn by the truth at five frames in a row (the first before the pour, then 1 ns, 11 ns, 0.1 and 1.1 us after it):
without phase 3 a blue band a millilitre deep stands across the flask's floor from the third; with it there is none. In both the
crystals' pile goes in three frames, 4 pixels a frame: Stage 701's own rule for a heap that dissolves, as it was, not changed here.
On the Mac's screen at its own pace the two versions of this step look alike: the liquid is near its full height by the first picture
after the pour. The walk's steps 27 and 28 on x86, together and 28 alone: SM1 holds, where phase 1 by itself had one change at once.

**The law of phase 1, written before any number was read.** At every wavelength the drawn index lies between the least and the greatest of its pure
liquids' (and, where it holds a solute, of the solution's own at rest), with the room a denser mixture needs: a mixture that takes a
share s less has up to 1 / (1 - s) times its parts' (n² - 1) / (n² + 2), so an n up to s L (n² + 2)² / 6n more; twice that, for the
mixtures on the way. Cases: ethanol and water, and acetone and water (they shrink); strong brine, which takes more than its parts.

**Every place that scales a liquid for drawing** (`ui_compose.cpp`, `lab_views.cpp`):

| Place | What the mixture takes |
|---|---|
| A vessel's first liquid coming in | **mended** (it was left whole) |
| A liquid turning another at once, and each of its layers | **mended** (it was the new one's, whole, over the old one's contents) |
| A split side's layer new at its end (Stage 758) | **mended** (it was the layer's own over the other liquid's contents); no test of its own |
| A layer coming in or poured off; a liquid all gone at once; a drop's plume; the lab's slabs of a layer | went with it already |
| A stream or a drop in the air, a puddle | not known there: drawn by its liquids' volumes apart. Not scaled wrongly: the index is steady and between its liquids', about 0.01 under the vessel's for ethanol and water. Left as it is |

**What the check costs the walk:** 27 µs a new scene (some 360 000 numbers, by their bits), on the bench of ammine.

**What a player could have seen** (the Mac's screen, at 120 frames a second of the play, ammine's bench, its wash of water, ethanol and
ammonia poured; each version run on the same play). In a cuvette, 3.5 mL at once: were every pixel drawn anew, the foot of it is grey
and opaque for one frame, and clear with the mend. As the game draws, some of its pixels a frame, that is some thin grey strokes in
the foot for 8 frames, a fifteenth of a second. In a wide flask, 30 mL by hand: the lines of the wall seen through the new liquid lie some pixels off for about a twelfth of a
second; the liquid is too thin to be seen when its index is at its worst.

**ammine on an x86:** main (e410fbc08, run 52484658135) crashes after 601 s, in step 12 of 38 or soon after. With the mend (07cd925cc, run
52484654375) it is walked to its end, no scene without a number, nothing unresolved, in 2214 s; the check is under 0.1 % of that. That walk had phase 1 alone, and step 28's
change at once. With phase 3 too (d467bd62e, run 52497219354) it is again walked to its end, in 2011 s: one row stands, step 8's, which
the record has; nothing is new, and the record's other seven are gone.
