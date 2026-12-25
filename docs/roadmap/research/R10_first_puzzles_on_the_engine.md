# R10: the first ten puzzles, tried on the engine

> **Superseded the same day.** The user turned these puzzles down (`../PUZZLES.md` §6). Kept for what the engine did.

**Stage:** 677 (2026-12-21), for `docs/roadmap/PUZZLES.md`. Each puzzle's bench was written as a file and played by a
script (`chem_tool bench`, `chem_tool` built from Stage 672's branch), an honest solution and the ways round it. These
are readings of the lab, not looks: nobody has yet played one on the screen. No game code or data changed.

| # | Puzzle | It can be solved | What was tried against it | What the bench must do |
|---|---|---|---|---|
| 1 | Turn water blue with a white powder | 4 g of anhydrous copper sulfate in 50 mL: dissolved in 30 s, the water 6.8 K warmer | Table salt, saltpetre and baking soda leave it clear, and cool it (by 1, 5 and 4 K) | The heat is a second surprise to use: the only powder that warms |
| 2 | Fill a balloon with no pump | 3 g of malachite in 50 mL of 1 M sulfuric acid, a 400 mL balloon: 78 % full if closed at once | Closed after 10 s: 62 %; 30 s: 38 %; 60 s: 17 %; 120 s: 2 %. Water warmed over a burner: 30 % at 70 °C, then the balloon bursts | No burner in the cabinet. A goal of 70 % asks for a quick hand; 55 % forgives |
| 3 | Get the salt back | 20 mL with 0.05 mol: dry in 5 to 10 min, all 2.92 g back | None found | Left on the flame, the dish passes 500 °C: the cracked glass of the mishaps track will matter here |
| 4 | Make a bead hang halfway | Brine, then water laid on it gently, then nylon beads: they rest at 40 mL of 75 (39 after an hour) | Water first, or poured fast: the beads lie on the floor | Replaces "stack liquids that refuse to mix", which any order solves |
| 4b | Make a bead float (one liquid) | Polystyrene in 100 mL of water rises between 7 and 8 g of salt | None: 7 g leaves it down | A gentle first one before 4 |
| 5 | Which two clear bottles make snow | Silver nitrate with table salt or barium chloride; barium chloride with sodium sulfate: white at once. The other seven of ten pairs stay clear | Trying every pair works | Few test tubes, and the answer given for all bottles together |
| 6 | Which bottle is which, by dyes | Acid, baking soda and lye: bromothymol blue tells the acid from the other two; phenolphthalein tells the lye (deep pink) from the soda (faint) | One dye alone leaves two alike | **My first version failed:** plain salt water stands at pH 5.6 (the air's carbon dioxide), where bromothymol blue is yellow, as in acid |
| 7 | The faintest pink | 25 mL of 0.1 M acid: clear at 25.05 mL of base, faint at 25.10, full pink at 25.20 | None | One drop decides. The pink fades within the hour as the air's carbon dioxide goes in: a puzzle of a later level |
| 8 | Grow silver on copper | 1 g of fine copper wire, stirred, in 0.2 M silver nitrate: 0.13 g in 2 min, 0.44 g in 10 | 20 coarse pieces unstirred: 0.012 g in an hour | Fine wire. Zinc and iron work as well, so the goal names the silver, not the metal |
| 9 | Make ice with nothing cold | 10 mL at 20 °C in the bell jar, stopcock shut, pump on: it cools as it boils, ice from about 5 min, all ice (8.3 g) by 13 | Stopcock left open: nothing happens | Replaces "boil water with no fire". 30 mL takes over 25 min; 5 mL is quicker |
| 10 | Dark when the bell rings | Iodine clock: dark between 60 and 75 s; with 5 mL more water by 105 s, 10 mL by 135 s, 20 mL by 196 s; at 35 °C by 30 s | None | Two ways to tune it, water and warmth, both smooth |

**The breakthrough, "the same number in every cup".** Three jars (table salt, saltpetre, blue copper sulfate), three
cups to hand in, each to hold 0.0200 mol within 2 %. The lab's own goals (`mol`) judge them, a chain of three monitors
judges them together:

| Handed in | Verdict |
|---|---|
| Equal counts (1.169, 2.022, 4.994 g) | passes |
| Equal weights (2 g each) | fails |
| One cup right | fails, and says only that |
| Two cups right | fails, and says only that |

**Why not "use up both, nothing left".** Barium chloride and sodium sulfate leave nothing at equal counts and 0.69 g of
sulfate at equal weights, so the check works. But it can be passed without counting: add a little, let the cloud settle,
add more until no new cloud comes (tried: the end is found within one portion). That is a titration, a skill of level 2.
Handing in dry cups leaves nothing to watch. An acid salt and a base with no dye is as blind (pH 6.6, 7.4 and 10.9 at
2 % under, equal and 2 % over).

**What the engine lacked for these:**
- No bubbles are reported for water boiling under the vacuum (`bubbles_cm` was 0 at every reading), so puzzle 9 is
  checked by its ice. Whether the bubbles are drawn was not looked at.
- A condition reads how light a liquid is (`lightness`), not its colour's name, so "blue" is checked by what is dissolved.
- Red cabbage, the one dye with a colour for each strength, is not in the tables.
