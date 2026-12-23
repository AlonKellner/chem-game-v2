# Stage 922: what is read aloud is told as it settles, and is what is read

GAME_SPEC §13.18 (D29, who plays by ear). A fault on main, found by Watch (2026-12-23) on the fizz experiment played by
the keyboard with its clock running; Artifact's Stage 891 waited on it. The screen's speech and its colour reader change;
the lab does not.

## 1. What was wrong

Seen on main's build (data/plays/keyboard_colour.json, the tutorial not strict so that the clock runs, 10x):

| Fault | Cause |
|---|---|
| Nothing said for 24 s of the screen (240 of the lab) while the flask turned from greenish blue 68 to 59 | `say_settled` (ui_a11y.cpp) told the focused element's value only once the whole of it held still for SETTLED_S. Its temperature and pH are in the same text, so while the flask cools or reacts some digit moves and nothing at all is said. And the reader's `settled` dropped at every change of the scene it reads, taking the colour out of the value, which changed the value again |
| "colour: white, lightness 87" said at the move to the flask, between two readings of greenish blue | the reader read the screen's panels: Storage open over the flask (the play's Tab through the tabs) showed its card and its glass at the reader's point (937, 995), which the reading scene took as the bench's. Read frame by frame: greenish blue 63 to frame 1053, white 87 from 1054 (Storage opening), settled at 1057, said at the move (1064), greenish blue again from 1070 |

## 2. The changes

| Where | What |
|---|---|
| `ui_a11y.cpp` `say_settled`, `value_parts` | the value is watched part by part (its parts between "; ", each by its name before a colon, or by its place among those with none). A part that changes and holds SETTLED_S is told alone ("flask, colour: greenish blue, lightness 63"), whatever the others do; a part gone a while is no change; one that never holds (a flask warming) is told as it reads every MOVING_EVERY_S (10 s; Watch's suggestion), SAID_EVERY_S kept between any two |
| `ui_readout.cpp` `read_probes` | the scene the reader and the probes read is the bench's alone: the panels' rectangles out of its room and their bodies (PANEL_BIT) out of it |
| `ui_readout.cpp` `read_colour`, `colour_said`; `Ui::ColourRead::told` | the reader keeps what it last read settled while it reads again; that is the colour told, so the value keeps its colour and changes only as a new reading settles |
| `ui_readout.cpp` `read_colour`, `COLOUR_SAME_LONG` | its count of sweeps named alike is kept when its scene is made again, and eight frames named alike settle it however few its rays: a liquid that changes at every reading (the copper dissolving at 10x) had its rays begun again each time and never gathered COLOUR_RAYS_LEAST a nanometre, so it settled only once the reaction slowed (frame 1930) |

## 3. Tests

| Test | Result |
|---|---|
| test_a11y_colour.cpp "the fizz experiment by the keyboard with its clock running ..." (Stage 922), new | pass: five colours said of the flask, each the reader's last settled, none white: at the move (frame 1064, greenish blue 64, where main said white 87), then 60, 59, 58 as the copper dissolved, and at 1775 the temperature and pH with it (told after ten seconds moving) |
| the a11y tests (`a11y*`, the runners) | pass |
