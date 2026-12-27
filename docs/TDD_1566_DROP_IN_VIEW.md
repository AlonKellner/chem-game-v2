# TDD 1566: the stirred drop's plume in view again (Stage 1566)

GAME_SPEC §13.4 (a drop as one body, Stage 1190). Main's own failure since Stage 779: `lab_tests.drop_body.3` ("over
stirred water the drop meets the stir's cone where it is"), Watch's report of 2026-12-26: the colour from the drop's last
frame aloft to the plume's first 0.2849, 0.1 asked.

## What was found (remote runs 51944738395, 51944734436, 51945642989)

| | before 779 (5d0b41bb9) | main after |
|---|---|---|
| last frame aloft: foot / the cone at its column | 971 / 1034.4 | 1017 / 1075.9 |
| the plume's first frame | 12 px tall, top 1036 | 3 px tall, top 1077 |
| colour step, air to plume | 0.098 | 0.285 |
| the plume's summed absorbance, most | 3.22 | 0.33 |

The test zooms four times about the beaker's top two fifths; a zoom keeps that point where it is on the screen. Since
779 the beaker stands lower (y 933 before the zoom), and zoomed its foot is at 1145, past the screen's 1080: the cone's
foot is at the screen's edge and the plume under it is off the screen. The game draws the plume as before; nothing
vanishes but out of the test's view.

## The mend (test only)

The zoom is about the top two fifths, or lower where that leaves the beaker's foot within 16 px of the screen's bottom:
`max(top two fifths, (z * foot - (1080 - 16)) / (z - 1))`, as the test's own comment asks ("the tip, a stirred cone's
foot and the plume under it are all on the screen"). The still beakers' zoom is unchanged. No limit, compared frame or
record changes.

Run 51946061342 (the four drop tests): the stirred step 0.060, the plume's most 3.34 (3.22 before 779); still 0.022;
the specks' known-wrong count (a WARN) 1 still and 3 stirred.

## Other zoomed tests (Watch's question: could the same cut make a test pass while seeing little?)

Listed, not examined in this stage (sent to Watch): the tests that zoom about a point of a thing on the bench and then
read its pixels. Most at risk, deep and low: `test_flocs_lab.cpp:160` (16x), `test_covers.cpp:122` (3x); about a flask
at 2x: `test_kept.cpp:49`, `test_kept_walls.cpp:45`, `test_work.cpp:94`; about a burner's flame at 2x (40 px over the
burner, the flame above it: lower risk): `test_glare.cpp`, `test_glare_drawn.cpp`, `test_flame_strip.cpp`,
`test_flame_names.cpp`, `test_flame_colours.cpp`, `test_flame_brightness.cpp`, `test_display_paced.cpp`;
`test_sound.cpp:1136` (2x, the listener). The rest zoom out or by keys (`test_view.cpp`, the compendium's, the
calculators', `test_reactions_seen.cpp`, `test_camera_ui.cpp`, `test_sleep.cpp`, `test_reaction_signs_screen.cpp`).
