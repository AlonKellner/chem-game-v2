# TDD 1449: known-wrong limits that hold again are held

The findings ledger's Q-3 (QA, 2026-12-25); the Inbox's word: promote to a CHECK every known-wrong that holds now (a
tightening), list the rest; the two Stage 35 `may_fail` tests and every WARN with no decision of the user's go to the
user. No limit is loosened; no record moves.

Measured: every `WARN` and `may_fail` site in the tests, their files run whole on a Linux runner on main at 2d4ae6d7e
(run 51840780305, 127 lab_tests and 10 chem_tests cases), then the promoted ones again on today's main (run 51847007879: all hold; calcium within the plain limit, so off the list).

## Held again (WARN to CHECK)

| Site | What it held back | Since |
|---|---|---|
| `test_smooth_screen.cpp` "tipped in" | a heap's first grain drew the floor's whole sheet in one frame | inbox q547 |
| `test_flame.cpp` strontium's bands' share 0.99 within 0.5 % | 0.976 with the feed's depth and Voigt wings | Stage 1222 |
| `test_flame_colours.cpp` calcium's and strontium's light off their references | 0.0239 each | Stage 1222 |
| `test_flame_colours.cpp` calcium off its known-wrong list too: 0.0193 from its reference on today's main, inside the plain 0.02 (strontium 0.0069); the test's own check asked for it | listed at 0.023 | Stage 1195 |

## Still failing on main (listed for the Inbox)

| Site | What | Its decision |
|---|---|---|
| `test_front.cpp:280` | a thin layer's mean 16 % under the fine grid's at h^2/D | a declared simplification (`front_two_cells`); no id at the WARN |
| `test_converge.cpp:167` | guided steps' worst over 1.0 | T-BURN-14 (Stage 1096) |
| `test_drop_body.cpp:700` | pixels inside a falling drop off their neighbours | none named (its stage "a streak's view as the time average") |
| `test_exposure.cpp:122, 123` | a flame's exposure | awaiting the user (Stage 1222) |
| `test_flame.cpp:228` | two drops at the feed's depth | awaiting the user (Stage 1222) |
| `test_flame.cpp:456, 457` | potassium's two pairs' colour | request 1217, the user's (1) |
| `test_flame_brightness.cpp:175` | a thermal line 40 room whites, not under 10 | awaiting the user (Stage 1222) |
| `test_flame_brightness.cpp:241` | the display's roll-off for emitted light | request 1193, the user's C |
| `test_flame_colours.cpp:330` | potassium's light off its reference | request 1217, the user's (1) |
| `test_flame_names.cpp:77` | potassium's flame named "red" | awaiting the user (Stage 1222) |
| `test_signals.cpp:545` | a frame's work where it is a clock's, not instructions (a runner's virtual Mac) | a design: reported where it cannot be measured (Stage 191); no id |
| `test_footprint.cpp:315` (`may_fail`) | a prism's band's light by its rays' mean | Stage 35, `docs/TDD_35_ONE.md` Open |
| `test_refraction.cpp:519` (`may_fail`) | a bent view sweeping an edge | Stages 11, 20, the same Open |
