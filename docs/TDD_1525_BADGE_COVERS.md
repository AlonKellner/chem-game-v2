# TDD 1525: a reaction sign's badge over the next vessel covers it for the hand

Main's own repair (Watch, 2026-12-26 00:20; signed on sight, priority 1). GAME_SPEC §13.24.

## What failed

`verify_golden.ammine.person`: "not on the screen: panel:pour (step 5 (Water))", 12 gestures in. It failed on main from Stage
1367's land at e20310aed. Runners left it out of 1367's gate: the lesson takes 94 s there, past the commit tier's limit.

At step 5, the ammonia has gone into the crystals' beaker (square 17,22) and the ammine forms. Its reaction badges stand past
the beaker's top-right corner (Stage 1367: `r.x + r.w`, `r.y`, 24 px each, a row of up to three), which is over the water
bottle at 20,22. `Ui::locate("item:water")` gave a point the badge holds. The person pressed there with nothing carried, so
`names_press` gave the press to the badge (`names_shown` lists every badge whose `takes()` is true). The sign's panel pinned,
the water stayed put, and no pour panel opened.

## The mend

`Ui::Impl::badge_covers(x, y)` is true where a badge whose `takes()` is true holds the point. `Ui::locate_screen`'s `covered`
counts it beside the right button's held details (Stage 1191) and a name's open card (Stage 1254), so `part_seen` finds the
part of the vessel the badges leave, nearest its middle. Where none is left, the vessel is not on the screen.

**The keyboard** (Watch: `verify_keys.ammine` failed at the same step). Enter on the water's square presses through the
pointer at the square's point (`kb_press`), and the badge over it took that press too. Now a press the keyboard sends belongs
to its focus: in `names_press`, while `kb_pressing`, a badge or a word takes the press only if it is the focus itself, and an
open card's body only if the focus is that card. Enter on a sign still pins its panel.

This mends what `locate` says, not the player's case: a person pressing the bottle where the badge lies still pins the sign.
Where the badge row goes when it would lie over another vessel (another side, or the press given to the vessel beneath) is
the next stage, first in Year1's queue, Screen's choice.

## Tests (native/tests/game/test_badge_covers.cpp)

1. At the lesson's own step 5, played through its gestures: a beaker badge lies over the water; `locate("item:water")` gives
   a point no badge holds and `name_at` names the water. At a person's pace, a press there takes the water up, and the right
   button's press over the beaker opens the pour panel (`locate("panel:pour")`). Fails before the mend.
2. At the same step, every item on the screen (a point across its box named as it, or held by a badge: one covered whole
   by badges counts) is found by `locate`, at a point no badge holds, and `name_at` names that item there.
3. At the same step, Tab round until the focus stands for the water, then Enter: the water is held and no sign's panel is
   pinned.

Gate-Must carries `lab_tests.rekey.8` (test_rekey.cpp's ammine lesson, Stage 422, which saw 0 of its 240 frames on main),
`verify_keys.ammine` and the seven long lessons' person walks, which no limit leaves out: ammine, emulsion, extraction, soap,
solubility, triiodide, alum.

## Records

None move: the ammine walk's record was made before Stage 1367, and holds again.
