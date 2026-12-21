# Puzzles that teach chemistry

**Stage:** 677. **Status: a draft of the first five mechanics, for the user's judgement (2026-12-21).** The rest of the document
(more chains, levels, how thousands are written and checked, what other tracks must bring) waits for it.
Evidence: `research/R9_puzzles.md` (how puzzle games teach), `research/R11_elements_on_the_engine.md` (each step tried).

## 1. The rules

The user, 2026-12-21: "A puzzle is something which introduces an element, or a mechanic (interaction), or a consequence.
No puzzle should introduce the same thing as another puzzle. There are also tests which require combining what we
learned in a precise manner to solve a complicated problem."

1. **An element** is a thing with a character: water, an acid, a base, a salt, a metal, a dye, a gas.
2. **A mechanic** is a rule by which elements act on each other.
3. **A consequence** follows from rules already met, and surprises all the same.
4. **One puzzle, one new thing.** Everything else in it has been met. The new thing is the only way through, so solving
   the puzzle is finding it out. It says what is wanted, never how.
5. **A test introduces nothing.** It needs several things already met, in the right order and the right amount.
6. **A mechanic is learned fully before the next one comes** (the user, 2026-12-21). Its first puzzle shows it plainly,
   with nothing else in the way. Each of its consequences then has a puzzle of its own.
7. **Puzzles stand alone.** Each has its own bench. One continues another only where that makes it simpler.
8. **The name comes after.** Solved, the puzzle names what was found and offers a short lesson; the deeper one is optional.
9. We take from Order of the Sinking Star how it teaches (one rule, its consequences, then rules together, nothing
   needed before it was met), not its form.

## 2. The first five mechanics

The user's list: dissolve, filter, saturation, heated dissolve, cooled precipitation. **Bold** shows the mechanic
plainly; the others are its consequences. Tried on the engine (`research/R11_elements_on_the_engine.md`): yes, or what
is missing. "Rule" means it follows from how the engine works and was not run.

### Dissolve: some solids go into some liquids

| # | What is new | The puzzle | Tried |
|---|---|---|---|
| 1 | **A solid can go into a liquid** | Salt and water: make the solid disappear | yes |
| 2 | It depends on the solid | Two white powders, two cups of water: hand in the one that will not go | yes |
| 3 | It depends on the liquid | Chalk, with water and with acid: make it disappear | yes |
| 4 | No liquid takes everything | Salt, with oil, strong acid and water: only water, the mildest, takes it | yes |
| 5 | What dissolved is still there | Two clear cups, the same water in each: which one has the salt? A balance stands by | rule |
| 6 | It spreads evenly | Share one spoon of salt equally between two cups, with no balance | rule |
| 7 | Powder and stirring are quick, lumps are slow | Make a lump go before the bell | yes |

### Filter: paper holds a solid back

| # | What is new | The puzzle | Tried |
|---|---|---|---|
| 8 | **It parts a solid from a liquid** | Chalk in water: the chalk in one cup, clear water in another | yes |
| 9 | What is dissolved goes through | Blue water with black powder in it: hand in the blue, with no black | yes |
| 10 | Dissolve one solid, and a filter can part two | Salt and chalk mixed dry: hand in the chalk alone | in parts |
| 11 | The one you want solid chooses the liquid | Salt and iodine mixed dry: hand in the salt, still solid (oil, not water) | in parts |

### Saturation: a liquid holds only so much

| # | What is new | The puzzle | Tried |
|---|---|---|---|
| 12 | **Full, it takes no more** | Too much salt for one beaker of water: a second beaker takes the rest | yes |
| 13 | Each solid has its own limit | The same spoon of three solids, a cup of water each: which cup will not clear? | yes |
| 14 | Full of one, there is room for another | One cup of water, already full of salt: make the saltpetre go too | yes |
| 15 | A full liquid takes none of its own | Saltpetre mixed in your salt: wash it out and lose no salt | yes |

### Heated dissolve: heat makes room

| # | What is new | The puzzle | Tried |
|---|---|---|---|
| 16 | **Hot, it takes more** | Saltpetre that will not all go, and no more water | yes |
| 17 | Not for every solid | Two full cups, one with salt and one with saltpetre: which will the burner clear? | yes |
| 18 | Every temperature has its limit | Leave exactly a third of the solid undissolved: stop the heat in time | yes |
| 19 | Some solids go the other way | Slaked lime in clear water: get solid out of it by heating | yes |
| 20 | Dissolving can chill the water | Make cold water with no ice | yes |

### Cooled precipitation: cold gives it back

| # | What is new | The puzzle | Tried |
|---|---|---|---|
| 21 | **Cooled, the solid comes back** | A hot clear liquid with a few grains in it: hand in the solid | yes |
| 22 | Colder gives more | The room is not cold enough for the amount asked: an ice bath | not yet |
| 23 | With no grain to start on, nothing comes | It is cold, still clear, and should not be: get the solid out | yes |

## 3. Tests

Nothing new in any of them.

| | The problem | What it needs together | Tried |
|---|---|---|---|
| A (the user's) | Salt sits in strong acid, chalk sits in water, neither dissolving: dissolve both | Dissolve, filter: filter each, then give each the other's liquid | yes, through the filters |
| B | Salt, chalk and iodine in one powder: hand in the chalk alone, and the iodine with no salt in it | Dissolve, filter: oil first, then water | in parts |
| C | **Save the salt.** Salt, chalk and saltpetre in one powder, and only weak acid, which takes all three: hand in the salt, solid | Dissolve, filter, saturation: fill the acid with spare salt first, filter it, and it takes only the other two | yes: 5.6 g of 6 left; without the filling, none |
| D | Saltpetre and salt in one powder, one cup of water: hand in clean saltpetre | All five: dissolve hot, cool, a grain, filter | yes: 8.8 g of 18, no salt with it |

## 4. Notes

- **Salt and acid (A).** Salt stays solid only in strong acid (about 12 mol per kg of water: 1.91 g of 2 left). Weak
  acid dissolves it, which is what C is built on. Puzzle 4 shows the strong acid before A needs it.
- **Puzzle 21 needs its few grains.** With none, the engine gives 0.01 g back in an hour: that is puzzle 23.
- **The engine's filter leaves a solid dry and clean.** A real one stays wet with the liquid it was in, so "rinse it"
  is a consequence we cannot teach yet.
- **Boiling the water away** gets a dissolved solid back too. It is a mechanic of its own and is left out here; no
  puzzle above needs it.
- The benches are not written, and nobody has played one. Acids and bases, metals and the rest (the earlier chain's 6 to
  20, in this file's history) are to be cut this finely too, after these are judged.
