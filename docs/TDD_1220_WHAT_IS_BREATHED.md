# TDD 1220: what the air does to the person at the bench (Stage 1220)

The safety system's first stage (the user's item 50 in `docs/roadmap/Puzzle_Feedback.md`, puzzle system 13; the
design answered in the inbox's q1149, "Perfect, recommendations approved", and its order in q1171). GAME_SPEC §13.24.

| Phase | What | Status |
|---|---|---|
| 1220.1 | Each gas's exposure limits as NIOSH prints them (`data/breath.json`), documented and gated | Done |
| 1220.2 | `lab::breath`: the lungs' dose law and the room's share, pure | Done |
| 1220.3 | The lab breathes the room each step (`lab_safety.cpp`); the bars saved, said and knobbed | Done |
| 1220.4 | The two bars on the screen, and a person's test of them | Done |
| 1220.5 | The stop, its bench reset, the hood and the room's vent | The next stage (q1171: A) |

## What the user asked for

> we might have a "health bar", which can degrade when the air has dangerous chemicals, and repairs over time. It
> should act as if it's the lungs of a person ... we might want a room health bar and a personal health bar
> independently, because contaminating the air in the room is usually a failure as well

Answered in q1149, each recommendation approved: the lungs are a **dose** (not a line), what is breathed is the room's
air **plus the plume at the face** (the plume is T-SMELL-6's point read, the stage after this one), the room's bar is
its air now against the long-term limits, and the gear and the hood follow.

## The change

- **The limits are measured, not invented** (`data/breath.json`, `docs/DATA_SOURCES.md`): NIOSH's Pocket Guide, each
  gas's own page, for the four gases the lab makes that it gives limits for: ammonia, chlorine, sulfur dioxide,
  bromine. A gas with no limits of its own harms nothing; the bench says so and refuses nothing (the standing rule).
  Carbon dioxide and the burner's exhaust wait for the room's vent: a room that never changes its air would fail a
  long burn that a real room clears.
- **One law for every gas** (`lab/breath.hpp`, no special cases): over a gas's short-term limit the lungs' bar falls
  by how far over the air is, as a share of the way from that limit to the IDLH, over `empty_s`; under the long-term
  limits it fills over `recover_s`; between, it stands. Harms add; the filling does not, because they are one person's
  lungs. The room's bar is the additive mixture rule, each gas's share of its own long-term limit.
- **The lab breathes the room** each step (`Lab::Impl::breathe`, `lab_safety.cpp`), from the air cell's own amounts.
  The lungs' bar and the level each bar has spoken at are saved (`since(1220)`); the room's is worked out again from
  the air, so a loaded bench reads as the saved one did.
- **The screen** (`Ui::Impl::paint_safety`): two bars in the top bar past the reset button, green, amber under half,
  red under a fifth; `safety:lungs` and `safety:room` locate them.
- **The knob** `safety.air` (W5): off, nobody breathes, and both bars read full however foul the air is.

## Tests

- `measured: NIOSH's limits ... as its Pocket Guide prints them (Stage 1220)`: each gas's three values against the two
  lines its page prints, each limit in its own order, and that a gas with no limits (carbon dioxide, steam, oxygen) has
  none here.
- `breath.*` (in `test_breath_law.cpp`): the law itself — the whole bar in thirty seconds at any gas's own IDLH, twice as fast twice as far
  over, nothing under the short-term limit; filling whole in ten minutes under the long-term limits and no faster for
  many gases; standing between them; the room's shares adding.
- `breath.*` (in `test_breath.cpp`): a clean bench leaves both bars full and says nothing; ammonia boiled in the open empties the room's bar
  and takes the lungs with it, each warning said once; the knob off leaves both full while the same ammonia fills the
  room; a bench saved part way through opens with its lungs where they were.
- `breath.*` (in `test_breath_screen.cpp`): a person at the screen, sixty frames a second. At a clean bench both bars
  are painted whole and alike (228 px of 228). Beside an open beaker of ammonia solution the room's own is already
  224.55 px: a solution scents a room as soon as it stands in it, which is why the whole bar is read at a clean bench
  and not this one. Then the burner lit and the speed's slider pressed where it stands: 600 s of the lab's own time in
  the person's twenty (598x achieved), and the room's bar is painted away to nothing, never filling back on the way.

## Where the bars stand, and what the gate found

The gate found three more faults of this stage, none of which a test of mine could have:

- **The bars were laid over the clock and the recorder's buttons.** `recorder.2` and `recorder.4` recorded a click on
  `safety:room` that no player made: my panel (1016 to 1352) covered the notebook's button, the clock's text at 1120,
  "keeping" at 1220 and all three recorder buttons (1120 to 1432). The top bar is full -- pause 270, speed 380, check
  704, reset 916, notebook 1006 to 1110, the clock and the recorder to 1432, lights 1550, debug 1670, notices 1790 --
  and its one free place is 1436 to 1546. The bars stand there now, 110 px each, with "you" and "air" written in them.
- **The painted word was not said.** A fifth gate round: the tree holds the screen to saying every word it paints, and
  "you" is no word of "your lungs' health". The bars say "lungs" and "air", which the tree's own labels contain. That
  gap list, too, was left alone.
  **The place is provisional**: the design the user approved (q1149) showed wider bars with their words beside them, and
  there is no room for that in the top bar. Asked of the inbox.
- **The line above four fifths was never drawn.** The user asked for it in q1149 and I had missed it; it is drawn now,
  green, over the fill.
- **Neither bar had a name in the element tree** (`a11y_gaps.2`, `.3`, `.4`): they fell back to the words of their id,
  which the tree counts as unnamed. Each now carries its label ("your lungs' health", "the room's air") and its value
  ("62 % of itself, warned"), and their role is Region: a bar is read, not pressed. The gap list only ever falls, so
  nothing was added to it.
- `schema.4`: the save format's schema is a golden, and this stage's three saved fields had to be written into it
  (`make schema`).

## What the tests found

Three faults of this stage's own, each mended here:

- **The room's bar was kept as state**, so a bench saved while its air was foul opened with the bar full again. It is
  worked out from the air whenever it is shown (`Impl::breathed_air`); only the lungs' own worth is saved, because only
  that is a person's history and not the room's.
- **The knob reached the lungs alone**: with `safety.air` off the room's bar still emptied and the bench still called
  itself unsafe. It now reaches both.
- **The screen's test pressed the speed by name**, which focuses a stop without taking it, so its twenty seconds ran at
  1x and said nothing about the air. It presses where the slider stands, and holds the speed to 600x before it times
  anything.

Two names of mine were already main's and were written over: `test_safety.cpp` (the safety burner's, Stages 613 and
679) and `test_exposure.cpp` (the display's exposure, Stage 90). Both are given back as main has them, and this stage's
own are `test_breath.cpp`, `test_breath_law.cpp` and `test_breath_screen.cpp`, with `lab/breath.hpp` and
`data/breath.json`: the display already owns the word exposure (GAME_SPEC §12.2).

## Why the stop is not here

Measured first (inbox q1171): the room holds 1000 mol of air, so ammonia at its 25 ppm long-term limit is 0.43 g and
chlorine at 0.5 ppm is 35 mg. The ammine bench holds 1.2 mol of ammonia solution in an open beaker, and the alum play
and the complexes, hardness and lab benches hold these gases too. With no hood, no vent and no mask, a stop here would
end those experiments with nothing the player could do about it. So this stage shows the bars and says the warnings,
and the stop with its bench reset lands with the hood and the vent. The inbox's conditions for that stage: the room's
size and its air changes from a cited source, ammonia's evaporation held to a measured flux or Henry's law, and no
experiment that works today made impossible.

## Records

The digests made again on the runners over the whole catalogue (114 experiments): **one moves, `ammine`**, and in one
way only. Its bench stands an open beaker of ammonia solution in a room with no vent, so from step 23 the room's air
is under half of what it is worth and the bench says so: `warnings 0 -> 1 by the end` (15 readings, all of them that
one warning seen at the steps it stands through; the most 2.7e+03 of its resolution, which is the seconds it stands
for). Nothing else of the experiment moves: no amount, no temperature, no reading of its report. It is listed for the
user (`make approvals`, entry 266), and the record is made again here, to be approved after the land.

The experiment still runs to its end, as q1171 requires: the warning is said, nothing stops, and its answer is
unchanged.

`data/times.json`: made again over all 114 experiments (the Mac's), **no entry moved** — a step's breathing costs no
measurable time. No pace part of this stage's own, and no golden of any other kind moves.
