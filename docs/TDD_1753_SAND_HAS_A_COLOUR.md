# Stage 1753: sand has a colour, a measured sand's, and is darker wet (GAME_SPEC §12 "Wet powders as measured")

**The finding (the user, 2026-12-29T18:45:49Z):** "Sand is currently very clear, like glass. However, I expect it to have
contaminations which make sand colored, like beach sand. At least when we call it sand, it should have some color to
it." (18:46:32Z) "Otherwise it should just be called "silica sand" or "silica powder"", (18:48:42Z) "It could also be
called "quartz sand" or something like that, whatever you think is more accurate". The Judge chose option C: a measured
sand's own spectrum, the name kept "sand". (The Judge, q-sand: its scientific name stays "silicon dioxide"; what
stains it is for the compendium's words, "quartz grains, stained by a little iron": the compendium has no such line
yet, so it waits in the backlog; here the stain is told in `sand_inert`'s simplification, GAME_SPEC §20.)

## Before
`media.json`'s quartz was a white crystalline powder's design value, 0.85 flat (Stage 76's, given to sand by Stage 727).
Dry, sand drew as white as the chalk beside it; under water its bed (Stage 490) is seen through, a faint haze, so a wet
heap all but vanished: "clear, like glass".

## The source
- **Chosen: USGS Spectral Library 7 (splib07a), "Sand GrndIsle1 no oil"** (Record 13249, ASD, 1 nm): a dune sand of Grand
  Isle, Louisiana, measured for Kokaly et al. 2013 (RSE 129, 210–230) as the clean beach against the oiled. Public domain
  (U.S. Government work), so it fits the data's CC BY. The library's metadata names no mineralogy (XRD_ANALYSIS: None);
  a Gulf coast dune sand is quartz with iron-oxide coats, as its spectrum shows: 0.13 at 380 nm rising to 0.29 at 780,
  the blue taken by Fe³⁺'s charge-transfer edge. Under D65 alone its colour is L* 56.4, a* 0.6, b* 11.2: tan.
- A second sand of the library, DWO-3-DEL2ar1 (the Mississippi delta), agrees within 0.03 across 400–700 nm.
- **Rejected: ECOSTRESS's quartz sands** (89P1772, 87P706): their licence reads "ALL RIGHTS RESERVED".
- 759–769 nm are deleted in the library (−1.23e34): the 760 nm row is straight between 758 and 770, marked as such.
- In full: `docs/DATA_SOURCES.md`, "Sand (`quartz`)"; the files in the sources cache `quartz_sand_1753/`.

## The mend
- `data/optics/quartz_sand.csv`: 380–780 nm every 10, each the library's 1 nm channel; `media.json`'s quartz reads it
  (`"table"`, as malachite's does). Its names as before: "sand", "silicon dioxide".
- **Wet is darker, by Stage 457's wet powders.** A first build added Kubelka-Munk to the shader (a solid's row in a
  wet bed darkened by K/S grown by S_dry/S_wet). Held to the drawn heap (the Judge), the wet heap came to 0.22 of the
  dry's light against the law's 0.45: the darkening counted twice. Stage 457's `wet_powders` (`optics_scene.cpp`,
  `mie::wet_row` and `mie::wet_reflectance`) already rewrites the row of every solid with a grain index in
  `data/grains.json` by that same law, its grains' scattering in water over where its row was placed (quartz's: in air),
  before the bed is drawn; Stage 490's seen-through bed (a haze of its grains along the chord) then draws the darker row.
  A white row hardly moved by it; the measured row turns back 0.46 of its dry light. The shader law is gone (a next
  stage adds nothing on top of `wet_powders`); the drawn heap is held to the law instead (Tests).
  Linear light (luminance, `optics_truth` at the heap's middle; a 50 mL beaker of 1 g, a 250 mL one of 20 g, 20 C):

  | | 1 g dry | 20 g dry | 1 g wet | 20 g wet | wet / dry | Kubelka-Munk at the dry light | with the shader law (gone) |
  |---|---|---|---|---|---|---|---|
  | chalk (row 0.85) | 0.862 | 0.862 | 0.764 | 0.764 | 0.886 | 0.92 | 0.74 |
  | sand (measured, Y 0.243) | 0.263 | 0.263 | 0.125 | 0.125 | 0.475 | 0.44 | 0.22 |
  | malachite (no grain index) | 0.359 | 0.359 | 0.345 | 0.345 | 0.96 | (none: no grain index) | 0.96 |

  A heap and a deep bed are alike, dry and wet (the 106 of 255 an earlier note gave a deep bed came from another bench: a beaker at 0 C, its glass 80 g).
  Glass and water's share: an opaque bed keeps 0.96 of its light under 10 mL (malachite's); the seen-through wet bed's
  light is 0.028 + 0.097 × its row's scale (the row scaled 0.25 to 1 in the shader: 0.052 to 0.125), so 0.028 of
  sand's 0.125 is the glass's and the water's own, the rest its grains'. Malachite does not darken wet because it has
  no grain index in `data/grains.json` (`wet_powders` passes it by), not because its bed is opaque: 18 solids have one
  (barium sulfate, silver chloride, chalk, the hydroxides), and 119 of 137 reflecting ones (malachite, the salts,
  hematite) none. Older than this stage, left for one of its own: their indices, no new law (the findings ledger, C-34).
- **Wet by the share its liquid wets, coming over 0.3 s (SM1; the inbox and the Judge, q2005).** The first ask was
  refused: `wet_powders` took a yes or no (`liquid_ml > 0` or a block), so the whole heap went from dry to wet in one
  frame at the first drop. Now its row is its dry one and its wet one by the share of its bed its liquid wets
  (`wet_share`, `optics_scene.cpp`): the bulk under the level its liquid fills its pores to, Stage 490's own level
  (`bed_of`: what rests, its bulk at its packing, the pores in it; its liquid over its pores, to a 128th up), all of it
  once they are full or in a block, none with no liquid. Reflectances mix linearly, so the row is (1 − w) dry + w wet,
  each `seen_in` the index around its grains. On the screen (`ui_compose.cpp`, `drawn_item`) each amount that comes at
  once (Stage 1746's `arriving`) adds the share of the bed it wets over `ARRIVE_S` (smoothstep), the oldest first from
  what was there before them all, carried in `ItemView::wet` (the picture's alone, as `brought` is; −1 in the lab's own
  view): the drawn liquid alone was not enough, 10 mL fills 2 g of sand's 0.76 mL of pores in its first three frames.
  (The review) An amount too small to raise the level by a twentieth of a pixel was no arrival (`note_flows`), so a drop
  on a small heap still wet its share at once: it now arrives whenever it changes the wet share by a 128th. Liquid taken
  whole at once (Stage 1710's `changes`, `take_liquid`) dries the bed by the same smoothstep, from as wet as it was. A
  hand's running pour is no arrival: the bed follows the liquid as it runs in (the pores as they fill), not this ease.
  (The second review) A tip carries damp grains with their pores' liquid (`wet_with`), so an arrival keeps the bed that
  was there before it (`Arriving::bed_ml`): one that came into no bed came with its grains, and what it wets is there at
  once. (The third review) Each arrival eases on the bed it found, its pores taken as many as its solids (one packing):
  a heap half tipped out, or tipped onto, goes on from as wet as it was, where the old liquid over the new bed jumped. An
  arrival that has run its 0.3 s is skipped whatever it brought (its liquid is in what was there). While a tip's grains
  are drawn falling (`TIP_S`, 0.4 s, longer than the ease), the heap is drawn as wet as it is, not by the grains drawn
  landed so far: fewer, with all of its liquid in, would be wetter, and more drier. (The fourth review) That holds only for
  a tip that brought or took liquid enough to change the share of the bed it found by a 128th (`Heaped::with_liquid`): a
  dry tip's heap follows its grains as they land, its liquid where it was, as before. (The fifth review) A tip that eased
  an amount of liquid in or out counts too: onto a soaked bed the share it found is capped at 1 before and after, though
  liquid came. (The sixth review, the final read and the inbox's
  word on request 2024: mended, not a known wrong) Dry sand tipped within 0.3 s of a drop still easing in moved the heap's
  colour at once: that drop's ease turned to the new bed (the lab's, all of it at once) and then ended before the fall.
  The ease is now held as what is wet on the bed now less what has yet to come, each step of that on the beds it came
  between (`Arriving::to_bed_ml`, the bed it came onto), what has yet to come thinned by the beds' ratio; where only dry
  grains are tipped (no tip that brings or takes liquid in its fall) it is taken on the bed as drawn, after the grains'
  fall, so they thin it as they land and it ends on what is there. Held as a sum of what each arrival adds, it was the
  same where no bed changes. (The final review of the mend) Two tips within a fall's 0.4 s, one of them bringing or taking
  liquid, moved it at once: while such a tip fell the share was taken on the lab's whole bed, so dry sand tipped on then
  paled it by the beds' ratio (0.036 in a frame), and a damp tip while dry grains fell stepped it from the drawn bed to the
  whole one (0.015). Now each arrival and each damp tip takes its share on the bed drawn, less the dry grains still in the
  air (`heap_yet`, the share of a heaped tip's grains not yet landed), so both are a few thousandths a frame. What was left
  (0.0033 to 0.0037) was the drawn quantum: Stage 496's colour hold (a body's rows kept until they move about 1/200) and
  the share in 128ths, each stepping on top of the ease's steady change. The inbox for the user (q2028, option b): while a
  heap's wetting eases or its grains fall (`ItemView::wet` set: `optics_compose` reads it as an ease) its rows are not
  held, and the eased shares are taken as they are, not in 128ths (`optics_wet_share(..., false)`); a heap with any tip
  still falling takes its share so too. At rest both come back, the hold no more than a hold. (The
  seventh review) A damp heap tipped out whole is drawn as wet as it was while its grains go, its liquid on the bed it was
  (in an emptied vessel it lay as it lay), not all of it on the grains drawn left; and whether a step's liquid wets a 128th
  of its bed is told by the shares as they are, not rounded, so a hair across a step starts no ease. (The eighth review)
  The liquid that stays counts as well as what went with the grains, so pieces tipped out of standing liquid (one piece
  holds no pores' liquid) go as wet as they lay; a dry tip's `with_liquid` and the drying test's `dried` read the shares
  unrounded too. (The ninth review) What stays is the lab's liquid, not the drawn one: what goes with the grains is still
  easing out of that, and would be counted twice. A drop too small to
  move the level, taken whole by a tip of part of its bed, dries the half left by the same smoothstep (`liquid_gone`
  takes a drop that wet a 128th of the bed as gone).
  It goes for every solid with a grain index (chalk, barium sulfate, the hydroxides, ice): a heap fully under its liquid
  or dry is as before, a damp one is between. One heap still has one row: the line between its wet foot and its dry top
  is the ledger's (C-35, narrowed to it). (The final read) The puzzles' ice baths (100 g of crushed ice with 15 g of water)
  were drawn wet throughout and are now near their dry row (L* 98.65 a fifth up, dry 98.75, under 110 g of water 94.18):
  crushed ice with a little meltwater in its foot is white over it. Stage 779's known wrong, read again: the ice out of its
  meltwater is 2.81 L* over the ice in it (95.11 against 92.30; it was 2.76, 95.03 against 92.27), the ledger's and
  `known_wrongs.json`'s figures with it.

## Tests
- `measured: sand reflects as the USGS library's Grand Isle dune sand, through the model's own spectrum (Stage 1753)`
  (`chem_tests`): seven rows within 1e-5 through `optics::spectrum`, the spectrum rising from the blue (0.15 or more
  over 380–780 nm), under 0.34.
- `colour: nothing named sand is grey, its spectrum rises from the blue as a stained grain's (Stage 1753)`
  (`lab_tests`): every species `data/names.json` calls sand (its everyday or scientific name) reflects, spread over
  400–700 nm by more than 0.05, redder than bluer.
- `wet powders: sand under water is darker than dry, as Kubelka and Munk have it from its grains' own scattering; tan
  both ways (Stage 1753)` (`lab_tests`): what the player sees, the screen's pixel (`lab::optics_pixel`: the display's
  light, gamut-mapped, sRGB-encoded) at the middle of the heap of puzzle nothing_takes's sand (1 g in a million grains, a
  50 mL beaker), dry and under 10 g of water: dry (150, 142, 126), light 0.272, L* 59.2, b* 9.4; wet (106, 98, 84),
  light 0.125, L* 42.0, b* 9.1. Wet over dry 0.458, Kubelka and Munk's at the dry light 0.447 (transport 0.378 in air,
  0.116 in water, 89 µm, n 1.547), held within a tenth; the shader law the first build had gives 0.22, and fails. The
  law is `wet_powders`' own, fed by the same `mie::grain_transport`: the test holds the drawn heap to it once (a lost
  or a doubled darkening fails), and is no measurement of wet sand from outside the code (a measured wet/dry sand pair
  is for the backlog). (It
  first read `lab::optics_truth` a fifth up a 250 mL beaker at 0 C: L* 42.3 and 30.2, a ray's light, not the pixel.)
- `wet powders: a drop of water on sand wets the share of it the drop fills the pores of, the rest of the heap as dry
  (Stage 1753)` (`lab_tests`): 2 g of sand has 0.755 mL of pores, so 0.05 g of water wets 9/128 of it; its light is the
  dry one less that share of the way to the fully wet one, within a fortieth: 0.964 of dry, the law's 0.963.
- `wet powders: water poured onto sand at once darkens the heap over 0.3 s, at no frame by more than a smoothstep's most
  (Stage 1753)` (`lab_tests`): 10 g of water poured at once onto 2 g, 60 frames at 60 Hz. The heap's row (the scene's, at
  550 nm) goes from 0.244 to 0.101 over 18 frames, at most 0.083 of the way in one, against the smoothstep's 0.092 (1.5
  dt / 0.3 and a tenth; the law set before a number was read). Its pixels' light (the run's mean up the heap's middle)
  is told, not held: at most 0.100 of its way in a frame, with a rise of 0.005 at the first frame, because the water
  coming in front of it comes on its own curve (its surface's height, Stage 1746). A single row read there caught the
  water's bright surface going by (0.295 in one frame), which is why the run's mean is told.
- `wet powders: a drop too small to raise the level wets its share of a small heap of sand over 0.3 s, not at once (Stage
  1753)` (`lab_tests`; the review): the least a pour gives (0.076 mL) into a 250 mL beaker on 0.5 g of sand (0.19 mL of
  pores), the bench at half the scale: the row goes from 0.244 to 0.186 over 18 frames, at most 0.083 of the way in one
  (the law's 0.092). With the drop left out of the arrivals as before, it goes in one frame, and the test fails.
- `wet powders: damp sand tipped into an empty beaker is drawn damp from its first frame, never dry and then darkening
  (Stage 1753)` (`lab_tests`; the second review): 1 g of a jar's 2 g of sand damp with 0.2 g of water, tipped (it brings
  0.197 mL) into an empty 250 mL beaker, 180 frames: its row 0.168 from the first frame its heap is seen to the last.
  Before: 0.241 at first, darkening over 18 frames, then 0.147 for a frame as the ease ended before the fall, back to
  0.169 over four (0.072 from settled at the most); the law, set first, a twentieth of the way from dry (0.0038).
- `wet powders: half a damp small heap tipped out takes its drop, and the half left dries over 0.3 s, not at once (Stage
  1753)` (`lab_tests`; the second review): the drop test's bench, then 0.25 g of its sand tipped into a dish, which takes
  all of its 0.076 mL: the half left goes from 0.186 to 0.244 over 18 frames, at most 0.088 of the way in one (the law's
  0.092). Before: in one frame.
- `wet powders: a damp heap half tipped out, what it keeps drawn from as wet as it was, not wetter at once (Stage 1753)`
  and `wet powders: damp sand tipped onto a heap as damp stays as damp, never drier at once and then darkening (Stage
  1753)` (`lab_tests`; the third review): 1 g tipped from 2 g damp with 0.5 g of water, the giver's heap read, and the
  same tipped onto 1 g damp with 0.25 g, the taker's; 120 frames from before the tip. The law, set first: no frame by
  more than a smoothstep's most of the way, or a fiftieth of the way from dry sand to sand under water, the larger. The
  giver 0.149 to 0.198, at most 0.0041 a frame (law 0.0045); the taker 0.150 to 0.126, at most 0.0028 (law 0.0029).
  Before: the giver to 0.102 in its first frame (0.047), the taker to 0.197 (0.046), and each a second jolt as the ease
  ended before the fall. (The fourth review) Each also holds the row before the tip between dry and under water by a
  fiftieth of that way, and the last row to the share its liquid wets within as much (giver 0.198 against 0.198, taker
  0.126 against 0.126), so a heap drawn wholly wet throughout, as main draws it, fails. (The fifth review) The row before
  the tip is held to its share as well (0.149 against 0.149, 0.150 against 0.150), not only between dry and wet.
- `wet powders: dry sand tipped onto a damp heap pales it as its grains land, never at once (Stage 1753)` (`lab_tests`;
  the fourth review): 1 g of dry sand onto 1 g damp with 0.25 g of water, by the same law: 0.150 to 0.196, at most 0.0033
  a frame (law 0.0042), the last 0.196 against the share's 0.197. With the falling heap drawn as wet as it is for every
  tip, its first frame stepped by about 0.047.
- `wet powders: damp sand tipped onto a soaked heap pales it as much as it should, never darker for a moment (Stage
  1753)` (`lab_tests`; the fifth review): 1 g damp with 0.2 g of water tipped onto 1 g soaked with 0.4 g, by the same
  law: 0.101 to 0.130, at most 0.0024 a frame (law 0.0029), the last 0.130 against the share's 0.130. With the tip not
  counted as bringing liquid, it stepped 0.0086 as the ease ended before the fall.
- `wet powders: a damp heap tipped out whole goes as damp as it was, never darkening as it leaves (Stage 1753)`
  (`lab_tests`; the seventh review): 2 g of sand with 0.25 g of water tipped whole into an empty beaker, the giver's row on
  each of the fall's first 21 frames within a fiftieth of the way from its share's 0.197: 0.197 throughout (at most 0.0001
  from it). Without the mend it went to 0.101 (wholly wet) by the ninth frame.
- `wet powders: a lump of quartz tipped out of water goes as wet as it lay, never dry at once (Stage 1753)` (`lab_tests`;
  the eighth review): one 2 g piece under 20 mL of water tipped whole into an empty beaker, its row on each of the fall's
  first 21 frames within a fiftieth of the way of its first: 0.096 throughout. Counting only the liquid that went with
  it, it was drawn dry (0.243) from the first frame.
- `wet powders: two damp pieces of quartz tipped out go as damp as they lay, never wetter at once (Stage 1753)`
  (`lab_tests`; the ninth review): two 1 g pieces with 0.4 g of water, less than fills their pores, tipped whole: 0.166 on
  each of the fall's first 21 frames. Counting the drawn liquid as what stays, they went to 0.096 at once and paled back
  over 0.3 s. (The tenth and eleventh reviews) Its first row is held to its share as well, between dry (0.244) and these
  pieces' own row under water (0.096, not the fine sand's 0.101): 0.166 against 0.165.

- `wet powders: an ice bath of crushed ice and a little water takes the share of its bed the water wets, near its dry row,
  as sand does (Stage 1753)` (`lab_tests`; the final read): 100 g of crushed ice in the cold, dry, with 15 g of water and
  with 110 g. The law, set before any number was read: 109 mL of pores, 15 g wets 18/128 of them, the row the dry one less
  that share of the way to the wet one, within a hundredth: 0.9339 against 0.9334 (dry 0.9435, wet 0.8722). Main drew it
  wet (0.872).

- `wet powders: dry sand tipped onto a heap while a drop still wets it moves its colour over frames, never at once (Stage
  1753)` (`lab_tests`; the inbox, request 2024): 0.1 mL of water on 2 g of sand in a 250 mL beaker, 2 g of dry sand
  tipped onto it 0.1 s and 0.2 s after, 60 frames a second, the heap's row from before the drop. The law, set before any
  number was read, the tips' below: no frame by more than a smoothstep's most of the larger way it goes, or a fiftieth of
  the way from dry sand to sand under water (0.00286), the larger; the last row at the share its liquid wets on the
  doubled bed, within the fiftieth. Before the mend it failed with a step at the tip: 0.0075 in one frame at 0.2 s, 0.0030
  at 0.1 s. With the beds' mend alone, the 0.1 mL drop with no tip stepped 0.0031 (Stage 496's colour hold), so the case
  was cut for a while to the least drop a pour gives (0.078 mL). With q2028's option (b) (no hold, no 128ths while it
  eases) the 0.1 mL case is back, held to the same law: at most 0.0014 a frame at 0.1 s (the way 0.0125) and 0.0015 at
  0.2 s (0.0161).
- `wet powders: dry and damp sand tipped onto a heap one 0.2 s after the other move its colour over frames, never at once
  (Stage 1753)` (`lab_tests`; the final review): 1 g of damp sand and 1 g of dry, 0.2 s apart, onto 1 g of damp sand,
  both ways about. Each tip is run alone on the bench first, for its own law (tipped_smoothly's): the damp tip goes 0.0244
  and steps 0.0020 at most (its law 0.00286), the dry one 0.0467 and 0.0033 (0.00428). The law written first, on the net
  way, first row to last, held "damp, then dry" (0.0026 against 0.00286) but not "dry, then damp": 0.0033 against
  0.00286, the dry tip's own steepest frame, where the damp tip then turns the colour back (the net way 0.0149, short of
  the way each tip goes). The user (2026-12-30 12:58Z, by the inbox): "Yes, hold each tip of sand to its own limit in the
  test with two tips." So each frame of the two is held to the steeper of the limits of the tips then running (the
  first's, then the steeper of both): 0.0026 within 0.00286 then 0.00428, and 0.0033 within 0.00428. Every other case
  keeps its law.

passes on base: wet powders: a lump of quartz tipped out of water goes as wet as it lay, never dry at once (Stage 1753): main draws a lump under water one colour throughout (Stage 457), so it never jumped; the case guards this stage's own wet share, which drew it dry from the first frame before the eighth review's mend

## Look
`inbox/pictures/stage1753_sand_settled.png` (puzzle nothing_takes, the bench as given, zoomed at the beakers; main
52fac10ad and this branch, the Mac's GPU): main's sand as white as the chalk; 1753's tan dry, darker with 10 mL of water
on it, 10 s after the pour (the wet heap (107, 99, 85) on the GPU, (106, 98, 84) in the test). An earlier still, 2 s after it, caught the drawn level still rising.
`inbox/pictures/stage1753_pour_strip.png` (q2005's mend): the pour test's bench (10 g of water at once onto 2 g of sand),
every 5th frame from the pour to the 30th, the screen's pixel on the CPU (`lab::optics_pixel`): the heap darkens over frames 5 to 20 as the water comes in, none of it at once.

## Cost of q2028 (b)
The limits, set by the inbox before any number: an ease's frames at most +5 % on the GPU, the whole play of a tip or a drop
at most +1 %. `make pass-times PLAY=<a play>` (`--plain`, the frame's own, the governor off, three turns turn about,
the Mac's GPU, no game open), a play of puzzle 55's bench: 0.4 g of sand tipped into an empty beaker, 0.1 mL of acid
dropped on it, 0.4 g more, 0.1 mL more, 0.2 g more, a minute's rest between (360 rest frames, 180 of tips, 90 of drops).
The hold was put back for the run by a knob in the tree (not landed), and a third version, the tree again, measured the
seat's own spread. Means a frame:

| mark | the tree (b) | the hold kept | the tree again (A/A) |
|---|---|---|---|
| rest | 3.34 ms | 3.08 | 3.12 |
| tip | 4.50 | 4.36 | 4.44 |
| drop | 4.20 | 4.08 | 4.07 |

At rest all three run the same code, and they part by up to 8 %: the first seat of each turn is the dearest (the A/A
copy reads the tree 7 % dearer at rest, 1 % on the tips, 3 % on the drops). Against the copy, which sits beside the
hold's version in each turn: the tips +1.8 %, the drops -0.2 % (4.07 against 4.08 ms); the whole play (rest the same code, so its frames cost
nothing) +0.6 %. The tree against the hold directly, less the seat's spread the copy shows: the same. Within both limits,
and within the run's own spread.

## Budgets
No GDScript and no shader line: both are main's (a first build's `LAB_RESUME` in `play.gd` is gone: the final read found it writes over the save it names, and a play never resumed without it).

## Records
`data/CREDITS.md` and `data/references.json` made again (the new sources); GAME_SPEC §20 from `simplifications.json`.
No golden record, picture or digest moved: the branch's gate on 513d7218f passed (run 52642276373), and copper ore's
golden records, the one experiment the gate left out whose bench holds sand, passed on the runners (run 52644493977). Every golden record, all 127, passed on the runners at 1019d54e1 (run 52661019530); the branch's gate on its tip, after the review's mends, passed (run 52668581425; 1,007 entries it reaches left to the train and main, as every branch gate leaves them).
