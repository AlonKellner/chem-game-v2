# TDD 1856: A white porcelain evaporating dish (Stage 1856)

GAME_SPEC §6 "Glass that cracks", §13 "An evaporating dish". The user, 2027-01-01: "Still too easy to accidentally crack
the dish. When will we have a reliable ceramic drying dish?" The Judge, 2027-01-02: answer B (the film's heat by a sourced
law in this stage; the puzzles keep their quartz dish until the porcelain one holds at a player's pace at any valve).

## 1. What there is

- `evaporating_dish`: Marienfeld 6830408, 86 mm by 33 mm, 93 mL, 2.5 mm of porcelain, 54 g; in the supplies and the free lab.
- Its wall is white: it gives back 0.90 of the light it stops, lit as a powder is. (First built times
  the dim room in front that glass mirrors, 0.3: the still showed a dark grey dish.)
- A wall hotter than `T* + (T* − T_w) e_w / e_m` (T* 586.4 K) is not wetted by water: no sudden contact until it has cooled
  to there, when it counts in full.
- Water so held off takes a steam film's heat (Bromley's law with a plate's length), not a pool's.

## 2. What it holds: the trials

Before the film's law (the contact's limit alone), cold portions at 20 °C:

| Trial | Result |
|---|---|
| 2 mL boiled 90 s, then 2 mL each 60 s, valve 0.05 | nothing warned |
| the same, valve 0.10, 0.15, 0.20 | holds, at most 62 %, 80 %, 92 % |
| the same, valve 0.30, 0.65, 1.0 | cracks at 210, 90, 90 s |
| 10 min at full flame, off for 0, 30, 60 s, then 5 mL | cracks (683, 516, 428 °C) |
| the same, off for 120, 180, 300 s | holds, at 99 %, 76 %, 50 % |
| the Judge's s1, s2, s3 | cracks (636, 684, 636 °C) |

Those ran with the burner's air as it came, a sooty yellow flame at a small valve. With its air open, at the same pace:
valve 0.15 and 0.20 crack at the third portion (346 and 375 °C), 0.10 strikes back. So no small flame keeps the dish.

The burner's heat is calibrated with its wire gauze (GAME_SPEC §13, the tripod), so these are on a gauze.

With the film's law (the air as it came, and open, the same unless said):

| Trial | Result |
|---|---|
| a player's pace, every valve | as before it, to the degree and the per cent: these dishes stand under 450 °C, where water wets |
| 10 min at full flame, off for 0 s, then 5 mL | cracks 22 s after the pour, as it cools (before: 0.4 s) |
| off for 30 s | cracks 8 s after (before: 0.5 s) |
| off for 60 s | cracks at once (428 °C: it wets) |
| off for 120, 180, 300 s | holds, as before |
| the Judge's s1, s3 | crack 2.2 and 2.4 s after the pour (before: 0.4 s) |
| the Judge's s2 | holds: no strain warned (before: cracks) |
| a dry glass beaker and flask, 3 min at full flame, then 20 mL | crack at once, at their walls |

The puzzles keep their quartz dish (the Judge, 2027-01-02): this one cracks at a player's pace, and in "A little tells
all" the player must see whether anything stays, where a thin layer of white salt does not show on white porcelain. That
is true to life, and no optics are changed for it.

All of these stand on Stage 1839's flame, which heats the wall as well as the floor: it was merged here before the first
trial, and the 26 trials run again with 1839 as of 18068d6841 gave the same cracks, warnings and times. So did they
on the merge with main of 2027-01-02 10:12Z, whose Stage 1876 changed the heat solve.

So the film's law mends what was wrong (a shock through a film of steam) and does not make the dish safe: between some
320 and 450 °C cold water wets it and cracks it.

## 3. Left as it was

- A pour in the first instant of an opened bench meets a wall not yet read, so its sudden contact is not counted (Stage
  714's onset is a change against the last read). Only a bench opened with a hot vessel can show it; the tests wait a second.
- No transition boiling between the film and the wetted wall. No spout is drawn.

## 4. Tests

`test_evaporating_dish.cpp`: the maker's size; the limit, recomputed; the film's law by hand; cold water at 250, 350, 500
and 650 °C; the wall's white. Trials by `chem_tool run`, above.

## 5. The shader's budget

Four lines more (`tools/shader_budget.json`): the row's place, the wall's white in `Warm`, read in `heat_place`, none in
`spot_none`. `code_lines` 11115 to 11119; written out, `step_pixel` 422815 to 422897, `relay_step` 71840 to 71850,
`corner_step` 55869 to 55875. No function, no thread global.

## 6. What a frame costs

The same play with the quartz dish and with this one (`make pass-cost`, this Mac's GPU, three runs each on this branch, the
median of 120 frames): the close view, salt boiled dry, 79.3, 79.3 and 77.9 ms with quartz, 22.7, 23.0 and 23.0 ms with
porcelain. Every other moment is 3.9 to 5.7 ms with either. So the white is not dearer. The quartz dish's
close view was as slow before this stage (77.1, 79.3, 76.2 ms on its base): told to Speed.

## 7. Records

The dish stands on the free lab's bench (`data/benches/lab.json`), which the demo is played on: `bench/verify/demo.jsonl` is made
again, its 51 digests new, none of its 3174 readings moved and no step's count changed. No other record starts from that bench.
