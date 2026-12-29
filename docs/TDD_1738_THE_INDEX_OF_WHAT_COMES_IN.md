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

**Since when.** Since Stages 558 and 666. The merge of Stage 1699 walks ammine to its end and that of Stage 1710 crashes; 1710 made
no fault, it changed which moments the walk looks at (the index is no number for some four milliseconds).

| Phase | What | Test |
|---|---|---|
| 1 | What a mixture takes is scaled with its contents as a first liquid comes in, and goes a share of the way with them where a liquid turns another at once (Stage 764's tint; its layers too) | `a liquid drawn as it is poured keeps, at every moment, an index between those of what it is made of (Stage 1738)`: six pours, each looked at every millisecond; all six fail on main |
| 2 | A walk refuses a scene that holds no number (`scene_no_number`: its table, its bodies' shapes, its spectra), names the first, and does not read it | `smooth: a play whose scene holds no number for two frames is refused by SM1 ... (Stage 1738)`; `smooth_record.py --self-test`: such a walk is never the record's |

**The law, written before any number was read.** At every wavelength the drawn index lies between the least and the greatest of its pure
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

**ammine on an x86:** main (e410fbc08, run 52484658135) crashes in step 12 of 38 after 601 s.
