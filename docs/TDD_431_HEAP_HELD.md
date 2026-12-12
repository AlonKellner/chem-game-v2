# TDD 431: a dissolving heap drawn as it was until it has moved a 64th of a pixel

GAME_SPEC §19 (the performance budget, R-GPU-5: 120 fps), §12.2 (what lies in a vessel, its content tag and the rows
it changed); the roadmap's T-GPU-5. The census after Stages 412 and 422 (on main with 352): fizz the slowest of every
experiment, 13.2 ms a frame, 92 % of its frames over 8.33 ms, its CPU's part under 1 ms.

## 1. What fizz's waiting traces again

`chem_tool study retrace` (every 8th pixel), fizz's census play, 40 s of the screen, its waiting (4,001 frames):

| | read | full pass | traced again | restarted | corrections |
|---|---|---|---|---|---|
| before | 584.6 | 65.2 | 65.2 | 60.0 | 1,602 |
| the heap held | 494.7 | 18.3 | 17.9 | 27.0 | 1,346 |

Every beam fizz's waiting traced again was traced for its rows: what lies in the flask changed on rows its rays pass.
The flask's content tag changed at every step of the lab (2,011 of 2,011 of the study's frames): its malachite heap
(`FORM` w, its height; `MORE` z, its foot's radius) dissolves in the acid by some 1/800 of a pixel a step, drawn to a
1,024th (Stage 347), so it was drawn anew at every step; and a heap that moves changes the rows from the flask's floor
to its top (Stage 174: its slope crosses them all). Every pixel whose rays pass the flask's lowest 36 rows was traced
again a step, some 4,000.

Two things that moved at every step too were not it:

- **The balloon's retort stand.** A thing held on a vessel's mouth (fizz's balloon) is drawn with a stand whose clamp
  grips it a third of the way down and reaches to its middle (`ui_compose.cpp`); as the balloon fills, its top rises,
  and the rod and the clamp follow it at every step (bodies 27 and 28). The stand held where it was (a temporary
  switch): the same 65.2 traced a frame. Not changed.
- **Stage 281's guard.** The study told these beams as traced with their record held ("held" 55.1 of 65.2): a step
  reads a pixel's beam twice where its content changed (its fixed estimate, then its frame's batch), and the study
  kept the last read's reason, the second read's, which found the record the first had just written. Each traced
  beam's reasons in order (a temporary record): held, rows, held. TDD 347 §6 read fizz's as the guard's on that.
  Now a step's later "held" leaves its first read's reason (`optics_pixel_host.inc`, `OPTICS_KEEP_HOOK`).

## 2. The change

`optics_compose` keeps which bodies drew a heap (`OpticsScene::heaped`). A heap whose height and foot have both moved
less than a 64th of a pixel since the scene before (the body found as it was by its id, Stage 347) is drawn as the scene
before drew it, before its tags are made: a dissolving heap is drawn anew once it has moved a 64th, and then where it
is. A heap that stands is drawn as it is, to the bit, as before; a heap new to the scene, or one whose vessel was not
in the scene before, too. A 64th of a pixel is the grain Stage 33 draws a vessel's level, vortex and sediment to.

Stage 347 tried a 64th as a grid (the heap rounded to it): a heap that stands moved, by up to a 128th, and the study's
plays' pictures with it (653 pixels over 1 on the eye metric, 5 visible). A hold moves no heap that stands.

## 3. What it does

On the CPU (the study, §1): fizz's waiting traces 17.9 sampled pixels a frame again (65.2), restarts 27.0 (60.0); the
flask's content tag changes in 566 of its 2,011 frames, its heap in 401.

On the GPU, fizz's census play to 60 s of the screen (`make pass-times SECONDS=60`, Stage 429), its waiting's 6,401
frames, the hold off and on by temporary switches in one build, turn about. Each pass ended and waited for, the
governor off (ms a frame, the mark's median):

| | screen | corners | lean | full | apart | sum | listed |
|---|---|---|---|---|---|---|---|
| the hold off | 1.08 | 1.33 | 3.94 | 6.65 | 4.48 | 19.08 | 4,243 |
| held to a 64th | 1.08 | 0.31 | 0.78 | 0.42 | 10.24 | 15.01 | 1,112 |

The passes that trace (corners, lean, full) come from 11.9 ms to 1.5: what is left is the corrections' pass, which the
governor holds. Governed (a player's frames, `GOVERNED=1`, two turns of three):

| | mean ms | frames over 8.33 | the rays' budget: median, at the ceiling |
|---|---|---|---|
| the hold off | 12.54 / 12.65 | 96 / 97 % | 165k / 167k, 3 % |
| held to a 64th (kept) | 10.30 / 9.77 | 60 / 54 % | 76k / 66k, 5 to 11 % |
| held to a 16th (not kept) | 10.34 / 10.49 | 43 / 45 % | 280k / 263k, 47 % |

A 16th holds the heap four times longer: fewer frames over, the same mean (the governor keeps its budget higher, and a
heap drawn anew after more of a move takes a longer burst), and a heap that moves visibly further before it is drawn.
Not kept.

What holds fizz's frame now is the governor. With the heap held, its frames follow the budget (a 64th: 6.7 ms at 30k
points, 8.2 at 62k, 9.6 at 82k, 15.6 at 300k), and come in a cycle of some ten: the heap drawn anew, its beams
traced again and settling over six frames, four at rest. The governor judges a cut by the eight frames after it
(Stage 293's `judges`): within one cycle, by its phase, and a good cut is often taken back as futile (at 300k: 3076 cut
to 151k, back at 3086). §6.

### The pictures (class C: for the user's approval)

`make pass-ab BASE=HEAD WHOLE=1 PICTURE=1` (main against the tree, the study's 13 plays, 228 marks, double and single
precision): the same bits but in two plays, each holding a heap that moves.

- `bench`, from its fifth mark: 16 pixels not the same bits, one over 1 on the eye metric (1.8), none visible.
- `nested` (freezing point's ice bath, its ice melting at every step), from its first: some 450 pixels a mark not the
  same bits, 40 to 95 over 1, 0 to 2 visible a mark, the worst 13.3 at (700, 404).

Held to the picture with no beam kept (`chem_tool study pass --unkept`, main's: O12's reference), nested's frames:

| nested, against main's unkept | over 1 a mark | visible | the worst |
|---|---|---|---|
| main | 0 to 19 | 0 | 3.9 |
| the tree, beams kept | 0 to 92 | 0 to 2 | 13.3 at (700, 404) |
| the tree, no beam kept | 0 to 92 | 0 to 2 | 13.3 at (700, 404) |

The tree's kept frames are its unkept frames (O12 holds): what differs is the heap drawn, up to a 64th of a pixel
behind the heap as it is. A pixel whose ray meets the heap's edge or passes it by turns from the one to the other as
the heap moves; drawn as it was, it turns some frames later than main's (a 64th is some twelve frames of fizz's
heap, a tenth of a second). What the player sees is main's picture a tenth of a second late at those pixels. Stage
347 saw the same of a heap at rest moved by a 128th: an edge's pixels are where a hair moves the picture.

## 4. Tests

- `test_rekey.cpp`, new: through fizz's census play to 600 frames of its waiting, its heap is drawn anew in under a
  quarter of the frames (61 of 599), each time by a 64th of a pixel or more, and its flask's content tag changes in
  under half (92). Without the hold: 310 of 599, each by less than a 64th, and 310; it fails three checks.
- `tests/support/scene_file.hpp`: the scene's new member written and read (its size 760, its format `chem2sce8`).

## 5. Records

The lab is as it was: what is drawn of a heap is the scene's, not the lab's state; every digest, record and session
(`make gate`'s goldens) as before.

## 6. Open

- **The governor in a load that comes in cycles** (§3): fizz's frames at a budget held near 60k would keep 8.33 ms
  in the mean; the governor's judge (eight frames, within a cycle of ten) takes good cuts back. A judge over a longer
  window, or over whole cycles, is the next stage's question; it changes no picture, only how fast a pixel settles.
- **Single precision's frames vary from run to run** (Dev's, from Stage 430's `make pass-ab`): the tubes' play from its
  eighth mark in one run and the same bits in the next, with the same source; the bench's infrared mark's rays too
  (593,170 against 595,771, the same base). Beside TDD 412 §7's bench mark: a cause both share is likely (a global
  left from the pixel before, or the threads' order). Not studied.
- **Fizz's corrections.** 1,346 sampled a frame with the heap held: the flask's solution turns blue as the malachite
  dissolves (its light's tag in 1,527 frames, its signature in 1,152), and a pixel whose colour key moves starts its
  history again, and its corrections with it (TDD 347 §6, "corrections at a change of colour").
- **A build's object with no dependencies.** Three of `native/build-core`'s objects (`ui_tubing`, `ui_tutor_panel`,
  `ui_side`) had none recorded (`ninja -t deps`: "#deps 0", valid): this stage's new member of `OpticsScene` left them
  as they were, and `chem_tool` crashed in `paint_tubing`. Removed and built again. Told to Dev's session (the build's
  lane); its cause not found.

## 7. Phases

| Phase | What | State |
|---|---|---|
| 431.1 | Why fizz's waiting traces again (the study; its crash on Stage 382's gas row fixed) | done (§1) |
| 431.2 | The heap held; the study's reason; the test | done (§2, §4) |
| 431.3 | The GPU turn about; the study's plays' pictures; the gate | in progress |
