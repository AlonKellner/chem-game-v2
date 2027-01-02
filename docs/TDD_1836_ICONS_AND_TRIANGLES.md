# TDD 1836: the four property icons and their trend triangles (look B, stage 1)

Spec: the user's look-B rules (inbox/user_words.md 2027-01-01T20:59:37Z `[look-B-icons-pills]`, and 21:13Z: the drop's tail toward the corner;
the triangles BELOW the icons). Pictures: `inbox/pictures/lookB/` (`icons_x4`, `stack_x3`, `layers_x3`). Requests 2257, 2258, 2259.

## Decisions kept (final look B form: option A upper row, 2027-01-01)

- ONE size. `look_b` (`native/game/include/lab/look_b.hpp`) holds every number; the painter is `Ui::Impl::paint_icon` (`ui_icons.cpp`), called once per reading by the vessel's row.
- Square 46 px, margin 3.5, circle 30 px centred, gap 4 between icons, no outline, corner `look_b::CORNER` (2 px). The shape is white on the property's
  colour (volume `#2f9bf2`, mass `#8b949e`, temperature `#f7b500`, pH `#56b62a`); the figure and unit are black (`#15181c`) inside the white circle.
  Cup corners 3.6 px in, 3.4 px down; the drop's tip 2.8 px in from the margin's corner both ways; the kettlebell's handle, the sun's eight rays.
- The trend is BELOW the icon: a section 46 x 13 px in the property's pale tint, lower corners 2 px, triangles 10 x 9 px, gap 2, 2 px pad, 1 to 3 centred;
  dark red up (`#a51d2b`), dark blue down (`#1d4f9c`). A section exists only for a property that changes: it opens at once with a change and closes about a
  second after, in one eased movement (no step), and the row rises with the widest section. 3 px between the row and the title.
- Every reading stands however narrow the glass (the row is no longer cut to the vessel's width; owed by the 1838 stills).
- Not in this stage: the reaction's tabs (they call the same section later), the carried vessel's head over its neighbours' titles.

## Trend levels (thresholds)

`ui_trend.hpp` (`lab::trend`): the change of the reading over the last 2 s as a share of a scale per property, a level (1 to 3) and a sign; a level rises at
once and falls after 0.5 s below its threshold.

| property | S | level 1 | level 2 | level 3 |
|---|---|---|---|---|
| volume | 1 % of the vessel's volume (floor 0.05 mL) | >= 0.5 S/s | >= 2 S/s | >= 8 S/s |
| mass | 1 % of the reading (floor 0.05 g) | >= 0.5 S/s | >= 2 S/s | >= 8 S/s |
| temperature | 1 K | >= 0.25 S/s | >= 1 S/s | >= 4 S/s |
| pH | 0.05 pH | >= 0.5 S/s | >= 2 S/s | >= 8 S/s |

Rules: below level 1 nothing is drawn; a level rises at once and falls only after 0.5 s below its threshold (no flicker, SM1); the sign is the
sign of the change over W. The numbers are a start to be looked at against a heating, a pour, a titration; a change is a record, not silent.

## Tests

`test_icons_1836.cpp` (six cases): the thresholds against a scripted trace; a pointed-at vessel's icon is a 46 px square with a 30 px circle at its centre; the white
shape of every icon lies inside the margin (the cup's corners in from the margin's corners); every reading of a narrow jar stands whole, on the screen, 4 px apart;
at a person's pace (the boiling bench's beaker heated, frame by frame for 12 s) the temperature section opens in one eased movement (no frame moves the section or the
row by 1.5 px or more, SM1), never taller than 13 px, its triangles whole inside it; a trend that pauses for 0.3 s or 0.4 s and climbs again is never none (the row
does not close and open again).

`test_bar_boundaries.cpp`: its wedge counter skips the trend triangles (dark red or blue, 3 points like a wedge), which are not bar wedges. (A changed main-test line, for the Judge.)

## Stills (in the game's own font, the draw list as SVG)

`inbox/evidence/stage1836/`: `rest.svg.png` (a jar at rest: cup, kettlebell, sun; no section), `heat0-2.svg.png` (the heated beaker: the sun's section open with one triangle up, in its pale tint;
the row over the title). Not yet looked at: the pH icon's section, a pour, the vessel in the hand; the carried vessel's head over neighbours' titles is a stage of its own.

## Fail-first

The six cases of `test_icons_1836.cpp` do not compile on main (no `look_b` icons, no `lab::trend`): `make fail-first` lists them "not compiled", which is a failure on main.

- passes on base: bar target by side: at a person's pace, a wedge is drawn only where the line can lock (Stage 1685): main draws no trend triangles, so its wedge count is the same with or without the stage's change of the counter; the change only keeps the new triangles (3 points like a wedge) from being counted as wedges once they are on the screen.
