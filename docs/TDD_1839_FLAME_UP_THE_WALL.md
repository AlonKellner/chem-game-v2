# TDD 1839: a flame heats the wall it washes, not the floor alone

Working note, written before any number of the mend (limits first).

## What was wrong
An 18 mL tube with water cracks the moment its flame goes off (ledger 1798009349): `tube_hot cracked at 41.5 s (the heat
through its glass)`, sealed or open, from 60 to 101 C, 25, 35 and 45 g. `set_burner` works out what the flame gives by all the
outside it washes (`flame::reached_m2`: floor and wall, falling along the wall as (1 + s / D)^-fall), and then puts the whole of
it through the floor's edge (`heats`). A tube's floor is a few cm2 under a flame as wide as itself: its flux is many times what
the same flame gives a beaker's.

## The law
Each ring takes its part of what the flame gives, by `taken_share`'s own law along the way the gas goes: it has cooled by what it
gave below, so a length takes `e^-n(to its foot) - e^-n(to its top)`, `n = h m2 / C`. One law for every vessel, gas and spirit
burners alike, no case for tubes.

The crack law is touched in one place, which this note said at first it would not be: the strain of a heat *through* the glass
was read as if its profile had settled at once. It comes in over the slab's own time now (`t2 / pi2 a`, 1.7 s for 3.2 mm),
the time the law already let a sudden contact fade by.

A wall the flame's gas covers does not touch the room's air: it loses no heat to it by convection there, and radiates as it did
(`outside_of`'s `covered`: what the gas has left of its heat along the ring, so it goes to nothing as a flame dies or has given
all). Before, a washed wall paid its whole loss to a 20 C room through gas at some 1800 C.

Stage 946 (`stage-946`, never landed) had the same two: the heat shared over the rings, and no convective loss where the flame stands. It stood on Stage 924's
round floors, which are not in this one: a round floor's own loss from its underside is to be read again after the land.

## Porcelain hot (the inbox, 2290: A, a declared stand-in)
This search began because a lesson was lost: with the heat up the whole wall, `magnesium_oxide`'s crucible held 633 to 657 C, its
magnesium no longer flared, and the lesson took 10584 s. As much heat went in as on main (some 125 W at a wall of 950 K); the
floor was cooler and the brim hotter. What was wrong was how it cools: porcelain radiated at 0.92 at every temperature, a number
measured at 20 C only. A silicate glaze is black in the far infrared and less so in the near, so its total emittance falls as it
grows hot. Nothing was found that measures it for porcelain, so its glaze takes the game's glass's fall (Lienhard's Pyrex: 0.74 at
540 C and above). The bare 30 mL crucible over the lesson's burner, full on, settled:

| | its floor | its brim | the lesson |
|---|---|---|---|
| main | 800 C | 443 C | 2757 s, 6336 steps |
| this stage, 0.92 | 678 C | 594 C | 10584 s |
| **0.74 at 540 C, as the glass (taken)** | 718 C | 634 C | 2857 s, 6484 steps |
| 0.60 at 600 C, tried to see the effect | 758 C | 674 C | 2664 s |
| 0.50 at 600 C, the same | 793 C | 709 C | 2650 s |

(The taken row's two temperatures were read with the fall ending at 600 C, not 540.) No measured temperature of a porcelain crucible
over a burner was found: Kolthoff and Sandell say only that it is "considerably lower" than platinum's 1000 C.

## One link from a ring to its flame
A wall's ring had two edges to the gas under it once the flame washed it: this stage's, and the one soot lies on. A lab saved and
loaded took them in another order and went on to another digest. A ring has one now, heat and soot both, and a vessel taken off
its flame keeps none.

## What was set to the floor's real heat
A limit moved nowhere here; a time, a valve or a place did. The floor is cooler than it was and the wall hotter.

| | was | now | why |
|---|---|---|---|
| lesson `oxygen_chlorate`, its gentle flame | a quarter | a tenth | the bed is hotter for the same valve: part of the chlorate went to perchlorate, which keeps its oxygen. At a tenth 38.89 % found, main 38.90, truth 39.17 |
| lesson `quota`, its boil watched | at 600x | at 60x, its cooling at 600x | the free player looks each 200 s at 600x: the slower boil went from 13 g to dry between two looks, and a beaker boiled dry cracks, on main too |
| puzzle 80 `copper_round`, its dust burned | 15 min | 30 min, its words too | 1.28 g of oxide at 15 min, 1.48 at 30; main 1.50 at 15. The quarter of an hour more is 15 s of waiting at 60x |
| `test_puzzles_1760` (62b), dry burning | 900 s | 1800 s | its floor some 590 C, not 660 |
| `test_puzzles_1762` (59), the boiled rinse | tipped | poured, then tipped | it boils slower; grains in liquid are poured |
| `test_soot`, its rings read | minute 10 | minute 3 | the flame heats its side: the rim burns clean too, in time |
| `test_crucible_lab`, the lid off | 10 s | a minute, the most burned in any 10 s | its floor some 740 C, not 790: the ribbon smoulders before it flares (134 mg; the limit 30); its nitride is read from a run with ten seconds, as before. Ten seconds open now leave 31 % of the magnesium (main under 5 %), a minute 0.03 %: the lid must stay off longer, as the lesson has it |

## The bubbles' end drawn at the surface
The user's save, boiled under this flame, rises faster in its first two seconds, and the picture's bubbles ended 0.07 mm under the surface (the limit,
Stage 1357: 0.02 mm). The drawn end was held until its change would be seen (Stage 553). Bubbles that reach the surface are held to it now within
0.015 mm. The case is as it was, from its first frame: 3600 frames, none short.

## The gas at the brim

The law keeps the flame's gas undiluted, cooled only by what it gave the glass below, and puts the thinning by room air into the coefficient, which
falls with the way gone. The heat that reaches the glass is what the law states; the two factors apart are not a real gas and a real film.
No measurement holds the brim. Read from the model, a 250 mL beaker with 150 g of water, two minutes in:

| valve | gas at the brim | coefficient | dry wall | heat to it | the same heat at 30 W/m2K: gas of |
|---|---|---|---|---|---|
| 0.05 | 396 C | 3.2 W/m2K | 70 C | 1.0 kW/m2 | 104 C |
| 0.2 | 574 C | 3.7 | 102 C | 1.8 | 161 C |
| 1 | 1076 C | 5.8 | 215 C | 5.0 | 381 C |

At a full flame that heat agrees with a sum made apart from the model: a dry wall at 228 C gives off some 2.6 kW/m2 outside and about as much inwards.

Where the wall is itself hot the two readings part: a crucible's wall at 644 C gets 17.4 kW/m2 from gas the model has at 1631 C, hydrate's small beaker (its "dish", of glass) at 385 C 9.8 from
1424 C. Gas thinned to 400 C could give them nothing, or next to it. So a harsh other law was tried, not kept: a film of 30 W/m2K, its gas as cool as gives a
cold wall the same heat, the floor's share as it is. Against main and this stage, strict plays:

| | main | 1839 | thinned |
|---|---|---|---|
| magnesium, "the flare" | 1200 C | 1322 C | 648 C: no flare |
| magnesium, steps of the lesson | 21155 | 22694 | 51569 |
| hydrate, its dish as it turns white | 381 C | 361 C | 359 C |
| chlorate, heated strongly | 636 C | 676 C | 651 C |
| chlorate, oxygen lost | 0.5289 g | 0.5281 g | 0.5309 g |

All three lessons still end as they should under it, but the magnesium's flare rests on this law. The thinning as a temperature of its own is owed (the ledger, by 2027-01-16).

## Porcelain on a flame, main beside this (the inbox, 2290, condition 4)

| | its time | its peak |
|---|---|---|
| magnesium oxide, the whole lesson | 2757 s, now 3070 s | 1200 C, now 1322 C |
| chlorate, the whole lesson | 5773 s, now 5831 s | 636 C, now 676 C |
| alum, the whole lesson | 11487 s, now 11642 s | 449 C, now 450 C |
| its 1 g of crystals dried over the full flame (step 26) | 42 s, now 70 s | the same, as the step ends |
| puzzle 63, blue from red: its 4 g of copper burnt to under 0.2 g at a full flame | 129 s, now 138 s | 948 C, now 991 C |

None loses what it shows: the magnesium flares, the chlorate gives its oxygen (0.5281 g, was 0.5289), the alum is burnt to the same 0.588 g, the copper goes black within the ten minutes. An
earlier draft said that alum's crucible never stands on a burner. That was wrong: steps 23 to 28 of alum dry 1 g of its crystals in a porcelain crucible over a full
flame (their time and peak: the table). These four are every lesson, puzzle and bench with porcelain and a burner in it.

## What a lesson now warns of

Three lessons have a first warning main has not, each of a strained glass and each after what the lesson itself told the player to do: the demo at step 8 (6.7 s in, a
fully open valve), `antacid` at step 9 (1449 s, fully open), `heating_curve` at step 10 (43.7 s, half open). Each step has a sentence for it now. As the demo's crystals cool (step 34, 2508 s), 0.3 mg of them is the pale
trihydrate at 55 C, gone by the end: the hotter glass boils off 1.3 g more water once the flame is out (6.0 g left, was 7.3), and the crop comes from a drier liquor (9.9 g, was 9.4).
It was told of, and warned of, until a trace was no news (below). `precipitate` and
`specific_heat` lose theirs.

## A reading that is not given: demo's conductivity

The approvals list shows the demo's "suction uS/cm" going from 248380 to 0. It is not zero: it is not given. At steps 39 and 40 the first liquor is just through the
frit, 0.037 g of it here and 0.090 g on main; a conductivity meter reads nothing of less than 0.05 mL (`least_ml`, Stage 256), nor does a pH meter, whose reading is
absent in the same two steps. The list writes an absent reading as 0. From step 41 it is given: 304793 uS/cm with 4.7 g of water, 166428 with 10.7 g, 138987 with
13.8 g at the end (main: 251145, 147181, 124557).

## The pace

Steps in all and in the dearest minute, both builds on one machine the same hour:

| | main | 1839 |
|---|---|---|
| hydrate | 2822, 215 | 3203, 541 |
| quota | 2007, 152 | 2347, 185 |
| yield | 5209, 653 | 6190, 569 |
| magnesium oxide | 6338, 555 | 6352, 841 |
| manometer at 100x | 81, 33 | 102, 40 |
| demo | 10276, 374 | 10387, 247 |
| copper ore | 10139, 177 | 10254, 177 |

Where hydrate's steps go (`chem_tool pace hydrate -v`, what set each step's length): on main its dearest minute is the first of the full flame, 215 steps: 148 by the
pentahydrate's loss, 57 by the beaker's temperature, 8 by the cap. Here that minute takes 93 (46, 23, 22), and the dearest is the one that begins 60 s into the wait, 541:
250 by the steam's hidden heat, 144 by the trihydrate, 106 by the monohydrate. Its one beaker gives up the second and third water of the crystals within that minute; no
liquid boils dry.

Where yield's steps go at 100x, 3038 on main and 4216 here (the three leading causes of each sample, added up; samples overlap, so these are shares, not a ledger):

| by lesson step | main | 1839 | | by what set the length | main | 1839 |
|---|---|---|---|---|---|---|
| 21, until it is dry | 370 | 854 | | the beaker held at a phase change ("pinned", below) | under 99 | 638 |
| 13, poured through | 355 | 569 | | the dish's hidden heat | 222 | 635 |
| 14 and 15, the rest and its draining, each | 653 | 560 | | the funnel's hidden heat | 99 | 506 |
| 16, washed | 147 | 248 | | the funnel's steam | 138 | 432 |
| | | | | the beaker's temperature | 873 | 242 |

"Pinned" (`GUIDE_PINNED`, Stage 178): a cell held at a phase change takes a step no longer than its heat links would warm it by 0.025 of the difference driving it,
so a stronger link to a small cell shortens the step. So Speed has two places to begin: that bound in the beaker, and the hidden heat of steam leaving or settling, in
the dish and in the funnel. Which of 1839's links tightens the first was not taken apart here. Magnesium's: more of the metal and its nitride burn in the flare's minute.

## Limits, set before the numbers
- no crack at flame-off, at any valve, for every tube and beaker of the palette with water in it;
- dry and hot, then cold water, ordinary glass still cracks (TDD 714's own cases pass unedited);
- the heat the vessel takes in all is what it was (the shares sum to 1): heating times of a beaker, a flask and a tube reported,
  each moved reading listed;
- every puzzle and experiment on the runners before the ask.

## Numbers (18 mL tube, 50 and 250 mL beakers, 250 mL flask; valves 0.2, 0.65, 1; flame off at 60 and 90 C)

The 49 rows and the times made again on the final law, main (55bd135a0) beside it, 2027-01-02; the spirit lamp's is its own test's.

| | before | after |
|---|---|---|
| 18 rows, a tube with water | all crack (8 of them 4 to 9 s into the flame) | all whole |
| 24 rows, beakers and a flask with water | all whole | all whole |
| 7 rows, dry, 2 min in the flame | 3 tubes, the 250 mL beaker and the flask crack in it (2.8 to 48.5 s) | all whole in it |
| the same 7, cold water then poured in | crack | all crack ("a sudden cold on its hot glass") |
| a spirit lamp under 100 g of water: its heat's share into the water (the Open University's 0.557; the case's floor 0.336) | 0.425 | 0.407 |

- Times to 60 and 90 C, against main: a 250 mL beaker 2 to 10 % more, a 50 mL one 9 to 16 %, a flask 7 to 22 %. A tube of 3 g takes 28 to 41 % less, one of
  8 g 52 to 85 % less: on main eight of these had cracked in the flame and were leaking as they heated, so those are no fair comparison.
- Warned in the flame, dry: the tubes at 1.7 to 2.4 s, the 250 mL beaker at 11 s, the flask at 10 s. With water at the full flame: the 25 g tube alone, at 3.8 s
  (3 g) and 8.9 s (8 g), half of what cracks it; it stays whole. The two dry 50 mL beakers never
  pass half of what cracks them, so nothing is said of them until the pour.
- Seen on the built screen: `data/plays/tube_flame.json` (LAB_SHOTS), a tube boiling at the full flame, whole when it is put out, and a dry one cracked
  by cold liquid beside it.

## Two wrong cuts on the way
- The floor's ring has its glass's edge too (`walls::rings_of`, 0 to the floor's thickness). The first cut gave that edge's flame to
  the ring over it, 1 mm tall in a dry vessel, and every dry one cracked at 0.1 s.
- The parts were first cut by area alone, as if the gas came to the top of the wall as hot as to the floor. The dry glass over the
  water took too much: the spirit lamp's share fell to 0.335, under its measured case's floor, and Stage 714's copper lump no
  longer cracked. Cut by the gas's own cooling both pass, unedited.

## Not shown by these
- A ring is read at its mean flux. A wet wall is one ring (about 7 cm of a tube); its foot takes more than its mean, and the model's
  three wall cells do not hold what the glass and a film spread there. For finer wall cells, later.
- Water boiled almost away cracks its glass, as on main: a 250 mL beaker at some 4 to 11 mL left (main 5 to 8), a tube at 1.6 mL
  (main 1.2), a 50 mL beaker never (on main at the full valve, at 1.1 mL). The dry glass over the water is hot and the wet is not.
- No source was read for how long an empty beaker lasts on a Bunsen.
- The share into the water is a little further from the Open University's than it was (0.407 of 0.557; 0.425 before).

## One limit is not met: a case of Stage 714's is changed
The limit above says TDD 714's own cases pass unedited. One does not: "a dry beaker heated on a full flame is warned of, then
cracks". It cracked at 48 s because all the flame went into its floor, no measured time. Now it is warned of at 7 s and is
whole at 180 s. The inbox ruled (2274, 2027-01-01, on the user's "too eager to break when I use a flame on it"): empty
glass on a flame is warned of, and cracks when something cold meets it. The case holds that now; every other case of
`test_shock.cpp` is as it was. What may be claimed: glass no longer cracks for the wrong reason; not that it is proven whole.

## One line of Stage 53's is changed (the inbox, 2319; the user's word)

`test_walls.cpp`, a beaker of water on a flame, held that after two minutes on a full flame the brim is cooler than the water. Main's flame heated the floor alone. Gas that
washes the wall makes it hotter than the water at every valve tried (0.05: 72 C over 44 C; 1: 229 over 77). The line now holds the brim hotter than the water in the
flame, and, ten minutes after the flame is off, cooler than it again. That second rule was set before it was run.

## Two lines of main's tests, the user's word (2027-01-02, 09:20Z, "Questions: Recommendations approved")
- `test_puzzles_1763.cpp`, puzzle 20's balloon left half an hour on the flame after its goal: under 150 mL, now under 167, two thirds of the 250 it holds.
  It reads 157 under this law (116 before). At the goal, 90 C, its line is as it was.
- `test_walls.cpp`, Stage 53's beaker: the dry wall at the brim is cooler than the water once the flame has been off for ten minutes; while the flame burns,
  its gas washes that wall and it is the hotter.

## What its first whole gate found (run 53292558215)

**Two faults of this stage's own, mended.**

- A flask taken off a flame and put in the trash in the same moment, no step between, and later taken out into storage, was at 265 C half an hour after: the edges from its wall to
  the flame were closed by the freeze at what they carried, and opened again at it, with the flame elsewhere. They are set to nothing before the freeze now (`freeze_item`). Found by
  main's own case, `trash: a hot vessel stands in the trash as it went in...`, which is as it was.
- What a wall's outside is said to give the room's air (`outside_air`, which the shimmer and the plume over it are drawn by) was its loss split between the air and its radiation as if
  all of it were bare. Where the flame's gas covers it the air takes none (`outside_of`), and the split has it so now.

**A trace is no news.** The demo told of 0.3 mg of pale blue crystals growing, and warned that they lose water. The lab had a least amount for a solid's appearing, a milligram, and none for
the reaction that makes it. It is one now, for every solid (`SEEN_G`, GAME_SPEC §13.4): a reaction that makes a solid is told of once a milligram of one it makes is there, or is made in one
reading. One that makes none is told as before, and so is one that gives off a gas that harms (the Judge: nothing that hurts is told later): the gases of `data/breath.json`, the lungs' bar's own
list, or the same gas dissolved. Of the lab's reactions that is the magnesium nitride's in water, which makes a hydroxide and ammonia; its test tips a gram in hot water and is told within two seconds, before a milligram of the hydroxide is there. In one reading what goes on is told before what came of it ("the malachite is breaking down", then "CuO(s) appeared"). Main's lines on the demo's notices stand as they were. The sentence the demo's step had for that warning is taken out again.

**How long the puzzles' solutions dry and boil down** (the Judge, 2027-01-02: accepted). Seconds of the lab's clock, each solution as it is written, main against this stage:

| Puzzle, what is heated | Until | Main | Now | Now / main |
|---|---|---|---|---|
| `hold_salt`, 2 mL in the dish, first | its wait for the water ends | 33 | 66 | 2.0 |
| `hold_salt`, the five after | the same | 24 to 25 | 40 to 42 | 1.6 to 1.7 |
| `four_clear_cups`, its dish, three times | the same | 24 to 32 | 40 to 65 | 1.7 to 2.0 |
| `four_clear_cups`, its two pans | the same | 106 | 155 | 1.46 |
| `both_alone`, its flask, twice | the same | 431, 396 | 543, 511 | 1.26, 1.29 |
| `base_leaves`, its cup | the same | 742 | 889 | 1.20 |
| `salt_fire`, its cup | the same | 528 | 634 | 1.20 |
| `clean_up_the_spill`, its dish | half dry; under 1 g | 565; 1045 | 625; 1135 | 1.11; 1.09 |
| `salt_from_two`, its dish | under 1 g | 1175 | 1290 | 1.10 |
| `everything_back`, its flask | under 1 g | 460 | 480 | 1.04 |

The small dish is the one that doubles, and it is dry sooner all the same. Second by second: on main its floor is bare at 33 s with 0.58 g of its 2 g standing on its wall, which was cool, for
no flame reached it; the wait for the water does not count what a wall holds. That water is not all gone at 90 s. Now the flame's gas warms the wall, no water is on it, and the whole dish is dry by 69 s.
The flame gives it as much in both, 230 to 250 W while it boils. `clean_up_the_spill`'s solution waited 1000 s, when 1.4 g of water was left on main and 7.9 g now; it waits 1200 s (the salt is to hold under 0.05 g of water, which it does from 1155 s, 1100 s on main: the time to solved goes 1100 -> 1155 s), and what its test asks of the salt stands.

**The heat until that beaker first steams** (150 g of water, 80 g of glass; 98 s, the water then at 65.7 C): the flame gives 39.1 kJ. The water takes 28.7 (45.9 C up), the glass some 8.4 (its wall over
the water stands at 200 C, its floor at 165 C, its wet wall at 93 C), the air by its outside 0.5, its glow some 1.3 (from its temperatures), what evaporates 0.1 (0.05 g): 39.0, within a hundredth.

**Warnings that come later by the milligram rule** (every experiment's record checked, run 53308328268; the Judge, 2027-01-02: each listed). None is of a gas that hurts: each is a crystal giving up its water as steam.

| record | warning | was | now |
|---|---|---|---|
| `demo` | step 34, some 0.3 mg of the trihydrate | 2508.6 s | not told: it never makes a milligram |
| `alum` | step 26, the alum's water leaving | 9713.5 s | 9716.3 s |
| `hydrate` | step 7, its three | 5.8, 19.5, 62.0 s | 9.0, 23.1, 63.0 s |

Twenty more records' digests move, every reading within its resolution (the most by 0.126 of it, `vinegar`).

**A flat bed tipped out stays flat as it goes** (`ui_compose.cpp`). In `yield` the hotter beaker leaves a speck of copper oxide behind the tip, 1e-11 mL, all of it held up in the last 0.07 mL of liquid, so none of it
lies. The heap on its way out was put back beside that speck first (Stage 1906), and what is on its way up or down in the liquid was worked out after, over both: the heap's flat bed lost how it lay and was drawn as a
cone, 0.1 pixel high and then 4.7 in one frame, by 91 on the eye's measure. What is held up is the speck's alone, so it is worked out first, and the heap put back beside it. Main's own case holds it
(`yield: the powder tipped out of the beaker goes as it lay`), red on this stage without it: 1114 frames, none at once.

**Lines of main's tests changed** (ruled by the Judge, 2027-01-02):

| case | was | now | why |
|---|---|---|---|
| `notices: what the signals did` | the alarm rings, and the malachite has begun | the alarm rings; waited on until the malachite begins | its flask, heated dry for six minutes, is warned of as strained first, and rings it |
| `sound: a heated beaker is heard once its steam bubbles leave the floor` | 60 s on the flame | 60 s and on, by fives, until it steams: by 100 s (98 s) | the flame gives this beaker 395 W; its floor takes some 47 % of it, 190 W, and took all of it before, when it steamed at 15 s |
| `shimmer: in the game, a beaker of water over a Bunsen is a source` | over the flame its outside gives the air what the walls' law has for all of it, within a tenth | what the law has for the part the flame's gas does not wash, within a tenth; the flame shut, for all of it, within a tenth | where the flame's gas washes a wall the room's air does not (the inbox, 2290) |

And one more, found after those rulings and put to the Judge at the ask. `ui: the three stages of the demo, played with the pointer alone` watches the flask pass 95 C at 60 times the clock, where it watched at 600 (accepted by the inbox,
2554); that moves no limit. At 600 a frame is ten seconds of the flame, and the first seen over 95 C was 98.3 C here, 96.9 on main. The flask climbs on by 2.3 K once the flame is off (1.9 on main): to 100.5 C, where it boils and loses its air, and it
bumped as it was boiled again unstirred, warned of twice; on main to 98.8 C, short of its boil. One who shuts the flame at 95 C, as the lesson says, stays under 98 C in both. The lesson's own play does not bump.

One limit of it does move, and the lesson's step "Dry on the suction" with it: dry is under 20 mg of water, where it was under 5, and so is the lesson's rule that fails a crucible handed in wet (the inbox, 2554; the user's yes to the test's line, 2027-01-02T16:32:39Z). The crop is a little
larger here and keeps a little more of its liquor, whose sulfuric acid holds water that the room's air cannot take. At 5 h the crucible holds 5.57 mg of water with 41.6 umol of sulfuric acid (4.08 mg, most of it as hydrogensulfate): a 42 % acid, its
water's activity 0.498. It is in balance with the room, whose air stands at 50 % humidity by then (45 % at the start; the lesson boils its water into it):

| Hours on the suction | Water, mg | The liquid's water activity | Water vapour, share of the crucible's gas | Of the room's air |
|---|---|---|---|---|
| 3.5 | 5.59 | 0.5008 | 1.1422 % | 1.1388 % |
| 5 | 5.57 | 0.4983 | 1.1498 % | 1.1500 % |
| 10 | 5.60 | 0.5017 | 1.1575 % | 1.1576 % |

Held to a published value: Staples 1981 (J. Phys. Chem. Ref. Data 10, 779, Table 42, 25 C) has water's activity 0.5146 at 7.5 mol/kg of sulfuric acid and 0.4808 at 8, so 0.498 at 7.74 mol/kg, a 43.2 % acid. The crucible's is 7.47 mol/kg,
42.3 %, at 20 C and with 1.4 umol of copper in it: 0.9 of a point under, which is 0.2 mg of water.

Alum's lesson has the same 20 mg, for the same acid.

Twenty milligrams of water alone is not dry enough for what the demo asks: its goal is crystals 99.9 % pure, and in 10.13 g that is 10 mg of all else, the acid and its water together. So the lesson's step waits for the goal's own measure too
(99.9 % pure), and never lets a crucible go that the goal would refuse. At the balance above, 5.57 mg of water and 4.3 mg of the acid and copper, they are 99.90 % pure: who is there gets on. In the lesson's own play the step ends sooner than it did, so the ice bath beside it has 14.8 g of ice left and not 7.8.

`quota: the drop that falls from the funnel's stem as more slurry is poured on its paper` began its walk at 1300 s of the lab's clock, in step 13; the lesson comes to that step at 1264.6 s now and is past it at 1267.7, so the walk never began.
It begins at the step itself and lasts its pour, 3 s. What it asks is unchanged. (Walked on into the next step, the crystals' tip into the dish changes at once, by 31; main's does too, at its own 1336.7 s, by 26: in the ledger, Screen's.)

Four lessons' reading times and `boiling`'s time are made again: their cards have a sentence more. `boiling` takes a person 7 min, 8 before, and `oxygen_chlorate` 9, 8 before.

`mountain`'s shares were measured when "the water boils at" read 89.653 C; it reads 89.767 (the gap it is held to: 0.060). They are measured again on main after the land
(`bench/verify/shares_pending.txt`, Stage 416). Wall's session found it: this stage's own gate did not name it.

`antacid` at 100x costs 1.25 of its record in its dearest minute (0.65 G instructions for 0.52, step 10, as it cools; main is at 0.62 to 0.63 already): accepted since Stage 1839 (the Judge, 2027-01-02, by the
word of 2026-12-23 on pace), owed under flamepace (Speed, 01-20).

## Run on main without the stage

The two cases of the dry beaker and the tube, the rim's line and the porcelain's loss fail there. These seven are main's own, changed in when they are read:

passes on base: ui: the three stages of the demo, played with the pointer alone (Stage 9): main's own case; it watches the flask near its boil at 60 times the clock, and calls the crystals dry under 20 mg of water, where main's crop comes under 5 too
passes on base: quota: the drop that falls from the funnel's stem as more slurry is poured on its paper stays the clear filtrate it left as (Stage 1743): main's own case; it begins at the step, not at a second of the clock
passes on base: crucible: over a burner its lid on, the ribbon burns as air comes through the lid's gap; lifted, it flares; the nitride it makes where the oxygen runs out burns to oxide while the crucible is hot (Stage 111): main's own case; its lid is off for a minute where it was ten seconds, as the crucible's floor is cooler with this stage, and main's hotter one meets the same limits in the longer time
passes on base: puzzles: 62b, only the red: burnt dry first, most of the red turns black too, and too little is left (Stage 1760): main's own case; it waits 1800 s where it waited 900, as the porcelain is cooler with this stage; on main the red has turned black sooner and stays so
passes on base: puzzles: 59, saltpetre from two salts: the rinsing water boiled down, with the pinch, holds less than is asked (Stage 1762): main's own case; its rinse is poured before it is tipped, as it boils slower with this stage; on main the pour finds less to pour and the yield is the same
passes on base: puzzles: 20, the balloon on the empty flask: the air in it swells past the goal well before the glass or the balloon is at risk, and falls back (Stage 1763): main's own case; the user's word moved its limit from 150 to 167 mL (2027-01-02), and main's balloon, under 150, is under 167 too
passes on base: soot: a blue flame burns the black off an empty crucible, its carbon to the room's air as carbon dioxide; a beaker of water keeps its own (Stage 538): main's own case; its rings are read at minute three where they were read at ten, as its rim burns clean too with this stage; the order it holds is there on main at three minutes as well
passes on base: notices: what the signals did, and a notice part that hears warnings rings an alarm (Stage 16): main's own case; its run goes on until the malachite begins, as the dry flask is warned of first with this stage and that stops it; on main the malachite comes before
passes on base: notices: on the screen: the newest heard by the clock, the panel with a switch for each level, a notice part set out of the drawer (Stage 16): main's own line, which only tells what it read now if it fails
passes on base: sound: a heated beaker is heard once its steam bubbles leave the floor, quietly at first (Stage 733): main's own case; it waits for the first steam, which comes later with this stage, and on main steams within its minute
