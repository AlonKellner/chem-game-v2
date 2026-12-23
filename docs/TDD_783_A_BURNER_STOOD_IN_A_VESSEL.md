# TDD 783: a burner stood in a vessel, put out by carbon dioxide poured over it (Stage 783; plumes, the candle)

GAME_SPEC §6 (a vessel stood in another; Gas layers), §7 (A burner stood in a vessel; A flame put out), §20
(`burner_stood_as_drawn`). On Stage 770 (the law) and 753 (a gas's layer).

The user, 2026-12-21 (the plumes track): a heavy gas poured falls; the candle put out by poured carbon dioxide its lab
stage. The inbox, on the user's behalf (q317/q321, 2026-12-22), condition 4: "a burner standing in a vessel goes
through the general vessel-in-vessel path, not a special case"; and on 770's scope: split, the law first (770), the
stand its own stage, the candle its look. Question 346 (the inbox, on the user's behalf): **A**, "the plain drop is
unchanged (heats); a right-button drop on a vessel it fits opens the existing vessel-on-vessel panel with stand in and
heat ... a burner that doesn't fit gets the panel's reason, not silence".

## 1. Phases

| Phase | What | Where |
|---|---|---|
| 1 | Anything with an outside stands in a vessel: a spirit burner's, a cylinder | `outside_glass`; `cmd_stand`, `displaced_cm3`, `shape_with` take it |
| 2 | Its zone draws the gas it stands in, at its flame's height; its plume leaves by the mouth | `burner_gas`, `repoint_burners` (from `repoint_mouths`), `spirit_flame_z` |
| 3 | It heats nothing while it stands there; the view says where it stands | `cmd_heat`; `lab_views.cpp` |
| 4 | The screen: the pair's chips (heat, stand it in), Stage 738's; its bodies traced inside the glass | `ui_press.cpp`, `ui_controls.cpp`, `ui_readout.cpp`, `ui_compose.cpp` |
| 5 | The candle's bench, an experiment without steps | `data/benches/candle.json`, `data/experiments.json` |
| 6 | Docs, the ask | — |

## 2. What it does

**One path.** `stand` takes any item `outside_glass` gives an outside: a vessel's glass, or a spirit burner's bottle
and collar, a cylinder 34 by 29 mm (the screen's 40 by 34 pixels at glass's 11.75 pixels a centimetre; `data/flame.json`
spirit.outside_mm, designed). The fit, the floor's room, what it displaces and the shape's cache all read it; it has no
rings, so no wall faces the other's cells (its heat reaches the vessel's gas by its zone's own exchange).

**Its gas.** `burner_gas`: the vessel it stands in, else what a mouth would open to (`gas_around`: a bell jar's gas
under one, else the room's air). `repoint_burners`, run wherever mouths are repointed (each step's exchanges, a stand,
a leave), moves its zone's air edge there; its plume's edge to `gas_around` (the air over the mouth, or a bell jar's).
`spirit_flame_z` reads the gas at its outside's height and its wick's (§6's layer: carbon dioxide lying under the flame
does nothing until it rises to it).

**Why the plume leaves by the mouth.** The first build put the plume's heat into the beaker's gas (its edge followed the
zone's): the gas reached 190 C in 30 s, its layer stirred by the warmth and pushed out of the mouth, and poured carbon
dioxide was gone in 10 s without reaching the flame. A real lamp's plume rises out of the beaker; with it so, the gas
stands at 60 to 90 C and the poured gas stays.

## 3. Tests

- `test_candle.cpp` (lab_tests):
  - a spirit burner stands in a 1 L beaker as a vessel stands in another and burns on there in air (60 s: lit, its zone
    1516 C, the beaker's gas 93 C); taken out, it stands on the bench again;
  - carbon dioxide poured from a 2 L beaker (0.037 mol held of 0.06 given) into the beaker it burns in puts it out
    within the first second.
- `test_ui_candle.cpp` (lab_tests): the right-button drop pins the chips and "stand it in" stands it in; "heat" heats; a
  plain drop heats; a burner that does not fit (an 18 mL test tube) is told so.
- `test_actions.cpp`: a spirit burner over a vessel is heat then stand, both chips; a gas burner heats by its drop alone.

**Stage 738 merged.** The panel first built here (`burner_panel`, its own buttons) is gone: q346's choice now sits in
Stage 738's rule. `lab::actions` gives a spirit burner over a bench vessel `heat` (first: a plain drop's, as before) and
`stand`, each a chip, so they are held in the ring as the hand rests over the vessel, and pinned by the right button or
Shift+Enter; the rule itself is unchanged, two rows added. A burner's fuel is not poured: no pour, slider or amount.

## 4. Records

No bench stood a burner in a vessel: no record moves (the gate's verify-check and sessions-check hold every digest).

**At a person's pace (the inbox, request 645: screen stages signed with person-paced control tests).**
`test_ui_candle.cpp`: the burner carried and right-dropped on a beaker at a person's pace (45 frames a move, a second's
rest between gestures, the clock at 1x as the bench opens): the panel, then "stand in"; a plain drop still heats; and
the candle played through: the burner stood in the beaker and lit there, the jar carried over it and poured by hand, the
flame out 0.37 s after the press, the SM1 walk over every frame from the match to the flame out finding nothing (the
test 290 s on a runner). Found by it, fixed: a burner stood in a vessel had lost its controls (its match, cap and wick:
`valve_rect`, `spirit_rects` took only the bench and under); and the SM1 walk's replay began with the booknote panels
shut (`Ui::booknotes_open`, `set_booknotes_open`, restored by `SmoothScreen`; nothing saved changes). Found, older than
this stage: two SM1 rows 0.8 s after a match is struck on a spirit burner on the bench (`lamp/flame`, three of its
vectors at once), on main too (fd09dc0c9), given to the errors' ledger.

**The stack's one train (2026-12-23).** 783 is the top of 721, 753, 770 and 813, merged with main; alum made once on it.
Its pace parts re-cut under the user's rule (q529): [6165, 4080, 3960, 5660] steps against main's [6164, 4080, 3840,
5781] on the same cut (the whole 20041). On the way, Flow found `chem_tool pace --part K` ended a part only on its
point's exact tick (`pace.cpp`): on a build whose steps differ (753's gas layers) it never lands there and played to the
experiment's end; it now ends at the first tick at or past it, as `--split` counts (nothing changes on main).
