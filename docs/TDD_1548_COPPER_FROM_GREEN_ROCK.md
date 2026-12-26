# Stage 1548: copper from green rock

Chem, 2026-12-26. T-METAL, stage 1: the user's track of metals won from powders (2026-12-24), its plan approved on
2026-12-25 ("Recommendations approved").

## 1. What the player does

A new lesson, `copper_ore`, after the copper cycle. 2.500 g of crushed green rock: what part of it is copper? A guess;
the rock into dilute sulfuric acid (it fizzes, the water goes blue, the sand stays); filtered and rinsed; iron dust into
the blue water (red copper comes down); the iron left over dissolved in warm hydrochloric acid; filtered, weighed; the
rock's grade worked out.

**What moves:** no kernel or lab code. A new experiment with its records; no other experiment's digest.

**A lesson and not a puzzle.** Puzzle 74 is copper oxide, acid and iron dust, and the user wants one new thing in each.
New here: an ore, its rock left behind, and its grade.

## 2. The bench

| What | Amount | Why |
|---|---|---|
| malachite | 0.834 g, 3.772 mmol | 7.54 mmol of copper, 0.4794 g: puzzle 74's 0.6 g of oxide |
| quartz sand | 1.666 g | 2.500 g of rock: a third malachite, 19.17 % copper |
| sulfuric acid | 10 mmol in 60 g of water | Cu2CO3(OH)2 + 4 H+: 15.1 mmol of 20 |
| iron dust, 200 mesh (75 um) | 0.6 g, 10.7 mmol | copper takes 7.54, the acid left about 2.5: some over, to be cleaned off |
| hydrochloric acid | 15 mL of 2 M | far more than the iron left needs |

The reactions are the lab's: malachite in acid (Nicol 2018), iron and copper ions, iron in acid, each held to its source by its
own test. Nothing is set for this lesson.

## 3. The report's tolerances, set before the first run

The copper won, 0.01 g (2 % of it: what a rinse, two papers and a scraping lose); copper in the rock, 0.4 points and
malachite in the rock, 0.7 points (the same 2 %).

## 4. What came

Played strict: 0.4774 g of copper won of 0.4794 g; 19.10 % of the rock against 19.17; malachite 33.22 % against 33.36. All
three ways of playing complete; about 104 lab minutes, most of them the copper coming out and the flask cooling (the clock is sped up); 337 s at the screen at a person's pace, with 350 s of reading: 11 minutes.

## 5. After it

T-METAL stage 2: an impure copper bar refined by electricity.

## The flask cools before it is handled

As first written the burner went off and the hot flask was poured at once. The steps after it were the lesson's slowest:
the least 5.5x at 100x's cap, held by a boiling-hot flask's hydrogen ions. It is also bad practice: hot acid fumes and
burns. So "Burner off" now waits until the flask is under 30 C (the clock may be sped up), and the lesson's least rose
to 19.6x; with glass lifted at 1x (below) it is 58.7x.

## Glass is handled still, and at 1x

The first smoothness walk found three jumps of the lesson's own, each where a gesture met a clock standing at the
tutorial's wait: the whirlpool of a stirred vessel gone in the frame its pour was ordered (by eye 23.6 and 36.9), and the
blue flask dark in the frame the iron was tipped in (37.8). Small copies of the lesson told the causes apart. So:

- before each of the two filterings the stirrer is stopped and the liquid comes to rest (`turning` false);
- the flask is stirred first and the iron goes in after, at 1x (37.8 to 6.8), and the iron is a 200-mesh powder, grains of
  75 micrometres and not 30: it greys the water less (none left), and the copper takes about half an hour of the lab's to come
  out, not ten minutes;
- a pour is done when the vessel holds a film alone, not with its last 2 mL on the way;
- the clock is sped up only to wait, as a check of the step's own (`speed_at_least` 10), and slowed before glass is lifted.

All four are a careful chemist's habits. The faults themselves are the screen's, met wherever a player does the same:
told to Screen (the pour from a stirred vessel) and left to Stage 1522, the timed tip (the powder).

The whole lesson walked after it (82d66bfac's run): no jump found.
