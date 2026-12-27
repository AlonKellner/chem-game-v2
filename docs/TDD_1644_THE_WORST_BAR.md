# Stage 1644: a safety goal is judged by its bar's worst, not its last

**Mends:** Stage 1551's claim that bare hands can no longer carry puzzle 2a's beaker. That claim was
false, and this stage says so plainly rather than quietly correcting it.

## How it was found, and why my own test could not find it

Watch PLAYED the puzzle, bare-handed, through `lab::Ui` on main, and read the GOALS. My test
(`test_burn.cpp:184`) held the beaker for a chosen 12 s and read the BAR it was built around. A test
that picks its own exposure and then checks the quantity the law was written for cannot discover that
four seconds is enough to reach the mark; it can only confirm the number I already believed.

| bare carry | the hands at set-down | 2a's three goals |
|---|---|---|
| 0.83 s | 88 % | all met |
| 1.5 s | 80 % | all met |
| 2 s | 74 % | all met |
| 3 s | 62 % | all met |
| 4 s | 51 % | all met |
| 6 s | 29 % | none met |
| 12 s | 0 % | none met -- **until 330 s of standing still took it to 55 %, and all three were met** |

Two defects, not one: the goal's old half was too loose for a real carry, and a bar that fills again
lets a burnt player pass by waiting.

## The law does not move

A one-second grip of 82 °C glass truly does little. Bending the burn to punish it would be exactly
the tuning the inbox forbade ("Do not tune a threshold to make the goal fail"). What was wrong is the
JUDGING, and the threshold (0.99, worded "no heat reaches the hands") is Puzzle's.

**It is a rule of the bench, never a claim of injury.** `data/burn.json` puts reversible injury at a
bar of 47 %; 0.99 is nowhere near it. The bench says "handle hot glass protected", and the words in
the hint, the explanation and the bench note all keep that line.

## Rule 1

A term whose quantity is one of the person's four bars (`hands`, `eyes`, `body`, `lungs`, §13.24) is
judged by **the worst that bar has read while the bench has been open**, not by its reading of the
moment. `GoalTerm::worst`, kept in `keep_worst` before the goals and spoils are judged, and saved
(since 1644) so a bench loaded from a save remembers.

**Only the person's bars.** A beaker lifted off its mark and put back is not a mistake remembered for
ever; "something reached the person" is.

## The data-only route was tried first, as the inbox asked, and does not fit

Four spoils, one per bar, at 0.99. They parse, they reach the view, and they fire. **But at 0.99 a
spoil fires on the first touch of the hot beaker**, and the spoilt card (Stage 1438) then covers the
screen mid-carry: the player cannot finish the puzzle, the goal strip is hidden, and even the safety
bars leave the accessibility tree -- the run's own failures were `item:spot_c` no longer readable and
`safety:hands` gone. So the general rule was needed, as the inbox's fallback anticipated. The spoils
were taken out again.

## A latent defect found on the way, and mended

`goal_holds` resolved a vessel first and returned false when there was none:

```cpp
const int i = g.item.empty() ? held_in(g.slot) : find(g.item);
if (i < 0 || g.terms.empty()) { return false; }
```

The person's four bars are not a vessel's property. So a goal or spoil naming no item and no slot
could **never hold**: a bench could declare "no heat reaches the hands" and be told nothing at all,
silently, for ever. With no item named, its terms are now read with no item, which is what the
person's own quantities want. Nothing in the data relied on the old behaviour -- every puzzle and
bench was checked, and the only itemless goals in the repository were the four spoils I had just
written.

## What the test does, and what 1551's did not

It plays 2a bare-handed at the walk's own pace -- the same 50 frames the gloved case walks, so the two
runs differ in the GEAR and not in how fast I chose to move -- reads the goals, then stands still for
400 s and reads them again. Bare-handed the hands read 89 % and the goals are unmet; after the wait
the bar is whole again and the goals are **still** unmet; gloved, they are met. It fails on main.

## What is left out, named

- **The 1 to 4 s carry still leaves the hands above 0.99 only because it does not touch them at all.**
  Rule 1 catches any dip. Whether 2a's task is long enough to be a fair test of the gear is Puzzle's
  question, not this stage's: at 82 °C a hold has to last over about 4 s before the bar falls far, and
  the inbox's answer was that 0.99 stands in for that.
- **The dead floor branch and the semi-infinite declaration from 1551's review are NOT in this stage.**
  They are real (confirmed: `wall_material` wants exactly three rings, so the `rings.size() > 1 ? 1 : 0`
  fallback cannot run) and they wait for the gloves-on-hot-benches stage.
