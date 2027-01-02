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

`test_icons_1836.cpp`: the thresholds against a scripted trace (steady, climbing, falling, still); a pointed-at vessel's icon is a 46 px square with a 30 px circle
at its centre. Owed in the next commits of this stage: the shape's margins, sections of equal height, triangles whole inside, no step in the slide.
