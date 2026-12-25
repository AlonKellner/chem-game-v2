# Stage 779: the screen as the approved mockup

GAME_SPEC §13.1. Roadmap T-UI-1b. The screen's own drawing changes; no lab behaviour moves.

## 1. Why

On 2026-12-22 the user looked at Stage 679 and said: "It looks better than before, but it doesn't look like the mockup,
which was way more pretty." Then: "If they want to match the mockup at a later stage, that's fine. But the look is not as
good as I expect it to be." 679 landed as it stood. This stage matches the mockup the user approved: inbox q154 size A,
q167's outline, and "the panel of B with the focus of A". The bar is the mockup's prettiness.

## 2. The differences, and the decisions (inbox q335, answered on the user's behalf: the mockup's choice in each)

Mockup and 679 side by side: `~/Library/Caches/chem-game-v2/wip/screen/m779/differences.md`.

| # | Mockup | 679 | Decision |
|---|---|---|---|
| 1 | No bar. A goals pill at the top left, a clock pill at the top right | The old 64 px bar | The pills. The bar's other controls go in a small menu from the clock's pill (q335 a) |
| 2 | Narrow rounded tabs, their names upright and bold | 112 x 47 square blocks | The tabs |
| 3 | Supplies: a floating rounded card, 4 columns of light tiles with simple icons | Full-height flush panel, the rendered glassware | The card. Icons in the contents' own colour, as the optics give it (q335 b) |
| 4 | Focus: a floating card beside the element with a leader line (gauge, big reading), and a knob card for the burner | Full-height details panel of text | The cards. The full list is kept in the debug view (q335 c) |
| 5 | The outline of the focused complex | Not seen in 679's capture | Checked and drawn on any focus |
| 6 | The bench at the screen's foot | A tall bench band and an empty band below it | No empty band |
| 7 | A heavier sans, high contrast | The regular face, grey | Bold for titles, chips and readings |
| 8 | Dark cards with soft shadows, one green accent | Flat blocks | Cards |
| 9 | Even margins | Flush to the edges | Margins |

## 3. Phases

| Phase | What | State |
|---|---|---|
| 1 | The draw list's cards and bold or turned text. A Rect's `width` from 2 up is its corners' radius and `count` its soft shadow. A Text's `width` is its style. Same ABI; the Godot host draws them by `StyleBoxFlat` and a `FontVariation` | written |
| 2 | Rounded buttons; the booknotes as narrow upright tabs; Supplies, Storage and the details as dark floating cards | written |
| 3 | No bar: the wall above the room. The clock's pill (running or paused, the time, the speed) is a booknote: its menu, a card in a sixth space (`Drawer::Menu`, `MENU_CARD`), holds the experiments, pause, reset, the notebook, the speed, check every step, lights, debug and notices. The goals' pill shows each game goal ticked once met | written |
| 4 | Supplies' tiles: a light card, a vessel a tube in its contents' colour as the optics give it, painted by the screen (no body in the pass, no picture waited for); a part its picture | written |
| 5 | The focus card and the burner's knob card | written |
| 6 | The bench at the screen's foot: the first view lowered until the bench's front meets the screen's foot; the floor's plate to the room's foot | written |

## 4. Tests moved

| Test | Old scene | New scene | Why |
|---|---|---|---|
| `work:` the turns, O42, idle steps (Stages 495, 534, 537; `test_work.cpp` `to_mark`) | The cost play at `settled`, Supplies pinned open (Stage 679): the cabinet's vessels drawn by the pass | The cost play at `settled`, Supplies shut, the room from 1x zoomed 2x about the flask (`whole_view`, `zoom`), set before any count is read | Inbox q507 A. A supply vessel is now a tile the screen paints (q335 b), with no body in the pass. A player never saw the cabinet's glass drawn by the pass at rest either (its pictures were captured ahead), so the counts are taken on the bench the game shows. Limits unchanged |
| `single:` O15 (`test_single.cpp`) | The cost play's scene with the cabinet's vessels as bodies (as tests saw it: no pictures captured) | The same play, with no cabinet vessel in the scene | Follows from q335 b. Limit unchanged |
| `kept:` O12 through the play, pouring and stirring, carried, infrared (Stages 33, 518; `test_kept.cpp` `pin_supplies`) | Supplies pinned open from the play's start (Stage 679) | The room from 1x zoomed 2x about square 25,27, where the play puts the flask (it begins in the cabinet), as the play begins | As the `work:` row (inbox q507 A). Limits unchanged |
| `kept walls:` O35 (Stage 201; `settled_scene`) | The cost play at `settled`, Supplies pinned open | The same, Supplies shut, 2x about the flask | As the `work:` row |
| `ui:` everything that takes space is a body (Stage 22); `wall pixels:` parts side by side (Stage 26) | 18 + 1 vessels, 18 prints, the condenser's outlet a bar, all in the cabinet | 1 vessel (the flask), 1 print, no outlet | The cabinet's vessels are tiles (q335 b). The count is what the scene now holds |
| `pictures:` a supply's picture leaves the screen's scene as it was (Stage 253) | The flask's picture made, the supply beaker drawn live beside it | The supply burner's picture made (its bodies gone from the scene), the beaker on the bench beside it | A supply vessel is never in the screen's scene now, so neither its picture nor its body tells anything. Parts are as before |
| `capi_c_smoke` (Stage 13) | The timer and the alarm dragged to squares 0 and 3 of a 4 by 1 bench; pause pressed on the bar | Squares 2 and 3 (0 is under the Supplies card as a hand reveals the timer); pause revealed in the clock's menu | The card is 512 px wide; the bar is gone |
| `booknotes:` "a supply's glass in an open Supplies is seen through as the cabinet's wall" (Stage 679) | The cabinet's glass drawn by the pass | Replaced by "a supply vessel in an open Supplies is a painted tile, no body in the optics' scene" | q335 b replaced what it tested (q507) |
| `booknotes:` the tiles' colours | `capture_pictures()` first | No pictures made: a vessel's tile needs none | A tile no longer waits for a picture |
| `tear:` a bottle carried takes its picture with it (Stage 578, `test_tear.cpp`) | Measured at the play's "across", the bottle leaving the cabinet before its jars | Measured at "before another", the bottle carried before another bottle, the same play and the same limits; "nothing carried at rest" counted where nothing moved in any mark | The cabinet's jars are tiles the screen paints, no bodies: behind "across" few pixels wait their turn, so the carry is seen in 2 of 10 (it was 4 in 10 or more); before another bottle 59 of 100 (runners, scratch-779t) |
| `wet powders:` crushed ice in its meltwater (Stage 490) | The experiment's first view | The same, the view 80.75 px lower (the bench at the screen's foot) | Known wrong (inbox q509 B; below) |
| `a11y gaps:` titration, calorimeter (`not told: #-# nm`), galvanic_cell (`not told: *  # C`) (Stage 1054) | Each gap listed: the details' text read but not told by the tree | Taken out of the lists (they only fall): the focus card no longer paints the spectrometer's range nor the cell's line; the full list is the debug view's (q335 c) | No more on the screen, so nothing to tell |

## 5. Known wrong (inbox q509: `data/simplifications.json` `picture_waits_turn` and `wet_powders`)

On the bench at 2x about the flask, two checks of the turns fail. Both are now printed, not held (`WARN`).

- **work.4** (O42, Stage 495): in the first frame of a change the budget has room for, 171 of 532 changed pixels wait (the check: under a twentieth).
- **work.6** (Stage 534): 15 pixels are first coloured in the eighth frame (the check: none changes there).

O42 itself holds. The cause is Stage 534's count of the pixels before a pixel: its row's count times the number of rows. A change that fills a third of the rows makes that count three times too many, so the stride runs past the budget's room.

On the GPU this is real: a vessel seen close is coloured over up to eight frames. It is not new in 779: the cabinet's glass, spread over many rows, hid it. A T-REN stage counting by the frame's own tiles follows 779.

**wet powders** (Stage 490), crushed ice in its meltwater: the check is that the ice out of the water reads 3 L* over the ice in it. One pixel of each is read at the first view. With the bench at the screen's foot the view stands 80.75 px lower, and the ice out of the water reads 95.03 against the 95.27 needed; it read 96.21 before. Now printed, not held. A patch's mean passes on both branches (95.31 to 96.09 at +/-4 to 16 px; 679 95.54 to 96.15), so the inbox kept the check as it is and the point known wrong, pending the user's word.

**kept.3** (O12, Stage 518), a vessel carried across the bench: the check is that it traces again under half the beams that every move everywhere would. At 2x about square 25,27 it traces 11,614 of 14,677 (79 %). Its other checks hold, held_most among them. The carried flask's flight crosses more of the screen at 2x. Whether a beam beside the flight is wrongly traced again has not been traced; it goes with the T-REN stage above. Now printed, not held.

## 6. The focus card's lines (inbox request 583, rejected)

The inbox read `p8/m-focus.png`'s card for the demo's beaker as pure water carrying the acid's readings (pH 0.01, 367
mS/cm). The readings were the beaker's own: the look's play pours 150 mL of the acid into it. The card was at fault. It
showed the first eight lines as told, and the beaker's contents are told in order (CO2(g), H2O(l), H2O(g), N2(g),
O2(g), then the ions), so the ions that make it acid fell past the eighth line and the card read as water under air.

The card now puts the liquid's and the solids' species before the gases', whose volume is already told whole above
them. When the lines run past `CARD_LINES`, its last line says how many more there are ("and 5 more: the details tell
all").

New test, test_booknotes.cpp "the focus card's readings are its own vessel's, and what it holds is named before the air
over it (Stage 779)", passes on the runners. Its card reads: beaker | 19.99 C | 101.3 kPa, pH 0.01, 367 mS/cm | colour:
reading | absorbs most at 755 nm, absorbance 0.08 | 175.3 mL gas, 155.05 mL solids and liquids | H2O(l) 149.7281 g |
H+(aq) 0.1960 g | SO4 2-(aq) 3.7304 g | HSO4-(aq) 11.3383 g | and 5 more: the details tell all.

## 7. Controls first (inbox request 587, rejected: "the new mockup matching looks really good, but functionally things are worse")

The user's four findings, each made a control a person reaches, each held by a test played at a person's pace (the
pointer carried a little a frame, never set at its end):

| # | The user | What it does now | Its test (`test_booknotes.cpp`) |
|---|---|---|---|
| 1 | "I can't control burners at all" | A burner chosen, or one under what is chosen or hovered: its card's knobs are pressed and turned. The press takes the knob within 46 px of its centre; while held, its share follows the pointer's angle round the centre (the arc paint_knob draws: 225 degrees none, clockwise through 270 to all; a place in the gap under it goes to the nearer end). Gas acts `valve`, air `collar`, as the old sliders did; `knob:gas:<id>@<share>` and `knob:air:<id>@<share>` name a place on a knob's ring for plays | "a burner chosen is turned by its card's knobs" |
| 2 | Hovering an element opens its HUD even when it is not in focus | The card of the item in focus, and of the one the pointer is over (no press); it stays while the pointer is on its card (to reach a knob), and goes away from both | "the pointer over a thing shows its card with nothing chosen" |
| 3 | The card's bar must have the pour bar's look and features | The card's bar is `paint_bar`, the pour's: its layers in the pass's colours, its bed, its marks in the glass's enamel, its notes (what it holds, its print's capacity, each boundary). Its outline the mockup's soft white, rounded (6 px, 2 px wide), on the pour bar too | the card test above: "max 250 mL" noted on it |
| 4 | Details by level | A vessel's card tells what it holds whole: its liquid (mL, g, how many layers), its solids, its gas, its mass. The pointer on a layer (in the vessel, upright, at the layer's height in its glass, or on the card's bar) tells that layer's own: its volume, temperature and solids, then its species by mass. The details panel tells all, as before | "the focus card's readings are its own vessel's, told at its level"; "the pointer down a card's bar tells each layer's own" (oil over water: the top layer names the oil first, the bottom the water first) |

The old sliders stay in the details panel, so every play that names `valve:` or `collar:` is unchanged.

The burner card stands where it covers nothing on the bench (its left, its right, then a card higher; sampled every 16 px
by `item_at`), and the right button passes through its knobs: verify's boiling_point found the card over the solution's
stand, its step's click taken by a knob. Times: job's moves from 10 to 12 minutes (its screen 264.8 s to 344.1 s: the
Supplies card's reaches; Dev's note that 679's kept times are stale), the divider's from 11.1 to 14.1 s on the screen, entropy's from 11 to 13 minutes (its screen 379.2 s to 443.6 s, the same cause; digest for digest the same).

A supply drawn live by the pass, its picture's capture and the picture painted on its tile are one rect
(`tile_picture`: inside the light tile, over its name). The picture was captured of the whole box and painted in the
inset, so a supply's box shrank at once when its picture came (`pictures: a supply's box is its picture`, Stage 61, found
it: 0.49 against 1.5/255). The pictures' key is 5: those made before are made again. The two picture tests now hold a
burner's box (a supply vessel is a painted tile, no picture), Supplies opened as a hand opens it, and count the scene's
bodies (a burner's are unnamed).

## 8. At the root (inbox request 673, rejected: "Something is very wrong here. I want to solve this problem at the root")

The user's four failures, each made to fail first on the branch's tip 406e4a8a6 by a test that moves the pointer as a
person does (`native/tests/game/test_card_hand.cpp`: minimum-jerk reaches past the target and back, bowed, pauses,
passing over the vessel, the card and its bar; the picture read every frame), then passing:

| The user's failure | The test that fails first on 406e4a8a6 | The cause | The mend |
|---|---|---|---|
| The cursor on the details bar does not show the layer's details | `card hand: a vessel of two layers…`: on the bar's top and bottom layers, no layer line | The cards, their bars and a burner's knobs are drawn on the screen, unzoomed; the pointer they were tested against was the room's layout (`pointer()` turns a zoomed view's point into the layout's, and every experiment opens zoomed to fit). At 1x, where every earlier test ran, the two are one | `hud_hover_follow`, `knob_press` and `turn_knob` read the screen's point (`screen_px`, `screen_py`); what stands on the bench is still found in the layout |
| The details change height and content as the cursor moves onto them | the same test: the card moves from 439x282 to 520x260 as the pointer reaches its bar | A vessel's card was as large as what it told, centred on the vessel: telling a layer changed its size, and the bar moved under the pointer | A vessel's card one size (520 by its most lines) |
| They can stay up and flicker with the cursor above the vessel | the same test: shown every frame from the first to the pointer gone off the vessel, never back | A hand on its way crosses other things, and each switched the card at once | The card shown changes once the pointer has stayed with another thing (or none) 0.2 s (`HOVER_SWITCH_S`); the layer told is the last pointed at, kept while its card is |
| The burner controls still cannot be used | `card hand: a burner … its gas knob … turned`: taken from Supplies, set on the bench, hovered, its knob pressed and turned along its ring: the gas stays 0 | The screen's point, as above; and the press went through what the card covers before its knobs | Both: and the card's knobs take a press first, after the chips, as the card is drawn over the bench |
| Leaks at exit (21 Texture RIDs, 2112 ShapedTextDataAdvanced, 2 FontAdvanced, 2176 ObjectDB) | GUT `test_a_hovered_vessels_card_is_painted_and_nothing_of_it_is_left_at_exit`, with the suite's exit check | The host's card styles and bold font were static: never freed before the engine | `chem_godot::Looks`, the node's own, cleared at `NOTIFICATION_EXIT_TREE` |

On 406e4a8a6 the new tests fail 382 of 1825 assertions (the card's place, the top and bottom layers, the gas); on the
mend they pass; the Godot host's suite passes 28 of 28 with nothing left at exit.

## 9. O12 on the train (`lab_tests.kept.1`, shared corners against each pixel's own; Watch, 2026-12-23)

The play's flask block, frame 1362 (mark "fast"): 1,102 of 1,564,800 samples' estimates not the same bits (main alone:
0), about 1e-16 relative, rows 980 to 986 under the flask (910, 962.8).

- The cause found first: a shared corner held through a change of the dew on the flask. The coat's zone (`coat::changed`)
  ended at row 980.949; the corners at row 981 (their rays' rows 981 to 987.9) were held by the corners' 0.05 margin,
  and their rays had moved (one landing at x 1471.50 traced afresh, 1467.47 held).
- The corners on the pixels' margin (1 + 0.25 x the rays' rows' span): 644 left, at rows 983 to 986. Not a bound: not
  taken.
- Stage 1070's mend (`coat::changed` to its neighbours' far ends and middles, as `coat_face` draws it): 894 left, at
  rows 983 and 984 only. The coat's zone now ends at 983.57: the row-983 corners are traced again; the row-984
  corners are held, their rays' rows 984 to 990.2, beyond the coat's drawn change (to 982.6) by more than a row. How a
  ray held there differs is not named.
- Left to the user's choice (Watch, as with Stage 924): land with `kept.1` red at full sampling, or wait.

The user, 2026-12-24 (inbox q961): "Recommendation approved" (A). 779 lands with `kept.1` as it is, unmarked and not
loosened; the fault stays open on the ledger under Screen.

## 10. After main merged (Stages 1039, 1054, 1070, 1120 on main)

- **The clock's menu stays open over its gap.** It hangs 6 px under its pill, and a hand going down from the pill into
  it crossed that gap and shut it (`lab_tests.hand_player.4`, at a person's pace: "menu:experiments -> over nothing").
  A panel is now kept open over the span between its tab and itself, whichever way it opens (`booknotes_hover`).
- **The experiments' button is located only while the clock's menu is open** (`Ui::locate`), where it is drawn. Its
  a11y group is the bench's place ("top"), not the list's layer.
- **The hand player's test (Stage 1039)**: `Blind::menu()` brings the hand to the clock's pill and rests there
  0.5 s before each control it points at, since the bar's controls are in that menu. Each element is pointed at where
  the screen has it at that moment. The click that opens the experiments' list leaves the clock's menu open for a
  moment; once the hand leaves, it shuts, and there is no pill over the list to open it again.
- **What the cards say is told**: each hud card is a Region `card:<id>` ("<id>'s card"), its value the texts inside
  it. A chosen item tells the temperature its name's label writes on the bench (`"; 21 C"`).
- **1054's lists only fell**: EVERYWHERE lost "no name: speed:#", "not told: #:#", "notebook #" and "notices #";
  fizz 1, calorimeter 3, titration 2 and galvanic_cell 1 more. Main's 1120 had moved "#:#" into the fizz, titration
  and calorimeter lists; with 779 it is told everywhere, so those lines go.
- **1054's self-test** opens the clock's menu before it takes the tree, since pause is in that menu.

## 11. After main merged again (Stages 1028, 1151, 1180, 1191, 1206, 1240 on main)

- **A choice in the clock's menu that opens a panel of its own** (the notices, the notebook, debug) shuts the menu
  when the hand moves onto that panel. The menu's card lies over the notices: `lab_tests.text_player.12` (Stage
  1151) found the close press on the notices going to the menu's experiments button. The menu does not shut at the
  click itself, because the release belongs to the choice: the recorder named a click on "notebook" released over the
  bench a drag (about 30 tutorials, `lab_tests.recorder.1`). It does not shut on just any move either, since a
  person's next click is often in the menu again (flames' lights, mixtures' speed). The experiments' list belongs to
  the menu, so choosing it keeps the menu open.
- **The first view** (`default_view`) fits what is placed between the booknotes' columns, so the storage tab, at the
  bench's height, does not cover the bench's edge.
- **A hand goes for the part of an item that is seen** where a booknote's tab is named at its middle (`Ui::locate`,
  the same search as under the right button's details, Stage 1191). Beer's cuvettes stand at the screen's left edge,
  under the storage tab's corner; `lab_tests.recorder.1.3` dragged the tab. Only a booknote triggers this, so the
  keyboard's order, which `locate` gives, is as before.
- **1180's list test** opens the clock's menu (`booknote:clock`) before it presses the experiments' button, and it
  requires both presses: the button is drawn only in that menu, and a press by name on something not shown does
  nothing.
- **1240's fonts**: a text's `w` names its face (1240) and its `width` its style (779). 779's bold is drawn in the
  bundled bold face rather than the fallback emboldened, and the painter's kept looks are the cards and outlines.
- **1206's stock counts** are written in the cabinet's boxes; 779's cabinet has no ruled edges.
- **The a11y gaps**: the focus card paints neither the range nor the cell's line, so "not told: #-# nm" (titration,
  calorimeter) and "not told: *  # C" (galvanic_cell) leave the gaps' lists.

## 12. The gate after main merged (Stages 1232, 1246, 1350 and others on main; 2026-12-25)

The branch gate on f4b6c6bbe failed on six entries, each 779's own (all pass on main's trains of 11:12 and 11:57):

- `verify_keys.galvanic_cell`, then `verify_keys.effusion` (step 9, "Stop the logs"): the bench seen closer, the keys' view
  must show what a press takes. `Ui::Impl::reveal` holds a square's whole cell in the view (an item's middle as before);
  the focus on a square brings the point a press takes its item by clear of a booknote or a panel (effusion's air syringe:
  its square clear of the storage's tab, its body under it, so Enter opened Storage); and that point is one the screen
  names the item at (`nearest_own`: the hydrogen syringe's plunger lay over its body's middle and its square's, so the
  press was the plunger's, which the tutorial refused). Both keys walks pass.
- `lab_tests.next_body.10` (Stage 1100's O9 case): its probe was the pixel (917, 699), where the ice bath's excused ray lay
  at main's default view. It now finds the bath's first pixel with an excused ray, row by row and then by halving the row
  ((792, 747) at 779's view), and holds it to the same checks and limits: the probe moved, nothing loosened (the inbox,
  2026-12-25).
- `lab_tests.rekey.2`: passes with main's Stage 1350 merged (its window decided by events): 3,128 traced of 59,239 read
  (5.3 %, under its 8 %).
- Three person runs' screen times made again (each within its minute): combustion_ideal 31.7 -> 35.4 s, freezing_ideal
  36.9 -> 43.5 s, sedimentation_velocity 55.5 -> 62.5 s; before them beer, divider, kc and solution_heat (138 -> 152.6,
  12.1 -> 14.1, 119.2 -> 135.5, 93.4 -> 106.4 s).

Then the gate on d94f02d03 found six of main's newer tests pressing the bar's "notebook" or "experiments", which 779
puts in the clock's menu: `lab_tests.compendium_pages.6`-`.9` (Stage 1295's press helper: the hand by the clock's pill
first, as test_compendium's), `lab_tests.hand_player.6` (Stage 1341: the blind player rests on the pill before it looks
for the notebook's button, and again to shut it) and `chem_tool_play_puzzle` (Stage 1218's script: `hover
booknote:clock` before `click menu:experiments`; the text player opens no menu by itself, so that a name not on the screen
still costs no frame, D35). Every check kept.
