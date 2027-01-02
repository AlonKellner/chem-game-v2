# TDD 1838: the title alone at rest (look B, titleonly)

Behaviour moves: a vessel's readings (mL, g, C, pH, with their trends) and its reaction signs no longer stand over it at rest. Spec: the user, 2027-01-01
21:21:28Z (`user_words.md`, [titles-only-default]): "only the title should be visible by default, same for layers. Hovering should open the full info";
the Judge's order (title alone stays; pointing opens all, eased in and out (SM1), drawn over the neighbours' titles; a vessel in the hand or in a pour
counts as pointed at; puzzle and goal labels stay).

- `ui_tags.cpp`: each vessel's `Tags::One::open` eases to 1 while it is pointed at (`hovered_item()`), in the hand (`drag`), pouring (`pours_into`) or poured
  into; the readings row is drawn with `share * row * open`, AFTER every title of the frame (`open_rows`), so it lies over the neighbours' titles and gives
  way to none. The title is unchanged (it keeps its step-up against other titles and the labels). The a11y words of a vessel still tell its readings.
- `ui_signs.cpp`: a vessel's reaction badges stand only while it is pointed at, in a pour, or the pointer is on one of its badges (last placed); a carried
  vessel's signs stay hidden as before.
- Layers: the bars' layer titles and the layer stacks go in onebars B (01-06), with the same rule for the pour bars.

## Tests

`test_titleonly_1838.cpp`: no "mL" text at rest; pointed at, the readings open; the pointer away, they close; a vessel picked up keeps them while it is
carried. Tests that held readings or signs at rest change with this stage (the list is in the ask). No puzzle, tutorial or hint text tells to read a
value off the bench without pointing (grep of data/puzzles, data/puzzles.json, data/tutorials: one "read the pH of the water", which pointing gives).

## Fail-first

passes on base: badges cover: at a person's pace, at the copper-ammonia lesson's step 5 the beaker's badges lie over the water, and a hand goes for the bottle's part they leave, takes it up and pours (Stage 1525): the test was mended, not added: it rests the hand on the beaker first, because its badges now stand only while pointed at; on main they stood at rest, so the mended form holds there too.

passes on base: reaction signs: a sign fades in over 2 s beside its vessel's top-right corner, with no frame's jump, outside its glass (Stage 1367): mended, not added: the hand rests on the flask from the start (signs stand only while pointed at); on main the signs stood anywhere, so the same hand passes there; the fade's span, counted in frames from the bench's load, is now held to 115 to 125 frames (the 2 s fade, 120 frames, at the test's pace).

passes on base: titleonly: a vessel picked up keeps its readings, wherever the pointer goes with it (Stage 1838): it holds what main already did (a carried vessel keeps its readings) and what the stage must not break; the fail-first is the case before it, which fails on main.

passes on base: titleonly: no vessel's title ends in an ellipsis, over every puzzle's opening (Stage 1838; the user 2027-01-01 21:30Z: no ellipsis in titles): it holds what main already does (titles are drawn whole, never cut) as the user's rule; it guards the title at rest, which the stage now draws alone.
