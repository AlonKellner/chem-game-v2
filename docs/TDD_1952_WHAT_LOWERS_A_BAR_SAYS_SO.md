# TDD 1952: what would lower a bar says so before the lift

The user, 2027-01-02, of the red line over a hot beaker (Stage 1888): "I LOVE IT! I want the same with anything which could cause a health bar
to deteriorate, including the caution bar. Then we can remove the "dangerous" word from the acid beaker, it would just show as a red danger
warning, just like hot vessels."

And, the same day at 16:32Z: "When a safety equipment is not on, health bar warning labels should be always visible, even without hovering. There should also be red outlines for those
vessels which are dangerous to health bars. After wearing the safety equipment, the red outlines should be gone, and the warning labels should be only visible on focus."

## The rule

One, read from what the bars themselves take, with no list of things (`Lab::Impl::carry_warns`): dressed as the person is, would carrying this for three
seconds take a hundredth or more of a bar? (Stage 1888's own two numbers.) By each hazard a line, red, under the title:

| Hazard | Bars it takes from | It says |
|---|---|---|
| a wall hot enough to burn | hands; caution where the bench puts out gloves | "hot: it burns bare hands" (Stage 1888's) |
| a liquid of pH 2 or less, 11.5 or more (UN GHS 3.2.2.5) | caution, where the bench puts out the gear it asks | "corrosive: it burns skin and eyes" (GHS H314) |

Both at once stand one under the other. 
| The gear its hazard asks | The line | The red outline |
|---|---|---|
| any piece of it off | always there, pointed at or not | there |
| all of it on | only while the pointer rests on the vessel (or on the line) | gone |

"What it would take" is asked twice of the same law, dressed as the person is (`burns_bare`, `corrodes_bare`) and with nothing worn (`burns_ungeared`, `corrodes_ungeared`): the second is what
the gear is keeping from a bar. Only what stands on the bench, is held, or is in hand says so; a cabinet's, an outbox's and the trash's things do not until they are pointed at.
`held_caution` (Stage 1874) and the words read the same `hold_takes`, so they cannot disagree: a test carries each beaker of "Carry it safely" three
seconds and holds that a bar fell exactly where a line was said.

"Carry it safely" calls its beaker "acid" and no longer "acid, dangerous", in this same stage.

The pointer on a line points at the gear (Stage 1957), each line at its own hazard's (`burn::guards`): the hot one at the gloves, the corrosive one at the gloves, the coat and the goggles.
A line too long to stand between its vessel's middle and the bars beside it moves aside: the corrosive one's last letters stood under the volume bar. So does a neighbour's, where the bars of the one pointed at stand over it: the hot beaker's words were half under the acid's. It goes only as far as it still stands over its own vessel (on a crowded bench it went on over the next cup, and would be read as that one's); a vessel all behind the bars keeps its words there with it while the pointer is on its neighbour.

## The red outline, beside the mouse's

It is the mouse outline's own ring (Stage 1749: the silhouette grown), red, 3 px, and it starts where the white one and its dark edge end. So with the pointer on an acid both are read at once:
white inside, red outside. It is about the vessel alone, not about all that stands joined to it. It eases in and out as the white one does (SM1), and one too dear to build in a frame
(a big vessel in a close view) eases away by the white one's own limit; the line over it stays.

## In a crowd

- A line counts as part of its title where titles step up clear of one another. A thing with no title steps its own line up.
- It is written whole where the whole covers no other title, no label, no goal and no other line written whole: of equal neighbours too close to be whole, none is. Else its first word stands alone, "hot" or "corrosive", and it is written whole under the pointer. The one fades
  out before the other comes, and the line's width goes with them.
- Under the pointer a line stays where it is (Stage 1957), and is drawn over its neighbours.

A test opens every puzzle with no gear on and holds that no line covers a title, a label, a goal or another line.

## A secret is not told

Whether a clear liquid is an acid is what some puzzles ask. Where a bench is secret and a vessel keeps its contents or its pH, or where the bench withholds pH, no
line says "corrosive" until it is solved, and nothing outlines it: the outline is drawn from the same two flags. That its glass is hot is told: a hand over it feels that. The test opens every puzzle with a secret, puts
all four pieces of gear on its bench (none has any today), and holds that no vessel that keeps its contents is told; beside it the same bench with no secret, to
count how many would be.

## What it does not say

- **The air.** The lungs' bar falls by what the room's air holds, not by what a hand holds: nothing is taken from it by carrying a vessel, so no vessel says so.
  A line on a vessel that gives off a harmful gas would need each vessel's own share of the air, which the lab does not keep.
- **Eyes and body.** Nothing takes from these two bars yet (they wait for a splash).
- **A bench that asks no gear.** The user's rule is "vessels which are dangerous to health bars", and there an acid in the hand takes from no bar: nothing is said of it and nothing outlines it (the inbox, 2590).
  Three puzzles ask gear today, and their corrosives say so: "Carry it safely", `base_leaves` and `ammonia_keeps_copper`. A hot wall burns the hands anywhere, and says so on every bench.

## Main's tests changed

`test_puzzle_2a` (two sentences) and `test_worn_throughout_1708` (one): the beaker's name in what is said at the lift and the put-down, "acid, dangerous" then, "acid" now.
`test_gear_always_1957`, "White, and white" (one line): with the gloves on, the pointer on the hot cup found no words; by the user's later ones (16:32Z) it finds them there, and none once it is on another thing.
