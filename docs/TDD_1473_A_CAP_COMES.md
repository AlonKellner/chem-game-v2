# TDD 1473: a spirit burner's cap comes, and its flame goes as it comes

SM1 (GAME_SPEC §12.8, §18): nothing on the bench changes at once. Main's smooth walk (run 51835199400) had new rows
that Watch's blame put on Stage 1179's merge (main 410adea591: Stages 721, 753, 770, 813 and 783). This stage finds
where they come from and mends the one given to it: combustion_ideal's row 5, "Cap it", lamp/flame.

## Where the rows come from

None of them is a behaviour of the five stages. Stage 783 changed the walk itself: `SmoothScreen::place`
(`native/game/src/smooth_screen.cpp`) gives the screen it plays a frame again on the panels the playing screen had open
(`Ui::set_booknotes_open`). Before, that screen always stood with its panels shut, so a frame played while a panel was
open never came out the same played again: it was counted "afresh" (moved only between two screens' drawings) and left
out. Since then those frames come out the same, and what changed at once in them is found.

Each row was walked three ways (`chem_tool smooth ID`): main; main with 783's one line taken out; and main before the
merge (410adea591^1) with only 783's walk change put in.

| Row | Main | Without the line | Before the merge, with it | Body | Whose |
|---|---|---|---|---|---|
| solution_heat 1, 3; vacuum 1, 6, 7; entropy 2; specific_heat 11 (131.6, 106.2) | found | gone | (as solution_heat 1, vacuum 1, entropy 2) | the parts drawn in Supplies, shut as the hand leaves it with one | Stage 1326's (the inbox's ruling, TDD_1326: panels slide in and out) |
| combustion_ideal 5 (79) | found | gone | found | lamp/flame: the cap whole and the flame gone in one frame | this stage's: mended below |
| spectra 2, 5, 7, 9 | found | gone | found | each lamp's tube (lamp_h, lamp_he, lamp_hg, lamp_ne) as the probe goes on it | Screen's |
| rates 6, 7, 13, 14, 20 (a25, a35, a45) | found | gone | found (a25 6 and 7, 77.4; the walk stopped at 471 s) | the cuvettes | Screen's (a vessel's) |
| effusion 8 | found | gone | found (the same: 10.5, 17 tiles) | air_s/handle (a syringe's plunger handle) | Torch's: the next stage (below) |
| henry 2 (10.5, 15 tiles) | found | | found (the same three frames) | co2/handle (a syringe's plunger handle), at the step's first frames, the lab's clock at 0 | Torch's: effusion 8's family, the next stage |
| specific_heat 16, vacuum 15, batch_settling 3 | not walked here: specific_heat's walk took over 7 min on this Mac and stopped at 27 s; vacuum's and batch_settling's were refused (the Mac's slots taken past 5 min) | | | | walked again on main after Stage 1326 |

### Effusion 8 and henry 2: the next stage's

At step 8's first frame ("Watch the plungers", 110.13 s into the play, the lab's clock still at 0), after the five caps
came off in step 7, the air syringe's plunger handle changes by 10.5 on the eye metric in a frame of one tick (6 samples
of the tile at 320, 576), and 16 other tiles faintly with it; the walk names no cause. The picture: the handle's top edge
drawn a shade apart, its place the same. It stood before the merge (410adea591^1 with 783's walk change alone walks the
same row), so it is none of the five stages', and it is no small, clear mend: what of the screen changes as the step
begins (a panel shut, the notebook, the exposure's meter over what they covered) is the next stage's to find, with a
person-paced test of step 7 into step 8. Henry's step 2 is the same family: the carbon dioxide syringe's handle, 10.5
on the eye over 15 tiles in its first three frames, before the merge as well.

## The mend: the cap comes as a screw cap does

GAME_SPEC §12.5 had "A spirit burner capped is smothered at once, as its cap comes": the cap was drawn whole and the
flame dropped (`flames_shown.erase`) in the frame the lab capped it. Now:

| What | Where |
|---|---|
| The spirit burner's cap is one of the caps the screen eases (Stage 644's `Cap`, `CAP_S` 0.3 s): `cap_on` is a screw cap's or a spirit burner's, and `caps_follow`, `cap_share` read it | `ui_impl.hpp` `cap_on`; `ui_compose.cpp` `caps_follow`, `cap_share` |
| Drawn grown from nothing over the wick and coming down onto the collar, as a screw cap comes onto a mouth; the wick seen until the cap is whole over it | `ui_compose.cpp`, the spirit burner's bodies |
| Its flame goes out as any flame put out (Stage 588's `flame_shown`, `FLAME_S` 0.25 s, as it last burned): no special case for the cap | `ui_compose.cpp` |

The lab is unchanged: capped, the burner is out at once and its heat with it; only the drawing eases.

## Tests

- `smooth: a lit spirit burner capped at a person's pace, its cap comes and its flame goes, nothing at once from the
  press to two seconds after (Stage 1473)` (`native/tests/game/test_smooth_spirit.cpp`): the burner chosen and lit by
  the hand, then capped by its "cap" button at a person's pace, every frame from before the press to two seconds after
  walked by the smooth walk (`SmoothScreen`, `SmoothWalk`, the measure every walk uses). On the code before the mend it
  failed: one change at once 0.167 s after the press, 28 samples of a tile by 79.7 on the eye metric, the flame's body
  (combustion_ideal's was 78.8 and 79.2). After it: 160 frames walked, 7 that moved much halved down, none at once.

## Records

No smooth record is written here and no row is added to `data/smooth.json`. combustion_ideal's row 5 goes with main's
next walk. No digest reads the cap's drawing.
