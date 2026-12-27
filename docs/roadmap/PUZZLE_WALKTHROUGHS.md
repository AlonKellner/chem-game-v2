# The puzzles, solved step by step

**Still under the user's review** (q707, iteration 3): this file is on main (Stage 1365) because the game shows each puzzle's number from it ("48. Green", held by `test_puzzle_numbers.cpp`); its design is not closed. A puzzle's number changes only with the user's word. `PUZZLES.md` and the research notes it names are on the branch `stage-677` until that stage lands; this file's edits go on there and land with it.

**Stage:** 677. **Iteration 4** (2026-12-25), from the user's notes on iteration 3 (`# Puzzles Feedback.md`, beside this file: "With this
feedback applied, this is ready for implementation. From here it's just smaller refinements."). New puzzles carry the number of the one
before them and a letter (2a, 18 in three sets, 55a, 62a ...) until the user renumbers; the user's questions on 19, 22, 41, 44/45/48, 52,
56 and 63/64/66 were asked in one question (q1481), and the user approved every recommendation (2026-12-25), marked here *(approved)*. Iteration 3 (2026-12-23) was written from the
user's notes on iteration 2 (`Puzzle_Feedback.md`). The
principles are in `PUZZLES.md` §2 (P1 to P19). The amounts that were played on the engine by script are in `research/R11` to `R13`. Nobody has
played any puzzle on the screen yet.

## The four kinds of puzzle

Each puzzle is one of four kinds. The kinds stand side by side and are spread through the whole journey: a test is a step of learning, not a
final exam (P14).

| Kind | What it is for | Mark |
|---|---|---|
| **Introduction** | Meets something basic that later puzzles build on. Still a small riddle, never a task (P15). Where a control is new, the screen guides the hand. | I |
| **Riddle** | Teaches one new truth through a tempting wrong idea, a failure the player can see, and a deduction. | R |
| **Test** | Teaches nothing new. Asks the player to use what they know, cleverly and in the right order. | T |
| **Show-off** | Something that would once have been out of reach and now feels simple. A treat, and a boost of confidence. | S |

## Each puzzle

- **Asked**, and what is on the bench. This is all the player is told.
- **First**: what they will probably try, and what they see.
- **Then**: what is left to think, and the aha.
- **Solved**: the steps. The last line, in italics, is the truth they have earned.
- **Run**: what was played on the engine by script. Anything marked "only written" has not been tried yet. A new puzzle in this iteration is
  only written unless it says otherwise.

## What the player always sees (P8, P16)

- **Vessels.** Every vessel in a puzzle is secret. It shows its labels, colour, how full it is (in the picture), what lies in it, its weight
  and its temperature. It keeps what it holds, and the number for its room, so that a density is something to find (18's way), not two numbers
  to divide (Stage 1424, q1472). A puzzle may keep more, or tell more, by its own data (Stage 1402): 27 keeps the weight. Once the puzzle is
  solved, a vessel shows everything it holds.
- **The HUD, not the picture** (the user's round 3). Every sign of what is happening is a flat HUD icon, never a glow over the rendered bench,
  so the eye always knows which is the world and which is the game:
  - above each vessel, a row of small icons that animate: its temperature (rising or falling), its pH, its weight and its room, each with its
    own up or down;
  - a reaction or a dissolving that matters has its icon in the row too, marked as giving heat or taking it;
  - an icon may glow, inside its own box only (Screen's Stages 1427 and 1428).
- **pH.** pH is shown on every liquid that is not neutral, as temperature is. A secret vessel hides its pH until solved. Where a puzzle's
  lesson is not the dye, the pH meter reads it (the user's P16 answer: the meter in 37, 38 and 41, none in 44 and 45; Stage 1419).
- **Reactions.** Every reaction has its own icon, and the player can open it to see:
  - only what it changes of temperature, pH, weight and room, and by how much;
  - the process in a simple notation: a formula for a reaction, plain words and arrows for dissolving, melting, boiling;
  - the heat given or taken;
  - the atoms coloured by where they came from (P17, the user's 42). The colouring fades back and forth between two views. In one, each starting
    substance has a colour and the products' letters take those colours. In the other, each product has a colour and the starting substances'
    letters take those.
- **Tools** (the user's round 3). Every so often a puzzle brings a tool that makes the technical part easy, so the thinking is what is left. A
  tool may come back, or stay for a section:
  - **reference tables**, from "How much room" on: densities (aluminium, iron, lead, water, salt water), how much of each salt water takes
    cold and hot, the dyes' colours, how willing each metal is (64);
  - **calculators**: a puzzle that teaches a calculation gives its calculator ("chalk per mL (g)" × "vinegar (mL)" = "chalk (g)", 53); later
    the player makes their own (Year1's design, asked of the user);
  - **the pipette**, for a few drops from one place to another with nothing wasted (27, 37 onward);
  - **the density jar on a scale**, which shows a thing's weight and the water it pushes up, together (18);
  - **the notebook and the metal chart** (65 onward).
- **Time.** From 6 on, where a puzzle asks the player to wait, the clock can be sped up, so no one waits the lab's minutes in real life.
- **Names.** A puzzle's name points the way without giving it away ("Which into which", 60).
- **Help on every level** (the user's 45).
  - Each section's name says its lesson.
  - Each section ends with a short summary. It stays open to read, and has a longer explanation if wanted.
  - Hints can be asked for at any time.
  - When a mistake has spoilt the bench beyond repair, a hint about that mistake is offered.
  - Each level has an optional explanation that walks through the solution.

## Names (P9)

**Labels (the user, 2026-12-26):** most labels are pre-written and constant; they do not change when the contents change, so a puzzle controls exactly what a label says. Only a very specific label updates by itself (none yet). An empty vessel wears no label and is told by its name.

**Titles (the user, 2026-12-26):** a level's title does not explain the exact idea but mentions the central realization subtly; an introduction (I) may be more explicit; and a title may guide the player where that helps (6 keeps "Wait before you pour"). A title is never repeated (a test holds it, `test_puzzle_titles.cpp`).

On labels and in lessons, every substance is named by its everyday name, its scientific name and its formula.

| Everyday | Scientific | Formula | First met |
|---|---|---|---|
| water, ice, steam | water | H₂O | 1, 15 |
| hydrochloric acid ("acid") | hydrogen chloride in water | HCl | 1 |
| oil | cyclohexane | C₆H₁₂ | 1 |
| table salt | sodium chloride | NaCl | 3 |
| saltpetre | potassium nitrate | KNO₃ | 3 |
| chalk | calcium carbonate | CaCO₃ | 4 |
| sand | silicon dioxide (the tables' "quartz") | SiO₂ | 5 |
| clay | kaolinite | Al₂Si₂O₅(OH)₄ | 7 |
| iodine | iodine | I₂ | 10 |
| pink rock salt | sodium chloride with a trace of iron oxide in its crystals | NaCl (Fe₂O₃) | 13 |
| glass beads | glass | mostly SiO₂ | 17 |
| lumps of aluminium, iron and lead | aluminium, iron, lead | Al, Fe, Pb | 18 |
| a nylon bead | nylon | (C₁₂H₂₂N₂O₂)ₙ | 19 |
| air | nitrogen and oxygen | N₂, O₂ | 20 |
| caustic soda (a base) | sodium hydroxide | NaOH | 32 |
| the fizz | carbon dioxide | CO₂ | 4, 35 |
| calcium's salt in water | calcium chloride | CaCl₂ | 4 |
| the first dye | bromothymol blue | C₂₇H₂₈Br₂O₅S | 43 |
| the second dye | methyl red | C₁₅H₁₅N₃O₂ | 44 |
| rust | iron(III) hydroxide | Fe(OH)₃ | 50 |
| vinegar | acetic acid | CH₃COOH | 50 |
| vinegar's salt | sodium acetate | CH₃COONa | 54 |
| washing soda | sodium carbonate | Na₂CO₃ | 55 |
| baryta water (a base) | barium hydroxide | Ba(OH)₂ | 56 |
| sulfuric acid | sulfuric acid | H₂SO₄ | 56 |
| barium white | barium sulfate | BaSO₄ | 56 |
| nitric acid | nitric acid | HNO₃ | 58 |
| caustic potash (a base) | potassium hydroxide | KOH | 58 |
| Chile saltpetre | sodium nitrate | NaNO₃ | 58 |
| potash salt | potassium chloride | KCl | 58 |
| baking soda | sodium hydrogen carbonate | NaHCO₃ | 60 |
| iron dust, copper dust | iron, copper | Fe, Cu | 62 |
| hydrogen | hydrogen | H₂ | 62 |
| black copper powder | copper(II) oxide | CuO | 63 |
| blue crystals | copper(II) sulfate | CuSO₄·5H₂O | 63 |
| blue flakes | copper(II) hydroxide | Cu(OH)₂ | 65 |
| zinc white | zinc hydroxide | Zn(OH)₂ | 67 |
| ammonia (a weak base) | ammonia in water | NH₃ | 69 |
| aluminium white | aluminium hydroxide | Al(OH)₃ | 69 |
| sal ammoniac | ammonium chloride | NH₄Cl | 71 |
| magnesium | magnesium | Mg | 75 |

**Contents:** [Part one, 1 to 31](#part-one-mixing-and-separating) · [Part two, 32 to 77](#part-two-acids-and-bases) ·
[Mystery puzzles](#mystery-puzzles-new-the-users-round-3) · [How it hangs together](#how-it-hangs-together) · [Iteration 2's numbers and the new ones](#iteration-2s-numbers-and-the-new-ones)

---

# Part one: mixing and separating

## Move things, and wear the gear

### 2a. Carry it safely (I) (new, the user's round 3 on 70; the FIRST puzzle, before any pour: the user 2026-12-26)
**Asked:** move three things to their marked places across the lab. *Bench: an empty beaker; a beaker of 1 M hydrochloric acid; a beaker of hot water, at 82 °C (78 °C until Stage 1551, where a bare hand on its wall proved survivable and the puzzle was still solved bare-handed; the 400 °C crucible is puzzle 70's: glass skin damage from 70 °C in 10 s, NASA OCHMO-TB-009); the four pieces of gear on a hook: goggles, a lab coat, gloves, a gas mask. Each piece has its own health bar: eyes,
body, hands, lungs.*
**First:** pick up the empty beaker and carry it: nothing happens. The acid next: in the first form nothing drops yet; the splash (the spill stage) and the burn (Stage 1551) come next, and then the hands' bar and the eyes' bar fall.
**Then:** each bar is a part of the person, and each piece of gear guards one of them.
**Solved:** goggles, coat and gloves on, then the three carried. The bars stay green.
*Each part of you has its own guard. Put it on before you need it.*

It teaches moving things, the gear, and its four bars, early; from here the player wears what they like, and later puzzles judge it (70: the
mask and the hood). **Run:** only written; the gear and the bars are Mishap's to design (asked of the user first).

**Section summary:** carry what is safe, wear what is not. Each part of you has its own guard.

## Pour it all, or a little at a time

### 1. The top layer first (I) (the user's 2)
**Asked:** the acid in cup A, the water in cup B, the oil in cup C. *Bench: a cup of 20 mL of acid; a cup with 30 mL of oil lying on 50 mL of
water; three empty cups, A, B and C.*
**First:** tip the oil-and-water cup into C. Both go, in a rush.
**Then:** the oil lies on top, so it reaches the lip first. To keep the water back, the pour has to stop at the line.
**Solved:**
1. The acid all at once into A.
2. Hold the pour on the oil-and-water cup. The pour bars show how much is leaving, and the pour is stopped when the line between the layers
   reaches the lip: the oil is in C.
3. The water, all at once, into B.

*A cup can be poured out whole, or a little at a time. Layers pour apart, the top one first.*

**Guidance** (an introduction teaches the hand too). A hand on the screen picks up the first cup and holds it over another. The hold widget
pulses until it is held, and its bars fill as the liquid leaves.

**Run:** the layers pour apart (`a23`: 28 mL poured gives 21.7 g of oil and no water; 35 mL brings 5.4 g of water). Only written: the acid.

### 2. One cup short (R) (the user's 1)
**Asked:** the acid in cup A, the water in cup B, the oil in cup C. *Bench: three cups of 100 mL, each with 40 mL of the wrong liquid. A holds
water, B holds oil, C holds acid. Each label says what the cup holds now and what it wants. No other cup.*
**First:** the acid is wanted in A, so the acid goes into A, onto the water. There is no line: the two have become one liquid, and neither
can be had back. The bench starts again.
**Then:** water and acid must never touch. But oil lay on water in 1 and came off again. Oil can share a cup with either of them. It is the
only liquid that can wait in someone else's cup.
**Solved:**
1. Oil (B) onto the acid in C. It floats. Now B is empty.
2. Water (A) into B. Done for B; A is empty.
3. Pour the oil off C, by a held pour, onto the water in B. It floats there.
4. Acid (C) into A. Done for A; C is empty.
5. Pour the oil off B into C. Done.

*Liquids that mix can never be parted again. Liquids that lie in layers can share a cup for a while.*

**Run:** only written. Its parts were run: oil lies on water and pours off (`a23`). The engine mixes every watery liquid at once, so oil lies
on the acid as it does on water.

**Section summary:** pour it whole, or hold it and pour a little. Some liquids become one and stay one. Others lie in layers, lighter on top,
and pour apart.

## What water takes, and what it leaves

### 3. One water, two solids (I)
**Asked:** make both solids disappear. *Bench: 6 g of table salt, 4 g of saltpetre, one cup of 20 mL of water.*
**First:** the salt alone. It goes, and the cup barely changes temperature. The saltpetre goes in after it, and the cup turns cold: its temperature
icon above it falls, down to about 13 °C.
**Solved:** both in, and stir. Both go, and the water is clear.
*Water takes some solids, and more than one at a time. Taking one in can cool the water.*

The amounts are exactly half of what puzzle 12 asks for. That is a clue for later.

**Run:** the solution (iteration 2's 11: the halves in one 20 mL cup). Only written: how cold the cup gets with these amounts.

**Round 3:** the two powders lie together on a scale that reads "10 g". 11 has the same scale with the salt alone on it, also 10 g, and it
does not all go: the player should think back to here.

### 4. No room for water (R) (the user's 4; reworked 2026-12-24 for the engine's physics)
**Asked:** make the chalk disappear, and keep all of the water, clean, in cup B. *Bench: cup A, a 50 mL beaker filled to the brim (74.5 mL) with 70 g of water,
1 g of chalk lying on its floor; a cup of 20 mL of acid; cup B, empty.*
**First:** stir. The cup turns milky, then settles again. The chalk does not go, however long they wait.
**Then:** water took the salts in 3 but will not take this; acid fizzed on chalk in 5. So the acid goes in. Cup A is full: the acid sinks
under the water, the chalk fizzes and goes, and some of the solution is pushed over the rim and onto the bench, about 10 g of it (with a tenth of the calcium). The chalk is gone,
but the water is not all kept: the goal's water bar stops short. Pour the acid into B first and tip cup A into it, and all the water is
kept, but now it is acid water, not clean. The water and the acid must not meet, and there is no room for both in cup A.
Does the chalk need the water at all?
**Solved:** pour the water off gently into cup B; the chalk stays where it lies, wet with a few drops. Pour the acid onto the chalk. It
fizzes, the glass grows warm, and the chalk is gone. B holds about 70 mL of clean water.
*Not every solid goes into every liquid. Acid does not just take chalk in, it changes it: the first reaction. And a full cup has no room:
what goes in pushes something out.*

**What the player can open:** the fizz is a reaction sign. Opened, it shows CaCO₃ + 2 HCl → CaCl₂ + H₂O + CO₂, with the heat it gave. The gas
is named here, and comes back in 35.

**Run:** all three ways, on the engine (Flow's Stage 1281, 2026-12-24). Acid into the full cup A sinks and pushes 10 g of the solution over (a tenth of its calcium):
the chalk goes, B is empty. Acid into B and A's water after it: 90 g of acid water in B with 0.74 g of chloride, and the chalk still in A.
A's water poured off into B: 69.99 g of clean water there, then the acid on the chalk: gone. The goal's terms: A's chalk at most 0.02 g and
its calcium at least 0.0085 mol (Stage 1667: 85 % of the chalk's 0.00999 mol, just under the worst real spill, 89 %: the chalk is dissolved there, not carried off, and half of it tipped out undissolved is no win; it was 0.0098, and the acid poured into the full cup, the road above, loses 11 % of its calcium over the rim and so failed a goal that said "the chalk gone" when the chalk was gone); B's water at least 69 g (the pour-off keeps 69.99 of 70; a hand may lose a few drops), its chloride at
most 0.0005 mol and its chalk at most 0.02 g (Stage 1667: else chalk carried over with the water goes unseen). If the player stirs first, the chalk must settle before the pour off; that is puzzle 6's lesson, and 4 does not need the
stir.

**Round 3, stirring a full cup** (Chem's group with Screen): a stir keeps a margin from the brim. In a cup filled nearly to it, the stir
falls back to a gentle one, turbulence that does not move the surface, like a weak stir bar.

### 5. What nothing takes (I)
**Asked:** dissolve everything on the tray that will dissolve, and hand in what will not. *Bench: a dish each of table salt, chalk and sand,
1 g each; water; acid.*
**First:** so far everything has gone into something. Sand into water: nothing. Sand into acid: nothing, not even a bubble.
**Solved:** salt into water, chalk into acid, and all of the sand handed in.
*Some solids go into nothing on the bench. Sand is one.*

**Run:** both. Barium sulfate stands in for sand: 1.00 g stays whole in water and 0.99 g in acid, also when boiled (`a24`; T-PUZ-4).

**Section summary:** water takes salt and saltpetre, together if it must. Acid takes chalk by changing it. Sand goes into nothing.

## Wait, or stop it on the paper

### 6. Wait before you pour (R) (the user's)
**Asked:** all of the chalk, with no salt left in it. *Bench: 3 g of table salt and 1 g of chalk as one pile in a cup, a jug of water, an empty
cup. No paper.*
**First:** water in, stir until the salt is gone, and pour off. The chalk is still stirred up and goes over with the water: 0.98 g of it.
**Then:** the salt needed the stirring. The chalk needs the opposite. Pouring is the only tool, so what else can change? When they pour, and how
far.
**Solved:** water in, stir until the salt is gone, then stop. Wait a minute while the chalk sinks. Pour gently and stop before the last drops:
39.9 of the 40 mL leave, and all of the chalk stays.
*Water can part two solids. What dissolves leaves with the water. What sinks stays, if you wait.*

**Run:** both (`a23`).

**Round 3:** this is where the speed-up is first offered: the minute of waiting can pass in a few seconds.

### 7. Catch it on the way (R) (the user's 7, second way)
**Asked:** 40 mL of clear water. *Bench: 50 mL of water clouded with fine clay; an empty cup; a funnel with paper.*
**First:** wait and pour, as in 6. A minute, ten minutes: the cloud is as thick as it was, all the way down. Every pour is cloudy. (No wait of minutes clears it; about two hours would, by the physics, and cost the player the time: measured in Stage 1608, 0.077 g of clay still carried over after one hour, none after two.)
**Then:** the chalk in 6 sank because its grains were coarse. This clay hangs in the water everywhere, not in a layer at the bottom. No pour of minutes can
leave it behind. Something has to catch it on the way.
**Solved:** paper in the funnel, the cloudy water through it. The clay stays on the paper, and the water runs through clear.
*Grains too fine to wait for can still be caught. Paper stops a solid, wherever it hangs.*

**Run:** the clay is Chem's `kaolinite` (Stage 1166, on main): stirred into clean water, 96 % is still up after ten minutes and 77 % after an
hour. A little salt clumps it (1.2 mM of table salt: none left up in ten to twenty minutes), so this cup holds clean water. Only written: the
filtering.

### 8. The swap (T) (the user's)
**Asked:** dissolve both. *Bench: table salt lying in acid, chalk lying in water; two funnels with paper, two flasks.*
**First:** more stirring, more of the same liquid. Neither goes.
**Solved:** filter both cups, each into its own flask. Now there are two solids and two free liquids. Salt into the water, chalk into the acid.
Both clear.
*Uses 4 and 7.*

**Run:** both.

### 9. Clean sand, from the tap (R) (the user's 8)
**Asked:** the sand, with less than 1 % of its salt left on it. *Bench: 20 g of sand wet with strong salt water, in a small dish that holds only
15 mL more; a water tap; a funnel with paper; a flask.*
**First:** water from the tap, as much as the dish will take, stir, wait, pour off. The sand's bar stops near 33 % salt. The wet sand still
holds water, and the salt in it.
**Then:** the water the sand holds will not pour, and the sand cannot be squeezed. But that water can be swapped for clean water. The tap never
runs dry; it is the dish that is small.
**Solved:** a dishful of clean water, stir, wait, pour off. Again, and again: each rinse leaves a third, 33 %, 11 %, 3.7 %, 1.2 %, 0.4 %. Five
rinses.
*A wet solid holds some of its liquid, and what is dissolved in it. Many small rinses do what one big one cannot.*

**Run:** Chem's Stage 1167 (a branch, 2026-12-24): 20 g of fine sand keeps about 7.5 mL in its pores, and each 15 mL rinse poured off left a
third of the salt (0.74, 0.25, 0.083, 0.028 g). Only written: this bench, and the tap (Watch's).

### 10. The wrong one kept (R)
**Asked:** dry salt with no iodine in it. *Bench: two jars of the same mixed powder (3 g of table salt, 0.2 g of iodine), water, oil, a funnel,
a flask.*
**First:** water and paper, as in 6 and 7. The salt goes through, and the dark iodine stays: the wrong one was kept.
**Then:** the separating was right and the liquid was wrong. They need a liquid that takes the iodine and leaves the salt. Nobody has asked the
oil.
**Solved:** the second jar into the oil, and stir. The oil turns purple, and the salt lies white under it. Filter: all 3 g of salt stay on the
paper.
*Choose the liquid that takes away what you do not want.*

**Run:** both.

**Section summary:** what sinks can be waited for. What is too fine to wait for, or will not sink, is stopped on paper. What dissolves goes
through the paper, so choose the liquid that takes what you do not want. A wet solid keeps some of its liquid: rinse it, little and often.

## A liquid gets full

### 11. Too much salt (I)
**Asked:** dissolve all of the salt. *Bench: 10 g of table salt, a cup half full (20 mL of water), a second cup of 20 mL of water.*
**First:** tip it in and stir. Most goes, then it stops. Nearly 3 g lie there, however long they stir.
**Then:** a moment ago the water was good at this, and the salt has not changed. The water has had enough.
**Solved:** pour in the second cup. The rest goes.
*A liquid gets full.*

**Run:** both.

**Round 3:** the salt lies alone on a scale that reads "10 g", as 3's two powders did together. In 3, 10 g went; here 10 g does not. The
difference is that 3 had two salts.

### 12. Full, but not for that (R)
**Asked:** dissolve both solids. *Bench: 12 g of table salt, 8 g of saltpetre, two cups of 20 mL of water.*
**First:** a cup for each. Both cups keep a rest: 4.9 g of salt in one, and saltpetre in the other (3.47 g on the engine, Flow's Stage 1259; this page once said 2.6 g).
**Then:** both cups are full, and there is no more water. But full of *what*? In 3, 6 g of salt and 4 g of saltpetre fitted in one cup this size.
That is exactly half of what is here.
**Solved:** half of each solid into each cup. Both clear.
*A liquid full of one thing still has room for another.*

**Run:** both.

**Round 3:** the two solids are on the scale again (12 g and 8 g), so 3 and 11 are fresh: 3's halves in one cup, 11's one salt too much.

### 13. Pink wash (R) (the user's 12)
**Asked:** at least 5 g of the pink salt, with no saltpetre on it. *Bench: 6 g of pink rock salt with 1 g of saltpetre mixed in; 50 mL of water;
a big jar of plain white table salt; a funnel, a flask.*
The label says why the pink salt is pink: a trace of iron oxide inside each crystal. That colour does not wash off while the crystal is whole.
**First:** wash it in the water. The saltpetre goes, and so do the pink crystals: the water clears, and a faint trace of red specks settles
where the salt was.
**Then:** they need water that takes saltpetre and refuses salt. From 12, a full liquid takes no more of its own kind, and still has room for
another. The white salt is there to fill the water.
**Solved:** stir white salt into the water until some is left over, and filter that rest off. Stir the pink salt into the full water, wait,
filter. The saltpetre has gone through, and the pink crystals lie whole on the paper.
*Fill a liquid with what you want to keep, and it leaves it alone.*

**Run:** both, with plain salt (iteration 2's 12). The pink salt is Chem's `pink_rock_salt` (Stage 1177, on main): 6 g gone in 50 g of water
within two hours, leaving 1.4 mg of hematite specks; whole for two hours in full salt water. Only written: its colour on the screen.

### 14. Keep the pink (T)
**Asked:** the pink salt, solid. *Bench: 6 g of pink rock salt, 1 g of chalk and 1 g of saltpetre in one powder; thin acid; white table salt; a
funnel, a flask.*
**First:** the acid, for the chalk. It takes all three.
**Solved:** stir white salt into the acid until some is left over, and filter. The powder in: the full acid takes the chalk and the saltpetre and
refuses the salt. Filter: 5.6 of 6 g.
*Uses 4, 7 and 13.*

**Run:** both, with plain salt (iteration 2's B). Only written: the last filtering.

**Section summary:** a liquid gets full. Full of one thing, it still has room for another. Fill it with what you want to keep.

## Ice, water and steam

### 15. Where the number waits (I)
**Asked:** take one tube above 105 °C and the other below −5 °C. *Bench: two sealed tubes, each with 2 mL of water and mostly air; a
burner; the cold bath (its label: "ice and salt, −22 °C"). The tubes are big enough that the air's pressure hardly matters.*
**First:** the burner under one tube, and they watch the temperature climb. At 100 °C it stops, and stays there while the water boils
inside the closed tube. Only when the last of it is steam does it climb on, past 105 °C.
**Then:** the other tube in the cold bath does the same at the other end. It falls to 0 °C and waits there while ice grows. Only when it is all
ice does it fall to −5 °C.
**Solved:** both, as asked. The two waits are what they will remember: the goal could not be met until each was over.
*Water is ice, water or steam, depending on its temperature. While it is changing from one to another, the temperature waits.*

The tubes hold little water on purpose: the waits are long enough to see (a minute or two each) and short enough that holding a temperature
by them, in 16, will not work.

**Run:** iteration 3's form (`a22`: a cup empty after 415 s at 100.2 °C; a tube 10 g of ice at −21 °C). Only written: the sealed tubes, their
pressure, and the waits at this size.

### 16. Hold it for an hour (R) (the user's 15)
**Asked:** hold one tube at 0 °C and the other at 100 °C, both for an hour. *Bench: 15's two small sealed tubes; two large beakers; a water
tap; the cold bath; a burner.*
**First:** the tubes as in 15: one in the cold bath, one on the burner. Each waits a minute or two at its change, then goes on past it. Taking
them in and out every minute does not last an hour.
**Then:** in 15 the temperature waited while the water changed, and it waited only as long as there was water to change. The tubes hold too
little. The beakers can hold a lot.
**Solved:** fill both beakers at the tap. One tube into each. One beaker into the cold bath, the other on the burner. The big water freezes, or
boils, slowly, and holds its tube at 0 °C, or at 100 °C, for the hour.
*A change of state is a thermostat, and a bigger one lasts longer.*

**Run:** only written. Its parts were run: ice alone holds a tube at 1.6 °C (`a22`), and boiling held 100.2 °C (`a22`). The beakers' size is to
be set on the engine so that an hour is held, and the tubes' water so that they cannot hold it alone.

**Held (Flow, 2026-12-25; the Inbox agreed), for iteration 3's form.** The tube in a bowl of slush levelled off 1.35 to 1.4 °C above the bowl,
stirred or not (Wall is looking for a source), and the salt bath held a tube at 0.00 °C for 8 minutes while it froze. The goal's band round
0 °C waits on Wall, as before.

**Section summary:** water is ice, water or steam. While it changes, its temperature waits: at 0 °C melting or freezing, at 100 °C boiling.

## How much room (the user's 3 and 15)

From here the bench has its first reference table (the user's round 3): the densities of what these puzzles use, aluminium 2.7, iron 7.9
and lead 11.3 g in each mL, water 1.00 and salt water about 1.2 at its fullest. It stays for the section.

### 17. Up to the mark (R)
**Asked:** bring the water in this glass exactly to the mark. *Bench: a glass of water 10 mL below its mark; a jar of glass beads. No more
water, no tap.*
**First:** look for water. There is none.
**Then:** the glass must be fuller, and nothing liquid can be added. Whatever goes in takes up room.
**Solved:** beads in, one handful at a time. The water climbs; the last few beads, one by one, bring it to the mark.
*A solid that sinks pushes the water up by its own volume.*

**Run:** only written.

### 17a. The same room (R) (the user's round 3, set A of three)
**Asked:** sort the three lumps into the trays aluminium, iron and lead. *Bench: the density jar: a jar of water standing on a scale, which
shows the weight of what goes in and how far the water rises, together; three trays labelled with the grams in each mL; the lumps hide their
mass (the user's yes, 2026-12-26 09:25: weight shown only on the bench scale), so the scale is the one weigher.*
**First:** they look alike. Into the jar, one at a time: each raises the water 5 mL.
**Solved:** the scale tells them apart: 13.5 g, 39.4 g, 56.7 g. Same room, different weight: the heaviest is lead.
*Things of the same size differ in weight by what they are.* An obvious mistake (the extremes swapped, lead in aluminium's tray or the other
way) shows as one (Stage 1209).

### 17b. The same weight (R) (the user's round 3, set B of three)
**Asked:** as 17a, with three lumps of 15 g each, of different sizes.
**First:** the scale says 15 g each time. Weight cannot sort them.
**Solved:** the water rises 5.6 mL, 1.9 mL, 1.3 mL. Same weight, different room: the biggest is aluminium.
*Things of the same weight differ in size by what they are.* The obvious mistake is by size (the biggest in lead's tray, the smallest in
aluminium's).

### 18. Heavier for its size (R) (the user's round 3, set C of three)
**Asked:** as 17a: five lumps of different sizes and weights. The tags show the weights again.
**First:** by weight, as in 17a. The heaviest is a big lump of iron, and the lightest a small one of lead: wrong. That is the obvious
mistake (iron in aluminium's tray, lead in iron's).
**Then:** 17a sorted by weight because the room was the same, and 17b by room because the weight was. Here both differ. The trays' labels give
the grams in each mL.
**Solved:** each lump into the jar: the scale and the rise together, 2.7 g in 1 mL, 15.7 g in 2 mL, 45.4 g in 4 mL ... Weight over room, and
they sort.
*What a thing is shows in its weight for its size, not its weight alone.*

The rises are 1, 2, 3, 4 and 5 mL, whole numbers each different, so the sum is done at a glance (P18); no lump is wider than the jar (LW1). A calculator, "weight (g)" / "room (mL)", can be
given the first time (the user's round 3, Year1's calculators); the player has the labels to compare.

**Run:** set C as built (Flow's Stage 1324, 2026-12-25, with a measuring glass in place of the jar; Stage 1460 the jar): aluminium 1 mL
2.7 g, iron 2 mL 15.75 g and 5 mL 39.37 g, lead 3 mL 34.02 g and 4 mL 45.36 g (the data's 2.70, 7.874 and 11.34 g/mL; Stage 1540: whole millilitres each different, none over
5 mL, since a 10 mL lump, 26.7 mm, is wider than the jar), each raising the water by its own number of mL. Since Stage 1402 its lumps tell their weight and keep their room. Sets A and B as built (Flow's Stage 1540,
2026-12-26): see docs/TDD_1540_HEAVIER_IN_THREE_SETS.md.

### 19. The bead that hangs (R) (the user's 3, made a riddle; layered, round 3)
**Asked:** make the bead hang in the middle of the glass, neither on the bottom nor at the top, and stay there for ten minutes. *Bench: a tall
glass with a nylon bead lying on its bottom; a cup of full salt water (26 %); a jug of water.*
**First:** stir salt water and water together in the glass: the bead lifts, and it goes all the way to the top, or stays at the bottom. Never
the middle.
**Then:** it floats in what is heavier for its size than itself (18), and sinks in what is lighter. The salt water is heavier than the bead,
the water lighter. Mixed, the glass is one water, all the same. The bead needs heavier water below and lighter above.
**Solved:** the salt water first, 20 mL, then the water poured gently on top, 20 mL. The bead rises off the floor to the boundary and stays
there. (The other way round, salt water onto water, they mix and the bead sinks.)
*A thing floats in what is heavier for its size than itself. Layers that are not stirred keep their places.*

**Run:** on the engine (Chem, 2026-12-25): the bead rests at the boundary (20.0 mL) within 10 s and is still there after an hour (19.94 mL);
salt water poured onto water mixes, and the bead sinks to the floor. Iteration 3's stirred form is gone.
Built as a puzzle (Flow's Stage 1465, `data/puzzles/bead_hangs.json`): 20 mL of the 26 % salt water, then 20 mL of water poured
gently: the bead rests at 22.6 mL, the top of the salt water's layer, for ten minutes and more (the goal: between the 15 and 25 mL
marks for 600 s). Stirred half and half, and water first with the salt water laid over it, it lies on the floor. The matched mix
(all the cup's salt water and 0.29/0.71 of it of water, stirred) sends it to the top (40.9 mL): no second way on the engine.

### 19a. Heavier water (R) (new, the user's round 3 on 27)
**Asked:** the salt water cups into their jug, the water cups into theirs. *Bench: four cups, each holding exactly 50 mL, two of salt water and
two of water; the density jar's scale; the reference table (water 1.00, salt water 1.07 g in each mL at this strength).*
**First:** they look alike and are equally full.
**Then:** 18's set A: the same room, so the weight tells what it is.
**Solved:** each cup on the scale: 50 g, 53.5 g, 50 g, 53.5 g. The heavier are salt water.
*Salt water is heavier for its size than water.*

The first of the "salt water or water" roads (27). **Run:** built (Flow's Stage 1470, `data/puzzles/heavier_water.json`, numbered
"19a"): four 250 mL cups of 50 mL each, two of 10 % salt water and two of water; on the top-loading scale they read 133.44 g and
129.82 g (each cup's glass 80 g), 3.6 g apart; the heavier two into the salt water jug, and both goals are met. The bench keeps
each cup's contents and weight from its details: only the scale tells.

### 20. The balloon on the empty flask (R) (the user's 14 and 15)
**Asked:** make a balloon grow, without boiling anything. *Bench: two flasks, each with a balloon on its neck. One flask is full to the neck
with water, the other is empty. A burner.*
**First:** the flask of water, on the burner. It warms to 90 °C, and the balloon hardly moves (it must not boil, which the goal forbids).
**Then:** the water swells too little to show. Is anything in the "empty" flask? Whatever is in the room is in the flask too.
**Solved:** the burner under the empty flask. Its balloon lifts: the air swells by a fifth, nearly 70 mL. Fire off, and it falls back.
*Air is a material too. Heated, a gas swells a great deal; a liquid hardly at all.*

**Run:** the air (`a22`: 68 mL at 90 °C, back to nothing at 20 °C). Only written: the water flask. The lab's balloon holds 3 L, so this one must
be small for the change to be seen.

**Round 3:** the balloon must look like one, not a sphere: its shapes simulated ahead for each volume and used as it fills; it bursts by heat
or by stretch, opens a hole, stops filling and lets its gas out; it is clear like any vessel's glass and thins as it stretches, absorbing
less (Torch's Stages 1429 and 1430, with Chem).

**Section summary:** a solid takes up room, and pushes water up by that much. What something is shows in its weight for its size. A thing floats
in what is heavier for its size. A gas swells with heat, and a liquid barely does.

## Heat makes room

### 21. Too little water (R)
**Asked:** dissolve all of the saltpetre. *Bench: 20 g of saltpetre, 30 mL of water, a burner. No more water.*
**First:** tip it in and stir. A rest of 11 g stays, and the cup goes cold (as in 3). Wait longer, stir harder: it stays.
**Then:** the cup is full, and the usual cure, more water, is not on the bench. What else can be done to a cup of water?
**Solved:** the burner under it. By about 45 °C the last grains are gone.
*Warm water has more room.*

**Run:** both.

### 22. One burner, a little water (R)
**Asked:** dissolve each solid in its own cup. *Bench: 9 g of table salt, 14 g of saltpetre; two cups of 20 mL of water, clamped to the bench
and marked "salt" and "saltpetre"; 10 mL of water more; a burner, standing under the salt cup (round 3: it starts the wrong way round).*
The cups are clamped, and the goal names each cup's solid, so 12's trick of sharing does not apply (`PUZZLES.md` §7, "fixed vessels").
**First:** each into its cup. Both keep a rest. The choice of cure looks free, so many will heat the salt and give the water to the saltpetre:
the hot salt keeps 1.6 g, the saltpetre 7 g.
**Then:** the water and the fire are each good for one cup. The salt did not care about the fire, so the fire is not for the salt.
**Solved:** the 10 mL of water into the salt (11 taught it), the burner under the saltpetre, to 60 °C. Both clear.
*Heat makes room for some solids, and hardly any for others.*

**Run:** both.

**Round 3** *(approved, q1481)*: start it the wrong way round. The burner already stands under the salt cup, and the saltpetre's cup is off it; the
cups are clamped, so the burner is what moves. The first step of the solution is to see that the fire is under the wrong cup. It keeps the
constraints: each cup's goal still names its solid, and sharing is still shut out.
Built (Flow's Stage 1471): the bench's setup sets the burner under the salt cup, unlit; the solution takes it off (`unheat`) and under the
saltpetre.

### 23. While it is warm (R) (before 28, the user's C)
**Asked:** the sand, clean, with no saltpetre on it. *Bench: 14 g of saltpetre and 2 g of sand mixed; 20 mL of water; a burner; a funnel with
paper; a flask.*
**First:** water and stir: about 4 g of saltpetre go and the cup cools to 12 °C; 9.6 g stay with the sand. Filter: 9.5 g of saltpetre
crystals lie on the paper among the sand.
**Then:** the water has no room for all of it, and there is no more water. 21 made room another way.
**Solved:** heat until the saltpetre is gone (by about 71 °C), and filter at once, while it is hot. The sand stays on the paper, clean: 2.0 g. The water in the flask
grows crystals as it cools; that does not matter here.
*What heat has dissolved stays dissolved only while it is hot. Filter before it cools.*

**Run:** both. Built and run (Flow's Stage 1334, 2026-12-25): 14 g of saltpetre and 2 g of sand in 20 g of water; cold, 9.6 g undissolved
and 9.5 g on the paper with the sand; heated to 71 °C, all dissolved, and filtered at once, 2.0 g of clean sand.

**Name** (round 3): it was "Filter it hot", which is the whole solution.

**Section summary:** warm water has more room for saltpetre, hardly any more for salt. What heat dissolved stays only while it is hot.

## Cold gives back, fire gives back

Puzzles 24 and 26 have the same bench and the same goal, with a different salt. The player should think of one when they meet the other (the
user's 18 and 20).

### 24. Cooling for a change (R) (the user's 18)
**Asked:** at least 5 g of saltpetre, solid. *Bench: saltpetre dissolved in 40 mL of water at room temperature, with a few grains left at the
bottom; a funnel with paper; the cold bath. No burner (the user's round 3: boiling the water off would get the saltpetre without the
lesson; this puzzle is about the cold).*
**First:** filter it. The few grains stay on the paper; the rest runs through, as dissolved things do.
**Then:** the water is full, and heat makes room (21). Take room away, and what has no room left has to come out.
**Solved:** stand the cup in the cold bath, and stir. Crystals grow from the grains until about 7 g lie there. Filter.
*What has no room left comes out. Cold takes room away.*

**Run:** only written for these amounts. Iteration 2 ran cooling a hot full cup by the room (`a21`). Held (Flow, 2026-12-25): in a
1000 mL ice bath the cup reaches 0.3 °C, but the grains grow only from 0.30 to 0.60 g in an hour, where about 7 g should come out;
it waits, with 25 and 28, on Chem's Stage 1294 (crystal growth and breeding). On 1294 (built, not landed): still, 1.8 g in an
hour; stirred, 6.3 g at 10 minutes and 7.25 g at 20: hence "and stir".

### 25. Where a crystal starts (R) (the user's 19)
**Asked:** at least 2 g of saltpetre, solid. *Bench: 8 g of saltpetre dissolved in 40 mL of water at room temperature, no grain left; the
cold bath; a funnel; a dish with a pinch of table salt, a dish with a pinch of saltpetre (a pinch, not one grain: see the run).*
**First:** the cold bath, as in 24. Nothing comes. The water is cold, and still clear: it holds more than it should.
**Then:** what was different in 24? The grains at the bottom. And on the bench are two dishes with a pinch each.
**Solved:** the salt's pinch, and stir: nothing. The saltpetre's pinch, and stir: crystals run out from it, and grams of them lie in the cup.
Take the cup out of the bath, and filter.
*A crystal starts far sooner on one of its own kind.*

**Goals review (Stage 1634, measured):** the other road is real physics: left alone, the cold cup stays clear (0.0006 g in an hour), but stirred with no seed it is clear at 15 min, 0.006 g at 20, 2.2 g at 25 and 2.5 g at 30 min (and the room's stirred cup does nothing); the salt's pinch stirred 30 min gives 2.37 g too: it is no seed. So stirring with no seed also solves it, after the 10 min of cooling and some 25 min of stirring; the seed does it within five to ten minutes of stirring (the window below: 1.71 g at 150 s, 2.47 g at 10 min). The Inbox's rule for puzzle 7 (a long wait is physics, no spoils rule, no named clock) is followed: the explanation says it true, and `test_puzzle_goals_1634.cpp` holds the numbers.

**Run:** Flow, 2026-12-24 (puzzle system 1): unseeded, the cold full water stays clear (0.00003 g in 40 min in ice), and the salt's grain
starts nothing: the riddle holds. But the saltpetre's seed grows far too slowly at 0 °C: one grain 2 mg in 20 min, a pinch (0.1 g in 1000
grains) 0.18 g in 20 min, against the grams a real seeded cup gives in minutes. Asked of Chem: whether crystal growth near 0 °C is too slow.
Chem's answer: two faults, both to be fixed in its Stage 1294 (no date): saltpetre borrows copper sulfate's growth rate (8.6 times slower from
25 to 0 °C, where saltpetre's own is 2.4 to 3.1 times), and the shared law breeds no new crystals in a stirred cup, the only source of a fast
crop. So 25 and 28 stir after the seed, and give no minutes (a still cup that crashes would be a further law, with a source). They wait on
1294. The cup comes out of the bath before it is poured.

On Chem's Stage 1294 (built, not landed; Flow, 2026-12-25): still and cold, the cup stays clear (0.05 g in an hour); the saltpetre's pinch
and a stir, about 7 g in 10 to 15 minutes. But stirred with no seed it crashes (2.6 g at 5 minutes, 6 g at 10), so the salt's pinch
and a stir gives 6 g, and the riddle falls. Chem judges the crash physical (a brine full near 20 °C stands some 20 K past saturation at 0 °C, and stirred saltpetre
usually goes within several kelvin): the model stays. So the riddle is kept by less excess
rather than by keeping the player's hands off: a bath or a fill that leaves the cup over-full enough to grow on a seed, not enough to
crash when stirred (Flow to find it); only failing that, the pinches dropped in still, and the stir second.

The window (Flow, 2026-12-25, on 1294's model; 40 g of water, ten minutes in the ice bath, then a pinch and twenty minutes' stirring):
with 8 g, the salt's pinch gives nothing (0.0001 g at 20 minutes) and the saltpetre's pinch 1.71 g at 150 s, 2.47 at 10 minutes, 2.75 at
20; with 9 g and more, the salt's pinch crashes within 5 to 12 minutes. So the bench holds 8 g and the goal is at least 2 g: the seeded cup
passes it within five minutes, the salt's not within twenty minutes of stirring (past thirty, 2.37 g). Chosen over the full cup in a 10 °C water bath (as good, 2.8 g) for the same bath as 24.
The edge, between 8 and 9 g, comes from the first-speck law, still the shared stand-in (Chem's open item): when Chem measures
saltpetre's own, the puzzle's test tells whether it moved. A source Chem found (ACS Omega 2022, PMC9631718) has unseeded saltpetre
crystallise on its own above a supersaturation of about 1.32 within some 12 minutes; the 8 g cup stands near 1.5 at 0 °C, so a real one
would not stay clear long even still. The riddle as built is the game's present behaviour. When saltpetre gets its own first-speck law,
the fill comes down to below that line (about 6.5 g in 40 g of water at 0 °C), and the goal with it to what the seed then gives.

### 26. Heating for a change (R) (the user's 20)
**Asked:** at least 5 g of table salt, solid. *Bench: table salt dissolved in 40 mL of water at room temperature, with a few grains left at the
bottom; a funnel with paper; the cold bath; a burner.*
**First:** the cold bath, as in 24. Nothing comes: salt hardly cares about heat or cold (22). The burner: the last grains go, the wrong way.
**Then:** the salt cannot be made to leave the water. Can the water be made to leave the salt? In 15, water left the cup.
**Solved:** the burner on, and do *not* stop when it boils. The water goes off as steam and the salt grows in the cup, 9 g of it by the time 10
mL are left. Filter it hot, or boil it dry.
*What boils away leaves behind what does not. Sometimes heat gives back, sometimes cold.*

**Run:** both. Built and run (Flow's Stage 1334, 2026-12-25): half an hour in the ice bath (0.4 °C) leaves 0.31 g of salt solid, the
grains it started with; boiled down to 10 g of water, 9.06 g of salt.

### 27. A little tells all (R)
**Asked:** the three cups of salt water into the jug marked "salt water", the three of water into the jug marked "water". *Bench: six clear
cups, filled to different heights, each wearing the tag "salt water?"; a pipette; a dish; a burner. This bench keeps the cups' weights:
weighing is another puzzle's road (19a), and this one is about a sample.* A cup that is boiled away cannot go into its jug.
**First:** boil a cup: a white crust. Salt water, but the cup is gone, and the goal needs it.
**Then:** the crust came from the water in the cup, all of it alike. A few drops are as much salt water as the whole cup.
**Solved:** a few drops of each cup on the dish with the pipette, boiled dry one at a time: a crust, or nothing. Then each cup into its jug.
The tags turn over: three ticks, three crosses.
**A second way** (kept, the inbox's decision 2026-12-25): the pipette's 0.2 mL of each cup weighed in the dish, the salt
cups a few mg heavier for the same drops. Both ways are held by the solvability check (Stage 1439, PZ1).
*A little of a cup tells about all of it.*

**Salt water or water, again and again** (the user's round 3): the same question comes back, each time by a new road, so that the road is
the lesson: by weight with equal volumes (19a), by sampling and boiling (27), by a pinch of salt into a sample of a full salt water (27a).
Some puzzles make a measurement easy, others keep it behind an instrument; the bench helps, and never answers.

**Run:** both. Built and run (Flow's Stage 1334, 2026-12-25; 1 M salt water): 2 mL of each, boiled dry in a 50 mL dish, leaves 0.117 g
of crust from each salt cup and nothing from the water. A whole cup boiled leaves 1.14 g, and that cup is lost. The tags: Stage 1416. Only
written: the weights kept (a rule of the bench's own, Stage 1402).
With the pipette (a few drops) in their place (Flow's Stage 1451): 0.2 mL of each boiled dry leaves 11.5 mg of crust from a
salt cup and none from water; the six cups gave 1.19 mL in all, not 12.

### 27a. Full or not (T) (new, the user's round 3)
**Asked:** the cups of full salt water into one jug, the cups of water into the other. *Bench: four clear cups, of different heights as in 27; a pipette; a
jar of table salt; test tubes. Weights kept (as in 27).*
**First:** boil a sample, as in 27: a crust from two of them. But the cups of water here are not plain: they are thin salt water, and they
crust too.
**Then:** 11: a full liquid takes no more of its own kind. A sample of each, and a pinch of salt into it.
**Solved:** a few drops of each with the pipette into a tube, a pinch of salt in each, stirred: in two it vanishes, in two it lies there. The
full ones are those it lies in.
*Uses 11 and 27. A full liquid says so by refusing more.*

**Run:** Stage 1609 (`docs/TDD_1609_FULL_OR_NOT.md`): the pinch lies in the full cups and is gone in the thin ones.

**Labels** (Stage 1416, q1464): each of the six cups wears a mystery tag, "salt water?", the same on each; solved, the three salt
cups' tags tick, the others' cross with what they held.

### 28. Two ways back (T)
**Asked:** 22 g of saltpetre and 10 g of table salt in one powder. Hand in 8 g or more of saltpetre and 5 g or more of salt, each pure. *Bench:
40 mL of water, a burner, the cold bath, a grain of saltpetre, two funnels, two flasks.*
**First:** dissolve it and boil it dry. Both come back, mixed.
**Solved:**
1. Heat until all of it is dissolved (65 °C). Cool, put in the grain and stir. Filter: 9.5 g of saltpetre, no salt in it.
2. Boil the water that came through until only about 7 mL are left. Hot water still has room for all of the saltpetre, but not for the salt:
   the salt falls out while the cup boils.
3. Filter it hot (23): 6.9 g of salt, no saltpetre in it.

*Uses 21 to 26: the saltpetre leaves in the cold, the salt in the heat.*

**Run:** both, as iteration 2 ran them. The seeded crop waits on Chem's Stage 1294, as 25 does; the grain is stirred in. On Chem's Stage 1294 (built, not landed; Flow, 2026-12-25): the grain stirred in after cooling from 65 °C,
12.6 g in 150 s and 14.5 g in 15 minutes, with no salt in it. Flow's Stage 1353 (2026-12-25, on 1294): dissolved at 67 °C,
cooled in ice, seeded and stirred 15 minutes, 14.5 g of saltpetre with no salt. Boiled to 10 g of water only 4.0 g of salt came out (the
flask boils at 128 °C with 7.5 g of saltpetre still in it, and that keeps more salt dissolved); boiled to 7 g (120 °C), 7.35 g of salt and
no saltpetre, filtered hot 7.39 g: hence "about 7 mL"

**Section summary:** a full liquid gives back what it has no room for. Cold takes room from saltpetre; boiling takes the water from salt. A
crystal starts far sooner on a first crystal of its own kind. A few drops tell about a whole cup.

## Cold from salt

### 29. Ice that melts to freeze (R)
**Asked:** freeze the water in the tube. *Bench: a tube of 10 mL of water, a bowl of crushed ice with a little meltwater, a jar of table salt.*
**First:** stand the tube in the ice. It cools to 1.6 °C, and stays there.
**Then:** ice holds 0 °C (16), and water freezes at 0 °C, so nothing pulls the last heat out. The cold bath's label said "ice and salt".
**Solved:** salt into the ice, stirred. The ice melts down, the cold icon falls fast, and the bowl goes far below zero, to −23 °C. The tube
freezes.
*Salt water freezes colder than water. Salt melts ice, and the melting takes heat from everything round it.*

**Run:** both (`a22`).

**Round 3:** the cold is a HUD icon above the bowl, falling, never a blue glow over the bowl itself.

### 30. Cold from what dissolves (I) (the user's 22)
**Asked:** cool this water below 12 °C. *Bench: 30 mL of water at 20 °C, 10 g of table salt, 10 g of saltpetre. No ice.*
**First:** salt made the ice cold in 29, so salt goes in. It dissolves, and the water only reaches 18 °C.
**Then:** in 29 the cold came from the ice melting, and there is no ice. But a cup has gone cold before with no ice near it: the saltpetre's,
in 3 and in 21, with its falling cold icon.
**Solved:** saltpetre in. In two minutes the water is at 9.6 °C.
*Some solids take heat from the water as they dissolve.*

**Run:** both (`a24`).

**Round 3:** marked an introduction: it brings back the salt and the saltpetre dissolving, and turns the eye to something new, the cold.

### 31. Salt from the beach (S)
**Asked:** at least 3 g of clean white salt. *Bench: a bucket of beach water (oil from a spill on top, sand at the bottom, salt in it), a funnel,
a flask, a burner, cups.*
**Solved:** pour the oil off (1). Wait and pour the water off the sand (6), filtering the last of it (7). Boil it dry (26): white salt.
*Uses 1, 6, 7 and 26. On day one this bucket was a mess; now it is four steps.*

**Run:** only written.

**Section summary:** some things take heat as they dissolve or melt. Salt on ice goes far below 0 °C.

---

# Part two: acids and bases

The theme stays mixing and separating. What is new is that an acid or a base does not just take a solid in: it changes it, and is itself
used up. The questions become: what is left over, what has it become, and how is it had back?

pH is new here. The acid has shown "pH 1" since puzzle 1. From 32 the number moves, and its meaning is in the section summary.

## A base undoes acid

### 32. Acid for the chalk (I)
**Asked:** all of the chalk, with no salt left in it. *Bench: 3 g of table salt and 1 g of chalk as one pile, 30 mL of hydrochloric acid, a
small bottle of 5 mL of caustic soda, an empty cup.*
**First:** the way of 6, but the only big liquid is acid. It takes the salt, and eats every grain of the chalk with it.
**Then:** the acid is the trouble. The small bottle is a liquid too, but far too little for 3 g of salt. What does it do to the acid?
**Solved:** the caustic soda into the acid. The cup's heat icon rises, 31 °C, and its pH climbs from 1 to 7. A crumb of chalk dropped in lies
unharmed: it is only salt water now. Onto the pile, stir, wait, pour off as in 6: 1.00 g of chalk.
*A base undoes an acid. Where they meet, they grow warm.*

**Run:** both (`a22`).

### 33. Two piles, one acid (R) (the user's 24)
**Asked:** at least 0.9 g of chalk with no salt in it. *Bench: two piles, each 3 g of table salt and 1 g of chalk; 30 mL of hydrochloric
acid, the only liquid; two empty cups. No base.*
**First:** as in 32, without the base: acid on a pile. All of its chalk is eaten. There is one pile left.
**Then:** in 32 the base made the acid harmless. There is no base. But the acid stopped being acid when it had used itself up on the chalk.
What if it is allowed to?
**Solved:** all of the acid onto the first pile. It fizzes, slows and stops: the acid is spent on the chalk, and its pH reads 6. Some chalk
is still left. Wait, and pour the liquid off onto the second pile: it is salt water now. Stir, wait, pour off: 1.00 g of chalk from the second
pile, clean.
*Acid is used up by what it eats. Spend it on purpose, and it is harmless.*

**Run:** only written as a whole. Its parts were run: 3 g of chalk in 20 mL of acid leaves 2.0 g at pH 6.1, and a crumb in that liquid lies
whole (`a22`). Built and run (Flow's Stage 1335, 2026-12-25; 30 mL of 0.6 M acid, 18 mmol): poured straight on
the second pile, 0.10 g of its chalk is left. Spent on the first pile, the acid ends at pH 6.06 with 0.10 g of chalk left there; poured
off onto the second pile, stirred and poured off: 1.00 g of chalk, no salt.

### 34. Count the acid (R) (the user's 25)
**Asked:** dissolve both piles. *Bench: 1 g of chalk under 30 mL of water; 1 g of chalk under 170 mL of water; one cup of 3 mL of acid and one
of 17 mL of the same acid. 20 mL is just enough for both piles.*
**First:** the small acid into the small cup, the big acid into the big cup. They seem to match. The big cup's chalk goes; the small cup keeps
most of its gram.
**Then:** the water did nothing for chalk in 4. The piles are the same, so each needs the same share of *acid*, whatever water it lies in.
**Solved:** 7 mL from the big acid cup into the small acid cup, so each holds 10 mL. Then one acid cup into each chalk cup. Both piles go.
*Count the acid, not the water it is in.*

**Run:** iteration 2's form (`a22`: 0.67 g left when shared by the water; halves leave nothing). Built and run (Flow's Stage 1324,
2026-12-25): 2.2 M acid, the cups 3 and 17 mL (a tenth over what both piles need); matched to the water, the small pile keeps 0.67 g; 10 mL
into each, both piles gone.

**Round 3:** the two chalk cups and the two acid cups are clamped. The water cannot be shared out evenly first, which would teach the wrong
thing: the acid is what must be shared, not the water.
Built (Flow's Stage 1471): the four cups clamped; 7 mL from the big acid cup into the small one, then each into its pile, still solves it.

### 35. Fill the balloon, keep it full (R) (the user's 26)
**Asked:** a balloon that is still full when everything is back at room temperature. *Bench: a flask, a balloon, acid, chalk, a burner.*
**First:** hot air, as in 20. The balloon swells, and when the flask cools, it hangs empty.
**Then:** hot air shrinks again. They need a gas that is a gas at room temperature. Every time acid ate chalk, it fizzed. The sign said CO₂.
Where did it go?
**Solved:** acid in the flask, chalk in, balloon on at once. It swells, stays cool, and stays up. On the engine the balloon must be on
*before* the chalk goes in: the gas is made in the very step the chalk goes in, so a balloon put on after it gets none.
*The fizz is a new substance, a gas: carbon dioxide. Some of what acid eats leaves as gas.*

**Run:** with baking soda in chalk's place (iteration 2's 26). Built and run (Flow's Stage 1327, 2026-12-25), with chalk: hot air holds
68 mL at 90 °C and 0.1 mL once cool; chalk in first and then the balloon, 0 mL; balloon on, then the chalk, 235 mL at 20 °C, and it stays.

### 36. Lighter, with nothing poured away (R) (the user's 41, its opposite)
**Asked:** make what is on the scales 2 g lighter. Nothing may be poured off the scales or spilled. *Bench, on the scales: a cup of 50 mL of
acid, a dish of 6 g of chalk, an empty cup.*
**First:** pour from cup to cup. The weight does not change: nothing has left.
**Then:** what could leave without being poured? In 35 the fizz filled a balloon. It was a substance; it had to weigh something.
**Solved:** chalk into the acid. While it fizzes, the weight falls, gram by gram, and stops 2.2 g lighter.
*A gas has weight. What leaves as gas takes it with it.*

**Run:** only written. The weight of a vessel's contents is read from what it holds; `contents_g` read 0 in R11, so the screen's weight is
needed (`PUZZLES.md` §7). Built and run (Flow's Stage 1336, 2026-12-25; 50 g of 2 M acid, 6 g of chalk): poured cup to cup and back,
the balance reads 133.55 g and 133.55 g; the chalk into the acid, 2.24 g lighter, 1.0 g of chalk left. The goal counts the cup's air
(about 0.3 g).

**Section summary:** a base undoes an acid, and they grow warm. pH says how sour: 7 is neither, below it acid, above it base. An acid is used
up by what it eats. Count the acid, not its water. The fizz is a gas, and a gas has weight.

## A little of a cup tells about all of it

### 37. Acid or water? (I)
**Asked:** the three cups of acid into the jug marked "acid", the three of water into the jug marked "water". *Bench: six clear cups at
different heights, crumbs of chalk, six test tubes.* A cup with anything added to it cannot go into its jug.
**First:** a crumb into a cup. It fizzes: acid. But that cup now holds chalk.
**Then:** a few drops told about a whole cup in 27. The crumb only needs a little acid to fizz.
**Solved:** a little of each cup in its own test tube, a crumb in each. Three fizz. Each cup into its jug.
*Chalk finds acid. Test a little, keep the rest.*

**Run:** both: a crumb in acid and in water (iteration 2's 4 and 27).
With the pipette (a few drops) (Flow's Stage 1451): 0.2 mL of each on a 5 mg crumb in its tube eats it all in the acid
(1 M) and leaves it whole in water.

**Round 3:** a pipette for the samples, a few drops each, nothing spilled (as in 27). The meter reads here (P16): the lesson is the
sample, and the meter is one honest way to test it.

**Built (Puzzle's Stage 1483):** each of the six cups wears a mystery tag, "acid?", the same on each; solved, the three acid cups' tags
tick, the others' cross with what they held.

### 38. Acid, water or base (R) (the user's 27)
**Asked:** two cups of acid, two of water and two of caustic soda, each pair into its jug. *Bench: six clear cups at different heights,
crumbs of chalk, a jar of acid, twelve test tubes.*
**First:** chalk in a tube of each, as in 37. Two fizz: the acids. Four lie still. Water and base look the same to chalk.
**Then:** chalk can only find acid. The base does not eat chalk, it undoes acid (32). Give each of the four some acid from the jar, and see
whose acid lives.
**Solved:** a second tube of each of the four: 2 mL of the cup, 2 mL of acid from the jar, a crumb. Where it fizzes, the acid lived: water.
Where it lies still: base. Each cup into its jug.
*Chalk finds acid, and with acid added it finds base: you can find a thing by what it stops.*

**Run:** both, a tube of each (`a22`: in the base tube the crumb stays at pH 9.7; in the water tube it is eaten).

### 39. Heat when they meet (R)
**Asked:** dissolve all of the saltpetre. *Bench: 20 g of water with 0.25 mol of hydrochloric acid in it, 28 g of saltpetre, water,
23 g of water with 0.25 mol of caustic soda in it. No burner.*
**First:** saltpetre into the acid: 21.0 g will not go. Water, because it makes room (11). It does, but the cup falls to 10 °C and 13.3 g
still lie there.
**Then:** besides water, heat makes room (21), and there is no fire. But in 32 the cup grew warm when the base met the acid.
**Solved:** pour in the caustic soda. The cup turns hot, 48 °C, and the last grain goes.
*When acid and base undo each other, the heat they give is a tool.*

Not the soda's water: the same 23 g of water with no soda in it leaves 11.1 g lying, so it is the heat that does it. With 18 g of
saltpetre all the bench's water would take it even cold, and the heat would teach nothing; hence 28 g (Flow's Stage 1301).

**Run:** both (Flow's Stage 1301, 2026-12-25).

### 40. Salt from two that bite (R)
**Asked:** dry table salt in the dish. There is none on the bench. *Bench: 40 mL of hydrochloric acid, 40 mL of caustic soda of the same
strength, a burner, chalk, an empty dish.*
**First:** getting a salt back means boiling (26). Boil the acid down: a biting syrup, never dry. Boil the base down: about 2 g of syrup
that never dries.
**Then:** neither has salt in it. But when acid and base undo each other, they do not vanish. What did they *become*?
**Solved:** pour both into the dish, all of both (or one into the other, then into the dish). pH 7, and a crumb of chalk lies in it
unharmed. Boil it dry: 2.32 g of white salt.
*Acid and base together make a salt and water: HCl + NaOH → NaCl + H₂O.*

The reaction sign shows its coloured atoms here for the first time: the Na comes from the base and the Cl from the acid. That prepares 58.
The goal sits on the dish, so either order of pouring meets it (Flow's Stage 1301).

**Run:** both (Flow's Stage 1301, 2026-12-25: each boiled alone stays about 2 g of syrup).

**Round 3:** table salt's formula, NaCl, is on its label with its subscripts, and a hover over it shows its details: the first hint. Its
compendium page and the reactions met so far are the further hints.

### 41. Name five clear cups (T)
**Asked:** acid, caustic soda, salt water, saltpetre water and water, all clear and at different heights. Write each one's name on its second
label. *Bench: the five cups, ten test tubes, crumbs of chalk, a dish, a burner, the cold bath. No dye.* (Round 3: the fifth cup.)
**First:** a crumb in a little of each. It fizzes in one: the acid. The other three are all "not acid".
**Solved:**
1. The acid is found.
2. A little of the *acid just found* into a tube of each of the other three, and a crumb. Where it fizzes: salt water or water. Where it lies
   still: caustic soda.
3. Three left. A few drops of each on the dish, boiled dry. Nothing: water. A crust from two.
4. The two that crusted: a little of each, boiled down until nearly full, into the cold bath. Crystals come back from one: saltpetre (24). The
   other: salt water.

*Uses 24, 27, 37 and 38. A cup they have named becomes a tool.*

**Constraints** (the user's D). There are only enough tubes and enough of each cup for this road and one mistake. Each cup's height is
different, so it cannot be told by how full it is. The salt water is thin enough that its weight for its size does not give it away
(19's road).

**Run:** only written as a whole. Its parts were run in 27, 37 and 38. Built and run (Flow's Stage 1335, 2026-12-25; 1 M acid 25 g, 1 M caustic soda 35 g, 0.5 M salt
water 30 g, water 20 g; eight tubes, three spare): 3 mL of each with a 20 mg crumb of chalk, only the acid fizzes; 3 mL of each other
cup with 2 mL of the acid and a crumb, the soda lies still and the other two fizz; 2 mL of the salt water boiled dry leaves a crust.

**Round 3** *(approved, q1481)*: the user asks whether 41 is too close to 38, and whether a fifth cup, saltpetre water, would drive it home. The
recommendation: yes, a fifth cup, because it brings a new step and not only a fifth answer. Boiled dry, salt water and saltpetre water both
leave a crust, so the dish cannot part them. Part one can: a little of each, boiled down until it is nearly full and cooled in the cold
bath, gives crystals back only from the saltpetre (24: cold takes room away; salt hardly cares, 22). So the test uses chalk, the acid just
found, the dish and the cold, four doors, in an order the player has to think out.
Built and run (Flow's Stage 1528): the sample is boiled in a 50 mL beaker, not a tube, to 1.5 g of water, left ten minutes to cool (a hot
beaker cracks in the ice), then stirred in the bath twenty minutes: 0.285 g of saltpetre, none from the salt, none from either with no boiling.
Six tubes (the same five serve the first two steps), two pans, a 2000 mL bath.

### 42. Clean up the spill (S)
**Asked:** the sand clean and dry, and the spilled acid made into salt you can hand in. *Bench: 20 g of sand that acid was spilled on, a jar of
chalk, a water tap, a funnel, a flask, a burner.*
**Solved:** rinse the sand on the paper, little and often (9). Chalk into the rinsings, too much, until it stops fizzing (33). Filter off the
spare chalk. Boil dry (26): white calcium chloride, the acid's salt.
*Uses 9, 26 and 33. A spill used to be a disaster; now it is a salt.*

**Run:** only written. Calcium chloride boiled down does not yet dry to a true white salt on the engine (Chem's Stage 1200 waits for a
source); until then this show-off ends at a dry, not a white, salt.

**Section summary:** a little of a cup tells about all of it. Chalk finds acid; acid and chalk together find base. Acid and base make a salt
and water. Their heat can be used.

## pH and the dye

### 43. Blue, yellow, blue (I)
**Asked:** make this cup blue, then yellow, then blue again. *Bench: a cup of water with a few drops of the first dye; a dropper of acid; a
dropper of caustic soda. The dye's label: yellow below pH 6, green between, blue above 7.6.*
**First:** the cup is yellow already: pH 5.5, the air's carbon dioxide in the water. Which one makes blue? The label says above 7.6.
**Solved:** base: blue, and the pH reads 12.8. Acid: yellow, and pH 1.4. Base again: blue. The colour follows the number, as often as they
like.
*A dye shows the pH by its colour, so a dye can tell what a cup is without a pH number.*

A goal is a state, not a history: the bench's goal is "blue again, with acid in it", so acid first and then base meets it too. The hints
teach base, acid, base (Flow's Stage 1305).

**Run:** the solution, by which form the dye takes (iteration 2's 30); built and run as above (Flow's Stage 1305, 2026-12-25).

### 44. Two questions, one answer (R) (the user's 31)
**Asked:** two cups of acid, two of water, two of caustic soda, each pair into its jug. *Bench: six clear cups at different heights; the
first dye; a second dye whose label gives its colours but not where they change; twelve test tubes.*
**First:** the first dye in a tube of each. Two go blue: the bases. Four go yellow, exactly alike.
**Then:** the first dye did not say "acid". It said "not base". It changes at *one* point, and acid and water lie on the same side of it. The
second dye: in a tube of each, two go red and four go yellow. Its label does not say where it changes. But two cups are already known to be
base, and they are yellow. If the second dye split bases from the rest, the red would be the bases. It cannot be, so it must split acids from
the rest.
**Solved:** the red ones are acid, the blue ones base, the rest water. Each into its jug.
*A dye answers one question. Two dyes, each with a different question, box the answer in.*

**Run:** both dyes, by which form each takes (iteration 2's 31). Only written: the colours as seen.

As built (Flow's Stage 1305, 2026-12-25): the first dye as written, the four alike (0 and 0.9 % blue). The engine has no methyl orange, so
the second dye is methyl red (red below pH 4.4, yellow above 6.2): water, at pH 5.3, reads orange-yellow (23 % red) against the acid's full
red. It still splits acid from the rest, but it also tells water from base by a shade, which weakens "two dyes box it in". The puzzle as
designed wants a dye that turns between pH 3 and 4.5, as methyl orange does (Chem's Stage 1307; its acid cups at pH 2.5 or below, where it is over 85 % red).
Built with methyl orange (Flow's Stage 1431, 2026-12-25; `docs/TDD_1431_TWO_DYES_ORANGE.md`), 2 µmol as its sodium salt, each tube
2 mL of its cup and 0.5 mL of a dye, its colour as the screen shows it, two told apart above the eye metric's 8:

| Tube | pH | The first dye | Methyl orange |
|---|---|---|---|
| acid | 0.2 | yellow (L*a*b* 76.5 17.6 79.8) | red (63.0 62.8 12.0) |
| water | 5.4 to 5.6 | yellow (78.0 14.4 80.7) | yellow (83.9 5.8 73.7) |
| caustic soda | 13.9 | blue (13.1 47.5 −64.5) | yellow (84.1 5.2 74.3) |

In the first dye acid and water are 2.2 apart (alike), in methyl orange water and caustic soda 0.4 (alike); every other pair
is 34 to 128 apart. Neither dye alone sorts the six; both together do.

**Round 3** *(approved, q1481)*: "Wouldn't water be greenish?" No (Chem, on the engine): water open to the air is pH 5.6, where only 1 % of the first
dye is blue, so water and acid are the same yellow, and bases blue. The first dye shows two colours, not three. The weak spot is the second
dye: methyl red, built for now, is orange in water, between the acid's red and the base's yellow, so it can tell all three apart alone.
Methyl orange (Chem's Stage 1307, on a train) is red in acid and yellow in water and base alike; with it neither dye is enough alone, and
both together are. Flow builds 44 with methyl orange once 1307 lands.

### 45. One dye, and a little base (R) (the user's idea in 31)
**Asked:** two cups of acid and two of water into their jugs. *Bench: four clear cups; the first dye (it cannot tell acid from water: 44); a
small dropper bottle of caustic soda; eight test tubes.*
**First:** the dye in each. Yellow, all four.
**Then:** the dye only sees bases. In 38 they found base by adding acid. Here it is the other way: add a little base, and see whose base
lives.
**Solved:** one drop of caustic soda into a dyed tube of each. The water tubes turn blue: the drop had nothing to undo. The acid tubes stay
yellow: the drop was used up.
*What a test cannot see, you can make it see.*

**Run:** only written. One drop must be enough to turn water blue and far too little for the acid; the amounts are to be set on the engine. Built and run (Flow's Stage 1335, 2026-12-25; 0.01 M acid, the first dye 0.5 mL in each 3 mL tube):
the dye alone, water 0.5 % blue and acid 0.0003 %, all four yellow; a 0.05 mL drop of 0.1 M soda (5 µmol) turns water 99.98 % blue at
pH 11.2, and the acid stays yellow at pH 2.2. One drop is enough.

**Round 3** *(approved, q1481)*: it works as designed (Chem): in the first dye the water is yellow like the acid (pH 5.6, 1 % blue), so the drop of
base is truly needed. No pH meter here (P16): the dye is the lesson.

**Built (Puzzle's Stage 1483):** each of the four cups wears a mystery tag, "acid?", the same on each; solved, the two acid cups' tags tick,
the others' cross with what they held.

### 46. Ten times thinner (I) (the user's 34: dilution)
**Asked:** a cup of acid of pH 2. *Bench: 50 mL of acid at pH 1; a jug of water; a measuring glass; cups of 100 mL.*
**First:** water into the acid, and watch the pH. Half acid, half water: pH 1.3. More water would not fit.
**Then:** each pH step is ten times. Ten times thinner means one part acid in ten.
**Solved:** 10 mL of the acid into the measuring glass, water up to 100 mL: pH 2.
*pH counts by tens: one step thinner is ten times the water.*

**Run:** only written.

### 47. A thousand times thinner (R)
**Asked:** a cup of acid of pH 4. *Bench: acid at pH 1; a jug of water; a measuring glass; cups of 100 mL. The smallest pour the hand can make
is 1 mL.*
**First:** 1 mL of acid in 999 mL of water. No cup holds that.
**Then:** three steps of pH is a thousand times. 46 was ten times in one cup. A cup can hold a hundred times: 1 mL in 100 mL.
**Solved:** 1 mL of acid into 100 mL of water: pH 3 (100 times thinner gives pH 3). 10 mL of that into 100 mL: pH 4.
*Thin it in steps: each step multiplies.*

**Run:** only written.

### 48. Green (R) (the user's 32, made deliberate)
**Asked:** make this yellow cup green. *Bench: 50 mL of a thin acid (pH 4) with the first dye in it; a bottle of strong caustic soda; a jug
of water; a measuring glass; cups of 100 mL.*
**First:** caustic soda, a little at a time. Yellow, yellow, blue. The smallest pour the hand can make is already far too much.
**Then:** the drop is too strong, not too big. Make each drop weaker. 47 made something a thousand times thinner in steps.
**Solved:** thin the caustic soda a hundred times. Pour that in the smallest pours: yellow, yellow-green, green. Stop. There is room for
three or four of them.
*When the step is too coarse, thin what you pour.*

**Why the old 32 worked, and why it is gone** (the user's question). In iteration 2, chalk added to the acid until it stopped left the water at
pH 6.1. That lies inside this dye's green band, 6.0 to 7.6. It is real chemistry, but it is a coincidence of this acid and this dye: a player
could not have reasoned it out. This puzzle replaces it with a road the player can reason through.

A thinner acid alone does not turn green on the engine: the lab's water holds the air's carbon dioxide (pH 5.3), so thinning the acid ends
near 5.3 to 6, yellow.

**Run:** both. Built and run (Flow's Stage 1335, 2026-12-25): the strong soda's smallest pour (0.05 mL of 1 M) takes the cup to pH 11.0,
blue. The goal is the green's middle, pH 6.8 to 7.4 (decided with Flow, 2026-12-25; Flow's Stage 1336). Soda thinned a hundred times, in 0.05 mL pours (Stage 1569: a pour is never under one drop, 0.078 mL, so drops: pH 5.16 after 6 drops, 6.19 after 7, 6.89 after 9, 7.08 after 10, 7.36 after 12, 7.59 after 14: drops 9 to 12 are the green, four drops of room), as first built: pH 5.6
at 0.50 mL, 6.73 at 0.65, 6.89 at 0.70, 7.13 at 0.80, 7.41 at 0.95, 7.65 at 1.10: about 0.28 mL of room. Thinned ten thousand times it
never gets there: the air's carbon dioxide in the lab's water holds soda that thin near pH 7 (6.8 after 120 mL, 6.95 by 195 mL), as real
water does.

The dye in this cup (Chem, 2026-12-25; its turning point pH 7.48, measured for nearly salt-free water, Shimada and Hasegawa 2017; the
textbook 7.1 to 7.3 is for 0.1 M salt): about 3 % blue at pH 6.0, 17 % at 6.8, 25 % at 7.0, 45 % at 7.4, 57 % at 7.6. The goal's
6.8 to 7.4 is the yellow-green to green the eye calls green. The cup slowly takes up the air's carbon dioxide and drifts down (6.58 to
6.48 in ten minutes), so it is handed in soon after the last pour.

**Round 3** *(approved, q1481)*: green needs a narrow point, and it is reached by the road written here (Chem, by hand: about 7 to 13 µmol of base in
all once the cup has settled with the air, 7 to 13 µL of the strong soda undiluted, which no hand can pour; thinned a hundred times it is
0.7 to 1.3 mL, three or four pours). The jug that thins the soda is what makes it possible.

### 49. White salt, with no colour in it (R)
**Asked:** dry table salt, white and pure. *Bench: a cup of hydrochloric acid and a bottle of caustic soda, both secret, so their pH is hidden;
the first dye; a measuring glass; cups; a burner.*
**First:** dye in, base until it just turns, boil dry. The right amount, and a dirty yellow-blue salt.
**Then:** the dye was only needed to learn a *number*. Once the number is known, the dye is not needed.
**Solved:** measure out a glass of acid, dye it, and count the base that turns it green. Throw it away. A fresh glass of the same acid, no dye,
and the counted base. Boil dry: white, 98 % pure. One millilitre off, and it is 88 % and stays damp.
*Measure once with a witness, then do it again without one.*

**Constraints** (the user's 33). There is enough acid for three glasses and enough base for two counts, so trial and error runs out. Mixed
into a secret vessel, a liquid stays secret, so the pH cannot be read in place of the dye.

**Run:** both. Only written: what chalk would leave in the salt.

*For the builder:* a real lab can boil off too much of this acid, so the count is not needed there. Once the engine does that too
(T-PUZ-2), this puzzle needs an acid that does not boil off, such as sulfuric.

**Section summary:** a dye shows pH by colour, and each dye changes at its own point. pH counts by tens. Thin in steps. When a pour is too
coarse, thin what you pour.

## Strong acids and weak ones

### 50. Which acids eat rust? (R) (the user's 35, first part)
**Asked:** two cups of strong acid and two of vinegar, each pair into its jug. *Bench: four secret cups of the same pH-free look, crumbs of
chalk, pinches of rust, eight test tubes.*
**First:** chalk, as in 37. All four fizz: all are acid.
**Then:** chalk cannot tell acid from acid. There is one more thing on the bench to ask.
**Solved:** rust in a tube of each. In two it dissolves to a yellow water; in two it lies red. The yellow ones are the strong acid.
*Acids differ in how hard they bite. Rust tells a strong acid from a weak one.*

**Run:** both: rust in strong acid and in vinegar (iteration 2's 34).

### 51. Rust, whole and clean (T) (the user's 34, now a test)
**Asked:** the rust, with no chalk in it. *Bench: 0.5 g of rust and 1 g of chalk as one powder; strong hydrochloric acid, vinegar, water; a
funnel, a flask.*
**Solved:** the powder into vinegar, stirred. The chalk fizzes away, and all the rust lies there red. Filter: 0.49 g of rust, no chalk.
*Uses 10 and 50: choose the liquid that takes what you do not want, and nothing else.*

The wrong liquids, as run: the strong acid takes the rust too (none on the paper); water takes neither (0.48 g of rust and 1.00 g of
chalk on the paper).

**Run:** both (Flow's Stage 1308, 2026-12-25: stirred, then poured by hand through the paper).

### 52. Sharp, or deep? (R) (the user's 35, second part)
**Asked:** dissolve all of the chalk in one of the two cups. *Bench: two dishes of 4 g of chalk; two cups of 50 mL, a strong acid (1 M,
pH 0.0) and a thick vinegar (5 M, pH 2.0); two pinches of rust.*
**First:** which bites harder? Rust tells (50): it dissolves in 5 mL of the first (pH 0.1) and lies whole in the second (pH 2.0). So the
chalk goes in the first. It fizzes hard, and more than half of it is eaten (2.25 g), then nothing: 1.75 g lie there.
**Then:** the rust told how sour the cup is *now*. It did not tell how much acid there is behind it (34).
**Solved:** a fresh portion of chalk into the vinegar. It keeps on until all 4 g are gone.
*A strong acid shows all it has at once. A weak one holds most of it back, and lets it out as it is used.*

The goal is handed in (slot 1), so it does not name a cup. The chalk spent in the first cup is no loss: the second dish is fresh (Flow's
Stage 1309). The vinegar poured onto the first cup's leftover chalk also solves it, the same lesson from the other side.

**Run:** both (Flow's Stage 1308, 2026-12-25).

**Round 3** *(approved, q1481)*: a stronger strong acid works if the chalk grows too (Chem, on the engine): cup A 1 M hydrochloric acid (pH 0.0, 0.05
mol), cup B 5 M vinegar (pH 2.0, 0.25 mol), 4 g of chalk in each dish. A stops with 1.49 g left; B takes all 4 g within a minute. With 2 g
both cups would take it all, and the puzzle would break. The goal's calcium doubles, to about 0.040 mol. Whether the stronger fizz foams
over is to be run.
Built and run (Flow's Stage 1509): A takes the rust (pH 0.09) and stops with 1.75 g of chalk left after its 5 mL sample; B leaves 89 %
of the rust (pH 2.03) and takes all 4 g within 5 minutes; nothing foams over. The chalk has no rate law yet (it is at its balance where
acid meets it), so B fizzes as fast as A, not gently: only the "how much" half of the lesson stands until Chem gives chalk a rate.

**Built (Puzzle's Stage 1483):** both cups wear a mystery tag, "dissolves all the chalk?" (a choice for the Inbox; Stage 1416 proposed "the
strong acid"); solved, the vinegar's ticks, the strong acid's crosses with what it held. The cup handed in takes its tag with it.

### 53. Exactly enough (R) (the user's 35: measuring what an acid can take)
**Asked:** put exactly enough chalk into the big cup, in one go: when it is over, no chalk lies there and no acid is left. *Bench: 200 mL of
vinegar; a jar of chalk on a scale; a pipette; test tubes; a measuring glass; a calculator, given: "chalk dissolved per 1 mL of vinegar
(g/mL)" × "vinegar volume (mL)" = "chalk amount (g)". The big cup takes chalk once only, and what lies in it afterwards is not weighed.*
**First:** chalk by the spoon until it stops fizzing is shut out: one go only. A guess overshoots or falls short.
**Then:** a little of a cup tells about all of it (27, 37). How much chalk does a *little* of this vinegar take?
**Solved:** 10 mL of the vinegar into a tube with the pipette, and a weighed 1 g of chalk, far too much. Wait until it is done, and weigh what
is left: 0.55 g, so 10 mL took 0.45 g, 0.045 g for each mL. Into the calculator: 0.045 × 200 = 9.0 g. Weigh 9.0 g, in it goes once, and it
ends with no chalk and pH near 6.
*Measure a sample, then scale it up.*

The calculator is given because this is the first time (the user's round 3): later puzzles give none, and the player makes their own (34,
46, 47 could have used one; Year1's design).

**The calculator's units** (2026-12-25, the inbox agreed): the user wrote its first input as "chalk dissolved per 1ml of vinager (g)". The
calculators check units (Year1's Stage 1432, the unit check the user approved in q1479), and g × mL is not grams, so as written it is
refused. With the input's unit g/mL, "chalk dissolved per 1 mL of vinegar (g/mL)", it gives grams: the same idea, the unit made honest,
and the unit itself says "per mL", which is the puzzle's point.

**Run:** only written.

### 54. The chalk off the rust, no vinegar (R)
**Asked:** the rust, with no chalk in it. *Bench: 0.5 g of rust and 1 g of chalk as one powder; 30 mL of strong hydrochloric acid, the only
acid; table salt, saltpetre and vinegar's salt; a funnel, a flask. No vinegar.*
**First:** 51 says vinegar, and there is none. Strong acid alone (pH −0.2) takes both: no rust left. Fill the acid with table salt (13): pH −0.6, and the
rust is eaten all the same.
**Then:** the weak acid is what they need. Vinegar's salt is half vinegar, as its formula says.
**Solved:** 5 g of vinegar's salt into the strong acid, and the pH climbs to 4.1. It smells of vinegar. Now the powder: the chalk
fizzes away, and the rust lies whole. Filter: 0.50 g.
*A strong acid pushes a weak one out of its salt, and is used up doing it. What is left is the weak acid.*

**Run:** both (`a24`; Flow's Stage 1309, 2026-12-25: the paper keeps 0.50 g of rust and no chalk).

**Section summary:** acids differ in how hard they bite (rust tells), and in how much they hold (chalk counts it). A sample tells how much a
cup will take. A strong acid turns a weak one's salt back into the weak acid.

## Two clear waters make a solid

### 55. Clean chalk out of dirty chalk (R)
**Asked:** at least 0.9 g of chalk with no sand in it. *Bench: 1 g of chalk with 1 g of sand mixed in; 50 mL of thin acid; washing soda
dissolved in water; a burner; the cold bath; a funnel, a flask, an empty beaker.*
**First:** acid takes the chalk and the sand stays; the clear water is poured off into the beaker (4, 7). Now the chalk is in the water. Cool it: nothing. Boil it down: a syrup,
no chalk.
**Then:** it is not in there as chalk any more: part of it left as gas (35). Something has to bring that part back. Nobody has yet poured one
clear water into another and expected a solid.
**Solved:** pour in the soda water. The cup goes white at once: 0.92 g. Filter: 0.93 g of chalk, no sand.
*What an acid has changed does not come back by itself. Two clear waters can make a solid.*

**Run:** both (`a24`, barium sulfate in sand's place; Flow's Stage 1309, 2026-12-25, with real quartz for the sand, one funnel).

### 55a. Make these solids (I) (new, the user's round 3 on 56)
**Asked:** five goals, each a named solid: chalk, barium white, blue flakes, rust, zinc white. *Bench: clear liquids in pairs, each pair
side by side: washing soda water and calcium water; baryta water and thin sulfuric acid; caustic soda and blue water; caustic soda and a
pale brown water; caustic soda and a zinc water. Funnels, flasks.*
**First:** pour one into its neighbour: a solid comes down at once. Which goal is it?
**Then:** its colour, and its reaction icon opened: the formula says what it is.
**Solved:** each pair mixed, each solid filtered into its goal.
*Two clear waters can make a solid, and which solid depends on which two.*

Barium white and baryta water are met here, so 56 is not their first sight; 58 is the harder twin (nothing paired). **Run:** only written
(each pair was run in 55, 56, 65, 67 and 68).

### 56. Pure water (R) (the user's 38)
**Asked:** 50 mL of water, 99.99 % pure, from this acid. *Bench: 50 mL of thin sulfuric acid, twice; 50 mL of caustic soda; 50 mL of baryta
water of the same strength; a funnel, a flask.*
**First:** caustic soda, as always. But the bar says 99.6 %: 0.23 g of sodium and 0.48 g of sulfate stay in the water.
**Then:** acid and base always leave a salt (40), and a dissolved salt cannot be filtered. Unless their salt is one that does not dissolve
(55).
**Solved:** the baryta water into fresh acid. The cup goes thick and white. Filter: 99.99 % and better (6 µmol of sulfate in 100 g).
It reads pH 4.0, not 7: a trace of acid over, too little to spoil the purity. That is the knife edge of a strong acid against a strong
base: 0.4 % more baryta reads pH 9.0 but leaves 11 µmol of barium, over the goal (Flow's Stage 1312).
*Some salts dissolve in nothing. An acid and a base can wipe each other out completely.*

**Run:** both (Flow's Stage 1309, 2026-12-25).

**Round 3** *(approved, q1481)*: baryta water and barium white must not be new here. A setup puzzle opens the section, 55a "Make these solids": a few
acids, a few bases and salt waters, and a list of target solids, each in its own goal; the player pairs clear liquids, watches what comes
down, and puts each solid in its goal. Barium white is one of them, made from baryta water and sulfuric acid. 56 then asks for that pair on
purpose. 58 becomes its harder twin: the pairs are not given, and the player deduces them.

### 57. Everything back (T)
**Asked:** 3 g of table salt, 1 g of chalk and 0.5 g of rust in one powder. Hand in all three, each solid and alone. *Bench: water, vinegar,
strong acid, washing soda in water, a burner, three funnels, three flasks.*
**First:** strong acid early: it takes chalk and rust together, and the soda then brings both down as one mud: 0.95 g of chalk and 0.50 g
of rust on one paper.
**Solved:** water and filter (the salt goes through; keep it). The rest into vinegar: the chalk goes, the rust stays. Filter: 0.50 g of rust.
Washing soda into the vinegar water, enough of it: white. Filter: 1.00 g of chalk. Boil the first flask dry: 3.00 g of salt.
*Uses 6, 7, 26, 51 and 55. Each solid leaves by a different door.*

Enough soda is 0.03 mol: less brings down only 0.69 g, as the vinegar left over takes some back.

**Run:** both (Flow's Stage 1312, 2026-12-25; three goals, each handed in).

**Section summary:** what acid has changed comes back only by a second change. Two clear waters can make a solid, and an acid and a base can
leave nothing behind.

## A salt is two halves

### 58. Halves of a salt (R) (the user's 39)
**Asked:** four cups, labelled NaCl, KCl, NaNO₃ and KNO₃. Fill each with its salt in water, with no acid or base left in any. *Bench: one bottle each of HCl, HNO₃, NaOH and KOH, all of the same strength and each with enough for exactly two cups; measuring glasses. This time the reaction signs do not show the products' formulas.*
**First:** any acid with any base. It makes *a* salt, but which one? The sign does not say.
**Then:** a salt's letters must come from somewhere. In 40 the coloured sign showed it: Na from the base, Cl from the acid. Here every product
has one half that only one bottle holds. K is only in KOH, NO₃ only in HNO₃.
**Solved:** for each cup, its metal's base and its other half's acid, equal measures: KNO₃ from KOH and HNO₃, and so on. Each bottle is used
exactly twice, so all of it is used and nothing is wasted.
*A salt is half its acid and half its base, and its formula says which.*

**Run:** iteration 2's 39 ran all four pairs; built and run (Flow's Stage 1312, 2026-12-25): 20 mL of each pair, pH 5.2 to 5.9 in every
cup, against the goal's 4 to 10. Measured by hand at the bar's stops (Flow, 2026-12-25): each bottle holds 40.07 mL; its 20 mL mark is a stop, so the
first half matches; "all the rest" leaves the bottle's wet film, so a cup of one first half and another's rest misses by about 0.07 mL
(about 70 µmol): pH 3.0 or 11.0, while matched halves give 5.6. The goal is therefore pH 2 to 12, and the ions still tell a right pair from a
wrong one; the summary says the acid and the base are spent on each other, not that none is left.

**Round 3:** the complex form of 55a: there the liquids came paired and the goals shuffled; here nothing is paired, and the halves are
reasoned out.

### 59. Saltpetre from what is not saltpetre (R) (the user's 42)
**Asked:** 8 g of solid saltpetre, with no table salt on it. *Bench: 17 g of Chile saltpetre (NaNO₃), 15 g of potash salt (KCl), 30 mL of water, a
burner, the cold bath, a grain of saltpetre, a funnel, a flask, a little saltpetre water.*
**First:** look for the saltpetre. Neither salt is it. Dissolve one, cool it: only itself comes back.
**Then:** by their formulas, one salt has saltpetre's acid half and the other its base half (58). Once dissolved, do the halves still belong to
each other?
**Solved:** both salts into the same water, heat until clear, cool, the grain. 12 g of saltpetre come out, with a little table salt on them.
Rinse them with the saltpetre water (13: it is full of saltpetre, and takes the salt): 11 g, clean.
*Dissolved salts come apart. What comes out is whichever pair the cold water has least room for.*

**Run:** both, without the rinse (iteration 2's 42). Only written: the rinse.

### 60. Which into which (R) (the user's 41)
**Asked:** the acid and the soda water mixed in beaker A, with nothing lost as gas. *Bench: beaker A, big enough for both, holding
70 g of acid; beaker B holding 72 g of washing soda water; beaker C, empty. B and C each hold only one of the liquids.*
**First:** the soda into the acid in A, as one pours. It fizzes, like chalk: washing soda is a salt that eats acid, and the gas leaves (36).
**Then:** the gas took weight with it. How can the two meet without a bubble? A drop of soda falling into acid meets far more acid than it can
take. A drop of acid falling into soda meets far more soda.
**Solved:** the acid out of A into the empty C. The soda into A. The acid back into A, slowly, in short bursts. Not one bubble. The sign shows why. Each
drop only takes Na₂CO₃ halfway, to baking soda, NaHCO₃, and there is a little less acid than soda.
*What is poured into what matters. Washing soda takes acid in two steps, and only the second one fizzes.*

The goal reads the baking soda kept, at least 0.04 mol, not the weight: a pour leaves about 0.4 g of film in its beaker, near the 0.94 g a
fizz loses, so a scale cannot tell them apart (Flow's Stage 1312). The weights may be shown, but no figure is promised.

**Run:** both (Flow's Stage 1312, 2026-12-25): soda into acid keeps 0.021 mol of baking soda; acid back into the soda in short bursts,
0.044 mol, and nothing fizzes.

**Name** (round 3): it was "Without a bubble". The new one points at the order of pouring without saying which order.

### 61. The stronger half (R) (the user's 40)
**Asked:** make this yellow cup blue. *Bench: a cup of vinegar with the first dye in it; chalk, table salt, saltpetre, washing soda. No base.*
**First:** chalk, for it takes away acid. The vinegar's pH 2.4 climbs to 6.6, yellow turns green, and it stops with 0.5 g lying. Table salt and saltpetre: still yellow.
**Then:** a salt has two halves (58). When both parents are strong, the halves cancel. Washing soda, Na₂CO₃, ate acid in 60: its acid half is
only that weak gas. In water, its base half should win.
**Solved:** washing soda in. It fizzes, and when the fizz ends the cup is blue, pH 9.2.
*A salt takes the side of its stronger parent. Washing soda is a salt and a base.*

That a salt can react is not new here. Chalk is a salt and ate acid in 4, and washing soda did in 60. What is new is that a salt can be a base.

**Run:** both (Flow's Stage 1312, 2026-12-25: the chalk's green is 63 % blue).

**Name** (round 3): it was "Blue, with no base". The new one points at a salt's two halves and which one wins.

**Section summary:** a salt is half its acid and half its base, and once dissolved the halves part. What is poured into what can matter. A
salt takes the side of its stronger parent.

## Which metals acid takes

### 62. The copper out of a grey dust (R)
**Asked:** the copper, clean. *Bench: 0.5 g of iron dust and 0.5 g of copper dust, mixed (fine, 30 µm); water; 50 mL of hydrochloric acid
(1 M); a burner; a funnel, a flask.*
**First:** water and paper: both stay. Waiting: both sink.
**Then:** acid ate chalk and rust. Does it eat metal? In the cold acid a few grey grains fizz, slowly: after an hour most of the iron is still
there. Heat sped up dissolving before (21).
**Solved:** acid in, and the burner under it until it boils, then off. The grey grains fizz, hydrogen, and are gone within two minutes, the
water turning pale green. The red ones lie untouched. Filter: 0.50 g of copper, no iron.
*Acid eats some metals and gives off hydrogen; heat makes it quicker. Copper it leaves alone.*

**Run:** both (Chem, 2026-12-24, on stage 1135's build: iron 0.017 g left at 6.5 min, 0.001 g at 16.5 min, copper 0.500 g throughout; cold, 0.47 g
of iron still there after an hour). The rate is measured (mild steel in 1 M HCl, Diki et al. 2021). Built and run (Flow's Stage 1313,
2026-12-25): heated to 101 °C and the burner off, the iron gone within two minutes; cold for an hour, 0.47 g of iron left.

**Round 3, the setup that follows** (approved, q1481): two new puzzles come between 62 and 63, so that 63's burning and 64's iron are prepared:
62a "Burn them" (I): fine copper, iron and magnesium powders on dishes; asked to turn each into what the flame makes of it. Each changes
colour and grows heavier on the scale: burnt metal is metal and air. 62b "Only the red" (R): copper powder mixed with black copper powder,
asked for the copper that is still metal. Acid takes the black (blue water) and leaves the red; filter. Now the player has seen that the
black dissolves where the red would not, so 63's road (burn it, then acid) can be reasoned.

### 62a. Burn them (I) (new, the user's round 3 on 63)
**Asked:** each powder turned into what fire makes of it. *Bench: fine copper, iron and magnesium powders on three dishes on scales; a burner.*
**First:** the burner under each. Copper turns black; iron dark; magnesium flares white.
**Solved:** each burnt through; each is heavier on its scale than before.
*Burnt metal is metal joined with the air: heavier, and changed.*

**Run:** only written (copper's burning was run in 63, Chem's Stage 1168).

### 62b. Only the red (R) (new, the user's round 3 on 63)
**Asked:** the copper that is still metal. *Bench: 1 g of copper powder mixed with 1 g of black copper powder; thin acid; a funnel, a flask; a
burner.*
**First:** filter dry: both stay. Water: both stay.
**Then:** 62: acid leaves copper alone. Does it leave the black alone too?
**Solved:** into warm acid: the black goes, the water turns blue, the red stays. Filter: 1.0 g of red copper.
*The black is not copper any more: acid takes it, and leaves the metal.*

**Run:** only written (black copper powder into hot acid ran in iteration 2's 52).

### 63. Blue from red copper (R) (the user's 44)
**Asked:** blue crystals, at least 2 g. *Bench: 1 g of fine copper powder (20 µm); thin sulfuric acid; a dish; a burner; the cold bath; a funnel, a flask; a
grain of blue crystals.*
**First:** copper into the acid. Nothing, as in 62.
**Then:** the acid will not take copper as it is. Something must change the copper first, and the bench has only the fire.
**Solved:** the copper on the dish, in the burner's hot flame for ten minutes. The red powder turns black: copper burnt in air. Black into warm acid: it goes, and the
water turns blue. Boil down, cool, the grain (25): blue crystals.
*Copper burnt in air is no longer a metal. Acid takes what it has become.*

**Run:** Chem's Stage 1168 (on main): at 800 °C for ten minutes, 20 µm powder turns wholly to black CuO, 100 µm about half, a 2 mm
piece 3 %: so fine powder and a real flame. Black copper powder into hot acid ran in iteration 2's 52.

**Round 3:** after 62a and 62b this is no longer a leap: the player has burnt copper black and seen the black go into acid as blue.

### 63a. Who goes first (R) (new, the user's round 3 on 64)
**Asked:** everything in the dish dissolved, and say what is left. *Bench: 0.5 g of black copper powder and 0.5 g of iron dust; two cups of
warm acid, then a third; a funnel.*
**First:** each alone into its own acid: both go (blue; pale green and a fizz). Together into the third cup: the iron fizzes away, but a red
dust is left where the black was, and it will not go.
**Then:** the black went in as blue, as it did alone. What came out is red copper, metal. Something put it back out: the iron, which went in.
**Solved:** the red filtered off and named on its label: copper.
*A metal that goes in more willingly puts a less willing one back out.*

The table gains the metals' willingness row here, with its optional depth. **Run:** only written (iron putting copper out of blue water
ran in 64).

### 64. Red copper out of blue crystals (R) (the user's 44)
**Asked:** at least 0.5 g of red copper metal. *Bench: 2.5 g of blue crystals mixed with 2 g of sand; water; a funnel, two flasks; a burner;
the cold bath; 0.5 g of iron dust.*
**First:** the crystals dissolve, and the sand stays on the paper: a clear blue water. Cool it: nothing. Boil it down: blue crystals again
(63), not red metal.
**Then:** both give back what was dissolved, as it was dissolved. It has to be *changed*. In 62 iron went into acid and copper would not.
Which of them goes into water more willingly?
**Solved:** the iron dust into the blue water. Red copper comes where the grey was, and the blue fades: 0.57 g of copper, and no iron left
among it, for there was a little less iron than copper.
*A metal that goes into water more willingly takes the place of one that goes less willingly.*

**Run:** both (`a22`, `a23`, barium sulfate in sand's place: 0.57 g and no iron after three hours). Built and run (Flow's Stage 1313,
2026-12-25): stirred, 0.57 g of copper and no iron in under half an hour; the blue water boiled dry gives no copper. The goal is handed in.

**Round 3** *(approved, q1481)*: the user finds the leap here strange and unfair, since red copper in acid does nothing and 62 said nothing about iron
and copper together. A setup puzzle comes first, 63a "Who goes first" (R): black copper powder and iron dust, each alone into acid, both
dissolve (blue, and pale green with fizz). Together, into the same acid: the iron goes, and where the black was, red copper is left, for the
copper that went into the water is put back out by the iron. Then 64's road follows from what was seen. Here the bench's reference table
gains a row: how willing each metal is to go into water (iron, then copper; magnesium and zinc later), with its optional explanation in
depth: the electrons, and why one metal gives them up more easily.

**Section summary:** acid takes iron and not copper. Copper burnt black goes into acid as blue. A metal that goes in more willingly puts a less
willing one back out.

## Bases bring metals out, acids take them back

The user (round 3): "love the extra tools for the player ... we should introduce more tools with more technical info more often." Tools now
come earlier as well: the density table in "How much room", the salts' room table in "A liquid gets full", the calculators from 53, the
metals' willingness from 63a.

From here on, the bench has two tools for planning (P18, the user's 51 and 53):
- **The notebook** keeps every reaction the player has seen, with its sign.
- **The chart** has a row for each metal met so far. Each row shows at what pH that metal's solid lives and where it dissolves again. A new
  metal's label says which row it is like.

Both let the player work an idea out before trying it, instead of guessing.

### 65. The blue out of the water (R)
**Asked:** clear, colourless water, and the blue on the paper. *Bench: a blue water (from 63); a funnel, two flasks; caustic soda; acid; the
cold bath.*
**First:** paper: the blue goes through. Cold: nothing. Acid: a little paler, from being thinned.
**Then:** the blue has to become a solid that will not dissolve. In 55 and 56 a second clear water did that.
**Solved:** caustic soda in: blue flakes. Filter: the water runs clear, the blue is on the paper. Tip the flakes into acid, and the blue water is
back.
*A base takes metals out of water; acid puts them back.*

The blue is lost here as flakes, where 64 lost it as copper metal: two ways to the same end.

**Run:** both. Built and run (Flow's Stage 1316, 2026-12-25): paper alone lets 0.32 g of copper through; caustic soda and then the
filter give 0.49 g of blue flakes, and the flask is clear (pH 12.4).

### 65a. Blue into brown (R) (new, the user's round 3 on 66)
**Asked:** the iron out of this brown water, with nothing but copper brought in. *Bench: a brownish water with iron in it; a dish of blue
flakes (given); a funnel, a flask.*
**First:** the flakes are a solid; will they just lie there?
**Solved:** the flakes in, stirred: rust comes down, the flakes go in, the water turns blue. Filter: rust on the paper.
*Blue flakes take the iron's place: the iron comes out, the copper goes in.*

**Run:** only written (iteration 2's 46 ran blue flakes into the brownish water).

### 66. No helper on the shelf (R) (the user's 46)
**Asked:** the copper still dissolved, all of it, with none of the iron, and no new salt in the water. *Bench: 50 mL of a brownish water with
copper and iron in it; caustic soda; a funnel, two flasks; cups.*
**First:** caustic soda slowly, watching the pH. Rust falls first, at pH 3, and they stop before the blue falls. The iron is gone, but the water's
label now shows table salt: sodium came in with the base.
**Then:** something must take the iron out without bringing anything in. In 65 a base took copper out as blue flakes. Flakes of its own
copper, put back into this water, would bring in nothing but copper.
**Solved:** 10 mL of the water into a cup, caustic soda, and filter off the mud: blue flakes with rust among them. Rinse the mud (9). Put it into
the other 40 mL and stir. The rust stays solid, the blue flakes go into the water in place of the iron, and the water turns a clean blue.
Filter: rust and the spare flakes on the paper.
*To bring in nothing new, make the helper from what you already have.*

**Run:** only written. Iteration 2's 46 ran blue flakes into the brownish water; making the flakes from a sample is new. Built and run (Flow's Stage 1336, 2026-12-25; 5 mmol of copper and 0.5 mmol of iron(III) nitrate in 50 g):
soda straight in, the brown water from pH 2.45 to 4.4 with 7.5 mL of 0.2 M: the iron out, but 1.5 mmol of sodium left in. The sample:
10 mL with 12 mL of the soda, 0.097 g of blue flakes and 0.009 g of rust; rinsed twice with 20 mL, no sodium; into the other 40 mL, the
iron out within 10 minutes at pH 5.2; filtered, 4.6 mmol of copper.

**Round 3** *(approved, q1481)*: the user wants both halves seen before they are combined. 65 shows caustic soda bringing blue flakes out of blue
water. A new 65a "Blue into brown" (R) shows the other half: blue flakes, given, stirred into a brownish water with iron in it. The rust
comes down and the flakes go in, the water turning blue. 66 then joins the two: make the flakes from the water itself. Its name now follows
from what the player knows.

### 67. The white that vanishes (R)
**Asked:** the white solid from this clear water. *Bench: 50 mL of clear water with zinc in it, 50 mL of caustic soda, 60 mL of thin acid, a
funnel, a flask.*
**First:** all of the caustic soda, as with the blue. White flakes come up thick, and while it pours on, they go away again.
**Then:** it was there. So the base worked, and then there was too much. If too much base took it, what gives it back?
**Solved:** a little acid, slowly, and stop when the white is thickest. Filter.
*For some metals too much base is as bad as acid: their solid lives only in between.*

**Run:** both. Built and run (Flow's Stage 1321, 2026-12-25; the acid 40 mmol in 60 g): all of the caustic soda leaves 0.03 g; the acid
given back 2 mL at a time, 0.33 g at 20 mL, 0.49 at 40, thickest at 44 (0.50 g), then 0.46 at 46, 0.33 at 50 and none at 60. All of the
acid: nothing on the paper. Stopping at the first step that thins it: 0.46 g, against the goal's 0.38 g, so one step too far is forgiven.

### 68. Past the white (R)
**Asked:** the rust alone, then the white alone, each on its own paper. *Bench: one water with iron and zinc in it; plenty of caustic soda; acid;
two funnels, two flasks; the first dye.*
**First:** base with care, as learned in 67. Both fall, and lie on the paper as one brown mud.
**Then:** the paper can only part a solid from something dissolved. One of the two dissolves again in too much base. What was the mistake in 67
is the tool here.
**Solved:** all of the base. The rust stays and the white goes. Filter: 0.32 g of rust. Acid into the clear water, a little at a time, until
the white is thickest (about 27 mL, 0.40 g). Filter: 0.36 g of white.
*Overdo it on purpose: too much base keeps one and takes the other.*

**Run:** both. Built and run (Flow's Stage 1316, 2026-12-25): with care (20 mL), 0.32 g of rust and 0.38 g of white together; all of the
caustic soda, 0.32 g of rust alone; the acid back, 0.36 g of white alone (thickest at about 27 mL, 0.40 g; at 30 mL it is down to 0.25 g).

### 69. The base that cannot go too far (R) (simpler than iteration 2's 49)
**Asked:** the white solid, at least 0.25 g, out of this water. *Bench: a water with aluminium in it, made brown by a little iron; a cup of
caustic soda; a cup of ammonia; a funnel, a flask.*
**First:** caustic soda, stopping in time (67). The brown hides the white: they cannot see when to stop. The white is gone again.
**Then:** if they cannot see where to stop, they need a base that does not have to be stopped. Acids came strong and weak (50). The chart's
aluminium row says its white dissolves only above pH 10.
**Solved:** all of the ammonia. It smells, and it never goes above about pH 10: rust and white lie there, 0.27 g of the white.
*Ammonia is a weak base: strong enough to bring metals out, too weak to take the white back.*

**Run:** both. Built and run (Flow's Stage 1316, 2026-12-25): caustic soda, pH 13.2 and no white; ammonia, pH 9.6 and 0.27 g of the
white.

### 75. Not that one (R) (the user's 53)
**Asked:** the magnesium, clean, out of a powder of magnesium and aluminium. *Bench: 0.3 g of each, mixed, two portions; acid; caustic soda; a
burner; a funnel; a flask. The chart's aluminium row; magnesium's label says "like iron in acid".*
**First:** acid, as in 62. The magnesium is gone and the aluminium lies there: the wrong one was kept.
**Then:** as with the iodine (10), the liquid was wrong. The chart says aluminium's white dissolves in strong base (69), and magnesium's label
does not. Would the metal go too?
**Solved:** the second portion into the caustic soda, and heat it. The aluminium fizzes away and the magnesium stays. Filter.
*A base eats metal too, and not the same ones.*

On this bench 14 mg of the aluminium is still with the magnesium after 15 minutes at 80 °C.

The idea is read off the chart, not guessed. The puzzle is in seeing that what is true of the white solid may be true of the metal.

**Run:** both. Built and run (Flow's Stage 1320, 2026-12-25): acid leaves 0.30 g of aluminium; hot caustic soda (80 °C, 15 minutes)
leaves 0.30 g of magnesium and 14 mg of aluminium.


**Section summary:** a base brings metals out of water and acid puts them back. Some solids live only in between, so too much base can be a
tool. A weak base cannot overshoot.

## Gases that hurt, and the hood

**Round 3, the sections' cohesion** (the user's note on 74; approved, q1481): this section keeps 70 to 72, the gases and the hood. 73 and
74 are in "Too much, then take the rest away"; 75 closes "Bases bring metals out, acids take them back" (a base eats metal too); 76 and 77
are in "Every form of a metal". Their numbers change in the one renumbering after this round.

### 70. Boil it safely (I) (the user's 50)
**Asked:** boil this ammonia water until it no longer smells, with the room's air and your own health kept above the line. *Bench: 30 mL of
ammonia water; a burner; a fume hood; gloves, goggles, a mask.*
**First:** boil it on the bench. The smell spreads, the room's air bar falls, and the person's health bar starts falling with it. Stopped
before it gets serious: the bench resets.
**Then:** the gas has to go somewhere that is not the room, and none of it may get into the person.
**Solved:** gloves, goggles and the mask on. The cup into the hood, the hood on, and boil. The smell goes up the hood. Both bars stay green.
*A gas that hurts is boiled in the hood, with gloves, goggles and a mask. Safety is part of the result.*

The lines are tight on purpose: nothing to joke and play with (the user). The safety track is in `PUZZLES.md` §7.

**Run:** only written. The lab has no health bars, hood or gear yet.

**Round 3:** the gear comes much earlier, in 2a "Carry it safely" (I), so 70 extends it to gases and the hood. There are four pieces, each
guarding one thing with its own health bar, never a shared one: goggles (eyes), a lab coat (body), gloves (hands), a gas mask (lungs). Here
the mask is the new piece, and the hood. Mishap designs the gear (asked of the user first).

**The hot crucible (the user, 2026-12-26 15:10: "78 C glass beaker, 400 C crucible to 70"; added in Stage 1629):** 2a's hot item is a 78 C glass
beaker (its wall measured by Mishap, Stage 1551); the 400 C crucible, just off the flame, that the walk-through of 2a first had, belongs to
70. The burner's crucible goes with it: carried bare-handed, the hands' bar falls fast (a crucible at 400 C is far above any skin's limit;
glass skin damage begins at 70 C in 10 s, NASA OCHMO-TB-009). The plain gloves of 2a are no guard at 400 C (a common lab glove melts or burns there): what holds it is crucible tongs, a tool, or a heat-resistant glove, a piece the gear lacks; Mishap chooses, with the user. It is built with 70, last in the safety
track, after the hood.

### 71. The base that leaves (R)
**Asked:** table salt with no sal ammoniac in it. *Bench: 3 g of table salt and 1 g of sal ammoniac as one white powder; water; a small cup of
caustic soda; a burner; a funnel; the cold bath; the hood and the gear of 70.*
**First:** everything that parted two salts before. Both dissolve. Neither comes out in the cold. Boiled dry, both are back.
**Then:** sal ammoniac, NH₄Cl, is half ammonia (58), and ammonia boils off (70). A strong base should push the weak one out of its salt, as
strong acid did with vinegar (54).
**Solved:** gear on, into the hood (the hood is the safety track's, not yet built). Dissolve, add the caustic soda, and boil. The sharp
smell goes up the hood, then stops. Boil dry: 3.9 g of salt, more than there was, for the caustic soda's half and the sal ammoniac's half
made salt too.
*A strong base pushes a weak one out, and a weak base that is a gas can be boiled away.*

**Run:** both. Only written: that neither comes out in the cold. Built and run (Flow's Stage 1320, 2026-12-25): boiled as it is, 0.80 g of
sal ammoniac stays; caustic soda first, 3.93 g of salt and no sal ammoniac. No hood or gear: the lab has none yet.

### 72. Ammonia keeps the copper (R) (the user's 51)
**Asked:** all of the iron on the paper as rust; all of the copper still dissolved, in the flask. *Bench: one water with iron and copper in it;
caustic soda; ammonia; a funnel, a flask; the hood and gear.*
**First:** all of the caustic soda, as in 68. Mud: this base takes the white back, but not the blue.
**Then:** the other base. In 69 it left the white alone. The chart's copper row has a second line that the player has not seen yet: "in much
ammonia, dissolved, deep blue".
**Solved:** ammonia, plenty of it, in the hood (the hood is the safety track's, not yet built). Blue flakes come, then go, and the water
turns a far deeper blue than it ever was. Filter: only rust stays.
*Ammonia holds on to copper, and copper held this way stays in the water.*

On this bench all of the caustic soda does not leave the flakes blue: within 15 minutes they turn black, copper oxide.

**Run:** both. Built and run (Flow's Stage 1320, 2026-12-25): all of the caustic soda turns the blue flakes black within 15 minutes (with
20 to 30 mL of it they stay blue, 0.29 g); ammonia leaves 0.32 g of rust alone on the paper and 0.39 g of the copper's ammine, deep blue,
in the flask. No hood or gear: the lab has none yet.

## Too much, then take the rest away (round 3: regrouped from "Gases that hurt")

### 73. More than it can eat (R)
**Asked:** a blue water in the flask with at least 9.5 mmol of copper dissolved in it, pH 3.5 or above, and no solid in it. *Bench: 60 mL of
acid (20 mmol), 2 g of black copper powder, a burner, caustic soda, a funnel, a flask.*
**First:** a little black into hot acid: it goes, and the water turns blue (63). But the meter says pH 2: acid is left. Caustic soda to use it
up: blue flakes fall, and the copper is lost from the water.
**Then:** how to use up all of the acid and add nothing else? As in 33, but this time what stops by itself is the thing they want dissolved.
**Solved:** all of the black powder into the hot acid, far too much. Wait until no more goes. Filter: 1.2 g of black stay on the paper, and the
water is deep blue, pH 3.7, with 9.95 mmol of copper.
*To be rid of the last acid, give it more than it can eat of what you want in the water.*

**Name and goal** (round 3): it was "Blue water with no acid in it", asking for blue "as deep as this acid can make it". The goal is now
three numbers that can be read and checked, and the name points at the way.

**Run:** both. Built and run (Flow's Stage 1320, 2026-12-25): 0.8 g of the black leaves pH 2.0; 2 g leaves 1.21 g over, pH 3.7, with
9.95 mmol of copper in the water.
Round 3 built and run (Flow's Stage 1536): three goals on the flask: copper at least 9.5 mmol, pH 3.5 or above, no solid and no sodium. The way meets all
three (9.95 mmol, pH 3.68); 0.8 g fails copper and pH; all the soda fails copper and "nothing added"; unfiltered fails "no solid".

### 74. Red out of black (T)
**Asked:** 0.4 g of clean red copper from a black powder. *Bench: 0.6 g of black copper powder, 1 M acid, a burner, fine iron dust, a funnel,
two flasks.*
**First:** black into hot acid, filter, then iron as in 64, plenty, to be sure. The copper comes down, but grey iron lies among it.
**Solved:** black into hot acid until the water is blue. Filter. Iron dust, more than enough: copper comes down, and grey grains are left over.
Acid, warmed: it eats the spare iron (62) and leaves the copper. Filter: about 0.48 g, pure.
*Uses 62, 63 and 64. Choose a helper that can be got rid of afterwards, and get rid of it.*

**Run:** with magnesium in iron's place (`a14`: 0.454 g, pure). Chem's 62 shows warm 1 M acid eats fine iron dust in minutes. Built and run
(Flow's Stage 1327, 2026-12-25), with iron: the black needs about 8 min near 90 °C to all go; 0.6 g of iron (fine, 30 µm) for an hour gives
0.48 g of copper and 0.17 g of grey iron; warm acid at 85 °C for 20 min then eats the iron, 0.48 g of clean copper (at 70 °C for 10 min,
0.05 g of iron stayed).

## Every form of a metal (round 3: regrouped)

### 76. Three, and nothing lost (T)
**Asked:** one clear, coloured water holds iron, copper and aluminium. Hand in the brown, the blue and the white solid, each alone. *Bench:
caustic soda, acid, ammonia, the first dye, two funnels, three flasks; no burner.*
**First:** caustic soda with care: the brown and the white fall together (the blue only near the end of the soda), one mud.
**Solved:**
1. Too much caustic soda, on purpose (68). The white goes in, brown and blue stay. Filter.
2. Acid into the clear water, a little at a time, until the dye is green, or until the white stops thickening (67). The white is back,
   0.21 g. Filter.
3. Brown and blue off the paper into acid. Then plenty of ammonia (72): brown falls, the water turns deep blue. Filter: 0.32 g of brown.
4. Strong caustic soda into the deep blue, which pushes the weak base aside (71). Blue flakes, 0.29 g.

*Uses 65 to 72. Nothing is lost: all three come back whole.*

No burner: boiling after step 4 turns the blue black (as in 72). The hood and gear of the first draft wait for the safety track.

**Run:** both, in one go. Only written: the dye as the signal in step 2. Built and run (Flow's Stage 1321, 2026-12-25): all the soda,
0.32 g of rust and 0.29 g of blue on the paper; acid 9 mL then 1 mL at a time, 0.21 g of white (goal at least 0.19); all the ammonia,
0.32 g of brown, the copper deep blue; strong soda, 0.29 g of blue at once. With care (25 mL of soda), 0.32 g of brown and 0.22 g of
white together, no blue yet. All three handed in: met.

### 77. Copper, there and back (S)
**Asked:** five goals, one after the other, each handed in before the next opens. *Bench: 1 g of copper dust, sulfuric acid, caustic soda,
iron dust, hydrochloric acid, a burner, a dish, funnels, flasks.*
1. at least 1.2 g of black copper powder (burnt);
2. a blue water with at least 15 mmol of copper;
3. at least 1.4 g of blue flakes;
4. a blue water again, from the flakes;
5. at least 0.9 g of red copper, with no iron in it.
**Solved:** burn it black (63). Into acid: blue (63). Caustic soda: blue flakes (65). Filter, flakes into acid: blue again. Iron dust: red
copper (64). Acid for the spare iron (74). Filter: 1.00 g.
*Uses 63 to 74. The copper went through five forms and came home.*

**Goals** (round 3): it was "take it all the way round and back", which could not be checked as worded. Each form is now its own goal, with a
weight or an amount (from Flow's run; the amounts are set again when it is built).

**Run:** only written. Built and run (Flow's Stage 1337, 2026-12-25): 1 g of dust burns fully black in 15 minutes at full (1.25 g of copper
oxide); the black dissolves in 20 mmol of sulfuric acid only hot (near 92 °C, as in 74); 45 mmol of soda brings down 1.53 g of flakes;
40 mmol of hydrochloric acid takes them back to blue; 1.2 g of iron dust in an hour, 1.00 g of copper with 0.30 g of iron; 40 mmol of
hydrochloric acid at 85 °C for 20 minutes eats the iron: 1.00 g of copper.

**Section summary:** a gas that hurts goes in the hood, with gloves, goggles and a mask. Ammonia holds copper in the water. To use up acid
and bring nothing in, give it more than it can eat of what you want. Plan with the notebook and the chart.

---

# Mystery puzzles (new, the user's round 3)

The user: puzzles of the forms "Identify the mysterious powder", "Isolate X from the mysterious liquid", "Replicate this mysterious gas",
which ask for open testing, as real chemistry does. Each is a test (T) placed where its tools are known; the unknown wears a mystery tag
("?"), and the answer is written on its label or handed in. Proposed:

| After | Form | Asked | What it uses |
|---|---|---|---|
| 14 | Identify the powder | a white powder: salt, saltpetre, chalk or sand? | water (3), the cold (3), acid (4), nothing takes it (5) |
| 23 | Isolate from the liquid | the sand out of a cloudy, salty, warm liquid | waiting (6), paper (7), filter warm (23) |
| 31 | Isolate from the liquid | the salt from a "sea water" with two unknowns in it | 13, 24, 26, 31 |
| 36 | Replicate the gas | fill this balloon with the same gas as the sealed one | its weight on the scale (36), chalk and acid (35) |
| 42 | Identify the liquid | one cup: acid, base, salt water or water? | chalk (37), acid added (38), the dish (27) |
| 54 | Identify the acid | strong or weak, and how much | rust (50), chalk counts (52), a sample (53) |
| 61 | Identify the salt | which two halves? | the dye (61), its parents (58) |
| 62 | Replicate the gas | the balloon that rises: the same gas | acid on iron (62): hydrogen, lighter than air |
| 69 | Identify the metal | which metal is in this water? | the flakes' colour (65), too much base (67), the chart |
| 72 | Isolate from the liquid | the copper from a water of three metals | 68, 72 |
| 72 | Replicate the gas | the sharp gas in this flask, in the hood | 70, 71: a strong base on sal ammoniac |

Each is only written; the forms are the user's, the benches mine.

---

# How it hangs together

| Truth | Comes back in |
|---|---|
| Liquids in layers can share a cup (2) | 31 |
| Waiting parts what sinks (6) | 9, 31, 32, 33 |
| Fill a liquid with what you want to keep (13) | 14, 59, and as a wrong idea in 54 |
| A little of a cup tells about all of it (27) | 37, 38, 41, 53, 66 |
| A change of state is a thermostat (16) | 29 |
| What heat dissolved stays only while hot (23) | 28 |
| Heat gives back, cold gives back (24, 26) | 28, 63 |
| Spend the acid on purpose (33) | 42, 53, 73 |
| Count the acid, not the water (34) | 52, 53 |
| What warmed in one puzzle is a tool in the next (32) | 39 |
| What went cold in one puzzle is a tool later (3, 21) | 30 |
| Thin in steps (47) | 48 |
| The wrong liquid, not the wrong idea (10) | 51, 75 |
| A gas has weight (36) | 60 |
| A mistake in one puzzle is the tool in another (67) | 68, 76 |
| The strong pushes out the weak (54) | 71, 76 |
| A salt is two halves, and its formula says which (58) | 59, 61, 71 |
| Make the helper from what you have (66) | 73, 74 |

Kinds, by count: 10 introductions, 56 riddles, 8 tests, 3 show-offs. Tests come at 8, 14, 28, 41, 51, 57, 74 and 76, and show-offs at 31, 42
and 77, so no stretch of riddles goes more than a few puzzles without one.

---

# Iteration 3 to 4 (the user's round 3, 2026-12-25)

| Puzzle | What changed |
|---|---|
| All | HUD icons, not glow; tools every so often (tables, calculators, pipette, density jar); names that point the way; the speed-up from 6 |
| 2a | New: carry three things safely; the four pieces of gear, each with its own bar (from 70) |
| 3, 11, 12 | The scale reads 10 g in 3 and in 11, so 11 recalls 3; 12 recalls both |
| 4 | A stir near the brim falls back to a gentle one (Chem's group, Screen) |
| 15, 16 | Sealed tubes: past 105 °C and below −5 °C; 16 holds an hour with big beakers as buffers ("Hold it for an hour") |
| 18 | Three sets in one puzzle: same room, same weight, neither; the density jar; the density table |
| 19 | Asked: a gradient made by layering (works on the engine) |
| 19a, 27a | New: salt water by weight with equal volumes; full salt water by a pinch of salt |
| 20 | The balloon's shapes, burst and optics (Torch's 1429, 1430) |
| 22 | Asked: start with the burner under the wrong cup |
| 23 | Renamed "While it is warm" |
| 24 | No burner |
| 27 | Weights kept, a pipette, the "salt water?" tags (Stage 1416) |
| 30 | An introduction |
| 34 | The cups clamped |
| 37 | The pipette; the meter allowed (P16) |
| 41 | Asked: a fifth cup, saltpetre water, told apart by the cold |
| 44, 45, 48 | Asked and answered by Chem: the first dye is two colours; 44's second dye methyl orange |
| 52 | Asked: 1 M against 5 M, 4 g of chalk |
| 53 | One go only; the first given calculator |
| 55a | New: make these solids (barium white first met) |
| 56, 58 | Prepared by 55a; 58 its harder twin |
| 60, 61 | Renamed "Which into which", "The stronger half" |
| 62a, 62b | New: burn the powders; only the red copper |
| 63a | New: iron and black copper together; the metals' willingness |
| 65a | New: blue flakes take the iron out |
| 70 | Extends 2a: the mask and the hood |
| 73 | Renamed "More than it can eat"; three measured goals |
| 74 to 77 | Sections regrouped (proposed); 77's five goals |
| M | Mystery puzzles: identify, isolate, replicate |

# Iteration 2's numbers and the new ones

| Iteration 2 | Now | What changed (the user's note) |
|---|---|---|
| 1, 2 | 1, 2 | 1 is now the pouring introduction (the user's 2); 2 is the user's riddle with three cups (the user's 1) |
| 3 | 3 | Amounts are half of 12's, as a clue (the user's 11); the cooling is shown |
| 4 | 4 | The cup is full, so water is not needed; the first reaction's sign (the user's 4) |
| 5 | 5 | Unchanged |
| 6 | 6 | Unchanged |
| 7 | 7 | A fine clay cloud that never settles, in place of crumbs (the user's 7) |
| A | 8 | Spread among the puzzles |
| 8 | 9 | Clean sand as the goal; a water tap and a small dish (the user's 8) |
| 9 | 10 | Unchanged |
| 10, 11 | 11, 12 | 12 points back to 3 (the user's 11) |
| 12 | 13 | Pink rock salt as the target, white salt to fill the water (the user's 12) |
| B | 14 | With the pink salt |
| 13 | 15 | The two pauses in temperature are shown |
| 14 | — | Dropped: steam in a balloon is unsafe (the user's 14) |
| — | 16 | New: change of state holds temperature (the user's 15) |
| — | 17 to 19 | New: the volume set: displacement, weight for size, floating (the user's 3 and 15) |
| 15 | 20 | With a flask of water beside it: gas swells, liquid hardly (the user's 15) |
| 16, 17 | 21, 22 | 22's cups clamped, each goal names its cup (the user's 17) |
| — | 23 | New: filter it hot, before 28 (the user's C) |
| 18 | 24 | Room temperature, full, grains at the bottom; mirrors 26 (the user's 18) |
| 19 | 25 | Room temperature, no grain; no burner (the user's 19) |
| 20 | 26 | Same bench as 24 (the user's 18 and 20) |
| — | 27 | New: sampling by drops boiled dry, an easy sort (the user's 27) |
| C | 28 | Spread among the puzzles |
| 21, 22 | 29, 30 | 30 points to the cold seen in 3 and 21 (the user's 22) |
| — | 31 | New show-off |
| 23 | 32 | pH shown moving |
| 24 | 33 | Framed as 32 without a base: two piles (the user's 24) |
| 25 | 34 | 3 mL and 17 mL of acid over 30 and 170 mL (the user's 25) |
| 26 | 35 | Chalk in place of baking soda; no steam to recall (the user's 26) |
| — | 36 | New: a gas has weight (the user's 41, the opposite goal) |
| — | 37 | New: sort acid from water with chalk (the user's 27) |
| 27 | 38 | A three-way sort, chalk used two ways (the user's 27) |
| 28, 29 | 39, 40 | 40 shows the coloured atoms first (the user's 42) |
| D | 41 | Its constraints written (the user's D) |
| — | 42 | New show-off |
| 30 | 43 | pH shown beside the colour (the user's 30) |
| 31 | 44 | Six cups, two of them bases: both dyes needed, the second deduced (the user's 31) |
| — | 45 | New: the wrong dye and a drop of base (the user's idea in 31) |
| — | 46, 47 | New: dilution and serial dilution (the user's 34) |
| 32 | 48 | Thin the base: deliberate, not a coincidence (the user's 32) |
| 33 | 49 | Constraints against trial and error (the user's 33) |
| — | 50 | New: rust tells strong acid from weak (the user's 35) |
| 34 | 51 | Now a test, since 50 comes first (the user's 34) |
| 35 | 52 | Rust is known from 50 (the user's 35) |
| — | 53 | New: measure a sample and scale up (the user's 35) |
| 36 | 54 | Unchanged |
| 37, 38 | 55, 56 | 56's goal is "99.99 % pure" (the user's 38) |
| E | 57 | Spread among the puzzles |
| 39 | 58 | Four salts from four bottles, products' formulas hidden (the user's 39) |
| 42 | 59 | The crystals rinsed with saltpetre water (the user's 42) |
| 41 | 60 | Three beakers, a goal by weight (the user's 41) |
| 40 | 61 | After 60, so a salt reacting is not new (the user's 40) |
| 43 | 62 | Unchanged |
| — | 63 | New: blue crystals made from copper (the user's 44) |
| 44 | 64 | Unchanged |
| 45 | 65 | Notebook and chart from here (the user's 45, 51, 53) |
| 46 | 66 | The helper made from a sample of the same water (the user's 46) |
| 47, 48 | 67, 68 | Unchanged |
| 49 | 69 | Simpler: one metal, one masking colour (the user's 49) |
| — | 70 | New: boiling ammonia safely (the user's 50) |
| 50 | 71 | In the hood |
| 51 | 72 | The goal said plainly; the chart (the user's 51) |
| 52 | 73 | Unchanged |
| F | 74 | Spread among the puzzles |
| 53 | 75 | Read off the chart, not guessed (the user's 53) |
| G | 76 | Spread among the puzzles |
| — | 77 | New show-off |
