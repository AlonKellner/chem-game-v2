# TDD 97: Glass tubing on the bench (Stage 97)

## The request

The user (2026-11-28): "Tubing should be a vessel, with layers and all the related simulated expectations from any
other vessel", along any path, moved by the pressures at its ends, "so situations like siphoning will work as
expected", drawn as bent cylinders. Stage 95 gave the core a tube, Stage 96 its picture (sections, layers, bridges,
by the user's rules of 2026-11-29: GAME_SPEC §12.3, "Tubing layers"). This stage puts it on the bench: the lab lays
one by a command, the screen by clicks, and a siphon runs between two beakers.

GAME_SPEC §13, "Glass tubing" is the design. This document holds what was decided on the way, what was found, and
what is left.

## Decisions (this session's, for the user to judge at the sign-off, unless marked the user's)

- **An end is where it lies** (not a port chosen from a list): an end within a vessel's hollow, whose tubing goes up
  out of the mouth, is in that vessel at its own height (Stage 94's port); any other is open to the room. So a dip
  tube's depth is where it was laid, and nothing about an end is refused. The plan had ports on a vessel (a mouth, a
  side arm, a nozzle); no glassware has a side arm, and a mouth's port is this.
- **Ends follow the bench**: a vessel taken from under an end leaves it open to the room, one put under it takes
  it. The plan had "an item joined by glass cannot be moved alone"; this refuses nothing (the user's standing wish:
  unusual setups have a meaning rather than a refusal) and the tubing stays where it was laid, as on a clamp.
- **What closes a mouth stays tight about a tubing** (a stopper bored for it; a syringe on the mouth beside it).
  With it a siphon is started as on a real bench: by suction on the receiving vessel.
- **The picture's depth is the picture's alone**: the core's tube keeps the plane's path whatever layer the tubing
  is drawn in (a tubing's layer changes when another is laid over it; a tube's path does not change). A bridge's
  slant adds to the drawn length, not to the tube's (§20).
- **Layers** (the user's rules; the order is this session's): in the order laid, the lowest tubing layer (2 to 5)
  not held by a tubing laid before that it lies over; one that lies over no vessel and no tubing is in the placed
  layer (the user's optimisation). What is in hand (layer 1) is behind every tubing layer.
- **A bridge** runs 3 cm along the tube for each layer crossed (the tubes' scene's slant, which the user saw), from
  the vessel's rim, through a bend where the run is short; its far end comes to a point of the path where one is
  near.
- **No step-aside in depth, no bridges over crossings** (the plan's): replaced by the user's layers.

## Phases

| Phase | What | State |
|---|---|---|
| 97.1 | The spec (§13, Glass tubing); the core's `part_tube`, `retire_tube`, `adopt_tube` (a tube parted from a frozen vessel, taken off, made again from a save) | Done |
| 97.2 | `lab/tubing.hpp`: an end's vessel, a path crossing itself, the layers, the picture's path with its bridges | Done |
| 97.3 | The lab: `tubing`, `untube {tubing}`; ends that follow the bench; the view and the report; save, load, digest; a siphon by commands (`test_tubing.cpp`: started empty it stands; started by suction on the lower beaker it runs at 4 mL/s to the higher one's heel, 31.50 mL of 31.50; two on a level come level to the microlitre; saved and loaded as it runs, digest for digest) | Done |
| 97.4 | The scene: sections, layers and bridges from the lab's tubings (`Ui::compose`), at the glassware's scale (`OpticsRoom::px_per_cm`); the pass's rays the truth's over each beaker and the stretch between, in the placed layer, with bridges, and with water in it (O9, `test_tubing.cpp`) | Done |
| 97.5 | The screen: "glass tubing" in the parts' drawer, laid by clicks, taken back, given up, taken off; `Ui::locate`; a person-paced test | Done |
| 97.6 | The `siphon` experiment, its bench and tutorial; followed strict, played at a person's pace, followed free (`test_tubing.cpp`: 36 mL left in the higher beaker, 108 mL over, every total unchanged); a vessel's `tubes`, a quantity for its check; a spill's notice | Done; on the GPU (`make pass-cost PLAY=data/plays/siphon.json`, 2026-11-30, the M3 Pro): laid and settled, the frame's floor (6.9 ms); while it is started and runs, 13 to 22 ms a frame |
| 97.7 | §20's row, CHANGELOG, `docs/ARCHITECTURE.md`; main merged (Stages 116, 119); `make gates` (2026-11-30: every gate, 1555 s); main merged again (Stage 120: the lab in units, this stage's blocks carried over; the commit gate); the user's eye and sign-off | Done; signed off by the user (2026-11-30): "Approved, merge and proceed" |

## Found

- **A siphon in the placed layer was one complex of five bodies** (the two beakers, each one's tube, the stretch
  between), and a complex traces four (Stage 114): the lower beaker's tube was left out of it and drawn as if it
  stood alone. Neighbouring sections of one tube always touch at their cut, and touching made them one complex. Now
  a vessel's tube joins its vessel's complex alone, and is cut a centimetre over the rim, so that the stretch that
  goes on is clear of the vessel's rectangle: two complexes of two and the stretch by itself. Across the cut the
  tube goes on as it is (a flat face seen edge on); Stage 96's scenes are as they were (their bridges lie over
  their beakers' rectangles).
- **A tube's path was drawn at the wall's scale** (`wall_px / 20`: 14.2 px a centimetre), the bench's glassware at
  its own (11.75, since Stage 71): the room now says the scale a tube is drawn at (`OpticsRoom::px_per_cm`; none:
  the wall's, as the tubes' scene has it).

## Open

- While the siphon runs the pass costs 13 to 22 ms a frame on the GPU (its slugs move, its sections are read
  again): over a 60 Hz frame at times. Settled, nothing.
- The full gates' step cost read +27.5 % "against main's at 037eb4e": that baseline is main before Stage 116,
  which this branch has merged; the demo it measures holds no tubing. Not measured apart.
- A syringe on a beaker's mouth is drawn on the beaker's axis: a tubing laid down the axis is drawn through it.
- A tubing's end on a syringe's nozzle, or on a side arm (no glassware has one): a manometer on a syringe waits for it.
- Gas collected over water needs a vessel turned over in a trough (the plan's fourth experiment): not here.
- The wall's own heat: a slug takes heat along the tube and from what crosses, none through its glass.
- A tubing in a vessel that stands in another vessel is in the outer one.
- A laid tubing is not moved: taken off and laid again.
- The button is in the parts' drawer, not among a bench's supplies (a supply is an item with a picture captured
  ahead; a tubing is laid, not carried).
- Under a strict tutorial a laid tubing is not chosen by a click (its step asks for its gestures by name).
- Two tubings with bridges into one vessel are a complex of five (the vessel, two tubes, two bridges' feet): the
  fifth is drawn alone. Tall glassware drawn smaller than it is (a burette) has its hollow where the lab says, not
  where it is drawn.
