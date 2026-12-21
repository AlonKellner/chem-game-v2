# TDD 646: out of the bath (Stage 646)

**In short:** lifting the flask out of dumas's water bath, the flask rose out of the water for a third of a second, then
was back in the bath for one frame (165 px down, its stopper with it), then glided to the bench; the bath's level fell
all at once, by 4.5 cm, on the frame after. Now the flask goes to the bench from where it is seen, and the bath's
level falls as the flask rises out of it, frame by frame.

The inbox's order (user-approved, 2026-12-20, after Stage 612): "dumas's SM1 row 12, 'Out of the bath': lifting a flask
out of the water bath makes it vanish from the bath in one frame, its stopper lingering where it was, because the lab
keeps the flask in the bath until the drop. It's the carry family (Stages 547, 578), lifting a vessel out of another:
the level should fall as the flask rises, and the flask be carried, not vanish. Make it its own stage, holding the row
to SM1."

GAME_SPEC §13.3 (the take-up's rule, Stage 557), one paragraph added. No lab behaviour changes, no record of the lab
does: only what the screen draws while something is lifted out of a vessel and let go.

## 1. What was seen (the walk's step 12, traced frame by frame)

dumas's step 12 plays `drag item:flask to square:27,22`: a click takes the flask, the pointer goes to the square, a
click puts it down. The flask stands in the bath (`place` "in"), 162 px tall, its foot 163 px under the bath's mouth.

| Frames | Before | Cause |
|---|---|---|
| 113–132 | rises 8.2 px a frame on the bench's layer (Stage 557), 165 px in all, its stopper with it | as designed |
| 133 (let go) | back in the bath where it stood, 165 px down | the click that puts it down sets the press point (`press_x`, `press_y`) where the pointer is, so `taken()`, which rises by the pointer's distance from the press, had it risen by 0, and `lands()` started its landing there |
| 133 | and drawn there, not on its way | `landed()` returns where it stands for anything "in" a vessel (one let go into another is traced inside it from the first): on the frame it is let go the lab still has it in the bath |
| 134 | the bath's level 4.5 cm lower at once | the lab keeps what stands in a vessel displacing its liquid until it is set down elsewhere (`displaced_cm3`) |
| 134–142 | glides from the bath to the bench | its landing (`HAND_S`), from the wrong place |

## 2. What changes (`native/game/src/ui_compose.cpp`, `ui_impl.hpp`, `ui_press.cpp`, `ui.cpp`)

- **`risen`**: how far what is taken up has risen, at the most (set in `hand_follow`, every frame; cleared by `grab`).
  `taken()` rises by the larger of it and the pointer's distance, so the press that puts it down does not set it back,
  and it no longer sinks back as the pointer comes back toward where it was pressed.
- **`Landing::out_of`** (the vessel it stood in as it was let go) and **`let_into`**: `landed()` and `lands_in_hand()`
  trace one let go into a vessel inside it from the first, as before, but not one still in the vessel it was lifted out
  of (the frame it is let go, before the lab has it out; or set back in it): that one goes on its way from where it was
  seen.
- **`risen_out_ml`** (`drawn_item`): a vessel's displaced liquid less what of it is seen lifted out. Each vessel standing
  in it has its share of the lab's `displaced_ml`, by its outside under the drawn surface (`outside_below`); of that,
  what is above its foot's rise is out; one in hand, all of it. The share is of the lab's own number, so all of it out
  is exactly what the lab has once the flask is set down (the lab takes what stands in a vessel out of its shape, which
  the screen does not reproduce).

## 3. Verification

- `lab_tests` "smooth: a flask lifted out of a bath rises out of it and goes on from there (Stage 646)" (in
  `test_smooth_screen.cpp`): dumas played to step 11, then step 12's gesture at a person's pace, 30 frames after. The
  flask rises by half its height and more; no frame moves it by a quarter of its height (before: 164.6 px, its height
  162.7); its stopper keeps its place on it to half a pixel; the bath's level falls by over 1 cm, never by a quarter of
  that in one frame (before: 4.53 cm of 4.53 in one), and never rises. On main's screen code it fails by the jump and
  by the level.

| Frame | Flask y, before | Flask y, after | Bath level (cm), before | After |
|---|---|---|---|---|
| 112 | 349.4 | 349.4 | 14.89 | 14.89 |
| 122 | 267.1 | 267.1 | 14.89 | 13.85 |
| 132 | 184.8 | 184.8 | 14.89 | 10.36 |
| 133 (let go) | **349.4** | 184.8 | 14.89 | 10.36 |
| 134 | 349.4 → glide | 189.7 → glide | **10.36** | 10.36 |

- The SM1 walk (`chem_tool smooth dumas --json` on GitHub's runners, run 50679612591, 485 s; `tools/smooth_record.py
  check`): nothing new, nothing worse; 9 of the record's 13 rows gone, 4 stand. `bench/smooth/dumas.json` made again
  (`smooth_record.py write`: rows gone only).

| Step | Thing | Record (eye, tiles) | Now |
|---|---|---|---|
| 2 The flask on the balance | flask | 38.2, 17 | gone |
| 3 Back to the bench | flask | 78.1, 7 | gone |
| 3 Back to the bench | the screen's own | 89.2, 11 | gone |
| 4 A little of the unknown | unknown | 9.4, 11 | stands |
| 7 Stand the flask in the bath | flask | 119.9, 30 | stands |
| 7 Stand the flask in the bath | the screen's own | 23.3, 3 | gone |
| 8 Speed up time | flask | 11.9, 35 | gone |
| 11 The vapour's temperature | flask | 94.1, 16 | gone |
| **12 Out of the bath** | **bath** | 10.2, 9 | **gone** |
| **12 Out of the bath** | **flask** | 94.0, 15 | **gone** |
| 12 Out of the bath | the screen's own | 63.2, 3 | stands |
| 13 Cooled | the screen's own | 17.2, 341 | stands |
| 14 Weigh it again | flask | 38.2, 17 | gone |

  What of that is this stage's: main's code walked the same way (run 50682024903, branch `walk-main-646` at main's
  a8f00c995) has 6 rows. The record was made at Stage 579, and the 62 merges since took 7 of its rows away already (steps
  2, 3, 7's screen's own, 11, 12's bath, 14); on main step 12's flask stands, worse than its record's (eye 61.6, 31
  tiles: back in the bath on the frame it is let go, then gliding from there). This stage takes away two of main's six:

| Step | Thing | Main (eye, tiles) | This stage |
|---|---|---|---|
| **12 Out of the bath** | **flask** | **61.6, 31** (2 frames) | **gone** |
| 8 Speed up time | flask | 11.9, 35 (1 frame) | gone: not traced (a frame at 32 s of the screen, the flask standing in the bath; most likely a step earlier ending as this stage has it) |

- On main with Stage 633 merged (its bath 750 mL; run 50695801089, 545 s): main's record has 7 rows, row 12's bath among
  them again (eye 10.3, 4 tiles); this stage takes away 3 (step 8's flask, row 12's bath and flask): 4 stand.
  `bench/smooth/dumas.json` made again from that walk (rows gone only).

## Phases

| Phase | What | State |
|---|---|---|
| 646.1 | Trace step 12 frame by frame: the rise lost at the put-down click, the snap on the frame let go, the level at the drop | done |
| 646.2 | `risen`, `Landing::out_of` and `let_into`, `risen_out_ml`; the test; GAME_SPEC §13.3 | done |
| 646.3 | The SM1 walk on the runners; dumas's record made again (rows gone only) | done |
| 646.4 | Signed off by the inbox, on the user's behalf (2026-12-20; inbox request 78); the Open rows' owners: the flame, T-BURN (Torch); step 7, into the bath, this lane's next | done |

## Open

- Step 12's row that stands, "the screen's own" (eye 63.2, 3 tiles, 2 frames): two unnamed bodies at (480, 512), under the
  bath's foot, where its burner is; the step also turns the burner's valve to 0. Most likely the flame going out at once:
  the burners' family (T-BURN), not this row's.
- The other experiments are held to their records by main's daily walk (`smooth.yml`); a lift out of another vessel, or
  a put-down before the lift is clear, changes the same way there.

- Step 7, "Stand the flask in the bath" (flask, eye 119.9; the screen's own): the other way round. A flask let go into
  the bath is traced inside it from the first, and the bath's level rises at once. Not this stage's row.
