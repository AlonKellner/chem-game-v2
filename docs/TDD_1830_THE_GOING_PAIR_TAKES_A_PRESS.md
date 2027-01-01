# Stage 1830: a press on the pair of pour bars still drawn as it goes pours to that height (Fl-3)

## Rule (GAME_SPEC §13.26)
After a let-go the last pair of pour bars is drawn again as it goes, over about 20 frames (Stage 1757). A press inside that pair's rectangle (as the faint pair's is, above its foot) in the hand's way back aims at the height pressed, as a press on the faint pair does (Stage 1745): the pour goes to that height and never the whole vessel. With no pair drawn the press is a first press: it resumes the pour, all of it, while the vessel is still returning; once the vessel is back in the hand, a press off any vessel to pour into pours nothing, as on main.

Cause: a press while `pouring` (the way back) took the branch of `ui_press.cpp` that only resumes the pour; it never read a height. The old test edge (gaps 1 to 27 pour all) recorded this fault, Fl-3 (ledger row owner Flow, brought forward from 2027-01-08).

## Code
`Ui::Impl::bars_gone_rect`, `bars_gone_foot`, `bars_gone_takes` (`ui_paint.cpp`, kept with the pair); the press in the way back sets `faint_aim_y`, `faint_kept` and the side (`ui_press.cpp`).

## Tests
`test_faint_bars.cpp` "a press again on a height after a let-go": every gap 1 to 30, 40 to 120. The edge is tied to what is drawn: a gap with the pair drawn at the press leaves 100 printed mL (+-3), the first without it pours all, and the two are adjacent. 40 and 50 pour nothing.

## Fail-first
On base (e054327b46): gaps 1 to 27 pour all (held 0.0 mL) where the pair is drawn: the check for 100 mL fails.

## Changed test lines
`test_faint_bars.cpp` title and the after-let-go checks: before, 1 to 27 all / 30 to 50 nothing (main's edge at 30 had moved to all after Stage 1754); now by what is drawn, as above. No record and no limit moved.
`test_bar_boundaries.cpp` two cases ("a second pour of the same vessel reads the layers it then has" and "a press in the middle of the screen stands both pairs whole about it"): the let-go before the new press was 3 frames, and the new press (850, 700) and (850, 500) fell inside the last pair still drawn, so it was a press on that pair, at its height. Before: 3 frames; now 22, after which the pair has gone (it fades over about 18 frames), the press still before the vessel is back in the hand (about 40). What each case checks is unchanged.

## Fail-first
passes on base: bar target by side: at a person's pace, a second pour of the same vessel reads the layers it then has, not those of the first (Stage 1678): a changed existing case: its changed line (the let-go 22 frames, not 3) keeps the new press off the going pair, which only this stage makes take a press; on main the press at 3 frames is a plain press and the case passes either way
passes on base: bar target by side: at a person's pace, a press in the middle of the screen stands both pairs whole about it (Stage 1685): a changed existing case: its changed line (the let-go 22 frames, not 3) keeps the new press off the going pair, which only this stage makes take a press; on main it passes either way
