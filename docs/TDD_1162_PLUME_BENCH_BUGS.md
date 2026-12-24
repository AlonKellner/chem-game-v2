# TDD 1162: two bugs on the plume bench

The user's look at "Drop plumes, to try" (Stage 1080). GAME_SPEC §13.4 (What it brings, where it lands), §18 SM1. The
screen alone changes: no behaviour of the lab and no record moves.

## 1. Colours held after a reset

"After opening all the drop valves and resetting", the permanganate cylinder and the indicator beaker stayed pink until
something about them changed.

Cause: the screen's own notes of each vessel (`Ui::Impl::flowing`, keyed by the vessel's id) outlived the lab. A colour
eased from what was drawn before (Stage 764's `tint`) is timed by the lab's ticks (`Eased`); after a reset the ticks
start again under what was noted, so the ease stood at its start, drawing the old run's colour. Not the re-colour path
(T-REN-3): the scene itself held the pink.

Fix: a lab placed (`Ui::Impl::begin`) clears both faces' notes; a vessel whose lab's clock is set back (a rollback)
starts its notes again (`note_flows`).

## 2. Iron(III) chloride: no plume and a blink

The first drop of 0.5 M iron(III) chloride into 200 g of water is all precipitated by the kernel (some 2e-5 mol of
iron(III) hydroxide, grains of 0.3 um). Two faults in what was drawn:

- The whole beaker turned reddish brown within `ARRIVE_S` (0.3 s), and the drop's pale yellow plume was lost in it.
- At the second drop the grains grew (0.3 to 0.376 um, the same number). The ease of what came scaled their number back
  and took the new size at once: the cloud was 20 % thinner for a frame, then darkened ("dark, brighter, dark").

Fix:

- The solids a drop makes are drawn coming as the vessel blends the drop, at its plume's own law (0.05^(t / theta) yet to
  come after t s of the lab's time; theta some 18.5 s here): `Flowing::cloud`, `note_cloud`. The kernel's chemistry and
  the colour it ends at are unchanged.
- Grains' number and size go the same share of the way (`toward`), in that and in Stage 764's ease of solids.

## 3. Measured (`native/tests/game/test_plume_bugs.cpp`, frames of 1/60 s)

| | main | this stage |
|---|---|---|
| A point's brightest step over four drops (blue) | 0.049 | 0 |
| Its largest step | 0.049 | 0.0017 |
| Darkening half a second after the first drop | 0.35 | 0.035 |
| Darkening over four seconds | 0.49 | 0.25 |
| The plume against the liquid beside it | 0.12 | 0.19 |

The reset test on main: the permanganate cylinder and the indicator beaker 0.57 and 0.87 from the bench as opened.
Main's run: https://github.com/AlonKellner/chem-game-v2/actions/runs/51569366552

## 4. Not done

The plume's bands carry what is dissolved only, not the solids made in it: the cloud comes through the whole liquid, not
along the plume. That is the shader's (the plume's mixes would need their haze).

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1162.1 | Tests failing on main | done |
| 1162.2 | The fixes, the docs, the evidence | done |
