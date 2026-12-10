# TDD 401: fizz's frames, and a beam held through a change keeps its pixel's history

GAME_SPEC §12.2 (a pixel's history), §19 (the performance budget, R-GPU-5: 120 fps); the roadmap's T-GPU-5. After
Stage 377, fizz's waiting frames are the slowest of the census's eight (13.3 ms a player's frame, 91 % over 8.33
ms, TDD 377 §4.1). This stage asks where they go, takes the part that is safe, and then times every experiment again
to choose what comes next.

## 1. Fizz's waiting frames, pass by pass

`make pass-times` on the census's fizz play (`build/profile/plays347/census_fizz.json`), the governor off, origin/main
before Stage 377 landed against the branch with it, turn about, twice. Fizz's frames come in pairs:

| A frame of the pair | screen | corners | lean | full | apart | listed | jobs |
|---|---|---|---|---|---|---|---|
| the lab's step (odd) | 1.2 | 1.4 | 4.0 | 7.2 | 1.2 | 8,700–9,000 | 6,000–12,000 |
| the next (even) | 0.75 | 0.3 | 2.8 | 0.85 | 16.9 | 6,900–7,300 | 216,000–224,000 |

(One stretch of the branch's waiting frames, turn 1, frames 3,936 to 3,951; ms a frame.) The lab steps every other
frame. At a step, some 9,000 pixels have their beams read again in the full pass (7.2 ms); at the frame after, those
whose histories started again take their first corrections all at once (some 31 jobs each: 17 ms). Ungoverned, the
pair averages 18.6 ms a frame; with Stage 377 the mean is 18.85 → 18.58 ms (its median moves the other way, +1.4 ms:
the pairs are two frames of different kinds, and a median of their sums is not their mean).

A player's frames (the census, governed) alternate the same way: about 14.5 ms, then about 9. The CPU's part is under
2 ms. The 14.5 ms frame is the step's: its lean pass, its full pass reading 9,000 pixels again and the screen, none of
which the governor's budget of rays holds. The governor holds the frame after.

## 2. What changes at fizz's step

`chem_tool study retrace` on the CPU (every 8th pixel): at each step the flask's content tag moves (its heap of
malachite, drawn to a 1,024th of a pixel (Stage 347), shrinks by about that much a step as it dissolves), its
solution's rows (the solution turning blue) in half the steps, the balloon's size and the two bars beside it. Of the
pixels traced or read again a step, 85 % are the flask's lower part (x 992 to 1,216, y 416 to 576): beams whose rays
part, held through the change because it is off the rows they pass (Stage 248), and taken as traced: each starts its
pixel's history again.

The change is the picture's own (TDD 347 §6): a heap dissolving and a solution darkening, at the grain the study's
pictures hold bit for bit (a 64th of a pixel moved five pixels visibly there). Sparing the step's frame more is a
change of what the player sees: a budget of beams read again a frame, or coarser grains. The user's choice
(2026-12-10): the census of every experiment first (§4), then the largest group of frames over the budget.

## 3. The change

`optics_pixel.glsl` `beam_means`: a pixel whose kept beams are read, held through a change of what lies where they
look (Stage 248, its rays parting), keeps `beam_same`: its beams are its record's, and so its rays are where they
were. Then Stage 377's rule decides in `step_pixel`: its history is kept only where its estimate came out bit for bit
as it was and what its corrections found beyond it is under 1 on the eye metric. Else it starts again, as before.

What a held beam's record holds makes this the safer case of Stage 377's: its corrections' rows are in its record,
and it is held only because the change is off them, with a margin beside them.

The CPU's census (every 8th pixel, the census play's waiting, a frame), the rule as Stage 377 landed it (on the
runners) against this:

| Experiment | restarted | pixels corrected | corrections | full pass |
|---|---|---|---|---|
| thermometer | 32.1 → 19.8 | 52 → 35 | 1,757 → 1,335 | 82 → 65 |
| fizz | 66.9 → 60.0 | 64 → 57 | 1,629 → 1,602 | 128 → 123 |
| charles | 34.7 → 33.3 | 48 → 46 | 1,392 → 1,374 | 133 → 131 |

Thermometer's restarts are its water's surface (TDD 377 §7), whose beams part: a third fewer of them start again.
Fizz's flask starts again as it did: its colour changes at each step, and its estimate with it.

## 4. Every experiment on the GPU

(to come: `tools/census.py` over the 77 experiments, governed, with this stage's source)

## 5. Tests and the picture

- `make pass-ab BASE=origin/main PICTURE=1` (13 plays, 228 marks, double and single precision): no pixel visible, 750
  over 1 on the eye metric, the worst 6.6. The work 0.989 to 1.0 of main's instructions.
- The truth judges where the two stand apart (`study pass --against <377's dump> --truth`; tubes, bench, iodide,
  layers, free; double): of the pixels over 1, 229 are nearer the truth with this stage, 146 with Stage 377's. Those
  visible from the truth are 54 in both: the tubes' (TDD 347 §6's open item), as many on either side.
- On the runners, `rekey*`, `ghost*`, `kept*`, `parted*`, `lean*`: Stage 77's ghost holds (none of the bath's 2,880
  pixels visibly apart from the truth, the worst 4.3); Stage 377's case (`test_rekey.cpp`) has 5,830 histories started
  again for 11,198 beams traced again (9,346 with Stage 377): held now under 60 %.
- **Stage 33's picture with none kept** (`test_kept.cpp`, "through the play"): it held the picture with beams kept to
  the picture with none kept, value for value. Stage 248 kept that by starting again the history of a beam held
  through a change, its rays parting, as one traced afresh would. Keeping it gives that up: 368 of the play's samples
  are not the same bits, 54 over 1 on the eye metric, the worst 1.9 (the noise between two histories of one
  estimate). The case holds them now under half of what is visible (4); O12 (a kept beam is the beam traced afresh)
  holds as it was.

## 6. Records

No session's, experiment's or verification's record moves: the per-pixel source changes no simulation.

## 7. Open

- **The step's frame in fizz** (§2): what is left is the picture's own change; a budget of beams read again a frame
  and coarser grains are the user's call, after the census.

## 8. Phases

| Phase | What | State |
|---|---|---|
| 401.1 | Fizz's waiting frames pass by pass; what changes at its step | done (§1, §2) |
| 401.2 | A beam held through a change keeps its history by Stage 377's rule; the CPU's census; the picture | done (§3, §5) |
| 401.3 | The census of every experiment on the GPU | |
| 401.4 | The user's look | |
