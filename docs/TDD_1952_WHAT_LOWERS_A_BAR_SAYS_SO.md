# TDD 1952: what would lower a bar says so before the lift

The user, 2027-01-02, of the red line over a hot beaker (Stage 1888): "I LOVE IT! I want the same with anything which could cause a health bar
to deteriorate, including the caution bar. Then we can remove the "dangerous" word from the acid beaker, it would just show as a red danger
warning, just like hot vessels."

## The rule

One, read from what the bars themselves take, with no list of things (`Lab::Impl::carry_warns`): dressed as the person is, would carrying this for three
seconds take a hundredth or more of a bar? (Stage 1888's own two numbers.) By each hazard a line, red, under the title while the pointer rests on the thing:

| Hazard | Bars it takes from | It says |
|---|---|---|
| a wall hot enough to burn | hands; caution where the bench puts out gloves | "hot: it burns bare hands" (Stage 1888's) |
| a liquid of pH 2 or less, 11.5 or more (UN GHS 3.2.2.5) | caution, where the bench puts out the gear it asks | "corrosive: it burns skin and eyes" (GHS H314) |

Both at once stand one under the other. A line goes once all that its hazard asks is worn, and comes back with any piece of it taken off.
`held_caution` (Stage 1874) and the words read the same `hold_takes`, so they cannot disagree: a test carries each beaker of "Carry it safely" three
seconds and holds that a bar fell exactly where a line was said.

"Carry it safely" calls its beaker "acid" and no longer "acid, dangerous", in this same stage.

The pointer on a line points at the gear (Stage 1957), each line at its own hazard's (`burn::guards`): the hot one at the gloves, the corrosive one at the gloves, the coat and the goggles.
A line too long to stand between its vessel's middle and the bars beside it moves aside: the corrosive one's last letters stood under the volume bar.

## A secret is not told

Whether a clear liquid is an acid is what some puzzles ask. Where a bench is secret and a vessel keeps its contents or its pH, or where the bench withholds pH, no
line says "corrosive" until it is solved. That its glass is hot is told: a hand over it feels that. The test opens every puzzle with a secret, puts
all four pieces of gear on its bench (none has any today), and holds that no vessel that keeps its contents is told; beside it the same bench with no secret, to
count how many would be.

## What it does not say

- **The air.** The lungs' bar falls by what the room's air holds, not by what a hand holds: nothing is taken from it by carrying a vessel, so no vessel says so.
  A line on a vessel that gives off a harmful gas would need each vessel's own share of the air, which the lab does not keep.
- **Eyes and body.** Nothing takes from these two bars yet (they wait for a splash).
- **A bench with no gear.** There a corrosive takes from no bar, so nothing is said of it; a hot wall burns the hands anywhere, and says so.

## Main's tests changed

`test_puzzle_2a` (two sentences) and `test_worn_throughout_1708` (one): the beaker's name in what is said at the lift and the put-down, "acid, dangerous" then, "acid" now.
