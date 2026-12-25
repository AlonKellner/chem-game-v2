# R12: acids and bases as puzzles, tried on the engine

**Numbers here are the first walkthroughs' (old).** `../PUZZLE_WALKTHROUGHS.md`, "Old numbers and new", maps them; what the rework of
2026-12-21 added is in `R13_reworked_puzzles_on_the_engine.md`. "Lye" here is caustic soda.

**Stage:** 677 (2026-12-21). For `../PUZZLE_WALKTHROUGHS.md`, puzzles 16 to 46 and tests C to G. Played by script through
`chem_tool bench` (Stage 672's build); nothing was played on the screen. `R11_scripts/a1.py` to `a21.py` run them again: each says the
amounts. "Wrong" is the first idea, "way" the way through.

## The readings

| Puzzle | Wrong | Way | Script |
|---|---|---|---|
| 18 Full or spent | acid to salt, water to chalk: 0.499 g of chalk stays; heated: the same | water to salt, acid to chalk: both 0 g. The bead floats in the salt cup, sinks in the other | a1 |
| 3, 18, 21, D with cups filled unevenly | 18, the wrong way round: 0.473 g of chalk stays | 3: the bead rests at the top of 60 mL with 6 g of salt, at the bottom of 100 mL of water. 18: both 0 g. 21: 0.299 g of chalk whole in the lye, none in the water. D: as before | a21 |
| 19 Big cup, small cup (2 g of chalk) | 200 mL with 20 mmol: 0.99 g stays | 20 mL with 50 mmol: 0 g | a1 |
| 20 Balloon | steam: 44 % full, cold again 0.2 % | baking soda: 37 % full, and stays | a12, a6 |
| 21 Which is the lye | chalk lies in both | acid first: 0.398 of 0.4 g stays in the lye, 0 g in the water | a9, a17 |
| 22 Hot without a fire (18 g of saltpetre) | water: 6.5 g stays, 10 °C | lye: 0 g, 27 °C | a14 |
| 22, heat alone | | 1, 2 and 4 M of each: 33, 45 and 70 °C | a1 |
| 23 Salt from two that bite | acid alone, lye alone: a syrup of 3.3 mL, no salt | equal: 2.34 g of dry salt | a1 |
| 25 Two dyes | bromothymol blue: acid and water both yellow | methyl red: acid all red, water half (pH 4.9) | a5, a6 |
| 26 Green | lye by 0.5 mL: pH 3.9, then 11.2 | chalk: 2 g over; filtered, pH 6.8 to 6.9, the dye half and half | a1, a13 |
| 27 White salt | dyed: 2.33 g, dark (lightness 0.1); a count off by 1 mL either way: 88 % pure, and damp | the count (the turn between 31 and 32 mL), then 32 mL without the dye: 1.86 g, 98 % pure, lightness 99.8 | a8, a18 |
| 28 Rust from chalk | strong acid: neither stays; thinned: 0.75 g of chalk stays | vinegar: 0.500 g of rust, 0 g of chalk | a2 |
| 29 Sharp or deep (2 g of chalk) | strong, 0.2 M (pH 0.8): 1.5 g stays | vinegar, 1.2 M (pH 2.3): 0 g | a2 |
| 30 Rust in strong acid | nothing, or table salt: 0 g of rust | sodium acetate: 0.500 g, and all of the acid is now vinegar (pH 4.8) | a7, a13 |
| 31 The chalk back | boiled down: none; lye: 0.13 g, and lime | soda: 1.000 of 1 g | a3 |
| 32 Pure water | lye: 7931 uS/cm left in the water | baryta: 46 uS/cm (pH 4.0) | a13, a2 |
| 33 The right halves | the three other pairs: no saltpetre | nitric acid and potash: 4.86 g | a8 |
| 34 Blue with no lye | chalk: pH 6.3; table salt, saltpetre, sal ammoniac: yellow | soda: pH 9.9, blue | a15 |
| 35 No bubble (20 mmol of carbonate) | soda into acid: 17.4 mmol left poured slowly, 18.2 at once | acid into soda: 20.0, slowly or at once | a13, a17 |
| 36 Saltpetre from two others | | 12.0 g with 0.5 g of salt in it (30 mL) | a5 |
| 37 Blue out of the water | | all of it out (0.488 g); acid puts it all back | a7 |
| 38 Rust out of the blue | chalk: the rust, and all of the blue | copper hydroxide: all of the rust, no copper lost | a2 |
| 39 The white that vanishes (zinc) | all of the lye: 0.03 g | 13 of 50 mL of lye: 0.497 g; or acid after too much: 0.438 g | a2 |
| 40 Rust and white (zinc) | | rust 0.321 g, no white; then white 0.369 of 0.398 g | a7 |
| 41 Rust and white (aluminium) | all of the lye: no white | all of the ammonia: 0.272 of 0.312 g | a17, a9 |
| 42 Salt and sal ammoniac | boiled dry: 0.89 of 1 g of sal ammoniac still there | with lye: none left, 3.95 g of salt | a7 |
| 43 Rust and blue | | ammonia: rust 0.321 g, no blue solid | a7 |
| 44 No acid left | just enough: pH 2.1 | too much: 1.21 g over, pH 3.7, 9.95 of 10 mmol of copper | a8 |
| 45 Copper from magnesium | | acid: 0.500 g of copper, no magnesium | a7 |
| 46 Magnesium from aluminium | acid: only aluminium stays | lye: 0.300 g of magnesium; aluminium 0.09 g after an hour, hot 0.01 g after 15 min | a7 |
| C | boiled dry at once: mixed (3.9 g and 8.7 g) | cold 9.50 g of saltpetre; boiled to 10 mL and filtered hot 6.89 g of salt; neither in the other | a11, a12 |
| D | | played whole: the bead floats in the salt water; chalk goes in the acid; half of that acid each: 0.10 g stays in the lye, 0 g in the water | a18 |
| E | | rust 0.500, chalk 0.997, salt 2.75 g | a10 |
| F | 0.8 g of iron: 0.40 g of it stays with the copper; 0.3 g: only 0.34 g of copper | magnesium, then acid: 0.454 g of copper, no magnesium | a14 |
| G | | rust 0.321, white 0.234, blue 0.292 g: all of each | a16 |

Three of the first seventeen were played whole for the first time: **5** (0.76 g of beads on the paper, 50 mL below), **6** (0.997 g of chalk on it,
all of the salt through) and **7** (3.00 g of salt on it, no iodine). **13** gave next to nothing with 21 g at 55 °C (a11), and 14.2 g with
25 g at 44 °C (a12): the bench needs the larger amount.

## Not shown

- What each walkthrough lists as "Only written" (`../PUZZLE_WALKTHROUGHS.md`); `a19.py` and `a20.py` ran most of what this section named before.
- **27** needs a goal on the salt's colour as well as its purity: the dye weighs next to nothing.
- **G's second road** (ammonia first).
- Colours are named from what the dyes and solids are; how each looks on the screen was not checked.
- **Ways round** were looked for by thinking only.

## Where the engine and real chemistry part

| Here | Really | It touches |
|---|---|---|
| Chalk and magnesium hydroxide go in acid at once, a lump as fast as powder (2 g in 5 grains: gone within a second; a6). Their reactions are marked `equilibrium` in `data/reactions.json` (GAME_SPEC §20, Stage 76); malachite and baking soda have a rate | Acid eats a lump at its surface, so chips are slower than powder [1, 2, 3] | T-PUZ-1. Chalk's gas is gone before a balloon is on, so 20 uses baking soda |
| Hydrochloric acid boiled down stays as a syrup, past 400 °C (a1): the tables have no hydrogen chloride gas | Water and the extra acid both leave, and school labs use this to get dry salt [4] | T-PUZ-2. 23 and 27 |
| A balloon's gas does not reach the liquid under it: 1.26 g of carbon dioxide over lye, unchanged after half an hour (a6). Between joined vessels gas moves only by bulk flow (GAME_SPEC's list of simplifications) | Lye drinks the gas, and the vessel is pulled in [5] | T-PUZ-3. "The balloon that empties" |
| Iron in acid loses nothing one can see | It dissolves, slowly | F's failing idea; Pack is checking iron and zinc in acid |
| Aluminium in acid stays | It goes, once its skin is through | 46: acid would then take both; the way through stands |
| Copper hydroxide goes into very strong lye (50 mmol in 100 mL: all; 35: none) | To be checked (Pack) | 43 and G: the bench's lye has a limit |

**The glass tube is not on this list.** My first tube carried nothing because it was laid wrong: I took a bench square for 3.19 cm, it is 3.404 cm,
and the tube ended under a beaker's floor. Laid as the tubing tests lay theirs, into a second flask, it works (a10): the gas of 1.5 g of baking
soda turns 0.05 mol of lye partly to soda (6.9 mmol), and limewater goes milky (0.13 g of chalk). More gas takes some of it
back (0.14 g, then 0.07), but the milk does not clear. So "milk out of a clear water, by a gas" is a puzzle the lab can hold today; it is not written yet.

## Sources for what a real lab does

1. Lund, Fogler, McCune, Ault 1975, *Acidization II. The dissolution of calcite in hydrochloric acid*, Chem. Eng. Sci., doi:10.1016/0009-2509(75)80047-9.
   **The title and record were read, not the paper:** its rates are to be read by the stage that takes T-PUZ-1.
2. Peng, Crawshaw, Maitland, Trusler 2015, Chem. Geol. 403, 74 to 85, doi:10.1016/j.chemgeo.2015.03.012 (abstract read): calcite's rate in hydrochloric acid, 25 to
   80 °C, pH 2.0 to 3.3, at the surface of a turning disc.
3. For magnesium hydroxide: Pokrovsky, Schott 2004, Geochim. Cosmochim. Acta 68, 31 to 45, doi:10.1016/S0016-7037(03)00238-2 (record read, not the paper).
4. NCSSM, *Reaction of sodium hydrogen carbonate with hydrochloric acid* (a student's lab sheet, read): "any excess HCl was evaporated along with the water".
   https://www.dlt.ncssm.edu/core/Chapter6-Stoichiometry/Chapter6-Labs/NaHCO3-HCl_lab_web_ver.doc
5. *Science in School* 10 (read): a bottle of carbon dioxide shaken with sodium hydroxide "should start to collapse as the carbon dioxide gas reacts".
   https://www.scienceinschool.org/wp-content/uploads/2014/11/issue10_climate.pdf
6. For puzzle 27: the Royal Society of Chemistry's *Titrating sodium hydroxide with hydrochloric acid* (read) does the same: titrate with an indicator, then again "without
   any indicator", then evaporate. https://edu.rsc.org/resources/titrating-sodium-hydroxide-with-hydrochloric-acid/697.article
7. For puzzles 26 and 44: Chemguide, *Making salts* (read): "add an excess of a solid metal or metal oxide to an acid. Then filter off the excess".
   https://chemguide.co.uk/14to16/acids/saltpreps1.html
