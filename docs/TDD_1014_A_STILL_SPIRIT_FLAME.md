# TDD 1014: a spirit flame calm in still air, never cropped, lit without a jump

GAME_SPEC §12.5 (a flame's shape, solved at build time); T-BURN. The user, 2026-12-23, playing Stage 783's candle
(through the inbox): the spirit burner's flame "looks kind of strange, and flickers regardless of what I do", and "The
flame is cropped at the top when I increase the flow". With them, Watch's ledger (12:50): a match struck at a spirit
burner on the bench changes the picture at once about 0.8 s after (two SM1 rows, found by Stage 783's paced test).

## 1. Phases

| Phase | What | State |
|---|---|---|
| 1014.1 | Tests first: still in still air, not cropped, the match walked (each failing on main) | done |
| 1014.2 | Spirit streams solved steady, in a box their soot ends in; no flicker frequency | done |
| 1014.3 | A flame's drawn temperature eased at kindling, by the screen's time | done |
| 1014.4 | Frame strips before and after (evidence), the families on the runners | done |

## 2. The causes (measured on main's table)

- **The flicker** is the solver's cycle replayed against time (mean + three harmonics at 12.0 Hz for ethanol, 11.55
  isopropanol, 12.48 methanol): no draught or movement enters it, and no wick setting is still (the shortest, share
  0.645, sits beside the 0.65 rung that puffs). At the default wick the soot's light swung 0.45 to 1.69 of its mean,
  the mantle's tip 17 to 22 mm. A wick flame this small in still air is steady; Stage 314 had already called these
  cycles the solver's noise, and Stage 488 lowered the threshold that let them through (0.8 to 0.4).
- **The crop** is the solver's domain, not the shader: spirit took the least height, 16 radii (48.0 mm), and the
  drawn box is that field's. Ethanol's soot filled 0.95 of its peak in the top row at share 1.35; isopropanol 0.32 at
  1.0 and 0.76 at 1.35.
- **The jump at kindling** is the flame's drawn temperature (its soot glows by it, Stages 46, 313): about 920 to 1090
  K in one lab step. Stage 588 eased a flame's size and light in, not its temperature.

## 3. The change

- `spirit()` in `flame_solve.cpp` solves steady; `flicker_hz` is 0 for spirit (the sound then holds a level roar, not
  the 19 Hz it fell back to); spirit has its own least height, 32 radii (96 mm). Steady, ethanol at 1.35 ends at 39.6 mm;
  isopropanol at 1.35 needs 48.4 mm. The 12 spirit rungs solved again on the runners (shared to the store).
- `ui_compose.cpp`: a flame's drawn temperature comes to the lab's at up to 1000 K a second of the screen's own time
  (not the view's clock, which can step a whole lab step at once).
- Kept: the Bunsen's flames, its puffing (a premixed flame's own, measured), every rung but spirit's.

**What it shows otherwise.** Steady, a settled ethanol flame (burning 1.38, its wick up) stands 35 px, about 40 mm:
short of a flask on its tripod, 51 mm over the wick, which only its puffs reached before. Stage 616's test that it meets
the flask is now that its box never passes through it. The heat the flask takes is the lab's and does not move. Whether
a spirit flame should reach the flask is asked of the user's eye (a wick flame of 6 mm is some 4-5 cm in the
literature: the solved flames are known short, 12-35 % of Roper, T-BURN-L1).

## 4. Tests (each failed on main first: run 51406404221)

- `test_flame_flicker.cpp`: each spirit fuel at shares 0.65, 1.0 and 1.32 the same at every phase over 2 s (on main:
  12.0, 12.48, 11.55 Hz, 96 frames of 120 differing); every spirit rung's top row at most 0.05 of its peak (on main:
  three rungs over). Replaces the old assertion that a spirit flame puffs.
- `test_smooth_spirit.cpp`: a match struck at a spirit burner on the candle's bench at a person's pace, SM1 walked from
  the strike for 200 frames: two rows on main (0.79 and 0.81 s), none now (run 51418635396).
- `test_flame_strip.cpp` (`FLAME_STRIP=DIR`, by `make remote`; nothing without it): the evidence's strips.
- The flame, optics, soot, shimmer, sound, pass_digest and smooth_spirit families: 188 of 188 (run 51425068549).

## 5. Evidence

`~/Library/Caches/chem-game-v2/evidence/stage-1014/`: before and after, the default wick (`made`) and the highest, ten
consecutive frames and every 7th (every 5th is one cycle at 12 Hz). Before: the flame puffs to its box's top and is cut
flat there. After: the same flame in every frame, its soot tip ending inside the box. Seen: the soot's tip slightly
beaded at its edge (asked of the user's eye).
