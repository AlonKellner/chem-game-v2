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

`tools/census.py` over the 77 experiments, a player's frames (governed), this stage's source with §3's change
(2026-12-10, 15:27 to 17:55; any other Godot window waited out, a run it overlapped run again):

| | frames | over 8.33 ms | of them, the CPU's part alone over |
|---|---|---|---|
| all | 815,302 | 29 % (Stage 311: 34 %) | 1 % |
| opening | 11,550 | 37 % | 2 % |
| acting | 432,274 | 17 % | 0 % |
| waiting | 371,478 | 42 % | 1 % |

The frames over the budget, by experiment and mark, the most first: dumas' waiting (9,791), fizz's (9,694), molar
volume's (8,794), thermometer's (8,247), solubility's (8,187), charles' (7,323), activity series' (7,241), combustion
ideal's (7,069), ammine's (7,056), hydrogen volume's (6,649), ksp's (6,112). The first 20 rows hold half of all.

Two groups:

- **The GPU's**, where what is drawn changes at every step (dumas, fizz, molar volume, thermometer, solubility,
  charles, combustion ideal, hydrogen volume, mixtures): their CPU part is 1 to 3 ms; their frames are the pass's.
- **The CPU's composing**, back over what Stage 312 left: in their waiting, composing the scene is 4 to 7 ms a frame
  in eleven experiments (activity series 5.4, ammine 5.2, ksp 6.4, vinegar 4.7, hardness 4.2, antacid 4.4, redox
  titration 7.1, carbonate curve 4.7, conductivity 5.8, flames 5.2, titration 4.4), where Stage 312's census had 2 to
  3 (ksp 3.0, redox titration 2.3, vinegar 2.2, titration 2.0). Their frames grew with it (ksp's waiting 9.3 → 11.3
  ms, redox titration's 7.9 → 10.3). §5.

## 5. Composing a frame again: a vessel's print made at every frame

Bisected on GitHub's runners (`remote.py cmd`, a runner a commit: chem_tool built at each of main's merges since
Stage 312 and `chem_tool study compose` on redox titration's and ksp's census plays, 30 s of the person). Mean ms of
composing a person's acting frame, the host's clock (Linux runners: one runner's speed from another's differs by
some 0.3 ms):

| Main at | redox titration | ksp |
|---|---|---|
| Stage 312 (a982e28a) | 1.1 | 1.5 |
| 265, 349, 351, 353, 360, 340, 350 | 0.7 to 1.3 | 1.1 to 1.8 |
| **Stage 345** (35137a88) | **3.0** | **2.9** |
| 342, 341, 347, 319, 362, 380, 370, 383 | 2.7 to 3.8 | 2.7 to 3.7 |
| 381, 369, 386 | 3.6 to 4.0 | 3.8 to 3.9 |
| this stage | 1.2 | 1.8 |

Stage 345 (a vessel's print: its graduations and their numbers on the glass) made every graduated piece's print
(`print::strokes`: each mark's place on the glass's outline, each number's digits) at every frame of composing. A
titration's burette has fifty marks. The strokes in the piece's own frame depend only on the piece (`glass::find`'s,
the table's for the program's life) and its print's scale: `ui_compose.cpp` keeps them by those (`print_cm`), and
only their place on the screen is made at a frame. The same strokes, the same scene: no picture moves.

On this Mac (`chem_tool study compose`, instructions, redox titration's 30 s play): composing a frame 30.1 → 18.3
million instructions (acting 21.0 → 10.8, waiting 46.2 → 31.3).

The eleven on the GPU again (`tools/census.py --only`, governed, 2026-12-10 19:27 to 20:05, this stage with main's
Stages 387 and 402 merged; a window that opened during redox titration's run stopped it, and it was run again). Every
frame of each, the opening, acting and waiting together; composing is the mean of all its frames:

| | frames | over 8.33 ms, §4 → now | the CPU's part alone over | composing, ms |
|---|---|---|---|---|
| activity series | 14,550 | 61 → 61 % | 1,554 → 125 | 4.24 → 2.85 |
| ammine | 14,550 | 62 → 61 % | 94 → 22 | 4.06 → 2.55 |
| ksp | 14,550 | 55 → 46 % | 775 → 37 | 5.39 → 2.83 |
| vinegar | 14,550 | 44 → 38 % | 25 → 7 | 3.85 → 2.11 |
| hardness | 14,550 | 41 → 18 % | 32 → 9 | 3.79 → 1.76 |
| antacid | 14,550 | 37 → 27 % | 26 → 8 | 3.79 → 1.95 |
| redox titration | 14,550 | 40 → 27 % | 2,116 → 53 | 5.61 → 1.91 |
| carbonate curve | 13,052 | 53 → 26 % | 41 → 5 | 3.50 → 1.59 |
| conductivity | 13,834 | 39 → 26 % | 300 → 20 | 4.07 → 1.66 |
| flames | 14,550 | 26 → 23 % | 83 → 17 | 4.12 → 3.11 |
| titration | 9,166 | 39 → 29 % | 21 → 8 | 3.52 → 1.77 |
| all eleven | 152,452 | 45 → 35 % | 5,067 → 311 | |

Composing is back to about Stage 312's (1.6 to 2.9 ms). Activity series and ammine hold their frames over: what is
left there is the pass's (their frames' CPU part now under the budget but for 125 and 22). Flames' composing, 3.1 ms,
is its spectroscopes' screens, drawn again at each call (TDD 312).

## 6. Tests and the picture

- `test_rekey.cpp`, "a vessel's print is made once for its piece" (Stage 401): redox titration's census play, 240
  frames of the person composed: 15 prints made by the first, none after (`print::strokes_made`).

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
- The print's commit gate ran with `CHEM_PACE_CPU=off` (297 entries, all passed): the machine that afternoon ran some
  4.5 times slower a CPU second, and nine `pace_*` entries missed their CPU floor with Stage 377's own `chem_tool`
  too (pace_divider 13.5 against 13.9), so the misses were the machine's, not the change's. Their steps' floors held.

## 7. Records

No session's, experiment's or verification's record moves: the per-pixel source changes no simulation.

## 8. Open

- **The step's frame in fizz** (§2): what is left is the picture's own change; a budget of beams read again a frame
  and coarser grains are the user's call.
- **The GPU's group** (§4): dumas, fizz, molar volume, thermometer, solubility, charles, and now activity series
  and ammine (§5): the next stage's question.

## 9. Phases

| Phase | What | State |
|---|---|---|
| 401.1 | Fizz's waiting frames pass by pass; what changes at its step | done (§1, §2) |
| 401.2 | A beam held through a change keeps its history by Stage 377's rule; the CPU's census; the picture | done (§3, §6) |
| 401.3 | The census of every experiment on the GPU | done (§4) |
| 401.4 | Composing's regression bisected (Stage 345's print at every frame); each piece's print made once | done (§5) |
| 401.5 | The composing experiments' census again on the GPU | done (§5: over 45 → 35 %, the CPU alone over 5,067 → 311) |
| 401.6 | The user's look | |
