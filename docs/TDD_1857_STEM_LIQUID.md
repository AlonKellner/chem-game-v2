# TDD 1857: liquid seen down the stem to the drop

The user, 2026-12-27: "Funnels and other dripping instruments often look like liquid has a jump from their main liquid storage,
an empty tube below them, and then the drops start from "thin air", because on liquid reaches that point visually."

**Cause.** A filter funnel's liquid stands on its paper (7.5 cm up) and a separating funnel's on its tap (8 cm up). Their stems
were drawn as plain glass, and the drop under them hung from nothing. A burette's, a pipette's and a dropper's liquid stands at
the tip already.

**Now** (GAME_SPEC §12.3, Down its stem). One rule for every outlet with a stem, in the picture alone:

| The outlet | Its stem |
|---|---|
| begins to drip or run | its liquid comes down in 0.25 s; the drop or stream under the tip is seen once it is there |
| drips or runs | full, of what left last (a filtrate clear of its solids) |
| stops | falls out in 0.8 s to the plug its bore holds (Jurin: 6 mm of water in 5 mm) |
| is taken off, or has nothing at its tip | empties |

Each way is run to its end before another begins, so a tap tapped quickly never jumps.

**Not changed.** The lab: no digest, no reading, no level. It has no liquid in a stem (`stem_column` in
`data/simplifications.json`), so up to 1.5 mL is seen twice. Giving the stem a volume of its own in the kernel would delay each
filtration's first drop by a second or two and move every filtering experiment's record: a stage of its own if wanted.

Tests: `test_stem_liquid.cpp` (seen down both stems; opened and shut, no step at once; none for a burette or a pipette).

passes on base: stem: an outlet whose liquid stands at its tip has no stem's column (Stage 1857): it guards what must not change: main draws no column anywhere.
